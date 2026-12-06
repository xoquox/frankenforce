#!/usr/bin/env python3
"""One CPU core, fixed initial view; FPS and process peak RSS on Linux."""
import argparse, json, os, pathlib, resource, subprocess, tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--building-cache',action='store_true');p.add_argument('--audio',action='store_true');p.add_argument('--working-directory',default=str(ROOT));p.add_argument('--binary',default=str(ROOT/'frankenforce'));p.add_argument('--map',default=str(ROOT/'data/sector-01.dcm.gz'));p.add_argument('--resolution',default='1280x720');p.add_argument('--profile',default='balanced');p.add_argument('--frames',type=int,default=180);p.add_argument('--output');p.add_argument('--north-view',action='store_true');p.add_argument('--overview',action='store_true');p.add_argument('--mission',type=int,default=0);p.add_argument('--weapon',type=int,default=0);p.add_argument('--zoom',type=int,default=1);a=p.parse_args()
allowed=sorted(os.sched_getaffinity(0));cpu=allowed[0]
with tempfile.TemporaryDirectory(prefix='frankenforce-bench-') as tmp:
    report=pathlib.Path(tmp)/'frame.json'
    command=[a.binary,'--map',a.map,'--resolution',a.resolution,'--frames',str(a.frames),'--report',str(report)]
    command+=['--profile',a.profile]
    if not a.audio:command+=['--no-audio']
    if a.north_view:command+=['--north-view']
    if a.overview:command+=['--overview']
    if a.mission:command+=['--mission',str(a.mission)]
    if a.weapon:command+=['--weapon',str(a.weapon)]
    if a.zoom!=1:command+=['--zoom',str(a.zoom)]
    env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',FRANKENFORCE_MIDI_DEVICE='none',OMP_NUM_THREADS='1',FRANKENFORCE_CONFIG=str(pathlib.Path(tmp)/'settings.cfg'))
    if a.building_cache:env['FRANKENFORCE_BUILDING_CACHE']='1'
    result=subprocess.run(command,cwd=a.working_directory,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,preexec_fn=lambda:os.sched_setaffinity(0,{cpu}))
    if result.returncode:raise SystemExit(result.stdout)
    data=json.loads(report.read_text());data.update(cpu_affinity=[cpu],peak_rss_kib=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,fps=round(data['frames']/data['seconds'],2),binary_bytes=pathlib.Path(a.binary).stat().st_size,map_file_bytes=pathlib.Path(a.map).stat().st_size)
    text=json.dumps(data,indent=2)+'\n'
    if a.output:pathlib.Path(a.output).write_text(text)
    print(text,end='')
