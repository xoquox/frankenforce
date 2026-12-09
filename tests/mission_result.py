#!/usr/bin/env python3
"""Exercise completion choices and a shared mission restart with a real C client."""
import argparse,json,os,shutil,socket,subprocess,tempfile,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def run(synthetic=False):
 with tempfile.TemporaryDirectory(prefix='frankenforce-result-') as name:
  folder=Path(name);working=ROOT
  if synthetic:
   from x11_focus import fixture
   working=folder;(folder/'data').mkdir();fixture(folder/'data/sector-01.dcm.gz')
   shutil.copytree(ROOT/'missions',folder/'missions');(folder/'assets').symlink_to(ROOT/'assets',target_is_directory=True)
  env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',FRANKENFORCE_MIDI_DEVICE='none',FRANKENFORCE_CONFIG=str(folder/'settings.cfg'))
  with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as s:s.bind(('127.0.0.1',0));port=s.getsockname()[1]
  with (folder/'host.log').open('w') as log:
   host=subprocess.Popen([str(ROOT/'build/mission-result-test'),str(port)],cwd=working,env=env,stdout=log,stderr=subprocess.STDOUT)
   try:
    deadline=time.monotonic()+10
    while 'RESULT HOST READY' not in (folder/'host.log').read_text():
     assert host.poll() is None,(folder/'host.log').read_text()
     assert time.monotonic()<deadline,'Host timeout'
     time.sleep(.025)
    client=subprocess.run([str(ROOT/'frankenforce'),'--connect','127.0.0.1','--port',str(port),'--headless','--seconds','3','--weapon','2','--kit','1','--no-audio','--report',str(folder/'client.json')],cwd=working,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=10)
    assert client.returncode==0,client.stdout
    report=json.loads((folder/'client.json').read_text());assert report['connected'] and report['round']==2 and not report['won'],report
    assert report['weapon']==2 and report['kit']==1 and report['round_tick']>0,report
    assert host.wait(timeout=10)==0,(folder/'host.log').read_text()
    print((folder/'host.log').read_text())
    print('RESULT LAN PASS: C client stays connected, receives new round and keeps loadout')
   finally:
    if host.poll() is None:host.terminate();host.wait(timeout=5)
if __name__=='__main__':
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--synthetic',action='store_true');args=parser.parse_args();run(args.synthetic)
