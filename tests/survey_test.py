#!/usr/bin/env python3
import pathlib,sys,unittest,math
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from mapbuilder.survey import surface_triangles,appearance,SURVEYED,roof_palette

class SurveyTests(unittest.TestCase):
    def test_sloping_roof_preserves_heights_and_upward_normal(self):
        faces=surface_triangles([(100,200,10),(106,200,10),(106,204,13),(100,204,13)],1,100,204,5)
        self.assertEqual(len(faces),2)
        area=0
        for material,a,b,c in faces:
            self.assertEqual(material,1)
            self.assertTrue(all(10<=p[1]<=13 for p in (a,b,c)))
            nx=(b[2]-a[2])*(c[0]-a[0])-(b[0]-a[0])*(c[2]-a[2])
            self.assertGreater(nx,0)
            area+=abs((b[0]-a[0])*(c[2]-a[2])-(b[2]-a[2])*(c[0]-a[0]))*.5
        self.assertAlmostEqual(area,24)
    def test_vertical_concave_wall_has_no_filled_notch(self):
        # Wall coordinates are x, north, elevation. Top has an inset step.
        points=[(100,200,5),(106,200,5),(106,200,8),(103,200,8),(103,200,10),(100,200,10)]
        faces=surface_triangles(points,0,100,200,5)
        area=sum(abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))*.5 for _,a,b,c in faces)
        self.assertAlmostEqual(area,24)
    def test_roof_palette_and_facade_are_independent(self):
        a=appearance(12345,0);b=appearance(12345,7)
        self.assertTrue(a&SURVEYED)
        self.assertEqual(a>>3,b>>3)
        self.assertNotEqual(a&7,b&7)
        self.assertEqual(roof_palette((70,76,81)),5)

if __name__=='__main__':unittest.main()
