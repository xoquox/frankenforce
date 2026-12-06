"""Fixed CPU-rasterized parked vehicles; no camera-facing world geometry."""
import math
VEHICLES = ((1.78,4.25,1.48),(1.95,4.9,2.15),(2.12,5.8,2.8))

def mesh(kind, paint):
    """Original compact parked-vehicle surfaces in local metres."""
    w, length, height = VEHICLES[kind]
    colors = ((126, 40, 35), (185, 183, 166), (40, 66, 82))
    body = colors[paint]
    faces = []

    def quad(points, color, center=None):
        # Outward winding allows the game to reject hidden back surfaces.
        a,b,c=points[:3]
        u=[b[i]-a[i] for i in range(3)];v=[c[i]-a[i] for i in range(3)]
        normal=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
        center=(0,height*.5,0) if center is None else center
        middle=[sum(p[i] for p in points)/len(points)-center[i] for i in range(3)]
        if sum(normal[i]*middle[i] for i in range(3))<0:points=points[::-1]
        faces.append((points,color))

    def box(x0, x1, y0, y1, z0, z1, color):
        quad([(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0)],color,((x0+x1)/2,(y0+y1)/2,(z0+z1)/2))
        quad([(x1,y0,z1),(x0,y0,z1),(x0,y1,z1),(x1,y1,z1)],color,((x0+x1)/2,(y0+y1)/2,(z0+z1)/2))
        quad([(x0,y0,z1),(x0,y0,z0),(x0,y1,z0),(x0,y1,z1)],color,((x0+x1)/2,(y0+y1)/2,(z0+z1)/2))
        quad([(x1,y0,z0),(x1,y0,z1),(x1,y1,z1),(x1,y1,z0)],color,((x0+x1)/2,(y0+y1)/2,(z0+z1)/2))
        quad([(x0,y1,z0),(x1,y1,z0),(x1,y1,z1),(x0,y1,z1)],color,((x0+x1)/2,(y0+y1)/2,(z0+z1)/2))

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
    return faces


def geometry(kind,paint,x,z,base,yaw,points):
    from .village import pack
    sa,ca=math.sin(yaw),math.cos(yaw)
    faces=[]
    for polygon,color in mesh(kind,paint):
        vertices=[(x+ca*px+sa*pz,base+py,z-sa*px+ca*pz,0.,0.) for px,py,pz in polygon]
        material=0x1000000 | (color[0]<<16) | (color[1]<<8) | color[2]
        for k in range(1,len(vertices)-1):
            a,b,c=vertices[0],vertices[k],vertices[k+1]
            # Skip degenerate triangles at polygon poles.
            ab=[b[i]-a[i] for i in range(3)];ac=[c[i]-a[i] for i in range(3)]
            normal=(ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0])
            if sum(n*n for n in normal)>1e-10:faces.append((material,a,b,c))
    w,length,height=VEHICLES[kind]
    return pack(points,base,base+height,0,sa,ca,0,w/2,0,(11<<16)|kind*3+paint,faces)


def rebuild_prepared_map():
    """Rebake parked surfaces from a prepared map, without GIS or downloads."""
    import gzip
    import hashlib
    import json
    from pathlib import Path
    import struct
    root=Path(__file__).resolve().parents[1]
    path=root/'data/sector-01.dcm.gz';metadata=root/'data/sources.json'
    data=gzip.decompress(path.read_bytes())
    if data[:8] not in (b'DCMAP010',b'DCMAP011',b'DCMAP012',b'DCMAP013',b'DCMAP014',b'DCMAP015'):raise ValueError('Prepared vehicle records required')
    n=struct.unpack_from('<I',data,8)[0];trees=struct.unpack_from('<I',data,68)[0]
    offset=72+n*n*5+trees*16;count=struct.unpack_from('<I',data,offset)[0];offset+=4
    output=bytearray(data[:offset]);output[:8]=data[:8]
    for _ in range(count):
        h=struct.unpack_from('<7f4I',data,offset)
        size=44+h[9]*8+h[10]*64
        if h[8]>>16==11:
            points=[struct.unpack_from('<2f',data,offset+44+i*8) for i in range(h[9])]
            x=sum(p[0] for p in points)/len(points);z=sum(p[1] for p in points)/len(points)
            variant=h[8]&65535
            output+=geometry(variant//3,variant%3,x,z,h[0],math.atan2(h[3],h[4]),points)
        else:output+=data[offset:offset+size]
        offset+=size
    if data[:8] in (b'DCMAP013',b'DCMAP014',b'DCMAP015'):output+=data[offset:offset+32];offset+=32
    if offset!=len(data):raise ValueError('Unexpected map trailer')
    staging=path.with_suffix('.tmp');staging.write_bytes(gzip.compress(output,compresslevel=9,mtime=0))
    digest=hashlib.sha256(staging.read_bytes()).hexdigest()
    info=json.loads(metadata.read_text());info['format']=data[:8].decode('ascii');info['map_sha256']=digest
    info['vehicle_representation']='Fixed compact CPU-rasterized surfaces from stored parking footprints.'
    staging.replace(path)
    metadata_tmp=metadata.with_suffix('.tmp');metadata_tmp.write_text(json.dumps(info,indent=2)+'\n');metadata_tmp.replace(metadata)
    print('Prepared parked vehicles:',digest)


if __name__=='__main__':rebuild_prepared_map()
