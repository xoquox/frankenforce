"""Parking exclusion, stable placement and sprite preparation invariants."""
import gzip
import math
from pathlib import Path
import struct
import sys
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from mapbuilder.parking import layout, overlaps
from mapbuilder.village import solid, HOUSE


class Grid:
    shape=(256,256)
    def __init__(self,water=False):self.water=water
    def __getitem__(self,key):
        z,x=key
        return 4 if self.water else 3 if abs(z*2+1-100)<3 else 0


class ParkingTests(unittest.TestCase):
    def args(self):
        house=[(70,112),(82,112),(82,122),(70,122)]
        return ([([(20,100),(210,100)],{'highway':'residential'},5.2,5,12)],
                [(house,42)],[solid(house,100,6,HOUSE)],[],Grid(),2,lambda x,z:100)
    def test_clear_road_and_non_overlapping_collision_boxes(self):
        args=self.args();result=layout(*args)
        self.assertEqual(result,layout(*args))
        self.assertGreater(len(result),1)
        polygons=[]
        for data in result:
            h=struct.unpack_from('<7f4I',data)
            self.assertEqual(h[8]>>16,11)
            self.assertEqual((h[9],h[10]),(4,0))
            points=[struct.unpack_from('<2f',data,44+i*8) for i in range(4)]
            self.assertTrue(all(abs(z-100)>3 for x,z in points))
            self.assertFalse(any(overlaps(points,p) for p in polygons))
            self.assertAlmostEqual(math.hypot(h[3],h[4]),1,places=5)
            polygons.append(points)
    def test_water_and_steep_ground_excluded(self):
        args=list(self.args());args[4]=Grid(water=True)
        self.assertEqual(layout(*args),[])
        args=list(self.args());args[-1]=lambda x,z:x*10
        self.assertEqual(layout(*args),[])
    def test_prepared_art_has_directions_transparency_and_two_distinct_strides(self):
        data=gzip.decompress((ROOT/'assets/visuals.ffz').read_bytes())
        magic,count=struct.unpack_from('<8sI',data)
        self.assertEqual((magic,count),(b'FFART001',179))
        offset=12;images=[]
        for i in range(count):
            w,h=struct.unpack_from('<HH',data,offset);offset+=4
            pixels=data[offset:offset+w*h*4];offset+=w*h*4
            alpha=pixels[3::4]
            self.assertGreater(alpha.count(0),len(alpha)//5)
            self.assertGreater(sum(a>128 for a in alpha),100)
            images.append(pixels)
        self.assertEqual(offset,len(data))
        for direction in range(8):
            self.assertNotEqual(images[3+8+direction],images[3+24+direction])
        for variant in range(9):
            self.assertNotEqual(images[35+variant*16],images[35+variant*16+4])


if __name__=='__main__':unittest.main()
