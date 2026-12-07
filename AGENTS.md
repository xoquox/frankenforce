# Project direction

The sole visual and gameplay reference is early Delta Force (the CPU-rendered era).
The project and executable are named Frankenforce.

Documentation and comments describe the current behavior and architecture.
Historical explanations belong only in bug-fix explanations or release notes
when they help explain a concrete change. Keep player-facing text focused on
the game and its controls. Use the project name consistently throughout code,
documentation, build scripts and tooling.

Use neutral sector identifiers and descriptive mission locations. Do not include real
settlement names or postal codes in source code, documentation, game text or prepared
asset filenames. Preserve original acquisition inputs and data-provider attribution.

Keep the landscape a CPU heightfield/voxel-space renderer. Buildings may use compact
CPU-rasterized walls and roofs. Sprites suit vegetation and actors. No GPU 3D API.
Prefer a restrained military HUD, natural terrain, clear building silhouettes and a
recognizable first-person firearm over decorative title bars or blocky weapon shapes.

Engineering target: one old CPU core, at most 1 GiB total system RAM, and a potential
Linux 2.6.32-era native build. Target Windows 2000 and Classic Mac OS 9 on
PowerPC as well. Preserve C99, zlib and the native SDL 1.2 API. Keep OS-specific
networking, paths and clocks inside the platform modules. No required OpenMP, C11, recent SDL APIs or architecture-specific CPU flags.
A build using current system libraries is not proof of Linux 2.6 binary compatibility.

Measure optimizations at identical resolution, view and affinity on one CPU core.
Report maximum resident memory separately from allocated map memory. Preserve fine
building outlines rather than making them blocky to improve speed. Keep a low-resource
profile and document what has actually been tested on old libraries or old kernels.

The front end must offer singleplayer, multiplayer, settings, mission and loadout
selection. Esc opens an in-game menu; simulation and network keep running behind it.
Keep menu graphics CPU-only and settings compatible with SDL 1.2.
Report cross-compilation and emulation separately from tests on actual target systems.

The game and its launchers load prepared map assets only. Keep data acquisition
and offline preparation in the standalone mapbuilder development tool. Normal
C builds must not fetch or import geodata. Game packages include the prepared
map and provenance/license files, without Python, raw inputs or the mapbuilder.
