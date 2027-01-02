# OpenLara (johnhsb fork)

**English** | [한국어 (Korean)](README.ko.md)

[![License](https://img.shields.io/badge/License-BSD%202--Clause-orange.svg)](https://opensource.org/licenses/BSD-2-Clause)

A fork of [XProger/OpenLara](https://github.com/XProger/OpenLara), the open-source classic Tomb Raider engine.
Built on top of upstream commit `3b268ca` (2026-07-26) with **659 commits** on `main` (`v2.0beta2`, 123 files changed, ~58,000 insertions / ~5,100 deletions), this fork makes **Tomb Raider II playable from start to ending**, adds **Tomb Raider III (beta)**, brings core gameplay, physics, AI, collision, and trigger rules back in line with the original games, and adds graphical enhancements, quality-of-life features, and automated multi-platform desktop/web builds.

- **Downloads**: [Releases](https://github.com/johnhsb/OpenLara/releases) (Windows x64, Linux x64 / ARM64, macOS Universal, Web). Archives are named `OpenLara-johnhsb-<tag>-<platform>` to keep them apart from upstream OpenLara releases; the executables inside are still `OpenLara`.
- **Play in Browser**: <https://johnhsb.github.io/OpenLara/> (loads your local game files in-browser via IndexedDB)
- **Korean Documentation**: [README.ko.md](README.ko.md)
- **Additional Docs**: [docs/CHANGES.md](docs/CHANGES.md) (detailed change log) · [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) (engine/gameplay technical specs, build, test harness, crash dumps, notes)
- **One source for three games**: Tomb Raider I, II and III are developed and released from `main` since `v2.0beta`. The same executable runs the game whose folder it is placed in.

> Game assets are not included. Legally owned PC data files of Tomb Raider I, II and/or III are required.

---

## Table of Contents

1. [Key Changes vs. Upstream](#key-changes-vs-upstream)
2. [Screenshots](#screenshots)
3. [Tomb Raider III Progress](#tomb-raider-iii-progress)
4. [Running](#running)
5. [Building](#building)
6. [Original Project & References](#original-project--references)

---

## Key Changes vs. Upstream

Compared to upstream `3b268ca`, this fork focuses on full **Tomb Raider II** playability, **Tomb Raider III** support (beta), gameplay true to the originals, modern graphics/QoL features, and automated multi-platform builds:

| Area | Key Changes |
|---|---|
| **Tomb Raider II** | Playable from *The Great Wall* through *Home Sweet Home*: 30+ enemies, Speedboat & Snowmobile, all traps and mechanisms, TR2 weapons & flares, ladders, zipline, bosses (Bartoli / Dragon & dagger pull), secret rewards, and ending |
| **Lara & Physics** | Frame-rate-independent jump trajectory (30/60/120/144+ Hz), preserved ledge/slope take-off height, exact hand-crossing ledge grab, static-mesh climb blocking, 30°/s forward-jump steering, original slope-sliding speed, and original Look/Trigger/Heavy camera behavior |
| **Enemy AI & Collision** | Per-enemy zone tables, zone-wide aggressive pursuit, deterministic path waypoints & post-load path recovery, sector-boundary wall clipping, wall/closed-door occlusion, TR1/TR2 overlap handling, ambush hiding, faction combat, and carried item drops |
| **Triggers & Objects** | Strict `HEAVY`/`ANTITRIGGER`/`COMBAT` rules, one-shot exhaustion, timed-switch return handling, deferred camera targets, portal-tracking darts/discs, re-arming springboards, post-flip falling boulders/bodies, and automatic key-in-keyhole alignment |
| **Graphics & Audio** | Detail-blended HD texture packs, Sobel normal maps, distance fog, TR2 outdoor sky/clouds, dynamic lights across portals, procedural molten lava & shader flames, interactive object highlight, HD Lara face, PC music packs (`TrackNN.ogg`), and per-instance loop sound control |
| **Saves, QoL & Platforms** | 16 save slots (`savegame_01..16.dat`) with level select & play time, `F` FPS / `F11` position overlay (`positions.txt`) / `F12` screenshots, `--pos`/`--give`/`--activate`/`--load`, per-game save folders, Korean subtitles & expanded glyphs, Windows x64 + PDB crash dumps, Linux x64/ARM64 (glibc 2.34 + GLES 2 fallback), macOS Universal, and Web (IndexedDB + `serve.py`) |
| **Tomb Raider III** | In beta — all 20 levels and Lara's Home have their enemies, bosses, traps, puzzles and vehicles (quad bike, kayak, boat, mine cart, underwater propeller), with the moves of TR3 (duck/crawl/sprint, monkey swing), poison, swamps and rapids; the levels from London on are not played through yet |

For the full user-facing change summary and known minor differences, see [docs/CHANGES.md](docs/CHANGES.md). For detailed engine, physics, AI, trigger, shader, lighting, and performance specifications, see [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md#12-finalized-gameplay--engine-specifications-vs-upstream-3b268ca).

---

## Screenshots

| | |
|---|---|
| ![Texture pack and water](docs/screenshots/tr1-cistern-water.jpg) Texture pack & water (TR1) | ![Sky and fog](docs/screenshots/tr1-vilcabamba-sky.jpg) Sky & distance fog (TR1) |
| ![Lost Valley](docs/screenshots/tr1-lost-valley-textures.jpg) Upscaled textures & normal maps (TR1) | ![Waterfall](docs/screenshots/tr1-valley-waterfall.jpg) Waterfall & sky (TR1) |
| ![Water caustics](docs/screenshots/tr1-caustics.jpg) Water caustics (TR1) | ![Midas hand](docs/screenshots/tr1-midas-hand.jpg) Highlighted Midas Hand (TR1) |
| ![Speedboat](docs/screenshots/tr2-venice-speedboat.jpg) Speedboat & wake (TR2) | ![FPS counter](docs/screenshots/tr2-venice-room-fps.jpg) Shadows & FPS counter (TR2) |
| ![Tibetan Foothills cliffs](docs/screenshots/tr2-tibet-cliffs.jpg) Tibetan Foothills cliffs (TR2) | ![Snowmobile](docs/screenshots/tr2-tibet-snowmobile.jpg) Snowmobile (TR2) |
| ![Molten lava](docs/screenshots/tr2-xian-lava.jpg) Flowing lava, bubbles & blobs (TR2 Temple of Xian) | ![Burning Lara](docs/screenshots/tr2-xian-lava-death.jpg) Sub-lava view & shader flames (TR2 Temple of Xian) |
| ![Kayak in the rapids](docs/screenshots/tr3-madubu-rapids-kayak.jpg) Kayak in the rapids (TR3 Madubu Gorge) | ![Mounted gun](docs/screenshots/tr3-crash-site-gun.jpg) Rocket from the mounted gun (TR3 Crash Site) |
| ![Waterfall of Madubu Gorge](docs/screenshots/tr3-madubu-waterfall.jpg) Falling water and its spray (TR3 Madubu Gorge) | ![Monkey swing](docs/screenshots/tr3-crash-site-monkey-swing.jpg) Lara swings along the ceiling (TR3 Crash Site) |
| ![Lud's Gate](docs/screenshots/tr3-luds-gate-stains.jpg) HD textures with surface stains (TR3 Lud's Gate) | ![Temple Ruins](docs/screenshots/tr3-temple-ruins-stains.jpg) HD textures with surface stains (TR3 Temple Ruins) |

---

## Tomb Raider III Progress

Tomb Raider III is part of the releases since `v2.0beta`. It is still a beta: all the levels are there, but not all of them have been played through.

| Feature | State |
|---|---|
| **Rapids** (*Madubu Gorge*) | The current carries the kayak with the strength of the original, and Lara drowns if she falls in. At high water quality the rapids and falls are drawn as one running surface with waves, foam, mist and spray |
| **Waterfalls and spray** | The water falls at the speed of the original, with mist and sound. At high water quality spray rises where a fall ends at a pool, and waves run out from there |
| **Surface stains** | Stains, streaks and fine grain made of noise keep the upscaled HD textures from looking too smooth. Drawn at high filtering, the strength is an option. For TR1 and TR2 too |
| **Weather, sky and lights** | Rain and snow, clouds and sun over the outdoor levels, turning alarm lamps and flickering tubes |
| **Kayak** | Paddling, steering, turning and getting off to either side; the hull stops at walls and slides along them. Traps and long drops take health, and a game saved in the kayak goes on in it |
| **Mounted gun** (*Crash Site*) | Appears once the switch behind the door of the two keys is pulled. Action gets Lara on (with empty hands) and fires rockets, the direction keys aim, Roll gets her off. Only its rockets break the two walls at the exit |
| **Other vehicles** | Quad bike, boat, mine cart and underwater propeller |
| **Levels** | Enemies, bosses, traps and puzzles of all 20 levels and Lara's Home |
| **Moves and hazards** | Duck, crawl, sprint and monkey swing (along the ceiling, with the camera kept back); poison, swamps, cold water and electric floors |
| **Still open** | The levels from London on have not been played through from start to end |

For the details, see the Tomb Raider III section of [docs/CHANGES.md](docs/CHANGES.md).

---

## Running

1. Download the archive for your platform (e.g. `OpenLara-johnhsb-v2.0beta2-windows-x64.zip`) from [Releases](https://github.com/johnhsb/OpenLara/releases), extract it, and place the executable in your PC game folder containing `data/` (TR2, TR3) or `DATA/` (TR1), `audio/` or `music/`, and `fmv/`.
2. Launch the executable, optionally specifying a level and starting parameters:

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

### Command-Line Options

| Option | Description |
|---|---|
| First argument (`-l` on Linux, either in its debug build) | Level file to launch directly |
| `--pos=room,x,y,z,angle` | Starting position and yaw in degrees (Windows; macOS and Linux debug) |
| `--give=item[,item...]` | Add inventory items on start (Windows; macOS and Linux debug). Supports `ALL` (all key/puzzle/quest items needed by the level), `NAME:N` (fill up to `N` / ammo count), item names (`KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, `SHOTGUN`, `M16`, `GRENADE`, `MEDIKIT_BIG`, `FLARES`, etc.), or numeric type IDs |
| `--activate=index[,index...]` | Entity indices to activate 1 second after level start (as `--pos`) |
| `--load` (`-s` on Linux) | Skip logos/intro and load the most recent save directly |
| `-d dir`, `-f` (Linux) | Data directory, fullscreen mode |

`--give` also applies after loading a save from the menu (useful if a save is missing a quest item, e.g., `OpenLara.exe --give=PUZZLE_4` for the Seraph in *Barkhang Monastery*, or `--give=ALL,M16`).

Press **F11** in-game to display Lara's room, coordinates, angle, health, and inventory along with the graphics settings and the GPU time of each part of a frame, and append a reproducible launch command to `<saveDir>/positions.txt`:

```
DATA/EMPRTOMB.TR2 --pos=74,73610,32256,57115,90 --give=SHOTGUN:302,UZIS:1500,MEDIKIT_SMALL:15,KEY_ITEM_2:1,FLARES:33
```

### Save Locations

Saves, settings, `positions.txt`, and `F12` screenshots are stored per game:

* **Windows**: `%APPDATA%\OpenLara\tr1`, `tr2`, `tr3`
* **Linux**: `~/.openlara/tr1`, `tr2`, `tr3`
* **macOS**: `~/Library/Application Support/OpenLara/tr1`, `tr2`, `tr3`

### Linux

Prebuilt Linux bundles (x64 & ARM64) require glibc 2.34+ (Ubuntu 22.04, Debian 12, Raspberry Pi OS 12, Fedora 35 or newer) and SDL2, EGL/GLES, ALSA, and udev. Use the bundled `install-deps.sh` to check or install missing libraries:

```bash
./install-deps.sh           # check and prompt before installing missing packages
./install-deps.sh --check   # check only (0: OK, 1: missing libs, 2: unsupported system)
./install-deps.sh --yes     # install without prompting
```

On older glibc or musl (Alpine) systems, build from source using `src/platform/sdl2/build.sh`.

### Web Version

* **Play Online**: Open <https://johnhsb.github.io/OpenLara/> and click **Open Game Folder** to select your local TR1, TR2 or TR3 folder (or one that holds them). Files stay strictly in browser IndexedDB (never uploaded) and persist across visits (**Forget Game Data** clears them).
* **Local Server**: Extract `OpenLara-johnhsb-<tag>-web.zip` and run (Python 3 required):

```bash
python3 serve.py --tr1 <Tomb Raider 1 folder> --tr2 <Tomb Raider 2 folder> --tr3 <Tomb Raider 3 folder>
```

Then open `http://127.0.0.1:8000/`. One game is enough. Texture packs and videos are not available in the web build. Tomb Raider III is in the web archives since `v2.0beta2`.

### Texture Packs

Place `<LEVEL>_<tile>.png` or `.jpg` files in `texture/` inside your data folder (`texture/LARA_HEAD.png` replaces Lara's face). On Linux (x86-64, ARM64) and WSL, one command builds the whole pack: it dumps the original tiles of every level and upscales them with Real-ESRGAN:

```bash
python3 src/tools/texture_pack.py <game folder>               # build the pack (x4, JPEG)
python3 src/tools/texture_pack.py <game folder> --scale 2     # x2, a quarter of the texture memory
python3 src/tools/texture_pack.py <game folder> --originals   # only write the original tiles to texture/original/
python3 src/tools/texture_pack.py --check                     # check only (0: OK, 1: something is missing, 2: unsupported system)
```

It lists what is missing (the OpenLara build and its libraries, `ffmpeg`, Vulkan, Real-ESRGAN) and asks once before it installs, builds or downloads it (`--yes`: without asking). Started again after a stop, it goes on where it was. Tiles of an older pack are replaced, other pictures in `texture/` are kept.

| System | Real-ESRGAN |
|---|---|
| **WSL (x86-64)** | `realesrgan-ncnn-vulkan.exe`, on the GPU of Windows |
| **Linux x86-64** | `realesrgan-ncnn-vulkan`, on the GPU |
| **Linux ARM64** | the same models in the `ncnn` package of Python (`--upscaler ncnn` elsewhere), on the GPU if there is one, else on the CPU (`--cpu` keeps it off the GPU). On a small board a whole game can take many hours: building the pack on a PC and copying `texture/` is faster |

---

## Building

| Platform | Command / Script |
|---|---|
| **Windows x64** | `src\platform\win\build_msvc.bat` (Visual Studio MSVC) |
| **Linux / WSL** | `src/platform/sdl2/build.sh` (SDL2, GLES 3 with GLES 2 runtime fallback; `build_debug.sh` for the debug build `OpenLara_debug`) |
| **macOS** | `src/platform/osx/build.sh` (`-d` debug, `-u` / `--universal` Apple Silicon + Intel) |
| **Web (WASM)** | `src/platform/web/build.sh` (Emscripten) |

All release archives (Windows x64 + PDB, Linux x64/ARM64, macOS Universal, Web) are built and published automatically by `.github/workflows/release.yml` when a version tag (`v*`) is pushed.

---

## Original Project & References

OpenLara was created by [XProger](https://github.com/XProger):
[WebGL Demo](http://xproger.info/projects/OpenLara/) ·
[Upstream Repository](https://github.com/XProger/OpenLara) ·
[Discord](https://discord.gg/EF8JaQB) ·
[Tomb Raider Forums](http://www.tombraiderforums.com/showthread.php?t=216618)

Original gameplay behavior follows *Tomb Raider I–III Remastered*; select mechanics were cross-checked against [tomb3](https://github.com/Trxyebeep/tomb3) (TR3) and [TRX](https://github.com/LostArtefacts/TRX) for behavioral reference only (no code was ported).
