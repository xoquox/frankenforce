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
from mapbuilder.vehicles import geometry
from mapbuilder.parking import footprint


class Grid:
    shape=(256,256)
    def __init__(self,water=False):self.water=water
    def __getitem__(self,key):
        z,x=key
        return 4 if self.water else 3 if abs(z*2+1-100)<3 else 0


class ParkingTests(unittest.TestCase):
    def test_vehicle_surfaces_follow_fixed_world_heading(self):
        records=[geometry(0,0,100,100,200,yaw,footprint(100,100,yaw,1.78,4.25))
                 for yaw in (0,math.pi/2)]
        count=struct.unpack_from('<I',records[0],40)[0]
        for face in range(count):
            for corner in range(3):
                offset=44+32+face*64+4+corner*20
                x,y,z=struct.unpack_from('<3f',records[0],offset)
                xx,yy,zz=struct.unpack_from('<3f',records[1],offset)
                self.assertAlmostEqual(xx,100+(z-100),places=4)
                self.assertAlmostEqual(zz,100-(x-100),places=4)
                self.assertEqual(y,yy)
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
            self.assertEqual(h[9],4)
            self.assertGreater(h[10],30)
            for k in range(h[10]):
                material=struct.unpack_from('<I',data,44+32+k*64)[0]
                self.assertEqual(material>>24,1)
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
        self.assertEqual((magic,count),(b'FFART007',760))
        offset=12+1024;images=[]
        for i in range(count):
            w,h=struct.unpack_from('<HH',data,offset);offset+=4
            size=w*h*(4 if i<8 else 1)
            pixels=data[offset:offset+size];offset+=size
            alpha=pixels[3::4] if i<8 else pixels
            self.assertGreater(alpha.count(0),len(alpha)//5)
            self.assertGreater(sum(a>0 for a in alpha),15)
            images.append(pixels)
        for pose in range(8):
            count,=struct.unpack_from('<I',data,offset);offset+=4
            self.assertGreater(count,100);self.assertLess(count,2000)
            for face in range(count):
                values=struct.unpack_from('<9fI',data,offset);offset+=40
                self.assertTrue(all(math.isfinite(v) and abs(v)<4 for v in values[:9]))
        self.assertEqual(offset,len(data))
        self.assertNotEqual(images[8+26*8],images[8+33*8])
        self.assertEqual(len(set(images[8+60*8+16*8+128:8+60*8+16*8+128+16])),16)
        for weapon in range(4):
            start=8+60*8+16*8+weapon*4*8
            self.assertEqual(len(set(images[start:start+32])),32)
        for direction in range(8):
            self.assertNotEqual(images[8+8+direction],images[8+8*3+direction])
        for direction in range(8):
            self.assertTrue(images[8+direction]!=images[8+20*8+direction],f'idle/aim direction {direction}')
            self.assertTrue(images[8+20*8+direction]!=images[8+22*8+direction],f'recoil direction {direction}')
            self.assertGreaterEqual(len({images[8+frame*8+direction] for frame in range(1,9)}),6)



if __name__=='__main__':unittest.main()
