"""Offline preparation of original, articulated game sprites."""
import gzip
from pathlib import Path
import struct
from PIL import Image
from .actors import bake, soldier_mesh, DIRS, FRAMES

ROOT=Path(__file__).resolve().parents[1]


def build():
    records=[]
    art=ROOT/'assets/art';art.mkdir(parents=True,exist_ok=True)
    for kind,name in enumerate(('assault','sniper','smg')):
        image=Image.open(art/f'weapon-{name}.png').convert('RGBA').resize((384,384),Image.Resampling.LANCZOS)
        records.append(image)
    for frame in range(FRAMES):
        mesh=soldier_mesh(frame)
        for direction in range(DIRS):records.append(bake(mesh,100,112,direction))
        print(f'Prepared soldier pose {frame+1}/{FRAMES}',flush=True)
    data=bytearray(struct.pack('<8sI',b'FFART002',len(records)))
    for image in records:
        data+=struct.pack('<HH',*image.size)+image.tobytes('raw','BGRA')
    target=ROOT/'assets/visuals.ffz';staging=target.with_suffix('.tmp')
    staging.write_bytes(gzip.compress(data,compresslevel=9,mtime=0));staging.replace(target)
    gallery=Image.new('RGB',(DIRS*100,FRAMES*112),(123,132,115))
    for frame in range(FRAMES):
        for direction in range(DIRS):
            image=records[3+frame*DIRS+direction]
            gallery.paste(image,(direction*100,frame*112),image)
    gallery.save(art/'soldier-poses.png')
    for direction in (0,1,2):
        for aim,start in (('walk',1),('aim-walk',9)):
            frames=[]
            for k in range(8):
                bg=Image.new('RGB',(160,240),(123,132,115))
                image=records[3+(start+k)*8+direction].resize((160,240),Image.Resampling.NEAREST)
                bg.paste(image,(0,0),image);frames.append(bg)
            frames[0].save(art/f'{aim}-{direction}.gif',save_all=True,append_images=frames[1:],duration=100,loop=0)
    print(f'{len(records)} images; {len(data)/1048576:.2f} MiB decoded, {target.stat().st_size/1048576:.2f} MiB compressed')


if __name__=='__main__':build()
