#!/usr/bin/env python3
import pathlib,sys,unittest,math
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from mapbuilder.gardens import layout

HOUSE=[(0,0),(12,0),(12,10),(0,10)]

class GardenTests(unittest.TestCase):
    def test_deterministic_and_confined_to_clear_garden(self):
        clear=lambda x,z,r: x-r>13 and x+r<26 and z-r>-5 and z+r<15
        args=([(HOUSE,42)],clear,lambda x,z:True)
        a=layout(*args,centre=(6,5),radius=100)
        self.assertEqual(a,layout(*args,centre=(6,5),radius=100))
        self.assertGreater(len(a[0]),0)
        for x,z,size,variant in a[0]:
            self.assertTrue(clear(x,z,2.2 if variant>=6 else 1.25))
            self.assertIn(variant,(3,4,5,7,8))
        for wall in a[1]:
            self.assertEqual(len(wall),2)
            self.assertLessEqual(math.dist(*wall),6.001)
    def test_roads_and_non_green_ground_remain_empty(self):
        self.assertEqual(layout([(HOUSE,42)],lambda x,z,r:False,lambda x,z:True,centre=(6,5)),([],[]))
        self.assertEqual(layout([(HOUSE,42)],lambda x,z,r:True,lambda x,z:False,centre=(6,5)),([],[]))
    def test_no_distant_or_crowded_vegetation(self):
        a=layout([(HOUSE,42),(HOUSE,42)],lambda x,z,r:True,lambda x,z:True,centre=(6,5))
        for i,p in enumerate(a[0]):
            for q in a[0][i+1:]:self.assertGreater(math.dist(p[:2],q[:2]),3.4)
        self.assertEqual(layout([(HOUSE,42)],lambda x,z,r:True,lambda x,z:True,centre=(2048,2048),radius=100),([],[]))

class FrontGardenTests(unittest.TestCase):
    def test_front_shrub_still_respects_clearance(self):
        clear=lambda x,z,r: x-r>13 and x+r<26 and z-r>-5 and z+r<15
        a=layout([(HOUSE,42)],clear,lambda x,z:True,centre=(6,5),street_distance=lambda x,z:3)
        self.assertGreater(len(a[0]),0)
        for x,z,size,variant in a[0]:self.assertTrue(clear(x,z,.85 if size==1.05 else 2.2 if variant>=6 else 1.25))

class StreetGardenTests(unittest.TestCase):
    def test_sparse_roadside_planting_respects_clearance_and_home_distance(self):
        from mapbuilder.gardens import street_gardens
        roads=[([(0,-8),(12,-8)],5)]
        a=street_gardens([(HOUSE,42)],roads,lambda x,z,r:True,lambda x,z:True,[],centre=(6,5))
        self.assertGreater(len(a),0)
        for x,z,size,variant in a:
            self.assertGreater(abs(z+8),2.5+2.2)
        self.assertEqual(street_gardens([(HOUSE,42)],roads,lambda x,z,r:False,lambda x,z:True,[],centre=(6,5)),[])
        self.assertEqual(street_gardens([],roads,lambda x,z,r:True,lambda x,z:True,[],centre=(6,5)),[])

if __name__=='__main__':unittest.main()
