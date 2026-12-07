#!/usr/bin/env python3
"""Prepare the selected logo for CPU menus, offline."""
import gzip
from pathlib import Path
import struct
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
def prepare():
    logo=Image.open(ROOT/'assets/art/frankenforce-logo.png').convert('RGBA')
    bounds=logo.getchannel('A').point(lambda alpha:255 if alpha>10 else 0).getbbox()
    if not bounds:raise ValueError('Logo contains no visible artwork')
    logo=logo.crop(bounds)
    game=logo.resize((370,65),Image.Resampling.LANCZOS)
    background=Image.new('RGBA',game.size,(182,198,143,255))
    background.alpha_composite(game)
    pixels=bytearray()
    rgba=background.tobytes()
    for i in range(0,len(rgba),4):
        r,g,b,a=rgba[i:i+4];pixels.extend((b,g,r,a))
    (ROOT/'assets/logo.ffz').write_bytes(gzip.compress(b'FFLOGO01'+struct.pack('<HH',370,65)+pixels,mtime=0))
if __name__=='__main__':prepare()
