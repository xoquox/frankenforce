# Plattformen und Builds

Frankenforce verwendet eine SDL-1.2-Anbindung für Software-Fenster, Eingaben und
Pixel-Ausgabe. Der C99-Spielkern, das Kartenformat und das UDP-Protokoll FF11 sind
plattformübergreifend. Geodaten werden auf einem Importrechner aufbereitet; Python
und GIS-Bibliotheken sind keine Laufzeitabhängigkeiten des Spiels.
Vorbereitete Sprite-Grafiken liegen unter `assets/visuals.ffz`; die Laufzeit
liest sie mit zlib, ohne PNG-Bibliothek. Pixelwerte werden explizit aus
Little-Endian konvertiert; die PowerPC-Laufzeit bleibt ungeprüft.

| Ziel | Systemanbindung | Nachgewiesener Stand |
|---|---|---|
| Linux | native SDL 1.2.15, POSIX-UDP, monotone Uhr | nativer Build, Software-Fenster, Spiel-/Menü-/Netzwerktests |
| Windows 2000, 32 Bit | native SDL 1.2.15, Winsock 2, Win32-Dateioperationen und QPC | PE32-Cross-Build, Importprüfung, SDL-Dummy-Tests und UDP unter Wine; tatsächliches Windows 2000 nicht getestet |
| Classic Mac OS 9, PowerPC | native SDL 1.2, SDL_net 1.2.7/Open Transport, HFS-Pfade, Microseconds | Quellcode-Unterbau vorhanden; nativer Build und Laufzeitprüfung mit Classic-SDK offen |
| macOS / Mac OS X | SDL 1.2, POSIX-UDP, Application-Support-Pfad und Mach-Uhr | Plattformzweig vorhanden; passender SDL-Build für CPU/SDK und nativer Lauf nicht geprüft |

Die Zielsysteme sind keine pauschale Freigabe beliebiger Compiler und Bibliotheken.
Ein erfolgreicher Cross-Build oder Wine-Lauf beweist keinen Start auf Windows 2000.
Eine moderne libc beweist keine Linux-2.6-Kompatibilität. Für Classic Mac OS ist ein
PowerPC-Programm mit passender Classic-Laufzeit erforderlich; ein macOS-Programm
ist dafür nicht geeignet. Ein C99-fähiger Compiler und passende Standardbibliotheken
sind für alle Builds Voraussetzung.

## Linux

Der öffentliche Download verwendet den generischen x86-64-Release-Build.
Er wird in einem per SHA-256 fixierten manylinux2010-Container mit glibc 2.12
gebaut. Das Programm verwendet `/lib64/ld-linux-x86-64.so.2` und `$ORIGIN/lib`;
native SDL 1.2.15 liegt unter `lib/` bei. Erforderliche Systembibliotheken sind
glibc ab 2.12, libX11 und libasound. Die grafische Sitzung benötigt X11 oder
XWayland. Es gibt keine GPU-3D-Abhängigkeit. Andere CPU-Architekturen und
musl-Systeme benötigen eigene Builds.

```sh
python3 scripts/build-linux-release.py
python3 scripts/package-game.py --platform linux --output build/releases/frankenforce-linux.zip --sdl-source build/linux-inputs/SDL-1.2.15.tar.gz
```

Der Buildhelfer benötigt Docker und lädt geprüfte SDL-, zlib- und ALSA-Quellarchive
explizit auf dem Entwicklungsrechner. Der eigentliche Containerbuild läuft ohne
Netzwerk. Er bindet nur C-Quellcode und Bibliotheksarchive ein, keine Karten und
keine Zugangsdaten. `--offline` verlangt bereits vorhandene Archive. Compiler,
Container und Buildwerkzeuge werden zum Spielen nicht benötigt. Der Pakethelfer
prüft ELF-Loader, relative Laufzeitpfade und die glibc-Symbolversionen.
`build/linux/build-info.json` dokumentiert Toolchain und Quellprüfsummen.

Geprüft ist der Release-Build mit glibc 2.12 im Buildcontainer und als entpacktes
Spielpaket auf Debian 12 mit glibc 2.36 und dessen eigenen X11-/ALSA-Bibliotheken.
Dort bestehen Selbsttests, SDL-Menü-/LAN-Tests und die isolierten X11-Prüfungen
für Missionsstart, Fokusverlust, Fortsetzen und drei Vollbild-Wechselpaare ohne
XRandR-Änderung. Die Container verwenden den aktuellen Kernel des Testrechners.

Ein erfolgreicher Test gegen alte glibc im Container belegt keinen Start auf
einem tatsächlich alten Kernel. Ein Lauf auf Linux 2.6.32 bleibt gesondert zu
prüfen. Die Binärdatei verwendet keine optionalen Prozessorerweiterungen oberhalb
der generischen x86-64-Basis.

Für lokale Quellcode-Builds werden native SDL-1.2-Entwicklungsdateien, zlib,
ein C99-Compiler und Make benötigt. Ein separat gebautes SDL 1.2.15 ist möglich:

```sh
python3 scripts/build-sdl12.py
make SDL_CONFIG="$PWD/build/sdl12/bin/sdl-config"
./run.sh --profile low
```

Die SDL-Bibliothek besitzt ALSA-/PulseAudio-Ausgabe; CD-ROM und Joystick sind deaktiviert.
Der Mixer nutzt ausschließlich SDL-1.2-Audiofunktionen. Der Windows-Build verwendet
WinMM für optionale MIDI-Ausgabe. Unter Linux wird ALSA-Sequencer-Ausgabe optional
über libasound gebaut, wenn pkg-config dessen Entwicklungsdateien findet; Raw-MIDI
und die interne MIDI-Wiedergabe benötigen diese zusätzliche Anbindung nicht.
Classic Mac OS und macOS nutzen die interne Wiedergabe.
Audio-Mischung und MIDI-Fallback sind mit dem SDL-Dummy-Treiber und einem
Test-MIDI-Ausgang geprüft; ein echter MIDI-Hardwarelauf ist nicht nachgewiesen.

`sdl-config` muss zur verwendeten SDL-1.2-Bibliothek gehören:

```sh
make SDL_CONFIG=/pfad/zu/sdl-config
```

Für einen SDL-Build auf einem Entwicklungsrechner:

```sh
python3 scripts/build-sdl12.py --prefix /tmp/frankenforce-sdl12
make SDL_CONFIG=/tmp/frankenforce-sdl12/bin/sdl-config
```

`--dummy-only` baut eine kleine SDL-Testbibliothek ohne sichtbares Fenster. Dieser
Build ist für CI und automatisierte Tests vorgesehen. Die Python-Buildhelfer
benötigen einen aktuellen Python-Interpreter mit sicherer tarfile-Extraktion.

## Windows 2000

Auf dem Build-Rechner werden Python, Make und ein `i686-w64-mingw32`-Cross-Compiler
benötigt:

```sh
python3 scripts/build-windows.py
```

Der Helfer prüft SHA-256-Summen der offiziellen SDL-1.2.15-MinGW- und zlib-1.2.13-
Archive. Er erzeugt `build/windows/frankenforce.exe`, `SDL.dll`, `run.bat`,
Bibliothekslizenz/-quellenhinweise und PE-Importlisten. Die EXE verwendet das
Windows-5.0-Subsystem, `_WIN32_WINNT=0x0500`, MSVCRT, Winsock 2 und statische zlib; WinMM kommt als Windows-Systembibliothek hinzu.
Eine Prüfung verwirft häufige jüngere API-/Runtime-Abhängigkeiten; sie ist keine
vollständige Prüfung sämtlicher System-DLL-Exporte von Windows 2000.

Im Programmverzeichnis wird eine passende lokale Karte unter `data/sector-01.dcm.gz`
sowie `assets/visuals.ffz` benötigt. `run.bat` startet aus diesem Verzeichnis und wählt SDLs Software-Treiber
`windib`. Die SDL-Hauptfunktion schreibt Ausgaben nach `stdout.txt`/`stderr.txt`
neben der EXE. Einstellungen liegen unter `%APPDATA%/Frankenforce/settings.cfg`,
sonst in `Frankenforce.cfg` neben dem Startverzeichnis.

Ein neuer Compiler kann trotz passender Spiel-APIs zusätzliche Laufzeitimporte
verursachen. Vor einem Windows-2000-Binärrelease sind die EXE und ihre DLLs auf dem
Zielsystem einschließlich Grafik, Einstellungen und UDP zu prüfen.

## Classic Mac OS 9

Der Classic-Zweig wird mit `FF_CLASSIC_MAC` und `FF_SDL_NET` kompiliert. Er benötigt:

- Einen C99-fähigen PowerPC-Compiler mit einer passenden Classic-C-Laufzeit.
- Das Classic-Mac-SDK / Universal Interfaces für Files, Processes und Timer.
- Native SDL 1.2 samt Classic-Startcode und Toolbox-Video-Treiber.
- **SDL_net 1.2.7**, für Open Transport gebaut und mit derselben SDL-/C-Laufzeit.
- zlib für diese Toolchain.

SDL_net 1.2.8 enthält keine Open-Transport-Anbindung. Die native SDL-1.2-Distribution
enthält MPW-/CodeWarrior-Projektmaterial; diese Projekte allein sind kein Nachweis,
dass der verwendete Compiler den C99-Spielcode übersetzt.

Alle C-Dateien aus `src/` in das native Projekt aufnehmen. Beim Linken werden SDL,
SDL-Startcode, SDL_net, zlib und die passenden Classic-Systembibliotheken benötigt.
Das Programm muss als Classic-PowerPC-Anwendung mit passenden Ressourcen/CFM-
Einstellungen erzeugt werden. Der Quellcode verwendet HFS-Pfade und legt
`Frankenforce.cfg` im Anwendungsverzeichnis ab. Für einen ersten Test das niedrige
Profil wählen und eine ausreichend große Anwendungs-Speicherpartition vorsehen
(zum Beispiel 96 MiB); der tatsächliche Classic-Speicherbedarf ist nicht gemessen.

Ein echter Classic-Build ist in dieser Entwicklungsumgebung mangels passender
Toolchain und SDK nicht geprüft. Der SDL_net-1.2.7-Adapter ist unter Linux mit
Spiel-, Menü- und UDP-Protokolltests geprüft; das testet nicht Open Transport selbst.

## Prüfungen

```sh
# Lokale importierte Karte erforderlich:
make test

# Mit gebauter Windows-EXE, Wine und eigenem Test-Winepräfix:
WINEPREFIX=/pfad/zum/testpraefix python3 tests/wine_interop.py
```

Die Plattformtests verwenden echte SDL-1.2-Ereignisse und prüfen Texteingabe,
Mausrad, Fokuswechsel, Ereigniswarteschlange, Fenstergröße, Skalierung auf eine
16-Bit-Oberfläche, Zeitmessung und das Ersetzen vorhandener Einstellungen.
`tests/x11_focus.py` prüft auf einem isolierten Xvfb-/Openbox-Desktop den
Spielstart, echte Tastatureingaben, tatsächlichen Fokusverlust und Fortsetzen.
Die Testkarte besteht aus synthetischem Gelände ohne externe Geodaten.
Der Wine-Test prüft POSIX-Host/Win32-Client und Win32-Host/POSIX-Client einschließlich
Host-Mission, Ausrüstung, Bewegung und Abmeldung. Die GitHub-CI baut native SDL 1.2
für Linux-Tests und eine Windows-PE32-Datei; sie lädt keine geografische Karte.

Primärquellen:

- https://github.com/libsdl-org/SDL-1.2/blob/main/README.MacOS
- https://github.com/libsdl-org/SDL-1.2
- https://www.libsdl.org/projects/SDL_net/release/SDL_net-1.2.7.tar.gz
- https://discourse.libsdl.org/t/sdl-net-1-2-8-released/34

Desktop-Vollbild ändert ausschließlich das Spielfenster. X11 verwendet EWMH über
libX11 (Build-Erkennung mit pkg-config), Windows die Fensterstile und Größe des
aktuellen Monitors. Es werden keine Bildschirmmodi angefordert. Ohne sicheren
Desktop-Pfad wird der Vollbildwunsch abgelehnt; das Fenster bleibt erhalten.
