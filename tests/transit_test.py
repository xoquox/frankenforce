"""Prepared shelters have real openings; rail and road detail retains world scale."""
import math,struct,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from mapbuilder.interiors import prepare
from mapbuilder.railway import geometry
from mapbuilder.village import solid,road_mesh,HOUSE,ASPHALT

def faces(record):
    h=struct.unpack_from('<7f4I',record);offset=44+h[9]*8
    for k in range(h[10]):
        f=struct.unpack_from('<I15f',record,offset+k*64)
        yield f[0],f[1:4],f[6:9],f[11:14]
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def obstructed(record,origin,direction,length):
    for material,a,b,c in faces(record):
        edge1=sub(b,a);edge2=sub(c,a);p=cross(direction,edge2);det=dot(edge1,p)
        if abs(det)<1e-8:continue
        t=sub(origin,a);u=dot(t,p)/det;q=cross(t,edge1);v=dot(direction,q)/det;distance=dot(edge2,q)/det
        if 0<=u<=1 and 0<=v and u+v<=1 and .001<distance<length:return True
    return False
class TransitTests(unittest.TestCase):
    def test_shelter_door_is_open_and_lintel_and_walls_are_solid(self):
        data=[solid([(2045,2045),(2055,2045),(2055,2053),(2045,2053)],0,3,HOUSE)]
        info=prepare(data,lambda x,z:0);self.assertEqual(len(info),1)
        self.assertFalse(obstructed(data[0],(2050,1.4,2047),(0,0,-1),4))
        self.assertTrue(obstructed(data[0],(2047,1.4,2047),(0,0,-1),4))
        self.assertTrue(obstructed(data[0],(2050,2.5,2047),(0,0,-1),4))
        self.assertTrue(obstructed(data[0],(2050,1.4,2047),(0,-1,0),2))
    def test_surveyed_shelter_keeps_the_pitched_roof_silhouette(self):
        model=bytearray(solid([(2045,2045),(2055,2045),(2055,2053),(2045,2053)],0,3,HOUSE,rise=2))
        struct.pack_into('<2f',model,4,5,0)
        struct.pack_into('<I',model,32,0x8000)
        records=[bytes(model)];self.assertEqual(len(prepare(records,lambda x,z:0)),1)
        self.assertFalse(obstructed(records[0],(2043,4.5,2045.5),(1,0,0),6))
        self.assertTrue(obstructed(records[0],(2043,4.5,2049),(1,0,0),6))
    def test_track_has_standard_gauge_and_separate_sleepers(self):
        data=geometry((0,0),(0,20),lambda x,z:0)
        rails=[f for f in faces(data) if f[0]==0x01a0a19a]
        xs=[v[0] for f in rails for v in f[1:]]
        self.assertAlmostEqual(max(xs),.7175+.075/2,places=5)
        self.assertAlmostEqual(min(xs),-.7175-.075/2,places=5)
        self.assertGreater(sum(f[0]==0x01514b3d for f in faces(data)),20)
    def test_marked_road_carries_local_width_and_continuous_chainage(self):
        data=road_mesh((0,0),(0,20),6.5,ASPHALT,lambda x,z:0,markings=True,chainage=80)
        h=struct.unpack_from('<7f4I',data);self.assertEqual(h[8]&1,1);self.assertAlmostEqual(h[6],3.25)
        offset=44+h[9]*8;uv=[]
        for k in range(h[10]):
            f=struct.unpack_from('<I15f',data,offset+k*64)
            uv.extend((f[4:6],f[9:11],f[14:16]))
        self.assertEqual(min(v for u,v in uv),80);self.assertEqual(max(v for u,v in uv),100)
if __name__=='__main__':unittest.main()
