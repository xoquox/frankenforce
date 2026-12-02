#!/usr/bin/env python3
import pathlib,sys,unittest,math
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from mapbuilder.geometry import outline,triangulate,surfaces,cross
class GeometryTests(unittest.TestCase):
    def test_concave_footprint_area(self):
        p=outline([(0,0),(6,0),(6,2),(2,2),(2,5),(0,5),(0,0)])
        self.assertAlmostEqual(sum(cross(a,b,c)/2 for a,b,c in triangulate(p)),18)
    def test_gabled_roof_has_no_gap_at_ridge(self):
        p=outline([(0,0),(6,0),(6,4),(0,4),(0,0)])
        faces=surfaces(p,10,16,2,1,0,2,2)
        roof=[v for material,*v in faces if material==1]
        area=0
        for tri in roof:
            a,b,c=tri
            area+=abs(cross((a[0],a[2]),(b[0],b[2]),(c[0],c[2])))/2
            self.assertTrue(all(16<=v[1]<=18 for v in tri))
        self.assertAlmostEqual(area,24)
        self.assertTrue(any(v[1]==18 for tri in roof for v in tri))
    def test_cleanup_reversed_and_collinear(self):
        p=outline([(0,0),(0,4),(4,4),(4,2),(4,0),(0,0)])
        self.assertEqual(len(p),4)
        self.assertAlmostEqual(sum(cross(a,b,c)/2 for a,b,c in triangulate(p)),16)
if __name__=='__main__':unittest.main()
