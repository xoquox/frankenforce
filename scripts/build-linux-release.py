#!/usr/bin/env python3
"""Build a generic x86-64/glibc Linux release in a pinned, isolated toolchain."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import urllib.request

ROOT=Path(__file__).resolve().parents[1]
IMAGE='quay.io/pypa/manylinux2010_x86_64@sha256:3b5eb5ab9bc73b93740ae4eda9962078951cd3bb7efe837b770360e78c7366fb'
SOURCES={
 'SDL-1.2.15.tar.gz':('https://www.libsdl.org/release/SDL-1.2.15.tar.gz','d6d316a793e5e348155f0dd93b979798933fb98aa1edebcc108829d6474aad00'),
 'zlib-1.2.13.tar.gz':('https://zlib.net/fossils/zlib-1.2.13.tar.gz','b3a24de97a8fdbc835b9833169501030b8977031bcb54b3b3ac13740f846ab30'),
 'alsa-lib-1.0.29.tar.bz2':('https://www.alsa-project.org/files/pub/lib/alsa-lib-1.0.29.tar.bz2','73043c35eb9636be0f4af6a240235c213f12a25feb1f04aeeac8cb7e30fcbdd0')
}
COMMAND=r'''set -eu
mkdir -p /tmp/ff-build /out/lib /out/test-runtime
cd /tmp/ff-build
tar xf /input/alsa-lib-1.0.29.tar.bz2
cd alsa-lib-1.0.29
./configure --prefix=/tmp/ff-deps --disable-static --disable-python --disable-alisp
make -j2
make install
cd /tmp/ff-build
tar xf /input/zlib-1.2.13.tar.gz
cd zlib-1.2.13
./configure --static
make -j2
cd /tmp/ff-build
tar xf /input/SDL-1.2.15.tar.gz
cd SDL-1.2.15
/opt/python/cp310-cp310/bin/python3 /input/sdl12_patches.py . /out/SDL-compat.patch
CPPFLAGS=-I/tmp/ff-deps/include LDFLAGS=-L/tmp/ff-deps/lib CFLAGS='-O2 -march=x86-64 -mtune=generic' ./configure --prefix=/tmp/ff-sdl --enable-shared --disable-static --enable-audio --enable-alsa --enable-alsa-shared --disable-pulseaudio --disable-esd --disable-arts --disable-cdrom --disable-joystick --disable-video-opengl --disable-video-dga --disable-video-fbcon --disable-video-directfb --disable-video-svga --disable-video-aalib --enable-video-x11 --enable-x11-shared
make -j2
make install
gcc -std=c99 -O2 -march=x86-64 -mtune=generic -Wall -Wextra -pedantic -D_POSIX_C_SOURCE=200112L -DFF_X11 -DFF_ALSA_MIDI -I/tmp/ff-deps/include -I/tmp/ff-build/zlib-1.2.13 $(/tmp/ff-sdl/bin/sdl-config --cflags) /input/src/*.c /input/vendor/lua/*.c -o /out/frankenforce -L/tmp/ff-sdl/lib -L/tmp/ff-deps/lib -Wl,-rpath,'$ORIGIN/lib' -lSDL /tmp/ff-build/zlib-1.2.13/libz.a -lX11 -lasound -lm -lrt -ldl -lpthread
gcc -std=c99 -O2 -march=x86-64 -mtune=generic -Wall -Wextra -pedantic -D_POSIX_C_SOURCE=200112L -DFF_X11 -DFF_ALSA_MIDI -I/tmp/ff-deps/include -I/tmp/ff-build/zlib-1.2.13 $(/tmp/ff-sdl/bin/sdl-config --cflags) /input/editor/main.c -I/input/src @EDITOR_SOURCES@ /input/vendor/lua/*.c -o /out/frankenforce-editor -L/tmp/ff-sdl/lib -L/tmp/ff-deps/lib -Wl,-rpath,'$ORIGIN/lib' -lSDL /tmp/ff-build/zlib-1.2.13/libz.a -lX11 -lasound -lm -lrt -ldl -lpthread
cp -L /tmp/ff-sdl/lib/libSDL-1.2.so.0 /out/lib/libSDL-1.2.so.0
cp -L /tmp/ff-deps/lib/libasound.so.2 /out/test-runtime/libasound.so.2
strip /out/frankenforce /out/frankenforce-editor /out/lib/libSDL-1.2.so.0
readelf -l /out/frankenforce
readelf -d /out/frankenforce
readelf --version-info /out/frankenforce /out/lib/libSDL-1.2.so.0
'''
def build(offline):
    inputs=ROOT/'build/linux-inputs';inputs.mkdir(parents=True,exist_ok=True)
    out=ROOT/'build/linux';out.mkdir(parents=True,exist_ok=True)
    for name,(url,digest) in SOURCES.items():
        path=inputs/name
        if not path.exists():
            if offline:raise ValueError('Missing source archive: '+name)
            with urllib.request.urlopen(url,timeout=60) as response:data=response.read()
            if hashlib.sha256(data).hexdigest()!=digest:raise ValueError('Checksum mismatch: '+name)
            path.write_bytes(data)
        if hashlib.sha256(path.read_bytes()).hexdigest()!=digest:raise ValueError('Checksum mismatch: '+name)
    shutil.copy2(ROOT/'scripts/sdl12_patches.py',inputs/'sdl12_patches.py')
    source=inputs/'src';source.mkdir(exist_ok=True)
    for path in (ROOT/'src').iterdir():
        if path.suffix in ('.c','.h'):shutil.copy2(path,source/path.name)
    for cached in (inputs/'vendor/lua').glob('*'):
        if cached.is_file():cached.chmod(cached.stat().st_mode | 0o200)
    shutil.copytree(ROOT/'vendor/lua',inputs/'vendor/lua',dirs_exist_ok=True)
    (inputs/'editor').mkdir(exist_ok=True)
    shutil.copy2(ROOT/'editor/main.c',inputs/'editor/main.c')
    common=' '.join('/input/src/'+p.name for p in sorted((ROOT/'src').glob('*.c')) if p.name!='main.c')
    (inputs/'build.sh').write_text(COMMAND.replace('@EDITOR_SOURCES@',common))
    docker=['docker','run','--rm','--network','none','--user',f'{os.getuid()}:{os.getgid()}',
            '-v',f'{inputs.resolve()}:/input:ro','-v',f'{out.resolve()}:/out',IMAGE,'bash','/input/build.sh']
    with (out/'build.log').open('w') as log:subprocess.run(docker,stdout=log,stderr=subprocess.STDOUT,check=True)
    info={'project':'Frankenforce','architecture':'x86_64','toolchain_image':IMAGE,
          'glibc_build_baseline':'2.12','interpreter':'/lib64/ld-linux-x86-64.so.2',
          'sources':{name:digest for name,(_,digest) in SOURCES.items()},
          'runtime':'glibc, X11 and ALSA system libraries; bundled native SDL 1.2',
          'old_kernel_tested':False}
    (out/'build-info.json').write_text(json.dumps(info,indent=2)+'\n')
    print('Generic Linux build:',out,'; log:',out/'build.log')
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--offline',action='store_true');args=parser.parse_args()
    try:build(args.offline)
    except (OSError,ValueError,subprocess.CalledProcessError) as error:parser.error(str(error))
