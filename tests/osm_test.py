#!/usr/bin/env python3
import pathlib,sys,unittest,gzip,struct,json
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from mapbuilder.osm_land import rings,multipolygon,contains,land_code
class OSMTests(unittest.TestCase):
    def test_reversed_unordered_members_and_hole(self):
        nodes={str(i):{'lon':x,'lat':y} for i,(x,y) in enumerate([(0,0),(10,0),(10,10),(0,10),(2,2),(4,2),(4,4),(2,4),(20,0),(21,0),(21,1),(20,1)])}
        ways={'a':['0','1','2'],'b':['0','3','2'],'h':['4','5','6','7','4'],'island':['8','9','10','11','8']}
        members=[{'type':'way','ref':i,'role':r} for i,r in [('b','outer'),('h','inner'),('island','outer'),('a','outer')]]
        geo=multipolygon(members,ways,nodes)
        self.assertEqual(len(geo['coordinates']),2)
        forest=next(p for p in geo['coordinates'] if len(p)==2)
        self.assertTrue(contains(forest[0],[3,3]));self.assertTrue(contains(forest[1],[3,3]))
    def test_incomplete_ring_fails(self):
        with self.assertRaises(ValueError): rings([[1,2],[3,4]])
    def test_only_landuse_areas(self):
        self.assertIsNone(land_code({'natural':'tree_row'}))
        self.assertEqual(land_code({'landuse':'forest'}),1)
    @unittest.skipUnless((ROOT/'data/stettfeld.dcm.gz').exists(), 'Local real map not imported; topology tests still run')
    def test_real_northern_woodland(self):
        # Regression against ways-only import: north 500..1800m was largely empty.
        with gzip.open(ROOT/'data/stettfeld.dcm.gz','rb') as f:
            h=f.read(72);n=struct.unpack_from('<I',h,8)[0];f.read(n*n*4);kind=f.read(n*n)
        forest=sum(row.count(1) for row in [kind[z*n+650:z*n+1400] for z in range(125,775)])*4
        self.assertGreater(forest,800000)
        info=json.loads((ROOT/'data/sources.json').read_text())
        self.assertGreater(info['landuse_relations'],5)
        self.assertGreater(info['woodland_north_m2'],1000000)
        self.assertGreater(info['trees'],20000)
if __name__=='__main__':unittest.main()
