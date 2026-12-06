"""Selected mission shelters with physical door openings and simple interiors."""
import math,struct
from .geometry import outline,triangulate
from .village import pack
INTERIOR=14

def prepare(records,ground):
    candidates=[]
    for index,data in enumerate(records):
        h=struct.unpack_from('<7f4I',data)
        if h[8]>>16 not in (0,1,2,8) or h[9]>12 or not 2.4<h[1]-h[0]<6:continue
        points=outline([struct.unpack_from('<2f',data,44+k*8) for k in range(h[9])])
        area=abs(sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(points,points[1:]+points[:1])))*.5
        if not 22<area<150:continue
        x=sum(p[0] for p in points)/len(points);z=sum(p[1] for p in points)/len(points)
        if math.hypot(x-2048,z-2048)>1960:continue
        candidates.append((index,h,points,x,z))
    chosen=set();metadata=[]
    for anchor in ((1370,3550),(1200,3300),(950,2960),(2055,2055),(2150,1940),(1900,2100)):
        pool=[c for c in candidates if c[0] not in chosen]
        if not pool:break
        index,h,points,cx,cz=min(pool,key=lambda c:math.hypot(c[3]-anchor[0],c[4]-anchor[1]))
        if math.hypot(cx-anchor[0],cz-anchor[1])>220:continue
        edges=list(zip(points,points[1:]+points[:1]));edge=max(range(len(edges)),key=lambda i:math.dist(*edges[i]))
        faces=[];base=h[0]+.025
        original=[];offset=44+h[9]*8
        for k in range(h[10]):
            f=struct.unpack_from('<I15f',records[index],offset+k*64)
            original.append((f[0],tuple(f[1:6]),tuple(f[6:11]),tuple(f[11:16])))
        roof_heights=[v[1] for material,*vertices in original if material==1 for v in vertices]
        eaves=min(roof_heights) if roof_heights else h[1]
        def tri(material,a,b,c):
            faces.append((material,a,b,c));faces.append((0x01948b76 if material==0 else 0x017a7b6d if material in (1,2,4,5) else material,a,c,b))
        def wall(a,b,low,high):
            length=math.dist(a,b)
            if length<.01 or high<=low:return
            p=(a[0],low,a[1],0,0);q=(b[0],low,b[1],length,0);r=(b[0],high,b[1],length,high-base);t=(a[0],high,a[1],0,high-base)
            tri(0,p,t,r);tri(0,p,r,q)
        door=None
        for i,(a,b) in enumerate(edges):
            if i==edge:
                length=math.dist(a,b);gap=min(.23,.72/length)
                p=tuple(a[k]+(b[k]-a[k])*(.5-gap) for k in range(2));q=tuple(a[k]+(b[k]-a[k])*(.5+gap) for k in range(2))
                wall(a,p,base,eaves);wall(q,b,base,eaves);wall(p,q,base+2.18,eaves)
                mid=((p[0]+q[0])*.5,(p[1]+q[1])*.5);nx=(b[1]-a[1])/length;nz=-(b[0]-a[0])/length
                door={'point_m':mid,'outward':[nx,nz],'width_m':math.dist(p,q),'height_m':2.18}
            else:wall(a,b,base,eaves)
        for a,b,c in triangulate(points):
            tri(0x017a7563,(a[0],base,a[1],0,0),(c[0],base,c[1],0,0),(b[0],base,b[1],0,0))
        # Preserve the surveyed roof, including its silhouette and sloped ceiling.
        for material,a,b,c in original:
            if material in (1,2,4,5):tri(material,a,b,c)
            elif material==0:
                polygon=[]
                for p,q in zip((a,b,c),(b,c,a)):
                    if p[1]>=eaves-.001:polygon.append(p)
                    if (p[1]<eaves)!=(q[1]<eaves):
                        t=(eaves-p[1])/(q[1]-p[1]);polygon.append(tuple(p[k]+(q[k]-p[k])*t for k in range(5)))
                for k in range(1,len(polygon)-1):tri(0,polygon[0],polygon[k],polygon[k+1])
        records[index]=pack(points,h[0],h[1],h[2],h[3],h[4],h[5],h[6],h[7],(INTERIOR<<16)|(h[8]&65535),faces)
        chosen.add(index);metadata.append({'building_index':index,'centre_m':[cx,cz],'floor_m':base,'door':door,'interior':'Inferred single-room mission shelter; door and room are fictional.'})
    return metadata

def repaint_prepared_map():
    """Refresh prepared shelter interior colours without raw data or downloads."""
    import gzip,hashlib,json
    from pathlib import Path
    root=Path(__file__).resolve().parents[1];path=root/'data/stettfeld.dcm.gz';data=bytearray(gzip.decompress(path.read_bytes()))
    if data[:8] not in (b'DCMAP014',b'DCMAP015'):raise ValueError('Prepared shelter map required')
    n=struct.unpack_from('<I',data,8)[0];trees=struct.unpack_from('<I',data,68)[0];offset=72+n*n*5+trees*16;count=struct.unpack_from('<I',data,offset)[0];offset+=4
    for _ in range(count):
        h=struct.unpack_from('<7f4I',data,offset);start=offset+44+h[9]*8
        if h[8]>>16==INTERIOR:
            for i in range(1,h[10],2):
                material=struct.unpack_from('<I',data,start+(i-1)*64)[0]
                if material==0 or material in (1,2,4,5):struct.pack_into('<I',data,start+i*64,0x01948b76 if material==0 else 0x017a7b6d)
        offset=start+h[10]*64
    if offset+32!=len(data):raise ValueError('Unexpected prepared map trailer')
    target=path.with_suffix('.tmp');target.write_bytes(gzip.compress(data,compresslevel=9,mtime=0));digest=hashlib.sha256(target.read_bytes()).hexdigest()
    metadata=root/'data/sources.json';info=json.loads(metadata.read_text());info['map_sha256']=digest;target.replace(path)
    temp=metadata.with_suffix('.tmp');temp.write_text(json.dumps(info,indent=2)+'\n');temp.replace(metadata);print('Prepared shelter interiors',digest)
if __name__=='__main__':repaint_prepared_map()
