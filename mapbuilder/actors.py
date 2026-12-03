"""Original articulated sprite artwork, baked entirely offline on the CPU."""
import math
import numpy as np
from PIL import Image

TAU=math.tau
DIRS=8
FRAMES=23
CAMO=((91,100,66),(65,76,51),(113,115,78),(57,66,47))


def vector(p):return np.array(p,dtype=float)


class Mesh:
    def __init__(self):self.faces=[]
    def polygon(self,points,color):
        for k in range(1,len(points)-1):
            self.faces.append((tuple(map(vector,(points[0],points[k],points[k+1]))),color))
    def ball(self,center,radii,color,sides=8,rings=5,camo=False):
        center=vector(center)
        for row in range(rings):
            for col in range(sides):
                points=[]
                for rr,cc in ((row,col),(row+1,col),(row+1,col+1),(row,col+1)):
                    latitude=-math.pi/2+math.pi*rr/rings;angle=cc*TAU/sides
                    points.append(center+vector((radii[0]*math.cos(latitude)*math.sin(angle),radii[1]*math.sin(latitude),radii[2]*math.cos(latitude)*math.cos(angle))))
                tint=CAMO[(row*7+col*13+(col//2)*3)%len(CAMO)] if camo else color
                self.polygon(points,tint)
    def beam(self,a,b,radius,color,sides=8,camo=False,end_radius=None):
        a,b=vector(a),vector(b);axis=b-a;axis/=np.linalg.norm(axis)
        across=np.cross(axis,(0,1,0) if abs(axis[1])<.9 else (0,0,1));across/=np.linalg.norm(across)
        other=np.cross(axis,across)
        rings=[]
        for center,r in ((a,radius),(b,radius if end_radius is None else end_radius)):
            rings.append([center+r*(math.cos(k*TAU/sides)*across+math.sin(k*TAU/sides)*other) for k in range(sides)])
        self.polygon(rings[0][::-1],color);self.polygon(rings[1],color)
        for k in range(sides):
            tint=CAMO[k%len(CAMO)] if camo else color
            self.polygon([rings[0][k],rings[0][(k+1)%sides],rings[1][(k+1)%sides],rings[1][k]],tint)


def bake(mesh,width,height,direction=0,perspective=False):
    """Z-buffered development renderer; the game receives only finished pixels."""
    ss=2;w,h=width*ss,height*ss
    pixels=np.zeros((h,w,4),dtype=np.uint8);depth=np.full((h,w),-1e9)
    angle=direction*TAU/DIRS;sa,ca=math.sin(angle),math.cos(angle)
    for points,color in mesh.faces:
        a,b,c=points
        normal=np.cross(b-a,c-a);length=np.linalg.norm(normal)
        if length<1e-10:continue
        shade=.78+.22*abs(np.dot(normal/length,(-.35,.75,.55)))
        rgb=np.array([min(255,round(v*shade)) for v in color]+[255],dtype=np.uint8)
        projected=[]
        for x,y,z in points:
            if perspective:
                z=max(z,.07)
                projected.append((w*.44+x/z*w*.43,h*.42-y/z*w*.43,1/z))
            else:
                projected.append((w*.5+(-x*ca+z*sa)*h/2.08,h*.975-y*h/2.08,x*sa+z*ca))
        p,q,r=projected
        x0=max(0,math.floor(min(p[0],q[0],r[0])));x1=min(w,math.ceil(max(p[0],q[0],r[0]))+1)
        y0=max(0,math.floor(min(p[1],q[1],r[1])));y1=min(h,math.ceil(max(p[1],q[1],r[1]))+1)
        if x0>=x1 or y0>=y1:continue
        denom=(q[1]-r[1])*(p[0]-r[0])+(r[0]-q[0])*(p[1]-r[1])
        if abs(denom)<1e-8:continue
        yy,xx=np.mgrid[y0:y1,x0:x1];xx=xx+.5;yy=yy+.5
        u=((q[1]-r[1])*(xx-r[0])+(r[0]-q[0])*(yy-r[1]))/denom
        v=((r[1]-p[1])*(xx-r[0])+(p[0]-r[0])*(yy-r[1]))/denom
        iz=u*p[2]+v*q[2]+(1-u-v)*r[2]
        visible=(u>=0)&(v>=0)&(u+v<=1)&(iz>depth[y0:y1,x0:x1])
        depth[y0:y1,x0:x1][visible]=iz[visible]
        pixels[y0:y1,x0:x1][visible]=rgb
    return Image.fromarray(pixels).resize((width,height),Image.Resampling.LANCZOS)


def knee(hip,ankle):
    a,b=vector(hip),vector(ankle);delta=b-a;distance=np.linalg.norm(delta)
    axis=delta/max(distance,.001);along=(.47**2-.45**2+distance**2)/(2*max(distance,.001))
    bend=vector((0,0,1))-axis*axis[2];bend/=max(.001,np.linalg.norm(bend))
    return a+axis*along+bend*math.sqrt(max(0,.47**2-along**2))


def soldier_mesh(frame):
    mesh=Mesh();walking=1<=frame<=16
    phase=((frame-1)%8)/8*TAU if walking else 0
    aim=1 if 9<=frame<=16 or frame>=20 else (frame-16)/4 if 17<=frame<=19 else 0
    recoil=.045 if frame==22 else 0
    bob=.025*math.cos(phase*2) if walking else 0
    hip_height=.96+bob
    for side in (-1,1):
        stride=phase+(math.pi if side<0 else 0)
        ankle=(side*.115,.105+max(0,math.sin(stride))*.13 if walking else .105,.31*math.cos(stride) if walking else side*.025)
        hip=(side*.115,hip_height,0);joint=knee(hip,ankle)
        mesh.beam(hip,joint,.092,CAMO[0],camo=True,end_radius=.073)
        mesh.ball(joint,(.078,.078,.078),CAMO[1],rings=3)
        mesh.beam(joint,ankle,.072,CAMO[0],camo=True,end_radius=.053)
        mesh.ball((ankle[0],ankle[1]-.055,ankle[2]+.045),(.073,.075,.15),(41,43,35),rings=3)
    mesh.ball((0,1.19+bob,0),(.235,.30,.145),CAMO[0],camo=True)
    mesh.ball((0,1.22+bob,.105),(.205,.225,.070),(62,72,48),rings=4)
    mesh.beam((-.19,1.01+bob,.02),(.19,1.01+bob,.02),.043,(48,54,37),sides=6)
    for side in (-1,1):
        mesh.ball((side*.14,1.10+bob,.16),(.065,.085,.045),(96,100,66),rings=3)
        mesh.beam((side*.13,1.40+bob,.13),(side*.15,1.13+bob,.17),.018,(117,116,79),sides=4)
    mesh.ball((0,1.31+bob,-.14),(.15,.16,.09),(81,87,59),rings=4)
    mesh.beam((0,1.44+bob,0),(0,1.58+bob,0),.065,(153,132,94))
    mesh.ball((.012*aim,1.64+bob-recoil*.25,.015),(.105,.142,.105),(169,148,108),rings=5)
    # Nose, shaded eye line, chin and a modest helmet brim establish direction.
    mesh.ball((.01,1.66+bob,.115),(.025,.037,.04),(165,141,102),sides=6,rings=3)
    for side in (-1,1):mesh.ball((side*.042,1.69+bob,.102),(.015,.008,.012),(49,49,37),sides=6,rings=3)
    mesh.ball((0,1.755+bob,0),(.126,.095,.123),(86,94,62),sides=10,rings=4,camo=True)
    mesh.ball((0,1.713+bob,.018),(.137,.015,.142),(57,66,44),sides=10,rings=3)
    def pose(low,high):return tuple(low[i]*(1-aim)+high[i]*aim+(bob if i==1 else 0)-(recoil if i==2 else 0) for i in range(3))
    grip=pose((.16,1.09,.12),(.15,1.34,.10));support=pose((.10,1.055,.33),(.12,1.425,.34))
    elbows=[pose((-.27,1.10,.06),(-.20,1.18,.10)),pose((.30,1.10,-.04),(.32,1.26,-.04))]
    for side,hand,elbow in ((-1,support,elbows[0]),(1,grip,elbows[1])):
        shoulder=(side*.205,1.42+bob,0)
        mesh.beam(shoulder,elbow,.072,CAMO[0],camo=True,end_radius=.062)
        mesh.ball(elbow,(.065,.065,.065),CAMO[1],rings=3)
        mesh.beam(elbow,hand,.055,CAMO[0],camo=True,end_radius=.037)
        mesh.ball(hand,(.044,.045,.045),(163,142,101),rings=3)
    butt=pose((.17,1.17,-.07),(.18,1.46,-.07));front=pose((.08,1.01,.50),(.10,1.45,.52));muzzle=pose((.05,.97,.72),(.07,1.45,.75))
    mesh.beam(butt,front,.033,(41,46,39),sides=6)
    mesh.beam(front,muzzle,.012,(30,35,31),sides=6)
    mesh.beam(grip,tuple(grip[i]+(0,-.12,.01)[i] for i in range(3)),.024,(36,41,34),sides=4)
    if frame==21:
        center=vector(muzzle)+vector((0,0,.065))
        for side in (-1,1):
            mesh.polygon([center+(-.025,-.025,0),center+(.025,.025,0),center+(side*.11,0,.035)],(255,202,75))
            mesh.polygon([center+(0,-.09,.02),center+(.025,.025,0),center+(-.025,.025,0)],(255,232,140))
    return mesh
