#!/usr/bin/env python3
"""Real UDP server + two C clients; malformed, mismatched and stale input checks."""
import os, json, pathlib, re, socket, struct, subprocess, tempfile, time
ROOT=pathlib.Path(__file__).resolve().parents[1]
BIN=os.environ.get('FRANKENFORCE_BINARY',str(ROOT/'frankenforce'))

def mission_fixture(folder,map_name):
    missions=folder/'missions';missions.mkdir()
    (missions/'index.txt').write_text('missions/network.lua\n')
    (missions/'network.lua').write_text(
        'mission("NETZTEST", "NETZTEST", "SEKTOR", '+json.dumps(map_name)+')\n'
        'start(map_spawn_x,map_spawn_z)\nfunction on_tick() end\n')

def header(kind,player,seq,token,map_hash):
    return b'FF12'+bytes([12,kind,player,0])+struct.pack('!IIII',seq,token,map_hash,0)

def receive(sock,kind,timeout=3):
    deadline=time.monotonic()+timeout
    while time.monotonic()<deadline:
        data=sock.recv(1500)
        if len(data)>=24 and data[5]==kind:return data
    raise AssertionError('No UDP response')

def run():
    with tempfile.TemporaryDirectory(prefix='frankenforce-net-') as tmp:
        tmp=pathlib.Path(tmp)
        sock=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);sock.bind(('127.0.0.1',0));port=sock.getsockname()[1];sock.close()
        processes=[]
        try:
            with (tmp/'server.log').open('w') as log:
                server=subprocess.Popen([BIN,'--server','--mission','1','--port',str(port),'--seconds','9','--report',str(tmp/'server.json')],cwd=ROOT,stdout=log,stderr=subprocess.STDOUT);processes.append(server)
                deadline=time.monotonic()+5
                while 'SERVER READY' not in (tmp/'server.log').read_text():
                    assert server.poll() is None,(tmp/'server.log').read_text()
                    assert time.monotonic()<deadline,'Server startup timeout'
                    time.sleep(.025)
                map_hash=int(re.search(r'Netzkarte ([0-9a-f]{8})',(tmp/'server.log').read_text())[1],16)
                with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:
                    probe.settimeout(3);probe.connect(('127.0.0.1',port))
                    probe.send(b'invalid')
                    probe.send(header(1,255,1,123,map_hash^1));reply=receive(probe,4)
                    assert struct.unpack_from('!I',reply,20)[0]==1,'Wrong-map handshake must be rejected'
                    hello=bytearray(header(1,255,2,123,map_hash));hello[7]=15<<4
                    probe.send(hello);reply=receive(probe,3)
                    assert len(reply)==1408,'Snapshot must stay below MTU'
                    assert reply[7]==1,'Host mission must be in snapshots'
                    player=reply[6];offset=24+player*44
                    assert (struct.unpack_from('!I',reply,offset+40)[0]>>20)&15==15,'Selected face must reach the server and snapshots'
                    initial=struct.unpack_from('!iii',reply,offset)
                    def command(seq,forward,buttons=0):
                        packet=bytearray(header(2,player,seq,123,map_hash));packet[7]=15
                        return packet+struct.pack('!iiiiI',0,-9000 if buttons else 0,forward,0,buttons)
                    probe.send(command(100,0));probe.send(command(99,1000))
                    # Correct token from another UDP endpoint must not control this player.
                    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as spoof:
                        spoof.sendto(command(101,1000),('127.0.0.1',port))
                    probe.send(command(102,0)[:30]) # malformed command is ignored
                    time.sleep(.25)
                    while True:
                        reply=receive(probe,3)
                        if struct.unpack_from('!I',reply,20)[0]>12:break
                    position=struct.unpack_from('!iii',reply,offset)
                    assert position[:2]==initial[:2],(initial,position,'stale/spoofed input moved player')
                    probe.send(command(103,0,1))
                    impacts=receive(probe,6)
                    assert impacts[7]>0 and len(impacts)==24+impacts[7]*20,'Impact state must be bounded and delivered separately'
                    assert struct.unpack_from('!I',impacts,40)[0]>0,'Impact serial must survive the wire'
                    traces=receive(probe,7)
                    assert traces[7]>0 and len(traces)==24+traces[7]*36 and len(traces)<1473,'Tracers must use bounded separate datagrams'
                    assert struct.unpack_from('!I',traces,48)[0]&0xffffff,'Tracer serial must survive the wire'
                logs=[]
                for i in range(2):
                    log_client=(tmp/f'client{i}.log').open('w');logs.append(log_client)
                    p=subprocess.Popen([BIN,'--headless','--connect','127.0.0.1','--port',str(port),'--autopilot','--weapon','2','--kit','1','--seconds','3','--report',str(tmp/f'client{i}.json')],cwd=ROOT,stdout=log_client,stderr=subprocess.STDOUT);processes.append(p)
                for p in processes[1:]:assert p.wait(timeout=8)==0
                for log_client in logs:log_client.close()
                reports=[json.loads((tmp/f'client{i}.json').read_text()) for i in range(2)]
                for report in reports:
                    assert report['connected'] and report['id']>=1,report
                    # A sibling client may already have sent LEAVE before this final report.
                    assert report['tick']>130 and report['peak_players']>=3 and report['players']>=2,report
                    assert report['distance']>3,report
                    assert report['mission']==1 and report['weapon']==2 and report['kit']==1 and report['ammo']==40,report
                    assert 0<report['hp']<=125,report
                assert reports[0]['id']!=reports[1]['id']
                assert abs(reports[0]['tick']-reports[1]['tick'])<15,reports
                time.sleep(.15) # graceful client disconnects reach the host
                server.terminate();assert server.wait(timeout=3)==0
                result=json.loads((tmp/'server.json').read_text());assert result['peers']==1,result
                print('UDP INTEGRATION PASS: two clients, authoritative movement, shared tick/player state, wrong-map rejection, malformed/stale/spoofed packet rejection')
                print(json.dumps(reports,indent=2))
        finally:
            for p in processes:
                if p.poll() is None:p.terminate()
            for p in processes:
                try:p.wait(timeout=3)
                except subprocess.TimeoutExpired:p.kill()

if __name__=='__main__':run()
