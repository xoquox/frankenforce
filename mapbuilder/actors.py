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
    def polygon(self,points,color,center=None):
        if center is not None:
            a,b,c=map(vector,points[:3]);normal=np.cross(b-a,c-a)
            if np.dot(normal,np.mean(points,axis=0)-vector(center))<0:points=points[::-1]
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
                tint=CAMO[((row//2)*3+col//2)%len(CAMO)] if camo else color
                self.polygon(points,tint,center)
    def beam(self,a,b,radius,color,sides=8,camo=False,end_radius=None):
        a,b=vector(a),vector(b);axis=b-a;axis/=np.linalg.norm(axis)
        across=np.cross(axis,(0,1,0) if abs(axis[1])<.9 else (0,0,1));across/=np.linalg.norm(across)
        other=np.cross(axis,across)
        rings=[];sections=3 if camo else 1
        for row in range(sections+1):
            t=row/sections;center=a+(b-a)*t
            r=radius*(1-t)+(radius if end_radius is None else end_radius)*t
            rings.append([center+r*(math.cos(k*TAU/sides)*across+math.sin(k*TAU/sides)*other) for k in range(sides)])
        center=(a+b)*.5
        self.polygon(rings[0][::-1],color,center);self.polygon(rings[-1],color,center)
        for row in range(sections):
            for k in range(sides):
                tint=CAMO[(k//2+row*3)%len(CAMO)] if camo else color
                self.polygon([rings[row][k],rings[row][(k+1)%sides],rings[row+1][(k+1)%sides],rings[row+1][k]],tint,center)
    def torso(self,bob,sway):
        rings=[];sides=12
        for y,rx,rz in ((.95,.17,.12),(1.08,.20,.14),(1.29,.245,.15),(1.40,.23,.135),(1.48,.085,.075)):
            rings.append([vector((sway+rx*math.sin(k*TAU/sides),y+bob,rz*math.cos(k*TAU/sides))) for k in range(sides)])
        for row in range(len(rings)-1):
            for k in range(sides):
                self.polygon([rings[row][k],rings[row][(k+1)%sides],rings[row+1][(k+1)%sides],rings[row+1][k]],CAMO[(row+k//2)%4],(sway,1.20+bob,0))


def bake(mesh,width,height,direction=0,perspective=False):
    """Z-buffered development renderer; the game receives only finished pixels."""
    ss=2;w,h=width*ss,height*ss
    pixels=np.zeros((h,w,4),dtype=np.uint8);depth=np.full((h,w),-1e9)
    angle=direction*TAU/DIRS;sa,ca=math.sin(angle),math.cos(angle)
    for points,color in mesh.faces:
        a,b,c=points
        normal=np.cross(b-a,c-a);length=np.linalg.norm(normal)
        if length<1e-10:continue
        shade=.68+.32*max(0,np.dot(normal/length,(-.35,.80,.48)))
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
    bob=.014*math.cos(phase*2) if walking else 0
    sway=.012*math.sin(phase) if walking else 0
    hip_height=.96+bob
    for side in (-1,1):
        stride=phase+(math.pi if side<0 else 0)
        ankle=(side*.13,.105+max(0,math.sin(stride))*.08 if walking else .105,.23*math.cos(stride) if walking else side*.025)
        hip=(side*.13+sway,hip_height,0);joint=knee(hip,ankle)
        mesh.beam(hip,joint,.102,CAMO[0],camo=True,end_radius=.082)
        mesh.ball(joint,(.086,.08,.08),CAMO[1],rings=3)
        mesh.beam(joint,ankle,.083,CAMO[0],camo=True,end_radius=.058)
        mesh.ball((ankle[0],ankle[1]-.055,ankle[2]+.045),(.07,.067,.13),(41,43,35),rings=3)
    mesh.torso(bob,sway)
    mesh.ball((sway,.98+bob,0),(.18,.12,.13),CAMO[1],rings=4)
    mesh.ball((0,1.22+bob,.105),(.205,.205,.065),(62,72,48),rings=4)
    mesh.beam((-.19,1.01+bob,.02),(.19,1.01+bob,.02),.043,(48,54,37),sides=6)
    for side in (-1,1):
        mesh.ball((side*.14,1.10+bob,.16),(.065,.085,.045),(96,100,66),rings=3)
        mesh.beam((side*.13,1.40+bob,.13),(side*.15,1.13+bob,.17),.018,(117,116,79),sides=4)
    mesh.ball((0,1.29+bob,-.15),(.165,.20,.11),(81,87,59),rings=4)
    mesh.beam((0,1.44+bob,0),(0,1.58+bob,0),.065,(153,132,94))
    mesh.ball((.012*aim,1.64+bob-recoil*.25,.015),(.096,.132,.102),(169,148,108),sides=12,rings=7)
    # Nose, shaded eye line, chin and a modest helmet brim establish direction.
    mesh.ball((.01,1.66+bob,.115),(.025,.037,.04),(165,141,102),sides=6,rings=3)
    for side in (-1,1):mesh.ball((side*.042,1.69+bob,.102),(.015,.008,.012),(49,49,37),sides=6,rings=3)
    mesh.ball((0,1.755+bob,0),(.122,.088,.12),(86,94,62),sides=12,rings=5,camo=True)
    mesh.ball((0,1.713+bob,.018),(.132,.012,.132),(57,66,44),sides=10,rings=3)
    for side in (-1,1):
        mesh.ball((side*.095,1.645+bob,.005),(.022,.04,.019),(147,126,91),sides=8,rings=4)
        mesh.beam((side*.096,1.70+bob,.02),(side*.071,1.55+bob,.065),.008,(48,54,39),sides=4)
    mesh.ball((.012,1.575+bob,.095),(.048,.014,.014),(123,104,75),sides=8,rings=3)
    def pose(low,high):return tuple(low[i]*(1-aim)+high[i]*aim+(bob if i==1 else 0)-(recoil if i==2 else 0) for i in range(3))
    grip=pose((.16,1.09,.12),(.15,1.34,.10));support=pose((.10,1.055,.33),(.12,1.425,.34))
    elbows=[pose((-.27,1.10,.06),(-.20,1.18,.10)),pose((.30,1.10,-.04),(.32,1.26,-.04))]
    for side,hand,elbow in ((-1,support,elbows[0]),(1,grip,elbows[1])):
        shoulder=(side*.225+sway,1.39+bob,0)
        mesh.beam(shoulder,elbow,.083,CAMO[0],camo=True,end_radius=.065)
        mesh.ball(elbow,(.065,.065,.065),CAMO[1],rings=3)
        mesh.beam(elbow,hand,.062,CAMO[0],camo=True,end_radius=.04)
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
