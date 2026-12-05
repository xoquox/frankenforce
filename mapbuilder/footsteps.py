"""Explicit offline preparation of CC0 surface footsteps from Kenney and TinyWorlds."""
import argparse,hashlib,json,struct,subprocess,urllib.request,wave,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CACHE=ROOT/'data/cache/footsteps'
SOURCE='https://kenney.nl/assets/impact-sounds'
SHA='029d734af1582474edf3a694d1b0cebc97c1c152f2f39fa34d4c2bafc5de77f8'

def fetch():
    CACHE.mkdir(parents=True,exist_ok=True);target=CACHE/'kenney_impact-sounds.zip'
    if not target.exists() or not zipfile.is_zipfile(target):
        request=urllib.request.Request('https://kenney.nl/download-link/6173736574732f696d706163742d736f756e6473',headers={'Referer':SOURCE,'User-Agent':'Frankenforce offline asset preparation'})
        with urllib.request.urlopen(request,timeout=60) as response:info=json.load(response)
        link=info.get('url') or info.get('download') or info.get('link')
        if not link:raise ValueError('Missing signed download URL: '+str(list(info)))
        with urllib.request.urlopen(link,timeout=60) as response:data=response.read(20000000)
        if not data.startswith(b'PK'):raise ValueError('Expected sound archive')
        target.write_bytes(data)
    digest=hashlib.sha256(target.read_bytes()).hexdigest()
    if SHA and digest!=SHA:raise ValueError('Footstep source checksum mismatch')
    print(digest)
    leaf=CACHE/'tinyworlds.zip'
    if not leaf.exists():
        url='https://opengameart.org/sites/default/files/%5Bkdd%5DDifferentSteps_0.zip'
        with urllib.request.urlopen(url,timeout=60) as response:data=response.read(2000000)
        if not data.startswith(b'PK'):raise ValueError('Expected step archive')
        leaf.write_bytes(data)
    print('TinyWorlds',hashlib.sha256(leaf.read_bytes()).hexdigest())
    with zipfile.ZipFile(leaf) as archive:print(archive.namelist())
    license_path=ROOT/'LICENSES/CC0-1.0.txt'
    if not license_path.exists():
        with urllib.request.urlopen('https://raw.githubusercontent.com/spdx/license-list-data/main/text/CC0-1.0.txt',timeout=60) as response:data=response.read(100000)
        if b'CC0 1.0 Universal' not in data:raise ValueError('License text mismatch')
        license_path.write_bytes(data)
    with zipfile.ZipFile(target) as archive:
        print('\n'.join(n for n in archive.namelist() if 'footstep' in n.lower() or 'license' in n.lower()))
        for name in archive.namelist():
            if name.lower().endswith('license.txt'):print(archive.read(name).decode())

def build():
    root=ROOT/'assets/audio';entries=[]
    archives={'kenney':CACHE/'kenney_impact-sounds.zip','tinyworlds':CACHE/'tinyworlds.zip'}
    hashes={'kenney':SHA,'tinyworlds':'987d072b7deaa65177e005ddd8185f2351be7c9a76cd7575dea560549c39b33b'}
    for key,path in archives.items():
        if hashlib.sha256(path.read_bytes()).hexdigest()!=hashes[key]:raise ValueError('Footstep source checksum mismatch')
    kinds={
      'grass':[('kenney',f'Audio/footstep_grass_{i:03}.ogg',1.0) for i in range(3)],
      'stone':[('kenney',f'Audio/footstep_concrete_{i:03}.ogg',1.0) for i in range(3)],
      'water':[('tinyworlds','mud02.ogg',rate) for rate in (.96,1.0,1.04)],
      'gravel':[('tinyworlds','gravel.ogg',rate) for rate in (.96,1.0,1.04)],
      'leaves':[('tinyworlds',name,rate) for name,rate in [('leaves01.ogg',1.0),('leaves02.ogg',1.0),('leaves01.ogg',.96)]]}
    for kind,clips in kinds.items():
        for number,(source,member,rate) in enumerate(clips):
            with zipfile.ZipFile(archives[source]) as archive:data=archive.read(member)
            raw=CACHE/'decode.ogg';raw.write_bytes(data)
            decoded=subprocess.check_output(['ffmpeg','-v','error','-i',str(raw),'-ar','22050','-ac','1','-f','s16le','-'])
            samples=list(struct.unpack('<'+'h'*(len(decoded)//2),decoded))
            active=[i for i,v in enumerate(samples) if abs(v)>80]
            if not active:raise ValueError('Silent footstep')
            samples=samples[max(0,active[0]-110):min(len(samples),active[-1]+1100)]
            if len(samples)>22050:raise ValueError('Footstep exceeds one second')
            if rate!=1:
                samples=[samples[min(len(samples)-1,int(i*rate))] for i in range(int(len(samples)/rate))]
            low=0;dc=0;filtered=[]
            for i,value in enumerate(samples):
                low+=.60*(value-low);dc+=.003*(low-dc)
                filtered.append((low-dc)*min(1,i/55,(len(samples)-1-i)/220))
            peak=max(abs(v) for v in filtered) or 1
            rms=(sum(v*v for v in filtered)/len(filtered))**.5 or 1
            gain=min(8000/peak,1800/rms)
            output=[int(v*gain) for v in filtered];filename=f'step-{kind}-{number}.wav'
            with wave.open(str(root/filename),'wb') as f:
                f.setparams((1,2,22050,0,'NONE','not compressed'));f.writeframes(struct.pack('<'+'h'*len(output),*output))
            entries.append({'file':filename,'author':'Kenney' if source=='kenney' else 'TinyWorlds',
                'source':SOURCE if source=='kenney' else 'https://opengameart.org/node/5701',
                'source_archive_sha256':hashes[source],'source_file':member,
                'source_file_sha256':hashlib.sha256(data).hexdigest(),'playback_rate':rate,
                'sha256':hashlib.sha256((root/filename).read_bytes()).hexdigest()})
    (root/'footsteps.json').write_text(json.dumps({'license':'CC0-1.0','license_url':'https://creativecommons.org/publicdomain/zero/1.0/',
        'changes':'Trimmed, resampled to mono 22050 Hz, gently filtered, faded and level-balanced. Some variants use small playback-rate changes.',
        'clips':entries},indent=2)+'\n')
    print('Prepared',len(entries),'surface footsteps')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('command',choices=('fetch','build'));a=p.parse_args()
    fetch() if a.command=='fetch' else build()
