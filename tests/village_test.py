#!/usr/bin/env python3
"""Road width, terrain conformity, semantic building profiles and solid enclosures."""
import math
import pathlib
import struct
import sys
import unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from mapbuilder.village import segments, building_profile, road_profile, road_mesh, wall_segments, HOUSE, BARN, GARAGE, CHURCH, ASPHALT, GRAVEL

class VillageTests(unittest.TestCase):
    def test_polyline_subdivision_preserves_mapped_course(self):
        parts=list(segments([(0,0),(83,0),(83,47)]))
        self.assertEqual(parts[0][0],(0,0))
        self.assertEqual(parts[-1][1],(83,47))
        for a,b in parts:
            self.assertLessEqual(math.dist(a,b),20)
            self.assertTrue(all(0<=x<=83 and 0<=z<=47 for x,z in (a,b)))
        self.assertAlmostEqual(sum(math.dist(a,b) for a,b in parts),130)
    def test_explicit_building_use_takes_priority_over_area(self):
        self.assertEqual(building_profile({'building':'garage'},300)[:2],(GARAGE,2.8))
        self.assertEqual(building_profile({'building':'farm_auxiliary'},30)[0],BARN)
        self.assertEqual(building_profile({'building':'house'},30)[0],HOUSE)
        self.assertEqual(building_profile({'building':'church'},300)[0],CHURCH)
        self.assertEqual(building_profile({'building':'house','height':'8.2 m'},30)[1],8.2)
        self.assertTrue(building_profile({'building':'yes'},30)[2])
        self.assertFalse(building_profile({'building':'yes','addr:housenumber':'1'},30)[2])
    def test_road_surface_width_and_bounds(self):
        self.assertEqual(road_profile({'highway':'residential','width':'5.5'}),(5.5,ASPHALT))
        self.assertEqual(road_profile({'highway':'track'})[1],GRAVEL)
        self.assertIsNone(road_profile({'waterway':'stream'}))
        self.assertIsNone(road_profile({'highway':'steps'}))
        self.assertEqual(road_profile({'highway':'residential','width':'bad'})[0],5.2)
    def test_road_mesh_stays_precise_and_tracks_slope(self):
        ground=lambda x,z:100+x*.1+z*.02
        blob=road_mesh((10,20),(26,20),5.2,ASPHALT,ground)
        h=struct.unpack_from('<7f4I',blob)
        count,faces=h[-2:]
        points=[struct.unpack_from('<2f',blob,44+i*8) for i in range(count)]
        self.assertAlmostEqual(max(z for x,z in points)-min(z for x,z in points),5.2,places=4)
        self.assertEqual(h[8]>>16,ASPHALT)
        for i in range(faces):
            record=struct.unpack_from('<I15f',blob,44+count*8+i*64)
            self.assertEqual(record[0],3)
            for k in range(3):
                x,y,z,u,v=record[1+5*k:6+5*k]
                self.assertAlmostEqual(y,ground(x,z)+.08,places=4)
        self.assertIsNone(road_mesh((0,0),(0,0),5,ASPHALT,ground))
    def test_enclosure_has_gate_and_follows_ground(self):
        pieces=wall_segments([(0,0),(12,0)],lambda x,z:x*.02)
        bounds=[]
        for blob in pieces:
            h=struct.unpack_from('<7f4I',blob)
            p=[struct.unpack_from('<2f',blob,44+i*8) for i in range(h[-2])]
            bounds.append((min(x for x,z in p),max(x for x,z in p)))
        self.assertTrue(all(b<=4.2+.001 or a>=7.8-.001 for a,b in bounds))

if __name__=='__main__':unittest.main()
