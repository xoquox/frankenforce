"""Real UDP water entry, replicated swim phase and authoritative weapon lock."""
import gzip,json,os,re,socket,struct,subprocess,tempfile,time
from pathlib import Path
from integration import header,receive,mission_fixture
ROOT=Path(__file__).resolve().parents[1]

def run():
    with tempfile.TemporaryDirectory(prefix='frankenforce-swim-net-') as name:
        folder=Path(name);terrain=folder/'pond.gz';n=2048
        mission_fixture(folder,'pond.gz')
        kind=bytearray(n*n)
        for z in range(1027,1040):kind[z*n+1015:z*n+1035]=bytes([4])*20
        with gzip.open(terrain,'wb') as f:
            f.write(struct.pack('<8sI7dI',b'DCMAP005',n,2.,0.,4096.,0.,0.,2048.,2048.,0))
            f.write(bytes(n*n*2));f.write(struct.pack('<H',0x6b4d)*(n*n));f.write(kind);f.write(struct.pack('<I',0))
        with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:
            probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
        env=dict(os.environ,FRANKENFORCE_CONFIG=str(folder/'settings.cfg'))
        with (folder/'server.log').open('w') as log:
            server=subprocess.Popen([str(ROOT/'frankenforce'),'--server','--map',str(terrain),'--port',str(port),'--seconds','12'],cwd=folder,env=env,stdout=log,stderr=subprocess.STDOUT)
            try:
                deadline=time.monotonic()+6
                while 'SERVER READY' not in (folder/'server.log').read_text():
                    assert server.poll() is None,(folder/'server.log').read_text()
                    assert time.monotonic()<deadline,'Water fixture server timeout'
                    time.sleep(.025)
                map_hash=int(re.search(r'Netzkarte ([0-9a-f]{8})',(folder/'server.log').read_text())[1],16)
                with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
                    sock.settimeout(3);sock.connect(('127.0.0.1',port));token=781
                    sock.send(header(1,255,1,token,map_hash));reply=receive(sock,3);player=reply[6];offset=24+player*44
                    seq=2;saw_wading=False;deadline=time.monotonic()+6
                    while True:
                        sock.send(header(2,player,seq,token,map_hash)+struct.pack('!iiiiI',0,0,1000,0,2));seq+=1
                        reply=receive(sock,3);mode=(struct.unpack_from('!I',reply,offset+40)[0]>>27)&3
                        saw_wading|=mode==1
                        if mode==2:break
                        assert time.monotonic()<deadline,'Player failed to enter swimming mode'
                    assert saw_wading,'Wading must precede swimming'
                    ammo=struct.unpack_from('!I',reply,offset+24)[0]&255;phases=set();deadline=time.monotonic()+1
                    while time.monotonic()<deadline:
                        sock.send(header(2,player,seq,token,map_hash)+struct.pack('!iiiiI',0,0,0,0,17));seq+=1
                        reply=receive(sock,3);animation=struct.unpack_from('!I',reply,offset+40)[0]
                        assert (animation>>27)&3==2
                        state=struct.unpack_from('!I',reply,offset+24)[0]
                        assert state&255==ammo,'Deep-water fire must not consume ammo'
                        assert not state&(1<<9),'A stowed weapon must not flash'
                        phases.add(state>>24)
                    assert len(phases)>3,'Remote swimming animation must advance even while treading water'
                print('SWIMMING UDP PASS: wading, replicated swimming/phase, stowed fire and reload lock')
            finally:
                if server.poll() is None:server.terminate()
                server.wait(timeout=4)
if __name__=='__main__':run()
