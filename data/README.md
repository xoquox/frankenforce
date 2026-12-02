# Lokale Karten und öffentliche Metadaten

Im öffentlichen Quellcode-Repository liegen hier nur diese Beschreibung und
Messberichte. Die folgenden Dateien entstehen lokal und sind von Git und dem
Quellcode-Export ausgeschlossen:

- `cache/`: DGM1-GeoTIFFs, OSM-XML und normalisierte OSM-Daten.
- `stettfeld.dcm.gz`: daraus erzeugtes, zusammengeführtes Laufzeitformat.
- `sources.json`: beim Import erzeugte Herkunfts-/SHA-256-Dokumentation.
- `*.png`: lokal erzeugte Karten- und Spielaufnahmen.

Einmalig auf dem Importrechner:

```sh
nix-shell --run 'make map'
```

Ohne Nix: Python 3 mit numpy, rasterio und pyproj installieren, dann
`python3 tools/import_map.py` ausführen. Rohdaten werden direkt von den
angegebenen Datenanbietern geladen; vorhandene Cache-Dateien werden wiederbenutzt.
Der Import benötigt mehr Ressourcen als das fertige C-Spiel. Nach dem Import
spielt das Programm offline. Für LAN benötigen alle Teilnehmer dieselbe Karte;
die Lizenzpflichten einer Weitergabe bleiben dabei gesondert zu beachten.

© OpenStreetMap-Mitwirkende, ODbL 1.0:
https://www.openstreetmap.org/copyright
https://opendatacommons.org/licenses/odbl/1-0/

Geobasisdaten: Bayerische Vermessungsverwaltung – www.geodaten.bayern.de
(Daten verändert), Lizenz: CC BY 4.0:
https://creativecommons.org/licenses/by/4.0/

[NOTICE](../NOTICE) beschreibt die Änderungen. [LICENSING.md](../LICENSING.md)
erläutert, weshalb die verknüpfte Karte zunächst nicht Teil der öffentlichen
Quellcode-Veröffentlichung ist. Messberichte sind eigene Dokumentation; sie
enthalten keine vollständigen geografischen Eingabedatensätze.
