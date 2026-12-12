#!/usr/bin/env python3
"""Run mission objectives and object interactions on a synthetic, level map."""
import os,shutil,subprocess,tempfile
from pathlib import Path
from x11_focus import fixture
ROOT=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='frankenforce-expansion-') as name:
 folder=Path(name);(folder/'data').mkdir();(folder/'missions').mkdir();fixture(folder/'data/sector-01.dcm.gz')
 env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy')
 p=subprocess.run([str(ROOT/'build/mission-expansion-test')],cwd=folder,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=60)
 print(p.stdout);assert p.returncode==0,p.returncode
