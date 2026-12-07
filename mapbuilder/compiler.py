#!/usr/bin/env python3
"""Reproducible DGM1 + OSM importer. No synthetic elevation fallback."""
import concurrent.futures, gzip, hashlib, json, math, pathlib, struct, time, urllib.request, urllib.parse, shutil, warnings
import numpy as np
import rasterio
from rasterio.features import rasterize
from rasterio.transform import from_origin
from rasterio.warp import reproject, Resampling
from pyproj import Transformer
from .geometry import outline, surfaces
from .osm_land import land_code, contains
from .gardens import layout as garden_layout, street_gardens, boundary_walls
from .bridges import TARGET_WAY,prepare as prepare_bridge,selected as bridge_selected,cut_underpasses,tunnel_spans,covers_track
from .ferry import prepare as prepare_ferry
from .railway import geometry as rail_geometry
from .interiors import prepare as prepare_interiors
from .forest import enrich as enrich_forest
from .survey import read_buildings, appearance, roof_palette, ROOF_COLORS, wall_panels, surface_triangles
from .village import building_profile, road_profile, pack, solid, road_mesh, ribbon, wall_segments, spire, segments
from .village import HOUSE, BARN, GARAGE, CHURCH, WALL, ASPHALT, GRAVEL, PAVING, TIMBER, TOWER, PROP
ROOT = pathlib.Path(__file__).resolve().parents[1]
CACHE = ROOT / 'data/cache'
LAT, LON = 49.9714011, 10.7234745  # OSM village node 240088935
N, CELL = 2048, 2.0
TO_UTM = Transformer.from_crs(4326, 25832, always_xy=True)
CX, CY = TO_UTM.transform(LON, LAT)
WEST, NORTH = math.floor(CX)-N, math.floor(CY)+N
TRANSFORM = from_origin(WEST, NORTH, CELL, CELL)

def fetch(url, path):
    if path.exists(): return path
    for attempt in range(3):
        try:
            req = urllib.request.Request(url, headers={'User-Agent':'Frankenforce/0.1 (geodata importer)'})
            with urllib.request.urlopen(req, timeout=180) as r:
                content = r.read()
            temp = path.with_suffix(path.suffix+'.tmp')
            temp.write_bytes(content); temp.replace(path)
            return path
        except Exception:
            if attempt == 2: raise
            time.sleep(2+attempt*3)

def download():
    CACHE.mkdir(parents=True, exist_ok=True)
    tiles=[]
    for e in range(int(WEST//1000), int((WEST+N*CELL)//1000)+1):
        for n in range(int((NORTH-N*CELL)//1000), int(NORTH//1000)+1):
            name=f'{e}_{n}.tif'
            tiles.append((f'https://download1.bayernwolke.de/a/dgm/dgm1/{name}',CACHE/name))
    with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
        for p in pool.map(lambda args: fetch(*args), tiles): print('DGM1',p.name,flush=True)
    osm=CACHE/'osm.json'
    if not osm.exists() or json.loads(osm.read_text()).get('landuse_schema') != 4:
        from .fetch_osm import download_osm
        download_osm()
    model_dir=CACHE/'lod2';model_dir.mkdir(exist_ok=True)
    for e in range(int(WEST//2000)*2,int((WEST+N*CELL)//2000)*2+1,2):
        for n in range(int((NORTH-N*CELL)//2000)*2,int(NORTH//2000)*2+1,2):
            target=model_dir/f'{e}_{n}.gml.gz'
            if target.exists():continue
            raw=fetch(f'https://download1.bayernwolke.de/a/lod2/citygml/{e}_{n}.gml',target.with_suffix(''))
            temporary=target.with_suffix('.gz.tmp')
            with raw.open('rb') as source,temporary.open('wb') as out:
                with gzip.GzipFile(filename='',mode='wb',fileobj=out,mtime=0) as compressed:shutil.copyfileobj(source,compressed)
            temporary.replace(target);raw.unlink()
    params=dict(SERVICE='WMS',VERSION='1.1.1',REQUEST='GetMap',LAYERS='by_dop20c',STYLES='',SRS='EPSG:25832',BBOX=f'{WEST},{NORTH-N*CELL},{WEST+N*CELL},{NORTH}',WIDTH=N,HEIGHT=N,FORMAT='image/png')
    fetch('https://geoservices.bayern.de/od/wms/dop/v1/dop20?'+urllib.parse.urlencode(params),CACHE/'sector-01-dop20-2m.png')
    return cached_inputs()


def cached_inputs():
    tiles=[CACHE/f'{e}_{n}.tif' for e in range(int(WEST//1000),int((WEST+N*CELL)//1000)+1) for n in range(int((NORTH-N*CELL)//1000),int(NORTH//1000)+1)]
    models=[CACHE/'lod2'/f'{e}_{n}.gml.gz' for e in range(int(WEST//2000)*2,int((WEST+N*CELL)//2000)*2+1,2) for n in range(int((NORTH-N*CELL)//2000)*2,int(NORTH//2000)*2+1,2)]
    required=tiles+models+[CACHE/'osm.json',CACHE/'sector-01-dop20-2m.png']
    missing=[str(p) for p in required if not p.exists()]
    if missing:raise RuntimeError('Missing development inputs; run python3 -m mapbuilder fetch first: '+', '.join(missing))
    return tiles


def build(tiles):
    height=np.full((N,N),-9999,dtype=np.float32)
    for p in tiles:
        with rasterio.open(p) as src:
            reproject(rasterio.band(src,1),height,src_transform=src.transform,src_crs=src.crs,
                      dst_transform=TRANSFORM,dst_crs='EPSG:25832',resampling=Resampling.bilinear,
                      dst_nodata=-9999,init_dest_nodata=False)
    if np.any(height < 0) or not np.isfinite(height).all():
        raise RuntimeError('Incomplete DGM coverage; refusing to invent elevation.')
    osm=json.loads((CACHE/'osm.json').read_text())
    if 'elements' not in osm or osm.get('remark'): raise RuntimeError('Incomplete OSM response')
    land=[]; roads=[]; buildings=[]; spawn_roads=[]; street_geometry=[]; cemeteries=[]; barriers=[]; benches=[]
    for w in osm['elements']:
        tags=w.get('tags',{}); geom=w.get('geometry',[])
        code=land_code(tags)
        if w.get('area'):
            polygons=[[[TO_UTM.transform(*p) for p in ring] for ring in polygon] for polygon in w['area']['coordinates']]
            land.append(({'type':'MultiPolygon','coordinates':polygons},code))
            continue
        if len(geom)==1 and tags.get('amenity')=='bench':
            x,z=TO_UTM.transform(geom[0]['lon'],geom[0]['lat']);benches.append((x-WEST,NORTH-z))
        if len(geom)<2: continue
        coords=[TO_UTM.transform(p['lon'],p['lat']) for p in geom]
        if tags.get('landuse')=='cemetery':cemeteries.append((coords,w['id']))
        if tags.get('barrier') in ('wall','retaining_wall'):barriers.append((coords,tags))
        if 'building' in tags and tags['building']!='no' and len(coords)>3:
            buildings.append((coords,tags,w['id']))
        elif 'highway' in tags or 'railway' in tags or 'waterway' in tags:
            code=4 if 'waterway' in tags else 3
            profile=(3.3,15) if tags.get('railway')=='rail' else road_profile(tags)
            if profile:
                width,style=profile
                local=[(x-WEST,NORTH-y) for x,y in coords]
                street_geometry.append((local,tags,width,style,w['id']))
                for a,b in zip(coords,coords[1:]):
                    polygon=ribbon(a,b,width)
                    if polygon and not bridge_selected(tags,local):roads.append(({'type':'Polygon','coordinates':[polygon+[polygon[0]]]},3,0))
            else:
                roads.append(({'type':'LineString','coordinates':coords},code,0))
            if tags.get('highway') in ('residential','living_street','unclassified','tertiary','secondary','primary'):
                spawn_roads.append(({'type':'LineString','coordinates':coords},1))
        elif code is not None and code not in w.get('area_member_codes',[]) and len(coords)>3 and coords[0]==coords[-1]:
            land.append(({'type':'Polygon','coordinates':[coords]},code))
    model_paths=sorted((CACHE/'lod2').glob('*.gml.gz'))
    surveyed=list(read_buildings(model_paths,WEST,NORTH,N*CELL))
    if not surveyed:raise RuntimeError('No surveyed buildings in selected map bounds')
    osm_buildings=buildings;buildings=[];matched=set();buckets={}
    for i,(coords,tags,osm_id) in enumerate(osm_buildings):
        local=outline([(x-WEST,NORTH-y) for x,y in coords])
        if not local:continue
        for bz in range(int(min(z for x,z in local)//64),int(max(z for x,z in local)//64)+1):
            for bx in range(int(min(x for x,z in local)//64),int(max(x for x,z in local)//64)+1):
                buckets.setdefault((bx,bz),[]).append((i,local,tags,osm_id))
    survey_buckets={}
    for model in surveyed:
        local=model['points'];cx=sum(x for x,z in local)/len(local);cz=sum(z for x,z in local)/len(local)
        candidates=[(i,p,t,oid) for i,p,t,oid in buckets.get((int(cx//64),int(cz//64)),[]) if contains(p+[p[0]],(cx,cz))]
        tags={};osm_id=model['seed']
        if candidates:
            i,p,tags,osm_id=min(candidates,key=lambda e:abs(sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(e[1],e[1][1:]+e[1][:1]))))
            matched.add(i)
            tagged=tags.get('building')
            if tagged in ('church','chapel'):model['style']=CHURCH
            elif tagged in ('garage','garages'):model['style']=GARAGE
            elif model['function']=='31001_2000' and any(k.startswith('addr:') for k in tags):model['style']=HOUSE
        buildings.append(([(x+WEST,NORTH-z) for x,z in local+[local[0]]],tags,osm_id,model))
        for bz in range(int(min(z for x,z in local)//64),int(max(z for x,z in local)//64)+1):
            for bx in range(int(min(x for x,z in local)//64),int(max(x for x,z in local)//64)+1):survey_buckets.setdefault((bx,bz),[]).append(local)
    for i,(coords,tags,osm_id) in enumerate(osm_buildings):
        if i in matched:continue
        cx=sum(x-WEST for x,z in coords)/len(coords);cz=sum(NORTH-z for x,z in coords)/len(coords)
        if any(contains(p+[p[0]],(cx,cz)) for p in survey_buckets.get((int(cx//64),int(cz//64)),[])):continue
        buildings.append((coords,tags,osm_id,None))
    with warnings.catch_warnings():
        warnings.simplefilter('ignore',rasterio.errors.NotGeoreferencedWarning)
        with rasterio.open(CACHE/'sector-01-dop20-2m.png') as source:
            photo=np.moveaxis(source.read()[:3],0,2)
    if photo.shape!=(N,N,3):raise RuntimeError('DOP image does not match map extent')
    # Broad field boundaries must not erase separately mapped woodland/water.
    land.sort(key=lambda item: {0:0,2:1,1:2,4:3}[item[1]])
    kind=rasterize(land,out_shape=(N,N),transform=TRANSFORM,fill=0,dtype='uint8')
    if roads:
        rr=rasterize([(g,c) for g,c,w in roads],out_shape=(N,N),transform=TRANSFORM,fill=0,dtype='uint8')
        kind[rr>0]=rr[rr>0]
    derived_rail_spans=tunnel_spans(street_geometry)
    street_geometry.extend(derived_rail_spans)
    original_height=height.copy()
    underpasses=cut_underpasses(height,CELL,street_geometry)
    rng=np.random.default_rng(42)
    noise=rng.integers(-10,11,(N,N),dtype=np.int16)
    yy,xx=np.indices((N,N))
    fields=((xx//90+yy//125)%4)
    palette=np.array([[119,133,73],[52,83,47],[138,135,105],[83,87,89],[64,104,121]],dtype=np.int16)
    rgb=palette[kind]+noise[:,:,None]
    photo_green=(photo[:,:,1].astype(np.float32)>photo[:,:,0]*1.07)&(photo[:,:,1].astype(np.float32)>photo[:,:,2]*1.06)
    lawns=(kind==2)&photo_green&(((xx-(CX-WEST)/CELL)**2+(yy-(NORTH-CY)/CELL)**2)<360**2)
    rgb[lawns]=np.array([94,115,67])+noise[lawns,None]
    rgb[kind==0] += (fields[kind==0,None]-1)*4
    gy,gx=np.gradient(height,CELL)
    shade=np.clip(0.94-gx*0.30+gy*0.36,0.65,1.22)
    rgb=np.clip(rgb*shade[:,:,None],0,255).astype(np.uint32)
    color=(rgb[:,:,0]<<16)|(rgb[:,:,1]<<8)|rgb[:,:,2]
    top=height.copy(); roof=height.copy(); count=0
    garden_houses=[]
    detailed=[]; profile_counts={}; inferred_count=0; road_count=0; wall_count=0; prop_count=0
    terrain_height=height
    def ground(x,z,array=None):
        height=original_height if array is not None else terrain_height
        fx=max(0,min(N-1.001,x/CELL-.5));fz=max(0,min(N-1.001,z/CELL-.5))
        ix=int(fx);iz=int(fz);u=fx-ix;v=fz-iz
        return float((height[iz,ix]*(1-u)+height[iz,ix+1]*u)*(1-v)+(height[iz+1,ix]*(1-u)+height[iz+1,ix+1]*u)*v)

    survey_count=0;fallback_count=0
    for coords,tags,osm_id,model in buildings:
        px=[(x-WEST)/CELL for x,y in coords];py=[(NORTH-y)/CELL for x,y in coords]
        x0=max(0,int(min(px))); x1=min(N,int(max(px))+1)
        y0=max(0,int(min(py))); y1=min(N,int(max(py))+1)
        if x1<=x0 or y1<=y0:continue
        mask=rasterize([({'type':'Polygon','coordinates':[coords]},1)],out_shape=(y1-y0,x1-x0),
                       transform=from_origin(WEST+x0*CELL,NORTH-y0*CELL,CELL,CELL),dtype='uint8').astype(bool)
        if not mask.any():continue
        base=float(np.median(height[y0:y1,x0:x1][mask]))
        local=outline([(x-WEST,NORTH-y) for x,y in coords])
        area=abs(sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(local,local[1:]+local[:1])))*.5
        style,wall,inferred=building_profile(tags,area)
        if model:
            style=model['style'];inferred=False
            roof_heights=[v[1]-model['base'] for material,*vertices in model['faces'] if material==1 for v in vertices]
            wall=max(2.2,float(np.percentile(roof_heights,30))) if roof_heights else wall
        profile_counts[str(style)]=profile_counts.get(str(style),0)+1
        inferred_count+=inferred
        sy,sx=np.indices(mask.shape)
        axis=sx if x1-x0<y1-y0 else sy
        size=x1-x0 if x1-x0<y1-y0 else y1-y0
        ridge=np.maximum(0,1-abs((axis+0.5)/max(1,size)*2-1))*min(3,size*CELL*0.3)
        if tags.get('roof:shape')=='flat':ridge*=0
        height[y0:y1,x0:x1][mask]=base
        roof[y0:y1,x0:x1][mask]=base+wall
        top[y0:y1,x0:x1][mask]=(base+wall+ridge)[mask]
        kind[y0:y1,x0:x1][mask]=5
        color[y0:y1,x0:x1][mask]=[0x9b6348,0x76584b,0x986a53,0x646360][osm_id%4]
        local=outline([(x-WEST,NORTH-y) for x,y in coords])
        if len(local)<3:continue
        edges=[(b[0]-a[0],b[1]-a[1]) for a,b in zip(local,local[1:]+local[:1])]
        edge=max(edges,key=lambda p:p[0]*p[0]+p[1]*p[1]);length=math.hypot(*edge)
        ux,uz=edge[0]/length,edge[1]/length
        across=[-x*uz+z*ux for x,z in local]
        middle=(min(across)+max(across))*.5;half=max(.1,(max(across)-min(across))*.5)
        rise=0 if tags.get('roof:shape')=='flat' or style==GARAGE else min(5 if style==CHURCH else 3.2,half*.65)
        pixels=photo[y0:y1,x0:x1][mask]
        if len(pixels):
            values=pixels.astype(np.float32)
            good=(values.mean(axis=1)>35)&(values.mean(axis=1)<235)&~((values[:,1]>values[:,0]*1.18)&(values[:,1]>values[:,2]*1.12))
            sample=np.median(values[good] if np.any(good) else values,axis=0)
            palette_index=roof_palette(sample)
        else:palette_index=osm_id%4
        if osm_id==104742308:palette_index=5  # Slate roof visible in the public church photo.
        roof_color=ROOF_COLORS[palette_index]
        if model:
            shift=base-model['base'];floors=max(1,round(wall/3))
            panels=[face for face in model['faces'] if face[0]==1]
            for polygon in model['walls']:
                try:panels.extend(wall_panels(polygon,WEST,NORTH,model['base'],style in (HOUSE,TIMBER),vertical_period=3 if style==GARAGE else None))
                except ValueError:panels.extend(surface_triangles(polygon,4,WEST,NORTH,model['base']))
            faces=[]
            for material,*vertices in panels:
                transformed=[]
                for x,y,z,u,v in vertices:
                    transformed.append((x,y+shift,z,u,v))
                faces.append((material,*transformed))
            highest=max(v[1] for material,*vertices in faces for v in vertices)
            variant=(style<<16)|appearance(model['seed'],palette_index,floors)
            detailed.append(pack(local,base,highest,0,1,0,0,1,roof_color,variant,faces))
            survey_count+=1
        else:
            try:faces=surfaces(local,base,base+wall,rise,ux,uz,middle,half,period=3 if style in (HOUSE,GARAGE,TIMBER) else 6)
            except ValueError:
                print('Skipping invalid OSM footprint',osm_id,flush=True);continue
            detailed.append(pack(local,base,base+wall,rise,ux,uz,middle,half,roof_color,(style<<16)|(osm_id&32767),faces))
            fallback_count+=1
        if style in (HOUSE,TIMBER):garden_houses.append((local,model['seed'] if model else osm_id))
        count+=1
    interior_metadata=prepare_interiors(detailed,ground)
    # Prepared road and track detail surfaces cover the map; runtime distance limits their drawing.
    bridge_metadata=[]
    for coords,tags,width,style,osm_id in street_geometry:
        if bridge_selected(tags,coords):
            pieces,info=prepare_bridge(coords,width,lambda x,z:ground(x,z,True),[(p,w) for p,t,w,s,oid in street_geometry if oid!=osm_id and t.get("bridge")!="yes"],osm_id=osm_id,railway=tags.get("railway")=="rail")
            info['derived_from_tunnel_way']=tags.get('derived_tunnel_way')
            detailed.extend(pieces);bridge_metadata.append(info)
            if tags.get('railway')=='rail':
                chain=0;total=info['length_m'];start,end=info['deck_ends_m'];path=info['path_m']
                for a,b in zip(path,path[1:]):
                    length=math.dist(a,b);ux=(b[0]-a[0])/length;uz=(b[1]-a[1])/length
                    def level(x,z):return start+(end-start)*(chain+(x-a[0])*ux+(z-a[1])*uz)/total
                    mesh=rail_geometry(a,b,level,chain)
                    if mesh:detailed.append(mesh)
                    chain+=length
            else:
                chain=0;total=info['length_m'];start,end=info['deck_ends_m'];path=info['path_m']
                for a,b in zip(path,path[1:]):
                    length=math.dist(a,b);ux=(b[0]-a[0])/length;uz=(b[1]-a[1])/length
                    def level(x,z):return start+(end-start)*(chain+(x-a[0])*ux+(z-a[1])*uz)/total
                    overlay=road_mesh(a,b,info['width_m']-.6,style,level,lift=.015,markings=tags.get('highway')=='motorway',seed=osm_id,chainage=chain)
                    if overlay:detailed.append(overlay)
                    chain+=length
            continue
        chain=0
        for p,q in segments(coords,4 if tags.get('railway')=='rail' and any(math.dist(a,b)<70 for path,t,w,s,oid in derived_rail_spans for a in coords for b in path) else 20):
            if not any(-10<x<N*CELL+10 and -10<z<N*CELL+10 for x,z in (p,q)):continue
            if tags.get('railway')=='rail':
                if covers_track(((p[0]+q[0])*.5,(p[1]+q[1])*.5),derived_rail_spans):continue
                mesh=rail_geometry(p,q,ground,chain)
                if mesh:detailed.append(mesh)
                chain+=math.dist(p,q);continue
            mesh=road_mesh(p,q,width,style,ground,markings=tags.get('highway') in ('motorway','trunk','primary','secondary','tertiary'),seed=osm_id,chainage=chain)
            chain+=math.dist(p,q)
            if mesh:detailed.append(mesh);road_count+=1
            if mesh and style==ASPHALT and tags.get('highway') in ('residential','living_street','service'):
                length=math.dist(p,q)
                nx=-(q[1]-p[1])/length;nz=(q[0]-p[0])/length
                for side in (-1,1):
                    offset=side*(width*.5+.10)
                    edge=road_mesh((p[0]+nx*offset,p[1]+nz*offset),(q[0]+nx*offset,q[1]+nz*offset),.20,PAVING,ground,0xaaa99e,lift=.12)
                    if edge:detailed.append(edge);road_count+=1
    for coords,tags in barriers:
        local=[(x-WEST,NORTH-y) for x,y in coords]
        if not any(0<x<N*CELL and 0<z<N*CELL for x,z in local):continue
        parts=wall_segments(local,ground,gate=-1)
        detailed.extend(parts);wall_count+=len(parts)
    for coords,osm_id in cemeteries:
        local=[(x-WEST,NORTH-y) for x,y in coords]
        if not all(0<x<N*CELL and 0<z<N*CELL for x,z in local):continue
        # Cemetery enclosure and sparse gravestones are inferred decoration.
        parts=wall_segments(local,ground,gate=0)
        detailed.extend(parts);wall_count+=len(parts)
        for z in range(int(min(p[1] for p in local))+3,int(max(p[1] for p in local))-2,5):
            for x in range(int(min(p[0] for p in local))+3,int(max(p[0] for p in local))-2,4):
                if not contains(local,(x,z)) or kind[min(N-1,int(z/CELL)),min(N-1,int(x/CELL))]==5:continue
                if min(math.dist((x,z),p) for p in local)<2:continue
                detailed.append(solid([(x-.32,z-.13),(x+.32,z-.13),(x+.32,z+.13),(x-.32,z+.13)],ground(x,z),.85,PROP))
                prop_count+=1
    for x,z in benches:
        if not (2<x<N*CELL-2 and 2<z<N*CELL-2):continue
        base=ground(x,z)
        for dx in (-.6,.6):
            detailed.append(solid([(x+dx-.09,z-.2),(x+dx+.09,z-.2),(x+dx+.09,z+.2),(x+dx-.09,z+.2)],base,.45,PROP))
        detailed.append(solid([(x-.9,z-.25),(x+.9,z-.25),(x+.9,z+.25),(x-.9,z+.25)],base+.45,.1,PROP,roof_color=0x79614b))
        detailed.append(solid([(x-.9,z+.2),(x+.9,z+.2),(x+.9,z+.29),(x-.9,z+.29)],base+.5,.4,PROP))
        prop_count+=1
    # Inferred garden decoration: no cadastral parcel boundaries are asserted.
    def clear_garden(x,z,radius):
        if not (radius+4<x<N*CELL-radius-4 and radius+4<z<N*CELL-radius-4):return False
        x0=int((x-radius)/CELL);x1=int((x+radius)/CELL)+1
        z0=int((z-radius)/CELL);z1=int((z+radius)/CELL)+1
        cells=kind[z0:z1,x0:x1]
        return bool(np.all((cells==0)|(cells==2)))
    def green_garden(x,z):
        rgb=photo[max(0,int(z/CELL)-1):min(N,int(z/CELL)+2),max(0,int(x/CELL)-1):min(N,int(x/CELL)+2)].astype(np.float32)
        return bool(np.any((rgb[:,:,1]>rgb[:,:,0]*1.07)&(rgb[:,:,1]>rgb[:,:,2]*1.06)&(rgb.mean(axis=2)>35)))
    def street_distance(x,z):
        ix=int(x/CELL);iz=int(z/CELL);r=8
        x0=max(0,ix-r);z0=max(0,iz-r)
        zs,xs=np.where(kind[z0:min(N,iz+r+1),x0:min(N,ix+r+1)]==3)
        return float(np.sqrt(np.min(((xs+x0+.5)*CELL-x)**2+((zs+z0+.5)*CELL-z)**2))) if len(xs) else 100
    garden_plants,garden_walls=garden_layout(garden_houses,clear_garden,green_garden,street_distance=street_distance)
    garden_plants.extend(street_gardens(garden_houses,[(coords,width) for coords,tags,width,style,oid in street_geometry if tags.get('highway') in ('residential','living_street','service')],clear_garden,green_garden,garden_plants))
    garden_walls=boundary_walls(garden_houses,clear_garden,street_distance)
    garden_wall_sections=0
    for coords in garden_walls:
        parts=wall_segments(coords,ground,height=1.05,width=.3,gate=-1,maximum=10)
        detailed.extend(parts);wall_count+=len(parts);garden_wall_sections+=len(parts)
    from .parking import layout as parking_layout
    parked = parking_layout(street_geometry,garden_houses,detailed,garden_plants,kind,CELL,ground)
    detailed.extend(parked)
    # Deterministic forest sprites and occasional trees on open ground; no trees in roads/houses/water.
    trees=[]
    for y in range(3,N-3,4):
        for x in range(3,N-3,4):
            if kind[y,x]==1 and rng.random()<0.70:
                trees.append(((x+rng.random())*CELL,(y+rng.random())*CELL,float(rng.uniform(8,15)),int(rng.integers(0,3))))
            elif kind[y,x]==0 and rng.random()<0.0007:
                trees.append((x*CELL,y*CELL,9.,1))
    trees.extend(garden_plants)
    def bridge_clear(tree):
        x,z=tree[:2]
        for bridge in bridge_metadata:
            path=bridge['path_m'];margin=bridge['width_m']*.5+1.5
            if x<min(p[0] for p in path)-margin or x>max(p[0] for p in path)+margin or z<min(p[1] for p in path)-margin or z>max(p[1] for p in path)+margin:continue
            for a,b in zip(path,path[1:]):
                dx=b[0]-a[0];dz=b[1]-a[1];t=max(0,min(1,((x-a[0])*dx+(z-a[1])*dz)/(dx*dx+dz*dz)))
                if math.hypot(x-a[0]-dx*t,z-a[1]-dz*t)<margin:return False
        return True
    trees=[tree for tree in trees if bridge_clear(tree)]
    # Spawn on a real road nearest the selected village centre.
    river=[]
    for element in osm['elements']:
        t=element.get('tags',{})
        if t.get('waterway')=='river':
            river=[(TO_UTM.transform(p['lon'],p['lat'])[0]-WEST,NORTH-TO_UTM.transform(p['lon'],p['lat'])[1]) for p in element['geometry']];break
    landing_meshes,boat,ferry_route,ferry_metadata=prepare_ferry(river,kind,CELL,ground,street_geometry)
    detailed.extend(landing_meshes);ferry_index=len(detailed);detailed.append(boat)
    fa,fb=tuple(ferry_route[:2]),tuple(ferry_route[2:4])
    corridor=ribbon(fa,fb,10)
    corridor=[(WEST+x,NORTH-z) for x,z in corridor]
    ferry_water=rasterize([({'type':'Polygon','coordinates':[corridor+[corridor[0]]]},1)],out_shape=(N,N),transform=TRANSFORM,fill=0,dtype='uint8')
    height[(ferry_water>0)&(kind==4)]=ferry_route[4]-.45
    def ferry_clear(tree):
        x,z=tree[:2];vx=fb[0]-fa[0];vz=fb[1]-fa[1];t=max(0,min(1,((x-fa[0])*vx+(z-fa[1])*vz)/(vx*vx+vz*vz)))
        return math.hypot(x-fa[0]-vx*t,z-fa[1]-vz*t)>8
    trees=[tree for tree in trees if ferry_clear(tree)]
    cy=(NORTH-CY)/CELL;cx=(CX-WEST)/CELL
    distance=(xx-cx)**2+(yy-cy)**2
    paved=rasterize(spawn_roads,out_shape=(N,N),transform=TRANSFORM,fill=0,dtype='uint8')
    distance[(kind!=3)|(paved==0)]=1e20
    spawn_y,spawn_x=np.unravel_index(distance.argmin(),distance.shape)
    if distance[spawn_y,spawn_x]>200**2:raise RuntimeError('No road near spawn')
    trees=enrich_forest(trees,kind,CELL)
    payload=bytearray(struct.pack('<8sI7dI',b'DCMAP015',N,CELL,WEST,NORTH,LAT,LON,(spawn_x+.5)*CELL,(spawn_y+.5)*CELL,len(trees)))
    if height.max()>655:raise RuntimeError('Elevation out of format range')
    payload+=np.round(height*100).astype('<u2').tobytes()
    # Four bytes per terrain cell: centimetre height + RGB565 colour.
    color[kind==5]=0x8e8d77
    rgb565=(((color>>19)&31)<<11)|(((color>>10)&63)<<5)|((color>>3)&31)
    payload+=rgb565.astype('<u2').tobytes();payload+=kind.tobytes()
    for tree in trees:payload+=struct.pack('<fffI',*tree)
    payload+=struct.pack('<I',len(detailed))
    for geometry in detailed:payload+=geometry
    payload+=struct.pack('<I7f',ferry_index,*ferry_route)
    out=ROOT/'data/sector-01.dcm.gz'
    out_tmp=out.with_suffix(out.suffix+'.tmp')
    with out_tmp.open('wb') as f:
        with gzip.GzipFile(filename='',mode='wb',fileobj=f,mtime=0) as z:z.write(payload)
    out_tmp.replace(out)
    manifest={'license_scope':{'code':'MIT','osm':'ODbL-1.0','dgm':'CC-BY-4.0','combined_map':'ODbL-1.0 for the prepared derivative database; BVV source material and modified contents retain CC-BY-4.0. See MAP-LICENSE.txt and LICENSING.md.'},'format':'DCMAP015','map_id':'sector-01','center_wgs84':[LAT,LON],'extent_m':N*CELL,'play_radius_m':2000,
      'cell_m':CELL,'building_representation':'Bavarian LoD2 surveyed wall/roof surfaces, OSM fallback, DOP roof palettes', 'visual_references':[{'url':'https://www.kirchbau.de/300_datenblatt.php?id=10337','use':'Church silhouette and palette only; no photograph pixels included.'}],'elevation_range_m':[float(height.min()),float(height.max())],
      'bridges':bridge_metadata,'enterable_buildings':interior_metadata,'underpasses':underpasses,'ferry':ferry_metadata,'inferred_boundary_runs':len(garden_walls),'buildings':count,'surveyed_buildings':survey_count,'osm_fallback_buildings':fallback_count,'building_profiles':profile_counts,'inferred_building_uses':inferred_count,'road_meshes':road_count,'wall_sections':wall_count,'decorations':prop_count,'parked_vehicles':len(parked),'vehicle_representation':'Fixed compact CPU-rasterized surfaces from stored parking footprints.','trees':len(trees),'mature_forest_trees':sum(t[3]>=16 for t in trees),'forest_interior_rule':{'minimum_patch_m2':40000,'edge_distance_m':24,'height_m':[20,29.0]},'garden_shrubs':sum(t[3]<6 for t in garden_plants),'garden_trees':sum(t[3]>=6 for t in garden_plants),'garden_wall_sections':garden_wall_sections,'garden_lawn_m2':int(np.count_nonzero(lawns&(kind==2))*CELL*CELL),'woodland_m2':int(np.count_nonzero(kind==1)*CELL*CELL),'woodland_north_m2':int(np.count_nonzero((kind==1)&(yy<cy))*CELL*CELL),'landuse_relations':sum(w['type']=='relation' for w in osm['elements']),'spawn_m':[(spawn_x+.5)*CELL,(spawn_y+.5)*CELL],
      'sources':[{'name':'Bayerische Vermessungsverwaltung LoD2','license':'CC BY 4.0','url':'https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=lod2'},{'name':'Bayerische Vermessungsverwaltung DOP20','license':'CC BY 4.0','url':'https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dop20rgb'},{'name':'Bayerische Vermessungsverwaltung DGM1','license':'CC BY 4.0','url':'https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dgm1'},
                 {'name':'OpenStreetMap contributors','license':'ODbL 1.0','url':'https://www.openstreetmap.org/copyright'}],
      'tiles':[{ 'file':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in tiles],
      'lod2_tiles':[{'file':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in model_paths],'dop_sha256':hashlib.sha256((CACHE/'sector-01-dop20-2m.png').read_bytes()).hexdigest(),'osm_api_queries':osm.get('sources',[]),
      'osm_sha256':hashlib.sha256((CACHE/'osm.json').read_bytes()).hexdigest(),
      'map_sha256':hashlib.sha256(out.read_bytes()).hexdigest(),
      'notes':'DGM1 resampled to 2m. LoD2 surveyed buildings retain wall and roof faces; foundations shifted to the local terrain. OSM adds roads, land cover and buildings missing from LoD2. Roof palette sampled from DOP20 resampled to 2m. Facade details and floor counts are inferred. CityGML and imagery are development inputs only. Runtime uses the compiled map without downloads. Cemetery details, garden vegetation and connected garden boundary walls with access openings are inferred; garden walls do not represent surveyed parcel boundaries. Parked vehicles are inferred decoration, not surveyed traffic. Bridge locations follow OSM; deck heights use local DGM endpoints, while slab thickness, rails, approach spans and piers are approximate. Mapped lower-road corridors are blended below motorway decks. The pedestrian cable ferry, detailed deck and landings are fictional mission additions, with a locally levelled water surface along the route. Road markings, railway sleepers/rails and selected open-door single-room shelters are inferred prepared mission geometry.'}

    manifest_tmp=ROOT/'data/sources.json.tmp'
    manifest_tmp.write_text(json.dumps(manifest,indent=2)+'\n')
    manifest_tmp.replace(ROOT/'data/sources.json')
    print(json.dumps(manifest,indent=2))
