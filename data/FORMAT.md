# DCMAP015

The complete prepared geographic database is `sector-01.dcm.gz`. Decompress
with any gzip implementation. All multibyte values use little-endian order.
Integers are unsigned unless noted. Floats are IEEE 754. Nothing is encrypted.
The reference reader is `map_load` in [src/world.c](../src/world.c).

| Sequence | Encoding |
|---|---|
| Magic | 8 bytes, `DCMAP015` |
| Raster width N | uint32, 2048 |
| Cell size, west easting, north northing, centre latitude, centre longitude, spawn x, spawn z | Seven float64; metres except WGS84 latitude/longitude |
| Tree count T | uint32 |
| Ground | N × N uint16 centimetre heights, row-major |
| Colour | N × N uint16 RGB565, row-major |
| Land kind | N × N uint8; land-cover values used in `src/render.c` |
| Trees | T records: float32 x, z, size; uint32 variant |
| Building count B | uint32 |
| Each building header | Seven float32: base, eaves, rise, ux, uz, middle, half; four uint32: colour, variant, point count P, face count F |
| Each building footprint | P records, two float32: x, z |
| Each building face | uint32 material; three vertices, each five float32: x, y, z, u, v; 64 bytes total |
| Ferry | uint32 building index; seven float32: start x/z, end x/z, deck height, width, length |

The horizontal local origin is the north-west raster corner; x increases east
and z south. Grid-cell centres are `(column + 0.5, row + 0.5) * cell`.
Projected easting is `west + x`; projected northing is `north - z`, EPSG:25832.
Elevations use the supplied DGM height reference. Building and tree variants,
materials and procedural appearance are decoded in `src/game.h`, `src/world.c`
and `src/render.c`; the stored geometry remains accessible independently of
the renderer. There are no trailing sections after the ferry record.

The SHA-256 in `sources.json` covers the compressed file. `MAP-LICENSE.txt`
and the package-level `NOTICE` identify the rights and modifications.
