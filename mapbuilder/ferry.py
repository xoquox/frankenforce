"""Fictional cable ferry, prepared landing geometry and short access paths."""
import math,struct
from .bridges import box
from .village import ribbon

def nearest(point,roads):
    best=(1e9,None)
    for path,tags,w,s,oid in roads:
        if tags.get('highway') in ('motorway','motorway_link') or tags.get('bridge')=='yes':continue
        for a,b in zip(path,path[1:]):
            vx=b[0]-a[0];vz=b[1]-a[1];den=vx*vx+vz*vz
            t=max(0,min(1,((point[0]-a[0])*vx+(point[1]-a[1])*vz)/den)) if den else 0
            q=(a[0]+vx*t,a[1]+vz*t);d=math.dist(point,q)
            if d<best[0]:best=d,q
    return best

def prepare(river,kind,cell,ground,roads):
    n=len(kind)
    def wet(x,z):return 0<=x<n*cell and 0<=z<n*cell and kind[int(z/cell),int(x/cell)]==4
    candidates=[]
    for a,b in zip(river,river[1:]):
        length=math.dist(a,b)
        if length<1:continue
        ux=-(b[1]-a[1])/length;uz=(b[0]-a[0])/length
        for k in range(max(1,int(length/15))):
            t=(k+.5)/max(1,int(length/15));x=a[0]+(b[0]-a[0])*t;z=a[1]+(b[1]-a[1])*t
            if math.hypot(x-2048,z-2048)>1650 or not wet(x,z):continue
            ends=[]
            for side in (-1,1):
                distance=0
                while distance<180 and wet(x+ux*side*distance,z+uz*side*distance):distance+=1
                ends.append((x+ux*side*(distance+3),z+uz*side*(distance+3)))
            if not 35<math.dist(*ends)<240:continue
            access=[nearest(q,roads) for q in ends]
            if max(d for d,q in access)>100:continue
            level=ground(x,z)+.45
            if max(abs(ground(*q)-level) for q in ends)>2.5:continue
            candidates.append((max(d for d,q in access)+sum(d for d,q in access)*.2,ends,access,level))
    if not candidates:raise RuntimeError('No accessible river ferry site found')
    _,ends,access,level=min(candidates,key=lambda x:x[0]);a,b=ends;distance=math.dist(a,b);ux=(b[0]-a[0])/distance;uz=(b[1]-a[1])/distance
    result=[]
    for endpoint,(d,road) in zip(ends,access):
        p=(endpoint[0]-ux*3,endpoint[1]-uz*3);q=(endpoint[0]+ux*3,endpoint[1]+uz*3)
        result.append(box(ribbon(p,q,5),[level]*4,.5))
        # Short ramps connect the prepared landing to the local path network.
        for k in range(max(1,math.ceil(d/4))):
            steps=max(1,math.ceil(d/4));p=tuple(endpoint[i]+(road[i]-endpoint[i])*k/steps for i in range(2));q=tuple(endpoint[i]+(road[i]-endpoint[i])*(k+1)/steps for i in range(2))
            h1=level+(ground(*road)+.08-level)*k/steps;h2=level+(ground(*road)+.08-level)*(k+1)/steps
            result.append(box(ribbon(p,q,2),[h1,h1,h2,h2],.25))
    # Cable is offset from the deck centre, above the passengers.
    nx=-uz;nz=ux
    for endpoint in ends:
        x=endpoint[0]+nx*2;z=endpoint[1]+nz*2
        result.append(box([(x-.12,z-.12),(x+.12,z-.12),(x+.12,z+.12),(x-.12,z+.12)],[level+3]*4,3))
    ca=(a[0]+nx*2,a[1]+nz*2);cb=(b[0]+nx*2,b[1]+nz*2)
    result.append(box(ribbon(ca,cb,.045),[level+2.7]*4,.045))
    # The moving deck is indexed across its complete route by the runtime.
    centre=(a[0]+ux*5,a[1]+uz*5);p=(centre[0]-ux*2.5,centre[1]-uz*2.5);q=(centre[0]+ux*2.5,centre[1]+uz*2.5)
    boat=bytearray(box(ribbon(p,q,3.8),[level]*4,.48));struct.pack_into('<I',boat,32,13<<16)
    def tint(record,color):
        data=bytearray(record);count=struct.unpack_from('<I',data,40)[0];points=struct.unpack_from('<I',data,36)[0]
        for face in range(count):struct.pack_into('<I',data,44+points*8+face*64,0x01000000|color)
        return data
    def add(part,color):
        part=tint(part,color);points=struct.unpack_from('<I',part,36)[0]
        count=struct.unpack_from('<I',boat,40)[0];extra=struct.unpack_from('<I',part,40)[0]
        boat.extend(part[44+points*8:]);struct.pack_into('<I',boat,40,count+extra)
    boat=tint(boat,0x3e5b58)
    # Wooden deck strips and a painted hull keep the passenger platform readable.
    for i in range(14):
        offset=(i-6.5)*.255
        pa=(p[0]+nx*offset,p[1]+nz*offset);qa=(q[0]+nx*offset,q[1]+nz*offset)
        add(box(ribbon(pa,qa,.244),[level+.018]*4,.025),(0x938263,0x88785b,0x9b8968)[i%3])
    for side in (-1,1):
        for t in (0,.25,.5,.75,1):
            x=p[0]+(q[0]-p[0])*t+nx*side*1.78;z=p[1]+(q[1]-p[1])*t+nz*side*1.78
            add(box([(x-.055,z-.055),(x+.055,z-.055),(x+.055,z+.055),(x-.055,z+.055)],[level+1.02]*4,1.02),0xaeb4a3)
        pa=(p[0]+nx*side*1.78,p[1]+nz*side*1.78);qa=(q[0]+nx*side*1.78,q[1]+nz*side*1.78)
        for lift in (.48,1.02):add(box(ribbon(pa,qa,.07),[level+lift]*4,.07),0xb9bca9)
        for t in (.08,.92):
            x=p[0]+(q[0]-p[0])*t+nx*side*1.46;z=p[1]+(q[1]-p[1])*t+nz*side*1.46
            add(box([(x-.11,z-.11),(x+.11,z-.11),(x+.11,z+.11),(x-.11,z+.11)],[level+.30]*4,.30),0x474e49)
    # A compact rope-drive cabinet and a rescue marker sit outside the walkway.
    x=centre[0]+nx*1.42;z=centre[1]+nz*1.42
    add(box([(x-.23,z-.23),(x+.23,z-.23),(x+.23,z+.23),(x-.23,z+.23)],[level+.73]*4,.73),0x6a7660)
    add(box([(x-.14,z-.15),(x+.14,z-.15),(x+.14,z+.15),(x-.14,z+.15)],[level+.84]*4,.11),0xaeb1a0)
    x=centre[0]-nx*1.80;z=centre[1]-nz*1.80
    add(box([(x-.12,z-.05),(x+.12,z-.05),(x+.12,z+.05),(x-.12,z+.05)],[level+.79]*4,.28),0xd8a05b)
    struct.pack_into('<f',boat,4,level+1.02)
    route=[a[0]+ux*5,a[1]+uz*5,b[0]-ux*5,b[1]-uz*5,level,3.8,5]
    return result,bytes(boat),route,{'fictional':True,'landing_points_m':ends,'access_path_distance_m':[d for d,q in access],'cable_ferry_route':route,'description':'Fictional pedestrian cable ferry; not an existing transport service.'}
