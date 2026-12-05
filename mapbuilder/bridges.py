"""Prepared bridge decks with solid undersides and unobstructed lower roads."""
import math
from .village import pack,ribbon,solid,PROP
BRIDGE=12
TARGET_WAY=31395371

def box(points,heights,thickness=.45):
    faces=[]
    top=[(x,y,z,0,0) for (x,z),y in zip(points,heights)]
    bottom=[(x,y-thickness,z,0,0) for (x,z),y in zip(points,heights)]
    def tri(a,b,c,color,up=None):
        nx=(b[1]-a[1])*(c[2]-a[2])-(b[2]-a[2])*(c[1]-a[1]);ny=(b[2]-a[2])*(c[0]-a[0])-(b[0]-a[0])*(c[2]-a[2]);nz=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
        if up is not None and (ny>0)!=up:b,c=c,b
        faces.append((0x01000000|color,a,b,c))
    for a,b,c in ((0,1,2),(0,2,3)):
        tri(top[a],top[b],top[c],0x53595b,True);tri(bottom[a],bottom[b],bottom[c],0x99978c,False)
    center=tuple(sum(p[i] for p in top+bottom)/8 for i in range(3))
    for i in range(4):
        j=(i+1)%4
        for a,b,c in ((bottom[i],bottom[j],top[j]),(bottom[i],top[j],top[i])):
            # Orient side faces outward from the slab centre.
            ab=[b[k]-a[k] for k in range(3)];ac=[c[k]-a[k] for k in range(3)]
            n=(ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0])
            if sum(n[k]*((a[k]+b[k]+c[k])/3-center[k]) for k in range(3))<0:b,c=c,b
            tri(a,b,c,0xaaa79a)
    return pack(points,min(heights)-thickness,max(heights),0,1,0,0,1,0x53595b,BRIDGE<<16,faces)

def prepare(coords,width,ground,lower_roads):
    lengths=[math.dist(a,b) for a,b in zip(coords,coords[1:])];total=sum(lengths)
    if total<5:return [],{}
    end_a,end_b=ground(*coords[0])+.10,ground(*coords[-1])+.10
    def level(distance):return end_a+(end_b-end_a)*distance/total
    result=[];travel=0;width=max(5.8,width+1.4)
    def road_clear(x,z):
        for path,road_width in lower_roads:
            for a,b in zip(path,path[1:]):
                vx=b[0]-a[0];vz=b[1]-a[1];d=vx*vx+vz*vz
                t=max(0,min(1,((x-a[0])*vx+(z-a[1])*vz)/d)) if d else 0
                if math.hypot(x-a[0]-vx*t,z-a[1]-vz*t)<road_width*.5+2:return False
        return True
    for a,b,length in zip(coords,coords[1:],lengths):
        n=max(1,math.ceil(length/6));nx=-(b[1]-a[1])/length;nz=(b[0]-a[0])/length
        for i in range(n):
            ta=i/n;tb=(i+1)/n;p=tuple(a[k]+(b[k]-a[k])*ta for k in range(2));q=tuple(a[k]+(b[k]-a[k])*tb for k in range(2))
            lo=level(travel+length*ta);hi=level(travel+length*tb)
            result.append(box(ribbon(p,q,width),[lo,lo,hi,hi]))
            for side in (-1,1):
                offset=side*(width*.5-.15)
                rail=ribbon((p[0]+nx*offset,p[1]+nz*offset),(q[0]+nx*offset,q[1]+nz*offset),.27)
                # Raised coping follows the bridge slope and leaves both ends open.
                result.append(box(rail,[lo+.85,lo+.85,hi+.85,hi+.85],thickness=.85))
        for t in (.35,.65):
            distance=travel+length*t;x=a[0]+(b[0]-a[0])*t;z=a[1]+(b[1]-a[1])*t
            if .15*total<distance<.85*total and road_clear(x,z) and level(distance)-ground(x,z)>2.2:
                for side in (-1,1):
                    px=x+nx*side*(width*.5-.6);pz=z+nz*side*(width*.5-.6);base=ground(px,pz)
                    top=level(distance)-.45
                    result.append(box([(px-.4,pz-.4),(px+.4,pz-.4),(px+.4,pz+.4),(px-.4,pz+.4)],[top]*4,thickness=max(.1,top-base)))
        travel+=length
    middle=coords[len(coords)//2]
    return result,{'osm_way':TARGET_WAY,'path_m':coords,'deck_ends_m':[end_a,end_b],'width_m':width,
        'length_m':total,'centre_ground_m':ground(*middle),'deck_construction':'Endpoint-height interpolation; deck thickness, parapets and piers are approximate.'}
