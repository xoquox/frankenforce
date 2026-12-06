"""Offline woodland classification: edges, small woods, holes and repeatability."""
import unittest
import numpy as np
from mapbuilder.forest import interior_mask,enrich
class Woodland(unittest.TestCase):
    def test_large_interior_small_patch_and_hole(self):
        kind=np.zeros((200,200),dtype='uint8');kind[10:120,10:120]=1;kind[140:165,140:165]=1;kind[50:55,50:55]=0
        mask=interior_mask(kind,2)
        self.assertTrue(mask[90,90]);self.assertFalse(mask[12,12]);self.assertFalse(mask[150,150]);self.assertFalse(mask[60,60])
        trees=[(180,180,11,0),(24,24,10,1),(300,300,9,2),(180,180,1.5,3)]
        result=enrich(trees,kind,2)
        self.assertTrue(20<=result[0][2]<=29);self.assertEqual(result[0][3],16)
        self.assertEqual(result[1:],trees[1:]);self.assertEqual(result,enrich(result,kind,2))
if __name__=='__main__':unittest.main()
