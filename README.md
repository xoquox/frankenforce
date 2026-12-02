# Frankenforce

Frankenforce ist ein taktisches First-Person-Spiel in C mit SDL 1.2. Landschaft, Gebäude, Vegetation und Figuren werden vollständig auf der CPU gerendert. Das Spiel bietet Singleplayer und Multiplayer im lokalen Netzwerk auf einer aus realen Geodaten erzeugten Karte um Stettfeld.

[GitHub-Projekt](https://github.com/xoquox/frankenforce) · [MIT-Lizenz für den Code](LICENSE) · [Datenlizenzen und Veröffentlichung](LICENSING.md)

Die lokal erzeugte Karte enthält echte bayerische DGM1-Höhen und OSM-Daten um **96188 Stettfeld**, Mittelpunkt OSM-Ortsknoten 240088935 (49.9714011 N, 10.7234745 E). Das Gelände umfasst 4.096 × 4.096 km bei 2 m Gitterweite; begehbar ist ein Kreis mit 2 km Radius. Das öffentliche Repository enthält Quellcode und Importwerkzeuge, aber keine fertige Mischkarte, Rohdaten oder daraus erzeugte Screenshots. Nach dem einmaligen Kartenimport ist zum Spielen kein Internetabruf nötig.

## Start

Nach einem frischen Klonen zuerst die Karte erzeugen (einmalig, benötigt Internet und die Import-Abhängigkeiten):

```sh
git clone https://github.com/xoquox/frankenforce.git
cd frankenforce
nix-shell --run 'make map'
```

Anschließend auf NixOS:

```sh
./run.sh
./run.sh --profile low
./run.sh --profile high
```

| Profil | Standardauflösung | Sichtweite | Zweck |
|---|---:|---:|---|
| `low` | 640×480 | 1.200 m | Einkern-Rechner, klassische 4:3-Ansicht |
| `balanced` | 960×540 | 1.700 m | Standard |
| `high` | 1280×720 | 1.700 m | höhere Bildauflösung |

Die Hausgrundrisse sind in allen Profilen dieselben. Es gibt keine groben Ersatzwürfel im niedrigen Profil. Auflösung ist separat wählbar, beispielsweise `./run.sh --resolution 1920x1080`. F5 wechselt zwischen 640×480, 800×600, 960×540, 1280×720 und 1920×1080. Fensteränderungen und Vollbild bewahren das Seitenverhältnis.

Auf anderen Linux-Systemen benötigt der Laufzeitcode nur **native SDL 1.2, zlib, libm und libc**. Zum Bauen kommen ein C99-Compiler und Make hinzu:

```sh
# Zum Kartenimport zusätzlich Python 3, numpy, rasterio und pyproj installieren.
python3 tools/import_map.py
make
./frankenforce --profile low
```

Python, numpy, rasterio, pyproj und Nix werden vom fertigen Spiel nicht benötigt. Python-Geopakete dienen ausschließlich dem Kartenimport auf einem Entwicklungsrechner. Der normale Build benötigt weder OpenMP noch LTO noch spezielle Prozessor-Instruktionssätze. SDL 1.2 steht unter LGPL-2.1-or-later; die Bibliotheksrechte sind in [THIRD_PARTY.md](THIRD_PARTY.md) beschrieben.

## Hauptmenü und Einsatzstart

`./run.sh` beziehungsweise `./frankenforce` öffnet den Startbildschirm. Die Menüs lassen sich mit der Maus oder Pfeiltasten und Enter bedienen. Links/Rechts ändert Auswahlwerte; Esc geht zurück. Bei Serveradresse und Port startet ein Klick beziehungsweise Enter die Texteingabe; Ctrl+A leert das Feld, Rücktaste löscht Zeichen, Enter beendet die Eingabe.

- **Singleplayer:** Mission wählen → Ausrüstung wählen → Einsatz starten.
- **Multiplayer:** Adresse und UDP-Port eingeben. Ein Host wählt Mission und Ausrüstung; Gäste wählen ihre Ausrüstung und verbinden sich. Die Mission bestimmt der Host.
- **Einstellungen:** Profil, Auflösung, Vollbild, Mausgeschwindigkeit und umgekehrte Y-Achse. „Anwenden und speichern“ übernimmt die Werte sofort. „Zurück“ verwirft nicht angewendete Änderungen.
- **Beenden:** Schließt Frankenforce.

Im Spiel öffnet **Esc** das Einsatzmenü mit Fortsetzen, Einstellungen, Einsatz verlassen und Spiel beenden. **Simulation, Gegner und Netzwerk laufen dabei weiter, auch im Singleplayer.** Der eigene Spieler erhält während der Menübedienung keine Bewegungs- oder Schussbefehle und kann weiterhin getroffen werden. Beim Verlassen eines gehosteten Einsatzes endet dieser auch für die Gäste. Ein normal abgemeldeter Client verschwindet sofort vom Server.

Grafik- und Mausoptionen liegen unter `$XDG_CONFIG_HOME/frankenforce/settings.cfg`, sonst unter `$HOME/.config/frankenforce/settings.cfg`. Für Tests oder portable Starts überschreibt `FRANKENFORCE_CONFIG=/pfad/settings.cfg` diesen Ort. Die Datei enthält ausschließlich Einstellungen. Kommandozeilenoptionen ändern zunächst nur den aktuellen Start; im Menü gespeicherte Werte gelten bei späteren normalen Starts.

## Missionen und Ausrüstung

Alle drei Missionen verwenden dieselbe echte Stettfeld-Karte mit verschiedenen Start-/Zielpunkten:

| Mission | Einsatz |
|---|---|
| Funkstille | Funknetz am Ortsrand wiederherstellen |
| Dorfpatrouille | Kontrollpunkte im Ortskern sichern |
| Höhenlinie | Beobachtungsposten in den nördlichen Hügeln sichern |

Die erste Version verwendet in allen Varianten drei aktivierbare Punkte und neun Gegner. Weitere Missionsarten und Karten können später ergänzt werden.

| Primärwaffe | Magazin | Schaden | Schussabstand | Reichweite |
|---|---:|---:|---:|---:|
| Sturmgewehr | 30 | 40 | 0,16 s | 650 m |
| Präzisionsgewehr | 10 | 85 | 0,60 s | 1.100 m |
| Maschinenpistole | 40 | 22 | 0,085 s | 300 m |

Feldausrüstung bietet normales Tempo und 100 Lebenspunkte. Die Schutzweste erhöht auf 125 Lebenspunkte bei 15 % weniger Tempo. Das Sanitätspaket bietet 100 Lebenspunkte und schnellere Regeneration bei 5 % weniger Tempo. Regeneration setzt drei Sekunden nach dem letzten Treffer ein. Waffen und Ausrüstung werden beim Respawn beibehalten; im Netzwerk entscheidet der Server über diese Werte. Die Auswahl gilt für den nächsten Einsatz und lässt sich während eines laufenden Einsatzes nicht austauschen.

## Spielen

Drei Funkpunkte A, B und C aktivieren. Innerhalb von 12 m **E fünf Sekunden halten**. Neun einfache Gegner bewachen die Punkte. Alle Spieler arbeiten zusammen; Funkpunkte und Gegner sind gemeinsam. Spieler erhalten nach fünf Sekunden einen Respawn, Gegner nach 35 Sekunden, solange ihr Funkpunkt nicht aktiviert ist. Nachladen füllt das Magazin wieder auf. Es gibt keinen Friendly Fire. Nach Aktivierung aller Punkte erscheint die Erfolgsmeldung; die Karte bleibt begehbar. Neustart des Hosts/Servers setzt die Mission zurück.

| Taste | Aktion |
|---|---|
| WASD, Maus oder Pfeiltasten | Laufen, seitwärts gehen, Blickrichtung |
| Linke Maustaste / R | Schießen / Nachladen |
| Rechte Maustaste / Z | Zielfernrohr des Präzisionsgewehrs ein-/ausschalten |
| Mausrad / + / − | Vergrößerung: 2×, 4×, 8×, 16×, 32× |
| Shift / Leertaste | Rennen / Springen |
| E halten | Funkpunkt aktivieren |
| M / F1 | Übersichtskarte / Hilfe |
| F5 / F11 | Auflösung / Vollbild |
| Esc | Einsatzmenü öffnen / zum Spiel zurückkehren |
| Fenster schließen / Alt+F4 | Beenden |

In der Ausrüstung **Präzisionsgewehr** wählen. Das Zielfernrohr startet mit 4× und verändert die Perspektive des CPU-Renderers bis 32×; Maus und Pfeiltasten werden entsprechend feiner. Gelände und Bäume erhalten im Zoom wieder ihre feineren Detailstufen. Das Absehen besitzt Milliradian-Teilstriche; Vergrößerung und Absehen sind lokal, Treffer werden weiterhin vom Server geprüft. Die Waffenreichweite bleibt 1.100 m, die Sichtweite hängt vom Profil ab.

Das HUD ist zurückhaltend; Hilfe und Übersichtskarte erscheinen auf Tastendruck. Fenstername, Startbildschirm und Einsätze tragen den Titel „Frankenforce“.

## Netzwerk

```sh
./run.sh --host
./run.sh --connect 192.168.1.50
./run.sh --server
```

Standard: **UDP 26770**, mit `--port` konfigurierbar. Die Firewall des Hosts muss diesen Port erlauben; das Spiel verändert sie nicht. Alle Teilnehmer benötigen den neuen Programmstand mit **Netzwerkprotokoll FFN4** und dieselbe **DCMAP006-Karte**; die Karte wird beim Verbindungsaufbau über CRC geprüft. Unterstützt werden ein Host plus 15 Clients beziehungsweise 15 Spieler am eigenständigen Server.

Die Simulation läuft mit 60 Hz, Zustände werden mit 20 Hz und Client-Eingaben mit höchstens 30 Hz übertragen. Der Server entscheidet über Bewegung, Kollision, Treffer, Gegner und Missionsfortschritt. Inaktive Eingaben halten nach 0,3 s an; Verbindungen laufen nach 12 s aus, Clients versuchen erneut zu verbinden. Dies ist ein LAN-Prototyp mit geglätteter Kamera, ohne Client-Vorhersage, Lag-Kompensation, Serverliste, NAT-Vermittlung oder Verschlüsselung.

## Darstellung und Speicher

Das Gelände verwendet einen **CPU-Voxel-Space-Höhenfeldrenderer**. Tiefenreihen, vorab berechnete Abtastabstände, kompakte RGB565-Farben, Geländestufen für die Ferne und konservative Höhenobergrenzen reduzieren Speicherzugriffe und Rechenarbeit. Verdecktes Gelände hinter nahen Häusern wird übersprungen.

Häuser verwenden die tatsächlichen OSM-Grundrisse mit zusammenhängenden Wand- und Dachflächen. Ein eigener **CPU-Span-Rasterizer** zeichnet diese perspektivisch mit Tiefenpuffer, naher Clipping-Ebene und gerichteter Beleuchtung. Vorn liegende Gebäude werden zuerst gezeichnet; vollständig verdeckte Gebäude werden ausgelassen. Fenster und Türen bleiben feine Texturdetails. Bodenraster, Gebäudegrundrisse und Hauskollisionen sind getrennt.

Straßen im Umkreis von 720 m um das Ortszentrum erhalten scharf begrenzte, dem Gelände folgende CPU-Flächen mit OSM-Breiten oder Breiten nach Straßenklasse. Asphalt, Schotter und Pflaster sind unterscheidbar; Wohn- und Zufahrtsstraßen besitzen schmale Randsteine. Sichtweite und Zoom begrenzen die Detailflächen; entfernte Straßen bleiben Teil des Höhenfelds. Straßenflächen blockieren die Bewegung nicht.

Gebäudetags unterscheiden Wohnhäuser, Scheunen, Garagen und Kirchen durch Höhen, Tore, Fenster und Dachfarben. Bei unklassifizierten Grundrissen ohne Adresse werden sehr kleine Gebäude als Garagen und große als Wirtschaftsgebäude angenähert; mittlere Grundrisse erhalten Wohnhausfassaden. Das ist keine gesicherte Nutzungszuordnung. Mariä Himmelfahrt besitzt einen vereinfachten hellen Kirchenbau mit dunklem Turm und Turmuhr. Der [öffentliche Kirchenfotobeleg](https://www.kirchbau.de/300_datenblatt.php?id=10337) dient als Form- und Farbreferenz; Bildpixel werden nicht als Spieltexturen verwendet. Kartierte Mauern und Bänke sowie angenäherte Friedhofseinfassungen mit Zugängen und Grabsteinen ergänzen den Ort. Mauern und massive Dekoration haben Kollision.

Bäume und Figuren sind Sprites; Figuren verwenden acht Richtungen. Der Wald besitzt einen räumlichen 32-m-Index und zwischengespeicherte Bodenhöhen. Entfernte Baumkronen werden zu kleinen Sprite-Gruppen zusammengefasst; Nähe und Vergrößerung schalten auf einzelne Bäume um. Konservative Tiefenkacheln verwerfen verdeckte Bäume, transparente Sprite-Ränder werden übersprungen. Das Zielfernrohr rendert nur den benötigten Ausschnitt. Die Waffenansicht wird als eigene Gewehrzeichnung auf der CPU erzeugt. SDL präsentiert lediglich den fertigen Pixelpuffer über eine Software-Surface. Der Code verwendet keinen GPU-3D-Renderer, OpenGL oder Vulkan. Der Desktop-Compositor kann das fertige Fenster anschließend selbst über die GPU darstellen.

Die Karte benötigt einschließlich Hausflächen, Suchindex und Geländestufen etwa **33,8 MiB allozierten Speicher**. Dies ist nicht der gesamte Prozessspeicher: Pixel-/Tiefenpuffer, Texturen, SDL, libc und Allokator kommen hinzu. Prozess-Spitzenwerte und Einkern-Messungen stehen in [data/benchmark.json](data/benchmark.json). Das Entwicklungsziel ist ein Spielprozess unter 64 MiB im niedrigen Profil, damit bei 1 GiB Gesamtspeicher ausreichend Platz für ein leichtes Linux bleibt. Das ist keine Messung des gesamten Betriebssystems.

Gebäudehöhen ohne OSM-Angabe, unklassifizierte Gebäudenutzungen, Dachformen, Fassaden, Turmproportionen, Friedhofsdetails, Bankmaße und Bäume sind angenähert. Der Ort ist keine vermessene Fassadenrekonstruktion. Hausinnenräume, echte Fensteröffnungen, Höhlen, Zerstörung, Fahrzeuge und Sound sind nicht implementiert. Mehrteilige OSM-Wald- und Wasserflächen werden einschließlich ihrer Innenringe importiert; getrennte Brückenebenen werden nicht ausgewertet. Bäume haben keine Kollision; die KI verwendet einfache Wach- und Angriffsabläufe.

## Leistungsmessungen

Intel Core i5-6200U, auf **einen CPU-Kern** gebunden, feste Ansichten und je 180 Bilder, SDL-Dummy-Ausgabe ohne parallel laufende Compilerjobs.

| Ansicht | Auflösung | FPS | Spitzen-RAM des gesamten Prozesses |
|---|---:|---:|---:|
| Ortsansicht, feste Nordrichtung | 1280×720 | 41,5 | 52,9 MiB |
| Ortsansicht, niedriges Profil, Nordrichtung | 640×480 | 103,6 | 45,9 MiB |
| Nördliche Übersicht, erhöht, niedriges Profil | 640×480 | 68,1 | 45,9 MiB |
| Zielfernrohr 32×, Nordrichtung | 1280×720 | 54,7 | 52,8 MiB |

Die Szenen sind eigene Lastproben. Andere Blickrichtungen und echte Fensterpräsentation können abweichen. Das niedrige Profil verwendet 1.200 m Sichtweite, HD hier 1.700 m. Die ausführbare Datei benötigt etwa **140 KiB**, die Karte **10,87 MiB** Speicherplatz. Die Messwerte einschließlich Renderzeiten stehen in [data/benchmark.json](data/benchmark.json). Diese Werte sind keine Leistungszusage für einen alten Prozessor.

## Plattformen

Der gemeinsame Spielcode verwendet C99 und eine SDL-1.2-Anbindung. Netzwerk, Dateipfade und Zeitmessung sind in Plattformmodulen gekapselt. Entwicklungsziele sind Linux 2.6.32, Windows 2000 und Classic Mac OS 9 auf PowerPC mit maximal 1 GiB Gesamtspeicher. Plattformen, Buildbefehle und konkrete Prüfgrenzen stehen in [PLATFORMS.md](PLATFORMS.md).

Linux ist mit nativer SDL 1.2.15 geprüft. Die 32-Bit-Windows-Datei ist cross-kompiliert und unter Wine geprüft; ein Lauf auf echtem Windows 2000 steht aus. Für Classic Mac OS 9 gibt es einen Unterbau mit SDL_net 1.2.7/Open Transport und HFS-Pfaden; ein nativer Build mit Classic-SDK ist nicht nachgewiesen. macOS besitzt einen POSIX-/Mach-Zweig, benötigt aber ebenfalls einen passenden SDL-1.2-Build und einen nativen Test.

Ein kleiner Linux-Build mit passenden Zielsystem-Bibliotheken:

```sh
make legacy SDL_CONFIG=/pfad/zur/nativen/sdl-config
```

`make legacy` verwendet `-Os -std=c99 -fomit-frame-pointer`. Compiler, C-Laufzeit und Bibliotheken müssen zum jeweiligen Zielsystem passen. Ein aktueller Nix-/glibc-Build und die Bindung an einen CPU-Kern emulieren keinen alten Rechner.

## Prüfen und messen

```sh
# Vollständige Spieltests benötigen die zuvor lokal importierte Karte.
nix-shell --run 'make test'
nix-shell --run 'python3 tools/benchmark.py --resolution 1280x720'
nix-shell --run 'python3 tools/benchmark.py --profile low --resolution 640x480'
```

Der X11-Fokustest prüft Spielstart, Tastatureingaben, Fokusverlust und Fortsetzen auf einem isolierten Xvfb-/Openbox-Desktop. Er verwendet synthetisches Gelände und benötigt keine Geodaten.

Der SDL-Front-End-Test bedient die echten Menüs, startet eine Mission mit Ausrüstung, speichert und lädt Einstellungen, prüft die weiterlaufende Simulation im Menü und tritt einem LAN-Host über das Multiplayer-Menü bei.

C-Tests prüfen Bewegung, Missionsabschluss, Treffer, Nachladen, Respawn, Sichtdeckung, genaue Hausumrisse, Projektion, vorderes Gelände vor Hauswänden, Nah-Clipping und Netzwerkformat. Python-Geometrietests prüfen konkave Grundrisse und geschlossene Satteldächer. OSM-Tests prüfen umgekehrte und ungeordnete Polygonränder, Innenringe, Inseln, unvollständige Grenzen und die tatsächlich gespeicherte nördliche Waldfläche. Scope-Tests prüfen Eingaben, feine Mausbewegung, tatsächliche Vergrößerung der Hausprojektion und den Erhalt der Vergrößerung beim Auflösungswechsel. Der UDP-Test startet einen Server und zwei getrennte C-Clients und prüft Bewegung, gemeinsamen Zustand und Ablehnung falscher Karten sowie veralteter/abgeschnittener Eingaben oder falscher UDP-Absender.

Der Benchmark bindet das gesamte Spiel an einen CPU-Kern und misst eine feste Anfangsansicht. Er gibt FPS, durchschnittliche Renderzeiten, allozierten Kartenspeicher und maximalen residenten Prozessspeicher separat aus. Python ist hierfür nur ein Entwicklungswerkzeug. Fair vergleichen: gleiche Auflösung, Sichtweite, Szene, Kernbindung und keine gleichzeitig laufenden Compilerjobs.

Bilder ohne sichtbares Fenster:

```sh
SDL_VIDEODRIVER=dummy ./frankenforce --resolution 1280x720 --frames 2 --screenshot /tmp/stettfeld.ppm
```

`--quickstart` überspringt das Hauptmenü. Auch `--host`, `--connect`, `--server`, `--headless`, `--frames` und `--overview` starten direkt, damit automatisierte Tests und Messungen reproduzierbar bleiben. `--menu --frames 2` zeigt dagegen gezielt das Hauptmenü. `--mission 0|1|2`, `--weapon 0|1|2` und `--kit 0|1|2` wählen Startwerte für direkte Starts.

`--zoom 2|4|8|16|32` startet mit Zielfernrohr, zusammen mit `--weapon 1`. `--north-view` richtet die Testansicht nach Norden.

`--overview` hebt die Kamera für eine Geländeübersicht an, nur offline. `--frames`, `--seconds`, `--headless`, `--autopilot` und `--report` unterstützen reproduzierbare Testläufe. `--help` zeigt die Optionen.

## Karte und Lizenzen

```sh
nix-shell --run 'make map'
```

`tools/import_map.py` lädt die benötigten 25 DGM1-Kacheln und OSM-Kartenauszüge in `data/cache/`; vorhandene Dateien werden wiederverwendet. Mehrteilige Landflächen werden aus OSM-Relationen zusammengesetzt; fehlende Randstücke lädt der Import über die vollständige Relation nach. Innenringe bleiben ausgespart, separat kartierte Seen und bewaldete Inseln werden erhalten. Nicht geschlossene Grenzen führen zum Fehler, statt Waldflächen zu erfinden. `tools/geometry.py` erzeugt kompakte Gebäudeflächen aus den Grundrissen; `tools/village.py` ergänzt Straßenstreifen, Nutzungsprofile, Mauern und Dorfdetails. Das Laufzeitformat ist DCMAP006; DCMAP005 bleibt lesbar. Bei unvollständiger Höhenabdeckung bricht der Import ab. Der fertige Import kann anschließend auf den alten Spielrechner kopiert werden.

Lokale Ausgabe: `data/stettfeld.dcm.gz` und `data/sources.json` mit Quellen, Ausdehnung und SHA-256-Prüfsummen. Echte Höhen werden auf 2 m resampelt; Gebäudesockel werden auf eine gemeinsame Höhe gesetzt. Bodenfarben werden aus OSM-Landnutzung abgeleitet, nicht aus Luftbildern. Die Karte enthält rund **7,09 km² Wald**, davon **5,46 km² nördlich des Ortszentrums**, und etwa **79.900 Bäume**. Baumpositionen und Dichte sind angenähert; es handelt sich nicht um einzeln vermessene Bäume.

Spielcode und eigene prozedurale Grafikroutinen: **MIT**, siehe [LICENSE](LICENSE). Geodaten sind davon ausgenommen. Die Lizenzzuordnung, vollständigen Lizenztexte, Quellenvermerke, Änderungen und die Veröffentlichungsgrenze stehen in [LICENSING.md](LICENSING.md), [NOTICE](NOTICE) und [data/README.md](data/README.md).

Das öffentliche Quellcode-Repository enthält Quellcode, Importwerkzeuge und Lizenzhinweise. Die zusammengeführte DCMAP-Karte und Kartenbilder sind lokale Importergebnisse und nicht Teil des Quellcode-Pakets. Der Import kombiniert OSM- und DGM-Inhalte und passt Gebäudesockel anhand beider Quellen an. Eine pauschale MIT- oder ODbL-Lizenzierung des gesamten Ergebnisses wird nicht behauptet. Öffentliche Kartenpakete benötigen eine geklärte Datentrennung oder eine passende Freigabe.

## Quellcode-Veröffentlichung

`scripts/prepare-source-release.py /tmp/frankenforce-source` erzeugt einen neuen, sauberen Quellcode-Ordner anhand einer festen Positivliste. Die lokale Karte, Rohdaten, Screenshots, ausführbaren Dateien und Zugangsdaten werden dabei ausgelassen. Der Zielordner muss leer sein. Die GitHub-CI baut native SDL 1.2 und den Spielcode für Linux, prüft die Plattform-, Geometrie- und OSM-Topologietests und erzeugt einen Windows-Cross-Build ohne Kartendownload; vollständige Spiel-/LAN-Tests laufen lokal mit der importierten Karte.
