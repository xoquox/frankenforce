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

# Side views must use the same handedness as the game camera.
from mapbuilder.gait import view_right
for direction in range(8):
    theta=direction*math.tau/8
    for x,z in ((.3,.8),(-.2,.6),(.4,-.7)):
        camera_yaw=theta+math.pi
        expected=-x*math.cos(camera_yaw)+z*math.sin(camera_yaw)
        assert abs(view_right(x,z,math.sin(theta),math.cos(theta))-expected)<1e-6
assert view_right(0,1,1,0)<0

if __name__=='__main__':unittest.main()
