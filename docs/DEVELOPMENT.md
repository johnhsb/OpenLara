# Development Guide

**English** | [한국어 (Korean)](DEVELOPMENT.ko.md)

Reference notes for developing, testing, and verifying this OpenLara fork (TR1 & TR2 on `main`, TR3 in progress on `tr3`): builds and releases, launch options, test coordinates, test harness, crash analysis, and lessons learned. For the user-facing change summary, see [CHANGES.md](CHANGES.md).

| Section | Contents |
|---|---|
| 1 | Working Principles |
| 2 | Building & Releases |
| 3 | CLI Options & Environment Variables |
| 4 | Verified Test Locations |
| 5 | Automated Test Harness |
| 6 | Crash Analysis |
| 7 | Web Build Verification |
| 8 | Lessons Learned & Pitfalls |
| 9 | Debugging & Testing Procedures |
| 10 | Per-Object Completion Checklist |
| 11 | Items Not Yet Verified in Play |
| Appendix | Hunk-Level Staging Script |

---

## 1. Working Principles

- **Branches**: `main` is for TR1 & TR2 bug fixes and releases. TR3-only new features are developed on the `tr3` branch. Shared bugs discovered during TR3 work are committed to `main` first and then merged into `tr3`. Merging is strictly one-way (`main` → `tr3`).
- **Original behavior is the reference**: [tomb3](https://github.com/Trxyebeep/tomb3) (for TR3) and [TRX](https://github.com/LostArtefacts/TRX) (GPLv3, for TR1/TR2) are consulted only to verify original behavior — code is never copied. Commit messages note "as in the original" and cite original function names (`Object_Collision`, `ItemPushLara`, `GetHeight`, `CobraControl`, etc.) as rationale.
- **Version gating**: When TR1 and TR2 rules differ, gate by version (`level->version & TR::VER_TR1`). Never leak TR2-specific behavior into TR1 (e.g., ambush hiding is TR2+ only).
- **Header separation**: Shared code belongs in `enemy.h`/`objects.h`; game-specific code belongs in `enemy_tr1.h`/`objects_tr1.h`, `enemy_tr2.h`/`objects_tr2.h`, and `enemy_tr3.h`/`objects_tr3.h`.
- **Logical commits**: One commit describes one behavioral change and its cause. Commit messages are written in English.
- **Confirm root cause first**: Establish the cause via logs or numeric probes before editing, and compare on/off runs under identical conditions (Section 9).

---

## 2. Building & Releases

Source typically lives in WSL, while interactive playtesting uses the native Windows executable.

| Target | Command / Method | Outputs |
|---|---|---|
| Windows x64 | Copy `src` to a Windows temp directory (e.g. `%TEMP%\olbuild`), then run `src\platform\win\build_msvc.bat` (Visual Studio Community 18, or latest via `vswhere`) | `OpenLara.exe`, `OpenLara.pdb` |
| Linux / WSL | `src/platform/sdl2/build.sh` (SDL2, GLES 3 with GLES 2 fallback) | `src/platform/sdl2/OpenLara` |
| Web | `src/platform/web/build.sh [TR1 dir] [TR2 dir]` (Emscripten) | `src/platform/web/out/` |
| macOS | `src/platform/osx/build.sh` (`-d` debug, `-u` / `--universal` Apple Silicon + Intel) | `OpenLara.app` |

Running the Windows build from WSL:

```bash
rm -rf "$WINTMP/olbuild/src" && tar cf - src | tar xf - -C "$WINTMP/olbuild"     # WINTMP=/mnt/c/Users/<user>/AppData/Local/Temp
cd "$WINTMP" && /mnt/c/Windows/System32/cmd.exe /c '%TEMP%\olbuild\src\platform\win\build_msvc.bat'
```

- Invoke `cmd.exe` by full path (it may not be in WSL `PATH`).
- The batch script builds with `/Zi /DEBUG` to produce PDB symbols and signs the executable if the local `"OpenLara Local Build"` certificate is installed.
- **Local deployment**: Copy `OpenLara.exe`, `OpenLara.pdb`, and the Linux binary into the game folders and verify with `md5sum`. Put `main` builds in the TR1/TR2 folders and `tr3` builds in the TR3 folder. The PDB must match the exact executable build so crash logs resolve function names and line numbers.
- If the game is currently running, copying fails with `Permission denied`; close the game first.

### Releases

- Releases are cut from `main`. Update commit counts in `README.md`, `README.ko.md`, `docs/CHANGES.md`, and `docs/CHANGES.ko.md`, then create the release with `gh release create <tag> --target main` and release notes written in English by default (no separate Korean section needed). All release archives are built by GitHub Actions; local builds are for development and testing.
- Pushing to `main` triggers `.github/workflows/pages.yml`, building the data-free web version and publishing to GitHub Pages (<https://johnhsb.github.io/OpenLara/>). Manual trigger: `gh workflow run pages.yml --ref main`.
- Pushing a `v*` tag triggers `.github/workflows/release.yml`, which builds and attaches (archives named `OpenLara-johnhsb-<tag>-…` so they are not mistaken for upstream OpenLara releases):
  - **Windows x64** (`windows-2025`, `build_msvc.bat`, unsigned; PDB packaged separately as `…-windows-x64-pdb.zip`)
  - **Linux x64 & ARM64** (`ubuntu-22.04` / `ubuntu-22.04-arm`, bundling `OpenLara`, `src/platform/sdl2/install-deps.sh`, `LICENSE`, verified via `install-deps.sh --check`)
  - **Web** (`ubuntu-24.04`, Emscripten 7.0.1, `OpenLara-johnhsb-<tag>-web.zip` containing `index.html`, `OpenLara.js`, `OpenLara.wasm`, `serve.py`, `src/platform/web/README.txt`, `LICENSE`)
  - **macOS Universal** (`macos-15`, `build.sh --universal`, ad-hoc signed)
  - Re-upload to an existing release: `gh workflow run release.yml -f tag=<tag>` (omit `tag` to test-build without uploading).
- **Why Linux x64 is built on Ubuntu 22.04 CI rather than local WSL**: The build host's glibc becomes the runtime requirement. Builds up to v1.0.5 made on WSL Ubuntu 24.04 required glibc 2.38 and failed on Ubuntu 22.04 / Debian 12. Building on `ubuntu-22.04` keeps the requirement at glibc 2.34.
- `install-deps.sh` checks missing shared libraries and glibc compatibility via `ldd` (when next to `OpenLara`) or `ldconfig -p`. It installs via `apt` (selecting `libasound2t64` on Ubuntu 24.04 / Debian 13), `dnf`/`zypper` (library capability names such as `libSDL2-2.0.so.0()(64bit)`), or `pacman`. Verified in containers (`ubuntu:22.04`, `24.04`, `debian:13`, `fedora:41`, `archlinux`, `opensuse/tumbleweed`). Avoids `awk` because minimal images may not include it.
- Graphics components loaded via `dlopen` by SDL (`libgbm`, `libdrm`, Mesa EGL `libEGL_mesa`, `*_dri.so` / `libgallium*`) do not show up in `ldd`, so `install-deps.sh` checks them explicitly. On headless/console setups (Raspberry Pi Console, DietPi), SDL uses KMS/DRM, so the script also advises on `/dev/dri/card*` (`dtoverlay=vc4-kms-v3d` on Pi) and `video`/`render`/`input` group permissions (not included in `--check` exit code since packages alone cannot fix device permissions).
- Static linking cannot solve GPU driver dependencies: SDL always opens the host's GPU driver at runtime.
- GitHub periodically retires runner images (e.g., `macos-14` was retired, causing jobs to cancel before starting any step). If a workflow cancels with zero steps, check runner labels first.

---

## 3. CLI Options & Environment Variables

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

| Option | Meaning |
|---|---|
| First argument (`-l` on Linux) | Level file to start directly |
| `--pos=room,x,y,z,angle` | Starting room, coordinates, and yaw in degrees (Windows, macOS debug) |
| `--give=item[,item...]` | Items added to inventory on start (Windows, macOS debug). Supports `KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, weapons `SHOTGUN` `MAGNUMS` `UZIS` `AUTOPISTOLS` `HARPOON` `M16` `GRENADE` (with one magazine), `MEDIKIT_SMALL` `MEDIKIT_BIG` `FLARES`, ammo `*_AMMO`, `LEADBAR`, or numeric type IDs (TR2 adds `1000`, e.g. `1140`). Repeating a name adds multiple (up to 31 entries). `NAME:N` tops up to `N` in inventory units (rounds for weapons, clips for ammo, count for flares; left unchanged if already `>= N`, format written by `F11`). Unknown names log `! --give: unknown item`. `ALL` grants every key 1–4, puzzle 1–4, quest 1–2 (plus lead bar in TR1) up to `max(placed in level, receptacles in level)` minus current inventory (`Lara::giveLevelItems`); counting receptacles also covers cross-level or script-granted items (Seraph, Home Key) |
| `--activate=index[,index...]` | Entity indices activated 1 second after level start |
| `--load` (`-s` on Linux) | Skips logos/intro and loads the latest save once the title menu opens: Current Position if present, else furthest level start, else last-used user slot; stays in menu if no save exists. Ignored if a level file is also passed |
| `-d dir`, `-f` (Linux) | Data directory, fullscreen |
| `--high-dpi` (Windows) | Enable high-DPI awareness |

| Environment Variable | Meaning |
|---|---|
| `OL_NORMAL_MAP=0` | Disable normal maps |
| `OL_BUMP=<strength>` | Override normal map strength from settings |
| `OL_FOG=<start>,<range>` | Distance fog in blocks (`OL_FOG=0` disables) |
| `OL_FOG_COLOR=<r>,<g>,<b>` | Fog RGB color (`0..1`) |
| `OL_TEXTURE_PACK_MIX=0..1` | Blend weight of upscaled detail over original tile |
| `OL_DUMP_TEXTURES=1` | Dump level's original tiles to `texture/original/` and exit |
| `GALLIUM_DRIVER=llvmpipe` | (WSL / Mesa) Software renderer — **always use for automated tests (Section 5)** |

- **`--give` with saves**: Items are injected on Lara's first update (`Lara::update`, [lara.h](../src/lara.h)). Because the title level has no Lara, launching without a level file and loading a save from the menu injects `--give` items into the loaded level *after* the save restores inventory. Use this instead of editing save files when a player's save is missing a quest item (e.g., `OpenLara.exe --give=PUZZLE_4` for the Seraph in *Barkhang Monastery*).
- The Linux (SDL2) build does not implement `--pos`, `--give`, or `--activate` (`--load`/`-s` is supported). Automated tests inject start positions via temporary environment-variable hooks (Section 5).
- **Reproducing a user save**: Copy the save into a scratch folder, override `HOME` to that folder, and launch with `--load` (no menu input or `LOADCP` hook needed).
- Save, config, and screenshot paths: Windows `%APPDATA%\OpenLara\tr1`, `tr2`; Linux `~/.openlara/tr1`, `tr2`; macOS `~/Library/Application Support/OpenLara/tr1`, `tr2`.
- Hotkeys: `F` FPS toggle, `F12` screenshot (`screenshot_NNNN.jpg` in save folder; path logged).
- **`F11` position & inventory overlay** (toggle, all builds): Displays level file, room, XYZ, angle, HP, and inventory (excluding pistols) at top-left every frame (`Level::stateInfo`, `UI::renderHelp`). Each time it is toggled on, appends a reproducible CLI line (`<level> --pos=… --give=NAME:N,…`) to the log (`info: …`) and `<saveDir>/positions.txt` (ignored during FMVs/cutscenes). Doors, enemies, flipmaps, and hang/swim stances are not captured — use a save with `--load` when those matter. Underscores render as spaces because the bitmap font lacks `_`.
- SDL2 (Linux) does not define `_OS_LINUX`, so the `H` help overlay does not show; `F11` is kept outside that guard.
- The FPS readout is also logged: `FPS: 120 DIP: 20 TRI: 4384 RT: 2` (draw calls, triangles, render-target switches).

---

## 4. Verified Test Locations

Floor-verified coordinates for `--pos`. Choose new locations following "Test Location Pitfalls" in Section 9.

| Target | Command Line |
|---|---|
| Next to red snowmobile (Action to mount) | `skidoo.tr2 --pos=12,71168,1024,41000,0` |
| Armed snowmobile mercenary (with Uzis & ammo) | `skidoo.tr2 --pos=112,23040,3072,17920,135 --activate=88 --give=87,91,91,91` |
| Two Xian Spearmen (green area ahead is acid) | `floating.tr2 --pos=86,31744,-1280,75264,0 --activate=70,71` |
| Xian Sword Knight flight (on pillar) | `floating.tr2 --pos=1,78336,-5888,52736,270 --activate=2` |
| Xian Sword Knight (alternate spot) | `floating.tr2 --pos=1,73216,-2816,50688,90 --activate=2` |
| Floating Islands abyss drop | `floating.tr2 --pos=1,76288,-3000,57856,180` |
| Bartoli & Dragon | `xian.tr2 --pos=18,47616,-7168,39424,90 --activate=43,45 --give=1140,1147,1147,1147` |
| Ice Palace Bird Monster (next to Talion; picking it up breaks glass & wakes boss; death ends level) | `icecave.tr2 --pos=127,58880,9984,30208,270 --give=M16,M16,M16,GRENADE,GRENADE,MEDIKIT_BIG,MEDIKIT_BIG` |
| Ice Palace lava bowl | `icecave.tr2 --pos=28,34304,5888,48640,270 --activate=34` |
| The Deck sloped pit (slide out over step) | `deck.tr2 --pos=84,30619,1905,29595,90` |
| Floating Islands disc emitter 60 (room 73 one-shot trigger enabling emitters 60 & 82) | `floating.tr2 --pos=73,38400,-2560,64000,0` (with save: `--load --activate=60`) |
| Venice (README example) | `venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2` |
| TR3 Temple Ruins (Shiva, traps) | `data/TEMPLE.TR2` (macOS/Win CLI takes positional `.tr2` path, not `--level=`) |
| TR3 The River Ganges (Quadbike & Vultures) | `data/QUADCHAS.TR2` |

- **Offshore Rig (`rig.tr2`) jump-and-grab benchmark**: Room 22 at `(28772, -5376, 73393)` facing west, jumping a 1-sector hatch to the room 23 ledge (`y = -6912`). At apex, Lara's hands clear the ledge by only `5` units, so any small jump discrepancy fails immediately.
- **Home Sweet Home ending**: Hidden ambush enemies still count toward remaining enemies, so the level must be played through (or verified in harness with a temporary kill-all hook).
- *Temple of Xian* and *Home Sweet Home* play pre-level FMVs (`JEEP`, `END`). Omit `fmv` in the test directory to start immediately.

---

## 5. Automated Test Harness

Repeatable headless measurement without manual input. Scratch directories are disposable and recreated per session.

### Setup

- Copy `src` into a scratch directory and add temporary hooks **only to the copy**, then build the Linux SDL2 binary. Never leave hooks in the repository working tree.
- Symlink game data directories (`audio`, `data`, `music`) while omitting `fmv`.
- Override `HOME` to the scratch directory so real saves/settings are untouched.
- **Always set `GALLIUM_DRIVER=llvmpipe` on WSL**: Otherwise Mesa may select `d3d12`, which has previously frozen the entire Windows desktop during automated runs. Verify GPU rendering directly with the Windows executable.

```bash
S=<scratch dir>
mkdir -p $S/run $S/home && cd $S/run
for d in audio data music; do ln -sf <TR2 game dir>/$d $d; done     # omit fmv intentionally
HOME=$S/home GALLIUM_DRIVER=llvmpipe timeout 30 stdbuf -oL $S/t/platform/sdl2/OpenLara -l data/rig.tr2 > $S/run.log 2>&1
```

### Common Temporary Hooks (env-var toggled, discarded after test)

| Hook | Placement | Purpose |
|---|---|---|
| Fixed timestep | Platform `main` delta-time calculation | Pin frame dt to 1/30, 1/60, 1/120, 1/144 s to compare across refresh rates |
| Start position | `Lara` constructor | Inject room/XYZ/angle on Linux builds lacking `--pos` |
| Input injection | `Lara::networkInput` | Timed key bitmasks (`"1.5-2:128,4-8:8"`, `Character::Key` bits) |
| State probe | Top of `Lara::update()` | Log position, velocity, state, and animation frame every tick |
| Load latest save | Before `if (loadSlot > -1 && nextLevel == TR::LVL_MAX) {` in `level.h` | Force `loadSlot = saveSlots.length - 1` |
| Entity/anim dump | After `initCarriedItems();` in `Level::initEntities()` | Dump and `exit(0)` (map TR2 type IDs with `+1000` offset) |
| Floor dump | After level load | Print sector floor heights per room, marking portal-below sectors as `v<room>` |
| Skip FMV | Video playback start | Avoid stalling on pre-level videos |
| Frame capture | After `Game::render()` | Dump PPM via `glReadPixels` at scheduled timestamps |

- Injected input via `networkInput` does not reach code reading `Input::state` directly (switches, puzzle interactions) and cannot navigate the inventory.
- Frame-rate-sensitive fixes (jump height, ledge grab) must be verified at all four rates: 30 / 60 / 120 / 144 Hz.
- The Linux build targets OpenGL ES 3 (`#version 300 es`, matching WebGL2). To verify WebGL1 (`#version 100`) shaders such as the lava shader, compile separately with `-D_GAPI_GLES2` and capture screenshots.
- On GPUs without GLES 3 (Raspberry Pi 3 and earlier VideoCore IV `vc4`), SDL under KMS/DRM checks for an EGL config matching the requested GLES version during window creation (`"Can't window GBM/EGL surfaces on window creation."`). Both window and context creation now fall back to GLES 2 (`2fdbbbd`), the renderer checks `SDL_GL_CONTEXT_MAJOR_VERSION` to disable 3D textures (sky clouds), and initialization failures print the SDL error and exit cleanly.

### Reading Level & Save Files Directly

Inspecting binary level files directly is often faster than launching the engine when choosing coordinates or narrowing down causes:

- **TR2 level layout**: version (4B) → palettes (768 + 1024) → `n` texture tiles (`n × 65536`, `n × 131072`) → 4B → room count.
- **Room**: `x, z, yBottom, yTop` (int32 each), data word count + data, portals (32B), `zSectors, xSectors` + sectors (8B, indexed `x * zSectors + z`), lights (24B), static meshes (20B), alternate room, flags.
- **After rooms**: floor data, meshes, animations (32B), state changes (6B), dispatches (8B), commands (2B), mesh trees (4B), frames (2B), models (18B), static meshes (32B), object textures (20B), sprites (16B, 8B), cameras (16B), sound sources (16B), boxes (8B), overlaps (2B), zones (`boxes × 20B`), animated textures, entities (24B: type, room, x, y, z, angle, 2 intensities, flags).
- Entity type IDs in engine code add `TR2_TYPES_START` (`1000`).
- Never name helper scripts `types.py` or other stdlib module names (breaks `import re`, etc.).

---

## 6. Crash Analysis

When the Windows x64 release build crashes, it writes two files next to `OpenLara.exe`:

| File | Contents |
|---|---|
| `OpenLara.log` | Run log ending with `*** CRASH: exception 0x… at …`, faulting address, and PDB-symbolized call stack (function names + source line numbers) |
| `OpenLara.dmp` | `MiniDumpNormal` minidump: module list, thread list, per-thread stacks (no heap) |

### Procedure

1. **Copy both files before re-launching the game** — restarting overwrites `OpenLara.log`.
2. Inspect the top of the call stack in `OpenLara.log`. If an OpenLara function appears, start there.
3. If only driver symbols (`Drv…`, `D3D11…`, etc.) appear, the crash occurred on a driver thread; cross-reference addresses against the module list in the dump.
4. Resolve raw addresses manually with `llvm-symbolizer --obj=OpenLara.exe --relative-address 0x<offset>` (`offset = address - imageBase`, with matching PDB alongside).

### Reading Modules and Exception Thread from a Minidump

```python
import struct
d = open('OpenLara.dmp', 'rb').read()
sig, ver, n, rva = struct.unpack_from('<IIII', d, 0)
name = lambda r: d[r + 4 : r + 4 + struct.unpack_from('<I', d, r)[0]].decode('utf-16le')
for i in range(n):
    t, sz, r = struct.unpack_from('<III', d, rva + i * 12)
    if t == 4:                                   # Module list: 108 bytes each
        for j in range(struct.unpack_from('<I', d, r)[0]):
            base, size, chk, ts, nr = struct.unpack_from('<QIIII', d, r + 4 + j * 108)
            print('%016x %08x %s' % (base, size, name(nr)))
    if t == 6:                                   # Exception: thread, code, address
        tid, pad, code, flags, rec, addr = struct.unpack_from('<IIIIQQ', d, r)
        print('exception thread %d code %x at %x' % (tid, code, addr))
    if t == 3:                                   # Thread list: 48 bytes each (id, ..., stack start/size/pos, context)
        pass
```

- Because minidumps omit the heap, **in-game state such as Lara's coordinates cannot be recovered from a dump.** Use state-probe hooks or pre-crash screenshots instead.
- The main thread is the thread with the most `OpenLara.exe` frames (`WndProc`, `Game::frameBegin`, etc.).

### Recorded Cases

| Symptom | Cause | How to Distinguish |
|---|---|---|
| Crash inside GPU driver while riding snowmobile | `Core::setBasis` stores only a pointer, but track/rider rendering passed a stack-local temporary array | Crashing thread is the main thread with OpenLara render functions on the stack |
| Crash during *Tibetan Foothills* play (2026-11-15) | NVIDIA OpenGL presentation thread → `dxgi` → `d3d11` → integrated AMD driver (`amdxx64.dll`) reading `FFFFFFFFFFFFFFFF` on hybrid-graphics laptop | Crashing thread is driver-created with no OpenLara frames; log immediately prior shows normal FPS |

For the hybrid-graphics case, setting "Vulkan/OpenGL present method" for `OpenLara.exe` to "Prefer native" in NVIDIA Control Panel avoids the DXGI/D3D11 handoff.

---

## 7. Web Build Verification

```bash
source ~/emsdk/emsdk_env.sh
src/platform/web/build.sh <TR1 game dir> <TR2 game dir>
cd src/platform/web/out && python3 -m http.server 8765 --bind 127.0.0.1
```

- URL: `http://127.0.0.1:8765/` (select level via `?level=level/2/WALL.TR2`). `build.sh` symlinks uppercase data files into `out/level/N` and `out/audio/N`.
- The web build downloads files asynchronously into its virtual filesystem. **Synchronous `Stream` opens fail if the file has not been preloaded.** The initial level is downloaded before calling `Game::init`; texture packs and HD Lara head textures are skipped in web builds for this reason.
- **Open Game Folder**: Copies selected files into IndexedDB `openlara-data` using `build.sh`'s canonical names (`level/N/UPPERCASE`, `audio/N/MAIN.SFX`, `audio/N/*.ogg`, `music/TrackNN.ogg` → `audio/N/track_NN.ogg`) and reloads. When opening a missing file (`osDownload`), the engine checks IndexedDB (`olReadLocal` → `local_file_read`) first before Emscripten cache and HTTP. If only TR2 data is present, it starts on the TR2 title screen (detected via `.TR2` / `.PHD` files in `DATA`).
- Headless screenshots were captured via Chromium (`--headless=new --use-angle=swiftshader`) driven over CDP (`--screenshot` captures before loading finishes).
- Verified: TR1 title, TR1 first level, TR2 Great Wall rendering. Not yet verified headlessly: keyboard input, audio/music, saves, level transitions.

| Error Encountered | Cause & Fix |
|---|---|
| `mkdir` undeclared | Added `<sys/stat.h>` to `level.h` |
| `querySelector '0'` error | Modern Emscripten expects selector strings: `"#canvas"`, `EMSCRIPTEN_EVENT_TARGET_WINDOW` |
| Gamepad assertion | Call `emscripten_sample_gamepad_data()` before reading |
| Bogus filename requests / out-of-bounds read | Tried opening initial level synchronously before download → download first, then init |
| File write failure | Create `level`, `audio`, `texture`, `video` virtual directories at startup |

---

## 8. Lessons Learned & Pitfalls

### 8.1 Numbers, Ranges & Coordinates

| Case | Cause | Guideline | Commit |
|---|---|---|---|
| Enemy probability behaviors rarely trigger; wounded enemies flee forever | macOS `rand()` returns up to `0x7FFFFFFF`, whereas original chances assume `0x8000` | Always use `randControl()` (`0..0x7FFF`) for original probabilities | `b7b2435`, `3508abb` |
| Freeze loading save in diagonal current | `normalizeAngle` could leave `2π`, yielding quadrant `4` → out-of-bounds collision read | Always mask/clamp quadrant indices (`% 4`) | `c8f25b0` |
| Crash lighting flare in lit room | Flare flame model has no animation (`0xFFFF`) | Always guard `0xFFFF` / negative anim and mesh indices | `1c81e0e` |
| Muzzle flash offset wrong | Offset given in gun mesh space instead of flash rotation space | Verify whether offsets are mesh-, joint-, or world-space | `faf7225` |
| Black snowmobile treated as enemy (unrideable, Lara passes through) | Vehicle type `1051` fell inside TR2 `isEnemy()` numeric range | Dump all types in a numeric range before using range checks | `852d115` |
| Earthquake class name collision | TR1 `Earthquake` already existed | Search existing class names first; suffix `…TR2` (`EarthquakeTR2`) | `c164510` |
| Jump hitting ceiling drops abruptly (Opera House low passage) | Ceiling/wall hit set fall speed to `30`; original sets `1` | Use `1` (`Lara_Col_DeflectEdgeJump`) | `2533296` |
| Back jump fails to climb ledge, hits wall below | Airborne room resolved at feet, seeing low entrance below ledge | Resolve room at mid-body (`-LARA_HEIGHT/2`) on ground and in air | `003cd6f` |
| Wrong music track plays for Gong reveal | `playTrack` expects game track ID and remaps to `TrackNN.ogg`; TRX `catalog_music.csv` lists file IDs | Invert TR2 track table to pass game ID (bath 23 → 26, gong 57 → 61); verify by track duration | `8e2b0d0` |
| Wrong secret chime track | Passed file ID `43` to `TRACK_TR2_SECRET` | Use original script header `SecretSoundID` (`47`) | `54d75d5` |
| Great Wall boulder does not roll | `d4350e4` left idle→roll transition TR1-only; first TR2 boulder starts idle (speed 0) | Transition idle → rolling on activation; verify shared objects across levels | `b4dea8c` |
| Porting original constants | Original runs at fixed 30 fps | Scale by `* 30.0f * Core::deltaTime`; angular speed `DEG2RAD * n * 30` | general |
| Y axis | TR coordinates increase downward (`pos.y < floor` means above floor) | Keep downward-positive convention consistent | general |

### 8.2 Doors, Sectors & Collisions

| Case | Cause | Guideline | Commit |
|---|---|---|---|
| Enemy pokes through closed door | Door sets sector `boxIndex = NO_BOX` without marking box `blockable` | Check **sector** (`boxIndex == NO_BOX`, `floor == NO_FLOOR`), not just box rect | `c9e8c75` |
| Targeting enemies behind closed doors | Sight trace stopped `512` units short and counted as visible | Trace accurately (`<= 32` step) | `a3acfc4` |
| Enemies behind doors push and hit Lara | Sphere collision ignores walls | Ignore contact when line between centers is blocked (`walledFrom`) | `c5a82f6` |
| Trap kills Lara from wrong distance (Great Wall spinning blade over ladder) | Mesh spheres larger than actual bounds | Run sphere check only when Lara is within trap bounds + radius (`Object_Collision`) | `cb98246`, `27f1982` |
| Pushback teleports Lara from under stage onto stage | Single push crossed sector boundary | Reject pushback into wall, high step, or low ceiling (`ItemPushLara`) | `da25ca3` |
| Snagging when pushed toward stairs | Collision tested along facing direction | Test collision along **actual movement direction** | `b28bfb2` |
| Standing on trapdoor traps Lara in one sector | Foot-level room lookup put Lara in room below | Resolve standing room at mid-body | `cf4df9b` |
| Falling off bridges/trapdoors onto ladders | Ladder check read room geometry only | Include object floors (bridges, trapdoors) via `GetHeight` | `0b5c7c8` |
| Cannot step off ladder sideways | Read climb flag from destination sector | Read climb flag from **departure sector** as in original | `30cd184` |
| Cannot climb out of water onto ledge | Front probe may lie outside water room | Resolve room for front probe separately | `00ad6f0` |
| Per-frame FBO warning when viewing another water room | Fully submerged room with no air above generated negative-size water texture | Handle rooms without water surface (`-32512`) | `6aeb5f2` |
| Moray eel bites deal almost no damage | Origin sits inside wall hole so `walledFrom` always returned blocked and pushback kept Lara off head | Override `walledFrom()` to `false` for wall-hole enemies and check pre-push `touchBits` | `6f91662` |
| Hitting Gong pushes Lara behind it | Collision ran on the same frame special anim started | Skip Lara collision/movement during special animations | `9ea9aed` |
| Swapping visible model while keeping animations (rider = black snowmobile, black = red anims) | Changing `entity.modelIndex` gets reverted by `resetModels` | Override virtual `getModel()` and use layer-0 mesh overrides (`initMeshOverrides`) | `7eea17e`, `413c120` |
| Dragon slides rapidly on spawn | Attached back body (enemy) pushed front body apart every frame | Do not add follower body parts to active enemy collision (`activate()` returns `false`) | `81ed883` |
| Sphere of Doom pushes Lara inside wall sector | Teleported Lara straight to sphere edge | If target position is a wall/step, apply velocity only without teleporting | `81ed883` |
| Cannot pull Dragon dagger | Front body pushed Lara to distance `900`, out of back body sphere | Check expanded bounding boxes of either body for dagger pull window | `81ed883` |
| TR1 darts vanish mid-flight; Floating Islands discs emit sparks without flying | Darts kept initial room and deleted on leaving room or going above ceiling (discs spawn 512 above emitter, above room 77 ceiling) | Update projectile room via `level->getSector(roomIndex, pos)` every frame; destroy only on floor/wall (`Dart Control`) | `dd81120` |
| Enemies teleport between box ends (*Atlantean Stronghold* room 23) | `clipByBox` snapped blocked enemies to **box** edge `+ radius`; on 9-sector boxes, stepping slightly out bounced thousands of units | Clip to **current sector** boundary inset by `radius`; resolve corner blocks by facing direction | `dd81120` |
| Overlapping enemies jump 300–400 units in a frame | `collideEnemies` pushed overlapping enemies apart horizontally by overlap distance | In TR1/TR2, cancel that frame's move when overlapping another moving enemy in same room within 3D `radius` (`overlapsEnemy`); keep push for TR3 | `d43cc67` |
| Selecting Gong Hammer in inventory does nothing | `checkInteraction` moved Lara to Gong origin when opening inventory, putting her out of range after selection | Restore position on probe paths; only move Lara when actually starting the action | `9ea9aed` |

### 8.3 States, Animations & Triggers

| Case | Cause | Guideline | Commit |
|---|---|---|---|
| TR3 zipline: handle descends first while Lara hangs in midair for seconds before moving | Reused TR2 IDs (grab 215, drop 217), whereas in TR3 215 is riding (state 70) so she hung waiting for the handle's 65-frame grab, and 217 is crouch | TR3 zipline anims are shifted down by 1 (grab 214, ride 215, drop 216; `animZiplineGrab` / `animZiplineFall`). Always verify animation state numbers in TR3 level data before reusing TR2 IDs | `c96a3be` |
| TR3 thin ledge (low ceiling ahead) grab: Lara can freeze in monkey-hang stance | Reused TR2 swing-in anim 150, which in TR3 is a slow 155-frame swing ending in monkey-hang state (75) with no handler; TR3 has no TR2 fast swing-in (330 in TRX is custom) | Per TR3 original (`Lara_TestHangSwingIn`): use 150 only when 256 ahead floor is below feet, ceiling > 400 above, and `y - ceiling - 819 > -72`, else normal grab 96. Treat state 75 as ledge hang when no monkey ceiling (`isHangState`). Check TRX `catalog_lara_anims.csv` and level data before reusing anim IDs | `dbea476` |
| TR3 crawlspace ledges: cannot pull up into crawlspace from hang or drop back from crawl into hang | States 87 (hang→crouch) and 88 (crawl→hang) were defined without transition logic | Per TRX `col/climb.c` & `col/crouch.c`: state 87 triggers on Forward or Duck when ledge is 650–850 above feet, front/side clearance >= 506, and no static mesh (normal pull-up takes priority if standing height fits). State 88 triggers on Back+Action from crawl idle when rear drop > 768 and ceiling/statics clear (align to axis, 225 from edge; anim 302 loops so code grabs the ledge). Keep `STAND_HANG` during 87/88 and compute `keepDucked` on the first frame after 87 so Lara stays ducked | `5c8ed2b` |
| TR3 cannot pick up items while crouched or paused on all fours | `checkInteraction` only allowed standing, water surface, and push-ready states; pickup frame was hardcoded to 40, past the 40-frame (0–39) crouch pickup anim (291) | Per TRX `objects/general/pickup.c`: same bounds (±256, z −256..100). From crawl idle, Action transitions to crouch (state 71) then crouch pickup (291), collecting at frame 20 (same for crawl pickup 292). Verify actual pickups in the harness rather than assuming from guard checks | `ecc0ab1` |
| TR3 monkey swing (overhead climbable ceiling) | `FloorData::MONKEY` was ignored in `controller.h`, `STATE_MONKEY_HANG` (75) is shared with thin-ledge swing-in, and `getStateAir` returned early when no front wall was found | Parse `FloorData::MONKEY` into `FloorInfo::monkey` (both `sBelow` and `sAbove`); separate thin-ledge hang (`isHangState`: `!onMonkey`) from overhead monkey swing (`inMonkey()`); run `testMonkeyGrab()` even when `c.side != Collision::FRONT`; align Y to `ceiling + getMonkeyHangOffset()` (from anim 234 frame 0); drop with `canSetState(STATE_FALL)` fallback to `ANIM_FALL_HANG` | `6cf4e41` |
| Half of Masked Goons stay standing on death | Second death animation uses a separate state (`13`) and kept restarting | Check every death/special state ID in model | `b56cf26` |
| Second TR2 boulder never rolls | Idle pose already uses roll state | Drive movement from animation speed, not state | `d4350e4` |
| Rat loses idle state | Pending `nextState` overwritten before reached | Keep `nextState` until reached | `5db6f85` |
| Opera House stage board height wrong | TR1 is 512 above origin; TR2 top comes from frame 0 | Reflect TR2 offset via `floorOrigin()` | `4918b74` |
| Saw keeps spinning after inserting Circuit Board | One-shot anti-trigger did not exhaust object | Check/set `flags.once`; exhausted objects stay off | `18c3c89` |
| Blocked by stopped propeller | Original removes collision once stopped | Disable `isCollider()` when stopped | `2f942f4` |
| Gunman behind switch visible early | TR2+ hides enemies until triggered | Hide only on TR2+, including on save load | `18d5da1` |
| Dead enemy floats after flipmap | `ANIM_CMD_KILL` deactivated it so it never updates | Update falling bodies separately at level level (`updateBodies`) | `272f246` |
| Dead scuba diver floats into sky | Fully submerged room has no surface (`-32512`) | Cap rise at ceiling when no surface exists | `e943147`, `37a7b64` |
| GPU driver crash while riding snowmobile | `Core::setBasis` kept pointer to stack-local joint array read later by `renderRoomSprites` | Store extra joint matrices as object members | `7eea17e`, `413c120` |
| Xian statue warriors invisible before trigger | TR2 ambush hiding hid them | Explicitly clear `flags.invisible` after construction for visible waiting enemies (statues, Bartoli) | `9e99a8a`, `81ed883` |
| Xian statue awakening visual | Original swaps mesh bits from statue model | Place statue model in layer 1, reveal layer 0 bit by bit; shatter from statue layer without fire fx | `9e99a8a` |
| Shower ending frame events (outfit/music/shotgun) skipped | `animation.isFrameActive()` is false after `updateAnimation()` advances `framePrev` | Save index/frame before `updateAnimation()` and compare crossings | `53aa7b0` |
| Home Sweet Home ending objects appear untriggered | Ending entities (100/101) and boss have no trigger; original activates them at level start | Dump triggers first (`TRIGS` hook); activate in constructor when untriggered | `53aa7b0` |
| Small spiders explode in flames | Original uses `Item_Shatter` (quietly disappearing shards) | `explode(..., 0)` with `explodeFx() = false` and spider SFX `349` | `90b5a52` |
| Wrong camera during Home Sweet Home intro | Original plays level cinematic from frame 0 relative to Lara until default stance | Call `doCutscene` on start and end cinematic when special anim ends | `60a4dda` |
| Bartoli timer freezes at 128 | `ANIM_CMD_KILL` at end of transform deactivated controller | Override `deactivate()` for scripted sequences lasting longer than one animation | `81ed883` |
| Xian Sword Knight freezes in midair | `stand` stayed airborne so `think()` stopped running | Reset to `STAND_GROUND` after movement, like Natla | `9e99a8a` |
| World flickers while walking in Floating Islands | Visible room list added duplicates per portal path and overflowed 255-entry cap | Insert each room once and expand its portal rect on revisit | `143ecb6` |
| TR2 effect IDs mismatch | TR2 effects 5–10 have different meanings from TR1 | Map effects/SFX through version-specific tables | `7d271ca` |
| Club Thug 2 vanishes when jumping down | Model has only 27 anims; climb/drop (27–30) indexed into next model's KILL anim | Dump per-model anim tables first; borrow missing anims from Club Thug 1 (negative relative index works) | `110b721` |
| Springboard re-arming & landing direction | OpenLara `Animation` has no persistent goal state | Re-request `setState` each frame; launch after landing (holding Forward uses `ANIM_LANDING_RUN` speed; no key bounces in place with fall damage) and re-arm when returning to `STATE_OFF` (29 frames) | `cfcc96e`, `e3bfa5d` |
| `HEAVY` trigger camera not shown | ① Lara reset camera to `FOLLOW` every frame ② `CAMERA_TARGET` before `CAMERA_SWITCH` was dropped ③ Fixed position used only in `STATIC` | Defer `CAMERA_TARGET` until after command loop; treat `MODE_HEAVY` as fixed camera | `bd1ded9` |

### 8.4 Enemy AI

| Case | Cause | Guideline | Commit |
|---|---|---|---|
| Jumping/climbing/flying enemies never enter attack mode | Checked Lara's box only in ground zone | Look up target box using each enemy's **own zone table** | `50c98ad` |
| Pacing at narrow corridor corners | Random point inside box overlap | Pick overlap point closest to next box center; advance immediately on entry | `a63df64` |
| Chasing stale Lara position | Path waypoint lagged behind Lara | In TR2, head straight to Lara every tick when in same box | `179ebab` |
| Lara blocked from standing in front of enemy; attacks miss | Expanded push box by Lara radius | TR2 enemies push using enemy local bounds only; record pre-push `touchBits` | `8f4bad0` |
| Crows more aggressive than original | Custom lead aiming and continuous attacks | Do not invent "improvements" absent from original; keep exact original constants | `d1d8d93`, `c06d967`, `354be36` |
| Yeti circles Lara without landing hits | Attack state zeroed turn speed instead of preserving prior running turn (`6°/frame`) | Persist `maximum_turn` across states like the original | `a957804` |
| Dragon dagger cutscene and bones trigger twice | Pulling dagger while rising (`ANIM_RESURRECT`) kept advancing anim to standing, re-triggering knockdown | Return before `Creature_Animate` while dissolving (`phase < 0`) | `716456d` |
| Before/after test comparison flipped | Fixed RNG seed shifts sequence if another enemy behaves differently | Remove interfering enemies and run multiple trials under identical conditions | (door tests) |

### 8.5 Saving & Loading

| Case | Guideline | Commit |
|---|---|---|
| Saving while on boat / zipline / snowmobile | Mount state is not serialized; loading dismounts Lara cleanly | `ef7d117`, `ddc0ed9`, `7eea17e` |
| Runtime-spawned objects (inherited black snowmobile) | Dynamic entities with `getSaveData() == true` are saved and recreated via `addEntity`; driver marks `flags.unused` bit to avoid duplicates | `413c120` |
| Flip state on load | Load re-runs `flipMap()`, so flip-triggered hooks execute automatically | `272f246` |
| TR1 vs TR2 save collision | Separate per-game folders (`tr1/`, `tr2/`) | `711fd13` |
| Inspecting raw save files | Original level entities XOR `x/y/z/rot/room/flags` against level defaults (`getSaveData`); dynamically spawned entities (darts, etc.) store raw values | - |
| Enemy fails to approach Lara after load | `targetBox` is saved but `path` is not; rebuild path when `!path && targetBox != NO_BOX` | `dd81120` |
| Adding new saved fields | Always verify backward compatibility with existing `SaveEntity`/`SaveState` files | - |

### 8.6 Data & Platforms

| Case | Guideline | Commit |
|---|---|---|
| TR2 type numbers | Mapped with `TR2_TYPES_START` (`1000`); dump numeric IDs and apply offset rather than indexing `DECL_STR` directly | - |
| Linux filename casing | Data comes from case-insensitive filesystems; resolve component-by-component (`osFixPathCase`) | `7790916` |
| Missing audio device | Mixer never drains channels → drop playback immediately when `Sound::noOutput` | `221a18c` |
| Water showing inside speedboat hull | OpenLara renders water surfaces absent from original → pre-write hull depth buffer | `dacec0e` |
| Temple of Xian / Home stall on loading screen in CLI | Pre-level FMVs (`JEEP`, `END`) playing; omit `fmv` symlink in test dir | - |
| TR2 SFX IDs | Match TRX `catalog_samples.csv`; never invent SFX absent from TR2 (e.g. `SFX_ICICLE`) | `009b2a9` |
| Keyhole item links | Both Gong and Detonator accept `KEY_ITEM_2` (per TRX `object_links.json5`) | `9ea9aed` |
| Floating Islands abyss death | Controlled by script `NoFloor` height (`9728`), not empty-room heuristics; Lara ignores floor below `NoFloor`, dies, and camera freezes | `bfff7ce` |
| Sky room floor values | Floor (`-2560`) in sky rooms like Floating Islands room 1 is a portal below, not ground; always check `roomBelow` (`v<room>`) | - |
| Unpickable quest items (Talion, Gong Hammer) | `QUEST_ITEM_1/2` were missing from `isPickup()`; audited all levels against original pickup IDs (`135–152, 174–177, 190–196, 205–206`) | `70d2155` |
| Looping SFX never stopping (Ice Palace bowl & 10 other TR2 objects) | Looping samples (TR1 mode 2, TR2 mode 3) play `LOOP \| UNIQUE` keyed by `&pos`; OpenLara requires explicit `Sound::stop(id, &pos)` when objects stop/deactivate/destroy (passing only `id` kills other instances; clear `LOOP` on fading flame streams) | `a589a54` |
| Per-frame sample stream allocation | `Level::playSound` allocated `Stream` before checking active channels → check `Sound::playAgain()` first (skip stopped channels awaiting release) | `a589a54` |
| Thin air pocket under Ice Palace ice | Room 18 above room 29 is a 256-unit air room; Lara surfacing to breathe matches original collision rules | - |
| TR3 rain & snow (weather) | Spawns only between floor and ceiling in wind-flagged rooms, disappearing in water/indoors (TRX `fx/weather.c`), falling at original `vel.y × 8` (16–23) per tick. Configure shader/texture before adding quads (`setupDynSprites`) since the dynamic sprite batch flushes at 6144 indices. Avoid atlas `whiteFX` mipmap bleed with `Core::whiteTex`/dedicated texture (alpha 255 with RGB brightness so alpha-test `<= 0.5` doesn't discard soft edges; top-transparent to bottom-pale-blue vertex gradient for rain streaks). Spawn evenly in a circle around Lara; force off on software/handheld GAPIs and GPUs without float/half textures (~0.07 ms/frame) | `03ff51c` |
| TR3 `LARA_SKIN` vs `LARA` animation model (`animModel`) | In TR3/TR4, `Lara`'s constructor replaces `level->entities[entity].modelIndex` with `LARA_SKIN` (type `2315`, anim base `561/571`, only dummy anims) for skin rendering while keeping `animation.model` as `LARA` (`base = 0`). Calling `animation.setModel(getModel())` on vehicle dismount, `reset()`, `setSaveData()`, `updateExtra()`, or `updateOverrides()` switched `animation` to `LARA_SKIN`, reading past `level->anims` (`561 + 11 >= 571` → `SIGSEGV` on `frameA`) or locking Lara onto `LARA_SKIN` anim 0 after bounds checks → save `animModel = animation.model` before the `laraSkin` swap and always restore `animModel` | `tr3` |
| TR3 Quadbike (`VEHICLE_QUADBIKE`, `LARA_UPV` slot 11) & shared vehicle safety | TR3 slot 11 mount/dismount root X-offsets are opposite TR2 Snowmobile (`GET_ON_R=9`/`GET_OFF_R=10` at `+385/+367`, `GET_ON_L=23`/`GET_OFF_L=24` at `-370/-359`, `QUAD_GET_OFF_DIST=360`); dismount loops back to seat keyframe 0 with `frameRate=4`, so dismount at `frameIndex >= framesCount - fr` after `Controller::updateAnimation(true)`. Vehicle mounts inside `checkCollisions()` must clear `collisionOffset`/`flowVelocity` and skip `move()` on the mount frame; `setSaveData()` must restore `animModel` *before* `Character::setSaveData()`; `checkInteraction()` must reject vehicles (vehicle states `2`/`13` collide numerically with `STATE_STOP`/`STATE_TREAD`); `ANIM_CMD_KILL` on TR3 vehicle death anims (`anim[0]`/`[19]`) must not `deactivate()` Lara. `QUADCHAS.TR2` also has out-of-range `nextFrame` (`Model 16 anim[5]` → `2@168` vs `110..126`), so `Animation::setAnim`/`updateInfo`/`getFrame` clamp `time`/`fIndexB` and bounds-check `animIndex`/`frameDataSize` | `tr3` |
| TR3 Shiva deflection, traps, body flame & item names | `Character::deflectsShot()` blocks frontal shots during Shiva's crossed-blade guard states while rear shots hit normally; TR3 lacks the TR1/TR2 `RICOCHET` sprite so `RicochetSpark` renders additive directional spark particles (`82900a6`). TR3 `FLAME` maps to `MISC_SPRITES` (all effect sprites), so `renderFlames()` uses fixed body-sized bounds on TR3 instead of cycling frames (`3c1332e`). Official TR3 puzzle/key/quest names for all 21 levels come from `TOMBPC.DAT` (XOR `0xA5` strings; Korean glyphs expanded via `ko_glyphs.py` to 601 glyphs, `e7e05a2`). macOS/Windows CLI expects a positional `.tr2` path (`data/QUADCHAS.TR2`), not `--level=` | `82900a6`, `e7e05a2`, `3c1332e` |

### 8.7 Subtitles & Strings

- `src/lang.h` is a multi-line macro: every line ends with `\` **except the final line**. The file is not pure UTF-8 — read with `surrogateescape` in Python scripts.
- Editing only the `#if 0` UTF-8 reference block in `src/lang/ko.h` has no effect on builds. Regenerate encoded strings and `glyph_ko.*` with `src/tools/glyphs/ko_glyphs.py` (`glyph_ko.txt` preserves existing glyph order).
- When adding a new string ID, always add the corresponding entry to the encoded table (after `#endif`) in `ko.h` — and both tables in `cn.h`, `ja.h`, `gr.h` — otherwise every subsequent string shifts by one. Strings using existing glyphs can also be encoded directly with `ko_glyphs.py`'s `glyph_code` formula.
- Subtitle format: `"[ms]text"`, `@` for line breaks. Use `src/tools/subtitles/serve.py` for waveform sync editing (TR2 voices `--music`, TR3 voices `--wad`).
- The TR3 cutscene subtitles are the 11 `STR_TR3_SUB_*` ids, in the order of the `cdaudio.wad` tracks 62..72 (CUT3, 5, 6, 4, 12, 2, 1, 9, 8, 11, 7). `getSubs` finds them by track number, so keep that order. English is in `STR_TR3_SUBS` of `lang.h`, Korean under `// TR3 subtitles` of `ko.h`; a cutscene without lines keeps its slot with `""` (CUT9, CUT12). The English lines were transcribed from the cutscene voices with Whisper large-v3: the word times split them at sentence ends and pauses, each shows 0.5 s before it is spoken and clears 0.6 s after its last word. Mis-heard words and name spellings were fixed by hand, and the lines are broken with `@` at about 36 characters (the game does not wrap subtitles). The camera frames of all 11 cutscenes last as long as their voice tracks.
- Launching cutscene levels (`data/cut3.TR2`, etc.) directly auto-saves on completion and can overwrite your checkpoint.

### 8.8 Jumping, Grabbing, Sliding & Look Camera

Original 30 fps reference constants (verified on Offshore Rig room 22 benchmark in Section 4):

| Parameter | Original Value |
|---|---|
| Forward jump | Vertical speed `-100`, horizontal `50`, max rise `784` |
| Hanging hand height | `757` above feet |
| Take-off run-up | 3 frames, ground speed ~`100` |
| Gravity start | Jump command at end of take-off animation; remains grounded prior even past ledge edge |

| Case | Cause | Guideline | Commit |
|---|---|---|---|
| Jump height varied with refresh rate | Continuous integration differed from discrete 30 fps pre-step gravity | Apply discretization compensation; verify at 30 / 60 / 120 / 144 Hz | `232d2a2` |
| Jump at ledge edge started 28 units low | Take-off left ground immediately upon crossing ledge edge | Keep `STAND_GROUND` and skip floor snapping during take-off (`isTakeOff`) | `89b5ef9` |
| Jump taken off down a slope started 125–140 units low (*Bartoli's Hideout* room 18) | Take-off bent velocity along steep downward slope before jump command | Keep take-off velocity horizontal and stay grounded from `STAND_SLIDE` until jump command | `aea4753` |
| Failed to grab ledge while falling past | Wrong vertical probe reference | Probe from above ledge edge and grab only on hand-crossing frame | `6ffb589`, `232d2a2` |
| Slope sliding slower than original (*Temple of Xian* boulder caught up 2–3× fast) | Animation speed (`50`) applied along slope hypotenuse gave horizontal speed 28–40 on steep slopes | Normalize slide vector by horizontal magnitude so level speed equals full animation speed | `d6b3beb` |
| Look camera of the original (`M_Look`, `1536` behind mid-body, `0ebe8e8`) was too far for looking about | Matching `M_LOOK_DISTANCE` left too much body in view | Reverted to `512` behind the head; switch to Lara's eyes when pushed within `256` (back out above `384`) | `b0f5001` |

### 8.9 Lighting & Shading Pipeline

Reference for OpenLara's unified lighting scale across rooms, static meshes, and entities ([compose.glsl](../src/shaders/compose.glsl), [format.h](../src/format.h), [mesh.h](../src/mesh.h), [controller.h](../src/controller.h), [level.h](../src/level.h)):

- **Global 2× shader multiplier**: `compose.glsl` applies `vDiffuse.xyz *= 2.0;` to **both** `TYPE_ROOM` and `TYPE_ENTITY`. In OpenLara's normalized `0..1` light scale (`aLight`, `uMaterial.y`, `uAmbient`), **`0.5` is neutral 1.0× texture brightness** and **`1.0` is 2.0× overbright**. Any 15-bit RGB555 (`0..31`) value must be normalized by **`31.0`** (not `16.0`), matching `Color16 → Color32` (`16/31 ≈ 0.516 → ×2.0 ≈ 1.03` neutral).

| Geometry / Source | Shader Type & Inputs | TR1 / TR2 Format & Conversion | TR3 Format & Conversion |
|---|---|---|---|
| **Room vertices** | `TYPE_ROOM` (`aLight` → `vLightMap`) | Inverted 13-bit `0..0x1FFF` (`0` = brightest) → `255 - (l >> 5)` | 15-bit RGB555 (`Color16`, `0..31` → `0..255`) |
| **Static meshes** (baked into room) | `TYPE_ROOM` (`aLight`, ignores `uAmbient`) | Inverted `0..0x1FFF` + additive per-vertex internal shade `clamp(l + ((4096 - shade) >> 5), 0, 255)` (`shades` in `2048..6137`, centered at `4096`) | 15-bit RGB555 `m.color` × multiplicative internal shade `(l * (8192 - shade)) >> 13` (`shades` in `0..8191`, full range) |
| **Dynamic entities** (`e.intensity == -1`) | `TYPE_ENTITY` (`aColor`, `uAmbient[6]`, `uLightColor[0..3]`; ignores `aLight`) | `Controller::updateLights()` → `intensityf(room.ambient)` + `AmbientCache` cube (flat `uMaterial.y` for doors, blocks, pickups) + point lights | Same (`room.ambient` + `AmbientCache` / flat ambient + point lights) |
| **Fixed-intensity entities** (`e.intensity != -1`) | `TYPE_ENTITY` (flat `uAmbient = uMaterial.y` for doors/blocks) | `intensityf(e.intensity)` (`0..0x1FFF` inverted) | 15-bit RGB555 `(r+g+b) / (3 * 31)` in `Controller`, multiplied by mesh average `(8192 - shade) / 8192` when `mesh.internalLight` is true |

- **Internal per-vertex shades (`nCount < 0`, `TR::Mesh::internalLight`)**:
  - `initMesh()` reads per-vertex shades (`0..8191`, `0` = brightest, `8191` = darkest) into `v.coord.w` and records `mesh.internalLight = (nCount < 0)`. Do **not** rely on `v.normal.w == 0` in `buildMesh()` because `buildMesh()` overwrites `v.normal.w` in place with `f.triangle ? 1 : 0` on the shared `TR::Mesh`. Zero normals are reconstructed as face normals by `RECALC_ZERO_NORMALS`.
  - **Do not bake `internalLight` into `aColor` for `TYPE_ENTITY` in `buildMesh()`**: in TR3, the 6 models with `nCount < 0` (`TRAP_BOULDER`, `BLOCK_4`, `DOOR_2/3/5/7`) are shared between 83 fixed-intensity (`e.intensity != -1`) and 268 dynamic-intensity (`e.intensity == -1`) instances (plus `MUZZLE_FLASH_MP5`). Dynamic instances already derive room-matched `intensity` from `room.ambient`; baking `0.5×` into `aColor` would halve their brightness. Applying the average internal shade factor only inside `Controller`'s `e.intensity != -1 && VER_TR3` branch keeps dynamic entities, inventory items, and TR1/TR2 completely unaffected.
- **Additive room quads (`transp == 2`)**: Disable distance fog (`Core::setFog(FOG_NONE)` in `Level::renderRoom`) so dark additive quads (e.g. TR3 hidden platforms) do not glow with the fog color.
- **Per-room dynamic lights (`Core::lightPos[3]`)**: `EffectLight` (flames, torches, crystals, explosions) registers on a single room via `room.addDynLight()`. To avoid sharp cutoffs at room portals, `Level::getRoomDynLight()` falls back to the strongest portal-adjacent room light (up to 2 portal hops) whose radius reaches the portal quad, letting `compose.glsl` attenuate smoothly across room boundaries.
- **Flipmap static lighting note**: Some TR3 alternate rooms store intentionally or accidentally different static mesh `col1` values (e.g. *Temple Ruins* R133/R134 `0x1084` vs flipped R155/R156 `0x3def`); per-vertex internal shading (`buildMesh`) provides the expected vertical/recessed falloff without overriding level data.

### 8.10 Performance & Optimization Mechanisms

Engine-wide frame-rate, GPU pipeline, CPU simulation, and audio optimizations implemented on `main` (and merged into `tr3`):

| Area | Optimization | Files | Key Invariant / Caveat |
|---|---|---|---|
| **GL / D3D11 GAPI** | Persistent per-target FBOs (`Texture::fbo[6]` + `rtCacheGen`), `#ifdef _DEBUG` `glCheckFramebufferStatus`, per-program uniform value-diffing (`cbActiveMem`), `dynMesh` `GL_STREAM_DRAW` orphaning, non-VAO `setupFVF` caching, D3D11 `cbDirty` + `activeIB`/`activeVB` caching, `D3D11_CREATE_DEVICE_DEBUG` `#ifdef _DEBUG` | [gl.h](../src/gapi/gl.h), [d3d11.h](../src/gapi/d3d11.h), [core.h](../src/core.h), [win/main.cpp](../src/platform/win/main.cpp) | `rtCacheGen` guards against RBO eviction/ID reuse; `cbActiveCount` persists per GL program across binds; `fvfEnabled`/`fvfVBuffer`/`fvfVPtr` cache applies **only when `Core::active.VAO == 0`** (`initNextRange()` configuring a VAO must always run full `setupFVF()` so every VAO gets its own enabled attribute arrays) |
| **Shader Compilation & ALU** | Pass-scoped `#define`s (prevents hash invalidation across unrelated passes); `BUMP_STRENGTH` moved into `TYPE_ROOM` `uMaterial.z` (0ms bump slider changes); `OPT_VLIGHTPROJ`/`OPT_VLIGHTVEC` enabled for `maxVectors >= 10`; unshadowed dynamic lights 1–3 pre-summed in VS; `OPT_CONTACT` 2048-unit bounding-sphere & reflection early-out; `OPT_CAUSTICS` `n.y >= 0` early-out; `calcSpecular` early-out + squaring; `WATER_RAYS` loop-invariant UV step (`-48 divs/px`); `WATER_LAVA` `OPT_DERIVATIVES` normal (`-8 fbm`) + `open > 0.01` bubble guard; `SKY_CLOUDS` `sum.a > 0.98` & `dir.y > 0.03` early-out | [gl.h](../src/gapi/gl.h), [compose.glsl](../src/shaders/compose.glsl), [water.glsl](../src/shaders/water.glsl), [sky.glsl](../src/shaders/sky.glsl) | `TYPE_ROOM` `uMaterial.z == 0.0` disables bump uniformly (used in reflections); `uContacts[0].w < 0.0` disables Contact AO uniformly |
| **Culling & Passes** | `AmbientCache::processQueue()` time-sliced to 1 probe/frame; `Frustum::isVisible()` p-vertex test; hoisted entity frustum culling in `renderEntity()` (`Controller::canFrustumCull()` opt-out for off-origin effects); `waterCache->setVisible()` gated by `checkPortal()` (+ camera water-plane proximity guard); `WaterCache` `drop()` AABB culling, `step()` max 2 substeps/frame, `GL_R8` (`FMT_LUMINANCE`) caustics, lightweight `Core::isReflection` pass; `hasAnyDynLight` O(1) early-out; `passShadow` skips `renderAdditive()` & blob shadows; `renderFlames()`/`renderLava()` room & frustum culling | [cache.h](../src/cache.h), [frustum.h](../src/frustum.h), [level.h](../src/level.h), [controller.h](../src/controller.h), [objects.h](../src/objects.h), [objects_tr1.h](../src/objects_tr1.h), [objects_tr2.h](../src/objects_tr2.h) | Subclasses rendering outside `animation.getBoundingBox()` (e.g. `Lightning`, `MuzzleFlash`, `FlareFlame`) must override `canFrustumCull() { return false; }` |
| **Animation & Collision** | `TR::AnimFrame::nextAngle()` sequential O(N) reader; direct half-angle quaternion `rotYXZ()` + `Basis[16]` stack in `Animation::getJoints()` (no per-joint `mat4::getRot()`); monotonic `frameIndex` in `Controller::updateJoints()`; `Enemy::collide()` checks `Controller::collide()` before 32-unit `walledFrom()` raymarch; `Lara::checkCollisions()` enemy range filter | [format.h](../src/format.h), [utils.h](../src/utils.h), [animation.h](../src/animation.h), [controller.h](../src/controller.h), [enemy.h](../src/enemy.h), [lara.h](../src/lara.h) | `nextAngle()` must advance both `cursorA`/`cursorB` even on overridden joints; `lerpAngle()` normalizes interpolated quats to prevent chain drift |
| **AI Pathfinding** | `ZoneCache::findPath()` checks zone match first, uses O(1) `visitedStamp` (no `memset`), binary min-heap (`O(E log V)`), fixed neighbor A* heuristic (`nb = boxes[index]`, `g + h`); `Enemy` `0.5s` retry cooldown (`failBox`/`failTimer`) on unreachable targets | [cache.h](../src/cache.h), [enemy.h](../src/enemy.h) | Cooldown resets immediately when the enemy's box or goal box changes |
| **Audio & Platform Loop** | `Delay::process()` branch wrap instead of `% delay`; `Reverberation::setRoomSize()` `lastSize` cache (removes 32× `powf`/frame); `PCM::decode()` block-loop decoding + `Escape::decode()` `res <= 0` chunk guard; `Sound::play()` constructs `Sample`/decoders outside `OS_LOCK`; dynamic `resultSize`/`bufferSize` growth; Win32 monotonic QPC + paired `timeBeginPeriod(1)`/`timeEndPeriod(1)` + cached `JOYCAPS` + `SwitchToThread()`; SDL2 monotonic `SDL_GetPerformanceCounter` + zero-copy `sndFill` + `SDL_Delay(0)` | [sound.h](../src/sound.h), [video.h](../src/video.h), [win/main.cpp](../src/platform/win/main.cpp), [sdl2/main.cpp](../src/platform/sdl2/main.cpp) | `Sample` constructor must not touch shared `Sound::` mixer globals since it runs unlocked; `PCM::decode()` must decode ≥ 1 input sample (`do..while`) whenever `count > 0` before EOF—returning `0` on non-multiple-of-step remainders (e.g. `logo.rpl` 735-sample odd chunks in `Video::Escape::decode()`) deadlocks `Sound::lock` |
| **Level Loading & Memory** | `Atlas::add()` O(1) open-addressed hash table, `Atlas::layout()` O(N) stable counting sort + flat `Node` arena pool (zero per-node heap alloc); `Atlas::makeNormalMap()` `uint8` height buffers (-75% peak RAM) + parallel luminance + border-split 3×3 blur; `loadHDTiles()` parallel `loadTile()` decode; `WaterCache::Item::init()` GPU `RT_CLEAR_COLOR` (avoids up-to-16 MB CPU zero buffer); `Noise::value()` power-of-2 bitmask; `MeshBuilder` `hasMidasHand` O(1) pre-check; fixed `LoadBMP` 2× over-allocation and `delete tileData` | [texture.h](../src/texture.h), [level.h](../src/level.h), [cache.h](../src/cache.h), [utils.h](../src/utils.h), [mesh.h](../src/mesh.h) | `Atlas::nodePoolCap` (`maxTiles * 4 + 16`) safely bounds max splits (`<= 4` per unique tile); `WaterCache::Item::init()` resets `clearColor` to `(0,0,0,0)` before clearing `data[0]` |

---

## 9. Debugging & Testing Procedures

- **Save file architecture** ([savegame.h](../src/savegame.h)):
  - `savegame.dat`: Current Position (checkpoint, one per game) and per-level Level Starts (auto-saved on level transition for Restart Level and stats). Legacy format preserved.
  - `savegame_01.dat` … `savegame_16.dat`: Player save slots, each containing one slot in the same format (`OLS2`, size, data). Loaded alongside `savegame.dat` in `saveSlots` tagged by `SaveSlot::user` (`1..16`). `getSaveSlot`, `removeSaveSlot`, and `writeSaveSlots` skip player slots so level completion never erases them. Older builds safely ignore these files and still read `savegame.dat`.
  - Saving to a user slot also rewrites Current Position so `9` (quickload) and `--load` always open the latest save. Startup reads `savegame.dat` followed by the 16 slot files (async on web).
  - Save screen (`PAGE_SAVEGAME`, opened by `5` or TR1 save crystal) shows the 16-slot list starting at `saveUserLast`, initialized with `lastKey = ACTION` so the opening keypress does not immediately save.
  - Passport page 0 (Load) displays `optLoadSlots` (Current Position + user slots); page 1 (New Game / Restart Level) displays `optLevelSlots` (`From the Start` / `Restart Level` on line 0, followed by level starts; acts directly if no level starts exist).
  - Lists longer than `OPTIONS_VISIBLE` (16) scroll centered on the selection. The up arrow is drawn via `UI::specOut(..., 80)` instead of `"["` because `textOut` treats `[` as a subtitle tag terminator (same fix applied to inventory page arrows).
- **Back up saves first**: Copy `%APPDATA%\OpenLara\tr2\savegame.dat` / `~/.openlara/tr2/savegame.dat` before testing, never modify without permission, and confirm with `cmp` afterward. Always isolate harness runs with a scratch `HOME`.
- **Temporary debug lines**: Tag standalone debug lines with `// DEBUG_TMP` and strip before commit/deploy via `sed -i '/DEBUG_TMP/d'` (macOS: `sed -i '' '/DEBUG_TMP/d'`). Never tag existing code lines; watch out for accidentally duplicating function headers when inserting at function entry.
- **Reproduction tools**:
  - CLI (Section 3): level file (`d01724f`), `--pos` (`aa16639`), `--activate` (`133a5b9`), `--give`, `--load`.
  - `stdout` buffering: use `stdbuf -oL` on Linux; inject a `setvbuf` dylib via `DYLD_INSERT_LIBRARIES` on macOS; Windows release writes unbuffered to `OpenLara.log`.
- **Control experiments**: Add a temporary env-var toggle to compare on vs. off on the same save across repeated runs (accounting for fixed-seed RNG drift from Section 8.4).
- **Authoritative references**: TR2 level rules live in `TOMBPC.DAT` (TRosettaStone Ch. 11: XOR-encrypted strings, `SecretSoundID`, `NoFloor`, `StartAnim`, `RemoveWeapons`/`RemoveAmmo`, `KillToComplete`, start items `>= 1000` vs. secret rewards `< 1000`). When TRosettaStone docs contradict TRX decompilation (e.g., entity 264 is `EarthquakeTR2`, not a dragon explosion emitter), follow the decompilation.
- **Test location pitfalls**:
  - Wrong room index in `--pos` places Lara inside a wall sector (traces stop immediately). Dump room bounds (`info.x/z`, `xSectors/zSectors`) and pick an interior sector.
  - Standing exactly on a 1024 sector boundary puts the gun muzzle in the adjacent wall sector — offset slightly inward.
  - Underwater, pass mid-water `y` rather than floor height so Lara does not embed in the floor.
  - Place Lara in a corridor sharing the enemy's zone so the enemy can approach.
  - Always pick starting positions from a floor dump (`ROOMGRID` marking `roomBelow != 255` as `v<room>`), never directly from entity coordinates.
- **Inventory cannot be driven by `networkInput`**: Simulate post-selection behavior by setting `usedItem` directly and test opening separately.
- **Splitting mixed diffs into logical commits**: Prefer applying `-U3` hunks to a temporary `git worktree` from the base commit and building every intermediate commit before pushing. (Using `-U0` via `stage_hunks.py` in the Appendix requires recalculating `+` line numbers for skipped pure-addition hunks; verify `git diff --cached -U2` and test-build every commit in a worktree.)
- **External input contamination**: Pressing keys in the game window during automated runs mixes user input into harness logs — rerun if an anomaly appears.

---

## 10. Per-Object Completion Checklist

- [ ] Verified original behavior (states, constants, triggers/exhaustion, death handling)
- [ ] Confirmed no TR1 regression or gated by version
- [ ] Used `randControl()` for probabilities and 30 fps scaling for per-frame constants
- [ ] Enforced bounds+radius collision rules and sector-based closed-door blocking
- [ ] Verified state across save/load (including mounted / in-progress states)
- [ ] Confirmed effect via on/off comparison on the same save
- [ ] Removed all `DEBUG_TMP` lines and verified original save files are untouched
- [ ] Built and deployed Windows exe (+ matching PDB) and Linux binary to TR1/TR2 folders
- [ ] Split commits logically with English messages citing root cause and original reference

---

## 11. Items Not Yet Verified in Play

Recorded as of 2026-10-28 (some items may already have been verified in subsequent playthroughs; remove items as verified or fixed):

- **Vehicles**: Snowmobile enemy run-overs, midair let-go explosion, save/load of inherited armed black snowmobile, boat re-verification
- **Bosses**: Save/load during Xian Warrior & Dragon fights, level end after dagger pull, Sphere of Doom translucency
- **Home Sweet Home**: Full interactive playthrough of intro & ending, burglar alarm playback, post-ending `END` FMV
- **2026-11-20 fixes**: Sliding out of *The Deck* sloped pit, driving snowmobile over *Tibetan Foothills* trapdoor bridge, snowball falling through cracked ice
- **2026-11-21 fixes**: *Barkhang Monastery* prayer wheel (3D floor pickup and inventory model)
- **2026-11-22 fixes**: Script-granted items on level transition (Seraph across Deck → Tibet → Monastery, Home Key, pistols after Offshore Rig and TR1 10B)
- **2026-11-24 fixes**: Save/load in wading/surface/swimming states, blocking steep uphill slopes while wading, swimming over steep submerged slopes, blocking water exit onto steep slopes (verified via harness in *Catacombs of the Talion* room 21; other shorelines untested)
- **2026-11-25 fixes**: Violent TR2 enemies attacking Lara anywhere in their zone (Bird Guardian verified in play; Yeti, Giant Spider, Shotgun Goon, Dragon, Snowmobile Mercenary, Rifle Mercenaries unverified)
- **Other**: Floating Islands abyss drop vs. original, Ice Palace lava bowl, spike ceiling hitting Lara, Yeti climbing, flare pickup visuals, secret music, Korean item names

Known intentional/remaining differences from the original are listed under "Known Differences" in [CHANGES.md](CHANGES.md).

---

## Appendix: Hunk-Level Staging Script

Run `python3 stage_hunks.py <file> list` to inspect `-U0` hunks, then `python3 stage_hunks.py <file> 0 3 5:0-32` to stage selected hunk indices (or line ranges of pure-addition hunks). Re-run `list` after each commit since hunk indices shift.

```python
import subprocess, sys, re
path = sys.argv[1]
diff = subprocess.run(['git', 'diff', '-U0', '--', path], capture_output=True, text=True).stdout
lines = diff.splitlines(keepends=True)
i = 0; head = []
while i < len(lines) and not lines[i].startswith('@@'):
    head.append(lines[i]); i += 1
hunks = []
while i < len(lines):
    h = [lines[i]]; i += 1
    while i < len(lines) and not lines[i].startswith('@@'):
        h.append(lines[i]); i += 1
    hunks.append(h)
if sys.argv[2] == 'list':
    for n, h in enumerate(hunks):
        print('== %d %s' % (n, h[0].strip()))
        for k, l in enumerate(h[1:]):
            print('   %3d %s' % (k, l.rstrip()[:110]))
    sys.exit()
out = []; delta = 0  # added minus removed lines of the hunks taken before, the new positions follow from it
for n, spec in sorted((int(x.split(':')[0]), x) for x in sys.argv[2:]):
    h = hunks[n]
    m = re.match(r'@@ -(\d+)(?:,(\d+))? \+(\d+)', h[0])
    old_start, old_count = int(m.group(1)), int(m.group(2) if m.group(2) is not None else 1)
    body = h[1:]
    if ':' in spec:
        a, b = map(int, spec.split(':')[1].split('-'))
        assert old_count == 0
        body = body[a:b + 1]
    removed = sum(1 for l in body if l.startswith('-'))
    added = sum(1 for l in body if l.startswith('+'))
    new_start = old_start + delta + (1 if old_count == 0 else 0) - (1 if added == 0 else 0)
    out.append('@@ -%d,%d +%d,%d @@\n' % (old_start, old_count, new_start, added))
    out += body
    delta += added - removed
r = subprocess.run(['git', 'apply', '--cached', '--unidiff-zero', '-'], input=''.join(head + out), text=True, capture_output=True)
print(path, 'staged' if r.returncode == 0 else 'FAILED ' + r.stderr)
```
