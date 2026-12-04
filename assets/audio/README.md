# Frankenforce audio

Original composition: **Fränkische Wacht**, 16 bars in D minor, General MIDI
brass, strings, bass and restrained snare. `title.mid` is a standard format-0
MIDI file, 96 ticks per quarter note, approximately 108 BPM. It loops in the
front end and fades out when an operation starts. In-game menus keep the
simulation and effects running and do not start title music.

The WAV files are original synthesized effects: rifle, precision rifle, SMG,
footstep, impact, reload, objective completion and menu selection. Sources and
composition are in `mapbuilder/audio.py`, under MIT, like these original assets.
No sampled recordings, external soundtrack or SoundFont is included.

Prepare these assets offline on a development machine:

```sh
python3 -m mapbuilder.audio
```

The game reads the supplied MIDI and WAV files. It does not generate or download
assets. Its compact internal MIDI synthesizer prepares one mono PCM loop at
startup. SDL 1.2 mixes stereo effects and music at 22050 Hz. The internal timbres
are simple approximations with separate attack shapes for strings and brass.
Percussion decays exponentially. The complete internal music loop is peak-balanced
to 12000/32767 before the user volume setting, leaving headroom for menu sounds.
The MIDI file balances accompaniment, melody, bass and restrained percussion;
a General MIDI output provides its own instruments.

Hardware output in **Settings → Sound and MIDI music → MIDI output**:

- **Auto / hardware**: Windows uses legacy WinMM MIDI output; Linux uses an ALSA
  hardware/synthesizer sequencer port when built with libasound, then raw MIDI.
- **Internal**: built-in synthesizer; no MIDI equipment or SoundFont required.
- Without a usable MIDI output, the internal synthesizer is the fallback.
- Classic Mac OS and macOS use the internal synthesizer in this source version.

Select a specific output before launching the game:

```sh
# Linux ALSA sequencer, with the destination client:port reported by aconnect -l:
FRANKENFORCE_MIDI_DEVICE=17:0 ./run.sh
# Linux raw MIDI port:
FRANKENFORCE_MIDI_DEVICE=/dev/snd/midiC0D0 ./run.sh
```

Under Windows set `FRANKENFORCE_MIDI_DEVICE` to the zero-based WinMM output number
before starting `run.bat`. A MIDI input/controller alone cannot produce sound;
the selected output must lead to a ready synthesizer, sound module or MIDI
sound-card instrument bank. Loading hardware instrument banks is an OS/device
setup task. No device setup, SoundFont download or driver installation occurs
in Frankenforce. `FRANKENFORCE_MIDI_DEVICE=none` forces automatic selection to
fall back to the internal synthesizer. `--no-audio` disables audio initialization.

MIDI output scheduling, mute, note cancellation and device failure are tested with
a mock output; actual MIDI sound hardware has not been tested in this environment.
SDL mixing is tested with its dummy and disk audio drivers; disk captures verify
that menu music reaches the callback and that a muted start is silent. Cross-compilation is distinct
from running on Windows 2000 or Classic Mac OS hardware.

API references: [SDL 1.2 audio](https://www.libsdl.org/release/SDL-1.2.15/docs/html/sdlopenaudio.html),
[WinMM MIDI devices](https://learn.microsoft.com/en-us/windows/win32/multimedia/querying-midi-output-devices),
[ALSA sequencer](https://www.alsa-project.org/alsa-doc/alsa-lib/seq.html).
