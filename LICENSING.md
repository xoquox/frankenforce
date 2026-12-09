# Frankenforce: Code, Karten und Veröffentlichung

Prüfstand: 7. Dezember 2026. Diese technische Lizenzbewertung beschreibt den
Veröffentlichungsweg des Projekts; sie ist keine verbindliche Rechtsberatung
oder zusätzliche Freigabe der Datenanbieter.

## Lizenzzuordnung

| Bestandteil | Lizenz und Umfang |
|---|---|
| Eigener Spielcode, Mapbuilder, Werkzeuge und Dokumentation | MIT, [LICENSE](LICENSE) |
| Eigene prozedurale Grafik, Fahrzeugflächen, Soldatensprites und MIDI-Kompositionen | MIT |
| Ausgewähltes Logo und KI-generierte Waffenbilder | MIT im Umfang vorhandener Rechte; [Herkunft](assets/art/PROMPTS.md) |
| OSM-Auszüge und vorbereitete zusammengeführte Kartendatenbank | ODbL 1.0; © OpenStreetMap-Mitwirkende |
| DGM1, LoD2 und DOP20 der Bayerischen Vermessungsverwaltung sowie deren bearbeitete Inhalte | CC BY 4.0, mit Quellen- und Änderungsvermerken |
| Schrittgeräusche von Kenney und TinyWorlds | CC0 1.0, bearbeitet; [Audioquellen](assets/audio/README.md) |
| „Soldier Voice Acting“ von kurt | CC BY 3.0, bearbeitet; [Audioquellen](assets/audio/README.md) |
| Lua 4.0.1 | TeCGraf-Lizenz, [vollständiger Text](LICENSES/Lua-4.0.txt) |
| SDL, optional SDL_net, zlib und Systembibliotheken | Jeweilige Bibliothekslizenzen, [THIRD_PARTY.md](THIRD_PARTY.md) |

Die vollständigen Texte liegen unter `LICENSES/`. MIT ersetzt keine Daten-,
Sprachaufnahme- oder Bibliothekslizenz. Die Bayerische Vermessungsverwaltung
verlangt für entsprechend lizenzierte Open Data keine gesonderte Anfrage oder
Nutzungsvereinbarung. Maßgeblich ist die Lizenz des jeweiligen Produkts.
[BVV-Bedingungen](https://www.geodaten.bayern.de/odd/m/3/html/nutzungsbedingungen.html)

## Zusammengeführte Karte und Datenangebot

Die vorbereitete DCMAP015-Datenbank ist `data/sector-01.dcm.gz`. Sie enthält
1.907 aus LoD2 übernommene Gebäude und 29 ergänzende OSM-Gebäude. OSM-Merkmale
beeinflussen Gebäudetypen; Geländeanpassung und Farbzuordnung verwenden die
zusammengeführten Geometrien. Die Datenbank wird deshalb als abgeleitete
Datenbank unter **ODbL 1.0** angeboten, ohne eine Ausnahme für unabhängige
Datensammlungen zu beanspruchen.
[OSMF Collective Database Guideline](https://osmfoundation.org/wiki/Licence/Community_Guidelines/Collective_Database_Guideline_Guideline)

Der Kartenvermerk steht in [data/MAP-LICENSE.txt](data/MAP-LICENSE.txt).
**Die gesamte vorbereitete Datenbank wird maschinenlesbar mitgeliefert**,
gemäß ODbL 4.6(a), statt lediglich einen Algorithmus oder einen Änderungsbestand
anzubieten. gzip komprimiert die Daten und verschlüsselt sie nicht. Die
[Formatbeschreibung](data/FORMAT.md), `data/sources.json` mit SHA-256 und der
offene Leser `src/world.c` machen die enthaltenen Raster und Geometrien
nachvollziehbar. Die kostenlose Downloadstelle ist:
https://github.com/xoquox/frankenforce/releases

Das Datenangebot umfasst die tatsächlich verwendete vollständige abgeleitete
Datenbank. Ein zusätzlicher Download sämtlicher ursprünglicher landesweiter
Anbieterdaten ist dafür nach ODbL 4.6(a) nicht vorgesehen. Die ursprünglichen
lokalen Erwerbsdaten bleiben unverändert erhalten. Fertige Spielpakete enthalten
keinen Mapbuilder, kein Python und keine geografischen Roharchive.

Die BVV-Quellen und deren bearbeitete Inhalte behalten CC BY 4.0. Die ODbL für
die zusammengestellte Datenbank ersetzt weder diese Inhaltsrechte noch ihre
Namensnennungs-, Lizenz- und Änderungshinweise. Die ODbL unterscheidet selbst
zwischen Datenbank- und Inhaltsrechten. Der Spielcode bleibt MIT.
[ODbL 1.0, Präambel, 2.3–2.4 und 4.2–4.8](https://opendatacommons.org/licenses/odbl/1-0/)
[CC BY 4.0, Abschnitte 2–4](https://creativecommons.org/licenses/by/4.0/legalcode.en)

Die projektbezogene Bewertung stützt diesen Veröffentlichungsweg auf das
Einhalten beider Quellenpflichten. Der Lizenzassistent des Interoperable-Europe-
Portals beschreibt CC BY 4.0 als grundsätzlich mit einer ODbL-Lizenz für ein
neues kombiniertes Werk vereinbar; ursprüngliche Komponenten werden dadurch
nicht pauschal umgelizenziert. Diese Einschätzung ist keine Anbieterfreigabe.
[Kompatibilitätseinschätzung](https://interoperable-europe.ec.europa.eu/licence/compatibility-check/CC-BY-4.0/ODbL-1.0)

Die OSMF weist bei Importen von CC-BY-Daten in OSM auf Unterschiede bei
Namensnennung und technischen Schutzmaßnahmen hin. Frankenforce nennt BVV
direkt und liefert die Kartendaten ohne DRM oder zusätzliche geografische
Nutzungsverbote. Die Pflichten aus CC BY bleiben ausdrücklich bestehen; aus
der ODbL-Parallelverteilung wird keine Ausnahme vom CC-BY-Schutz gegen DRM
abgeleitet. Daraus folgt keine allgemeine Freigabe für beliebige
CC-BY/ODbL-Kombinationen oder eine Erlaubnis zum Upload dieser Daten in OSM.
[OSMF zu CC BY 4.0](https://blog.openstreetmap.org/2017/03/17/use-of-cc-by-data/)

## Quellen und Änderungen

[NOTICE](NOTICE) dokumentiert regionale Auswahl, Projektion, Rasterung,
Gebäudeabgleich, Gelände- und Fundamentanpassung, Farbklassifizierung sowie
angenäherte und fiktive Missionsgeometrie. BVV wird so genannt:

> Geobasisdaten: Bayerische Vermessungsverwaltung – www.geodaten.bayern.de
> (Daten verändert), Lizenz: CC BY 4.0.

OSM wird mit © OpenStreetMap contributors, ODbL 1.0 und
https://www.openstreetmap.org/copyright genannt. Die Lizenztexte, Quellen,
Änderungen und das Datenangebot begleiten jedes vollständige Spielpaket.
Die Herkunftsdatei weist die Kartendatenbank getrennt vom MIT-Code aus.

## Anzeige im Spiel

Haupt- und Einsatzmenü nennen OSM und BVV. Der Menüpunkt **Lizenz** zeigt
Quellen, Änderungen, das Datenangebot und die vollständigen mitgelieferten
Lizenztexte ohne Internetzugriff. Links/Rechts wechselt das Dokument,
Bild auf/ab blättert; Pos1/Ende erreicht Anfang und Ende. Die Simulation und
LAN-Verbindung laufen hinter dem Einsatzmenü weiter.

Ein dauerhafter Quellenhinweis im HUD ist nicht erforderlich. Die OSMF nennt
für Spiele ausdrücklich Startbildschirm, Menü oder Credits als geeignete Orte;
Hinweise müssen lesbar und weiterführende Informationen zugänglich sein.
BVV verlangt eine dem Medium angemessene Namensnennung und den Lizenzlink.
[OSMF Attribution Guidelines, Spiele](https://osmfoundation.org/wiki/Licence/Attribution_Guidelines#Computer_games_and_simulations)
[CC BY 4.0, 3(a)](https://creativecommons.org/licenses/by/4.0/legalcode.en)


## Auslieferung

Spielpakete enthalten Programm, vorbereitete Karte, Logo, Grafik, Audio,
`NOTICE`, `LICENSING.md`, `THIRD_PARTY.md`, `LICENSES/`, Kartenlizenz,
Formatbeschreibung und Herkunftsdatei. Windows-Pakete enthalten SDL.dll und
das zugehörige unveränderte Quellarchiv. Linux-Pakete enthalten die austauschbare
native SDL-Bibliothek, das Originalarchiv und den Xlib-Kompatibilitätspatch. Der Quellcode-Export enthält Code,
Werkzeuge und Hinweise; die große vorbereitete Karte wird als
Release-Datei bereitgestellt.

Die Lizenzbewertung zertifiziert keine alten Zielsysteme. Plattformgrenzen
und tatsächlich durchgeführte Tests stehen in [PLATFORMS.md](PLATFORMS.md).

BVV-Produktquellen:
[DGM1](https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dgm1),
[LoD2](https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=lod2),
[DOP20](https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dop20rgb).

Die Missionsskripte und der Editor gehören zum MIT-lizenzierten Projektcode.
Die eingebettete Lua-4.0.1-Laufzeit von TeCGraf/PUC-Rio verwendet die
Bedingungen in `LICENSES/Lua-4.0.txt`. Der Quellcode mit gekennzeichneten
Änderungen liegt in `vendor/lua/`; die Lizenz ist im Spielmenü lesbar.
