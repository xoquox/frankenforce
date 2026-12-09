#!/usr/bin/env python3
"""Export only reviewed project sources, never local map data or credentials."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil

ROOT = Path(__file__).resolve().parents[1]
TOP = ['LICENSE', 'LICENSING.md', 'NOTICE', 'THIRD_PARTY.md', 'README.md',
       'vendor/lua/COPYRIGHT', 'AGENTS.md', 'Makefile', 'run.sh', 'run.bat', 'PLATFORMS.md', '.gitignore', '.gitattributes']
SOURCE_DIRS = {'assets/audio': {'.wav','.mid','.md','.json'}, 'assets': {'.ffz'}, 'assets/art': {'.png','.gif','.md'}, 'src': {'.c', '.h'}, 'editor': {'.c', '.h'}, 'missions': {'.lua','.txt','.md'}, 'vendor/lua': {'.c','.h','.md'}, 'tools': {'.py'}, 'tests': {'.py', '.c'},
               'scripts': {'.py', '.sh'}, 'mapbuilder': {'.py','.md'}, 'LICENSES': {'.txt'},
               '.github/workflows': {'.yml', '.yaml'}}
LOCAL_ONLY_FILES = {'scripts/prepare-website.py', 'tests/website.py'}
DATA = ['data/README.md', 'data/MAP-LICENSE.txt', 'data/FORMAT.md', 'data/benchmark.json', 'data/forest-benchmark.json', 'data/audio-benchmark.json']


def export(destination):
    destination = destination.resolve()
    if destination == ROOT or destination in ROOT.parents:
        raise ValueError('Export must not overwrite the source project')
    if destination.exists() and any(destination.iterdir()):
        raise ValueError('Export destination must be empty')
    files = [ROOT / name for name in TOP + DATA]
    for folder, extensions in SOURCE_DIRS.items():
        files += sorted(p for p in (ROOT / folder).iterdir()
                        if p.is_file() and p.suffix in extensions)
    manifest = []
    for source in files:
        if source.relative_to(ROOT).as_posix() in LOCAL_ONLY_FILES:
            continue
        if source.is_symlink() or not source.is_file():
            raise ValueError(f'Expected a regular source file: {source}')
        relative = source.relative_to(ROOT)
        target = destination / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
        manifest.append({'path': relative.as_posix(),
                         'sha256': hashlib.sha256(target.read_bytes()).hexdigest()})
    (destination / '.source-manifest.json').write_text(
        json.dumps({'project': 'Frankenforce', 'distribution': 'source-only',
                    'files': manifest}, indent=2) + '\n')
    print(f'Exported {len(manifest)} source/license files to {destination}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    try:
        export(args.destination)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
