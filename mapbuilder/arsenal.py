"""Original first-person equipment models, prepared offline as transparent sprites."""
import math
from pathlib import Path
import numpy as np
from .actors import Mesh,bake,vector,CAMO
ROOT=Path(__file__).resolve().parents[1]
SKIN=(228,179,128)
STEEL=(68,72,69)
DARK=(35,40,37)
OLIVE=(97,105,66)


def box(mesh,center,size,color,bevel=.14):
    x,y,z=center;w,h,d=(v*.5 for v in size);b=min(w,h)*bevel
    cross=((-w+b,-h),(w-b,-h),(w,-h+b),(w,h-b),(w-b,h),(-w+b,h),(-w,h-b),(-w,-h+b))
    rings=[[vector((x+xx,y+yy,z+zz)) for xx,yy in cross] for zz in (-d,d)]
    mesh.polygon(rings[0][::-1],color,center);mesh.polygon(rings[1],color,center)
    for i in range(8):mesh.polygon([rings[0][i],rings[0][(i+1)%8],rings[1][(i+1)%8],rings[1][i]],color,center)


def finger(mesh,points,radius=.017):
    for i,(a,b) in enumerate(zip(points,points[1:])):
        mesh.beam(a,b,radius*(1-.12*i),SKIN,sides=10,end_radius=radius*(.90-.10*i))
        mesh.ball(b,(radius*.9,)*3,SKIN,sides=10,rings=5)


def sleeve(mesh,a,b,radius=.19):
    a,b=vector(a),vector(b);axis=b-a;axis/=np.linalg.norm(axis)
    across=np.cross(axis,(0,1,0));across/=np.linalg.norm(across);other=np.cross(axis,across)
    rings=[];sides=48;sections=36
    for row in range(sections+1):
        t=row/sections;center=a+(b-a)*t
        r=radius*(1-t)+.099*t+.012*math.sin(t*math.pi)+.004*math.sin(t*36)
        rings.append([center+r*(math.cos(k*math.tau/sides)*across+math.sin(k*math.tau/sides)*other) for k in range(sides)])
    colors=((112,119,76),(77,88,54),(121,117,77),(58,69,46))
    for row in range(sections):
        for k in range(sides):
            angle=(k+.5)*math.tau/sides;t=(row+.5)/sections
            field=math.sin(t*12+math.sin(angle*2.7)*1.4)+.65*math.cos(angle*3.1-t*7)
            tint=colors[0 if field>.7 else 1 if field>-.25 else 2 if field>-.85 else 3]
            mesh.polygon([rings[row][k],rings[row][(k+1)%sides],rings[row+1][(k+1)%sides],rings[row+1][k]],tint,(a+b)*.5)
    mesh.beam(b-axis*.022,b+axis*.018,.102,(79,86,54),sides=18,end_radius=.096)


def right_hand(mesh,center):
    x,y,z=center;wrist=(x+.045,y-.12,z-.075)
    sleeve(mesh,(x+.37,y-.36,z-.36),wrist)
    mesh.beam(wrist,center,.069,SKIN,sides=14,end_radius=.076)
    mesh.ball((x+.035,y,z),(.084,.12,.059),SKIN,sides=14,rings=9)
    for i in range(4):
        yy=y+.066-i*.042
        finger(mesh,[(x+.06,yy,z-.018),(x-.007,yy-.012,z-.059),(x-.043,yy-.006,z-.025)],.023 if i<3 else .020)
    finger(mesh,[(x+.059,y+.025,z+.023),(x+.018,y+.104,z+.035),(x-.044,y+.085,z+.067)],.028)


def support_hand(mesh,center):
    x,y,z=center;wrist=(x-.065,y-.09,z-.15)
    sleeve(mesh,(-.37,-.85,.30),wrist,.205)
    mesh.beam(wrist,center,.069,SKIN,sides=14,end_radius=.074)
    mesh.ball((x-.016,y,z),(.084,.118,.058),SKIN,sides=14,rings=9)
    for i in range(4):
        zz=z-.05+i*.039
        finger(mesh,[(x+.005,y-.032,zz),(x+.055,y+.027,zz),(x+.067,y+.076,zz+.012)],.021)
    finger(mesh,[(x-.044,y+.029,z-.02),(x-.023,y+.12,z+.007),(x+.03,y+.105,z+.053)],.027)


def ring(mesh,center,radius,wire,color,normal=(0,0,1),segments=18):
    axis=vector(normal);axis/=np.linalg.norm(axis)
    across=np.cross(axis,(0,1,0) if abs(axis[1])<.9 else (1,0,0));across/=np.linalg.norm(across);up=np.cross(axis,across)
    points=[vector(center)+radius*(math.cos(k*math.tau/segments)*across+math.sin(k*math.tau/segments)*up) for k in range(segments)]
    for a,b in zip(points,points[1:]+points[:1]):mesh.beam(a,b,wire,color,sides=6)


def firearm(kind):
    mesh=Mesh();heavy=kind=='heavy'
    origin=vector((.42,-.33,.82) if heavy else (.34,-.38,.78))
    forward=vector((-.18,.40,1) if heavy else (-.15,.42,1));forward/=np.linalg.norm(forward)
    right=np.cross((0,1,0),forward);right/=np.linalg.norm(right);up=np.cross(forward,right)
    def p(point):x,y,z=point;return origin+right*x+up*y+forward*z
    gun=Mesh()
    if heavy:
        box(gun,(0,0,-.05),(.145,.16,.60),(77,81,75))
        box(gun,(0,.087,-.02),(.136,.014,.52),(101,105,95))
        box(gun,(.073,-.005,-.07),(.005,.057,.12),(30,36,31))
        box(gun,(.078,-.045,-.11),(.008,.015,.15),(100,105,95))
        box(gun,(0,-.035,-.44),(.105,.175,.21),DARK)
        box(gun,(0,.018,.38),(.14,.125,.43),(62,68,61))
        for z in (.23,.32,.41,.50):
            box(gun,(.071,.015,z),(.006,.055,.036),(23,29,25),0)
        gun.beam((0,.027,.59),(0,.027,1.57),.019,(58,63,59),sides=14)
        box(gun,(0,.027,1.64),(.11,.09,.16),(78,82,76),.35)
        for z in (1.60,1.65,1.70):box(gun,(.056,.027,z),(.004,.045,.02),(24,30,26),0)
        box(gun,(0,-.17,-.15),(.087,.25,.12),DARK)
        box(gun,(0,-.18,.14),(.11,.26,.18),(53,60,52))
        for z in (-.04,.26):box(gun,(0,.115,z),(.068,.10,.045),DARK)
        gun.beam((0,.21,-.19),(0,.21,.42),.059,DARK,sides=18)
        gun.beam((0,.21,-.31),(0,.21,-.18),.092,STEEL,sides=18,end_radius=.06)
        gun.beam((0,.21,.42),(0,.21,.53),.060,STEEL,sides=18,end_radius=.080)
        gun.beam((0,.21,-.314),(0,.21,-.31),.079,(37,54,55),sides=24)
        angles=[1.9+k*.10 for k in range(14)]
        crescent=[(r*math.cos(t),.21+r*math.sin(t),-.317) for r,sequence in ((.074,angles),(.055,angles[::-1])) for t in sequence]
        gun.polygon(crescent,(93,110,103))
        gun.beam((0,.275,.10),(0,.325,.10),.038,(58,65,57),sides=14)
        gun.beam((.045,.21,.10),(.085,.21,.10),.029,(66,72,64),sides=12)
        for side in (-1,1):
            gun.beam((side*.07,-.04,.48),(side*.09,-.09,.88),.012,(66,72,62),sides=8)
            box(gun,(side*.09,-.09,.88),(.035,.025,.065),DARK)
        ring(gun,(0,-.12,-.045),.065,.012,DARK,normal=(1,0,0))
        box(gun,(.08,-.015,-.07),(.02,.035,.15),(91,96,86))
        muzzle=p((0,.027,1.73))
    else:
        box(gun,(0,.025,.16),(.103,.105,.43),(74,78,73),.35)
        box(gun,(0,-.043,.08),(.092,.045,.35),DARK)
        box(gun,(0,-.16,-.02),(.088,.24,.125),(45,51,43),.28)
        for y in (-.10,-.14,-.18,-.22):box(gun,(.045,y,-.015),(.005,.009,.08),(62,67,57))
        for z in (-.015,.01,.035,.06,.085):box(gun,(.052,.032,z),(.004,.067,.006),(40,46,40),0)
        gun.beam((0,.025,.377),(0,.025,.386),.026,(23,28,25),sides=16)
        box(gun,(0,.087,.33),(.022,.02,.025),(39,45,38))
        for side in (-1,1):box(gun,(side*.032,.087,-.018),(.021,.022,.025),(37,43,37))
        ring(gun,(0,-.112,.125),.063,.012,DARK,normal=(1,0,0))
        box(gun,(.054,-.032,.025),(.007,.018,.085),(99,103,91))
        muzzle=p((0,.025,.39))
    mesh.faces.extend((tuple(p(v) for v in points),color) for points,color in gun.faces)
    grip=p((.03,-.20,-.18 if heavy else -.025))
    right_hand(mesh,grip)
    support_hand(mesh,p((-.10,-.13,.34))+vector((0,0,-.045)) if heavy else grip+vector((-.07,-.015,.045)))
    return mesh,muzzle


def grenade(kind):
    mesh=Mesh();center=(.34,-.29,.83)
    right_hand(mesh,(.383,-.40,.77))
    if kind=='frag':
        mesh.ball(center,(.103,.14,.098),(95,105,65),sides=18,rings=13)
        for y in (-.38,-.32,-.26,-.20):
            radius=.103*math.sqrt(max(.05,1-((y+.29)/.14)**2))
            ring(mesh,(.34,y,.83),radius,.0035,(53,64,39),normal=(0,1,0),segments=22)
        for angle in (.25,1.3,2.35,3.4,4.45,5.5):
            points=[]
            for k in range(11):
                latitude=-1.25+k*.25
                points.append((.34+.104*math.cos(latitude)*math.cos(angle),-.29+.141*math.sin(latitude),.83+.099*math.cos(latitude)*math.sin(angle)))
            for a,b in zip(points,points[1:]):mesh.beam(a,b,.0035,(53,64,39),sides=5)
    else:
        mesh.beam((.34,-.44,.83),(.34,-.15,.83),.09,(112,119,89),sides=22)
        mesh.beam((.34,-.31,.83),(.34,-.25,.83),.092,(188,178,121),sides=22)
        for y in (-.435,-.155):mesh.beam((.34,y-.005,.83),(.34,y+.005,.83),.094,(75,82,64),sides=22)
        for y in (-.35,-.37):box(mesh,(.34,y,.739),(.07,.004,.002),(64,74,54),0)
    mesh.beam((.34,-.15,.83),(.34,-.115,.83),.034,(74,79,67),sides=14)
    mesh.beam((.32,-.11,.82),(.405,-.13,.82),.015,(104,111,91),sides=8)
    mesh.beam((.405,-.13,.82),(.451,-.33,.84),.014,(108,115,94),sides=8)
    mesh.beam((.451,-.33,.84),(.44,-.41,.84),.014,(108,115,94),sides=8)
    ring(mesh,(.28,-.098,.81),.033,.0045,(150,156,132),normal=(.1,.2,1))
    return mesh,None


def knife():
    mesh=Mesh();right_hand(mesh,(.38,-.56,.77))
    a=vector((.35,-.41,.82));tip=vector((.17,.18,1.12));axis=tip-a;axis/=np.linalg.norm(axis)
    side=np.cross(axis,(0,0,1));side/=np.linalg.norm(side);normal=np.cross(side,axis)
    mesh.beam(a-axis*.25,a,.033,(43,50,42),sides=12)
    for t in (.05,.09,.13,.17,.21):ring(mesh,a-axis*t,.034,.0035,(68,76,62),normal=axis,segments=12)
    mesh.beam(a-side*.085,a+side*.085,.018,(94,103,92),sides=10)
    heel=a+axis*.035;shoulder=tip-axis*.13
    left=heel-side*.048;right=heel+side*.048;back=shoulder+side*.037
    ridge0=heel+normal*.011;ridge1=shoulder+normal*.009
    mesh.polygon([left,ridge0,ridge1,tip],(178,188,176))
    mesh.polygon([ridge0,right,back,tip,ridge1],(111,124,115))
    mesh.polygon([left,heel-normal*.01,shoulder-normal*.01,tip],(94,108,99))
    mesh.polygon([left,right,heel-normal*.01],(142,153,139))
    return mesh,None


def model(kind):return firearm(kind) if kind in ('heavy','pistol') else knife() if kind=='knife' else grenade(kind)


def weapon_image(kind):
    mesh,_=model(kind)
    palette=((111,119,78),(77,89,55),(133,133,89),(58,72,46))
    mesh.faces=[(points,palette[CAMO.index(color)] if color in CAMO else color) for points,color in mesh.faces]
    return bake(mesh,384,384,perspective=True)


def replace_views():
    """Replace RGBA equipment views, preserving all other prepared atlas records."""
    import gzip,struct
    path=ROOT/'assets/visuals.ffz';data=gzip.decompress(path.read_bytes())
    if data[:8]!=b'FFART007':raise ValueError('Prepared FFART007 required')
    offset=12+1024;out=bytearray(data[:offset])
    names=('assault','sniper','smg','heavy','pistol','frag','smoke','knife')
    for i,name in enumerate(names):
        w,h=struct.unpack_from('<HH',data,offset);end=offset+4+w*h*4
        if i<3:out+=data[offset:end]
        else:
            from PIL import Image
            image=Image.open(ROOT/f'assets/art/weapon-{name}.png').convert('RGBA')
            if image.size!=(384,384):raise ValueError('Prepared 384-square RGBA view required')
            out+=struct.pack('<HH',384,384)+image.tobytes('raw','BGRA')
        offset=end
    out+=data[offset:]
    target=path.with_suffix('.tmp');target.write_bytes(gzip.compress(out,compresslevel=9,mtime=0));target.replace(path)


def build():
    for name in ('heavy','pistol','frag','smoke','knife'):
        weapon_image(name).save(ROOT/f'assets/art/weapon-{name}.png')
        _,muzzle=model(name)
        if muzzle is not None:print(name,'muzzle',round(.44+muzzle[0]/muzzle[2]*.43,4),round(.42-muzzle[1]/muzzle[2]*.43,4),flush=True)
    replace_views()
if __name__=='__main__':build()
