"""Compact CPU geometry and inferred profiles for rural OSM features."""
import math
import struct
from .geometry import outline, surfaces

HOUSE, BARN, GARAGE, CHURCH, WALL, ASPHALT, GRAVEL, PAVING, TIMBER, TOWER, PROP = range(11)


def building_profile(tags, area):
    kind = tags.get('building', 'yes')
    inferred = False
    if kind in ('church', 'chapel', 'cathedral'):
        style, height = CHURCH, 10.5 if kind != 'chapel' else 4.5
    elif kind in ('garage', 'garages', 'shed', 'allotment_house', 'cabin'):
        style, height = GARAGE, 2.8
    elif kind in ('barn', 'farm_auxiliary', 'stable', 'cowshed', 'warehouse', 'industrial'):
        style, height = BARN, 5.2
    elif kind == 'yes' and not any(k.startswith('addr:') for k in tags) and 'building:levels' not in tags:
        # Unclassified outbuildings are estimates, never surveyed building uses.
        style, height = (GARAGE, 2.8) if area < 45 else (BARN, 5.2) if area > 240 else (HOUSE, 6.0)
        inferred = True
    else:
        style, height = HOUSE, 6.0
    try:
        height = float(tags['height'].replace(' m', '')) if 'height' in tags else float(tags['building:levels']) * 3 if 'building:levels' in tags else height
    except (ValueError, TypeError):
        pass
    return style, max(2.2, min(32, height)), inferred


def road_profile(tags):
    highway = tags.get('highway')
    if highway in (None, 'steps', 'construction', 'proposed'):
        return None
    default = {'motorway': 9, 'primary': 7, 'secondary': 6.5, 'tertiary': 6,
               'residential': 5.2, 'living_street': 4.5, 'unclassified': 4.5,
               'service': 3.2, 'track': 2.8, 'path': 1.3, 'footway': 1.5, 'cycleway': 2}.get(highway, 4)
    try:
        width = float(tags.get('width', default).replace(' m', '')) if isinstance(tags.get('width', default), str) else default
    except ValueError:
        width = default
    surface = tags.get('surface', '')
    style = GRAVEL if surface in ('gravel', 'fine_gravel', 'ground', 'dirt', 'earth', 'grass', 'unpaved', 'compacted') or (not surface and highway in ('track', 'path')) else PAVING if surface in ('paving_stones', 'cobblestone', 'sett') else ASPHALT
    return max(.8, min(14, width)), style


def pack(points, base, eaves, rise, ux, uz, middle, half, color, variant, faces):
    data = bytearray(struct.pack('<7f4I', base, eaves, rise, ux, uz, middle, half, color, variant, len(points), len(faces)))
    for p in points:
        data += struct.pack('<2f', *p)
    for material, a, b, c in faces:
        data += struct.pack('<I15f', material, *(a + b + c))
    return data


def solid(points, base, height, style, seed=0, rise=0, roof_color=0x646360):
    points = outline(points)
    edges = [(b[0]-a[0], b[1]-a[1]) for a, b in zip(points, points[1:]+points[:1])]
    ux, uz = max(edges, key=lambda e: e[0]*e[0]+e[1]*e[1])
    length = math.hypot(ux, uz); ux /= length; uz /= length
    across = [-x*uz+z*ux for x,z in points]
    middle = (min(across)+max(across))*.5
    half = max(.1, (max(across)-min(across))*.5)
    faces = surfaces(points, base, base+height, rise, ux, uz, middle, half)
    return pack(points, base, base+height, rise, ux, uz, middle, half, roof_color, (style << 16) | (seed & 65535), faces)


def ribbon(a, b, width):
    length = math.dist(a,b)
    if length < .01:
        return []
    nx, nz = -(b[1]-a[1])/length*width*.5, (b[0]-a[0])/length*width*.5
    return [(a[0]+nx,a[1]+nz),(a[0]-nx,a[1]-nz),(b[0]-nx,b[1]-nz),(b[0]+nx,b[1]+nz)]


def road_mesh(a, b, width, style, ground, color=None, lift=.08,markings=False,seed=0,chainage=0):
    """Two metre subdivisions follow the heightfield; strip edges stay sub-cell precise."""
    length = math.dist(a,b)
    if length < .05:
        return None
    points = ribbon(a,b,width)
    steps = max(1, math.ceil(length/2))
    nx, nz = -(b[1]-a[1])/length, (b[0]-a[0])/length
    faces = []
    low, high = 1e9, -1e9
    for i in range(steps):
        quad = []
        for t, side in ((i/steps,-1),(i/steps,1),((i+1)/steps,1),((i+1)/steps,-1)):
            x = a[0]+(b[0]-a[0])*t+nx*width*.5*side
            z = a[1]+(b[1]-a[1])*t+nz*width*.5*side
            y = ground(x,z)+lift
            low, high = min(low,y), max(high,y)
            quad.append((x,y,z, side*width*.5, chainage+t*length))
        for j,k,l in ((0,1,2),(0,2,3)):
            faces.append((3,quad[j],quad[k],quad[l]))
    color = color if color is not None else {ASPHALT:0x55595b,GRAVEL:0xada18b,PAVING:0x9b998e}[style]
    return pack(points, low, high, 0, 1, 0, 0, width*.5, color, (style<<16)|(int(markings))|((seed&63)<<2), faces)


def wall_segments(coords, ground, height=1.1, width=.35, gate=0,maximum=6):
    """Thin solid walls. An optional opening preserves access to enclosed areas."""
    result=[]
    for index,(a,b) in enumerate(zip(coords,coords[1:])):
        length=math.dist(a,b)
        if length < .05: continue
        spans=[(0,1)]
        if index==gate:
            gap=min(.4,1.8/length)
            spans=[(0,.5-gap),(.5+gap,1)]
        for start,end in spans:
            steps=max(1,math.ceil(length*(end-start)/maximum))
            for i in range(steps):
                t=start+(end-start)*i/steps;u=start+(end-start)*(i+1)/steps
                p=(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t)
                q=(a[0]+(b[0]-a[0])*u,a[1]+(b[1]-a[1])*u)
                result.append(solid(ribbon(p,q,width),min(ground(*p),ground(*q))-.05,height,WALL))
    return result


def spire(points, base, height, seed=0):
    points=outline(points)
    cx=sum(x for x,z in points)/len(points);cz=sum(z for x,z in points)/len(points)
    faces=[]
    for a,b in zip(points,points[1:]+points[:1]):
        faces.append((1,(a[0],base,a[1],0,0),(cx,base+height,cz,0,height),(b[0],base,b[1],math.dist(a,b),0)))
    return pack(points,base,base,height,1,0,cz,max(.1,(max(z for x,z in points)-min(z for x,z in points))*.5),0x454b50,(TOWER<<16)|(seed&65535),faces)


def segments(coords, maximum=20):
    """Split polylines without changing endpoints or extending their mapped course."""
    for a,b in zip(coords,coords[1:]):
        steps=max(1,math.ceil(math.dist(a,b)/maximum))
        for i in range(steps):
            yield tuple(a[k]+(b[k]-a[k])*i/steps for k in (0,1)), tuple(a[k]+(b[k]-a[k])*(i+1)/steps for k in (0,1))
