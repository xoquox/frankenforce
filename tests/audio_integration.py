"""Capture the real SDL 1.2 callback to disk, without sound hardware."""
import array,json,os,subprocess,tempfile,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='frankenforce-audio-') as name:
    temp=Path(name);config=temp/'settings.cfg'
    for muted in (False,True):
        output=temp/('mute.raw' if muted else 'title.raw');report=temp/'report.json'
        config.write_text('profile=0\nwidth=640\nheight=480\nsound_volume=%d\nmusic_volume=%d\nmidi_output=0\n'%((0,0) if muted else (70,40)))
        env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='disk',SDL_DISKAUDIODELAY='10',SDL_DISKAUDIOFILE=str(output),FRANKENFORCE_CONFIG=str(config),FRANKENFORCE_MIDI_DEVICE='none')
        run=subprocess.run([str(ROOT/'frankenforce'),'--menu','--seconds','1','--report',str(report)],cwd=ROOT,env=env,capture_output=True,text=True,timeout=15)
        assert run.returncode==0,run.stdout+run.stderr
        data=array.array('h');data.frombytes(output.read_bytes())
        assert len(data)>22050
        if muted:assert not any(data),'Muted startup must be silent from its first callback'
        else:
            peak=max(abs(s) for s in data)
            rms=math.sqrt(sum(s*s for s in data)/len(data))
            assert 2000<peak<=5000,(peak,'Music must have audible level and headroom at 40 percent')
            assert rms>400,(rms,'Music must not disappear into the background')
        info=json.loads(report.read_text());assert info['audio_bytes']>1000000 and info['audio_backend']=='SDL / internal MIDI'
    print('AUDIO OUTPUT PASS: actual SDL disk callback plays title MIDI and starts muted without a sound card')
