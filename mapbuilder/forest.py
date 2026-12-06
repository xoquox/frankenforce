"""Mature woodland interiors, with low edges and low small woodland patches."""
import math

def interior_mask(kind,cell,minimum_area=40000,edge_distance=24):
    import numpy as np
    from rasterio.features import shapes,rasterize
    forest=kind==1;large=[]
    for geometry,value in shapes(forest.astype('uint8'),mask=forest,connectivity=8):
        def area(ring):return abs(sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(ring,ring[1:])))*.5
        rings=geometry['coordinates'];surface=(area(rings[0])-sum(area(r) for r in rings[1:]))*cell*cell
        if surface>=minimum_area:large.append((geometry,1))
    mask=rasterize(large,out_shape=kind.shape,fill=0,dtype='uint8').astype(bool) if large else np.zeros_like(forest)
    for _ in range(math.ceil(edge_distance/cell)):
        inner=mask.copy();inner[0,:]=inner[-1,:]=False;inner[:,0]=inner[:,-1]=False
        for dy,dx in ((-1,0),(1,0),(0,-1),(0,1),(-1,-1),(-1,1),(1,-1),(1,1)):inner&=np.roll(mask,(dy,dx),(0,1))
        mask=inner
    return mask

def enrich(trees,kind,cell):
    mask=interior_mask(kind,cell);result=[]
    for x,z,height,variant in trees:
        if variant<3 or 16<=variant<=18:
            if mask[min(len(kind)-1,int(z/cell)),min(len(kind)-1,int(x/cell))]:
                seed=(int(x*32)*73856093 ^ int(z*32)*19349663)&0xffffffff
                height=20+(seed%901)/100;variant=16+(variant-16 if variant>=16 else variant)
        result.append((x,z,height,variant))
    return result

def rebuild():
    import gzip,struct,json,hashlib
    import numpy as np
    from pathlib import Path
    root=Path(__file__).resolve().parents[1];path=root/'data/sector-01.dcm.gz';data=gzip.decompress(path.read_bytes())
    if data[:8] not in (b'DCMAP014',b'DCMAP015'):raise ValueError('Prepared DCMAP014/015 required')
    n=struct.unpack_from('<I',data,8)[0];cell=struct.unpack_from('<d',data,12)[0];count=struct.unpack_from('<I',data,68)[0];offset=72+n*n*5
    kind=np.frombuffer(data,dtype='uint8',count=n*n,offset=72+n*n*4).reshape(n,n)
    trees=[struct.unpack_from('<fffI',data,offset+i*16) for i in range(count)];trees=enrich(trees,kind,cell)
    out=bytearray(data[:offset]);out[:8]=b'DCMAP015'
    for tree in trees:out+=struct.pack('<fffI',*tree)
    out+=data[offset+count*16:];temporary=path.with_suffix('.tmp');temporary.write_bytes(gzip.compress(out,compresslevel=9,mtime=0))
    metadata=root/'data/sources.json';info=json.loads(metadata.read_text());info['format']='DCMAP015';info['mature_forest_trees']=sum(t[3]>=16 for t in trees);info['forest_interior_rule']={'minimum_patch_m2':40000,'edge_distance_m':24,'height_m':[20,29.0]};info['map_sha256']=hashlib.sha256(temporary.read_bytes()).hexdigest();temporary.replace(path);metadata.write_text(json.dumps(info,indent=2)+'\n');print(info['mature_forest_trees'],'mature forest trees',info['map_sha256'])
if __name__=='__main__':rebuild()
