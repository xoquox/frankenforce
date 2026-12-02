"""Read Bavarian CityGML building surfaces into compact CPU triangles."""
import gzip
import math
import xml.etree.ElementTree as ET
import zlib
from .geometry import outline, triangulate
from .village import HOUSE, BARN, GARAGE, CHURCH, TIMBER

NS = {'b':'http://www.opengis.net/citygml/building/1.0', 'g':'http://www.opengis.net/gml',
      'a':'urn:oasis:names:tc:ciq:xsdschema:xAL:2.0'}
SURVEYED = 1 << 15
ROOF_COLORS = [0x9b6348,0x76584b,0x986a53,0x646360,0xb7794f,0x464c51,0xaaa79c,0x777e70]


def polygons(element, surface):
    for polygon in element.findall(f'.//b:{surface}//g:Polygon', NS):
        # Inner courtyards are carried by the ground footprint, not filled triangles.
        text = polygon.findtext('g:exterior/g:LinearRing/g:posList','',NS)
        values = list(map(float,text.split()))
        if len(values)%3 or len(values)<9:
            raise ValueError('Malformed CityGML polygon')
        pts = list(zip(values[::3],values[1::3],values[2::3]))
        if math.dist(pts[0],pts[-1])<.001:pts.pop()
        if polygon.find('g:interior',NS) is not None:
            raise ValueError('CityGML surface with interior ring needs explicit handling')
        yield pts


def surface_triangles(points, material, west, north, floor):
    """Triangulate on the dominant plane and preserve the surveyed outward normal."""
    vertices = [(x-west,y,north-z) for x,z,y in points]
    normal = [sum((a[(i+1)%3]-b[(i+1)%3])*(a[(i+2)%3]+b[(i+2)%3])
                  for a,b in zip(vertices,vertices[1:]+vertices[:1])) for i in range(3)]
    drop = max(range(3),key=lambda i:abs(normal[i]))
    axes = [i for i in range(3) if i!=drop]
    lookup = {(p[axes[0]],p[axes[1]]):p for p in vertices}
    projected = outline(list(lookup))
    if len(projected)<3:return []
    if material==0:
        start = vertices[0]
        edge = max(((p[0]-start[0],p[2]-start[2]) for p in vertices),key=lambda p:p[0]*p[0]+p[1]*p[1])
        length = math.hypot(*edge)
        ux,uz = (edge[0]/length,edge[1]/length) if length>.001 else (1,0)
        uv = lambda p:((p[0]-start[0])*ux+(p[2]-start[2])*uz,p[1]-floor)
    else:
        uv = lambda p:(p[0],p[2])
    faces=[]
    for triangle in triangulate(projected):
        a,b,c = (lookup[p] for p in triangle)
        ab=[b[i]-a[i] for i in range(3)];ac=[c[i]-a[i] for i in range(3)]
        n=[ab[(i+1)%3]*ac[(i+2)%3]-ab[(i+2)%3]*ac[(i+1)%3] for i in range(3)]
        if sum(n[i]*normal[i] for i in range(3))<0:b,c=c,b
        faces.append((material,*(tuple(p)+uv(p) for p in (a,b,c))))
    return faces


def read_buildings(paths, west, north, extent):
    seen=set()
    for path in paths:
        with (gzip.open(path,'rb') if str(path).endswith('.gz') else open(path,'rb')) as stream:
            for _,element in ET.iterparse(stream,events=('end',)):
                if element.tag!='{'+NS['b']+'}Building':continue
                identity=element.get('{'+NS['g']+'}id','')
                if identity in seen:element.clear();continue
                seen.add(identity)
                function=element.findtext('b:function','',NS)
                if not function.startswith(('31001','51009_1610')):element.clear();continue
                grounds=list(polygons(element,'GroundSurface'))
                if len(grounds)!=1:
                    raise ValueError(f'{identity}: expected one ground footprint')
                ground=grounds[0]
                local=outline([(x-west,north-y) for x,y,z in ground])
                if not any(0<=x<extent and 0<=z<extent for x,z in local):element.clear();continue
                floor=min(p[2] for p in ground)
                style=CHURCH if function=='31001_3041' else GARAGE if function in ('31001_2463','31001_2464','31001_2465') else BARN if function.startswith('31001_2') or function.startswith('51009') else HOUSE
                if function=='31001_2000' and element.find('.//a:ThoroughfareName',NS) is not None:style=HOUSE
                walls=list(polygons(element,'WallSurface'))
                faces=[]
                for name,material in (('WallSurface',0),('RoofSurface',1)):
                    for pts in polygons(element,name):faces.extend(surface_triangles(pts,material,west,north,floor))
                if not faces:element.clear();continue
                seed=zlib.crc32(identity.encode())&0xffffffff
                yield {'id':identity,'seed':seed,'function':function,'style':style,'points':local,
                       'base':floor,'faces':faces,'walls':walls,'roof_type':element.findtext('b:roofType','',NS)}
                element.clear()


def roof_palette(rgb):
    r,g,b=rgb
    candidates=(0,1,2,4) if r-g>8 and r-b>16 else range(len(ROOF_COLORS))
    return min(candidates,key=lambda i:sum((a-c)**2 for a,c in zip((r,g,b),((ROOF_COLORS[i]>>16)&255,(ROOF_COLORS[i]>>8)&255,ROOF_COLORS[i]&255))))


def appearance(seed, roof_index, floors=2):
    # Packed without coupling facade choice to roof colour.
    return SURVEYED | (roof_index&7) | (((seed>>4)%8)<<3) | (((seed>>10)%4)<<6) | (((seed>>14)%4)<<8) | ((min(7,max(1,floors))-1)<<10)


def wall_panels(points, west, north, floor, residential=True, vertical_period=None):
    """Place complete window bays on each facade, with a separate calm gable."""
    edge=max(((b[0]-a[0],b[1]-a[1]) for a in points for b in points),key=lambda p:p[0]*p[0]+p[1]*p[1])
    length=math.hypot(*edge)
    if length<.05:return surface_triangles(points,4,west,north,floor)
    ux,un=edge[0]/length,edge[1]/length
    along=lambda p:p[0]*ux+p[1]*un
    low=min(along(p) for p in points);high=max(along(p) for p in points)
    width=high-low
    bottom=min(p[2] for p in points)
    left=max(p[2] for p in points if abs(along(p)-low)<.02)
    right=max(p[2] for p in points if abs(along(p)-high)<.02)
    eaves=min(left,right)
    bays=max(1,int(width/5.6))
    period=vertical_period or (3 if residential else 6)
    storeys=max(1,int((eaves-bottom+.05)/period))
    def clip(upper):
        out=[]
        for a,b in zip(points,points[1:]+points[:1]):
            da=(a[2]-eaves)*(1 if upper else -1)
            db=(b[2]-eaves)*(1 if upper else -1)
            if da>=-.00001:out.append(a)
            if (da<0)!=(db<0):
                t=da/(da-db);out.append(tuple(a[k]+(b[k]-a[k])*t for k in range(3)))
        return out
    lower=clip(False);upper=clip(True)
    faces=[]
    if eaves-bottom>.05:
        for material,*vertices in surface_triangles(lower,0,west,north,floor):
            uv=[]
            for x,y,z,u,v in vertices:
                distance=(x+west)*ux+(north-z)*un-low
                uv.append((x,y,z,distance/width*(bays*5.6 if residential else max(1,int(width/11.2))*11.2),
                           (y-bottom)/(eaves-bottom)*storeys*period))
            faces.append((material,*uv))
    if max(p[2] for p in points)>eaves+.02:
        centre=(low+high)*.5
        from .osm_land import contains
        projected=[(along(p)-centre,p[2]-eaves) for p in upper]
        # Include the frame and reveal in the fit test, so no triangle clips it.
        full_window=residential and all(contains(projected+[projected[0]],p) for p in ((-.64,.28),(.64,.28),(-.64,1.58),(.64,1.58)))
        # A concave notch must not enter the frame, even if its corners fit.
        if full_window:
            for a,b in zip(projected,projected[1:]+projected[:1]):
                enter,leave=0.,1.
                for axis,lo,hi in ((0,-.64,.64),(1,.28,1.58)):
                    delta=b[axis]-a[axis]
                    if abs(delta)<1e-8:
                        if not lo<a[axis]<hi:enter,leave=1.,0.;break
                    else:
                        t,u=sorted(((lo-a[axis])/delta,(hi-a[axis])/delta))
                        enter=max(enter,t);leave=min(leave,u)
                if enter<leave:
                    full_window=False;break
        for _,*vertices in surface_triangles(upper,5 if full_window else 4,west,north,floor):
            faces.append((5 if full_window else 4,*[(x,y,z,(x+west)*ux+(north-z)*un-centre,y-eaves) for x,y,z,u,v in vertices]))
    return faces
