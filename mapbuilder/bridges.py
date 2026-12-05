"""Prepared bridge decks with solid undersides and unobstructed lower roads."""
import math
from .village import pack,ribbon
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

def prepare(coords,width,ground,lower_roads,osm_id=TARGET_WAY,railway=False):
    coords=list(coords)
    original_length=sum(math.dist(a,b) for a,b in zip(coords,coords[1:]))
    if 5<original_length<30:
        a,b=coords[0],coords[1];d=math.dist(a,b);start=(a[0]+(a[0]-b[0])*15/d,a[1]+(a[1]-b[1])*15/d)
        a,b=coords[-2],coords[-1];d=math.dist(a,b);end=(b[0]+(b[0]-a[0])*15/d,b[1]+(b[1]-a[1])*15/d)
        coords=[start]+coords+[end]
    lengths=[math.dist(a,b) for a,b in zip(coords,coords[1:])];total=sum(lengths)
    if total<5:return [],{}
    end_a,end_b=ground(*coords[0])+.10,ground(*coords[-1])+.10
    def level(distance):return end_a+(end_b-end_a)*distance/total
    result=[];travel=0;width=max(3.4,width+.4) if railway else max(5.8,width+1.4)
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
    return result,{'osm_way':osm_id,'path_m':coords,'deck_ends_m':[end_a,end_b],'width_m':width,
        'length_m':total,'centre_ground_m':ground(*middle),'deck_construction':'Endpoint-height interpolation; deck thickness, parapets and piers are approximate.'}

def selected(tags,coords):
    return tags.get('bridge')=='yes' and (tags.get('highway') in ('motorway','unclassified') or tags.get('railway')=='rail') and any(math.hypot(x-2048,z-2048)<2050 for x,z in coords)

def intersection(a,b,c,d):
    vx,vz=b[0]-a[0],b[1]-a[1];wx,wz=d[0]-c[0],d[1]-c[1]
    det=vx*wz-vz*wx
    if abs(det)<1e-8:return None
    t=((c[0]-a[0])*wz-(c[1]-a[1])*wx)/det;u=((c[0]-a[0])*vz-(c[1]-a[1])*vx)/det
    return (a[0]+t*vx,a[1]+t*vz) if 0<=t<=1 and 0<=u<=1 else None

def cut_underpasses(height,cell,streets):
    """Lower only mapped crossing corridors; the separate deck retains road height."""
    n=height.shape[0];cuts=[]
    for path,tags,width,style,oid in streets:
        if not selected(tags,path) or not (tags.get('highway')=='motorway' or tags.get('railway')=='rail'):continue
        total=sum(math.dist(a,b) for a,b in zip(path,path[1:]))
        centre=path[len(path)//2];deck=sum(float(height[min(n-1,max(0,int(z/cell))),min(n-1,max(0,int(x/cell)))]) for x,z in (path[0],path[-1]))/2
        for lower,t,lw,ls,lid in streets:
            if lid==oid or t.get('railway') or t.get('highway') in ('motorway','motorway_link') or t.get('bridge')=='yes':continue
            for a,b in zip(path,path[1:]):
                for c,d in zip(lower,lower[1:]):
                    p=intersection(a,b,c,d)
                    if p is None:continue
                    length=math.dist(c,d)
                    if length<1:continue
                    ux=(d[0]-c[0])/length;uz=(d[1]-c[1])/length
                    # Blend the lower road to its existing approaches over 24 metres.
                    for j in range(max(0,int((p[1]-32)/cell)),min(n,int((p[1]+32)/cell)+1)):
                        for i in range(max(0,int((p[0]-32)/cell)),min(n,int((p[0]+32)/cell)+1)):
                            dx=(i+.5)*cell-p[0];dz=(j+.5)*cell-p[1];along=dx*ux+dz*uz;across=abs(dx*uz-dz*ux)
                            if abs(along)>30 or across>lw*.5+3:continue
                            blend=min(1,max(0,(30-abs(along))/12))*min(1,max(0,(lw*.5+3-across)/2))
                            height[j,i]=min(height[j,i],height[j,i]*(1-blend)+(deck-(float(t.get('maxheight',4.45))+.45))*blend)
                    cuts.append({'upper_osm_way':oid,'lower_osm_way':lid,'crossing_m':p,'approximate_clearance_m':float(t.get('maxheight',4.45))})
    return cuts

def tunnel_spans(streets):
    """Derive railway deck sections where a mapped lower path is a tunnel."""
    result=[]
    for path,tags,width,style,oid in streets:
        if tags.get('railway')!='rail' or tags.get('bridge')=='yes':continue
        for lower,t,lw,ls,lid in streets:
            if not t.get('highway') or t.get('tunnel')!='yes':continue
            for a,b in zip(path,path[1:]):
                for c,d in zip(lower,lower[1:]):
                    p=intersection(a,b,c,d)
                    if p is None:continue
                    length=math.dist(a,b)
                    if length<.1:continue
                    ux=(b[0]-a[0])/length;uz=(b[1]-a[1])/length
                    span=[(p[0]-ux*23,p[1]-uz*23),(p[0]+ux*23,p[1]+uz*23)]
                    modified=dict(tags,bridge='yes',derived_tunnel_way=lid)
                    result.append((span,modified,width,style,oid))
    return result

def covers_track(point,spans):
    x,z=point
    for path,tags,width,style,oid in spans:
        a,b=path[0],path[-1];vx=b[0]-a[0];vz=b[1]-a[1];den=vx*vx+vz*vz
        t=((x-a[0])*vx+(z-a[1])*vz)/den
        if 0<=t<=1 and abs((x-a[0])*vz-(z-a[1])*vx)/math.sqrt(den)<1.2:return True
    return False
