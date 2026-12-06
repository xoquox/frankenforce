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

## Prepared artwork

Own weapon artwork and the articulated soldier generator are documented in
[assets/art/PROMPTS.md](../assets/art/PROMPTS.md). Prepare the runtime atlas offline:

```sh
nix-shell mapbuilder/shell.nix --run 'python3 -m mapbuilder.visuals'
```

Pillow and numpy are development dependencies. The tool writes `assets/visuals.ffz`:
eight 384×384 illustrated weapon views and 60 poses in eight directions for the
100×112 soldier sprites and wider 128×112 death poses. It also prepares sixteen
directional heads, sixteen portraits and eight-frame previews for every weapon/kit
combination. FFART007 uses one shared indexed palette for these sprites; the
eight first-person weapon images retain RGBA pixels. Standing, kneeling and prone poses use the articulated soldier model; swimming has horizontal arm strokes. First-person swimming renders no hands or weapon.
The eight-frame walk cycles have consistent body scale and foot placement;
raising, aiming, firing, hit reactions and falling move the figure and rifle.
The eight falling poses additionally supply compact fixed CPU surfaces, with
1,100 triangles per pose, prepared from the same model at reduced detail. Their
position and yaw are map-relative, independent of the viewing camera. Living actors use finished sprite images at runtime. Falling bodies use the
prepared fixed surface poses, rasterized on the CPU without skeletal animation. GIFs and a pose sheet under `assets/art/` show
prepared animation examples. Normal C builds and game launchers do not run this tool.

`parking.py` prepares sparse parked vehicles near houses and residential/service
roads, excludes road cells, buildings, water, woodland, garden plants and steep
ground. `vehicles.py` supplies fixed world-space coloured surfaces and solid
oriented footprints in DCMAP015. The game rasterizes these compact surfaces on
the CPU with the building renderer. Vehicles are inferred decoration, not a survey
of actual traffic. Their body orientation is fixed in the map.

To rebake only vehicle surfaces from existing prepared parking records, without
raw geodata or GIS libraries:

```sh
python3 -m mapbuilder.vehicles
```

This explicit development command updates the prepared map and provenance hash.
Neither the game nor the C build calls it.

## Prepared audio

`python3 -m mapbuilder.audio` prepares the original sound effects and the title
MIDI file under `assets/audio/`, with the Python standard library only. This is
an explicit development command. Game launchers and C builds only load the
prepared files. [Audio sources and output options](../assets/audio/README.md).

`python3 -m mapbuilder.voices fetch` explicitly downloads the pinned CC BY 3.0
human speech sources into the development cache. `python3 -m mapbuilder.voices build`
uses FFmpeg to prepare eight short mono WAV excerpts and `voices.json` provenance.
FFmpeg and raw Ogg recordings are development inputs only. Normal C builds and
launchers do not run either command. Credits and changes are in
[assets/audio/README.md](../assets/audio/README.md).

`mapbuilder/gait.py` defines foot placement: during ground contact a boot moves
backward relative to the advancing body, and the forward swing is raised.
`python3 -m mapbuilder.footsteps fetch` explicitly acquires the pinned Kenney and
TinyWorlds CC0 sound archives. `python3 -m mapbuilder.footsteps build` uses FFmpeg
to prepare fifteen surface clips and their provenance. Game builds and launchers
only load the prepared WAV files.

`bridges.py` prepares the mapped A70 bridge carriageways inside the play circle
and the Bahnhofstraße extension across the A70 from OSM way 31395371. The deck interpolates the terrain heights at the two approaches;
underside, parapets and piers are closed CPU surfaces in profile 12. Dimensions
are approximate. Vegetation is excluded from the deck corridor. The heightfield
remains the lower road; actor support and collision respect the separate deck.
`gardens.boundary_walls` prepares connected inferred boundaries with street-facing
access openings and clearance from roads/buildings. They are not cadastral data.

The shared sprite projection uses the same horizontal handedness as the game
camera. Swim bodies are prepared in eight phases;
no image acquisition or modelling tool runs during gameplay. Water animation is
a world-space procedural colour pattern in the CPU heightfield renderer. Ufer
proximity is queried from the prepared 2 m water mask, without another raster.

DCMAP015 appends the moving ferry building index and seven floats: start x/z,
end x/z, deck height, width and length. Its immutable spatial index covers the
entire route; only the deck points and faces move. The ferry site is selected
offline along the Main with short access to mapped paths on both banks.
The ferry and its landing structures are fictional mission geometry.
`bridges.py` prepares all mapped A70 bridge carriageways inside the play circle,
the Bahnhofstrasse crossing, and blended lower-road corridors at mapped crossings.
Short decks include approach sections; construction dimensions are approximate.

Road surfaces cover the prepared bounds. Road-local UVs and chainage preserve
lane-marking alignment; semantic flags select country-road and motorway paint.
`railway.py` prepares each mapped track's 1.435 m gauge, sleepers and ballast.
Mapped railway bridges and railway spans above mapped path tunnels use separate
closed deck geometry. `interiors.py` prepares selected inferred single-room
shelters with 1.44 m physical door openings, two-sided walls, floors and ceilings.
`ferry.py` prepares planked deck, painted hull, railing posts, bollards and drive
cabinet as compact moving CPU faces. Game builds load these finished surfaces.

Woodland interiors use `mapbuilder/forest.py`: connected forest patches of at least
40,000 m² receive 20–29 m trees at least 24 m from their boundaries and holes.
Edges and small patches retain low trees. Mature variants 16–18 share the compact tree records.
`python3 -m mapbuilder.forest` prepares this classification from an existing map without acquisition.
`PYTHONPATH=. python3 tests/forest_test.py` checks the offline rule in this GIS environment.
Weapon art preparation: `python3 -m mapbuilder.arsenal` renders the five equipment models and replaces their RGBA views in the prepared atlas. All soldier poses, heads, portraits and loadout previews are preserved. `python3 -m mapbuilder.visuals` prepares a full atlas from the source artwork and articulated models.
