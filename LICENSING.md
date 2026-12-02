# Frankenforce: Code, Daten und Veröffentlichungen

Stand der Quellenprüfung: 2. Dezember 2026.

## Lizenzzuordnung

| Bestandteil | Lizenz / Status |
|---|---|
| `src/`, `tools/`, `mapbuilder/`, `scripts/`, `tests/`, Build-Dateien und eigene Dokumentation | MIT, siehe `LICENSE` |
| Eigene prozedurale Sprite-, Waffen- und Menügrafik-Routinen | MIT als Teil des Codes |
| Lokal heruntergeladene OpenStreetMap-Daten und ausschließlich daraus abgeleitete Datenbanken | ODbL 1.0; © OpenStreetMap-Mitwirkende |
| Lokal heruntergeladene DGM1-, LoD2- und DOP20-Daten der Bayerischen Vermessungsverwaltung | CC BY 4.0; Bayerische Vermessungsverwaltung – www.geodaten.bayern.de |
| Lokal erzeugte `data/stettfeld.dcm.gz` und Kartenbilder | Enthalten Inhalte beider Quellen; keine pauschale MIT-Lizenz, kein Bestandteil der öffentlichen Quellcode-Veröffentlichung |
| SDL 1.2, SDL_net 1.2.7, zlib und weitere System-/Import-Bibliotheken | Eigene Lizenzen, siehe `THIRD_PARTY.md`; werden nicht mitgeliefert |

Die vollständigen Datenlizenztexte stehen in `LICENSES/ODbL-1.0.txt` und
`LICENSES/CC-BY-4.0.txt`. Die MIT-Lizenz des Programms ersetzt keine Rechte an
Geodaten oder Bibliotheken. Für Datenquellen wird keine Unterstützung oder
Empfehlung dieses Spiels durch die jeweiligen Anbieter behauptet.

## OSM

Quelle: https://www.openstreetmap.org/copyright
Lizenz: https://opendatacommons.org/licenses/odbl/1-0/

Bearbeitung: regionaler Ausschnitt um Stettfeld, Auswahl und Zusammenfügen von
Ways/Relationen, Projektion, Rasterisierung von Straßen und Landnutzung,
Gebäudegrundrisse und daraus konstruierte Wand-/Dachgeometrie, aus Waldflächen
abgeleitete Vegetationsverteilung. Baumpositionen sind nicht einzeln vermessen.

Bei Weitergabe von OSM-Daten müssen Herkunft und ODbL erkennbar bleiben. Bei
öffentlicher Nutzung abgeleiteter Datenbanken sind insbesondere die
Share-Alike- und Bereitstellungspflichten in Abschnitten 4.4 und 4.6 der ODbL zu
beachten. Das bloße Verwenden von OSM durch ein Programm macht den Quellcode
nicht zu ODbL-Daten. Für Kartenbilder und öffentliche Spielangebote sind die
jeweils einschlägigen Anforderungen gesondert zu beachten.

## DGM1, LoD2 und DOP20 Bayern

Datenangebot: https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dgm1
Nutzungsbedingungen: https://www.geodaten.bayern.de/odd/m/3/html/nutzungsbedingungen.html
Hinweise: https://www.geodaten.bayern.de/odd/m/3/html/faq.html
Lizenz: https://creativecommons.org/licenses/by/4.0/

Quellenvermerk für bearbeitete Daten:

Geobasisdaten: Bayerische Vermessungsverwaltung – www.geodaten.bayern.de
(Daten verändert), Lizenz: CC BY 4.0.

Bearbeitung: Zuschnitt, Projektion auf EPSG:25832, Resampling der 1-m-Höhen auf
2 m, Quantisierung und Geländeschattierung. Der aktuelle Import verändert
zusätzlich das Gelände innerhalb von OSM-Hausgrundrissen auf eine gemeinsame
Sockelhöhe. LoD2-Wand- und Dachflächen werden trianguliert und ihre Sockel auf das DGM
angepasst. Dachfarbpaletten werden aus einem resampelten DOP20-Bild abgeleitet. Das Ergebnis ist daher keine unveränderte Kopie der Ausgangsdaten.

## Veröffentlichungsgrenze dieses Repositorys

Dieses Repository veröffentlicht den eigenen MIT-Quellcode mit dem separaten Mapbuilder,
Quellenhinweisen und Messberichten. Es veröffentlicht keine geografischen
Rohdaten, fertigen Mischkarten oder daraus erzeugten Screenshots.

ODbL und CC BY 4.0 sind unterschiedliche Datenlizenzen. Insbesondere weist die
OSMF auf Bedingungen hin, die bei der Übernahme von CC-BY-4.0-Daten in eine
ODbL-Datenbank eine zusätzliche Freigabe erfordern können. Die OSMF beschreibt
außerdem Kombinationen unabhängiger Datenbestände als „Collective Database“.
Das ist keine pauschale Freigabe für jede Form der Verschmelzung.

Der derzeitige Import setzt DGM-Höhen und OSM-Geometrien zueinander in Beziehung
und verändert Höhen an Gebäuden. Für das fertige Paket wird weder eine
geklärte Einordnung als unabhängige Datensammlung noch eine pauschale
ODbL-Kompatibilität sämtlicher CC-BY-Inhalte behauptet. Das öffentliche
Quellcode-Paket vermeidet diese ungeklärte Datenweitergabe.

Für ein öffentliches Kartenpaket ist die Datentrennung bzw. die konkrete
Lizenzierung der verknüpften Daten zu klären und gegebenenfalls eine Freigabe des
Rechteinhabers einzuholen. Eine GPL-Lizenz statt MIT für den Spielcode würde diese
Datenfrage nicht lösen. Auch ein lokal erzeugtes Paket erhält durch den Import
keine zusätzlichen Weitergaberechte. Reine private Nutzung und öffentliche
Nutzung/Weitergabe sind dabei zu unterscheiden.

Geprüfte Primärquellen:

- https://osmfoundation.org/wiki/Licence/Community_Guidelines/Collective_Database_Guideline_Guideline
- https://blog.openstreetmap.org/2017/03/17/use-of-cc-by-data/
- https://opendatacommons.org/licenses/odbl/1-0/
- https://creativecommons.org/licenses/by/4.0/legalcode.en

## Eigene Inhalte und Projektname

Frankenforce verwendet eigene prozedurale Sprite-, Waffen- und Menügrafik-Routinen.
Der Projektname ist Frankenforce. Eine gesonderte Markenrecherche ist nicht
Bestandteil dieser Quellcode-Lizenzierung.

Lokale Spielpakete werden aus vorbereiteten Daten mit `scripts/package-game.py`
gebaut und enthalten Karten, Herkunftsnachweise und Lizenztexte. Ihr Aufbau
ist vom Quellcode-Export getrennt. Dies ist keine automatische Freigabe zur
öffentlichen Weitergabe der verknüpften Karte; die oben beschriebene
Veröffentlichungsgrenze gilt weiterhin.
