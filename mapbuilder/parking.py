"""Deterministic inferred parking, prepared before the game is packaged."""
import math
import random
import struct
from .village import pack, ASPHALT, GRAVEL, PAVING

VEHICLE = 11
DIMENSIONS = ((1.78,4.25,1.48),(1.95,4.9,2.15),(2.12,5.8,2.8))


def footprint(x,z,yaw,width,length):
    sa,ca=math.sin(yaw),math.cos(yaw)
    return [(x+sa*a+ca*b,z+ca*a-sa*b)
            for a,b in ((-length/2,-width/2),(-length/2,width/2),
                        (length/2,width/2),(length/2,-width/2))]


def overlaps(a,b,margin=.25):
    """Separating axes for convex vehicle and conservative obstacle footprints."""
    for polygon in (a,b):
        for p,q in zip(polygon,polygon[1:]+polygon[:1]):
            ux,uz=-(q[1]-p[1]),q[0]-p[0]
            length=math.hypot(ux,uz)
            if not length:continue
            aa=[x*ux+z*uz for x,z in a];bb=[x*ux+z*uz for x,z in b]
            if max(aa)+margin*length < min(bb) or max(bb)+margin*length < min(aa):return False
    return True


def layout(streets,houses,geometry,plants,kind,cell,ground):
    rng=random.Random(741893)
    obstacles=[]
    for data in geometry:
        header=struct.unpack_from('<7f4I',data)
        if header[8]>>16 in (ASPHALT,GRAVEL,PAVING):continue
        points=[struct.unpack_from('<2f',data,44+i*8) for i in range(header[9])]
        x0=min(p[0] for p in points);x1=max(p[0] for p in points)
        z0=min(p[1] for p in points);z1=max(p[1] for p in points)
        obstacles.append([(x0,z0),(x1,z0),(x1,z1),(x0,z1)])
    centers=[(sum(x for x,z in points)/len(points),sum(z for x,z in points)/len(points)) for points,seed in houses]
    candidates=[]
    for coords,tags,width,style,oid in streets:
        if tags.get('highway') not in ('residential','living_street','service','unclassified'):continue
        for a,b in zip(coords,coords[1:]):
            length=math.hypot(b[0]-a[0],b[1]-a[1])
            if length<6:continue
            ux,uz=(b[0]-a[0])/length,(b[1]-a[1])/length
            for step in range(int(length/18)+1):
                t=(step+.5)/(int(length/18)+1)
                for side in (-1,1):
                    for driveway in (False,True):
                        offset=width/2+(6.0 if driveway else 1.5)
                        x=a[0]+(b[0]-a[0])*t+uz*side*offset
                        z=a[1]+(b[1]-a[1])*t-ux*side*offset
                        yaw=math.atan2(ux,uz)+(math.pi/2 if driveway else 0)
                        candidates.append((x,z,yaw,driveway))
    rng.shuffle(candidates)
    placed=[];records=[]
    for x,z,yaw,driveway in candidates:
        if len(placed)>=85:break
        if not any((x-hx)**2+(z-hz)**2<24**2 for hx,hz in centers):continue
        choice=rng.random();vehicle=0 if choice<.66 else 1 if choice<.90 else 2
        w,length,height=DIMENSIONS[vehicle]
        yaw+=math.pi*rng.randrange(2)
        points=footprint(x,z,yaw,w,length)
        if any(overlaps(points,p) for p in obstacles+placed):continue
        if any((x-px)**2+(z-pz)**2 < (length/2+size*.35+.3)**2 for px,pz,size,variant in plants):continue
        # Sample the entire footprint, preserving roads, water and woodland.
        good=True;levels=[]
        sa,ca=math.sin(yaw),math.cos(yaw)
        for along in range(int(length/.4)+2):
            for across in range(int(w/.4)+2):
                a=-length/2+length*along/(int(length/.4)+1)
                b=-w/2+w*across/(int(w/.4)+1)
                px,pz=x+sa*a+ca*b,z+ca*a-sa*b
                ix,iz=int(px/cell),int(pz/cell)
                if ix<1 or iz<1 or ix>=kind.shape[1]-1 or iz>=kind.shape[0]-1 or kind[iz,ix] not in (0,2):
                    good=False;break
                levels.append(ground(px,pz))
            if not good:break
        if not good or max(levels)-min(levels)>.42:continue
        base=sum(levels)/len(levels)
        variant=(VEHICLE<<16)|vehicle*3+rng.randrange(3)
        records.append(pack(points,base,base+height,0,sa,ca,0,w/2,0,variant,[]))
        placed.append(points)
    return records
