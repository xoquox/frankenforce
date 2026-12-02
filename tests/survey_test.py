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


class FacadeTests(unittest.TestCase):
    def test_complete_bays_stop_before_corners(self):
        from mapbuilder.survey import wall_panels
        faces=wall_panels([(0,0,0),(12,0,0),(12,0,6),(6,0,9),(0,0,6)],0,0,0)
        wall=[v for material,*vertices in faces if material==0 for v in vertices]
        self.assertAlmostEqual(max(v[3] for v in wall),11.2)
        self.assertAlmostEqual(min(v[3] for v in wall),0)
        self.assertAlmostEqual(max(v[4] for v in wall),6)
        # Window centres are 2.8 and 8.4 in a 0..11.2 bay domain.
        self.assertEqual(round(max(v[3] for v in wall)/5.6),2)
        self.assertTrue(any(f[0]==5 for f in faces))
    def test_shallow_gable_has_no_cut_window(self):
        from mapbuilder.survey import wall_panels
        faces=wall_panels([(0,0,0),(12,0,0),(12,0,6),(6,0,6.7),(0,0,6)],0,0,0)
        self.assertFalse(any(f[0]==5 for f in faces))
        self.assertTrue(any(f[0]==4 for f in faces))
    def test_rotated_facade_is_local_to_its_wall(self):
        from mapbuilder.survey import wall_panels
        faces=wall_panels([(100,200,10),(108,206,10),(108,206,16),(104,203,19),(100,200,16)],100,206,10)
        wall=[v for material,*vertices in faces if material==0 for v in vertices]
        self.assertAlmostEqual(min(v[3] for v in wall),0)
        self.assertAlmostEqual(max(v[3] for v in wall),5.6)
        self.assertTrue(any(f[0]==5 for f in faces))

    def test_notched_roof_cannot_cut_through_gable_window(self):
        from mapbuilder.survey import wall_panels
        faces=wall_panels([(0,0,0),(12,0,0),(12,0,6),(9,0,9),(6.2,0,9),(6.2,0,6.7),(5.8,0,6.7),(5.8,0,9),(3,0,9),(0,0,6)],0,0,0)
        self.assertFalse(any(f[0]==5 for f in faces))
        self.assertTrue(any(f[0]==4 for f in faces))

if __name__=='__main__':unittest.main()
