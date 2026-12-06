# Frankenforce audio

Original compositions: **Mainlinie** (`title.mid`), a sixteen-bar E-minor rock
arrangement with General MIDI guitars and bass at 128 BPM, and **Fränkische
Wacht** (`pause.mid`), a sixteen-bar D-minor brass/string march at 108 BPM.
Both are standard format-0 MIDI files with 96 ticks per quarter note.
The title menus play Mainlinie. An open menu during an active operation plays
Fränkische Wacht while simulation and effects continue. Closing the menu fades
music out. Both compositions and their generator are MIT.

The twelve named effect WAV files are original synthesized effects: rifle, precision rifle, SMG, heavy rifle, pistol, throw, knife, explosion, impact, reload, objective completion and menu selection. The heavy rifle has a lower, longer report and remains audible up to 800 metres with distance attenuation. Sources and
composition are in `mapbuilder/audio.py`, under MIT, like these original assets.
The eight `voice-0.wav` through `voice-7.wav` recordings are human English
soldier acknowledgements from **Soldier Voice Acting**, by **kurt**, under
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).
[Original recording page](https://opengameart.org/content/soldier-voice-acting).
They are intact excerpts, trimmed, resampled, band-limited, faded and normalized.
They retain real speech, with quiet, muffled delivery through distance and cover.
`voices.json` records sources, excerpt times, changes and hashes. The license text
is in `LICENSES/CC-BY-3.0.txt`; these recordings are separate from MIT assets.
No external soundtrack or SoundFont is included.

Surface footsteps are prepared from **Impact Sounds** by **Kenney**
([source](https://kenney.nl/assets/impact-sounds)) and **Different steps on wood,
stone, leaves, gravel and mud** by **TinyWorlds**, using edited public-domain
recordings from pdsounds.org ([source](https://opengameart.org/node/5701)).
Both packs are **CC0 1.0**, separate from the original MIT effects.
`LICENSES/CC0-1.0.txt` contains the license. `footsteps.json` records authors,
source members, archive/output hashes and processing changes.

The fifteen `step-*.wav` clips provide three variations each for grass, firm
stone/asphalt/paving, gravel, leaves and wet ground while wading. Wet clips use
TinyWorlds mud footsteps. Swimming does not play ordinary walking footsteps. Prepared road footprints select gravel
or firm surfaces; other areas fall back to woodland, road and grass raster cells.
Steps follow travelled distance at approximately two footfalls per gait cycle,
with stereo attenuation. Clips are trimmed, resampled, gently filtered, faded
and level-balanced; some variations use small playback-rate changes.

Explicit development preparation (FFmpeg is a development dependency only):

```sh
python3 -m mapbuilder.footsteps fetch
python3 -m mapbuilder.footsteps build
```

Only prepared WAVs, provenance and licenses ship. Neither the game nor the
normal C build downloads sound archives or runs this tool.

Enemy voices occur occasionally during patrol and when alertness changes, within
35 metres. Distance, stereo placement and intervening cover attenuate playback.
**Settings → Sound and MIDI music → Voices** controls their volume independently
from effects and music; zero mutes them. Servers synchronize speech events.

To prepare the licensed speech on a development machine, explicitly:

```sh
python3 -m mapbuilder.voices fetch
python3 -m mapbuilder.voices build
```

The second command requires FFmpeg as a development tool. Source Ogg files stay
under `data/cache/voices`; only prepared WAVs, provenance and licenses ship.
The game neither downloads recordings nor requires FFmpeg or an Ogg decoder.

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

`title.mid` is the original composition **Mainlinie**: a sixteen-bar E-minor
rock arrangement at 128 BPM, overdriven/distorted General MIDI guitars, bass,
kick, snare and hi-hat. It plays in the title menus. `pause.mid` is the original
**Fränkische Wacht** composition (D minor, 108 BPM), played in menus during an
active mission. The simulation continues behind the menu. Both compositions
and their generator are MIT; no melody, recording or MIDI data from another
game is included. Internal synthesis supports guitar timbres; hardware MIDI
receives the original program changes and notes for the selected piece.
