#!/usr/bin/env python3
"""Build checksum-pinned native SDL 1.2 for developer and CI use."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tarfile
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
SHA256 = 'd6d316a793e5e348155f0dd93b979798933fb98aa1edebcc108829d6474aad00'


def build(prefix, dummy, jobs):
    deps = ROOT / 'build' / 'sdl12-deps'
    deps.mkdir(parents=True, exist_ok=True)
    archive = deps / 'SDL-1.2.15.tar.gz'
    if not archive.exists():
        with urllib.request.urlopen('https://www.libsdl.org/release/SDL-1.2.15.tar.gz', timeout=120) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != SHA256:
            raise SystemExit('SDL source checksum mismatch')
        archive.write_bytes(data)
    if hashlib.sha256(archive.read_bytes()).hexdigest() != SHA256:
        raise SystemExit('Cached SDL source checksum mismatch')
    source = deps / 'SDL-1.2.15'
    if not source.exists():
        with tarfile.open(archive) as tar:
            tar.extractall(deps, filter='data')
    header = source / 'src/video/x11/SDL_x11sym.h'
    text = header.read_text()
    header.write_text(text.replace('register long *data,unsigned len',
                                  'register _Xconst long *data,unsigned len'))
    flags = ['--prefix=' + str(prefix.resolve()), '--enable-audio',
             '--disable-cdrom', '--disable-joystick', '--disable-video-opengl',
             '--disable-video-dga', '--disable-video-fbcon']
    if dummy:
        flags += ['--disable-shared', '--enable-static', '--disable-video-x11',
                  '--disable-video-directfb', '--disable-video-svga']
    subprocess.run(['sh', './configure', *flags], cwd=source, check=True)
    subprocess.run(['make', '-j' + str(jobs)], cwd=source, check=True)
    subprocess.run(['make', 'install'], cwd=source, check=True)
    print('Native SDL 1.2:', prefix.resolve())


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--prefix', type=Path, default=ROOT / 'build' / 'sdl12')
    p.add_argument('--dummy-only', action='store_true')
    p.add_argument('--jobs', type=int, default=2)
    a = p.parse_args()
    build(a.prefix, a.dummy_only, a.jobs)
