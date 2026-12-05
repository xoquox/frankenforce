"""Prepared deck has a top, a solid underside and open longitudinal approaches."""
import math,struct,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from mapbuilder.bridges import prepare,BRIDGE
from mapbuilder.gardens import boundary_walls
class BridgeTests(unittest.TestCase):
    def test_deck_tracks_end_heights_and_has_bottom_faces(self):
        ground=lambda x,z:5 if z<1 or z>39 else 0
        records,info=prepare([(0,0),(0,40)],4.5,ground,[])
        self.assertAlmostEqual(info['length_m'],40)
        slabs=[r for r in records if struct.unpack_from('<I',r,32)[0]>>16==BRIDGE]
        self.assertGreater(len(slabs),10)
        for r in slabs:
            h=struct.unpack_from('<7f4I',r);count=h[10];offset=44+h[9]*8;up=down=False
            for i in range(count):
                f=struct.unpack_from('<I15f',r,offset+i*64);a,b,c=f[1:4],f[6:9],f[11:14]
                ny=(b[2]-a[2])*(c[0]-a[0])-(b[0]-a[0])*(c[2]-a[2]);up|=ny>0;down|=ny<0
            self.assertTrue(up and down)
    def test_long_boundaries_keep_street_gate_and_respect_obstacles(self):
        house=[(0,0),(12,0),(12,10),(0,10)]
        clear=lambda x,z,r:not(0-r<x<12+r and 0-r<z<10+r)
        roads=lambda x,z:abs(z+6)
        walls=boundary_walls([(house,42)],clear,roads,centre=(6,5))
        self.assertTrue(any(math.dist(*w)>10 for w in walls))
        self.assertEqual(walls,boundary_walls([(house,42)],clear,roads,centre=(6,5)))
        for a,b in walls:
            for i in range(21):
                x=a[0]+(b[0]-a[0])*i/20;z=a[1]+(b[1]-a[1])*i/20
                self.assertTrue(clear(x,z,.6));self.assertGreater(roads(x,z),1.3)
                self.assertFalse(abs(z+3.4)<.1 and abs(x-6)<1.9)
if __name__=='__main__':unittest.main()
