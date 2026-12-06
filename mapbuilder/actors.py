"""Original articulated sprite artwork, baked entirely offline on the CPU."""
import math
import numpy as np
from PIL import Image
from .gait import ankle as foot_position, view_right

TAU=math.tau
DIRS=8
FRAMES=60
FACE_COUNT=16
CAMO=((91,100,66),(65,76,51),(113,115,78),(57,66,47))


def vector(p):return np.array(p,dtype=float)


class Mesh:
    low_detail=False
    def __init__(self):self.faces=[]
    def polygon(self,points,color,center=None):
        if center is not None:
            a,b,c=map(vector,points[:3]);normal=np.cross(b-a,c-a)
            if np.dot(normal,np.mean(points,axis=0)-vector(center))<0:points=points[::-1]
        for k in range(1,len(points)-1):
            self.faces.append((tuple(map(vector,(points[0],points[k],points[k+1]))),color))
    def ball(self,center,radii,color,sides=8,rings=5,camo=False):
        if self.low_detail:sides=min(sides,6);rings=min(rings,3)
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
        if self.low_detail:sides=min(sides,5)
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
        rings=[];sides=8 if self.low_detail else 12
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
                projected.append((w*.5+view_right(x,z,sa,ca)*h/2.08,h*.975-y*h/2.08,x*sa+z*ca))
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


def stance_mesh(frame):
    prone=frame>=51;index=frame-(51 if prone else 42)
    phase=(index-1)/8*TAU if index else 0
    mesh=Mesh()
    if prone:
        mesh.ball((0,.29,-.10),(.23,.16,.43),CAMO[0],sides=12,camo=True)
        mesh.ball((0,.37,-.24),(.19,.16,.24),CAMO[1],camo=True)
        head=face_mesh(0)
        mesh.faces.extend((tuple(p+vector((0,-1.27,.62)) for p in points),color) for points,color in head.faces)
        for side in (-1,1):
            cycle=phase+(math.pi if side<0 else 0);motion=.08*math.sin(cycle) if index else 0
            hip=(side*.13,.24,-.39);joint=(side*.19,.16,-.71+motion);ankle=(side*.20,.10,-1.12+motion)
            mesh.beam(hip,joint,.09,CAMO[0],camo=True);mesh.beam(joint,ankle,.065,CAMO[0],camo=True)
            mesh.ball(ankle,(.075,.07,.13),(41,43,35),rings=3)
            shoulder=(side*.22,.30,.23);elbow=(side*.32,.13,.43+motion);hand=(.10+side*.04,.29,.66)
            mesh.beam(shoulder,elbow,.075,CAMO[0],camo=True);mesh.beam(elbow,hand,.055,CAMO[0],camo=True)
            mesh.ball(hand,(.045,.04,.05),(163,142,101),rings=3)
        mesh.beam((.13,.35,.30),(.10,.34,.86),.035,(41,46,39),sides=6)
        mesh.beam((.10,.34,.86),(.10,.34,1.13),.012,(30,35,31),sides=6)
    else:
        upper=soldier_mesh(20 if index==0 else 9+(index-1)%8,include_head=True)
        for points,color in upper.faces:
            if sum(p[1] for p in points)/3<.95:continue
            mesh.faces.append((tuple(p-vector((0,.40,0)) for p in points),color))
        for side in (-1,1):
            motion=.10*math.sin(phase+(math.pi if side<0 else 0)) if index else 0
            hip=(side*.13,.56,0)
            joint=(side*.15,.10 if side>0 else .49,-.06 if side>0 else .30+motion)
            ankle=(side*.15,.09,-.43+motion if side>0 else .46+motion)
            mesh.beam(hip,joint,.10,CAMO[0],camo=True,end_radius=.08)
            mesh.ball(joint,(.085,.08,.08),CAMO[1],rings=3)
            mesh.beam(joint,ankle,.08,CAMO[0],camo=True,end_radius=.055)
            mesh.ball((ankle[0],.065,ankle[2]+.04),(.07,.06,.13),(41,43,35),rings=3)
    return mesh


def soldier_mesh(frame,weapon=0,kit=0,face=0,include_head=True):
    mesh=Mesh();walking=1<=frame<=16
    phase=((frame-1)%8)/8*TAU if walking else 0
    aim=1 if 9<=frame<=16 or 20<=frame<=22 else (frame-16)/4 if 17<=frame<=19 else 0
    recoil=.045 if frame==22 else 0
    bob=.014*math.cos(phase*2) if walking else 0
    sway=.012*math.sin(phase) if walking else 0
    hip_height=.96+bob
    for side in (-1,1):
        stride=phase+(math.pi if side<0 else 0)
        ankle=foot_position(phase,side,walking)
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
    if kit==1:
        mesh.ball((0,1.25+bob,.11),(.235,.245,.09),(49,59,46),rings=4)
        mesh.ball((0,1.25+bob,-.11),(.225,.25,.085),(49,59,46),rings=4)
        for side in (-1,1):mesh.ball((side*.22,1.40+bob,0),(.07,.08,.14),(67,75,54),rings=3)
    else:
        mesh.ball((0,1.29+bob,-.15),(.165,.20,.11),(81,87,59),rings=4)
    if kit==2:
        mesh.ball((-.24,1.08+bob,-.10),(.10,.14,.08),(177,176,151),rings=4)
        mesh.ball((-.12,1.12+bob,.19),(.072,.095,.045),(184,182,156),rings=4)
        for side in (-1,1):
            mesh.beam((side*.035,1.28+bob,.19),(side*.035,1.36+bob,.19),.022,(194,191,167),sides=8)
    if kit==3:
        mesh.ball((0,1.22+bob,-.19),(.20,.24,.14),(67,77,52),rings=4)
        for side in (-1,1):mesh.ball((side*.23,1.05+bob,.09),(.085,.12,.07),(78,88,57),rings=3)
    if include_head:
        mesh.faces.extend(face_mesh(face,bob,aim,recoil).faces)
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
    if weapon==3:
        muzzle=tuple(vector(muzzle)+vector((0,0,.35)))
        mesh.beam(butt,front,.055,(55,63,51),sides=6)
        mesh.beam(vector(front)+vector((0,.10,-.18)),vector(front)+vector((0,.10,.03)),.04,(30,37,32),sides=8)
        mesh.beam(vector(front)+vector((0,-.02,.15)),muzzle,.018,(33,39,34),sides=6)
    elif weapon==1:
        butt=tuple(vector(butt)+vector((0,-.015,-.07)))
        muzzle=tuple(vector(muzzle)+vector((0,0,.24)))
        mesh.beam(butt,front,.042,(83,88,58),sides=6)
        scope=vector(front)*.35+vector(butt)*.65+vector((0,.085,0))
        mesh.beam(scope+vector((0,0,-.10)),scope+vector((0,0,.16)),.033,(32,37,33),sides=8)
    elif weapon==2:
        muzzle=tuple(vector(front)+vector((0,.012,.09)))
        mesh.beam(butt,front,.027,(41,46,39),sides=6)
        mesh.beam(vector(grip)+vector((0,-.02,.08)),vector(grip)+vector((0,-.18,.08)),.025,(30,35,31),sides=4)
    else:mesh.beam(butt,front,.033,(41,46,39),sides=6)
    mesh.beam(front,muzzle,.012,(30,35,31),sides=6)
    mesh.beam(grip,tuple(grip[i]+(0,-.12,.01)[i] for i in range(3)),.024,(36,41,34),sides=4)
    if frame==21:
        center=vector(muzzle)+vector((0,0,.065))
        for side in (-1,1):
            mesh.polygon([center+(-.025,-.025,0),center+(.025,.025,0),center+(side*.11,0,.035)],(255,202,75))
            mesh.polygon([center+(0,-.09,.02),center+(.025,.025,0),center+(-.025,.025,0)],(255,232,140))
    if 23<=frame<=25:
        angle=(.08,.14,.04)[frame-23]
        transformed=[]
        for points,color in mesh.faces:
            transformed.append((tuple(vector((p[0]+math.sin(angle)*(p[1]-.8),p[1],p[2]-.06)) for p in points),color))
        mesh.faces=transformed
    if frame>=26:
        t=(frame-26)/7;angle=t*math.pi/2
        transformed=[]
        for points,color in mesh.faces:
            transformed.append((tuple(vector((p[0],p[1]*math.cos(angle)-(p[2] if p[2]<=.20 else .20+(p[2]-.20)*(1-.95*t))*math.sin(angle),p[1]*math.sin(angle)+(p[2] if p[2]<=.20 else .20+(p[2]-.20)*(1-.95*t))*math.cos(angle)-.8*t)) for p in points),color))
        floor=min(p[1] for points,_ in transformed for p in points)
        mesh.faces=[(tuple(p+vector((0,.035-floor,0)) for p in points),color) for points,color in transformed]
    return mesh


# skin, hair, jaw width, eye spacing, nose width, brow weight, female, hair style
FACES=(
 ((190,153,119),(49,35,25),1.04,1.00,1.0,1.0,False,0),
 ((122,83,60),(30,24,21),1.10,1.05,1.1,1.2,False,1),
 ((218,180,145),(132,89,47),.95,.94,.85,.85,False,2),
 ((157,111,78),(36,29,25),1.00,1.08,1.18,1.0,False,3),
 ((96,65,49),(25,23,22),1.08,.95,1.08,.9,False,0),
 ((201,161,119),(59,43,29),.98,1.08,.9,1.1,False,1),
 ((177,132,95),(101,66,34),1.12,1.02,1.04,.8,False,2),
 ((230,192,161),(72,56,43),1.0,.90,.96,1.3,False,3),
 ((214,171,139),(42,31,26),.88,1.04,.82,.6,True,1),
 ((132,89,65),(28,24,22),.93,1.12,1.0,.65,True,2),
 ((232,195,160),(142,102,56),.90,.96,.80,.6,True,3),
 ((174,125,89),(37,28,24),.94,1.08,.90,.7,True,0),
 ((103,69,52),(25,23,22),.91,1.03,1.04,.65,True,1),
 ((204,162,117),(56,36,24),.86,.98,.85,.7,True,2),
 ((188,143,107),(111,64,35),.95,1.10,.88,.6,True,3),
 ((225,185,158),(64,52,43),.89,.94,.82,.65,True,0))


def face_mesh(face,bob=0,aim=0,recoil=0):
    skin,hair,jaw,eyes,nose,brow,female,style=FACES[face%FACE_COUNT]
    mesh=Mesh();dark=tuple(int(c*.65) for c in skin)
    mesh.beam((0,1.44+bob,0),(0,1.58+bob,0),.059 if female else .065,skin)
    mesh.ball((.012*aim,1.64+bob-recoil*.25,.015),(.096*jaw,.132,.102),skin,sides=12,rings=7)
    mesh.ball((0,1.58+bob,.025),(.082*jaw,.056,.084),skin,sides=12,rings=4)
    mesh.ball((.005,1.66+bob,.113),(.025*nose,.034 if female else .039,.035*nose),skin,sides=8,rings=4)
    for side in (-1,1):
        x=side*.042*eyes
        mesh.ball((x,1.683+bob,.107),(.019,.007 if female else .006,.010),(198,190,163),sides=8,rings=3)
        mesh.ball((x,1.684+bob,.116),(.007,.006,.003),(36,37,30),sides=6,rings=3)
        mesh.beam((x-.017,1.706+bob,.101),(x+.017,1.708+bob,.101),.004*brow,hair,sides=4)
        mesh.ball((side*.095*jaw,1.645+bob,.005),(.020,.036,.019),skin,sides=8,rings=4)
        mesh.beam((side*.096,1.70+bob,.02),(side*.071,1.55+bob,.065),.007,(48,54,39),sides=4)
        if female or style==2:mesh.ball((side*.085,1.64+bob,-.052),(.024,.088,.055),hair,sides=8,rings=5)
    mesh.ball((.006,1.588+bob,.105),(.036 if female else .043,.006 if female else .005,.005),dark,sides=8,rings=3)
    if not female and style==3:mesh.ball((0,1.565+bob,.07),(.065,.032,.03),hair,sides=10,rings=4)
    if style==1:mesh.ball((0,1.60+bob,-.10),(.065,.066,.055),hair,sides=10,rings=4)
    mesh.ball((0,1.755+bob,0),(.122,.088,.12),(86,94,62),sides=12,rings=5,camo=True)
    mesh.ball((0,1.713+bob,.018),(.132,.012,.132),(57,66,44),sides=10,rings=3)
    return mesh


def swimming_mesh(frame):
    phase=frame/8*TAU;mesh=Mesh();bob=.025*math.cos(phase*2)
    mesh.ball((0,1.35+bob,0),(.24,.16,.44),CAMO[0],sides=12,rings=5,camo=True)
    mesh.ball((0,1.37+bob,-.13),(.23,.13,.28),(62,72,48),rings=4)
    for side in (-1,1):
        kick=.10*math.sin(phase+(math.pi if side<0 else 0))
        hip=(side*.13,1.29+bob,-.33);knee=(side*.15,1.23+kick,-.62);foot=(side*.18,1.19-kick,-.96)
        mesh.beam(hip,knee,.085,CAMO[0],camo=True);mesh.beam(knee,foot,.062,CAMO[0],camo=True)
        mesh.ball(foot,(.07,.06,.12),(41,43,35),rings=3)
        stroke=phase+(math.pi if side<0 else 0)
        shoulder=(side*.22,1.39+bob,.28)
        elbow=(side*(.35+.12*math.sin(stroke)),1.37+.10*max(0,math.sin(stroke)),.25+.30*math.cos(stroke))
        hand=(side*(.27+.28*math.sin(stroke)),1.36+.14*max(0,math.sin(stroke)),.25+.58*math.cos(stroke))
        mesh.beam(shoulder,elbow,.075,CAMO[0],camo=True);mesh.beam(elbow,hand,.055,CAMO[0],camo=True)
        mesh.ball(hand,(.045,.04,.075),(163,142,101),rings=4)
    # The normal directional head layer is translated forward onto the swimmer.
    return mesh
