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
                faces=[]
                for name,material in (('WallSurface',0),('RoofSurface',1)):
                    for pts in polygons(element,name):faces.extend(surface_triangles(pts,material,west,north,floor))
                if not faces:element.clear();continue
                seed=zlib.crc32(identity.encode())&0xffffffff
                yield {'id':identity,'seed':seed,'function':function,'style':style,'points':local,
                       'base':floor,'faces':faces,'roof_type':element.findtext('b:roofType','',NS)}
                element.clear()


def roof_palette(rgb):
    r,g,b=rgb
    candidates=(0,1,2,4) if r-g>8 and r-b>16 else range(len(ROOF_COLORS))
    return min(candidates,key=lambda i:sum((a-c)**2 for a,c in zip((r,g,b),((ROOF_COLORS[i]>>16)&255,(ROOF_COLORS[i]>>8)&255,ROOF_COLORS[i]&255))))


def appearance(seed, roof_index, floors=2):
    # Packed without coupling facade choice to roof colour.
    return SURVEYED | (roof_index&7) | (((seed>>4)%8)<<3) | (((seed>>10)%4)<<6) | (((seed>>14)%4)<<8) | ((min(7,max(1,floors))-1)<<10)
