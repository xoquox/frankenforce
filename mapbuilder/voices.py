"""Explicit acquisition and offline preparation of attributed human speech."""
import argparse,hashlib,json,math,struct,subprocess,urllib.request,wave
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CACHE=ROOT/'data/cache/voices'
SOURCE='https://opengameart.org/content/soldier-voice-acting'
HASHES={'unitselection':'08038defe513e49cf00c1a15c6eb6926ed82a2b8aaae62af031a2b9fc1670b2d','aknowledgement':'3a0eb82f860d6ef65864197e7f95d2503fb21c1f3ef4348d4592663ae2ccdee9'}
URLS={name:'https://opengameart.org/sites/default/files/'+name+'.ogg' for name in ('unitselection','aknowledgement')}

def fetch():
    CACHE.mkdir(parents=True,exist_ok=True)
    for name,url in URLS.items():
        path=CACHE/(name+'.ogg')
        if not path.exists():
            with urllib.request.urlopen(url,timeout=60) as response:data=response.read(4000000)
            if not data.startswith(b'OggS'):raise ValueError('Expected Ogg audio')
            path.write_bytes(data)
        if hashlib.sha256(path.read_bytes()).hexdigest()!=HASHES[name]:raise ValueError('Voice source checksum mismatch')
        print(name,HASHES[name])
    path=ROOT/'LICENSES/CC-BY-3.0.txt'
    if not path.exists():
        with urllib.request.urlopen('https://raw.githubusercontent.com/spdx/license-list-data/main/text/CC-BY-3.0.txt',timeout=60) as response:data=response.read(100000)
        if b'Attribution 3.0 Unported' not in data:raise ValueError('License text mismatch')
        path.write_bytes(data)

def segments(samples,rate):
    window=rate//50
    levels=[math.sqrt(sum(v*v for v in samples[i:i+window])/max(1,len(samples[i:i+window]))) for i in range(0,len(samples),window)]
    threshold=max(200,max(levels)*.045)
    active=[i for i,v in enumerate(levels) if v>threshold]
    result=[]
    if not active:return result
    start=last=active[0]
    for i in active[1:]+[active[-1]+100]:
        if i-last>22:
            a=max(0,(start-3)*window);b=min(len(samples),(last+6)*window)
            if .45<(b-a)/rate<3.6:result.append((a,b))
            start=i
        last=i
    return result

def build():
    root=ROOT/'assets/audio';root.mkdir(parents=True,exist_ok=True)
    entries=[];number=0
    for name in ('aknowledgement','unitselection'):
        raw=CACHE/(name+'.ogg');decoded=CACHE/(name+'.wav')
        if hashlib.sha256(raw.read_bytes()).hexdigest()!=HASHES[name]:raise ValueError('Voice source checksum mismatch')
        subprocess.run(['ffmpeg','-v','error','-y','-i',str(raw),'-ar','22050','-ac','1','-c:a','pcm_s16le',str(decoded)],check=True)
        with wave.open(str(decoded),'rb') as f:samples=struct.unpack('<'+'h'*f.getnframes(),f.readframes(f.getnframes()))
        for a,b in segments(samples,22050)[:4]:
            b=min(b,a+int(1.8*22050))
            clip=samples[a:b];low=0;dc=0;filtered=[]
            for i,value in enumerate(clip):
                low+=.35*(value-low);dc+=.012*(low-dc)
                fade=min(1,i/350,(len(clip)-1-i)/500)
                filtered.append((low-dc)*fade)
            peak=max(abs(v) for v in filtered) or 1
            prepared=[int(v*6500/peak) for v in filtered]
            filename=f'voice-{number}.wav'
            with wave.open(str(root/filename),'wb') as f:
                f.setparams((1,2,22050,0,'NONE','not compressed'));f.writeframes(struct.pack('<'+'h'*len(prepared),*prepared))
            entries.append({'file':filename,'source_file':name+'.ogg','url':URLS[name],'source_sha256':hashlib.sha256(raw.read_bytes()).hexdigest(),'range_seconds':[round(a/22050,3),round(b/22050,3)],'sha256':hashlib.sha256((root/filename).read_bytes()).hexdigest()})
            number+=1
    if number!=8:raise ValueError(f'Expected eight speech excerpts, got {number}')
    (root/'voices.json').write_text(json.dumps({'title':'Soldier Voice Acting','author':'kurt','source':SOURCE,'license':'CC-BY-3.0','license_url':'https://creativecommons.org/licenses/by/3.0/','changes':'Short intact speech excerpts; trimmed, resampled to mono 22050 Hz, band-limited, faded and peak-normalized. No word rearrangement or voice cloning.','clips':entries},indent=2)+'\n')
    print('Prepared',number,'human speech excerpts')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('command',choices=('fetch','build'));args=parser.parse_args()
    fetch() if args.command=='fetch' else build()
