#!/usr/bin/env python3
"""Assemble an offline game package from prepared binaries and map data; no downloads."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import tempfile
import zipfile
from linux_binary import inspect as inspect_linux

ROOT=Path(__file__).resolve().parents[1]

def package(platform, output, sdl_source=None):
    info=json.loads((ROOT/'data/sources.json').read_text())
    mapfile=ROOT/'data/sector-01.dcm.gz'
    if hashlib.sha256(mapfile.read_bytes()).hexdigest()!=info['map_sha256']:
        raise ValueError('Prepared map does not match data/sources.json')
    if platform=='windows':
        binary=ROOT/'build/windows/frankenforce.exe'
        if not sdl_source or not sdl_source.is_file():
            raise ValueError('Windows package requires --sdl-source path/to/SDL-1.2.15.tar.gz for the bundled LGPL library')
        if hashlib.sha256(sdl_source.read_bytes()).hexdigest()!='d6d316a793e5e348155f0dd93b979798933fb98aa1edebcc108829d6474aad00':
            raise ValueError('Unexpected SDL source archive checksum')
        files=[(ROOT/'build/windows/frankenforce-editor.exe','frankenforce-editor.exe'),(binary,'frankenforce.exe'),(ROOT/'run.bat','run.bat'),(ROOT/'build/windows/SDL.dll','SDL.dll'),(sdl_source,'LICENSES/SDL-1.2.15.tar.gz')]
    else:
        binary=ROOT/'build/linux/frankenforce'
        library=ROOT/'build/linux/lib/libSDL-1.2.so.0'
        binary_info=inspect_linux(binary)
        library_info=inspect_linux(library,library=True)
        if not sdl_source or not sdl_source.is_file():
            raise ValueError('Linux package requires --sdl-source for bundled native SDL 1.2')
        if hashlib.sha256(sdl_source.read_bytes()).hexdigest()!='d6d316a793e5e348155f0dd93b979798933fb98aa1edebcc108829d6474aad00':
            raise ValueError('Unexpected SDL source archive checksum')
        editor_info=inspect_linux(ROOT/'build/linux/frankenforce-editor')
        files=[(ROOT/'build/linux/frankenforce-editor','frankenforce-editor'),(binary,'frankenforce'),(ROOT/'run.sh','run.sh'),
               (library,'lib/libSDL-1.2.so.0'),(sdl_source,'LICENSES/SDL-1.2.15.tar.gz'),
               (ROOT/'build/linux/SDL-compat.patch','LICENSES/SDL-compat.patch'),
               (ROOT/'build/linux/build-info.json','build-info.json')]
    files += [(p,'missions/'+p.name) for p in (ROOT/'missions').iterdir() if p.suffix in ('.lua','.txt','.md')]
    files += [(ROOT/'assets/visuals.ffz','assets/visuals.ffz'),(ROOT/'assets/logo.ffz','assets/logo.ffz'),(ROOT/'assets/art/PROMPTS.md','assets/art/PROMPTS.md')]
    files += [(p,'assets/audio/'+p.name) for p in (ROOT/'assets/audio').iterdir() if p.suffix in ('.wav','.mid','.md','.json')]
    files += [(mapfile,'data/sector-01.dcm.gz'),(ROOT/'data/sources.json','data/sources.json'),
              (ROOT/'LICENSE','LICENSE'),(ROOT/'NOTICE','NOTICE'),(ROOT/'LICENSING.md','LICENSING.md'),(ROOT/'THIRD_PARTY.md','THIRD_PARTY.md'),
              (ROOT/'data/MAP-LICENSE.txt','data/MAP-LICENSE.txt'),(ROOT/'data/FORMAT.md','data/FORMAT.md')]
    files += [(p,'LICENSES/'+p.name) for p in (ROOT/'LICENSES').glob('*.txt')]
    if output.exists():raise ValueError('Package already exists; choose a fresh output name')
    output.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='frankenforce-package-') as temp:
        root=Path(temp)/'frankenforce';root.mkdir()
        for source,target in files:
            if source.is_symlink() or not source.is_file():raise ValueError('Missing regular input: '+str(source))
            dest=root/target;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,dest)
        (root/'SPIELEN.txt').write_text(
            'FRANKENFORCE\n\nStart: run.bat (Windows) oder ./run.sh (Linux).\n'
            'Die Karte ist fertig enthalten. Kein Import und keine Downloads beim Start.\n'
            'WASD: Bewegung; Maus: Blick; links: Feuer; rechts: Zielen; Esc: Menue.\n'
            '1-4: Primaerwaffe, Seitenwaffe, Wurfmittel, Messer; Mausrad: Wechsel/Zoom.\n'
            'R: Nachladen aus begrenzter Reserve. Ausruestung bestimmt Munitionsvorrat.\n'
            'Einzelspieler und LAN im Hauptmenue.\n'
            'Editor: frankenforce-editor.exe (Windows) oder ./frankenforce-editor (Linux).\n'
            'Bedienung und Skriptfunktionen: missions/README.md.\n'
            'Linux: x86-64, glibc ab 2.12, X11/XWayland, libX11 und libasound.\n'
            'SDL 1.2 liegt unter lib/ bei. Kein Compiler zum Spielen erforderlich.\n'
            ,encoding='utf-8')
        manifest={p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(root.rglob('*')) if p.is_file()}
        metadata={'project':'Frankenforce','platform':platform,'map_sha256':info['map_sha256'],'files':manifest}
        if platform=='linux':metadata['elf']={'application':binary_info,'editor':editor_info,'SDL':library_info}
        (root/'package.json').write_text(json.dumps(metadata,indent=2)+'\n')
        staging=output.with_name(output.name+'.tmp')
        if staging.exists():raise ValueError('Staging archive already exists')
        try:
            with zipfile.ZipFile(staging,'w',zipfile.ZIP_DEFLATED,strict_timestamps=False) as archive:
                for p in sorted(root.rglob('*')):
                    if p.is_file():archive.write(p,p.relative_to(Path(temp)))
            staging.replace(output)
        finally:
            staging.unlink(missing_ok=True)
    print(output,output.stat().st_size,'bytes; editor, missions and prepared map included; no mapbuilder or raw acquisition data')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--platform',choices=('linux','windows'),required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--sdl-source',type=Path)
    a=parser.parse_args()
    try:package(a.platform,a.output,a.sdl_source)
    except (OSError,ValueError) as e:parser.error(str(e))
