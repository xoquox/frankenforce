"""Authoritative ferry transport, dock recall and stance replication over real UDP."""
import gzip,os,re,socket,struct,subprocess,tempfile,time,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from mapbuilder.bridges import box
from integration import BIN,ROOT,header,receive,mission_fixture

def run():
    with tempfile.TemporaryDirectory(prefix='frankenforce-ferry-') as name:
        temp=Path(name);n=2048;boat=bytearray(box([(2049,2052),(2061,2052),(2061,2058),(2049,2058)],[.1]*4,.1));struct.pack_into('<I',boat,32,13<<16)
        mission_fixture(temp,'map.gz')
        with gzip.open(temp/'map.gz','wb') as f:
            f.write(struct.pack('<8sI7dI',b'DCMAP013',n,2.,0.,4096.,0.,0.,2055.,2055.,0));f.write(bytes(n*n*2));f.write(struct.pack('<H',0x6b4d)*(n*n));f.write(bytes(n*n));f.write(struct.pack('<I',1));f.write(boat);f.write(struct.pack('<I7f',0,2055.,2055.,2055.,2067.,.1,12.,6.))
        with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as reserve:
            reserve.bind(('127.0.0.1',0));port=reserve.getsockname()[1]
        env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',FRANKENFORCE_MIDI_DEVICE='none')
        with (temp/'server.log').open('w') as log:
            server=subprocess.Popen([BIN,'--server','--map',str(temp/'map.gz'),'--port',str(port),'--seconds','14','--no-audio'],cwd=temp,env=env,stdout=log,stderr=subprocess.STDOUT)
            try:
                deadline=time.monotonic()+5
                while 'SERVER READY' not in (temp/'server.log').read_text():
                    assert server.poll() is None,(temp/'server.log').read_text()
                    assert time.monotonic()<deadline;time.sleep(.03)
                crc=int(re.search(r'Netzkarte ([0-9a-f]{8})',(temp/'server.log').read_text())[1],16)
                with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as client:
                    client.settimeout(3);client.connect(('127.0.0.1',port));client.send(header(1,255,1,123,crc));reply=receive(client,3);pid=reply[6];offset=24+pid*44;initial_z=struct.unpack_from('!i',reply,offset+4)[0];seq=2
                    deadline=time.monotonic()+7.2;seen_stance=False;moving=False;arrived=False
                    while time.monotonic()<deadline:
                        client.send(header(2,pid,seq,123,crc)+struct.pack('!iiiiI',0,0,0,0,8|64));seq+=1
                        reply=receive(client,3);position,target=struct.unpack_from('!ii',reply,len(reply)-8)
                        seen_stance|=((struct.unpack_from('!I',reply,offset+40)[0]>>29)&3)==2
                        moving|=position>100000 and struct.unpack_from('!i',reply,offset+4)[0]>initial_z+100
                        arrived|=position==1000000 and target==1000000
                        if arrived:break
                    assert moving and arrived and seen_stance,(moving,arrived,seen_stance)
                    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as caller:
                        caller.settimeout(3);caller.connect(('127.0.0.1',port));caller.send(header(1,255,1,456,crc));r=receive(caller,3);cid=r[6]
                        for k in range(2,20):
                            caller.send(header(2,cid,k,456,crc)+struct.pack('!iiiiI',0,0,0,0,8));r=receive(caller,3);p,t=struct.unpack_from('!ii',r,len(r)-8)
                            if t==0 and p<1000000:break
                        else:raise AssertionError('Empty landing did not recall ferry')
                print('FERRY UDP PASS: carried rider, replicated prone stance and route state, held E does not reverse, empty dock recalls ferry')
            finally:
                if server.poll() is None:server.terminate()
                server.wait(timeout=4)
if __name__=='__main__':run()
