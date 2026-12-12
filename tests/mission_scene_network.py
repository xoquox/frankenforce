#!/usr/bin/env python3
"""Replicate 16 objectives and 48 mission objects in bounded UDP datagrams."""
import json,math,os,re,shutil,socket,struct,subprocess,tempfile,time
from pathlib import Path
from x11_focus import fixture
from integration import header,receive
ROOT=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='frankenforce-scene-net-') as name:
 folder=Path(name);(folder/'data').mkdir();(folder/'missions').mkdir();fixture(folder/'data/sector-01.dcm.gz')
 lines=['mission("NETZ", "AUFTRAG", "SEKTOR", "data/sector-01.dcm.gz")','start(2048,2048)']
 for i in range(15):lines.append(f'goal({2048 if i==0 else 2300+i*5},{2048 if i==0 else 2200},1,"WEGPUNKT")')
 lines+=['goal(2200,2048,7,"FAHRZEUGE")','object(1,2200,2048,0,2)','object_route(1,2200,2600)','object(7,2070,2048,0,0)','object(3,2049,2048,0,0)','object(5,2230,2050,0,0)']
 for i in range(44):lines.append(f'object(8,{2300+i%6*3},{2400+i//6*3},0,0)')
 lines+=['-- LOGIC','function on_tick() for i=1,goal_count do if not done(i) then update_goal(i) end end end']
 (folder/'missions/net.lua').write_text('\n'.join(lines)+'\n');(folder/'missions/index.txt').write_text('missions/net.lua\n')
 env=dict(os.environ,FRANKENFORCE_CONFIG=str(folder/'settings.cfg'))
 with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
 with (folder/'server.log').open('w') as log:
  server=subprocess.Popen([str(ROOT/'frankenforce'),'--server','--port',str(port),'--seconds','9'],cwd=folder,env=env,stdout=log,stderr=subprocess.STDOUT)
  client=None
  try:
   deadline=time.monotonic()+7
   while 'SERVER READY' not in (folder/'server.log').read_text():
    assert server.poll() is None,(folder/'server.log').read_text()
    assert time.monotonic()<deadline,'Startup timeout';time.sleep(.025)
   fingerprint=int(re.search(r'Netzkarte ([0-9a-f]{8})',(folder/'server.log').read_text())[1],16)
   client=subprocess.Popen([str(ROOT/'frankenforce'),'--connect','127.0.0.1','--port',str(port),'--headless','--seconds','4','--no-audio','--report',str(folder/'client.json')],cwd=folder,env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
   with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:
    probe.settimeout(4);probe.connect(('127.0.0.1',port));probe.send(header(1,255,1,123,fingerprint));snap=receive(probe,3);pid=snap[6]
    assert len(snap)==1408
    groups=set();seen_goals=False;deadline=time.monotonic()+2
    while time.monotonic()<deadline and (len(groups)<3 or not seen_goals):
     packet=probe.recv(2048);assert len(packet)<=1472
     if packet[5]==10:assert packet[7]==16 and len(packet)==284;seen_goals=True
     if packet[5]==11:groups.add(struct.unpack_from('!I',packet,28)[0])
    assert groups=={0,16,32} and seen_goals,groups
    seq=2;deadline=time.monotonic()+2.1
    while time.monotonic()<deadline:
     probe.send(header(2,pid,seq,123,fingerprint)+struct.pack('!iiiiI',round(math.pi/2*10000),0,0,0,1));seq+=1
     time.sleep(.025)
   assert client.wait(timeout=8)==0
   report=json.loads((folder/'client.json').read_text());assert report['connected'] and report['goal_count']==16 and report['object_count']==48,report
   assert report['goals'][0]==1 and report['objects'][0]['hp']<350,report
   assert report['objects'][0]['z']>2048 and report['objects'][47]['x']==2300+43%6*3,report
   assert report['objects'][2]['uses']==3
   print('SCENE UDP PASS: 16 goals, 48 objects, three object chunks, moving truck, authoritative bullet damage and packets below MTU')
  finally:
   for process in (client,server):
    if process and process.poll() is None:process.terminate();process.wait(timeout=5)
