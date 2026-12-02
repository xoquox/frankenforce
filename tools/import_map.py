#!/usr/bin/env python3
"""Reproducible DGM1 + OSM importer. No synthetic elevation fallback."""
import argparse, concurrent.futures, gzip, hashlib, json, math, pathlib, struct, time, urllib.request
import numpy as np
import rasterio
from rasterio.features import rasterize
from rasterio.transform import from_origin
from rasterio.warp import reproject, Resampling
from pyproj import Transformer
from geometry import outline, surfaces
from osm_land import land_code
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
            req = urllib.request.Request(url, headers={'User-Agent':'DeltaCraft/0.1 (local open-source terrain prototype)'})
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
    if not osm.exists() or json.loads(osm.read_text()).get('landuse_schema') != 3:
        from fetch_osm import download_osm
        download_osm()
    return [p for _,p in tiles]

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
    land=[]; roads=[]; buildings=[]; spawn_roads=[]
    for w in osm['elements']:
        tags=w.get('tags',{}); geom=w.get('geometry',[])
        code=land_code(tags)
        if w.get('area'):
            polygons=[[[TO_UTM.transform(*p) for p in ring] for ring in polygon] for polygon in w['area']['coordinates']]
            land.append(({'type':'MultiPolygon','coordinates':polygons},code))
            continue
        if len(geom)<2: continue
        coords=[TO_UTM.transform(p['lon'],p['lat']) for p in geom]
        if 'building' in tags and tags['building']!='no' and len(coords)>3:
            buildings.append((coords,tags,w['id']))
        elif 'highway' in tags or 'railway' in tags or 'waterway' in tags:
            code=4 if 'waterway' in tags else 3
            width=2 if tags.get('highway') in ('path','footway','track','cycleway') else 4
            roads.append(({'type':'LineString','coordinates':coords},code,width))
            if tags.get('highway') in ('residential','living_street','unclassified','tertiary','secondary','primary'):
                spawn_roads.append(({'type':'LineString','coordinates':coords},1))
        elif code is not None and code not in w.get('area_member_codes',[]) and len(coords)>3 and coords[0]==coords[-1]:
            land.append(({'type':'Polygon','coordinates':[coords]},code))
    # Broad field boundaries must not erase separately mapped woodland/water.
    land.sort(key=lambda item: {0:0,2:1,1:2,4:3}[item[1]])
    kind=rasterize(land,out_shape=(N,N),transform=TRANSFORM,fill=0,dtype='uint8')
    for width in (2,4):
        shapes=[(g,c) for g,c,w in roads if w==width]
        if not shapes:continue
        rr=rasterize(shapes,out_shape=(N,N),transform=TRANSFORM,fill=0,dtype='uint8')
        for dy in range(-width//2,width//2+1):
            for dx in range(-width//2,width//2+1):
                shifted=np.roll(rr,(dy,dx),(0,1));kind[shifted>0]=shifted[shifted>0]
    rng=np.random.default_rng(42)
    noise=rng.integers(-10,11,(N,N),dtype=np.int16)
    yy,xx=np.indices((N,N))
    fields=((xx//90+yy//125)%4)
    palette=np.array([[119,133,73],[52,83,47],[138,135,105],[142,137,123],[64,104,121]],dtype=np.int16)
    rgb=palette[kind]+noise[:,:,None]
    rgb[kind==0] += (fields[kind==0,None]-1)*4
    gy,gx=np.gradient(height,CELL)
    shade=np.clip(0.94-gx*0.30+gy*0.36,0.65,1.22)
    rgb=np.clip(rgb*shade[:,:,None],0,255).astype(np.uint32)
    color=(rgb[:,:,0]<<16)|(rgb[:,:,1]<<8)|rgb[:,:,2]
    top=height.copy(); roof=height.copy(); count=0
    detailed=[]
    for coords,tags,osm_id in buildings:
        px=[(x-WEST)/CELL for x,y in coords];py=[(NORTH-y)/CELL for x,y in coords]
        x0=max(0,int(min(px))); x1=min(N,int(max(px))+1)
        y0=max(0,int(min(py))); y1=min(N,int(max(py))+1)
        if x1<=x0 or y1<=y0:continue
        mask=rasterize([({'type':'Polygon','coordinates':[coords]},1)],out_shape=(y1-y0,x1-x0),
                       transform=from_origin(WEST+x0*CELL,NORTH-y0*CELL,CELL,CELL),dtype='uint8').astype(bool)
        if not mask.any():continue
        base=float(np.median(height[y0:y1,x0:x1][mask]))
        try: wall=float(tags.get('height',float(tags.get('building:levels','2'))*3))
        except ValueError:wall=6
        wall=max(3,min(24,wall))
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
        rise=0 if tags.get('roof:shape')=='flat' else min(3.2,half*.48)
        try:faces=surfaces(local,base,base+wall,rise,ux,uz,middle,half)
        except ValueError:
            print('Skipping invalid OSM footprint',osm_id,flush=True);continue
        roof_color=[0x9b6348,0x76584b,0x986a53,0x646360][osm_id%4]
        header=struct.pack('<7f4I',base,base+wall,rise,ux,uz,middle,half,roof_color,osm_id%65536,len(local),len(faces))
        geometry=bytearray(header)
        for x,z in local:geometry+=struct.pack('<2f',x,z)
        for material,a,b,c in faces:geometry+=struct.pack('<I15f',material,*(a+b+c))
        detailed.append(geometry)
        count+=1
    # Deterministic forest sprites and occasional trees on open ground; no trees in roads/houses/water.
    trees=[]
    for y in range(3,N-3,4):
        for x in range(3,N-3,4):
            if kind[y,x]==1 and rng.random()<0.70:
                trees.append(((x+rng.random())*CELL,(y+rng.random())*CELL,float(rng.uniform(8,15)),int(rng.integers(0,3))))
            elif kind[y,x]==0 and rng.random()<0.0007:
                trees.append((x*CELL,y*CELL,9.,1))
    # Spawn on a real road nearest the selected village centre.
    cy=(NORTH-CY)/CELL;cx=(CX-WEST)/CELL
    distance=(xx-cx)**2+(yy-cy)**2
    paved=rasterize(spawn_roads,out_shape=(N,N),transform=TRANSFORM,fill=0,dtype='uint8')
    distance[(kind!=3)|(paved==0)]=1e20
    spawn_y,spawn_x=np.unravel_index(distance.argmin(),distance.shape)
    if distance[spawn_y,spawn_x]>200**2:raise RuntimeError('No road near spawn')
    payload=bytearray(struct.pack('<8sI7dI',b'DCMAP005',N,CELL,WEST,NORTH,LAT,LON,(spawn_x+.5)*CELL,(spawn_y+.5)*CELL,len(trees)))
    if height.max()>655:raise RuntimeError('Elevation out of format range')
    payload+=np.round(height*100).astype('<u2').tobytes()
    # Four bytes per terrain cell: centimetre height + RGB565 colour.
    color[kind==5]=0x8e8d77
    rgb565=(((color>>19)&31)<<11)|(((color>>10)&63)<<5)|((color>>3)&31)
    payload+=rgb565.astype('<u2').tobytes();payload+=kind.tobytes()
    for tree in trees:payload+=struct.pack('<fffI',*tree)
    payload+=struct.pack('<I',len(detailed))
    for geometry in detailed:payload+=geometry
    out=ROOT/'data/stettfeld.dcm.gz'
    out_tmp=out.with_suffix(out.suffix+'.tmp')
    with out_tmp.open('wb') as f:
        with gzip.GzipFile(filename='',mode='wb',fileobj=f,mtime=0) as z:z.write(payload)
    out_tmp.replace(out)
    manifest={'license_scope':{'code':'MIT','osm':'ODbL-1.0','dgm':'CC-BY-4.0','combined_map':'Local output; not included in public source distribution. See LICENSING.md.'},'format':'DCMAP005','center_wgs84':[LAT,LON],'extent_m':N*CELL,'play_radius_m':2000,
      'cell_m':CELL,'building_representation':'OSM outlines, CPU wall and roof surfaces','elevation_range_m':[float(height.min()),float(height.max())],
      'buildings':count,'trees':len(trees),'woodland_m2':int(np.count_nonzero(kind==1)*CELL*CELL),'woodland_north_m2':int(np.count_nonzero((kind==1)&(yy<cy))*CELL*CELL),'landuse_relations':sum(w['type']=='relation' for w in osm['elements']),'spawn_m':[(spawn_x+.5)*CELL,(spawn_y+.5)*CELL],
      'sources':[{'name':'Bayerische Vermessungsverwaltung DGM1','license':'CC BY 4.0','url':'https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dgm1'},
                 {'name':'OpenStreetMap contributors','license':'ODbL 1.0','url':'https://www.openstreetmap.org/copyright'}],
      'tiles':[{ 'file':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in tiles],
      'osm_api_queries':osm.get('sources',[]),
      'osm_sha256':hashlib.sha256((CACHE/'osm.json').read_bytes()).hexdigest(),
      'map_sha256':hashlib.sha256(out.read_bytes()).hexdigest(),
      'notes':'DGM1 resampled to 2m. Exact OSM outlines with compact CPU-rendered walls and oriented gabled roofs; no dense building voxel arrays. OSM roads/landuse. Roofs, heights without tags and vegetation are inferred. OSM multipolygon woodland and water include inner holes. Vegetation density inferred; tree positions are not surveyed.'}
    manifest_tmp=ROOT/'data/sources.json.tmp'
    manifest_tmp.write_text(json.dumps(manifest,indent=2)+'\n')
    manifest_tmp.replace(ROOT/'data/sources.json')
    print(json.dumps(manifest,indent=2))

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--download-only',action='store_true');a=p.parse_args()
    tiles=download()
    if not a.download_only:build(tiles)
