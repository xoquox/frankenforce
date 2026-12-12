"""Authoritative four-slot inventory and physical projectiles over real UDP."""
import gzip,os,re,socket,struct,subprocess,tempfile,time
from pathlib import Path
from integration import header,receive,mission_fixture
ROOT=Path(__file__).resolve().parents[1]
def run():
    with tempfile.TemporaryDirectory(prefix='frankenforce-arsenal-net-') as name:
        folder=Path(name);terrain=folder/'flat.gz';n=2048
        mission_fixture(folder,'flat.gz')
        with gzip.open(terrain,'wb') as f:
            f.write(struct.pack('<8sI7dI',b'DCMAP005',n,2.,0.,4096.,0.,0.,2048.,2048.,0));f.write(bytes(n*n*5));f.write(struct.pack('<I',0))
        with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
        env=dict(os.environ,FRANKENFORCE_CONFIG=str(folder/'settings.cfg'))
        with (folder/'server.log').open('w') as log:
            server=subprocess.Popen([str(ROOT/'frankenforce'),'--server','--map',str(terrain),'--port',str(port),'--seconds','18','--no-audio'],cwd=folder,env=env,stdout=log,stderr=subprocess.STDOUT)
            try:
                deadline=time.monotonic()+6
                while 'SERVER READY' not in (folder/'server.log').read_text():
                    assert server.poll() is None,(folder/'server.log').read_text()
                    assert time.monotonic()<deadline;time.sleep(.025)
                map_hash=int(re.search(r'Netzkarte ([0-9a-f]{8})',(folder/'server.log').read_text())[1],16)
                with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
                    sock.settimeout(3);sock.connect(('127.0.0.1',port));token=912
                    hello=bytearray(header(1,255,1,token,map_hash));hello[7]=3|(3<<2);struct.pack_into('!I',hello,20,1<<2)
                    sock.send(hello);reply=receive(sock,3);player=reply[6];offset=24+player*44;seq=2
                    def command(slot,buttons=0):
                        nonlocal seq
                        sock.send(header(2,player,seq,token,map_hash)+struct.pack('!iiiiI',0,0,0,0,128|(slot<<8)|buttons));seq+=1
                    def snapshot(weapon,ammo=None):
                        deadline=time.monotonic()+6
                        while time.monotonic()<deadline:
                            data=receive(sock,3);state=struct.unpack_from('!I',data,offset+24)[0];animation=struct.unpack_from('!I',data,offset+40)[0]
                            if ((state>>11)&3)|((animation>>31)<<2)==weapon and (ammo is None or state&255==ammo):return data
                        raise AssertionError('Inventory snapshot missing')
                    inventory=receive(sock,8);assert len(inventory)==44
                    assert tuple(inventory[24:28])==(3,0,1,0)
                    assert struct.unpack_from('!4H',inventory,36)==(40,90,0,0)
                    command(1);snapshot(4,15);command(1,1);snapshot(4,14);command(0);snapshot(3,10)
                    command(0,1);snapshot(3,9);command(0)
                    trace=receive(sock,7)
                    assert len(trace)==24+trace[7]*36 and len(trace)<1473
                    heavy=[trace[24+i*36:60+i*36] for i in range(trace[7]) if struct.unpack_from('!I',trace,24+i*36+32)[0]==3]
                    assert heavy and struct.unpack_from('!I',heavy[0],28)[0]&65535==850
                    command(0,16);time.sleep(.12);command(0);snapshot(3,10)
                    inventory=receive(sock,8)
                    deadline=time.monotonic()+2
                    while struct.unpack_from('!H',inventory,36)[0]!=39:
                        assert time.monotonic()<deadline;inventory=receive(sock,8)
                    command(3);snapshot(7,1);command(2);snapshot(6,4);command(2,1);snapshot(6,3);command(2)
                    blast=receive(sock,9,5);assert len(blast)==24+blast[7]*24 and blast[7]>0
                    assert any(struct.unpack_from('!I',blast,24+i*24+20)[0]==1 for i in range(blast[7]))
                    command(0);snapshot(3,10)
                print('ARSENAL UDP PASS: selected loadout, pistol/knife/smoke IDs, persistent magazines, finite reserve reload, ballistic tracer velocity and replicated smoke')
            finally:
                if server.poll() is None:server.terminate()
                server.wait(timeout=4)
if __name__=='__main__':run()
