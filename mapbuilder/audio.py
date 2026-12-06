"""Original effects and two original General MIDI arrangements, prepared offline."""
import math,random,struct,wave
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
RATE=22050

def arsenal_effects():
    root=ROOT/'assets/audio'
    for name,duration in (('heavy',.95),('pistol',.30),('throw',.22),('knife',.25),('explosion',.95)):
        rng=random.Random(name);samples=[];low=0
        for i in range(int(RATE*duration)):
            t=i/RATE;n=rng.uniform(-1,1);low=low*.90+n*.10
            if name=='heavy':x=.8*n*math.exp(-t*95)+1.2*low*math.exp(-t*5)+.55*math.sin(2*math.pi*58*t)*math.exp(-t*8)
            elif name=='explosion':x=1.6*low*math.exp(-t*4)+.40*math.sin(2*math.pi*(44-8*t)*t)*math.exp(-t*5)
            elif name=='pistol':x=.55*n*math.exp(-t*90)+.45*low*math.exp(-t*18)
            else:x=n*.25*math.sin(math.pi*t/duration)**2
            samples.append(int(max(-1,min(1,x))*25000))
        with wave.open(str(root/f'{name}.wav'),'wb') as f:
            f.setparams((1,2,RATE,0,'NONE','not compressed'));f.writeframes(struct.pack('<'+'h'*len(samples),*samples))

def vlq(n):
    out=[n&127];n>>=7
    while n:out.insert(0,(n&127)|128);n>>=7
    return bytes(out)

def build():
    root=ROOT/'assets/audio';root.mkdir(parents=True,exist_ok=True)
    arsenal_effects()
    names=((0,'rifle',.42),(1,'sniper',.65),(2,'smg',.25),(4,'hit',.18),
           (5,'reload',.50),(6,'objective',.65),(7,'click',.05))
    for kind,name,duration in names:
        rng=random.Random(137+kind)
        samples=[];low=0
        for i in range(int(RATE*duration)):
            t=i/RATE;n=rng.uniform(-1,1);low=low*.72+n*.28
            if kind<3:
                x=(.55*n*math.exp(-t*75)+.40*low*math.exp(-t*10)+.30*math.sin(2*math.pi*(85-25*t)*t)*math.exp(-t*15))
                x*=1 if kind==0 else 1.15 if kind==1 else .8
            elif kind==4:x=(low*.7+math.sin(2*math.pi*140*t)*.3)*math.exp(-t*35)
            elif kind==5:
                x=0
                for at in (.02,.17,.36):
                    if t>=at:x+=(n*.6+math.sin(2*math.pi*1600*(t-at))*.2)*math.exp(-(t-at)*90)
            elif kind==6:x=(math.sin(2*math.pi*(523.25 if t<.22 else 659.25 if t<.43 else 783.99)*t))*.22*min(1,t*100)*min(1,(duration-t)*25)
            else:x=math.sin(2*math.pi*950*t)*math.exp(-t*100)*.3
            samples.append(int(max(-1,min(1,x)) * 22000))
        with wave.open(str(root/f'{name}.wav'),'wb') as f:
            f.setparams((1,2,RATE,0,'NONE','not compressed'));f.writeframes(struct.pack('<'+'h'*len(samples),*samples))
    # Restrained march in D minor: brass motif, strings, bass and snare.
    events=[]
    def event(t,data):events.append((t,data))
    def note(ch,pitch,t,length,velocity):
        event(t,bytes([0x90|ch,pitch,velocity]));event(t+length,bytes([0x80|ch,pitch,0]))
    event(0,b'\xff\x51\x03'+(555556).to_bytes(3,'big'))
    title=b'Frankenforce - Fraenkische Wacht';event(0,b'\xff\x03'+vlq(len(title))+title)
    for ch,program,volume in ((0,60,76),(1,48,78),(2,32,86)):
        event(0,bytes([0xc0|ch,program]));event(0,bytes([0xb0|ch,7,volume]))
    event(0,bytes([0xb9,7,50]))
    melody=((62,69,67,65),(64,65,67,64),(65,69,72,69),(67,65,64,62),
            (62,65,69,74),(72,69,67,65),(64,67,69,61),(62,69,65,62))
    chords=((50,53,57),(48,52,55),(46,50,53),(45,49,52),(50,53,57),(46,50,53),(45,49,52),(50,53,57))
    for bar in range(16):
        start=bar*384
        for beat,p in enumerate(melody[bar%8]):
            note(0,p,start+beat*96,78 if beat<3 else 88,64 if beat%2 else 72)
        for p in chords[bar%8]:note(1,p+12,start,370,48)
        for beat in (0,2):note(2,chords[bar%8][0]-12,start+beat*96,160,64)
        for beat in (1,3):note(9,38,start+beat*96,22,32)
        if bar%4==3:
            for tick in (312,336,360):note(9,38,start+tick,14,24)
    event(16*384,b'\xff\x2f\x00')
    track=bytearray();last=0
    for t,data in sorted(events,key=lambda e:(e[0],0 if e[1][0]&0xf0==0x80 else 1)):
        track+=vlq(t-last)+data;last=t
    midi=struct.pack('>4sIHHH',b'MThd',6,0,1,96)+struct.pack('>4sI',b'MTrk',len(track))+track
    (root/'pause.mid').write_bytes(midi)
    rock_theme(root)
    print('Prepared original audio:',sum(p.stat().st_size for p in root.iterdir() if p.suffix in ('.wav','.mid')),'bytes')
def rock_theme(root):
    events=[]
    def event(t,data):events.append((t,data))
    def note(ch,pitch,t,length,velocity):
        event(t,bytes([0x90|ch,pitch,velocity]));event(t+length,bytes([0x80|ch,pitch,0]))
    event(0,b'\xff\x51\x03'+(468750).to_bytes(3,'big'))
    name=b'Frankenforce - Mainlinie';event(0,b'\xff\x03'+vlq(len(name))+name)
    for ch,program,volume in ((0,29,82),(1,30,62),(2,33,86)):
        event(0,bytes([0xc0|ch,program]));event(0,bytes([0xb0|ch,7,volume]))
    event(0,bytes([0xb9,7,58]))
    roots=(40,40,36,38,40,43,38,35,40,40,43,38,36,38,35,40)
    lead=((64,67,69,71),(71,69,67,64),(60,64,67,64),(62,66,69,66))
    for bar,base_note in enumerate(roots):
        start=bar*384
        for eighth in range(8):
            at=start+eighth*48
            pitch=base_note+(7 if eighth in (3,6) else 0)
            note(0,pitch,at,28 if eighth%2==0 else 37,86 if eighth%4==0 else 70)
            if eighth%4==0:note(0,pitch+7,at,39,58)
            note(2,base_note-12,at,39,76 if eighth%2==0 else 61)
            note(9,42,at,12,39 if eighth%2 else 49)
        for beat in (0,2):note(9,36,start+beat*96,20,78)
        for beat in (1,3):note(9,38,start+beat*96,18,65)
        if bar in (0,8):note(9,49,start,65,58)
        if bar>=4:
            for beat,pitch in enumerate(lead[(bar//2)%4]):note(1,pitch,start+beat*96+(24 if beat%2 else 0),68,60)
        if bar%4==3:
            for at,pitch in ((288,45),(312,47),(336,50),(360,38)):note(9,pitch,start+at,15,51)
    event(16*384,b'\xff\x2f\x00');track=bytearray();last=0
    for t,data in sorted(events,key=lambda e:(e[0],0 if e[1][0]&0xf0==0x80 else 1)):
        track+=vlq(t-last)+data;last=t
    (root/'title.mid').write_bytes(struct.pack('>4sIHHH',b'MThd',6,0,1,96)+struct.pack('>4sI',b'MTrk',len(track))+track)

if __name__=='__main__':build()
