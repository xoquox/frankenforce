#!/usr/bin/env python3
"""Build a 32-bit Windows application with native SDL 1.2 and static zlib."""
import argparse
import hashlib
import os
import re
from pathlib import Path
import shutil
import subprocess
import tarfile
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
DOWNLOADS = {
    'SDL-devel-1.2.15-mingw32': (
        'https://www.libsdl.org/release/SDL-devel-1.2.15-mingw32.tar.gz',
        'd51eedfe7e07893d6c93a2d761c6ccc91d04b5f68a2ecabdbef83b7a1fef9cde'),
    'zlib-1.2.13': (
        'https://zlib.net/fossils/zlib-1.2.13.tar.gz',
        'b3a24de97a8fdbc835b9833169501030b8977031bcb54b3b3ac13740f846ab30'),
}


def run(command, **kwargs):
    subprocess.run(command, check=True, **kwargs)


def build(prefix, jobs):
    compiler = shutil.which(prefix + 'gcc')
    if not compiler:
        raise SystemExit('Missing compiler: ' + prefix + 'gcc')
    deps = ROOT / 'build' / 'windows-deps'
    deps.mkdir(parents=True, exist_ok=True)
    for name, (url, checksum) in DOWNLOADS.items():
        archive = deps / (name + '.tar.gz')
        if not archive.exists():
            with urllib.request.urlopen(url, timeout=120) as response:
                content = response.read()
            if hashlib.sha256(content).hexdigest() != checksum:
                raise SystemExit('Download checksum mismatch: ' + name)
            archive.write_bytes(content)
        if hashlib.sha256(archive.read_bytes()).hexdigest() != checksum:
            raise SystemExit('Cached archive checksum mismatch: ' + name)
        target = deps / ('SDL-1.2.15' if name.startswith('SDL-') else name)
        if not target.exists():
            with tarfile.open(archive) as source:
                source.extractall(deps, filter='data')
    sdl = deps / 'SDL-1.2.15'
    zlib = deps / 'zlib-1.2.13'
    env = dict(os.environ, CHOST=prefix.rstrip('-'), CC=compiler,
               AR=prefix + 'ar', RANLIB=prefix + 'ranlib')
    if not (zlib / 'libz.a').exists():
        run(['sh', './configure', '--static'], cwd=zlib, env=env)
        run(['make', '-j' + str(jobs), 'libz.a'], cwd=zlib, env=env)
    out = ROOT / 'build' / 'windows'
    out.mkdir(parents=True, exist_ok=True)
    sources = ['mission_scene', 'missions', 'main', 'world', 'net', 'render', 'menu', 'licenses', 'platform', 'udp', 'video', 'visuals', 'audio', 'midi_output']
    for target in ('frankenforce','frankenforce-editor'):
        run([compiler, '-std=c99', '-O2', '-Wall', '-Wextra', '-pedantic',
         '-D_WIN32_WINNT=0x0500', '-DWINVER=0x0500', '-D__USE_MINGW_ANSI_STDIO=1',
         '-I' + str(sdl / 'include' / 'SDL'), '-I' + str(zlib),
         *[str(ROOT / 'src' / (s + '.c')) for s in sources if s!='main'],
         str(ROOT/'src/main.c') if target=='frankenforce' else str(ROOT/'editor/main.c'),
         '-I'+str(ROOT/'src'),
         *[str(p) for p in sorted((ROOT/'vendor/lua').glob('*.c'))],
         '-o', str(out / (target+'.exe')), '-L' + str(sdl / 'lib'),
         '-lmingw32', '-lSDLmain', '-l:libSDL.dll.a', str(zlib / 'libz.a'), '-lws2_32', '-lwinmm',
         '-lm', '-static', '-static-libgcc',
         '-Wl,--major-os-version,5,--minor-os-version,0,--major-subsystem-version,5,--minor-subsystem-version,0'])
    shutil.copy2(sdl / 'bin' / 'SDL.dll', out / 'SDL.dll')
    shutil.copy2(ROOT / 'run.bat', out / 'run.bat')
    shutil.copy2(ROOT / 'LICENSES' / 'LGPL-2.1.txt', out / 'SDL-COPYING.txt')
    (out / 'SDL-SOURCE.txt').write_text(
        'SDL 1.2.15, LGPL-2.1-or-later. Corresponding upstream source:\n'
        'https://www.libsdl.org/release/SDL-1.2.15.tar.gz\n'
        'The source repository contains the application and its build procedure.\n'
        'This local build directory contains no geographic map data.\n')
    for file in ('frankenforce.exe', 'frankenforce-editor.exe', 'SDL.dll'):
        imports = subprocess.check_output([prefix + 'objdump', '-p', str(out / file)], text=True)
        (out / (file + '.imports.txt')).write_text(imports)
        dlls = set(re.findall(r'DLL Name:\s*(\S+)', imports, flags=re.I))
        if file.endswith('.exe') and any(dll.lower() not in {'kernel32.dll', 'msvcrt.dll', 'ws2_32.dll', 'sdl.dll', 'user32.dll', 'gdi32.dll', 'advapi32.dll', 'winmm.dll'} for dll in dlls):
            raise SystemExit('Unexpected application DLL dependency: ' + ', '.join(sorted(dlls)))
        # Reject common newer-runtime imports; this is not a full Win2000 certification.
        forbidden = ('GetTickCount64', 'GetModuleHandleExA', 'GetModuleHandleExW',
                     'InitializeCriticalSectionEx', 'EncodePointer', 'DecodePointer',
                     'api-ms-win-', 'ucrtbase.dll', 'libmcfgthread')
        if any(name.lower() in imports.lower() for name in forbidden):
            raise SystemExit('Post-Windows-2000 dependency detected in ' + file)
    print('Windows PE32 build:', out)
    print('Real Windows 2000 runtime validation is required for a release.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--prefix', default='i686-w64-mingw32-')
    parser.add_argument('--jobs', type=int, default=2)
    args = parser.parse_args()
    build(args.prefix, args.jobs)
