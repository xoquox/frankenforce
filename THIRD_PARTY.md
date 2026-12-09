# Externe Bibliotheken und Werkzeuge

Das Quellcode-Repository bündelt keine Bibliotheks-Binärdateien. Bibliotheken
behalten ihre eigenen Lizenzen. Die Buildhelfer laden geprüfte Originalarchive
separat und erzeugen lokale Build-Verzeichnisse.

| Komponente | Verwendung | Lizenz / Quelle |
|---|---|---|
| SDL 1.2.15 | Software-Fenster und Eingaben | LGPL-2.1-or-later, https://github.com/libsdl-org/SDL-1.2 |
| SDL_net 1.2.7 | UDP für Classic Mac OS, optional auch für Plattformtests | LGPL-2.1-or-later, https://www.libsdl.org/projects/SDL_net/release/SDL_net-1.2.7.tar.gz |
| zlib | komprimierte Karten | zlib-Lizenz, https://zlib.net/zlib_license.html |
| libc / libm | native C-Laufzeit | hängt von der jeweiligen Toolchain ab |
| Python, numpy, rasterio, pyproj | separater Mapbuilder auf dem Entwicklungsrechner | separat vom Paketmanager installiert; eigene und transitive Lizenzen |
| GCC / Make / MinGW | Build-Werkzeuge | separat installiert; eigene Lizenzen |

Der eigene Spielcode steht unter MIT. Die LGPL-Bibliotheken werden dadurch nicht
umgelizenziert. Der vollständige LGPL-2.1-Text liegt in `LICENSES/LGPL-2.1.txt`.
Bei Binärweitergabe sind insbesondere die Bibliothekslizenz und entsprechende
Quellen bereitzustellen sowie die Austausch-/Relink-Möglichkeiten gemäß LGPL zu
gewährleisten. Bei statischer Einbindung sind zusätzlich die dafür erforderlichen
Objektdateien oder anderweitig ausreichende relinkbare Quellen/Build-Materialien
bereitzustellen. Das gilt auch für eingebundenen SDL-Startcode.

Der Windows-Build erzeugt Bibliothekshinweise neben den lokalen Binärdateien.
Vor einem Binärrelease sind die Pflichten für alle tatsächlich ausgelieferten
Bibliotheken und die jeweilige C-Laufzeit zu erfüllen. Ein Quellcode-Buildnachweis
ersetzt keine Prüfung auf dem Zielsystem.

Geodaten stehen getrennt unter den in [LICENSING.md](LICENSING.md) und
[NOTICE](NOTICE) genannten Lizenzen. Sie sind nicht Teil des Quellcode-Pakets.

Windows-Spielpakete enthalten SDL.dll und das unveränderte offizielle
SDL-1.2.15-Quellarchiv. Linux-Spielpakete enthalten die native SDL-1.2-Bibliothek
unter `lib/`, dasselbe Originalarchiv und `LICENSES/SDL-compat.patch`. Der Patch
passt den const-Parameter von `_XData32` an die Xlib-Deklaration an und übergibt
beim dynamischen Laden die tatsächliche Restgröße des Symbolnamenpuffers.
Damit löst die Unterstrich-Suche auf aktuellen glibc-Versionen keinen
Puffergrößen-Abbruch aus. Auf das entpackte Original ist er mit
`patch -p1 < SDL-compat.patch` anwendbar;
der vollständige Buildablauf steht in `scripts/build-linux-release.py`.
Die dynamische SDL-Bibliothek kann ausgetauscht werden. Linux verwendet die
systemeigenen X11-/ALSA-Bibliotheken; diese werden nicht mitkopiert. ALSA 1.0.29
wird ausschließlich für Header und Linkprüfung im Buildcontainer erzeugt.
Mapbuilder und seine Bibliotheken sind nicht Bestandteil der Spielpakete.

Die eigenen Waffenbilder wurden mit dem eingebauten OpenAI-Bildwerkzeug erzeugt. Herkunft und Prompt-Satz stehen unter [assets/art/PROMPTS.md](assets/art/PROMPTS.md); sie enthalten keine übernommenen Spielgrafiken. Soldatensprites werden aus einem eigenen beweglichen Modell vorab berechnet. Pillow und numpy werden ausschließlich im Entwicklungswerkzeug für die Sprite-Aufbereitung benötigt und nicht ausgeliefert.

Eigene MIDI-Kompositionen und synthetisierte WAV-Geräusche: MIT;
[Quellen und Wiedergabe](assets/audio/README.md). Es werden keine fremden
Musikaufnahmen oder SoundFonts ausgeliefert. Linux verwendet für native
SDL-Audioausgabe ALSA/libasound und gegebenenfalls libpulse, jeweils unter den
Lizenzbedingungen ihrer Bibliotheksdistribution; diese Systembibliotheken liegen
nicht im lokalen Spiel-ZIP. WinMM ist Bestandteil von Windows. Die optionale
ALSA-Sequencer-Anbindung verwendet libasound (LGPL-2.1-or-later).

Soldatenstimmen: **„Soldier Voice Acting“ von kurt**, [OpenGameArt](https://opengameart.org/content/soldier-voice-acting),
**CC BY 3.0**, [Lizenztext](LICENSES/CC-BY-3.0.txt). Acht zusammenhängende
englische Sprachfragmente sind gekürzt, auf Mono/22050 Hz umgerechnet, gefiltert,
ein-/ausgeblendet und normalisiert. Einzelquellen und Prüfsummen:
[assets/audio/voices.json](assets/audio/voices.json). FFmpeg wird nur zur
expliziten Vorbereitung auf dem Entwicklungsrechner verwendet und nicht
mit dem Spiel ausgeliefert.

Schrittgeräusche: **Kenney, „Impact Sounds“**, [Quelle](https://kenney.nl/assets/impact-sounds),
und **TinyWorlds, „Different steps on wood, stone, leaves, gravel and mud“**,
[Quelle](https://opengameart.org/node/5701), jeweils **CC0 1.0**. TinyWorlds nennt
bearbeitete Public-Domain-Aufnahmen von pdsounds.org als Grundlage. Zwölf
vorbereitete WAVs sind gekürzt, auf Mono/22050 Hz umgerechnet, leicht gefiltert,
ein-/ausgeblendet und im Pegel angepasst; einzelne Varianten verwenden kleine
Geschwindigkeitsänderungen. Quellen, Änderungen und Prüfsummen stehen in
[assets/audio/footsteps.json](assets/audio/footsteps.json), der Lizenztext in
[LICENSES/CC0-1.0.txt](LICENSES/CC0-1.0.txt). FFmpeg und Roharchive gehören nur zur
expliziten Vorbereitung und werden nicht mit dem Spiel ausgeliefert.

Lua 4.0.1: Copyright (C) 1994-2000 TeCGraf, PUC-Rio.
Embedded core with execution and memory limits. License: LICENSES/Lua-4.0.txt.
Source: https://www.lua.org/ftp/lua-4.0.1.tar.gz
