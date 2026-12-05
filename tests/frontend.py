#!/usr/bin/env python3
"""Exercise the real SDL event loop, settings persistence and LAN menu join."""
import json,os,pathlib,socket,subprocess,tempfile,time
ROOT=pathlib.Path(__file__).resolve().parents[1]
BIN=os.environ.get('FRANKENFORCE_BINARY',str(ROOT/'frankenforce'))
def run():
    with tempfile.TemporaryDirectory(prefix='frankenforce-ui-') as tmp:
        folder=pathlib.Path(tmp);config=folder/'config'/'settings.cfg'
        env=dict(os.environ, SDL_AUDIODRIVER='dummy', FRANKENFORCE_MIDI_DEVICE='none',SDL_VIDEODRIVER='dummy',FRANKENFORCE_CONFIG=str(config))
        def execute(args):
            p=subprocess.run([BIN,*args],cwd=ROOT,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=25)
            assert p.returncode==0,p.stdout
            return p.stdout
        output=execute(['--ui-test','--profile','balanced','--resolution','960x540','--report',str(folder/'single.json')])
        assert 'UI TEST PASS' in output,output
        r=json.loads((folder/'single.json').read_text());assert r['ui_test_stage']==13 and not r['session_active'],r
        assert 'width=1280' in config.read_text()
        config.write_text(config.read_text().replace('face=0','face=15'))
        execute(['--menu','--frames','2','--report',str(folder/'reload.json')])
        r=json.loads((folder/'reload.json').read_text());assert (r['width'],r['height'])==(1280,720) and r['tick']==0 and r['face']==15,r
        config.write_text('width=1\nheight=-1\nsensitivity=nan\n')
        execute(['--menu','--frames','1','--report',str(folder/'invalid.json')])
        r=json.loads((folder/'invalid.json').read_text());assert (r['width'],r['height'])==(960,540),r
        with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:
            probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
        with (folder/'server.log').open('w') as log:
            server=subprocess.Popen([BIN,'--server','--mission','1','--port',str(port),'--seconds','20','--report',str(folder/'server.json')],cwd=ROOT,env=env,stdout=log,stderr=subprocess.STDOUT)
            try:
                deadline=time.monotonic()+8
                while 'SERVER READY' not in (folder/'server.log').read_text():
                    assert server.poll() is None,(folder/'server.log').read_text()
                    assert time.monotonic()<deadline,'Server startup timeout'
                    time.sleep(.025)
                output=execute(['--ui-test-join','--port',str(port),'--profile','balanced','--resolution','960x540','--report',str(folder/'join.json')])
                assert 'UI JOIN TEST PASS' in output,output
                time.sleep(.15)
                server.terminate();assert server.wait(timeout=4)==0
                r=json.loads((folder/'server.json').read_text());assert r['peers']==0 and r['mission']==1,r
            finally:
                if server.poll() is None:server.terminate();server.wait(timeout=4)
        print('FRONTEND PASS: title/menu, mission and working loadout, saved settings, live in-game menu, resume, leave, LAN join and graceful disconnect')
if __name__=='__main__':run()
