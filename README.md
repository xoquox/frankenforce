# Frankenforce

![Frankenforce](assets/art/frankenforce-logo.png)

Frankenforce ist ein taktisches First-Person-Spiel in C mit SDL 1.2. Landschaft, Gebäude, Vegetation und Figuren werden vollständig auf der CPU gerendert. Das Spiel bietet Singleplayer und Multiplayer im lokalen Netzwerk auf einer aus realen Geodaten erzeugten Karte.

[GitHub-Projekt](https://github.com/xoquox/frankenforce) · [MIT-Lizenz für den Code](LICENSE) · [Datenlizenzen und Veröffentlichung](LICENSING.md)

Die vorbereitete Karte enthält bayerische DGM1-Höhen, LoD2-Gebäude, aus DOP20 abgeleitete Dachfarben und OSM-Daten im Einsatzgebiet **Sektor 01**. Das Gelände umfasst 4.096 × 4.096 km bei 2 m Gitterweite; begehbar ist ein Kreis mit 2 km Radius. Das Spiel lädt ausschließlich das fertige Kartenpaket und führt keine Datenimporte oder Downloads aus.

## Start

Ein Spielpaket enthält das ausführbare Programm und die fertig vorbereitete Karte. Entpacken und starten:

```sh
./run.sh
./run.sh --profile low
```

Unter Windows `run.bat` starten. `run.sh` startet nur das vorhandene Programm und führt weder Compiler noch Paketmanager aus. Die Erstellung von Karten ist eine getrennte Entwicklungsaufgabe, beschrieben unter [Mapbuilder](mapbuilder/README.md).

| Profil | Standardauflösung | Sichtweite | Zweck |
|---|---:|---:|---|
| `low` | 640×480 | 1.200 m | Einkern-Rechner, klassische 4:3-Ansicht |
| `balanced` | 960×540 | 1.700 m | Standard |
| `high` | 1280×720 | 1.700 m | höhere Bildauflösung |

Die Hausgrundrisse sind in allen Profilen dieselben. Es gibt keine groben Ersatzwürfel im niedrigen Profil. Auflösung ist separat wählbar, beispielsweise `./run.sh --resolution 1920x1080`. F5 wechselt zwischen 640×480, 800×600, 960×540, 1280×720 und 1920×1080. Fensteränderungen und Vollbild bewahren das Seitenverhältnis. Vollbild verwendet unter X11 die Vollbildfunktion des Fenstermanagers und unter Windows ein randloses Fenster auf dem aktuellen Monitor. Monitorauflösungen und Monitoranordnung werden nicht umgeschaltet. Ohne unterstützten Desktop-Pfad bleibt das Spiel im Fenster.

Auf anderen Linux-Systemen benötigt der Laufzeitcode nur **native SDL 1.2, zlib, libm und libc**, für X11-Desktop-Vollbild zusätzlich libX11. Zum Bauen kommen ein C99-Compiler und Make hinzu:

```sh
make
./run.sh --profile low
```

Auch ein selbst gebautes Programm benötigt die bereits vorbereitete `data/sector-01.dcm.gz`; der normale Build erzeugt oder lädt keine Geodaten.

Python, numpy, rasterio und pyproj werden vom fertigen Spiel nicht benötigt. Python-Geopakete dienen ausschließlich dem Kartenimport auf einem Entwicklungsrechner. Der normale Build benötigt weder OpenMP noch LTO noch spezielle Prozessor-Instruktionssätze. SDL 1.2 steht unter LGPL-2.1-or-later; die Bibliotheksrechte sind in [THIRD_PARTY.md](THIRD_PARTY.md) beschrieben.

## Hauptmenü und Einsatzstart

`./run.sh` beziehungsweise `./frankenforce` öffnet den Startbildschirm. Die Menüs lassen sich mit der Maus oder Pfeiltasten und Enter bedienen. Links/Rechts ändert Auswahlwerte; Esc geht zurück. Bei Serveradresse und Port startet ein Klick beziehungsweise Enter die Texteingabe; Ctrl+A leert das Feld, Rücktaste löscht Zeichen, Enter beendet die Eingabe.

- **Singleplayer:** Mission wählen → Ausrüstung wählen → Einsatz starten.
- **Multiplayer:** Adresse und UDP-Port eingeben. Ein Host wählt Mission und Ausrüstung; Gäste wählen ihre Ausrüstung und verbinden sich. Die Mission bestimmt der Host.
- **Einstellungen:** Profil, Auflösung, Vollbild, Mausgeschwindigkeit und umgekehrte Y-Achse. „Anwenden und speichern“ übernimmt die Werte sofort. „Zurück“ verwirft nicht angewendete Änderungen.
- **Beenden:** Schließt Frankenforce.

Im Spiel öffnet **Esc** das Einsatzmenü mit Fortsetzen, Einstellungen, Einsatz verlassen und Spiel beenden. **Simulation, Gegner und Netzwerk laufen dabei weiter, auch im Singleplayer.** Der eigene Spieler erhält während der Menübedienung keine Bewegungs- oder Schussbefehle und kann weiterhin getroffen werden. Beim Verlassen eines gehosteten Einsatzes endet dieser auch für die Gäste. Ein normal abgemeldeter Client verschwindet sofort vom Server.

Grafik- und Mausoptionen liegen unter `$XDG_CONFIG_HOME/frankenforce/settings.cfg`, sonst unter `$HOME/.config/frankenforce/settings.cfg`. Für Tests oder portable Starts überschreibt `FRANKENFORCE_CONFIG=/pfad/settings.cfg` diesen Ort. Die Datei enthält ausschließlich Einstellungen. Kommandozeilenoptionen ändern zunächst nur den aktuellen Start; im Menü gespeicherte Werte gelten bei späteren normalen Starts.

## Missionseditor

`./frankenforce-editor` öffnet die Kartenansicht mit Mausplatzierung für
Spielerstart, Gegner, Wegpunkte, Ziele und temporäre Missionsobjekte. Das Menü bietet Speichern,
Rückgängig, neue Missionen und die Übernahme in die Spielauswahl.
Missionen werden vollständig als Lua-4.0-Skripte in `missions/` gespeichert.
[Bedienung und Skriptfunktionen](missions/README.md).

## Missionen und Ausrüstung

Die sechs Missionen verwenden dieselbe vorbereitete Karte **Sektor 01** mit verschiedenen Start-/Zielpunkten:

Die Startpunkte liegen außerhalb der bewachten Einsatzorte. Anmarschrouten sind in der Missionskarte eingezeichnet. Bei der Geiselbefreiung liegt der Sammelpunkt am Ausgangspunkt; die Befreiten müssen dorthin zurückbegleitet werden. Der Konvoi fährt über die Zufahrtsstraße bis in den Ortskern. Erreicht eines seiner Fahrzeuge das Fluchtziel, scheitert der Auftrag.

| Mission | Einsatz |
|---|---|
| Funkstille | Funknetz am Ortsrand wiederherstellen |
| Dorfpatrouille | Drei Geiseln befreien und zum Sammelpunkt eskortieren |
| Höhenlinie | Wachen ausschalten und einen dreistöckigen Wachturm erobern |
| Flussufer | Vom südlichen Dorf die Vorposten passieren, Fähre sichern und ans andere Ufer übersetzen |
| Feldstellungen | Alle Gegner in den Feldstellungen ausschalten |
| Straßensperre | Einen Militärkonvoi abfangen und seine drei Fahrzeuge zerstören |

**Funkstille** besitzt drei Flaggenziele. **Dorfpatrouille** hat ein Rettungsziel, **Höhenlinie** ein Turmziel. Anzahl und Art aller Ziele sind im Editor einstellbar. **Flussufer** besitzt 15 Gegner: sechs an drei Vorposten, sechs an der südlichen Fährseite und drei am anderen Ufer. Vorposten lassen sich umgehen oder bekämpfen. Wegpunkt A wird beim Erreichen bestätigt; für B müssen die sechs Fährwachen besiegt und danach E fünf Sekunden gehalten werden. Anschließend die Fähre mit E starten; die Ankunft am gegenüberliegenden Ufer erfüllt C. Die Missionsauswahl zeigt Route, Wegpunkte und Aktionen auf der Karte. **M** zeigt im Einsatz die Verbindung zum nächsten aktiven Wegpunkt und die weitere Zielreihenfolge.

| Primärwaffe | Magazin | Schaden | Schussabstand | Reichweite |
|---|---:|---:|---:|---:|
| Sturmgewehr | 30 | 40 | 0,16 s | 650 m |
| Präzisionsgewehr | 10 | 85 | 0,60 s | 1.100 m |
| Maschinenpistole | 40 | 22 | 0,085 s | 300 m |

Feldausrüstung bietet normales Tempo und 100 Lebenspunkte. Die Schutzweste erhöht auf 125 Lebenspunkte bei 15 % weniger Tempo. Das Sanitätspaket bietet 100 Lebenspunkte und schnellere Regeneration bei 5 % weniger Tempo. Regeneration setzt drei Sekunden nach dem letzten Treffer ein. Waffen und Ausrüstung werden beim Respawn beibehalten; im Netzwerk entscheidet der Server über diese Werte. Die Auswahl gilt für den nächsten Einsatz und lässt sich während eines laufenden Einsatzes nicht austauschen.

## Spielen

Flaggen und Posten werden innerhalb ihres Zielradius mit **E fünf Sekunden halten** gesichert. Geiseln werden mit E befreit und zum Sammelpunkt begleitet. Wachtürme werden auf der oberen Plattform erobert. Fahrzeuge nehmen Schuss- und Granatenschaden. Alle Spieler arbeiten gemeinsam an den Missionszielen. Spieler erhalten nach fünf Sekunden einen Respawn. Gegner reagieren sichtbar auf Treffer, fallen beim Tod um und bleiben bis zum Missionsende liegen. Gegner erscheinen nicht erneut. Nachladen überträgt vorhandene Reserve ins Magazin; bei leerer Reserve bleibt es leer. Zwischen Spielern gibt es kein Friendly Fire. Nach Erfüllung aller Ziele öffnet sich die Auswahl „Mission neu starten“, „Weiterspielen“ und „Zurück zum Hauptmenü“. Weiterspielen lässt den Einsatz geöffnet. Im LAN startet der Host die Mission gemeinsam für die verbundenen Spieler neu; Gäste wählen zwischen Weiterspielen und Hauptmenü. Die Simulation läuft hinter der Auswahl weiter. Neustart des Hosts/Servers setzt die Mission zurück.

| Taste | Aktion |
|---|---|
| WASD, Maus oder Pfeiltasten | Laufen, seitwärts gehen, Blickrichtung |
| Linke Maustaste / R | Schießen / Nachladen |
| C / X | Knien / Liegen umschalten; erneut drücken zum Aufstehen |
| Rechte Maustaste / Z | Zielfernrohr des Präzisionsgewehrs ein-/ausschalten |
| 1 / 2 / 3 / 4 | Primärwaffe / Seitenwaffe / Wurfmittel / Messer |
| Mausrad | Waffen wechseln; beim Zielen Vergrößerung ändern |
| + / − | Vergrößerung ändern |
| Shift / Leertaste | Rennen / Springen |
| E halten | Funkpunkt aktivieren |
| M / F1 | Übersichtskarte / Hilfe |
| F5 / F11 | Auflösung / Vollbild |
| Esc | Einsatzmenü öffnen / zum Spiel zurückkehren |
| Fenster schließen / Alt+F4 | Beenden |

Das **Präzisionsgewehr** bietet 2×, 4×, 8× und 12× bei 1.100 m Reichweite. Das **schwere halbautomatische Präzisionsgewehr** im Stil einer M82A1 bietet 8×, 16×, 24×, 32× und 48× bei 1.600 m Reichweite. Sein tiefer, längerer Schuss ist bis etwa 800 m hörbar; Wachen hören ihn im freien Gelände bis 500 m. Die Sichtweite hängt vom Profil ab. Maus und Pfeiltasten werden beim Zielen entsprechend feiner. Gelände und Bäume erhalten ihre feinen Detailstufen. Das Absehen besitzt Milliradian-Teilstriche; der Server prüft Flugbahn und Treffer.

Die Ausrüstung umfasst eine Primärwaffe, eine Pistole oder kompakte MP als Seitenwaffe, Splitter- oder Rauchgranaten und ein Messer. **1–4** oder das Mausrad wechseln die Plätze; das Mausrad im Zielfernrohr ändert den Zoom. Leere Ausrüstungsplätze werden übersprungen. Splittergranaten prallen ab und explodieren nach drei Sekunden im Umkreis von neun Metern. Rauchgranaten erzeugen für 20 Sekunden Sichtschutz gegen Wachen. Das Messer benötigt keine Munition.

Munition ist pro Leben begrenzt. Zusätzlich zum geladenen Magazin tragen Sturmschützen fünf, Präzisionsschützen drei, MP-Schützen vier und schwere Scharfschützen zwei Reservemagazine. Die Pistole hat drei Reservemagazine. Ein Munitionspaket verdoppelt Reserven und erhöht die Zahl der Wurfmittel, kostet Beweglichkeit und ersetzt Schutzweste oder Sanitätsausrüstung; es bietet keine Regeneration. Ohne Seitenwaffe oder ohne Wurfmittel passt jeweils ein weiteres Primärmagazin ins Gepäck. Das HUD zeigt **geladen + Reserve** und den aktiven Waffenplatz. Ein Respawn stattet Spieler wieder entsprechend ihrer Auswahl aus.

Das HUD zeigt Soldatenprofil und Gesundheit, Waffe und Magazin, Missionsfortschritt und den nächsten Wegpunkt. Ein nordorientiertes GPS zeigt 320 m Umgebung, Teammitglieder und Funkpunkte; darunter liegt der Richtungskompass mit Wegpunktmarkierung. Hilfe und große Übersichtskarte erscheinen auf Tastendruck. Fenstername, Startbildschirm und Einsätze tragen den Titel „Frankenforce“.


Gegner besitzen getrennte Trefferzonen: **Kopf: ein Treffer**, **Rumpf: zwei Treffer**,
**Arme/Beine: drei Treffer**. Gemischte Treffer addieren ihren Anteil. Diese festen
Trefferzahlen gelten für die Standard-Schusswaffen gegen Gegner; das schwere Gewehr verursacht pro Körpertreffer die doppelte Verwundung. Spieler behalten
Lebenspunkte, Ausrüstungsboni, Regeneration und ihren Respawn.

Kugeln bewegen sich mit waffentypischer Geschwindigkeit und Schwerkraft durch die Welt. Leuchtspur und Geschoss verwenden dieselbe Flugbahn und Flugzeit; Schaden entsteht erst beim Einschlag. Bewegte Ziele können verfehlt werden. Kugeln treffen zuerst die nächste Figur, Gebäudefläche, einen Stamm oder den Boden. An Wänden
und anderen getroffenen Flächen bleiben kleine Einschlagspuren sichtbar. Es gibt
höchstens 64 Spuren; weitere Einschläge ersetzen die ältesten. Einschläge sind
hörbar. Eine Wache innerhalb von etwa 18 m dreht sich zunächst zur Einschlagstelle
und untersucht sie. Sie kennt dadurch nicht den Standort des Schützen. Für 20 Sekunden
steigt ihre Sichtweite von 140 auf 180 m, sie erkennt sichtbare Ziele schneller
und hört Geräusche etwa 15 Prozent weiter. Gelände und Gebäude verdecken sie weiterhin.

Die Ausrüstungsauswahl zeigt Waffenbilder und eine laufende Figur mit der gewählten
Waffe und Ausrüstung: Feldausrüstung, Schutzweste, Sanitätstasche oder Munitionspaket.
Unter **Einstellungen → Gesicht und Figur** stehen 16 Köpfe zur Wahl, acht männliche
und acht weibliche, mit unterschiedlichen Gesichtsformen, Haaren und Hauttönen.
Die Auswahl mit **Anwenden und speichern** übernehmen. Sie bleibt über einen
Spielneustart erhalten und wird im LAN an andere Teilnehmer übertragen.


Wasser besitzt bewegte, perspektivisch zur Fläche passende Wellenlichter auf der
CPU. **WASD** bewegt die Figur auch im Wasser. Bis einschließlich **zwei Meter
vom trockenen Ufer** watet sie langsamer und kann ihre Waffe weiter benutzen;
schmale Bäche bleiben dadurch bewaffnet durchquerbar. Weiter draußen schwimmt
sie: Die Waffe wird verstaut, Schießen, Nachladen und Zielfernrohr sind gesperrt.
Die Egoansicht bleibt beim Schwimmen frei von Waffen und Händen; andere Teilnehmer sehen eine
horizontale Schwimmanimation, auch beim Wassertreten. Am Rand wird die Waffe
wieder verfügbar. Uferabstand und Wasserfläche beruhen auf dem 2-m-Kartenraster;
Wattiefen sind angenähert, es gibt keine vermessene Unterwasserlandschaft.

Die Überführung an der Zufahrt zum Werksgelände besitzt
Fahrbahn, Brüstungen, Unterseite und Stützen. **Oben darüber und unten hindurch**
sind getrennte begehbare Ebenen. Der Verlauf folgt OSM-Weg 31395371. Die
Fahrbahnhöhe verbindet die DGM-Höhen der Zufahrten; Bauteildicken und Stützen
sind angenähert. Durchgehende Gartenmauern mit offenen Zugängen ergänzen das
Dorf. Diese Einfassungen sind aus Gebäudeabständen angenähert und stellen keine
vermessenen Flurstücksgrenzen dar.

**C kurz drücken:** zwischen Stehen und Knien wechseln. **X kurz drücken:**
zwischen Stehen und Liegen wechseln. Die Haltung bleibt nach dem Loslassen erhalten.
Aufstehen benötigt genügend Platz über der Figur. Das Männchen links oben zeigt
Stehen, Knien, Liegen beziehungsweise Schwimmen. Die Knieperspektive liegt
bei etwa 1,08 m statt 1,75 m im Stehen. Die Bewegung sinkt auf 1,9 m/s beim Knien
und 0,8 m/s beim Kriechen, jeweils mit Ausrüstungsfaktor. Sichtpunkt, Schussursprung,
Trefferzonen und sichtbare Körperhaltung folgen der Haltung. Im Wasser bleiben
Wat- und Schwimmgeschwindigkeit maßgeblich.

Die Autobahn besitzt im begehbaren Kartenkreis ihre kartierten getrennten Brückendecks,
einschließlich beider Fahrbahnen am östlichen Ortsrand. Die unteren Wege bleiben
begehbar. Die kurze Unterführung westlich des Dorfes folgt dem kartierten
Durchfahrtshinweis von 3,1 m; lichte Höhen und Bauwerksteile sind spielerisch
angenähert. Alle vorbereiteten Bauwerke stehen in `data/sources.json`.

Die Fähre besitzt Holzplanken, einen lackierten Rumpf, Geländerstützen, Poller
und einen kompakten Seilantrieb. Eine **fiktive Fußgänger-Seilfähre** liegt am Fluss südwestlich des Dorfes, bei
lokalen Kartenmetern ungefähr (719, 2688) und (745, 2596). Beide Anleger besitzen
kurze Zugänge zu vorhandenen Wegen. Auf die Plattform springen und **E drücken**
startet die automatische Fahrt mit 2 m/s. Am leeren Anleger ruft **E** die Fähre
herüber. Ein erneuter Tastendruck ist nötig; gehaltenes E kehrt die Fahrt nicht um.
Mitfahrende Spieler werden transportiert. Der Server steuert Position und Ziel
für alle Teilnehmer. Die Fähre ist frei erfundener Missionsinhalt und bezeichnet
keine tatsächlich vorhandene Verkehrsverbindung. **M** zeigt die Anleger als „SEILFAEHRE“ auf der Karte.

Die zweigleisige Bahnstrecke verwendet beide kartierten Gleisachsen mit jeweils
zwei Schienen, Schwellen und Schotterbett. Die kartierten Bahnbrücken und die
westliche, als Tunnel kartierte Wegquerung besitzen getrennte obere und untere
Ebenen. Konstruktion und lichte Höhen sind angenähert.

Schüsse besitzen sichtbare, bewegte Leuchtspuren mit Tiefenprüfung gegen Gelände
und Gebäude. Die Spur verbindet den Waffenlauf mit dem tatsächlichen Trefferpunkt.
Treffer werden unmittelbar ausgewertet; die sichtbare Spur ergänzt die Schussdarstellung.
Der Server überträgt die Spuren in getrennten UDP-Paketen.

## Ton und MIDI-Musik

Schüsse besitzen eigene Klänge für Sturmgewehr, Präzisionsgewehr und Maschinenpistole.
Schritte verwenden fünfzehn vorbereitete CC0-Klänge von [Kenney](https://kenney.nl/assets/impact-sounds)
und [TinyWorlds](https://opengameart.org/node/5701): je drei Varianten für Gras,
festen Belag, Kies, Laub und feuchten Boden beim Waten. Straßenflächen und die Landbedeckung bestimmen den
Klang; Varianten wechseln mit den Schritten. Treffer, Nachladen, Missionsfortschritt
und Menüs haben eigene Geräusche.
Entfernte Geräusche werden leiser und im Stereobild positioniert. Die eigene
Die Titelmelodie **Mainlinie** (`assets/audio/title.mid`) ist eine eigene rockige
MIDI-Komposition mit Gitarren, Bass und Schlagzeug bei 128 BPM. In einem während
des Einsatzes geöffneten Menü läuft **Fränkische Wacht** (`pause.mid`). Beim
Schließen blendet die Musik aus; Simulation, Netzwerk und Geräusche laufen weiter.
Beide Stücke sind eigene Kompositionen. Die interne Synthese unterstützt
Gitarrenklänge; ein Hardware-MIDI-Ausgang erhält die General-MIDI-Instrumente.

Unter **Einstellungen → Ton und MIDI-Musik** sind Geräusch-, Stimmen- und Musiklautstärke
getrennt einstellbar. **MIDI-Ausgabe: Auto / Hardware** verwendet einen passenden
MIDI-Ausgang: WinMM unter Windows, ALSA-Sequencer oder Raw-MIDI unter Linux.
Ohne nutzbaren Ausgang übernimmt der eingebaute Synthesizer. **Intern** wählt ihn
direkt. Ein MIDI-Eingang allein ist kein Klangerzeuger. Konkrete Gerätewahl,
Vorbereitung und Prüfgrenzen stehen unter [Audio](assets/audio/README.md).
`--no-audio` schaltet die Audioinitialisierung vollständig ab. Server und
fensterlose Clients öffnen keine Audio- oder MIDI-Geräte.

Die Audiodateien sind fertig enthalten; SoundFonts und Downloads werden nicht
benötigt. Originale Melodie, Geräusche und Erzeugungscode stehen unter MIT.
Gegner sprechen gelegentlich kurze, gedämpfte englische Sprachfragmente aus
„Soldier Voice Acting“ von kurt ([OpenGameArt](https://opengameart.org/content/soldier-voice-acting),
CC BY 3.0). Die bearbeiteten Aufnahmen samt Quellenvermerken sind enthalten;
Entfernung und Sichtdeckung dämpfen sie. Der Regler **Stimmen** kann sie stummschalten.

## Netzwerk

```sh
./run.sh --host
./run.sh --connect 192.168.1.50
./run.sh --server
```

Standard: **UDP 26770**, mit `--port` konfigurierbar. Die Firewall des Hosts muss diesen Port erlauben; das Spiel verändert sie nicht. Alle Teilnehmer verwenden **Netzwerkprotokoll FF12**, dieselbe **DCMAP015-Karte** und dieselben Missionsskripte. Der Verbindungsaufbau prüft Karte und Missionskatalog über ihre Prüfsummen. Unterstützt werden ein Host plus 15 Clients beziehungsweise 15 Spieler am eigenständigen Server.

Die Simulation läuft mit 60 Hz, Figurenzustände werden mit 20 Hz und Client-Eingaben mit höchstens 30 Hz übertragen. Einschlagspuren laufen in getrennten Datagrammen bei Änderungen und einmal pro Sekunde zur erneuten Synchronisierung; Figurensnapshots benötigen 1.408 Byte, bis zu 16 Ziele werden in einem zusätzlichen Paket mit maximal 284 Byte übertragen. Missionsobjekte laufen in Gruppen von 16 mit maximal 544 Byte je Paket; Einschlagspuren höchstens 1.304 Byte und getrennte Leuchtspurpakete höchstens 920 Byte. Der Server entscheidet über Bewegung, Kollision, Treffer, Gegner und Missionsfortschritt. Inaktive Eingaben halten nach 0,3 s an; Verbindungen laufen nach 12 s aus, Clients versuchen erneut zu verbinden. Dies ist ein LAN-Prototyp mit geglätteter Kamera, ohne Client-Vorhersage, Lag-Kompensation, Serverliste, NAT-Vermittlung oder Verschlüsselung.

## Darstellung und Speicher

Das Gelände verwendet einen **CPU-Voxel-Space-Höhenfeldrenderer**. Tiefenreihen, vorab berechnete Abtastabstände, kompakte RGB565-Farben, Geländestufen für die Ferne und konservative Höhenobergrenzen reduzieren Speicherzugriffe und Rechenarbeit. Verdecktes Gelände hinter nahen Häusern wird übersprungen.

Gebäude verwenden die amtlichen LoD2-Grundrisse, Wandflächen und Dachflächen. OSM ergänzt Gebäude, die im LoD2-Bestand fehlen. Unterschiedliche Traufhöhen, Firste, Walmdächer, Pultdächer, Flachdächer und Turmflächen bleiben erhalten. Ein eigener **CPU-Span-Rasterizer** zeichnet diese perspektivisch mit Tiefenpuffer, naher Clipping-Ebene und gerichteter Beleuchtung. Vorn liegende Gebäude werden zuerst gezeichnet; vollständig verdeckte Gebäude werden ausgelassen. Fenster und Türen bleiben feine Texturdetails. Bodenraster, Gebäudegrundrisse und Hauskollisionen sind getrennt.

Straßen im gesamten vorbereiteten Kartenausschnitt erhalten scharf begrenzte, dem Gelände folgende CPU-Flächen mit OSM-Breiten oder Breiten nach Straßenklasse. Asphalt, Schotter und Pflaster verwenden dezente vorbereitete Varianten und feine CPU-Oberflächendetails. Landstraßen besitzen Randlinien und gestrichelte Mittellinien; Autobahnfahrbahnen erhalten Fahrstreifenmarkierungen. Wohn- und Zufahrtsstraßen besitzen schmale Randsteine. Sichtweite und Zoom begrenzen die Detailflächen; entfernte Straßen bleiben Teil des Höhenfelds. Straßenflächen blockieren die Bewegung nicht.

Amtliche Nutzungsgruppen und ergänzende OSM-Tags unterscheiden Wohnhäuser, Wirtschaftsgebäude, Garagen und Kirchen. Dachfarben werden vorab aus einem DOP20-Luftbild in eine kleine Palette übertragen. Fassaden besitzen verschiedene Putzfarben, Fensterarten, Fensterläden, dunkles Fachwerk mit Ständern, Riegeln und diagonalen Streben sowie Sockel. Wohnhausfenster werden je Wand in vollständigen Reihen mit ungefähr 5,6 m Abstand aufbereitet. Wandränder bleiben frei, Giebel erhalten höchstens ein mittiges Fenster, dessen gesamter Rahmen unter die Dachkante passen muss. Die Fenster- und Geschossaufteilung ist angenähert; es werden keine vermessenen Fenster oder Fassaden behauptet. Mariä Himmelfahrt verwendet ihre LoD2-Dach- und Turmflächen. Kartierte Mauern und Bänke sowie angenäherte Friedhofseinfassungen mit Zugängen und Grabsteinen ergänzen den Ort. Gärten erhalten sparsame Büsche, einzelne kleinere Bäume und zusammenhängende niedrige Mauern entlang angenäherter Gartengrenzen mit offenen Zufahrten. Die Anordnung ist angenähert und stellt keine vermessenen Grundstücksgrenzen dar. DOP20-Grünbereiche geben Gartenflächen eine vorberechnete Rasenfarbe. Straßen und Gebäudeflächen werden bei der Dekoration ausgespart. Mauern und massive Dekoration haben Kollision.

Bäume, Gartenbüsche und lebende Figuren sind Sprites. Fallende und tote Figuren verwenden acht kompakte vorbereitete Körperflächen-Posen mit je 1.100 Dreiecken. Position und Blickrichtung bleiben fest zur Karte; der CPU-Rasterizer projiziert sie perspektivisch und prüft die Tiefe wie bei anderen festen Objekten. Figuren besitzen acht Blickrichtungen und 60 Posen: Stand, acht Laufschritte mit gesenkter und acht mit angelegter Waffe, drei Bilder fürs Anlegen, Zielen, Schuss und Rückstoß, drei Trefferreaktionen, acht Phasen des Umfallens und acht Schwimmposen sowie je neun Knie- und Liegeposen. Die Schrittphase folgt der zurückgelegten Strecke. Gegner patrouillieren unabhängig vom Spieler. Im Gefecht wechseln sie zwischen Stehen, Knien und Liegen; innerhalb von 16 m stehen sie auf. Ihr Sichtfeld beträgt 110 Grad bei höchstens 140 m; Gelände und Gebäude verdecken Ziele. Sichtkontakt benötigt eine kurze Reaktionszeit. Schritte sind im Nahbereich hörbar, Rennen und Schüsse weiter; Deckung dämpft Geräusche. Verdächtige Geräusche lösen eine Untersuchung aus. Gegner drehen sich zum bemerkten Ort, bewegen sich bei bestätigtem Sichtkontakt vorwärts und seitlich und halten für gezieltes Feuer kurz an. Bei verlorener Sicht suchen sie am letzten bekannten Ort; ohne weiteren Kontakt kehren sie zur Patrouille zurück. Seiten- und Rückenansichten folgen ihrer eigenen Blickrichtung. Der Server überträgt Schrittphase, Anlegen, Treffer-/Sterbephase, Gesicht, Haltung, Fährenposition und Schusszustand; Clients führen die Animation zwischen Paketen weiter. Gartenbüsche werden bis 180 m, Gartenbäume bis 420 m gezeichnet; das Zielfernrohr verlängert diese Detailreichweiten. Gartenpflanzen werden nicht zu Waldkronengruppen zusammengefasst. Große zusammenhängende Waldflächen ab vier Hektar besitzen mindestens 24 m vom Rand entfernt 20–29 m hohe Bäume mit langen freien Stämmen. Ränder und kleine Waldstücke bleiben niedrig. Der Wald besitzt einen räumlichen 32-m-Index und zwischengespeicherte Bodenhöhen. Entfernte Baumkronen werden zu kleinen Sprite-Gruppen zusammengefasst; Nähe und Vergrößerung schalten auf einzelne Bäume um. Konservative Tiefenkacheln verwerfen verdeckte Bäume, transparente Sprite-Ränder werden übersprungen. Das Zielfernrohr rendert nur den benötigten Ausschnitt. Die acht Waffen- und Wurfmittelansichten verwenden vereinfachte, gemalte 384×384-Bilder mit transparentem Hintergrund. Soldatenbilder besitzen 100×112 Pixel, Sterbeposen 128×112 Pixel. Eine gemeinsame 256-Farben-Palette hält Körper, Köpfe und Menüvorschauen kompakt im Speicher. PKWs, Kleinbusse und kleine LKWs sind kleine, fest ausgerichtete CPU-Flächenmodelle in drei Farben; 85 Fahrzeuge stehen verteilt an Ortsstraßen und Einfahrten. Sie bieten Kollision und Sichtdeckung und sind nicht fahrbar. Fahrzeuge nutzen dieselbe Software-Projektion und Tiefenprüfung wie Gebäude. Waffen- und Soldatenbilder liegen fertig unter `assets/visuals.ffz`. Herkunft und Prompts der mit dem eingebauten Bildwerkzeug erzeugten Waffenbilder und der prozeduralen Figuren stehen unter [assets/art/PROMPTS.md](assets/art/PROMPTS.md). SDL präsentiert lediglich den fertigen Pixelpuffer über eine Software-Surface. Der Code verwendet keinen GPU-3D-Renderer, OpenGL oder Vulkan. Der Desktop-Compositor kann das fertige Fenster anschließend selbst über die GPU darstellen.

Die Karte benötigt einschließlich Hausflächen, Suchindex und Geländestufen etwa **56,02 MiB allozierten Kartenspeicher**. Dies ist nicht der gesamte Prozessspeicher: Pixel-/Tiefenpuffer, 13,71 MiB Grafikpixel, Farbpaletten und vorbereitete Körperflächen, bei Audio etwa 3,52 MiB für Geräusche, Stimmen und vorbereitete interne Musik, übrige Texturen, SDL, libc und Allokator kommen hinzu. Der Bedarf realer Audiotreiber und MIDI-Instrumente kann davon abweichen. Prozess-Spitzenwerte und Einkern-Messungen stehen in [data/benchmark.json](data/benchmark.json). Das Entwicklungsziel ist ein Spielprozess unter 64 MiB im niedrigen Profil, damit bei 1 GiB Gesamtspeicher ausreichend Platz für ein leichtes Linux bleibt. Mit Audio liegt die aktuelle Messung bei 87,79 MiB und damit über dem Entwicklungsziel. Das ist keine Messung des gesamten Betriebssystems.

OSM-Ersatzgebäude ohne Höhenangabe, Fassaden, Geschossaufteilung, Friedhofsdetails, Bankmaße und Bäume sind angenähert. Der Ort ist keine vermessene Fassadenrekonstruktion. Vier ausgewählte Gebäude im Einsatzgebiet besitzen offene Eingänge und angenäherte, begehbare Einzelräume mit Boden und Dachunterseite. Innenräume und Türen sind Missionsgestaltung; sie behaupten keine reale Raumaufteilung. Echte Fensteröffnungen, Höhlen, Zerstörung und frei steuerbare Fahrzeuge sind nicht implementiert. Mehrteilige OSM-Wald- und Wasserflächen werden einschließlich ihrer Innenringe importiert; die kartierten Autobahnbrücken im Spielkreis und die Überführung an der Werkszufahrt besitzen getrennte Fahrbahnebenen; Bauwerksmaße und Unterführungskorridore sind angenähert. Baumstämme blockieren Bewegung, Sicht und Kugeln. Büsche und Baumkronen verringern Sichtweite und Erkennungsgeschwindigkeit der Wachen.

## Leistungsmessungen

Intel Core i5-6200U, auf **einen CPU-Kern** gebunden, feste Ansichten und je 180 Bilder, SDL-Dummy-Ausgabe ohne parallel laufende Compilerjobs. Die Renderer-Referenzmessung erfolgt ohne Audio. Der getrennte [Audio-Vergleich](data/audio-benchmark.json) erfasst denselben niedrigen Bildmodus mit und ohne initialisierte SDL-Audioausgabe; ein Dummy-Treiber ersetzt dort die Soundkarte.

| Ansicht | Auflösung | FPS | Spitzen-RAM des gesamten Prozesses |
|---|---:|---:|---:|
| Ortsansicht, feste Nordrichtung | 1280×720 | 38,3 | 90,8 MiB |
| Ortsansicht, niedriges Profil, Nordrichtung | 640×480 | 90,9 | 83,8 MiB |
| Nördliche Übersicht, erhöht, niedriges Profil | 640×480 | 56,8 | 83,8 MiB |
| Zielfernrohr 32×, Nordrichtung | 1280×720 | 44,7 | 90,8 MiB |
| Schweres Zielfernrohr 48×, Nordrichtung | 1280×720 | 44,8 | 91,0 MiB |

Mit initialisierter Audioausgabe einschließlich Stimmen und Schritten benötigt das niedrige Profil hier **87,79 MiB maximalen residenten Prozessspeicher**. Davon sind **56,02 MiB** separat ausgewiesene Kartenallokationen und **3,52 MiB** Audioallokationen. Der Dummy-Treiber ersetzt die Soundkarte. Die CPU-Frequenz ist nicht fixiert; diese aktuellen Messungen belegen keine Beschleunigung gegenüber anderen Programmständen.

Zusätzliche Szenen messen bei 640×480, 1.200 m Sichtweite und derselben Einkernbindung **74,8 FPS unter der Überführung**, **66,3 FPS auf der Fahrbahn**, **75,9 FPS beim Schwimmen mit einem weiteren Schwimmer** und **85,3 FPS bei einer Fährfahrt mit mitbewegtem Spieler**. Diese Proben sind keine allgemeine Leistungszusage. Kamerapositionen und Ablauf stehen im Messbericht.

Die Szenen sind eigene Lastproben. Andere Blickrichtungen und echte Fensterpräsentation können abweichen. Das niedrige Profil verwendet 1.200 m Sichtweite, HD hier 1.700 m. Die ausführbare Datei benötigt etwa **264 KiB**, die Karte **15,16 MiB** Speicherplatz; die vorbereitete Grafik zusätzlich **1,14 MiB** und Audio/MIDI etwa **774 KiB**. Die Messwerte einschließlich Renderzeiten stehen in [data/benchmark.json](data/benchmark.json). Diese Werte sind keine Leistungszusage für einen alten Prozessor.

## Plattformen

Der gemeinsame Spielcode verwendet C99 und eine SDL-1.2-Anbindung. Netzwerk, Dateipfade und Zeitmessung sind in Plattformmodulen gekapselt. Entwicklungsziele sind Linux 2.6.32, Windows 2000 und Classic Mac OS 9 auf PowerPC mit maximal 1 GiB Gesamtspeicher. Plattformen, Buildbefehle und konkrete Prüfgrenzen stehen in [PLATFORMS.md](PLATFORMS.md).

Linux ist mit nativer SDL 1.2.15 geprüft. Die 32-Bit-Windows-Datei ist cross-kompiliert; ein Lauf auf echtem Windows 2000 steht aus. Für Classic Mac OS 9 gibt es einen Unterbau mit SDL_net 1.2.7/Open Transport und HFS-Pfaden; ein nativer Build mit Classic-SDK ist nicht nachgewiesen. macOS besitzt einen POSIX-/Mach-Zweig, benötigt aber ebenfalls einen passenden SDL-1.2-Build und einen nativen Test.

Ein kleiner Linux-Build mit passenden Zielsystem-Bibliotheken:

```sh
make legacy SDL_CONFIG=/pfad/zur/nativen/sdl-config
```

`make legacy` verwendet `-Os -std=c99 -fomit-frame-pointer`. Compiler, C-Laufzeit und Bibliotheken müssen zum jeweiligen Zielsystem passen. Ein Build mit aktueller glibc und die Bindung an einen CPU-Kern emulieren keinen alten Rechner.

Strahlprüfungen verwenden den Gebäudeindex und testen jedes Gebäude höchstens einmal pro Strahl. Stammkollision und Sichtdeckung verwenden den vorhandenen 32-m-Waldindex. Entfernte Waldkronen besitzen kompakte Gruppenbilder; die Nähe und das Zielfernrohr zeigen Einzelbäume. Ein optionaler Gebäudekandidaten-Cache ist standardmäßig ausgeschaltet. Er ist mit `FRANKENFORCE_BUILDING_CACHE=1` für Entwicklungsmessungen aktivierbar. Der Vergleich in [data/forest-benchmark.json](data/forest-benchmark.json) verwendet identische feste Ansichten und eingefrorene Simulation, drei wechselnde Durchläufe pro Einstellung und einen CPU-Kern. Die Messungen erlauben keine verlässliche allgemeine Beschleunigungszusage; 48 Ansichten prüfen pixelgleiche Ausgabe beider Einstellungen.

## Prüfen und messen

```sh
# Vollständige Spieltests benötigen die zuvor lokal importierte Karte.
make test
python3 tools/benchmark.py --resolution 1280x720
python3 tools/benchmark.py --profile low --resolution 640x480
# Optionalen Cache mit eingefrorener Szene vergleichen, an einen Kern binden:
make benchmark-renderer
taskset -c 0 ./build/renderer-benchmark
```

Der X11-Fokustest prüft Spielstart, Tastatureingaben, Fokusverlust und Fortsetzen auf einem isolierten Xvfb-/Openbox-Desktop. Er verwendet synthetisches Gelände und benötigt keine Geodaten.

Der SDL-Front-End-Test bedient die echten Menüs, startet eine Mission mit Ausrüstung, speichert und lädt Einstellungen, prüft die weiterlaufende Simulation im Menü und tritt einem LAN-Host über das Multiplayer-Menü bei.

C-Tests prüfen begrenzte Reserven, Nachladen ohne Munitionsnachschub, Waffenplätze und Ausrüstungstausch, Geschossflugzeit und fallende Flugbahnen, bewegte Ziele, schweres Gewehr, Messer, Wurfmittel, Rauchdeckung, Baumstämme an Indexgrenzen und Brückendurchgang und obere Fahrbahn, Deckenkollision, Uferabstand, Waffensperre, Schwimmanimationen, freie Egoansicht im Wasser, Haltungen und Fährfahrt, die feste Karten-Grundfläche toter Figuren beim Kameradrehen, Schrittmaterialien aus Straßenflächen und Rasterdaten, feste Trefferzahlen pro Körperzone, Treffer-/Sterbeposen, dauerhafte Leichen, Wandeinschläge und deren sichtbare Spuren, Alarmierung durch entfernte Schüsse, Bewegung, Missionsabschluss, Treffer, Nachladen, Respawn, Sichtdeckung, genaue Hausumrisse, Projektion, vorderes Gelände vor Hauswänden, Nah-Clipping und Netzwerkformat. Python-Geometrietests prüfen konkave Grundrisse und geschlossene Satteldächer. OSM-Tests prüfen umgekehrte und ungeordnete Polygonränder, Innenringe, Inseln, unvollständige Grenzen und die tatsächlich gespeicherte nördliche Waldfläche. Scope-Tests prüfen Eingaben, feine Mausbewegung, tatsächliche Vergrößerung der Hausprojektion und den Erhalt der Vergrößerung beim Auflösungswechsel. Der UDP-Test startet einen Server und zwei getrennte C-Clients und prüft Bewegung, gemeinsamen Zustand und Ablehnung falscher Karten sowie veralteter/abgeschnittener Eingaben oder falscher UDP-Absender.

Der Benchmark bindet das gesamte Spiel an einen CPU-Kern und misst eine feste Anfangsansicht. Er gibt FPS, durchschnittliche Renderzeiten, allozierten Kartenspeicher und maximalen residenten Prozessspeicher separat aus. Python ist hierfür nur ein Entwicklungswerkzeug. Fair vergleichen: gleiche Auflösung, Sichtweite, Szene, Kernbindung und keine gleichzeitig laufenden Compilerjobs.

Bilder ohne sichtbares Fenster:

```sh
SDL_VIDEODRIVER=dummy ./frankenforce --resolution 1280x720 --frames 2 --screenshot /tmp/sector-01.ppm
```

`--quickstart` überspringt das Hauptmenü. Auch `--host`, `--connect`, `--server`, `--headless`, `--frames` und `--overview` starten direkt, damit automatisierte Tests und Messungen reproduzierbar bleiben. `--menu --frames 2` zeigt dagegen gezielt das Hauptmenü. `--mission 0|1|2`, `--weapon 0|1|2` und `--kit 0|1|2` wählen Startwerte für direkte Starts.

`--zoom 2|4|8|16|32` startet mit Zielfernrohr, zusammen mit `--weapon 1`. `--north-view` richtet die Testansicht nach Norden.

`--overview` hebt die Kamera für eine Geländeübersicht an, nur offline. `--frames`, `--seconds`, `--headless`, `--autopilot` und `--report` unterstützen reproduzierbare Testläufe. `--help` zeigt die Optionen.

## Karten vorbereiten und Spielpakete bauen

Der eigenständige [Mapbuilder](mapbuilder/README.md) liegt außerhalb des C-Spielcodes. Die zwei Entwicklungsphasen sind ausdrücklich getrennt:

```sh
# Datenbeschaffung auf dem Entwicklungsrechner:
python3 -m mapbuilder fetch
# Offline-Aufbereitung vor dem C-Build:
python3 -m mapbuilder build
# Eigene Sprite-Grafiken offline vorbereiten (nur bei Grafikänderungen):
python3 -m mapbuilder.visuals
# Das Spiel selbst bauen:
make
# Lokales Spielpaket mit fertiger Karte erstellen:
python3 scripts/build-linux-release.py
python3 scripts/package-game.py --platform linux --output build/releases/frankenforce-linux.zip --sdl-source build/linux-inputs/SDL-1.2.15.tar.gz
```

Der Mapbuilder schreibt `data/sector-01.dcm.gz` (DCMAP015) und `data/sources.json` mit Quellen und Prüfsummen. `build` benötigt vorhandene Rohdaten und greift nicht aufs Netzwerk zu. Das Spielpaket enthält Programm, fertige Karte, vorbereitete Sprite-Grafiken, Quellenvermerke und Lizenztexte; Mapbuilder, Rohdaten, Python und Geobibliotheken werden nicht hineinkopiert. Windows-Pakete enthalten SDL.dll und das zugehörige SDL-Quellarchiv über `--sdl-source`; sie werden mit `--platform windows` erzeugt. Linux-Release-Pakete verwenden einen generischen x86-64-Build auf glibc-2.12-Basis, den normalen ELF-Loader und einen relativen Bibliothekspfad. Native SDL 1.2 wird mitgeliefert; X11/XWayland, libX11 und libasound gehören zum Zielsystem. Der Pakethelfer weist unpassende Interpreter, absolute Bibliothekspfade und neuere glibc-Anforderungen zurück. Ein Containerlauf prüft keinen historischen Kernel.

Die lokal vorbereitete Karte enthält rund 1.900 amtliche Gebäude sowie ergänzende OSM-Gebäude und etwa 79.700 angenäherte Landschaftsbäume sowie 580 Gartenbüsche und 110 kleinere Gartenbäume. LoD2 und DOP20 stammen von der Bayerischen Vermessungsverwaltung, CC BY 4.0. Die unabhängige Implementierung des Mapbuilders übernimmt keinen Code oder Grafikassets aus anderen Spielen. Hinweise zur Datenquelle stehen in der [Mapbuilder-Dokumentation](mapbuilder/README.md).

Spielcode, eigene prozedurale Grafikroutinen und Fahrzeugzeichnungen: **MIT**, siehe [LICENSE](LICENSE). Geodaten sind davon ausgenommen. Die Lizenzzuordnung, vollständigen Lizenztexte, Quellenvermerke, Änderungen und die Veröffentlichungsgrenze stehen in [LICENSING.md](LICENSING.md), [NOTICE](NOTICE) und [data/README.md](data/README.md).

Die vorbereitete Kartendatenbank wird unter ODbL 1.0 angeboten. Die bayerischen Geodateninhalte behalten ihre CC-BY-4.0-Lizenz und Quellenvermerke. Das vollständige maschinenlesbare Datenangebot ist die im Spielpaket enthaltene `data/sector-01.dcm.gz`, zusammen mit `data/sources.json`, `data/MAP-LICENSE.txt` und der [Formatbeschreibung](data/FORMAT.md). Die Quellcode-Veröffentlichung enthält keine geografischen Rohdaten; Spielpakete und Kartenpakete werden als Release-Dateien bereitgestellt.

Im Haupt- und Einsatzmenü öffnet **Lizenz** die Quellenangaben und vollständigen Lizenztexte. Dokumente werden mit Links/Rechts gewechselt, mit Bild auf/ab oder den Schaltflächen geblättert. Die Hinweise im Menü begleiten die Karte; im HUD stehen keine dauerhaften Quellenzeilen.

## Quellcode-Veröffentlichung

`scripts/prepare-source-release.py /tmp/frankenforce-source` erzeugt einen neuen, sauberen Quellcode-Ordner anhand einer festen Positivliste. Die lokale Karte, Rohdaten, Screenshots, ausführbaren Dateien und Zugangsdaten werden dabei ausgelassen. Der Zielordner muss leer sein. Die GitHub-CI baut native SDL 1.2 und den Spielcode für Linux, prüft die Plattform-, Geometrie- und OSM-Topologietests und erzeugt einen Windows-Cross-Build ohne Kartendownload; vollständige Spiel-/LAN-Tests laufen lokal mit der importierten Karte.
