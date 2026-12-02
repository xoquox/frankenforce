"""Offline sprite preparation. Pillow is a development dependency only."""
import gzip
import math
from pathlib import Path
import struct
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
VEHICLES = ((1.78, 4.25, 1.48), (1.95, 4.9, 2.15), (2.12, 5.8, 2.8))


def vehicle(kind, paint, direction):
    """Bake small original vehicle meshes into sixteen CPU-ready view sprites."""
    w, length, height = VEHICLES[kind]
    colors = ((126, 40, 35), (185, 183, 166), (40, 66, 82))
    body = colors[paint]
    angle = direction * math.tau / 16
    sa, ca = math.sin(angle), math.cos(angle)
    faces = []

    def quad(points, color):
        a, b, c = points[:3]
        u = [b[i] - a[i] for i in range(3)]
        v = [c[i] - a[i] for i in range(3)]
        normal = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
        norm = math.sqrt(sum(x*x for x in normal)) or 1
        shade = .77 + .22 * abs(normal[1])/norm + .08 * normal[0]/norm
        shade -= .10 * normal[2]/norm
        color = tuple(max(0, min(255, int(x*shade))) for x in color)
        depth = sum(p[0]*sa+p[2]*ca + p[1]*.03 for p in points)/len(points)
        faces.append((depth, points, color))

    def box(x0, x1, y0, y1, z0, z1, color):
        quad([(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0)],color)
        quad([(x1,y0,z1),(x0,y0,z1),(x0,y1,z1),(x1,y1,z1)],color)
        quad([(x0,y0,z1),(x0,y0,z0),(x0,y1,z0),(x0,y1,z1)],color)
        quad([(x1,y0,z0),(x1,y0,z1),(x1,y1,z1),(x1,y1,z0)],color)
        quad([(x0,y1,z0),(x1,y1,z0),(x1,y1,z1),(x0,y1,z1)],color)

    half = length/2
    box(-w/2,w/2,.36,.91,-half,half,body)
    if kind == 0:
        # A tapered passenger compartment, sloping windscreen and rear glass.
        bottom, roof = .87, height
        zl,zr = -1.35,.97
        rl,rr = -.86,.46
        quad([(-w/2,bottom,zr),(w/2,bottom,zr),(.70,roof,rr),(-.70,roof,rr)],(64,88,94))
        quad([(w/2,bottom,zl),(-w/2,bottom,zl),(-.70,roof,rl),(.70,roof,rl)],(53,75,82))
        quad([(-.70,roof,rl),(-.70,roof,rr),(.70,roof,rr),(.70,roof,rl)],body)
        for side in (-1,1):
            quad([(side*w/2,bottom,zl),(side*w/2,bottom,zr),(side*.70,roof,rr),(side*.70,roof,rl)],body)
            for a,b in ((-.95,-.22),(-.13,.69)):
                quad([(side*(w/2+.006),.98,a),(side*(w/2+.006),.98,b),(side*.715,1.39,min(b,.4)),(side*.715,1.39,max(a,-.78))],(44,68,76))
    else:
        cab_rear = -half+.18 if kind == 1 else .32
        box(-w/2,w/2,.88,height,cab_rear,half-.23,body)
        # Dark glass, separate side windows and visible door pillars.
        quad([(-w*.43,1.20,half-.22),(w*.43,1.20,half-.22),(w*.43,height-.16,half-.22),(-w*.43,height-.16,half-.22)],(45,68,77))
        for side in (-1,1):
            for z0,z1 in ((half-1.42,half-.38), (half-2.65,half-1.56),(-half+.3,-half+1.25)) if kind==1 else ((.48,half-.38),):
                quad([(side*(w/2+.006),1.2,z0),(side*(w/2+.006),1.2,z1),(side*(w/2+.006),height-.18,z1),(side*(w/2+.006),height-.18,z0)],(43,66,74))
        if kind == 2:
            box(-w*.51,w*.51,.75,height-.12,-half,.15,(178,175,161))
            for side in (-1,1):
                for y in (1.0,1.5,2.0,2.5):
                    box(side*w*.513-.008,side*w*.513+.008,y,y+.025,-half+.06,.12,(126,127,120))
    # Rubber wheels, steel hubs, bumpers, headlights, grille and registration plates.
    for z in (-half+.85,half-.83):
        for side in (-1,1):
            x = side*(w/2+.018)
            for radius,color,offset in ((.36,(24,26,25),0),(.19,(123,126,122),.012),(.065,(55,57,56),.018)):
                points=[(x+side*offset,.37+radius*math.sin(i*math.tau/16),z+radius*math.cos(i*math.tau/16)) for i in range(16)]
                quad(points,color)
            box(side*(w*.5)-.08,side*(w*.5)+.08,1.0,1.12,half-.78,half-.60,(47,49,46))
    for end in (-1,1):
        z=end*(half+.014)
        box(-w*.5,w*.5,.34,.47,z-.015,z+.015,(46,48,45))
        quad([(-.26,.49,z),(.26,.49,z),(.26,.61,z),(-.26,.61,z)],(210,210,187))
        for side in (-1,1):
            a,b=side*w*.29,side*w*.45
            quad([(a,.65,z),(b,.65,z),(b,.83,z),(a,.83,z)],(222,217,177) if end==1 else (155,37,29))
        if end==1:
            quad([(-.42,.66,z),(.42,.66,z),(.42,.80,z),(-.42,.80,z)],(39,44,43))
    canvas = Image.new('RGBA',(432,288))
    draw = ImageDraw.Draw(canvas)
    scale=432/7.6
    for _,points,color in sorted(faces,key=lambda item:item[0]):
        xy=[(216+(-x*ca+z*sa)*scale,252-y*scale+(x*sa+z*ca)*.10*scale) for x,y,z in points]
        draw.polygon(xy,fill=(*color,255))
    return canvas.resize((144,96),Image.Resampling.LANCZOS)


def soldier(sheet, direction):
    w,h=sheet.size
    cell=sheet.crop((direction%4*w//4,direction//4*h//2,(direction%4+1)*w//4,(direction//4+1)*h//2))
    bbox=cell.getbbox()
    if not bbox:raise ValueError('Empty soldier cell')
    cell=cell.crop(bbox)
    scale=min(88/cell.width,136/cell.height)
    cell=cell.resize((round(cell.width*scale),round(cell.height*scale)),Image.Resampling.LANCZOS)
    result=Image.new('RGBA',(96,144))
    result.alpha_composite(cell,((96-cell.width)//2,142-cell.height))
    return result


def build():
    records=[]
    for name in ('assault','sniper','smg'):
        records.append(Image.open(ROOT/f'assets/art/weapon-{name}.png').convert('RGBA').resize((512,512),Image.Resampling.LANCZOS))
    sheets=[Image.open(ROOT/f'assets/art/soldier-{name}.png').convert('RGBA') for name in ('idle','walk-left','walk-right')]
    for frame in (0,1,0,2):
        for direction in range(8):records.append(soldier(sheets[frame],direction))
    for kind in range(3):
        for paint in range(3):
            for direction in range(16):records.append(vehicle(kind,paint,direction))
    data=bytearray(struct.pack('<8sI',b'FFART001',len(records)))
    for image in records:
        data+=struct.pack('<HH',*image.size)
        # Bytes are little-endian ARGB, independent of host byte order.
        data+=image.tobytes('raw','BGRA')
    target=ROOT/'assets/visuals.ffz'
    target.write_bytes(gzip.compress(data,compresslevel=9,mtime=0))
    gallery=Image.new('RGB',(16*144,3*96),(117,127,114))
    for k in range(3):
        for d in range(16):gallery.paste(records[35+k*48+d],(d*144,k*96),records[35+k*48+d])
    gallery.save(ROOT/'assets/art/vehicles-preview.png')
    print(f'{len(records)} prepared images; {len(data)/1048576:.2f} MiB decoded, {target.stat().st_size/1048576:.2f} MiB compressed')


if __name__=='__main__':build()
