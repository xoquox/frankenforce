#!/usr/bin/env python3
"""Exercise the editor through SDL/X11 mouse and keyboard events on Xvfb."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time

ROOT=Path(__file__).resolve().parents[1]

def run(synthetic=False):
    with tempfile.TemporaryDirectory(prefix='frankenforce-editor-ui-') as name:
        folder=Path(name)
        shutil.copytree(ROOT/'missions',folder/'missions')
        if synthetic:
            from x11_focus import fixture
            (folder/'data').mkdir()
            fixture(folder/'data/sector-01.dcm.gz')
        else:
            (folder/'data').symlink_to(ROOT/'data',target_is_directory=True)
        server=subprocess.Popen(['Xvfb','-displayfd','1','-screen','0','1024x768x24','-nolisten','tcp','-ac'],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True)
        process=None
        try:
            display=server.stdout.readline().strip()
            assert display,'Xvfb failed'
            env=dict(os.environ,DISPLAY=':'+display,SDL_VIDEODRIVER='x11',SDL_AUDIODRIVER='dummy',FRANKENFORCE_MIDI_DEVICE='none',FRANKENFORCE_CONFIG=str(folder/'settings.cfg'))
            ready=time.monotonic()+5
            while subprocess.run(['xdotool','getdisplaygeometry'],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode:
                assert server.poll() is None,'Xvfb exited'
                assert time.monotonic()<ready,'Xvfb not ready'
                time.sleep(.05)
            with (folder/'editor.log').open('w') as log:
                process=subprocess.Popen([str(ROOT/'frankenforce-editor')],cwd=folder,env=env,stdout=log,stderr=subprocess.STDOUT)
                deadline=time.monotonic()+10
                window=None
                while time.monotonic()<deadline:
                    assert process.poll() is None,(process.returncode,(folder/'editor.log').read_text())
                    result=subprocess.run(['xdotool','search','--name','Frankenforce Missionseditor'],env=env,text=True,stdout=subprocess.PIPE)
                    if result.returncode==0:
                        window=result.stdout.splitlines()[0];break
                    time.sleep(.05)
                assert window,'No editor window'
                def xdo(*args):subprocess.run(['xdotool',*map(str,args)],env=env,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE);time.sleep(.12)
                def click(x,y):xdo('mousemove','--window',window,x,y,'click','1')
                xdo('windowfocus','--sync',window)
                click(810,126);click(350,375)
                click(810,572);click(970,600)
                click(810,340);xdo('key','--clearmodifiers','ctrl+a');xdo('type','--clearmodifiers','missions/gui-test.lua');xdo('key','--clearmodifiers','ctrl+s')
                saved=folder/'missions/gui-test.lua'
                deadline=time.monotonic()+5
                while not saved.exists() and time.monotonic()<deadline:time.sleep(.05)
                assert saved.exists(),(folder/'editor.log').read_text()
                script=saved.read_text();assert script.count('enemy(')==10,script
                assert ', 1, 0, 1, 0)' in script,'Enemy weapon/face controls did not reach script'
                assert 'function on_tick()' in script and 'update_goal(i)' in script
                click(870,154)
                for _ in range(4):click(970,545)
                click(870,181);click(200,300)
                click(810,599);click(600,168);click(600,272);click(600,324)
                click(300,300);click(400,300)
                xdo('key','--clearmodifiers','ctrl+s')
                script=saved.read_text();assert sum(line.startswith('goal(') for line in script.splitlines())==7,script
                assert 'object(1,' in script and script.count('object_route(')==2,script
                click(810,296)
                assert 'missions/gui-test.lua' in (folder/'missions/index.txt').read_text()
                capture=os.environ.get('FRANKENFORCE_EDITOR_CAPTURE')
                if capture:subprocess.run(['import','-window',window,capture],env=env,check=True)
                click(810,242);click(300,272);xdo('key','--clearmodifiers','ctrl+s')
                first=(folder/'missions/einsatz-01.lua').read_text();assert ', 6, ' in first
                click(810,242);click(300,168);xdo('key','--clearmodifiers','ctrl+s')
                assert (folder/'missions/einsatz-02.lua').exists()
                assert (folder/'missions/einsatz-01.lua').read_text()==first
                xdo('key','--clearmodifiers','Escape','Escape')
                assert process.wait(timeout=5)==0
                custom_index=str(len([p for p in (folder/'missions/index.txt').read_text().splitlines() if p.strip() and not p.startswith('#')])-1)
                game=subprocess.run([str(ROOT/'frankenforce'),'--headless','--quickstart','--mission',custom_index,'--seconds','.05','--no-audio'],cwd=folder,env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=15)
                assert game.returncode==0 and 'attempt to call' not in game.stdout,game.stdout
                saved.write_text(script.split('-- LOGIC\n',1)[0]+'-- LOGIC\nfunction on_tick() while 1 do end end\n')
                bounded=subprocess.run([str(ROOT/'frankenforce'),'--headless','--quickstart','--mission',custom_index,'--seconds','.05','--no-audio'],cwd=folder,env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=15)
                assert bounded.returncode==0 and 'instruction limit' in bounded.stdout,bounded.stdout
            print('EDITOR X11 PASS: mouse placement, enemy properties, editable filename, save, mission registration, variable goals, military vehicle, route and custom mission start')
        finally:
            for p in (process,server):
                if p and p.poll() is None:
                    p.terminate()
                    try:p.wait(timeout=5)
                    except subprocess.TimeoutExpired:p.kill();p.wait(timeout=5)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--synthetic',action='store_true');args=parser.parse_args();run(args.synthetic)
