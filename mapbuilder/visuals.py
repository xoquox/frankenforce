"""Offline preparation of original, articulated game sprites, fixed body poses and loadout previews."""
import gzip,struct,math
import numpy as np
from pathlib import Path
from PIL import Image
from .actors import bake,soldier_mesh,face_mesh,DIRS,FRAMES,FACE_COUNT,vector,Mesh,swimming_mesh,stance_mesh
ROOT=Path(__file__).resolve().parents[1]

def build():
    art=ROOT/'assets/art';records=[]
    for name in ('assault','sniper','smg','heavy','pistol','frag','smoke','knife'):
        records.append(Image.open(art/f'weapon-{name}.png').convert('RGBA').resize((384,384),Image.Resampling.LANCZOS))
    for frame in range(FRAMES):
        mesh=stance_mesh(frame) if frame>=42 else swimming_mesh(frame-34) if frame>=34 else soldier_mesh(frame,include_head=frame>=23)
        for direction in range(DIRS):records.append(bake(mesh,128 if frame>=26 else 100,112,direction))
        print(f'Prepared soldier pose {frame+1}/{FRAMES}',flush=True)
    for face in range(FACE_COUNT):
        mesh=face_mesh(face)
        for direction in range(DIRS):records.append(bake(mesh,100,112,direction).crop((34,0,66,40)))
    for weapon in range(4):
        for kit in range(4):
            for frame in range(1,9):records.append(bake(soldier_mesh(frame,weapon,kit,include_head=False),128,160,1))
        print('Prepared loadout weapon',weapon,flush=True)
    portraits=[]
    for face in range(FACE_COUNT):
        mesh=face_mesh(face)
        mesh.faces=[(tuple(vector((p[0]*3.5,(p[1]-1.42)*3.5+.25,p[2]*3.5)) for p in points),color) for points,color in mesh.faces]
        portraits.append(bake(mesh,96,112,0));records.append(portraits[-1])
    # A shared indexed palette bounds sprite memory independently of variant count.
    sample=Image.new('RGB',(512,((len(records)-8+15)//16)*32),(0,0,0))
    for i,image in enumerate(records[8:]):sample.paste(image.convert('RGB').resize((32,32)),((i%16)*32,(i//16)*32))
    palette=sample.quantize(colors=255,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    colors=palette.getpalette()[:255*3];colors+= [0]*(768-len(colors));palette.putpalette(colors)
    rgba=[(0,0,0,0)]+[tuple(colors[i*3:i*3+3])+(255,) for i in range(255)]
    data=bytearray(struct.pack('<8sI',b'FFART007',len(records)))
    for r,g,b,a in rgba:data+=bytes((b,g,r,a))
    for i,image in enumerate(records):
        data+=struct.pack('<HH',*image.size)
        if i<8:data+=image.tobytes('raw','BGRA');continue
        indexed=image.convert('RGB').quantize(palette=palette,dither=Image.Dither.NONE)
        indices=bytes((min(p,254)+1 if alpha>=128 else 0) for p,alpha in zip(indexed.tobytes(),image.getchannel('A').tobytes()))
        data+=indices
    Mesh.low_detail=True
    for frame in range(26,34):
        faces=[]
        for points,color in soldier_mesh(frame).faces:
            a,b,c=points;normal=np.cross(b-a,c-a)
            if float(normal@normal)<1e-12:continue
            faces.append((points,color))
        data+=struct.pack('<I',len(faces))
        for points,color in faces:
            data+=struct.pack('<9fI',*(float(c) for p in points for c in p),0xff000000|(color[0]<<16)|(color[1]<<8)|color[2])
        print('Prepared fixed body pose',frame,len(faces),'triangles',flush=True)
    Mesh.low_detail=False
    target=ROOT/'assets/visuals.ffz' ;staging=target.with_suffix('.tmp')
    staging.write_bytes(gzip.compress(data,compresslevel=9,mtime=0));staging.replace(target)
    gallery=Image.new('RGB',(DIRS*128,FRAMES*112),(123,132,115))
    for frame in range(FRAMES):
        for direction in range(DIRS):
            image=records[8+frame*DIRS+direction];gallery.paste(image,(direction*128+(128-image.width)//2,frame*112),image)
    gallery.save(art/'soldier-poses.png')
    faces=Image.new('RGB',(8*96,2*112),(123,132,115))
    for i,image in enumerate(portraits):faces.paste(image,((i%8)*96,(i//8)*112),image)
    faces.save(art/'faces.png')
    for direction in (0,1,2):
        for aim,start in (('walk',1),('aim-walk',9)):
            frames=[]
            for k in range(8):
                bg=Image.new('RGB',(160,240),(123,132,115))
                image=records[8+(start+k)*8+direction].copy()
                head=records[8+FRAMES*8+direction];image.alpha_composite(head,(34,round(-.014*math.cos(k/8*math.tau*2)*112/2.08)))
                image=image.resize((160,240),Image.Resampling.NEAREST);bg.paste(image,(0,0),image);frames.append(bg)
            frames[0].save(art/f'{aim}-{direction}.gif',save_all=True,append_images=frames[1:],duration=100,loop=0)
    print(f'{len(records)} images; {len(data)/1048576:.2f} MiB decoded, {target.stat().st_size/1048576:.2f} MiB compressed')

if __name__=='__main__':build()
