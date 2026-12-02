# Frankenforce Mapbuilder

Eigenständiges Entwicklungswerkzeug zur Vorbereitung fertiger Kartenpakete.
Das C-Spiel, seine Startskripte und `make` rufen dieses Werkzeug nicht auf.

Daten einmal ausdrücklich herunterladen:

```sh
nix-shell mapbuilder/shell.nix --run 'python3 -m mapbuilder fetch'
```

Anschließend offline kompilieren:

```sh
nix-shell mapbuilder/shell.nix --run 'python3 -m mapbuilder build'
```

`fetch` speichert OSM, DGM1, komprimierte LoD2-CityGML-Kacheln und eine auf
2 m resampelte DOP20-Aufnahme unter `data/cache/`. `build` benötigt vorhandene
Eingaben und führt keine Netzwerkzugriffe aus. Es erzeugt atomar
`data/stettfeld.dcm.gz` und `data/sources.json`. Python, numpy, rasterio und
pyproj werden nur auf dem Entwicklungsrechner benötigt.

LoD2 liefert Gebäudegrundrisse, Nutzungsgruppen und tatsächliche Wand- und
Dachflächen. DOP20 liefert eine reduzierte Dachfarbpalette und grüne Garten-Bodenfarben. OSM ergänzt
Straßen, Landnutzung, zusätzliche Gebäude und Objekttags. Fassadendetails,
Fenster, Türen, Stockwerksaufteilung und Dekoration werden angenähert.
Fensterreihen werden pro Wand vollständig eingepasst. Giebel besitzen höchstens
ein mittiges Fenster; passt der gesamte Rahmen nicht, bleibt die Fläche geschlossen.
Gartenpflanzen und kurze offene Mauern werden deterministisch in freien Bereichen
bei Wohnhäusern platziert, mit Abständen zu Straßen und Gebäuden. Grünflächen
aus DOP20 werden bevorzugt; die Dekoration und Mauerverläufe sind angenähert und
keine amtlichen Grundstücksgrenzen. DGM1 liefert das Gelände; Sockel werden daran angepasst. Sämtliche
Umrechnung und Texturzuordnung geschieht vor dem Spielstart.

Quellen der Bayerischen Vermessungsverwaltung, CC BY 4.0:

- https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=lod2
- https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dgm1
- https://geodaten.bayern.de/opengeodata/OpenDataDetail.html?pn=dop20rgb

OpenStreetMap-Mitwirkende, ODbL 1.0:
https://www.openstreetmap.org/copyright

Die Quellcode-Recherche in
[World of Wachenroth](https://github.com/schinken/world-of-wachenroth) und dessen
[Vorgänger-Importer](https://github.com/schinken/grand-theft-wachenroth/blob/master/tools/osm2map.py)
verweist auf diese öffentlichen Datenangebote. Der Mapbuilder ist eine eigene
Implementierung; er übernimmt keinen Programmcode oder Grafikassets dieser Projekte.

Kartenpakete unterliegen den Datenlizenzen, siehe [LICENSING.md](../LICENSING.md).
Rohdaten und Entwicklungswerkzeuge gehören nicht ins Spielpaket.
