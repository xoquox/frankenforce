# Frankenforce: Code, Karten und Veröffentlichung

Prüfstand: 2. Dezember 2026. Geprüft wurden die Lizenztexte, die offiziellen
Erläuterungen und der aktuelle Mapbuilder samt lokalen Spielpaketen.
Die Einordnung unseres konkreten Datenflusses ist eine technische und
lizenzbezogene Bewertung, keine verbindliche Rechtsberatung oder Anbieterfreigabe.

## Ergebnis

Die Datenanbieter erlauben grundsätzlich die Weitergabe in Spielen. Eine
zusätzliche Nutzungsvereinbarung mit der Bayerischen Vermessungsverwaltung
ist für deren entsprechend lizenzierte Open Data nicht erforderlich.
[BVV-Nutzungsbedingungen](https://www.geodaten.bayern.de/odd/m/3/html/nutzungsbedingungen.html)

Für die **unveränderte DCMAP012-Mischkarte ist die öffentliche Weitergabe noch
nicht abschließend geklärt**. Die Prüfung belegt konkrete Zusammenführungen
von OSM- und BVV-Gebäuden. Die unten beschriebene Ausnahme für unabhängige
Datensammlungen lässt sich dafür nicht pauschal beanspruchen. Das ist keine
Feststellung, dass jede Kombination von ODbL und CC BY 4.0 unzulässig wäre.
Eine kommerzielle Nutzung wird von keiner der beiden Quellen grundsätzlich
verboten; Namensnennung und weitere Lizenzpflichten bleiben bestehen.

## Lizenzzuordnung

| Bestandteil | Lizenz und Umfang |
|---|---|
| Eigener Spielcode, Mapbuilder, Werkzeuge, Tests und eigene Dokumentation | MIT, [LICENSE](LICENSE) |
| Eigene prozedurale Grafik | MIT als Teil des Codes |
| OSM-Auszüge und daraus abgeleitete Datenbestände | ODbL 1.0; © OpenStreetMap-Mitwirkende |
| DGM1, LoD2 und DOP20 der Bayerischen Vermessungsverwaltung | CC BY 4.0; jeweils bearbeitet |
| Zusammengeführte DCMAP012-Karte | Enthält beide Datenquellen; keine pauschale MIT-Lizenz und keine abschließend bestätigte Gesamt-Lizenzierung |
| Eigene Fahrzeugflächen, prozedurale Soldatensprites und KI-generierte Waffenbilder | MIT im Umfang vorhandener Rechte; [Herkunft und Prompts](assets/art/PROMPTS.md) |
| Eigene MIDI-Titelkomposition und synthetisierte WAV-Geräusche | MIT; [Quellen und Wiedergabe](assets/audio/README.md) |
| Schritte auf verschiedenen Untergründen von Kenney und TinyWorlds | CC0 1.0, bearbeitet; [Quellen und Änderungen](assets/audio/README.md), Lizenztext `LICENSES/CC0-1.0.txt` |
| Menschliche Soldatenstimmen von kurt, „Soldier Voice Acting“ | CC BY 3.0, bearbeitet; [Quelle und Änderungen](assets/audio/README.md), Lizenztext `LICENSES/CC-BY-3.0.txt` |
| SDL, SDL_net, zlib und Laufzeitbibliotheken | Eigene Lizenzen, [THIRD_PARTY.md](THIRD_PARTY.md) |

Die Lizenztexte liegen unter `LICENSES/`. Bibliotheks- und Datenrechte werden
durch MIT nicht ersetzt. Windows-Spielpakete enthalten SDL.dll und das
zugehörige originale SDL-Quellarchiv. Das öffentliche Quellcode-Repository
enthält weder diese Binärpakete noch die vorbereitete Karte oder Rohdaten.

## Tatsächlich geprüfte Datenmischungen

Geprüfter Kartenstand: `data/sources.json`, Format DCMAP012, SHA-256
`4e1166d3f6acee650ef768525ab631d208679021524e4c54de8809213b36d8dd`.
Er enthält 1.907 aus LoD2 übernommene Gebäude und 29 ergänzende OSM-Gebäude.

| Verarbeitung | Stelle im Mapbuilder | Befund |
|---|---|---|
| Gebäudebestände verbinden und Überschneidungen auslassen | [compiler.py](mapbuilder/compiler.py#L122) | LoD2 und OSM liefern dieselbe Objektart innerhalb desselben Kartenausschnitts. |
| Nutzungs-/Adressmerkmale auf LoD2-Gebäude übertragen | [compiler.py](mapbuilder/compiler.py#L130) | OSM beeinflusst Fassadenprofile amtlicher Gebäude. |
| Gebäudesockel und Gelände aneinander anpassen | [compiler.py](mapbuilder/compiler.py#L183) | DGM-Höhen werden anhand der gemischten Gebäudegrundrisse verändert; Gebäudeflächen werden vertikal verschoben. |
| Dach- und Gartenbodenfarben bestimmen | [compiler.py](mapbuilder/compiler.py#L219) | DOP20 wird anhand der Gebäudegrundrisse sowie der OSM-Wohngebietsmaske ausgewertet. |
| Straßenflächen und Dekoration auf Gelände setzen | [compiler.py](mapbuilder/compiler.py#L253) | OSM-Geometrien erhalten vorberechnete Höhen aus dem DGM. |
| Waldsprites auswählen | [compiler.py](mapbuilder/compiler.py#L316) | OSM-Flächen, gemischte Gebäude und Ausschlussmasken beeinflussen Wald- und Gartenpflanzen. |

Der OSMF-Leitfaden nennt das Ergänzen eines fremden Bestands durch OSM-Objekte
mit Dublettenabgleich ausdrücklich als einen Fall außerhalb seiner beschriebenen
Collective-Database-Ausnahme. Referenzen können unter bestimmten Bedingungen
zulässig sein; allein das Ergänzen einer durchgehend fremden Eigenschaft wie
Höhe beweist noch keine Share-Alike-Pflicht für den gesamten Fremdbestand.
Unsere sichere Schlussfolgerung ist deshalb enger: **Für den gemischten
Gebäudebestand ist Unabhängigkeit nicht durch diesen Leitfaden belegt.**
[OSMF Collective Database Guideline](https://osmfoundation.org/wiki/Licence/Community_Guidelines/Collective_Database_Guideline_Guideline)

Die komprimierte Laufzeitdatei enthält weiterhin auslesbare Rasterzellen,
Grundrisse und Dreiecksflächen. Wir behandeln sie für die Veröffentlichung
vorsorglich als geografischen Datenbestand. Vorberechnung oder gzip-Kompression
machen daraus nicht automatisch ein reines Kartenbild. Ein gerendertes Bild
ist davon zu unterscheiden; auch bei einem solchen Ergebnis können Pflichten
für eine zugrunde liegende abgeleitete Datenbank bestehen.
[OSMF Produced Work Guideline](https://osmfoundation.org/wiki/Licence/Community_Guidelines/Produced_Work_-_Guideline)

## Pflichten für eine Veröffentlichung

BVV-Inhalte benötigen Rechteinhaber, Lizenzlink, Quellenhinweise und einen
Änderungsvermerk. Maßgeblich sind CC BY 4.0, insbesondere Abschnitte 2 bis 4.
Der Vermerk lautet im Projekt:

> Geobasisdaten: Bayerische Vermessungsverwaltung – www.geodaten.bayern.de
> (Daten verändert), Lizenz: CC BY 4.0.

[CC BY 4.0 Lizenztext](https://creativecommons.org/licenses/by/4.0/legalcode.en)

ODbL verlangt bei öffentlicher Nutzung abgeleiteter Datenbanken Share-Alike
und ein Angebot der abgeleiteten Datenbank oder der vollständigen Änderungen
in maschinenlesbarer Form; Internetbereitstellung muss kostenlos sein.
Der Spielcode wird durch die bloße Datennutzung nicht automatisch ODbL.
Dateien und Änderungen müssen eindeutig den jeweiligen Rechten zugeordnet sein.
[ODbL 1.0, insbesondere 4.4–4.7](https://opendatacommons.org/licenses/odbl/1-0/)

Die OSMF-Diskussion zu CC BY 4.0 betrifft die Übernahme solcher Daten **in OSM**
und erklärt Namensnennungs- und DRM-Unterschiede. Sie ist weder eine Freigabe
unserer Mischdatenbank noch ein generelles Verbot, unabhängige CC-BY- und
OSM-Bestände in derselben Anwendung zu verwenden.
[OSMF zu CC BY 4.0](https://blog.openstreetmap.org/2017/03/17/use-of-cc-by-data/)

## Konkreter Veröffentlichungsweg

Die Empfehlung ist eine nachweisbar unabhängige Aufbereitung:

1. Gebäudegeometrien und zugehörige Gebäudemerkmale im gesamten Ausschnitt
   ausschließlich aus BVV bzw. eigenen unabhängigen Ergänzungen erzeugen;
   OSM-Gebäude nicht zum Auffüllen oder zur selektiven Klassifizierung verwenden.
2. OSM-Straßen, Landnutzung und OSM-Objekte als eigenen abgeleiteten Datenbestand
   erhalten. BVV-Gelände und BVV-Gebäude unabhängig davon vorbereiten.
3. Wechselwirkungen wie Sockelabflachung, Höhenprojektion, Ausschlussmasken und
   Farbzuordnung einzeln prüfen und so aufteilen, dass die vorbereiteten
   Datenbestände keine gemischten Objektbestände oder gegenseitigen Bearbeitungen
   enthalten. Eine bloße Aufteilung der heutigen Datei in zwei ZIPs reicht nicht.
4. Quellen, Änderungen und Lizenzen pro Datenbestand ausweisen und den
   ODbL-Anteil zusammen mit den Spielpaketen maschinenlesbar anbieten.

Diese vorgeschlagene Trennung ist noch **nicht implementiert**. Alternativ
müsste die Weiterlizenzierung der bestehenden Mischdatenbank konkret geklärt
werden, etwa anhand einer sachkundigen rechtlichen Prüfung oder einer passenden
zusätzlichen Erlaubnis. Es wurde niemand angeschrieben und keine solche
Erlaubnis erteilt. Ein Wechsel der Code-Lizenz von MIT auf GPL löst diese Frage
nicht.

Unabhängige Bestände dürfen im selben Spielpaket liegen; eine physische Trennung
ist laut OSMF nicht zwingend. Für Frankenforce wäre sie zur Nachvollziehbarkeit
sinnvoll. Der Spieler benötigt dafür weiterhin weder Importer noch Downloads.
Die Entscheidung über Dateien, Speicherformat und C-Renderer kann die
dokumentierte Unabhängigkeit nicht ersetzen.

## Paketprüfung und Quellenvermerke

Beide lokalen ZIPs enthalten die geprüfte Karte, `data/sources.json`, `NOTICE`,
die Datenlizenztexte und diese Dokumentation. Startbildschirm und HUD nennen
OSM und BVV; die Hilfeseite nennt weiterführende Adressen. Das erfüllt Teile
der Nachweispflichten, bestätigt aber nicht die Gesamt-Lizenzierung der Mischkarte.
Die OSMF nennt für Spiele ausdrücklich Hinweise bei Datenverwendung, etwa im
Startbildschirm, Spiel oder Abspann.
[OSMF Attribution Guidelines](https://osmfoundation.org/wiki/Licence/Attribution_Guidelines#Computer_games_and_simulations)

Öffentlich veröffentlicht wird derzeit der MIT-Quellcode mit dem separaten
Mapbuilder und Quellenhinweisen. Lokale Spielpakete sind vorbereitete
Entwicklungsstände; die Prüfung gibt sie nicht automatisch für einen öffentlichen
Download frei. Nutzbarkeit des Linux-Binarys und Tests auf alten Betriebssystemen
sind eigenständige technische Fragen, siehe [PLATFORMS.md](PLATFORMS.md).

Weitere Primärquellen zu den verwendeten BVV-Produkten:

- [DGM1](https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dgm1)
- [LoD2](https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=lod2)
- [DOP20](https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dop20rgb)

Eigene KI-generierte Waffenbilder sind von den Geodaten getrennt. Ihre Herkunft, angebotene MIT-Lizenzierung im Umfang vorhandener Rechte und die verwendeten Prompts stehen unter [assets/art/PROMPTS.md](assets/art/PROMPTS.md).
