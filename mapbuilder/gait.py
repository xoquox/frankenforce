"""Foot placement for a forward walk; local +Z is the direction of travel."""
import math

def ankle(phase,side,walking=True):
    stride=phase+(math.pi if side<0 else 0)
    return (side*.13,.105+max(0,-math.sin(stride))*.08 if walking else .105,
            .23*math.cos(stride) if walking else side*.025)

def view_right(x,z,sine,cosine):
    """Horizontal projection from a camera looking toward the actor's origin."""
    return x*cosine-z*sine
