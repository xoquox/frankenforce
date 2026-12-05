"""A planted boot travels backward locally while the body walks forward."""
import math,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from mapbuilder.gait import ankle
class GaitTests(unittest.TestCase):
    def test_planted_half_cycle_moves_backward(self):
        for side in (-1,1):
            for i in range(1,63):
                phase=(i+.25)*math.tau/64;now=ankle(phase,side);later=ankle(phase+.001,side)
                if now[1]==.105:self.assertLess(later[2],now[2])
                else:self.assertGreater(later[2],now[2])
    def test_feet_alternate(self):
        for i in range(1,64):
            phase=i*math.tau/64
            self.assertTrue(ankle(phase,-1)[1]==.105 or ankle(phase,1)[1]==.105)
if __name__=='__main__':unittest.main()
