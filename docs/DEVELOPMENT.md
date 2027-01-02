# Development Guide

**English** | [한국어 (Korean)](DEVELOPMENT.ko.md)

Reference notes for developing, testing, and verifying this OpenLara fork (TR1, TR2 and TR3, all on `main`): builds and releases, launch options, test coordinates, test harness, crash analysis, lessons learned, and finalized gameplay/engine technical specifications. For the user-facing change summary, see [CHANGES.md](CHANGES.md).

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
| 12 | Finalized Gameplay & Engine Specifications (vs. Upstream `3b268ca`) |
| 13 | Standing Jump Teleporting to the Top of a Wall |
| Appendix | Hunk-Level Staging Script |

---

## 1. Working Principles

- **Branches**: TR1, TR2 and TR3 are all developed on `main`, and releases are cut from it. The former `tr3` branch was merged into `main` for `v2.0beta` and deleted (last commit `cae8f05`). A change to shared code is checked in all three games.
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
| Linux / WSL | `src/platform/sdl2/build.sh` (SDL2, GLES 3 with GLES 2 fallback; `build_debug.sh` for the debug build `OpenLara_debug`) | `src/platform/sdl2/OpenLara` |
| Web | `src/platform/web/build.sh [TR1 dir] [TR2 dir]` (Emscripten) | `src/platform/web/out/` |
| macOS | `src/platform/osx/build.sh` (`-d` debug, `-u` / `--universal` Apple Silicon + Intel) | `OpenLara.app` |

Running the Windows build from WSL:

```bash
rm -rf "$WINTMP/olbuild/src" && tar cf - src | tar xf - -C "$WINTMP/olbuild"     # WINTMP=/mnt/c/Users/<user>/AppData/Local/Temp
cd "$WINTMP" && /mnt/c/Windows/System32/cmd.exe /c '%TEMP%\olbuild\src\platform\win\build_msvc.bat'
```

- Invoke `cmd.exe` by full path (it may not be in WSL `PATH`).
- The batch script builds with `/Zi /DEBUG` to produce PDB symbols and signs the executable if the local `"OpenLara Local Build"` certificate is installed.
- **Local deployment**: Copy `OpenLara.exe`, `OpenLara.pdb`, and the Linux binary into the game folders and verify with `md5sum`. The same build goes to the TR1, TR2 and TR3 folders. The PDB must match the exact executable build so crash logs resolve function names and line numbers.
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
- **Order of a release**: Each job uploads with `gh release upload`, so the release has to exist before the tag is pushed. Test-build first (`gh workflow run release.yml --ref main`, no `tag`), create the release as a draft (`gh release create <tag> --draft --target main`, with `--prerelease` for a beta), push the tag from the tested commit, check that all 6 files are there, then publish (`gh release edit <tag> --draft=false`). A prerelease never becomes *Latest*.
- **macOS job cancelled with zero steps after about 15 minutes**: No runner was free, it is not a build error (seen several times in a row). Rerun that job only: `gh run rerun <run id> --failed`. If it keeps failing, the macOS archive of a test build whose `src` is the same can be taken from its artifacts (`gh run download <run id> -n macos`), renamed to the name of the release and uploaded. A later successful rerun replaces it (`--clobber`).
- **Green CI proves no shader**: Shaders compile at run time. Run the GLES build (`build_debug.sh` without `gl`) on a few levels of each game before a release, as the Linux archives are GLES builds.

---

## 3. CLI Options & Environment Variables

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

| Option | Meaning |
|---|---|
| First argument (`-l` on Linux, either in its debug build) | Level file to start directly |
| `--pos=room,x,y,z,angle` | Starting room, coordinates, and yaw in degrees (Windows, macOS and Linux debug) |
| `--give=item[,item...]` | Items added to inventory on start (Windows, macOS and Linux debug). Supports `KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, weapons `SHOTGUN` `MAGNUMS` `UZIS` `AUTOPISTOLS` `HARPOON` `M16` `GRENADE` (with one magazine), `MEDIKIT_SMALL` `MEDIKIT_BIG` `FLARES`, ammo `*_AMMO`, `LEADBAR`, or numeric type IDs (TR2 adds `1000`, e.g. `1140`). Repeating a name adds multiple (up to 31 entries). `NAME:N` tops up to `N` in inventory units (rounds for weapons, clips for ammo, count for flares; left unchanged if already `>= N`, format written by `F11`). Unknown names log `! --give: unknown item`. `ALL` grants every key 1–4, puzzle 1–4, quest 1–2 (plus lead bar in TR1) up to `max(placed in level, receptacles in level)` minus current inventory (`Lara::giveLevelItems`); counting receptacles also covers cross-level or script-granted items (Seraph, Home Key) |
| `--activate=index[,index...]` | Entity indices activated 1 second after level start (as `--pos`) |
| `--load` (`-s` on Linux) | Skips logos/intro and loads the latest save once the title menu opens: Current Position if present, else furthest level start, else last-used user slot; stays in menu if no save exists. Ignored if a level file is also passed |
| `-d dir`, `-f` (Linux) | Data directory, fullscreen (on an X11/Wayland desktop the default is a `1280×720` window; KMS/DRM is always fullscreen) |
| `--high-dpi` (Windows) | Enable high-DPI awareness |

| Environment Variable | Meaning |
|---|---|
| `OL_NORMAL_MAP=0` | Disable normal maps |
| `OL_BUMP=<strength>` | Normal map strength in place of `0.8` (`0` also turns off the stains) |
| `OL_FOG=<start>,<range>` | Distance fog in blocks (`OL_FOG=0` disables) |
| `OL_FOG_COLOR=<r>,<g>,<b>` | Fog RGB color (`0..1`) |
| `OL_TEXTURE_PACK_MIX=0..1` | How much of the picture of the pack shows in place of the original (`0`: the original) |
| `OL_DUMP_TEXTURES=1` | Dump level's original tiles to `texture/original/` and exit |
| `GALLIUM_DRIVER=llvmpipe` | (WSL / Mesa) Software renderer — **always use for automated tests (Section 5)** |

- **`--give` with saves**: Items are injected on Lara's first update (`Lara::update`, [lara.h](../src/lara.h)). Because the title level has no Lara, launching without a level file and loading a save from the menu injects `--give` items into the loaded level *after* the save restores inventory. Use this instead of editing save files when a player's save is missing a quest item (e.g., `OpenLara.exe --give=PUZZLE_4` for the Seraph in *Barkhang Monastery*).
- The Linux (SDL2) release build does not have `--pos`, `--give`, or `--activate` (`--load`/`-s` is supported); the debug build (`build_debug.sh`) does. Automated tests inject start positions via temporary environment-variable hooks (Section 5).
- **Reproducing a user save**: Copy the save into a scratch folder, override `HOME` to that folder, and launch with `--load` (no menu input or `LOADCP` hook needed).
- Save, config, and screenshot paths: Windows `%APPDATA%\OpenLara\tr1`, `tr2`, `tr3`; Linux `~/.openlara/tr1`, `tr2`, `tr3`; macOS `~/Library/Application Support/OpenLara/tr1`, `tr2`, `tr3`.
- Hotkeys: `F` FPS toggle (when unbound from gameplay controls; debug flipmap moved to `Shift+F`), `F12` screenshot (`screenshot_NNNN.jpg` in save folder; path logged).
- **`F11` position & inventory overlay** (toggle, all builds): Displays level file, room, XYZ, angle, HP, and inventory (excluding pistols) at top-left every frame (`Level::stateInfo`, `UI::renderHelp`). Each time it is toggled on, appends a reproducible CLI line (`<level> --pos=… --give=NAME:N,…`) to the log (`info: …`) and `<saveDir>/positions.txt` (ignored during FMVs/cutscenes). Doors, enemies, flipmaps, and hang/swim stances are not captured — use a save with `--load` when those matter. Underscores render as spaces because the bitmap font lacks `_`.
- `F11` also shows how the picture is drawn: window size, resolution scale and rendered size, the four qualities, stains, fog and VSync. Below is the **GPU time** in ms, the total and its parts (Scene, Water, Effects, Shadow, Reflection, Ambient, UI), the mean of 30 frames. `GPU_PART(...)` in `Level::renderPrepare` and `Level::renderView` marks where a part begins, `GAPI::GpuTimer` (`gapi/gl.h`) times it with `GL_TIME_ELAPSED` queries, read a few frames later so that the game never waits for them. They run only while `F11` is on, and only in desktop OpenGL builds (Windows, SDL2 `gl` debug); the lines are left out elsewhere. The GPU lowers its clock at a light load, so compare two settings only where the parts that did not change (Shadow, Reflection) take the same time.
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
- On GPUs without GLES 3 (Raspberry Pi 3 and earlier VideoCore IV `vc4`), SDL under KMS/DRM checks for an EGL config matching the requested GLES version during window creation (`"Can't window GBM/EGL surfaces on window creation."`). Both window and context creation now fall back to GLES 2 (`2fdbbbd`), the renderer checks `SDL_GL_CONTEXT_MAJOR_VERSION` to disable 3D textures (sky clouds). `libGLESv2` exports `glGetStringi` in a GLES 2 context too, where `GL_NUM_EXTENSIONS` is an error and the count stays 0: `extSupport` reads the one string of `GL_EXTENSIONS` then (every extension was missing before, so depth textures, NPOT and derivatives were off and the water stayed at low). RG textures and `glInvalidateFramebuffer` are of GLES 3 and off there, the float targets use the unsized `GL_RGBA`. To test it on a PC: `MESA_GLES_VERSION_OVERRIDE=2.0`, with `MESA_EXTENSION_OVERRIDE` taking away the float textures as on the VideoCore IV (its water stays at low). Initialization failures print the SDL error and exit cleanly.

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
| Health bar, subtitles, and `F` FPS vanish while a picked-up item is shown (2026-12-29) | `UI::setupInventoryShading` sets `Core::mProj` to a perspective of its own, and `UI::renderPickups` went back to that one instead of the UI projection, so the rest of the UI was drawn off the screen | `renderPickups` keeps the projection and restores it |

For the hybrid-graphics case, setting "Vulkan/OpenGL present method" for `OpenLara.exe` to "Prefer native" in NVIDIA Control Panel avoids the DXGI/D3D11 handoff.

---

## 7. Web Build Verification

```bash
source ~/emsdk/emsdk_env.sh
src/platform/web/build.sh <TR1 game dir> <TR2 game dir>
cd src/platform/web/out && python3 -m http.server 8765 --bind 127.0.0.1

# all three games: serve.py next to the built files
cp src/platform/web/serve.py src/platform/web/out/
python3 src/platform/web/out/serve.py --tr1 <dir> --tr2 <dir> --tr3 <dir> --port 8765
```

- URL: `http://127.0.0.1:8765/` (select level via `?level=level/2/WALL.TR2`). `build.sh` symlinks uppercase data files into `out/level/N` and `out/audio/N`.
- The web build downloads files asynchronously into its virtual filesystem. **Synchronous `Stream` opens fail if the file has not been preloaded.** The initial level is downloaded before calling `Game::init`; texture packs and HD Lara head textures are skipped in web builds for this reason.
- **Open Game Folder**: Copies selected files into IndexedDB `openlara-data` using `build.sh`'s canonical names (`level/N/UPPERCASE`, `audio/N/MAIN.SFX`, `audio/N/*.ogg`, `music/TrackNN.ogg` → `audio/N/track_NN.ogg`) and reloads. When opening a missing file (`osDownload`), the engine checks IndexedDB (`olReadLocal` → `local_file_read`) first before Emscripten cache and HTTP. It starts on the title of the first game it has (TR1, TR2, TR3). The game is told by the files in `DATA`: `.PHD` is TR1, `.TR2` is TR2, and TR3 if `JUNGLE`, `CRASH` or `RAPIDS` is among them.
- **TR3 on the web**: The music is one file, `audio/cdaudio.wad`, a table of 268-byte entries (name 260, size, offset) by track number. The page cuts it into `audio/3/track_NN.wav` as it keeps the files (`wadTracks`), `serve.py` reads a track out of it on request (`wad_track`). `cuts/*.TR2` go to `level/3/`, `pix/*.BMP` are served under the `.PNG` names the game asks for (`Texture::LoadDATA` goes by the content). `build.sh` links no TR3 data.
- **Saves on the web**: In the IndexedDB `db`, TR1 and TR2 share the names `savegame*.dat` as they always have, TR3 has its own under `tr3/` (`getSlotKey` in `main.cpp`, by the level the page starts with).
- The page names the release it stands for (title and the line at the bottom of `index.html`): change it with each release.
- Headless screenshots were captured via Chromium (`--headless=new --use-angle=swiftshader`) driven over CDP (`--screenshot` captures before loading finishes).
- Verified: titles of the three games, TR1 first level, TR2 *The Great Wall*, TR3 *Jungle*, *Madubu Gorge*, *Area 51*, *Antarctica* and a cutscene with its subtitles; the import of the TR2 and TR3 folders; a new game of TR3 from the title by keyboard; saves of TR1 and TR3 found again after a reload. Not yet verified: how the sound is heard, the speed on a real GPU, the end of a level, Firefox and Safari.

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
| Half of the body of an enemy at a closed door comes out on the other side | `checkPoint` looked at the box of the enemy only: where the box goes on behind the door, the test of its radius passed. With the centre stopped the arms, legs and head still came out | The sector of the door (`NO_BOX`) is tested too. At a shut door the enemy keeps back by the reach of its body in the current animation and those that may follow (`animReach`) plus `DOOR_GAP`, as far as there is room behind it. Walls are left as they were | `f232d12` |
| Targeting enemies behind closed doors | Sight trace stopped `512` units short and counted as visible | Trace accurately (`<= 32` step) | `a3acfc4` |
| Enemies behind doors push and hit Lara | Sphere collision ignores walls | Ignore contact when line between centers is blocked (`walledFrom`) | `c5a82f6` |
| Trap kills Lara from wrong distance (Great Wall spinning blade over ladder) | Mesh spheres larger than actual bounds | Run sphere check only when Lara is within trap bounds + radius (`Object_Collision`) | `cb98246`, `27f1982` |
| Pushback teleports Lara from under stage onto stage | Single push crossed sector boundary | Reject pushback into wall, high step, or low ceiling (`ItemPushLara`) | `da25ca3` |
| A jump straight up under a crumbling floor puts Lara into the wall and onto the ledge beyond (TR3 `SEWER`, `--pos=1,44544,2816,18535,180`) | `checkCollisions` pushed her out of the bounds of `TRAP_FLOOR` (246 sideways, over the edge of the sector), and `canPushTo` looked at pushes on the ground only | The falling block of the original has no collision to push with, only a floor to stand on: `TRAP_FLOOR` and `TRAP_BOARDS` are left out. `canPushTo` holds in the air as well (`ItemPushLara` makes no difference) | `1d10738` |
| Lara pulls up through a fence on the edge of a ledge and walks out through the one behind it (TR3 `ROOFS`, `--pos=86,37787,-16384,41438`) | Hanging, her body only touches the front of the fence, which is no overlap; the original tests her 4 into the wall (`LaraHangTest`). `checkCollisions()` tested the static meshes of her own room only: on the ledge she counts as in room 131, the fences belong to room 86 below | `hitStaticHang()` for the climb up; `checkCollisions()` takes the rooms around her as `hitStatic()` does (`getStaticRooms`, `overlapStatic`), with her height ducking or swimming, touching sides don't overlap, two meshes at one place push once, and none on a ladder. A scan of the floors of all 60 levels: 0.02% of the places are newly blocked, 0.2% in the level with the most | `f8b282f` |
| Down on a crate next to a wall or a fence Lara is stuck in it and no key moves her (TR3 `ANTARC`, `--pos=47,69499,-2816,77561,57`) | Solid static meshes are no floor, she falls into them and is pushed out by the nearest side. That side was behind the wall: `Collision` then takes the whole move of the frame back, her own steps with the push, every frame | `canPushOutTo()`: a push into a wall, up more than 512 or under a low ceiling is turned round (`push = -push`), as at the end of `GetCollisionInfo` of the original. A scan of the 4,168 solid meshes of 60 levels: those that can hold her for good went from 485 to 36, none newly lets her through | `7f16c80` |
| The trapdoors opened by the cleaning robot of TR3 *Thames Wharf* are not shown (room 72, heavy trigger at 25088,-2048,65024, camera 14) | A camera timer of 1 was taken for a single frame (`EPS`), as the timer of an item is. For a camera the original counts it in seconds like any other | `camera->timer = float(cam.timer)`. No camera of TR1 and TR2 has a timer of 1, in TR3 this one and camera 0 of `SEWER` do | `7c1ad93` |
| Secret 4 of TR3 *Thames Wharf* is out of reach: the running jump over the slope at 56320,-22272,45056 (room 0) lands 25 to 100 short of its top and Lara slides back | She slid as soon as she touched the slope. The original animates her once more as she lands (`lara_col_forwardjump`) and again before the collision of the run: two steps of 47 with forward held, the second one undone if the slope goes on up ahead | `landRun`, set by `getLandRun()`: the distance she runs before the slope is tested, with the half a frame of the jump the original lands past the slope on average. All at 144 fps, about 9 of 10 at 60, half at 30, where the take-off is up to a frame (47) short | `2c49e2a` |
| TR2 and TR3: an item 100 to 256 behind Lara is not picked up | `Limits::PICKUP` was the box of TR1 (z up to 100) for all the games, TR2 and TR3 have 256 there. They also leave her where she is if the floor of the place she steps to is more than 256 off or its ceiling is under 762 (`AlignLaraPosition`), TR1 does not test it | `Limits::PICKUP_TR2` chosen by `pickupLimit()`, `canStepTo()`. She steps to the first item only, the others are taken from there (`align` of `canPickup()`) | `aefeca0` |
| Lara stops halfway up a climbable wall over an opening a pushed block fills (TR3 `SEWER` room 110, `--pos=110,68508,-9194,85527,90` with block 213 pushed to 69120,85504) | The block only raised the floor of its sector by 1024, up to the ceiling: `testClimbUpPos()` took its top for a ledge without room. The original makes a wall of a sector whose floor meets the ceiling (`AlterFloorHeight`) | `Level::alterFloor()` for `Block` and `MovingBlock`: the ceiling is that of the rooms above, too (the one of the sector alone closes places open to the room above), and lowering takes the floor back from it, so blocks go up and down in any order (saves, `flipMap()`). The sector keeps its box, a creature walking in rose to `NO_FLOOR` without end: `canEnter()` refuses such a floor. 41 levels, 1728 pushes and pulls: same places as before | `226d098` |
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
| Two overlapping wolves run on the spot and never reach Lara (*Lost Valley*) | `overlapsEnemy` tested every enemy, so each of the two cancelled its move because of the other, every frame | Test only one side as the original does (enemies of a higher entity index); a symmetric stop rule deadlocks | `cd880db` |
| Selecting Gong Hammer in inventory does nothing | `checkInteraction` moved Lara to Gong origin when opening inventory, putting her out of range after selection | Restore position on probe paths; only move Lara when actually starting the action | `9ea9aed` |
| Lara treads water below the surface as if she were on it (TR3 *Coastal Village*, (33844, 256, 28030)) | Two faults. (1) `getWaterInfo` took the surface from the raw sector ceiling. Under a rock over the water the ceiling is split by a triangle and that height is 256 below the surface, so she "came up" there. (2) Nothing corrected her depth afterwards, so she swam on at it. A TR3 current pulling her down on the surface ended the same way | (1) `Level::getWaterSurface`: in TR3 add the triangle heights of the sector, as `GetMinimumCeiling` does; TR1 and TR2 keep the raw height, as their originals do. (2) 100 or more below the surface she dives (`LaraSurfaceCollision`). The check runs every frame in `getStateOnwater()`: placed after the move it missed a Lara loaded from a save and standing still. Random input in the water of all levels, as loaded and flipped (39,000 runs of 10 s for each version): swimming on the surface below it 1,403 → 0 in TR3, 0 → 0 in TR1 and TR2 | `e5b5682`, `f6577e4` |
| Lara stands on a steep slope in shallow water (TR3 *Coastal Village*, (33999, 508, 28811), slant 3/3) | Swimming into less than 512 of water she stands up, in the original too. There the collision of standing tests the slope next (`TestLaraSlide`); here `getStand()` returned `STAND_WADE` before its slide test | `Lara::isWadeSlide()`: wading in a state the original tests (standing, turning, stepping, walking, sliding) she slides, and swims on the surface once the water is deeper than 730. Wading itself is not tested, nor is a swamp. Random input in the water of all levels (25,050 runs of 10 s for each version): runs in which she stood on such a slope TR1 18 → 0, TR2 4 → 0, TR3 53 → 0 | `2fb41c5` |
| Lara swims down through the floor and out of the level | `Collision` pushes her aside from a wall without testing the floor there. It lifts her onto a floor just over her only, deeper under one nothing stopped her. With the swim key held, the slide above ends in a jump back into the water and led to it in 88 of 400 runs (23 before the slide) | `Lara::keepOverFloor()`: as in `LaraSwimCollision`, lift her up to half the height she takes at her pitch, else put her back where she was. The same 400 runs: 0. Runs ending more than 300 under a floor in all levels: TR1 117 → 2, TR2 100 → 60, TR3 163 → 100; the remaining ones were not analysed | `91477de` |
| Lara hanging on a climbable wall does not move to one side (TR3 *Crash Site*, (52223, -1326, 56220), to the left) | Hanging, her velocity follows the slope of the floor ahead. On a climbable wall that is the top of the wall, here some 3,000 over her hands. Going up that slope her vertical speed was -1.9, and `testLadderHang()` refuses any rising Lara before it looks at the wall | `moveLadderHang()` moves her level along the wall, as the original, which keeps her fallspeed at 0 while she hangs. The test stays for a wall caught in a jump. Moves of 4 s to both sides, old against new: TR1 has no climbable wall, 25,876 on ledges identical; TR2 1,688 on such walls with no change over 60 units; TR3 1,918, 12 of them go further (*Crash Site*, *Madubu Gorge*, *Antarctica*), none less far | `8c22f74` |
| Lara catches a climbable wall higher than in the original when she jumps at it (256, at times 512) | She took the wall as soon as she stopped rising and her hands went up to the grid line **above** them | As `Lara_TestEdgeCatch`: only falling, the line the hands pass in the next 1/30 s. A line within some 4 units of the top of the jump goes by between two frames of the original, `velocity.y > GRAVITY + 1` skips it at any frame rate | `07dfd9b` |
| Lara hanging on a ledge does not shimmy onto a gentle slope (TR3 *Madubu Gorge*, (68507, -21805, 39012), to the left) | The slope along the wall is worked out with `cosf`/`sinf` of her angle: a slope of `1` with `-3` across it came out as `1.0000002`, over the limit of `1.0`, but only facing some ways | A limit on whole numbers goes between them (`1.5`), never on one of them, when the value comes from floats. In the levels of the three games the shimmy only gets longer | `0a383f0` |
| A game saved in the doorway of an open door drops Lara from the sky to her death (TR3, door 33, (56562, -1024, 67418)) | A door is made shut and turns its sectors into walls. Loading restored its state, the sectors only in its first update. Lara, updated before it, was put on the floor of a wall (-32512) and fell from there once the door let go. TR1 and TR2 put her back as the sector has no box; TR3 does not, its steep slopes have none either | `Door::setSaveData()` opens or shuts the sectors by the restored state at once. The original updates Lara after the objects. All doors, loaded open with Lara in the doorway: TR3 455 of 455 thrown up → 0 by a door (1 steps off a slope as she does without loading), TR1 344 and TR2 464 none before or after. Doors saved at every seventh frame of opening and shutting come back as they were, but for one frame at the turn of a few | `0f6d49e` |
| Lara stops halfway up a ladder (TR3 *High Security Compound*, room 92) | `getFloor()` added the tilt in the floor data of a wall sector to `NO_FLOOR`, so the wall over her hands looked like a ledge with no room on it | A wall has no floor, whatever tilt it has: `Lara::getClimbFloor()` returns `CLIMB_NO_HEIGHT` once the lowest sector is `NO_FLOOR`, as the original and as the ceiling test did already | `f438b64` |
| Lara ducking in a low passage is pushed out by the raised door over her (TR3 *Area 51*, room 12) | The door was tested with her standing height | Skip what is over her while she ducks or crawls (`isCrouchState()`, `LARA_HEIGHT_DUCK`) | `ba09263` |
| Lara crawls onto a steep slope in a low passage and is stuck there sliding (TR3 *Area 51*, `--pos=132,37365,6912,58722,4`) | Only the step at 100 ahead counted (up to 127), so the foot of the slope let her on. A slide needs her standing height (762) and the passage is 512 high: every way is blocked, and she never leaves the slope | As `lara_col_all4s` / `lara_col_crawl` of the original: a steep slope is a wall going up (`slopesAreWalls`, until then for wading only) and a pit going down (`slopesArePits`), in `move()` and `testCrawl()` | `9703725` |

### 8.3 States, Animations & Triggers

| Case | Cause | Guideline | Commit |
|---|---|---|---|
| TR3 zipline: handle descends first while Lara hangs in midair for seconds before moving | Reused TR2 IDs (grab 215, drop 217), whereas in TR3 215 is riding (state 70) so she hung waiting for the handle's 65-frame grab, and 217 is crouch | TR3 zipline anims are shifted down by 1 (grab 214, ride 215, drop 216; `animZiplineGrab` / `animZiplineFall`). Always verify animation state numbers in TR3 level data before reusing TR2 IDs | `c96a3be` |
| TR3 thin ledge (low ceiling ahead) grab: Lara can freeze in monkey-hang stance | Reused TR2 swing-in anim 150, which in TR3 is a slow 155-frame swing ending in monkey-hang state (75) with no handler; TR3 has no TR2 fast swing-in (330 in TRX is custom) | Per TR3 original (`Lara_TestHangSwingIn`): use 150 only when 256 ahead floor is below feet, ceiling > 400 above, and `y - ceiling - 819 > -72`, else normal grab 96. Treat state 75 as ledge hang when no monkey ceiling (`isHangState`). Check TRX `catalog_lara_anims.csv` and level data before reusing anim IDs | `dbea476` |
| TR3 crawlspace ledges: cannot pull up into crawlspace from hang or drop back from crawl into hang | States 87 (hang→crouch) and 88 (crawl→hang) were defined without transition logic | Per TRX `col/climb.c` & `col/crouch.c`: state 87 triggers on Forward or Duck when ledge is 650–850 above feet, front/side clearance >= 506, and no static mesh (normal pull-up takes priority if standing height fits). State 88 triggers on Back+Action from crawl idle when rear drop > 768 and ceiling/statics clear (align to axis, 225 from edge; anim 302 loops so code grabs the ledge). Keep `STAND_HANG` during 87/88 and compute `keepDucked` on the first frame after 87 so Lara stays ducked | `5c8ed2b` |
| TR3 cannot pick up items while crouched or paused on all fours | `checkInteraction` only allowed standing, water surface, and push-ready states; pickup frame was hardcoded to 40, past the 40-frame (0–39) crouch pickup anim (291) | Per TRX `objects/general/pickup.c`: same bounds (±256, z −256..100). From crawl idle, Action transitions to crouch (state 71) then crouch pickup (291), collecting at frame 20 (same for crawl pickup 292). Verify actual pickups in the harness rather than assuming from guard checks | `ecc0ab1` |
| TR3 monkey swing (overhead climbable ceiling) | `FloorData::MONKEY` was ignored in `controller.h`, `STATE_MONKEY_HANG` (75) is shared with thin-ledge swing-in, and `getStateAir` returned early when no front wall was found | Parse `FloorData::MONKEY` into `FloorInfo::monkey` (both `sBelow` and `sAbove`); separate thin-ledge hang (`isHangState`: `!onMonkey`) from overhead monkey swing (`inMonkey()`); run `testMonkeyGrab()` even when `c.side != Collision::FRONT`; align Y to `ceiling + getMonkeyHangOffset()` (from anim 234 frame 0); drop with `canSetState(STATE_FALL)` fallback to `ANIM_FALL_HANG` | `6cf4e41` |
| TR3 monkey swing: the camera is up close behind Lara, little is seen of the place | The camera looks at a point 256 above 3/4 of her height. With her hands on the ceiling that point is in it, and the way back from there is cut short: 837 (median) of the 1536 set. A longer distance alone changes nothing | `Camera::getViewPoint()` leaves out the 256 while `Lara::isUnderCeiling()` (as in the original, whose chase camera has none), and moving sideways or turning is seen from 10° below. Grab, wait, swing, sideways, turn and drop at 1,320 places of 15 levels (median distance): waiting 626 → 1528, swinging 796 → 1574, sideways 965 → 1535, turning 964 → 1534; the camera is never in a wall. Not taken over: the original looks from 60° above while she waits and 10° above while she swings, the ceiling brings the camera close again | `a457f57` |
| TR3 alarm lamp (*Crash Site*, the switch at (52736, -256, 50688)) only blinks white: no sound, no lamp, no turning light. The other lights of TR3 act as each other | `DynamicLight` was a guess: `LIGHT_1` a blinking light, `LIGHT_2` (a flickering tube) and `LIGHT_4` (a pulsing amber light) swapped, `LIGHT_5` red. `getModelIndex()` hid the models of all of them | As `objlight.cpp` of the original. `LIGHT_1` turns 16° a frame, rings (sound 208) every 32 frames, and lights the wall it points at and the place around it; a room shows one dynamic light only, that on the wall comes first. Only its model is seen. In *Area 51* it waits for a laser (`SecurityLaser::triggerSecurityAlarm()`) and stops after 1,800 frames. `LIGHT_2`, `LIGHT_4` and `LIGHT_5` (white flash, 3 of 64 frames) follow the original too. All lights placed in 13 levels checked | `2d8e43d` |
| TR3 *Crash Site*: the raptor emitters send one raptor that never moves, then none | The raptor was marked active before `activate()`, which then did nothing, and it stayed the free one of the three; the timer of the trigger ran out as seconds, but here it is the number of raptors to send | Take a raptor off the list (`deactivate(true)`) before `activate()`; don't call `isActive()` where the timer of an item is a count. Emitters spent in an older save stay spent | `0b9d728` |
| TR3 *Madubu Gorge*: Lara catches fire in the rapids | The floor of the rapids has the lava function, what it does comes from the script of the level (`GF_DeathTile` of tomb3: lava, rapids or electric) | `TR::Level::getDeathTile()` gives `HIT_RAPIDS` in `RAPIDS`: animation 25 of the vehicle model. She sinks 128 and not the 384 of the original, the opaque surface hid all of her. In `NEVADA`, `OFFICE` and `AREA51` it gives `HIT_ELECTRIC`, as the electric fences do (`electric_fx.h`). `HIT_LIGHTNING` took any attacker for the `Lightning` of TR1 (the fences read a flag of it out of their own memory), it checks the type now | - |
| TR3 *Madubu Gorge*: strips of lava between the rapids and the calm water (water quality high) | The lava surface is drawn over every water sector with the lava function on its floor (`initLava`), the rapids have the same function | `getDeathTile()` moved to `TR::Level`, `isLavaFloor` is false in the levels whose deadly floor is no lava. 11 water rooms of `RAPIDS` had it, no other level of TR3 | - |
| TR3 lizard men (`RAPIDS`, `TRIBOSS`) circle below Lara, their gas takes health | `LizardMan` had the step of a walker (256) and no climbing. The original has a step of 1024 and `CreatureVault`, its gas is a fire that adds 4 to the poison a tick within 350 | `stepHeight`/`dropHeight` 1024, `vaultTo` with the animations 27..30. `LizardMan::Cloud` flies 20 ticks and calls `addPoison`. `aimGas` turns it to Lara on the spot (`turn()` does nothing at speed 0, the gas went past her). No gas once the poison is 256, unless the box of Lara is closed to the creatures (`canGas`) | - |
| TR3 `TRIBOSS`: the lizard man summoned by Puna stands still | `summonLizardMan` set `flags.state` to active before `activate()`, which then returns at once: it never got into the list of the active controllers. `flags.active` was not set either, `Character::update` moves nothing without it. The summon was kept in a static that no save held | Only `flags.active` is set before `activate()`. Puna takes the state of the lizard man itself for "summoned", so it holds after loading a game | - |
| TR3 `TRIBOSS`: the lizard man runs on the spot in the pit, Puna stays behind his shield for good | The floor of the rim is split on its diagonal, one half is open to the room below. The box of the sector covers both halves, the sector below has none, so `Enemy::canEnter` let a creature walk onto the open half and it sank to where it can go nowhere (4 and 5 falls in 45 s of a test, none now) | `getFloorInfo` sets `FloorInfo::hole` on the open half (`isSplitPortal`) when the sector below has no box, `canEnter` refuses it to a creature on the ground. A game saved with him in the pit still has him there, he can be shot from the rim | `64b7cbd` |
| TR3 `TRIBOSS`: after loading a game Puna doesn't attack until Lara comes near, no sign of the shield when it is shot | The original saves `bossdata`, here `attackFlag` and the counts were lost. `hit()` made only a ricochet, the original lights the points of `TribeBossShield` next to the hit | `getSaveData` keeps the fight in `extra.monkey`. `Character::onDeflect` gets the point a deflected bullet hits: `Puna::lightShield` lights it and the four points around, brighter for a stronger weapon, `renderShield` draws them. Faint and short with the pistols, as in the original. Puna doesn't bleed | `57aca19` |
| TR3 `TRIBOSS`: the lightning of Puna is a blur, not the sharp one of the original | It was a row of 32 of the soft smoke sprites. `TriggerElectricBeam` draws two ribbons of flat color of 8 to 24 parts, bent by the electricity points, each joint of a random brightness, others each tick | `Puna::setBeam` makes the ribbons in the tick of the AI, `renderBeam` draws them with `addDynQuadFX`. The one that summons is half as wide and starts at joint 14, the hand. The arcs of the mask (`TriggerTribeBossHeadElectricity`) take `ElectricFX::addArc`, shared with the death of Lara. Dark specks in the ribbons are of llvmpipe only (anisotropic filter with the same texture coordinates at all the corners) | `affc2e2` |
| TR3 `ANTARC`: Lara can't get on the boat | `mountBoat` took the model `LARA_BOAT` of TR2, which no level of TR3 has: the animations of the vehicle of a level are all in slot 11 (`LARA_UPV`) there | `LARA_UPV` in TR3. `SpeedBoat::isRubber` has the speeds of `boat.cpp` (110, slow 36, fast 185) and turns the propeller (mesh 2) | - |
| TR3 `ANTARC`: the boat goes through a slanted ice wall and sinks to the bottom | `Level::getSector` went to the room below by the height of the sector, in a sector split in triangles it may be over the one of the half open to the water. The boat 5 above the water was put in the room of the water, whose walls are elsewhere | `getSectorMaxFloor` and `getSectorMinCeiling` (`GetMaximumFloor`, `GetMinimumCeiling` of the original), TR3 only. Compared at 38 million points of 21 levels: 52 thousand differ, no new result is worse | - |
| TR3: a game saved in the kayak drowns Lara | The rides are not saved, she was put on her feet where the kayak was | `spec.kayak` of the save of Lara keeps the entity + 1 (0 in the older saves), her velocity the speed, the fall and the turn. `Lara::restoreKayak` seats her once all the items are read. On the other vehicles she still stands beside or on them after loading | - |
| TR3: spikes do nothing to the kayak, icicles kill her in it, crocodiles bite her | The traps tested Lara as if she stood there. In the original only `KayakToBaddieCollision` does | `touchLara` finds nothing in the kayak (`inKayak`), `Kayak::hitTraps` takes 5 a tick by the box of the hull and 256 around it. `Alligator` bites by touch only, once a snap, and never on a vehicle | - |
| TR3: crystals and spikes hidden until their trigger are there from the start | Their constructors call `activate()`, which clears `flags.invisible` | The flag is put back, `update` shows them when all their bits are set (`flags.unused`: the crystal has been shown) | - |
| TR3 *Madubu Gorge*: `KILL_ALL_TRIGGERS` does nothing | It was a dummy | `KillAllTriggers`: the active creatures go, the falls, flames, blades and dart emitters switch off. Only in `RAPIDS` and `TRIBOSS` (there it ends the earthquake too). `SHORE` and `TEMPLE` have some too, not done: the original removes every active item, which is untested there | - |
| TR3: the bonus level `STPAUL` is never reached, and its end stops the game | `loadNextLevel()` went from the end level `CHAMBER` to the title always, and from `STPAUL` to `level.id + 1`, the title of TR4. The secrets of a finished level were not kept either: `saveGame(..., updateStats)` wrote the level number only | `isBonusLevelOpen()` adds up the secrets of the level start slots, all but one are enough as in the original (`GameStats`); `STPAUL` goes to the title. A level start doesn't read the stats of its slot, so they don't come back when it is played again, its end replaces them. The whole chain of levels run by the harness: 60 and 59 secrets lead to `STPAUL`, 58 to the title, after a restart too | `5a0cb50` |
| TR3 *Thames Wharf*: the propellers of the tunnel (`--pos=76,26088,-568,54585`) never slow down | They are turned off by a one-shot trigger on the way to them (room 76): `PropellerControl` stops a fan with `IFL_INVISIBLE`, the name there of the one-shot flag. `TR3Fan` tested `flags.invisible`, another one | `TR3Fan` tests `flags.once`, as `TrapPropeller` of TR2 does. Off, these two go on turning at 3/8 of their speed (the animation of state 1 loops), harmless; those of `TOWER` and `CHAMBER` come to a stop | `b932791` |
| TR3 *Thames Wharf*: the cleaning robot and a block on the move go through each other | A moving block lowers its floor, so its sectors look free to the robot; the original marks them, and those of the robot, with `FLOOR_INFO::stopper` | `Controller::isTaken()` asks the blocks and the robot for the sectors they take (`isTaking`), by where they are, so nothing is saved: `Block::doMove()` and `CleanerRobot::isFree()` test it | `ca7027e` |
| TR3 *Thames Wharf*: Lara presses a button through its glass cover (room 70, button 78 under cover 79) | The animated props (`ANIMATING_1`..`6`) had no collision, the original gives them `ObjectCollision` | `AnimatingObject::isCollider()`, `Lara::pushOutOf()` with the bounds of the original: her height against that of the prop, so an open cover above her head lets her in | `565ba54` |
| TR3: Lara's steps are hardly heard | The volume curve of TR1 takes the more off the quieter a sound is (a step was 8 dB under the original at 15 of 20, one in mud 15 dB), and the fall off over 8 sectors counted from the camera | `Sound::TR3`: `getGain()` is `CalcVolume` of the original (24 dB from the bottom to the full volume, the last bit fades out), `getFallOff()` the one of `SoundEffect` with the range of the sound, heard from a point ahead of the camera | `23a927e` |
| TR3 *Madubu Gorge*: paddling gives the kayak no speed, the rapids barely move it | `updateKayak` compared the frame of the animation with itself, so no stroke ever counted. `applyCurrent` had the speed of the sink times 64, the original has 1024. Once it was fast, the kayak got into the walls and jumped to the height of a sector with no floor: only its middle was tested. The deadly floor killed Lara when the height she sits at was the height of the floor | `Kayak::trackFrame` / `passedFrame` keep the frames between two updates, the strokes and the steering follow `KayakUserInput` of tomb3. `Kayak::step` is `KayakToBackground`: eight points of the hull, `doShift` out of the wall. `checkTrigger` leaves out the deadly floor in the kayak. The paddle is a part of the right hand of the `LARA_UPV` model: while `Kayak::paddle` is set `Lara::render` draws that hand in place of hers and hides her legs | - |
| TR3 *Madubu Gorge*: the paddle has no blades, only a shaft | The blades are cut out of a transparent texture. The transparent pass skipped Lara, as her own body has no such faces, and all she holds with her | Ask `Controller::hasGeometry()` whether an object has something to draw in a pass, never the geometry of its own model. What an object draws besides its model and `layers` goes into its override (`Lara::hasGeometry`) | `a2c358b` |
| TR3 *Madubu Gorge*: a drop down the rapids in the kayak costs no health | `Kayak::step` asked for `trueWater`, but most of the rapids are a floor with a picture of water, no water room. `KayakControl` takes any surface | (speed of the fall - 160) * 8 on water and floor alike, only the ripples need water. A bump into a wall takes speed, never health, in the original too | `8f3a4ef` |
| TR3 *Madubu Gorge*: the water that falls from a ceiling into a pool throws up no spray | It is no `WATERFALL` item but faces of the room, and the original makes its mist only from the items, so it has none there either. `RapidsMist` leaves the surface of a pool out, so the bottom of the fall counted as a shore. 52 such edges in 7 rooms | `addPoolCrests` finds the pool under a fall (`isOverPool`) and makes a crest of the edge: a thin band and 4 puffs a face, to both sides of a see-through fall. The light has a minimum (`RAPIDS_POOL_LIGHT`), a dark room hid it. The puffs are drawn closer to the eye in the same place on the screen, the wall behind a fall cut them. `updateDrops` drops water along the edge into the simulation of the surface, the waves run out over the pool (at most 4 drops a tick, falls within 10 sectors). Water quality high only | `a9587a2` |
| TR3 *Madubu Gorge*: the column of water in the same room is a grey haze without threads | `initAcross` fits the place along a fall (`Point::across`) to the edges of all its faces. The faces of a column go all the way around, they pull each point both ways and the place comes out the same everywhere | Falls whose fit is under a half of the real width (this one 0.24, the others 0.95 or more) take a slanted projection, x + 0.75 z from a point of the fall (the vertex holds 65534 at most). The foot of a see-through fall has a least light (`RAPIDS_POOL_FALL`), its top the light of the water over it | `a9587a2` |
| TR3 raptor / compsognathus freezes on its first death frame | `getStateDeath` checked `state == STATE_DEATH`, but the death animations carry another state in the level data (compy anim 6 is state 0, raptor 9/10), so the death animation restarted every frame; the original sets `current_anim_state` itself | Detect death by **animation index** (as `Cobra`), and dump each enemy's death animation states per level before relying on the state (all other TR3 enemies were checked to match) | `9639ab3`, `4b669f0` |
| TR3 creatures turn ~30× too slowly (raptor running past Lara, circling) | The original `maximum_turn` is per frame in TR angle units (`546` = 3°/frame), while `turn()` takes radians per second | Multiply per-frame degrees by 30 (`N * DEG2RAD * 30`) | `3c71565` |
| TR3 raptor keeps running into a gap it cannot pass | Original pursuit with no fallback | Optional `Enemy::detours`: no progress to the waypoint for 3 s → pick a random box of its zone 2048–8192 away, farther from Lara, whose path avoids the blocked box, for up to 5 s | `e659ec3` |
| TR3 soldier crash after the raptors died | `ArmySMG::chooseTarget` returned no target | Fall back to Lara as a target but keep peace (`hasEnemy`) unless she hurt a soldier, as in `ArmySMGControl` | `3259e95` |
| TR3 T-Rex sniffs forever in front of Lara | The goal chosen on the loop's first frame was overwritten by returning the state on later frames | Keep the goal for the loop (`sniffNext`), as the original goal state persists | `159c269` |
| TR3 Lara's steps on grass sound like gravel; no plain step | The step sound command (`SFX_LARA_FEET`, 0) was replaced by a material sound from a table out of order (grass → 290 gravel), and the step effect 32 was ignored | As in `AddFootprint`: keep the plain step, and on effect 32 play `288 + footsounds[material]` for the floor under the foot (`0x4000` = left foot), none for materials 5, 6, 9, 11. Check sound ids against tomb3 `sound.h` | `3d49a20` |
| TR3 stinger ("ba-bam") replays at every move on a soundtrack trigger | TR2/TR3 played the track whenever any trigger bit was on; once the track ended (ambient back) the trigger started it again | TR3 `TriggerNormalCDTrack`: skip when the track's flags already hold all the trigger's code bits (one-shot included), whatever the trigger type; atmosphere tracks stay separate | `71650ec` |
| TR3 *Coastal Village* spike pit holds no danger | The floor spikes animated only with all their code bits on; the level starts them on, which the load turns into reversed with no bits, so they lay at their first frame, sunk in the floor of the pit | Test `isActive()` as `SpikeControl` tests `TriggerActive`: never compare the code bits to `ACTIVE` by hand (their animation rises once and stays on its last frame) | `e4ab8e9` |
| A black shield stands in the dark raptor niche of TR3 Crash Site | The raptor emitter has a placeholder model in the level, which the original never draws (`DrawDummyItem`), as the wasp emitter and the earthquake | List those objects in `TR::Entity::isDummy` (with the dart emitter) and skip them in `renderEntity`, rather than a `render` override for each | `d340336` |
| TR3 *Crash Site*: Lara is locked in the three-switch room once she has the key | A one-shot trigger that shut the door spent it (`flags.once`) for its switches too | TR3 spends the one-shot switches and antitriggers of an item on their own: `Controller::onceSpent` (`ONCE_SWITCH`, `ONCE_ANTI`), `flags.once` for the other triggers | `0aa183f` |
| TR3 *Crash Site*: the exit walls never break | A blast looked for them (and the hanging raptor) among the active objects (`Controller::first`), and an unbroken window isn't active | Look for objects that wait inactive among the entities of the level (`entitiesBaseCount`) | `499451e` |
| TR3: Lara never gets off the mounted gun | The getting-off animation goes on into the getting-on one, so `animation.isEnded` was never seen | Test for the state left (`STATE_GETOFF`) as well as `isEnded` when an animation has a next one | `499451e` |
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
| Turning the wheel over the spike pit of TR3 *Coastal Village* shows the shelves closing for one frame only | The wheel fired its trigger as it began to turn, in Lara's special animation; the camera falls back to `FOLLOW` unless the trigger is tested again each frame, and nothing tests it in a special animation | Fire it as any switch once the wheel has turned and Lara stands again (the original `LaraAboveWater` tests no trigger in a special animation, `SwitchTrigger` waits for the switch to stop) | `b2cf9dd` |
| TR2 airlock: the wheel moves back alone and a bare door stands until Lara lets go | The TR2 airlock and the TR3 wheel shared one type (`WHEEL_KNOB`), so the TR3 fix also held back the airlock door | Two types as the original: `AIRLOCK_SWITCH` (`O_SWITCH_TYPE_AIRLOCK`, fires as the wheel leaves its first state) and `WHEEL_SWITCH` (`O_SWITCH_TYPE_WHEEL`, fires as any switch); check TRX for which object a shared OpenLara type really is | `874dd4e` |
| Fires hurt Lara through a floor or from far above her (a TR3 floor fire under the shelf of *Coastal Village*) | Contact was a sphere (or the rising puffs) against her body box | Every fire uses `Controller::nearPoint` (the original `Lara_IsNearItem`): distance across, and the fire between the top of her box and 100 under her feet; damage and ignition a frame at a time with the original numbers (`flame.c`, `missile.c`, `ember.c` in TRX) | |
| The keys of TR2 hang beside their holes (*Wreck of the Maria Doria*, 58 too low and 95 out of the wall) | `KeyItemInv::updatePose()` marks its joints as done for the frame with `Core::stats.frame`; since `2fe0167` `updateJoints()` tests `Core::stats.frameIndex`, so it posed the key again and added the frame of the inventory model | Mark `jointsFrame` with `stats.frameIndex`, as anything that sets `joints` itself must. All 30 keyholes of TR2 with a key model were off, now they match the pose of `initPose()` | `b86d448` |
| The rapids and waterfalls of TR3 look like stone with cracks, with black dashes along the faces | The normal map (relief of the surfaces) is made of the texture: the dark streaks of the water became grooves, and its bumps stand out at the edges of the texture | `renderRoomGeometry` draws the animated faces of TR3 with a relief of 0. TR1 and TR2 are unchanged | `2904aa7` |
| The security lasers of TR3 *Area 51* and *High Security Compound* hurt Lara unseen | Their `render` was never called for a sprite entity, and the beam ended at the last whole step before the wall | `SecurityLaser::renderBeams()`, called by the level apart from the items (additive, `transp` 2). `traceBeamEnd()` halves its step down to the wall, for the damage too. `render` is empty, as some have a black arrow for a model that only marks them in the editor. The time of the trigger is the number of beams, so `--activate` gives one beam only | `51a414f` |
| A green beam of TR3 *Area 51* ends at a raised floor, another is missing, yet Lara trips near the step (`--pos=75,18623,5120,52244,77 --activate=130,131`) | The beams lie at the very height of the floor (4864). `isBlocked()` takes `y >= floor` for blocked: the beam ended at the step, or had no length where it starts on such a floor. The touch was tested with 24 around the beam, so its end reached her on the step | `SecurityLaser::isBeamBlocked()`: only a floor above the beam or a ceiling under it stops it (`zLOS` / `xLOS` of the original). `getBeam()` tests her as `LaraOnLOS`: no width, strictly between the top and the bottom of her box, whose sides are swapped by the quarter she faces. Running, her feet are above a beam on the floor; walking, they touch it. The beam ends at her, as in the original | `c1bb156` |
| The rocket of TR3 *Area 51* hangs in the air over the launch pad after its launch (room 50). A game saved during the launch lights it anew up there | `Area51Rocket` only called `deactivate()` at the end, which leaves it drawn. How far the launch is was not saved | `flags.invisible` at the end (`KillItem` of the original, about 4 seconds after it stops at its height), set by `setSaveData()` too for a game saved after the launch. `getSaveData()` keeps the timer, the blast, the speed and the two flags in `extra.ride`. The launch: `--pos=75,13700,4864,54350,90 --activate=70` (the blast kills Lara anywhere at x above 14336) | `7a79ef8` |
| The bat swarms of TR3 (*Madubu Gorge*, *Aldwych*, *All Hallows*) are never seen | The emitter has no model, so `renderEntity` skipped it. The bats flew four times too fast as well | `BatSwarm::renderBats()`, called by the level (`transp` 1): a body and two beating wings from sprite 12 of `MISC_SPRITES`. They move in 30 Hz ticks, drawn in between, by a quarter of `speed` a tick. An object with neither model nor sprite has to be drawn by the level | `cae8f05` |
| TR3 *Aldwych*: a diver hangs in the air | The `TR3_FAN` of that level is a diver sitting on a ledge, who dives off as the fan "slows down"; the animation ends in the air | `TR3Fan::hideDiver()` with the last frame, in `setSaveData()` too for the games saved before | `534f25c` |
| TR3 *City*: Sophia vanishes before the rings of her end are done, and a dummy stands in the level | Her death animation has a kill command, which removed her at once. `ELECTRIC_FILER` has a placeholder model | `BossTR3::deactivate()` ignores the command until `exploded`, then clears rings, balls and bolts (`onExploded()`). `ELECTRIC_FILER` is in `isDummy` | `c698f1c` |
| TR3 underwater propeller: large bubbles and mist, air that fills up under water | The bubbles were drawn at the raw size of their sprite; the air was refilled for every ride | `Bubble::render()` grows from 6–12 to 3.5 times that in 4.2 s (TR3 only), the mist is half as large. No refill on `HYDRO_PROPELLER`; no weapon or flare in a vehicle (`inVehicle()`) | `56f4d7e` |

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
| Enemies wading into shallow water (TR3 Crash Site swamp) give up on Lara and stay trapped | The box was read at the feet, inside the water room, whose boxes form a zone of their own apart from the ground around | As in `Creature_Animate`, read the sector at the **top of the body** (`pos.y + bounds.min.y`), climbing through `roomAbove` (`Enemy::bodyBox`), out of water rooms only (see the next row). Climb half-open (diagonally split) ceiling portals too: sampling one point made the T-Rex running along the diagonal flip between the ground and water zones and freeze at the swamp edge | `666a90f` |
| The T-Rex of TR3 Crash Site runs on the spot for good on a block (sector 34304, 62976) | The box at the top of the body was taken on dry land too: its head reached through a half-open ceiling into a blind corner of the room above, a zone of a single box, so every sector around was closed and Lara out of its zone. A detour doesn't help, there is no other box in that zone | Climb to the box above only out of a **water** room. For a creature standing still while its run animation plays, log `box`, `zone` and the zone of Lara first | `eecc1c5` |
| Raptors in the shallow water of TR3 Crash Site run against the bank and never get out | The way was tested in the water room only. That room ends in a wall where the ground goes on in the room above it, so the path led out over a bank `clipByBox()`/`canEnter()` refused | Where the water room refuses the way, ask the room at the top of the body too, for a floor within a step and with no shut door between (`Enemy::getWadeFloor`). See [the cases reviewed](#wading-creatures-the-cases-reviewed) | `56d561d` |
| Before/after test comparison flipped | Fixed RNG seed shifts sequence if another enemy behaves differently | Remove interfering enemies and run multiple trials under identical conditions | (door tests) |

#### Wading Creatures: the Cases Reviewed

Why `getWadeFloor()` is a fallback and not the plain rule of the original. The code is shared by TR1, TR2 and TR3.

**The case.** TR3 Crash Site, raptor at (45475, 1792, 71339) in water room 52. The path leads +z over the bank. The sector ahead is a wall in room 52 (`NO_BOX`), while room 50 above it has a floor within a step in box 660, in the same zone as Lara. The raptor was pushed back a radius from the sector edge every frame.

**Why the earlier fixes did not cover it.** `bodyBox()` (`666a90f`, `eecc1c5`) corrected which zone the creature is *in*, not the test of the sector it moves *to*. The detour (`Enemy::detours`, TR3 only) did start, but its new paths mostly led over the same bank.

| Option | Result | Decision |
| :--- | :--- | :--- |
| Keep `box`/`zone` from being overwritten with the ones at the feet after a move (`updateZone()`) | Raptor still stuck. Added to the chosen option it showed no further gain | Left out |
| Always test in the room at the top of the body, as the original does | Raptor gets out, but others got worse: TR1 centaurs in deep water were lifted onto structures far above them, and TR2 enemies were newly blocked where a waterway goes on under a bridge (Venice boat level, room 66 to 97: the room above ends in a wall there) | Rejected |
| **Test the water room first, the room above only where it refuses** | Ways that were open stay open, only the refused banks are added | **Chosen** |

**Conditions of the fallback.**

* Only for creatures walking in a water room. Dry land, flyers and swimmers are untouched, so the T-Rex case above does not come back.
* The floor must be within the creature's own `stepHeight`/`dropHeight`, which keeps it off structures above deep water.
* No shut door between (`Door::isBetween`). A door standing in the water shuts no sector there when the way only goes on in the room above it (`emprtomb.tr2`, rooms 85/86/99/100). Comparing sectors was not enough, so the door also refuses the step across its frame.

**Comparison with the previous code.** Walking enemies were put at random places in the levels of the three games, with maps as loaded and flipped, 10 seconds each, the same start and random seed for both versions:

| Start in water | Runs | Stuck | Reached Lara |
| :--- | ---: | :--- | :--- |
| TR1 | 526 | 3 → 3, every run identical | 312 → 312 |
| TR2 | 5,973 | 89 → 89, every run identical | 2,339 → 2,339 |
| TR3 | 3,556 | 235 → 212 | 2,279 → 2,304 |
| Crash Site raptor | 772 | 65 → 51 | 688 → 702 |
| Crash Site T-Rex | 1,097 | 28 → 25 | 746 → 760 |

Runs ending in a wall or at a wrong height did not increase from the water. All 1,472 crossings of the 736 doors were refused with the door shut; with it open 1,469 were free (the other three were not looked into). In the save of the case the raptor got out in 3 of 3 runs.

**Not covered.** The remaining stuck runs have other causes and were not analysed. The TR1 `LEVEL4` comparison did not finish because the harness hangs there on the previous code too; that level has no bank the fallback could open. TR2 `deck` was run without one enemy type for the same reason. Doors and blocks were not tested while moving.

### 8.5 Saving & Loading

| Case | Guideline | Commit |
|---|---|---|
| Saving while on boat / zipline / snowmobile | Mount state is not serialized; loading dismounts Lara cleanly (the kayak, mine cart and underwater propeller of TR3 do keep her on them) | `ef7d117`, `ddc0ed9`, `7eea17e` |
| Runtime-spawned objects (inherited black snowmobile) | Dynamic entities with `getSaveData() == true` are saved and recreated via `addEntity`; driver marks `flags.unused` bit to avoid duplicates | `413c120` |
| Flip state on load | Load re-runs `flipMap()`, so flip-triggered hooks execute automatically | `272f246` |
| TR1 vs TR2 save collision | Separate per-game folders (`tr1/`, `tr2/`) | `711fd13` |
| Inspecting raw save files | Original level entities XOR `x/y/z/rot/room/flags` against level defaults (`getSaveData`); dynamically spawned entities (darts, etc.) store raw values | - |
| Enemy fails to approach Lara after load | `targetBox` is saved but `path` is not; rebuild path when `!path && targetBox != NO_BOX` | `dd81120` |
| On Windows an attacking enemy runs at a wall instead of along its path (TR3 `SEWER`: punk 58 at 70144,1024,32870, never at the `AI_AMBUSH` 67 whose heavy trigger turns flip map 2 on, so the `FLIPOFF` 2 of room 28 does nothing and the ticket gate of room 86, a flipped room, stays open) | A local `int box` in `Enemy::think()` hid the member and had no value in `MOOD_ATTACK`. In the MSVC build it held the target box of the tick before: `box == targetBox` was true and the waypoint became the target itself. The clang and gcc builds did not show it, UBSan does not report it. → The local is `newBox`, `box` is the member. Enemies on foot reaching Lara within 30 s in 56 levels, the MSVC value against the member: TR1 57 to 61 %, TR2 35 to 47 %, TR3 28 to 43 % | `2d96290` |
| Adding new saved fields | Always verify backward compatibility with existing `SaveEntity`/`SaveState` files | - |
| One-shot switches and antitriggers of TR3 (`onceSpent`) | Kept in `SaveEntity.type` of the entities of the level, which was always 0, so the size of the save is the same and old saves load | `0aa183f` |

### 8.6 Data & Platforms

| Case | Guideline | Commit |
|---|---|---|
| TR2 type numbers | Mapped with `TR2_TYPES_START` (`1000`); dump numeric IDs and apply offset rather than indexing `DECL_STR` directly | - |
| Linux filename casing | Data comes from case-insensitive filesystems; resolve component-by-component (`osFixPathCase`) | `7790916` |
| Missing audio device | Mixer never drains channels → drop playback immediately when `Sound::noOutput` | `221a18c` |
| Water showing inside speedboat hull | OpenLara renders water surfaces absent from original → pre-write hull depth buffer | `dacec0e` |
| Temple of Xian / Home stall on loading screen in CLI | Pre-level FMVs (`JEEP`, `END`) playing; omit `fmv` symlink in test dir | - |
| An actor of a cutscene is missing or stands in a wrong place (the man of the hut in TR3 `CUT3`, the monk in TR2 `CUT3`) | All actors share `cutMatrix`, the origin of the scene; `Controller::getMatrix()` left `CUT_4` out for the scion of TR1 `CUT4`, which stands on its own place. The types are remapped, so `CUT_4` is an ordinary actor in TR2 and TR3, and it shows only where the item is placed apart from Lara or turned another way. The exception is for TR1 only | `4b1965d` |
| An actor of a TR3 cutscene is a black shape (`CUT3`, the man outside in the snow) | The room of an actor stayed the one it was placed in, so its ambient light was looked up at a place outside that room. As `ControlCinematicPlayer` does, `Controller::update()` now finds the room at joint 0 each tick (`fixRoomIndex()`), in TR2 and TR3. Some scenes get darker by it, accepted as the way of the original: the face of the man in the hut (TR3 `CUT3`), the green light of TR3 `CUT12`, the cockpit of TR2 `CUT2`. Taking the brighter light of the two rooms was tried and left out | `b1be486` |
| TR2 SFX IDs | Match TRX `catalog_samples.csv`; never invent SFX absent from TR2 (e.g. `SFX_ICICLE`) | `009b2a9` |
| Keyhole item links | Both Gong and Detonator accept `KEY_ITEM_2` (per TRX `object_links.json5`) | `9ea9aed` |
| Floating Islands abyss death | Controlled by script `NoFloor` height (`9728`), not empty-room heuristics; Lara ignores floor below `NoFloor`, dies, and camera freezes | `bfff7ce` |
| Sky room floor values | Floor (`-2560`) in sky rooms like Floating Islands room 1 is a portal below, not ground; always check `roomBelow` (`v<room>`) | - |
| Unpickable quest items (Talion, Gong Hammer) | `QUEST_ITEM_1/2` were missing from `isPickup()`; audited all levels against original pickup IDs (`135–152, 174–177, 190–196, 205–206`) | `70d2155` |
| Looping SFX never stopping (Ice Palace bowl & 10 other TR2 objects) | Looping samples (TR1 mode 2, TR2 mode 3) play `LOOP \| UNIQUE` keyed by `&pos`; OpenLara requires explicit `Sound::stop(id, &pos)` when objects stop/deactivate/destroy (passing only `id` kills other instances; clear `LOOP` on fading flame streams) | `a589a54` |
| Per-frame sample stream allocation | `Level::playSound` allocated `Stream` before checking active channels → check `Sound::playAgain()` first (skip stopped channels awaiting release) | `a589a54` |
| Thin air pocket under Ice Palace ice | Room 18 above room 29 is a 256-unit air room; Lara surfacing to breathe matches original collision rules | - |
| TR3 rain & snow (weather) | Spawns only between floor and ceiling in wind-flagged rooms, disappearing in water/indoors (TRX `fx/weather.c`), falling at original `vel.y × 8` (16–23) per tick (of 1/60 s, see below). Configure shader/texture before adding quads (`setupDynSprites`) since the dynamic sprite batch flushes at 6144 indices. Avoid atlas `whiteFX` mipmap bleed with `Core::whiteTex`/dedicated texture (alpha 255 with RGB brightness so alpha-test `<= 0.5` doesn't discard soft edges; top-transparent to bottom-pale-blue vertex gradient for rain streaks). Spawn the snow evenly in a circle around Lara (the rain in the view, see below); force off on software/handheld GAPIs and GPUs without float/half textures (~0.07 ms/frame) | `03ff51c` |
| TR3: the rain looks like slow snow | It fell at the speed of the original, but with 60 drops at most (256 there) drawn in between the ticks the eye follows each one, and the near ones were thick. → `WEATHER_RAIN_TICK` of 1/60 s: twice the speed and the spawn, so as many drops, each tick as short as before (under the 256 of a floor). About half as wide, a pixel at least or the streak breaks up. The rain under the roofs is that of the original, which looks at the flag of the room only (room 0 of `ROOFS`) | `b11af51` |
| TR3: some drops of the rain fall aslant while Lara turns | They fall straight down, but the camera circles Lara at about 180 degrees and 3000 units a second: on the screen the drops by her stay, the farther ones go aside (60 degrees aslant beyond 5000). Not to be seen on a screenshot, each streak is upright. → `Weather::follow()` takes the drops along with the camera, turned by its yaw, so they stay upright on the screen (1 to 2 degrees), and it rains in its view only, up to 4096 away: 30 drops instead of 60 for as many in sight. A drop taken into a wall or a room indoors goes. Co-op and VR have the rain all around, it stays in place | `b40d96c` |
| TR3: the torch of a dead punk burns on as a still picture, its light stays (`SEWER`, room 37), the pilot flame of a flamethrower too | The end of the death animation takes the body off the list of the updated: its last puffs were never moved again, and `updateLight()`, called after `deactivate()`, put the light back. → `CreatureTR3::update()` turns the light off with the last update and keeps the body in the list until its puffs are gone (`burnout`), as the sparks of the original burn out by themselves | `21e78e4` |
| TR3 waterfalls & kayak water (`water_fx.h`) | One pool owned by `Level` (256 puffs, 32 pairs of wake points, 4 splashes), reached by `IGame::getWaterFX()`: a `WATERFALL` has no model, so its `render` never runs, and only 128 entity slots are spare. Stepped at 30 Hz, drawn in the additive pass (not in the reflection). The item faces the wall the water falls down. The surface of the water is in the depth buffer here, so the puffs are drawn up to a block nearer to the camera, or it cuts their lower half off. One looped sound (79) for the nearest waterfall, none within 4 blocks of a sound source of the level with the same sound. `ANIM_TEX_TIMESTEP` is 1/12 s in TR3 (5 of the 60 Hz ticks) | - |
| TR3 white water and mist of the rapids (`rapids_mist.h`, `WATER_MIST`) | An addition, not in the original; water quality high and GL only (`Core::lavaShader()`), in levels where `getDeathTile()` is `HIT_RAPIDS` (only `RAPIDS`; again after a flip map, but not when an ambient probe flips it for a moment: `init` takes 15 ms on a PC and each probe of high lighting would run it 2-12 times). `RapidsMist::init` takes the opaque faces whose animation has more than 3 frames (`isWater`) and the see-through falls (`initAdditive`: additive textures of 8 frames that some steep face has, the others are the light on the water). The banks, rock with foam at its foot, are animated too but have 3 frames; rooms under water are left out. 1,684 faces. **Water**: a quad 12 units over each face covers the texture. `rapidsWater` makes the height of the waves of noise smeared along the flow, two phases of it take turns; the normal, foam and highlight come from the height (`deep` in `rapidsWater` is the muddy color of the water). The flow gets shorter where directions meet, a full one would draw a whirl there. The noise uses the place in the world, so there are no tiles. **Falls** (normal.y < 0.6, `fallWater`): threads over the place along the fall and y, they run down at 6-8 sectors a second (the speed after a fall of 4-6 sectors by the gravity of the game). Its faces turn from each other, so `initAcross` fits one coordinate along the whole fall by least squares over the edges; a pattern by the normal of each face broke at every fold. `initClear` makes the water clear where the column has no deadly floor (a pool) and muddy over the rapids. The additive pass skips the see-through falls drawn here (`MeshBuilder::hiddenTextures`). **Flow**: the slopes give it, 48 rounds of averaging spread it over the level water; the corners are shared, one with less than a full turn of faces around it is a shore (foam, no mist). **Edges**: `initEdges` finds what is over each edge of a face: water, a crest (level water next to a fall) or a shore. The shader gets the kinds of the edges and corners and the place in the face, and measures the distance to them (`rapidsEdges`): the water thins out at a shore over the foam in the texture under it (a fall to 0.8 only, its texture has another look) and has more foam at a crest. A band of spray that faces the camera lies along the lip and the foot of each fall, its width follows the height of the fall. **Mist**: four layers 24 to 284 over the water (two of them within 8 blocks only) and puffs, premultiplied alpha as nothing can be added to white water. All go through the dynamic buffer of `MeshBuilder` in a few draws, after the water surface and before the additive pass, not in the reflection. The waves are shading only, the surface stays flat for the kayak. The shader reads 8 varyings, all that GLES 2 promises: `vViewVec` is worked out in the fragment shader, pack new values into the free components. Software rendering (1280x720, 12 threads): about 10 → 23 ms a frame with the screen full of rapids; not measured on a GPU | - |
| TR3 `LARA_SKIN` vs `LARA` animation model (`animModel`) | In TR3/TR4, `Lara`'s constructor replaces `level->entities[entity].modelIndex` with `LARA_SKIN` (type `2315`, anim base `561/571`, only dummy anims) for skin rendering while keeping `animation.model` as `LARA` (`base = 0`). Calling `animation.setModel(getModel())` on vehicle dismount, `reset()`, `setSaveData()`, `updateExtra()`, or `updateOverrides()` switched `animation` to `LARA_SKIN`, reading past `level->anims` (`561 + 11 >= 571` → `SIGSEGV` on `frameA`) or locking Lara onto `LARA_SKIN` anim 0 after bounds checks → save `animModel = animation.model` before the `laraSkin` swap and always restore `animModel` | `tr3` |
| TR3 Quadbike (`VEHICLE_QUADBIKE`, `LARA_UPV` slot 11) & shared vehicle safety | TR3 slot 11 mount/dismount root X-offsets are opposite TR2 Snowmobile (`GET_ON_R=9`/`GET_OFF_R=10` at `+385/+367`, `GET_ON_L=23`/`GET_OFF_L=24` at `-370/-359`, `QUAD_GET_OFF_DIST=360`); dismount loops back to seat keyframe 0 with `frameRate=4`, so dismount at `frameIndex >= framesCount - fr` after `Controller::updateAnimation(true)`. Vehicle mounts inside `checkCollisions()` must clear `collisionOffset`/`flowVelocity` and skip `move()` on the mount frame; `setSaveData()` must restore `animModel` *before* `Character::setSaveData()`; `checkInteraction()` must reject vehicles (vehicle states `2`/`13` collide numerically with `STATE_STOP`/`STATE_TREAD`); `ANIM_CMD_KILL` on TR3 vehicle death anims (`anim[0]`/`[19]`) must not `deactivate()` Lara. `QUADCHAS.TR2` also has out-of-range `nextFrame` (`Model 16 anim[5]` → `2@168` vs `110..126`), so `Animation::setAnim`/`updateInfo`/`getFrame` clamp `time`/`fIndexB` and bounds-check `animIndex`/`frameDataSize` | `tr3` |
| TR3 Shiva deflection, traps, body flame & item names | `Character::deflectsShot()` blocks frontal shots during Shiva's crossed-blade guard states while rear shots hit normally; TR3 lacks the TR1/TR2 `RICOCHET` sprite so `RicochetSpark` renders additive directional spark particles (`82900a6`). TR3 `FLAME` maps to `MISC_SPRITES` (all effect sprites), so `renderFlames()` uses fixed body-sized bounds on TR3 instead of cycling frames (`3c1332e`). Official TR3 puzzle/key/quest names for all 21 levels come from `TOMBPC.DAT` (XOR `0xA5` strings; Korean glyphs expanded via `ko_glyphs.py` to 601 glyphs, `e7e05a2`). macOS/Windows CLI expects a positional `.tr2` path (`data/QUADCHAS.TR2`), not `--level=` | `82900a6`, `e7e05a2`, `3c1332e` |

### 8.7 Subtitles & Strings

- `src/lang.h` is a multi-line macro: every line ends with `\` **except the final line**. The file is not pure UTF-8 — read with `surrogateescape` in Python scripts.
- Editing only the `#if 0` UTF-8 reference block in `src/lang/ko.h` has no effect on builds. Regenerate encoded strings and `glyph_ko.*` with `src/tools/glyphs/ko_glyphs.py` (`glyph_ko.txt` preserves existing glyph order; 719 glyphs). The font is `malgun.ttf` of Windows (Malgun Gothic Regular), the tool refuses any other: 51 glyphs made with another font were 1 to 3 pixels smaller in their cells of 16, so single letters looked small in a name (`9a99f20`). To draw a glyph anew, paste `render()` into its cell: a run of the tool keeps the cells there are.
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
| Lara jumps, catches the grating over her head and climbs up through it (TR3, (34916, -21504, 41430), room 25) | Two `BRIDGE_1` lie side by side at one height, over her and ahead. The ledge probe starts at her hands, up to 128 under a bridge it takes the top for the floor, and nothing looked at the ceiling over her own place | As `mid_ceiling > -384` of the original (TR1 and TR3 alike): no catch unless the ceiling is 384 (`LARA_HEAD_SPACE`) over her height, 870 on a jump straight up (`LARA_HEIGHT_JUMP`) and 762 on a jump forward (`LARA_HEIGHT`; with 870 there a slot under a ceiling 512 over it is lost). TRX allows 32 on a jump straight up, on purpose. The height of a slot itself is no matter here (`getStateHang` and `testHangToCrawl` decide whether she gets up): slots of 256 to 641 are caught as before. Lost are ledges with the ceiling over her only 256 above them | `faba579` |
| Slope sliding slower than original (*Temple of Xian* boulder caught up 2–3× fast) | Animation speed (`50`) applied along slope hypotenuse gave horizontal speed 28–40 on steep slopes | Normalize slide vector by horizontal magnitude so level speed equals full animation speed | `d6b3beb` |
| Look camera of the original (`M_Look`, `1536` behind mid-body, `0ebe8e8`) was too far for looking about | Matching `M_LOOK_DISTANCE` left too much body in view | Reverted to `512` behind the head | `b0f5001` |

### 8.9 Lighting & Shading Pipeline

Reference for OpenLara's unified lighting scale across rooms, static meshes, and entities ([compose.glsl](../src/shaders/compose.glsl), [format.h](../src/format.h), [mesh.h](../src/mesh.h), [controller.h](../src/controller.h), [level.h](../src/level.h)):

- **Global 2× shader multiplier**: `compose.glsl` applies `vDiffuse.xyz *= 2.0;` to **both** `TYPE_ROOM` and `TYPE_ENTITY`. In OpenLara's normalized `0..1` light scale (`aLight`, `uMaterial.y`, `uAmbient`), **`0.5` is neutral 1.0× texture brightness** and **`1.0` is 2.0× overbright**. Any 15-bit RGB555 (`0..31`) value must be normalized by **`31.0`** (not `16.0`), matching `Color16 → Color32` (`16/31 ≈ 0.516 → ×2.0 ≈ 1.03` neutral).

| Geometry / Source | Shader Type & Inputs | TR1 / TR2 Format & Conversion | TR3 Format & Conversion |
|---|---|---|---|
| **Room vertices** | `TYPE_ROOM` (`aLight` → `vLightMap`) | Inverted 13-bit `0..0x1FFF` (`0` = brightest) → `255 - (l >> 5)` | 15-bit RGB555 (`Color16`, `0..31` → `0..255`) |
| **Static meshes** (baked into room) | `TYPE_ROOM` (`aLight`, ignores `uAmbient`) | Inverted `0..0x1FFF` + additive per-vertex internal shade `clamp(l + ((4096 - shade) >> 5), 0, 255)` (`shades` in `2048..6137`, centered at `4096`) | 15-bit RGB555 `m.color` × multiplicative internal shade `(l * (8192 - shade)) >> 13` (`shades` in `0..8191`, full range) |
| **Dynamic entities** (`e.intensity == -1`) | `TYPE_ENTITY` (`aColor`, `uAmbient[6]`, `uLightColor[0..3]`; ignores `aLight`) | `Controller::updateLights()` → `intensityf(room.ambient)` + `AmbientCache` cube (flat `uMaterial.y` for doors, blocks, pickups) + point lights | Same (`room.ambient` + `AmbientCache` / flat ambient + point lights) |
| **Fixed-intensity entities** (`e.intensity != -1`) | `TYPE_ENTITY` (flat `uAmbient = uMaterial.y` for doors/blocks) | `intensityf(e.intensity)` (`0..0x1FFF` inverted) | 15-bit BGR555 (red in the lowest 5 bits), each `/ 31`, kept as a color in `Controller::fixedColor` (`intensity` is its mean) and given to all sides of `ambient`, multiplied by mesh average `(8192 - shade) / 8192` when `mesh.internalLight` is true |

- **Internal per-vertex shades (`nCount < 0`, `TR::Mesh::internalLight`)**:
  - `initMesh()` reads per-vertex shades (`0..8191`, `0` = brightest, `8191` = darkest) into `v.coord.w` and records `mesh.internalLight = (nCount < 0)`. Do **not** rely on `v.normal.w == 0` in `buildMesh()` because `buildMesh()` overwrites `v.normal.w` in place with `f.triangle ? 1 : 0` on the shared `TR::Mesh`. Zero normals are reconstructed as face normals by `RECALC_ZERO_NORMALS`.
  - **Do not bake `internalLight` into `aColor` for `TYPE_ENTITY` in `buildMesh()`**: in TR3, the 6 models with `nCount < 0` (`TRAP_BOULDER`, `BLOCK_4`, `DOOR_2/3/5/7`) are shared between 83 fixed-intensity (`e.intensity != -1`) and 268 dynamic-intensity (`e.intensity == -1`) instances (plus `MUZZLE_FLASH_MP5`). Dynamic instances already derive room-matched `intensity` from `room.ambient`; baking `0.5×` into `aColor` would halve their brightness. Applying the average internal shade factor only inside `Controller`'s `e.intensity != -1 && VER_TR3` branch keeps dynamic entities, inventory items, and TR1/TR2 completely unaffected.
- **Additive room quads (`transp == 2`)**: Disable distance fog (`Core::setFog(FOG_NONE)` in `Level::renderRoom`) so dark additive quads (e.g. TR3 hidden platforms) do not glow with the fog color.
- **Per-room dynamic lights (`Core::lightPos[3]`)**: `EffectLight` (flames, torches, crystals, explosions) registers on a single room via `room.addDynLight()`. To avoid sharp cutoffs at room portals, `Level::getRoomDynLight()` falls back to the strongest portal-adjacent room light (up to 2 portal hops) whose radius reaches the portal quad, letting `compose.glsl` attenuate smoothly across room boundaries.
- **Flipmap static lighting note**: Some TR3 alternate rooms store intentionally or accidentally different static mesh `col1` values (e.g. *Temple Ruins* R133/R134 `0x1084` vs flipped R155/R156 `0x3def`); per-vertex internal shading (`buildMesh`) provides the expected vertical/recessed falloff without overriding level data.

### 8.10 Performance & Optimization Mechanisms

Engine-wide frame-rate, GPU pipeline, CPU simulation, and audio optimizations:

| Area | Optimization | Files | Key Invariant / Caveat |
|---|---|---|---|
| **GL / D3D11 GAPI** | Persistent per-target FBOs (`Texture::fbo[6]` + `rtCacheGen`), `#ifdef _DEBUG` `glCheckFramebufferStatus`, per-program uniform value-diffing (`cbActiveMem`), `dynMesh` `GL_STREAM_DRAW` orphaning, non-VAO `setupFVF` caching, D3D11 `cbDirty` + `activeIB`/`activeVB` caching, `D3D11_CREATE_DEVICE_DEBUG` `#ifdef _DEBUG` | [gl.h](../src/gapi/gl.h), [d3d11.h](../src/gapi/d3d11.h), [core.h](../src/core.h), [win/main.cpp](../src/platform/win/main.cpp) | `rtCacheGen` guards against RBO eviction/ID reuse; `cbActiveCount` persists per GL program across binds; `fvfEnabled`/`fvfVBuffer`/`fvfVPtr` cache applies **only when `Core::active.VAO == 0`** (`initNextRange()` configuring a VAO must always run full `setupFVF()` so every VAO gets its own enabled attribute arrays) |
| **Shader Compilation & ALU** | Pass-scoped `#define`s (prevents hash invalidation across unrelated passes); `BUMP_STRENGTH` moved into `TYPE_ROOM` `uMaterial.z` (changes of the stain strength show at once); `OPT_VLIGHTPROJ`/`OPT_VLIGHTVEC` enabled for `maxVectors >= 10`; unshadowed dynamic lights 1–3 pre-summed in VS; `OPT_CONTACT` 2048-unit bounding-sphere & reflection early-out; `OPT_CAUSTICS` `n.y >= 0` early-out; `calcSpecular` early-out + squaring; `WATER_RAYS` loop-invariant UV step (`-48 divs/px`); `WATER_LAVA` `OPT_DERIVATIVES` normal (`-8 fbm`) + `open > 0.01` bubble guard; `SKY_CLOUDS` `sum.a > 0.98` & `dir.y > 0.03` early-out | [gl.h](../src/gapi/gl.h), [compose.glsl](../src/shaders/compose.glsl), [water.glsl](../src/shaders/water.glsl), [sky.glsl](../src/shaders/sky.glsl) | `TYPE_ROOM` `uMaterial.z == 0.0` disables bump uniformly (used in reflections); `uContacts[0].w < 0.0` disables Contact AO uniformly |
| **Culling & Passes** | `AmbientCache::processQueue()` time-sliced to 1 probe/frame, on OpenGL ES to 1 face/frame with one read of all 6 colors 3 frames later (`AMBIENT_SLICED`: reading pixels of the current frame stalls a tile based GPU such as VideoCore IV); `Frustum::isVisible()` p-vertex test; hoisted entity frustum culling in `renderEntity()` (`Controller::canFrustumCull()` opt-out for off-origin effects); `waterCache->setVisible()` gated by `checkPortal()` (+ camera water-plane proximity guard); `WaterCache` `drop()` AABB culling, `step()` max 2 substeps/frame, `GL_R8` (`FMT_LUMINANCE`) caustics, lightweight `Core::isReflection` pass; `hasAnyDynLight` O(1) early-out; `passShadow` skips `renderAdditive()` & blob shadows; `renderFlames()`/`renderLava()` room & frustum culling | [cache.h](../src/cache.h), [frustum.h](../src/frustum.h), [level.h](../src/level.h), [controller.h](../src/controller.h), [objects.h](../src/objects.h), [objects_tr1.h](../src/objects_tr1.h), [objects_tr2.h](../src/objects_tr2.h) | Subclasses rendering outside `animation.getBoundingBox()` (e.g. `Lightning`, `MuzzleFlash`, `FlareFlame`) must override `canFrustumCull() { return false; }` |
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
- [ ] Built and deployed Windows exe (+ matching PDB) and Linux binary to the TR1, TR2 and TR3 folders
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
- **2026-12-23 fixes (TR3 *Crash Site*)**: Shooting down the raptor, the three-switch room, and the mounted gun up to the end trigger were verified in parts by the harness on Linux; a playthrough of the whole level and the Windows build are unverified. The raptor emitters use 3 raptors of the level again and again, 10 for each emitter, as the original
- **Other**: Floating Islands abyss drop vs. original, Ice Palace lava bowl, spike ceiling hitting Lara, Yeti climbing, flare pickup visuals, secret music, Korean item names

Known intentional/remaining differences from the original are listed under "Known Differences" in [CHANGES.md](CHANGES.md) and Section 12.9 below.

---

## 12. Finalized Gameplay & Engine Specifications (vs. Upstream `3b268ca`)

This section documents the **finalized technical behavior currently present in the codebase** compared to upstream `3b268ca`, excluding intermediate iterations. Original-game rules follow *Tomb Raider I–III Remastered* and original script/level data (`TOMBPC.DAT`). For builds/CI/platforms see Section 2; for CLI/hotkeys see Section 3; for web IndexedDB loading see Section 7; for lighting and performance internals see Sections 8.9–8.10; for save slot file layout see Section 9.

### 12.1 Lara Movement, Physics & Special Moves

* **Frame-Rate-Independent Jump Trajectory (`Lara::move`)**:
  * In `STAND_AIR`, vertical displacement includes a gravity discretization term `vel.y += g * (1.0f - h) * 0.5f * h` (`h = deltaTime * 30`, `g = velocity.y < 128 ? 6.0f : 1.0f`), matching the original 30 fps pre-step gravity curve (e.g., max apex `954` for initial velocity `-110`) at any frame rate (30/60/120/144+ Hz).
* **Take-Off Height Preservation (`Lara::isTakeOff`)**:
  * Any animation whose frame-0 command has a vertical jump (`jump.y != 0`) is treated as a take-off sequence. While alive in `STAND_GROUND` or `STAND_SLIDE`, take-off preserves `STAND_GROUND` past ledge edges, ignores downward slope pull (`velocity.y > 0` flattened to horizontal `v * speed`), and skips floor snapping until the jump command executes.
* **Airborne Turning & Deflection (`Lara::updateVelocity`, `Lara::move`)**:
  * `STATE_FORWARD_JUMP` turns at `TURN_JUMP = PI / 6` (30°/s, 1°/frame at 30 fps), rotating both facing and `velocity` so the jump arc bends with Lara.
  * Hitting a ceiling (`Collision::TOP`) or an airborne front wall (`ANIM_SMASH_JUMP`) clamps `velocity.y` to `1.0f` instead of forcing an immediate downward velocity of `30.0f`.
* **Slope Sliding (`Lara::updateVelocity`, `Lara::move`, `Character::update`)**:
  * In `STAND_SLIDE`, the projected slope vector is normalized by its horizontal magnitude (`velocity *= |speed| / sqrt(vx² + vz²)`), keeping horizontal sliding speed equal to the animation speed regardless of slope steepness.
  * `STAND_SLIDE` allows up to 2 clicks (`512`) of ascent (`maxAscent`) so Lara can slide out of sloped pits onto low steps.
  * In TR3 (`VER_TR3`), Lara does not roll back movement when `updateZone()` fails on steep boxless sectors.
* **Ledge Grabbing, Hanging & Pulling Up (`Lara::getStateAir`, `Lara::getStateHang`, `Lara::getLedgeInfo`, `Collision`)**:
  * **Grab Search**: Available in `STATE_REACH` (when `velocity.y >= 0`) and `STATE_UP_JUMP` with `ACTION` and empty hands. When descending (`velocity.y > 0`), the probe starts one tick above (`bounds.min.y - (velocity.y + 1)`).
  * **Horizontal Offset & Backward Jumps**: The ledge probe runs `LARA_RADIUS` ahead using current velocity (or `jumpVelocity` preserved prior to wall-zeroing) plus collision pushback; if moving backward or stationary (`v · dir <= 0`), it probes forward (`dir * 128`) so a backward jump grabs the ledge Lara faces.
  * **Exact Hand-Crossing Frame**: After verifying `|floor - hands| < 256` and resampling sloped ledge edges via `getLedgeInfo`, a grab succeeds only when `h1 = floor - hands` and `h2 = h1 + stepY` straddle zero (the hands cross the ledge during the current tick).
  * **Static Mesh Clearance (`Lara::hitStatic`)**: Checks collider static meshes across up to 9 neighboring rooms around `(LARA_RADIUS + 50, height + 50)`. Strict overlap blocks both grabbing a ledge and pulling up onto it.
  * **Low Ceilings, Sloped Edges & Stacked Rooms**: `getLedgeInfo()` resolves the room at `ledge - 160` and steps into `roomAbove` if needed. Hanging sets `Collision::ledge` (`hCell = 0`, `lowCeiling = false`) and evaluates steepness only along the wall axis (`slantAxis`, more than `1` stops a shimmy as the original's `SLOPE_DIF = 60` over the hands), preventing low ceilings or front/back slopes from dropping Lara. A blocked shimmy puts her back where she hung, height included (`opos`, the original's `old_pos`), and back into `ANIM_HANG`. Pulling up (`STATE_HANG_UP`/`STATE_HANDSTAND`) bypasses front-wall abort checks below the ledge.
  * **Braid**: Skips floor clamping when Lara's head leans into a wall sector (`NO_FLOOR`).
* **TR2+ Climbable Walls / Ladders (`Lara`)**:
  * Full climb system (`getClimbStatus`, `getClimbFloor` including bridge/trapdoor object floors, `getClimbCeiling`, `testClimbPos`, `testClimbUpPos`, `testClimbStance`, `testLadderHang`).
  * Supports air grab onto climbable walls (falling, at the line of the 256-unit grid the hands pass), standing climb start (`STATE_CLIMB_START`) or ladder jump (`CLIMB_LADDER_JUMP = -116`), hanging transition to climb/up/down, step-aligned climbing (`getLadderStep`), lateral exit onto side ledges (OR-ing start/target climb flags), shimmying along climbable walls without a top ledge, and backflip off ladders (`ANIM_LADDER_BACKFLIP`).
* **TR2 Zipline (`getZipline`, `releaseZipline`)**:
  * Grabs `ZIPLINE_HANDLE` from `STATE_STOP` with `ACTION` and empty hands (`ANIM_ZIPLINE_GRAB`), rides in `STAND_HANG`, and detaches on release/stop with `ANIM_ZIPLINE_FALL`, carrying forward speed and `0.25 * speed` vertical momentum.
* **Water Wading, Surface, Swimming & Currents**:
  * Constants: `LARA_SURF_HEIGHT = 700`, `LARA_SURF_FLOOR = 316`.
  * In TR2+, `STAND_ONWATER` transitions into `STAND_WADE` only when the floor is not steep (`!isFloorSteep()`). In `STAND_WADE`, `Collision::slopesAreWalls` blocks steep uphill slopes as walls.
  * Exiting water (`waterOut`) resolves `roomAbove` when needed, rejects steep slopes (`|slantX| > 2 || |slantZ| > 2`), and selects `ANIM_SURF_STAND` or `ANIM_WATER_OUT` by ledge height.
  * Lara's `stand` state (`STAND_WADE`, `STAND_ONWATER`, `STAND_UNDERWATER`, etc.) is stored in `SaveEntity::lara.stand` for accurate save/load restoration.
  * **Water Currents (`applyFlow`)**: TR1/TR2 skip path boxes already containing Lara and steer toward the clamped interior (inset up to 256) of the next box. TR3 smoothly interpolates toward `sink.speed * 4` at `1/16` per tick (`15/16` decay outside currents) and submerges surface swimmers.
  * **Water Surface (`Level::getWaterSurface`)**: Lara, boats, the kayak and the water creatures take the surface from here. In TR3 it includes the triangle heights of a split ceiling. Lara swimming on the surface dives when she is 100 or more below it.
* **TR3 Foundation Moves (`VER_TR3`)**:
  * **Duck & Crawl**: `LARA_HEIGHT_DUCK = 400`, `testKeepDucked()` 5-point ceiling clearance check, `testCrawl()` (`ascent 127`, `descent 255`, no steep slope, `45°/s` turn), forward/backward crawl, holstering rifles on crouch/crawl, and duck/all-fours item pickup.
  * **Sprint (`STATE_DASH` / `STATE_DASH_DIVE`)**: 4.0 s (`120` ticks) dash bar; starts only at full bar from `STATE_RUN`, drains while sprinting, recharges when not sprinting.
  * **Monkey swing (`onMonkey`, `inMonkey()`)**: Lara jumps up to a ceiling with `FloorData::MONKEY` and catches it (`testMonkeyGrab()`), swings forward, moves sideways, turns, turns round, and drops when Action is let go. Her height is `ceiling + getMonkeyHangOffset()`. While she hangs there (`isUnderCeiling()`), `Camera::getViewPoint()` does not raise the view by 256, so the camera keeps the distance of the original (1536), see Section 8.3.
  * **Swamp (`inSwamp`)**: Forces `STAND_WADE`, halves walk speed, damps fall speed (`0.75/tick`) and sinks at `max(2.0, swampFall)/tick` to the floor, blocks jumping/sidestepping/fast-turn/ducking, drains air at `6x` once head is `> 775` below surface, then deals `300 HP/s`.

### 12.2 Collision Detection, Room Resolution & Camera

* **Mid-Body Room Resolution (`Lara::updateRoom`)**:
  * Resolves `roomIndex` at `pos.y - LARA_HEIGHT * 0.5f` while in `STAND_GROUND`, `STAND_AIR`, `STATE_HANG_UP`, or `STATE_HANDSTAND`, preventing premature room transitions into rooms below trapdoors or ledges.
* **Pushback Validation (`Lara::canPushTo`) & Movement-Direction Collision**:
  * In `STAND_GROUND` and `STAND_AIR`, object/enemy pushback offsets are rejected if the target point or `LARA_RADIUS` ahead hits a wall/step (`pos.y - floor > 384`) or low ceiling (`floor - ceiling < LARA_HEIGHT` or `ceiling > pos.y - LARA_HEIGHT`).
  * `Collision::Collision` computes collision angles from velocity whenever `velocity.x != 0 || velocity.z != 0` (fixing negative-axis movement/pushback).
  * No object/enemy pushback is applied while `stand == STAND_HANG`.
* **Static Meshes, Wall Occlusion & Adjacent Rooms**:
  * `StaticMesh::isCollider()` requires both `flags == 2` and a non-zero bounding box along at least one axis, allowing Lara to pass through zero-size collision boxes.
  * `Controller::walledFrom(c)` steps every 32 units between the vertical centers of both bounding boxes, following portals and returning `true` if any point falls outside `[ceiling, floor]`. Both Lara-enemy collisions and enemy attacks ignore walled-off entities (overridden to `false` for wall-hole `Moray` eels).
  * `Controller::isNearRoom()` checks same room or direct portal adjacency (used for pickups and trap contact).
  * **TR2/TR3 Enemy Pushbox Rule**: Pushing Lara out of TR2/TR3 enemies uses the enemy's local bounding box directly (without inflating by `LARA_RADIUS + 50`), letting Lara stand close enough for melee interactions; flying enemies and dead bodies (except T-Rex and downed Dragon) do not push Lara.
* **Abyss / `NoFloor` (`Controller::getFloorInfo`, `Lara::update`)**:
  * In levels with a `NoFloor` height (`LVL_TR2_FLOATING`: `9728`), floor queries for Lara treat floors `>= 9728` as `9728 + 26 * 256` (`getAbyssFloor()`) and kill Lara instantly when `pos.y >= 9728` (enemies remain on original floors).
* **Camera (`src/camera.h`)**:
  * **Look Camera**: Turns `CAM_OFFSET_LOOK = 512` behind a point `128` above the head joint. `Camera::keepOffWall` keeps that point on Lara's side of a wall she leans into. When the camera is held more than `CAM_LOOK_OFF_IN = 20°` in pitch off `targetAngle` for `CAM_LOOK_OFF_TIME = 0.15` s (`getLookOff`), the view switches to her eyes (`updateFirstPerson`, `CAM_LOOK_WALL = 64` off the wall, Lara not drawn) and returns under `CAM_LOOK_OFF_OUT = 10°`; the third-person position keeps updating meanwhile (`lookEye`).
  * **Trigger / Heavy / Fixed Cameras**: `MODE_HEAVY` uses fixed camera coordinates and `viewTarget`; `MODE_LOOK` and `MODE_COMBAT` block trigger camera overrides; `MODE_HEAVY` persists until its timer expires; temporary per-frame `ICamera::distance` overrides distance (e.g., `3072` for Gong strike).
  * **Opera House Elevator Clipping (`Camera::clipLift`)**: Samples 8 steps between eye and target against active `ELEVATOR` entities using `liftFloor()` to keep the camera out of elevator shafts/doors.
  * **Cutscene, Swamp, Lava & Abyss**: `doCutscene()` supports `hold = true` to remain on the final frame (TR2 house ending) and restores default FOV (`90°` 1st-person / `65°` 3rd-person) on exit. `liftOverSwamp()` keeps TR3 camera 1 block above swamp ceilings. As in `MoveCamera`, a camera above the ceiling, below the floor, or outside its room's height moves back from Lara to the wall, and in a solid sector goes straight to the clipped place; `isBlocked` treats a point outside the height of its sector's room as blocked (blocks standing over a hole to the room below). `isUnderwater()` checks `room.flags.water && !room.lava`. Falling into `NoFloor` freezes the camera position and tracks Lara visually.

### 12.3 Animation, Models, Combat & Interaction

* **Static / Animation-less Models (`src/animation.h`, `src/controller.h`)**:
  * `Animation::setModel()` binds `anims` only when `model->animation < level->animsCount`; otherwise it binds the static frame at `model->frame / 2` (`anims = NULL`, `framesCount = 1`, `isEnded = true`) with NULL guards across update/query/save/load paths (supporting TR2 flare flames and Barkhang prayer wheel inventory models).
* **Mesh Layers & Overrides (`MAX_LAYERS = 5`)**:
  * Expanded to 5 mesh layers so TR2+ back rifles (`wpnBack`, layer 2 `JOINT_MASK_CHEST`), left-hand flares (layer 4 `JOINT_MASK_ARM_L3`), and enemy mesh swaps (Xian statues, TR3 monkeys) coexist cleanly.
* **TR2+ Weapons & Flares (`src/lara.h`)**:
  * Added **Auto Pistols** (dmg 2), **M16** (dmg 3, low-stance moving fire / high-stance chest override), **Harpoon Gun** (dmg 4, 4-shot reload, usable underwater and on surface), and **Grenade Launcher** (dmg 30).
  * TR2+ two-handed weapons run an explicit `RifleState` machine (`AIM/DRAW/RECOIL/UNDRAW/UNAIM/RELOAD/UAIM/UUNAIM/URECOIL/SURF_UNDRAW`) with animation-driven sounds and loop stop (`wpnStopLoopSounds`). Out-of-ammo falls back to pistols if owned, otherwise holsters.
  * **Flares**: Full draw/ignite/hold/throw lifecycle (`flareAnim`), dynamic light & flame, preserved through hang/ladder/block/zipline states, dropped only on death, and pickable off the ground or underwater (`STATE_PICKUP_FLARE` / `ANIM_FLARE_PICKUP_UW`) while retaining remaining burn `age`.
* **Aiming, Line of Sight & Shot Hits**:
  * `checkOcclusion()` uses sector-level `trace()` (eliminating the upstream 512-unit early tolerance so enemies behind closed doors cannot be targeted while enemies below railings can).
  * `getVisiblePoint()` checks chest height (`min.y + h/3`) first and falls back to head height (`min.y + h/10`) when obscured.
  * `getShotHit()` resolves bullets/projectiles against `BreakableWindow` (shattering glass) and `Bell` (ringing & ricocheting).
  * For the shots of Lara in TR3 it also returns the raptor carcass still hanging (`ENEMY_RAPTOR_HUNG`, falls down) and the unbroken walls of *Crash Site* (`WINDOW_2`: bullets ricochet, a rocket explodes at them).
* **Interactions & Hit Feedback**:
  * `hitTouch` ensures enemy contact triggers `TR::SND_HIT` once per contact until separation; directional flinch (`hitDir`) is kept TR1-only; TR3 skips hit-flinch for enemies with bounding height `<= 256`.
  * TR2 keys stay invisible in Lara's hand and appear directly seated in the keyhole at `KEY_FRAME(110)` using automatic PCA/eigen mesh alignment (`KeyItemInv::initPose`). TR3 draws no key at all (as in the original): its keys have too many shapes to look right in the hole. Keys left in the holes of older saved games are not drawn either. Puzzle holes still turn into their `PUZZLE_DONE` model, such as the scimitars in the hands of the Shiva statue (*Temple Ruins*).
  * Switches accept input only at rest (`flags.state == asNone`).
  * Added TR2 special interactions (`LARA_SPEC`): **Airlock Wheel** (`AIRLOCK_SWITCH`), **Detonator** (`DETONATOR`), **Gong**, **Dragon Dagger Pull**, and level start/ending sequences.
  * `useItem()` defaults to `true` so unusable quest items are never consumed by accident.

### 12.4 Enemy AI, Movement & Collision

* **Zone Selection & Violent Aggression (`src/enemy.h`, `src/character.h`)**:
  * `getZones()` selects `zones.fly` (flying/aquatic), `zones.ground1` (`stepHeight == 256`), `zones.ground4` (`stepHeight >= 1024`, TR2+ 4-click climbers: `ClubThug`, `Yeti`, `Monkey`), or `zones.ground2`. Every enemy checks `targetZone()` through its own zone table.
  * `AI_FIXED` enemies immediately enter `MOOD_ATTACK` whenever `zone == targetZone()` regardless of distance (used by TR2 `ShotgunGoon`, `Yeti`, `BirdGuardian`, `Mercenary 2/3`, `Shark`, `SpiderGiant`, `Tiger`, `SkidooDriver`, `XianWarrior`, `Dragon`, and TR3 `Monkey`).
  * `AI_RANDOM` enemies use `randControl()` (`rand() & 0x7FFF`, platform-independent 0..0x7FFF range) for mood/escape rolls.
* **Pathfinding & Post-Load Recovery (`Path`, `Enemy::think`)**:
  * `Path::getNextPoint()` chooses the deterministic point in the overlap between box `a` and box `b` (inset by 512 when width > 1024) closest to the center of box `b`.
  * Paths rebuild automatically on zone change, box deviation (allowing `index - 2` for flyers), and **after loading a save** (`!path && targetBox != NO_BOX`).
  * In TR2/TR3, `targetDist` is horizontal (XZ), and attacking enemies in the target box (or last TR2 path segment) head directly toward `goalPos()` every tick. TR3 also accepts vertical stacked-box arrival (`|pos.y - b.floor| < 512`).
  * `updateFlyHeight()` keeps flyers attacking a wading Lara at `min(headY, waterLevel)` without diving underwater, and at surface level when Lara swims on the surface.
* **Turning, Sector-Boundary Wall Clipping & Vaulting**:
  * Turning limits (`maxTurn`) persist across state transitions (e.g., into attacks) for `Yeti`, `Monk`, `Tiger`, `XianWarrior`, and `Dragon`, resetting only on stop/wait.
  * **Body Box (`Enemy::bodyBox`)**: Walking enemies take their box (and zone) from the sector at their feet. In a water room they climb `roomAbove` while the top of their body (`pos.y + bounds.min.y`) is above the sector ceiling, including diagonally split half-portals, until they are out of the water. The original takes its own box 512 above the feet and tests the top of the body (`Creature_Animate`) only for the sector it moves to; `canEnter()` tests that box at each candidate position. Flying and swimming enemies keep the box at their position.
  * **Wading (`Enemy::getWadeFloor`)**: Where a water room refuses the way of a walking enemy, `checkPoint()` and `updatePosition()` test the same point in the room at the top of its body (`wadeRoom`). It passes for a floor within `stepHeight`/`dropHeight` in its own zone with no shut door between (`Door::isBetween`), and the enemy moves on in that room. The original always tests at the top of the body; see section 8.4 for why this is only a fallback here.
  * `clipByBox()` clips enemies against their **current 1024×1024 sector edges** inset by `radius`, rejecting `info.boxIndex == NO_BOX` (closed doors), `blockable` boxes for big enemies, cross-zone transitions, and out-of-range steps/drops. Blocked diagonal corners resolve along facing direction; ground movement attempts single-axis wall sliding before reverting.
  * `vaultTo()` snaps climbing/dropping enemies (`ClubThug`, `Yeti`, `Monkey`) cleanly to sector edges and cardinal angles.
* **Enemy-Enemy & Lara Collision**:
  * **TR1 & TR2 (`overlapsEnemy`)**: Moving enemies cancel their current frame's movement (`pos = p`) when overlapping another moving enemy in the same room within 3D `radius`. Only enemies with a higher entity index are tested (the original `M_GetBaddieOverlap` tests the items ahead of the creature in its room's list, which holds a level's items last first), so one of two overlapping enemies waits while the other moves on. **TR3** retains push separation (`collideEnemies`).
  * **Pre-Push Touch Mask (`touchBits` / `touching()`)**: Lara records exact contact bits before pushback so enemies still land melee attacks reliably.
  * **Ambush Hiding (`hideAmbush`)**: TR2+ untriggered enemies start invisible (also on save load) until activated, except `XianWarrior` statues and `Bartoli` which explicitly clear `invisible`.
  * **Deep Water (TR2+)**: A creature that is no swimmer (`isWaterCreature()`) dies and drops what it carries once the point 512 above its feet is in a water room, as in the original. In TR1 they never drown (`VER_TR1` is left out). Flying ones pull up 256 over water and swamps.
  * **Faction Combat & Drops**: `Mercenary 1/2` and `Monk 1/2` fight each other via `nearestOf()` (`damage / 10` for enemy-vs-enemy gunfire; Monks turn globally hostile via `alliesHostile` if hurt > 10 HP, killed, or hit while sleeping). TR2+ pickups placed at the exact `(room, x, y, z)` of an enemy (excluding `Moray`) are hidden into `carried[]` and dropped onto the floor on death (or Dragon dagger pull).
  * **Enemy Gunfire (`Human::doShot`)**: TR2 gunfire shatters `WINDOW_1` along the shot line and uses the original distance-and-velocity hit probability (`shotHitTR2`, up to 8 blocks).
* **Game-Specific Enemy Implementations**:
  * **TR1 (`src/enemy_tr1.h`)**: 19 TR1-exclusive enemies split out cleanly with `targetZone()`, `randControl()`, and `Bat` `flyHeight` fixes.
  * **TR2 (`src/enemy_tr2.h`)**: Complete roster — `MaskedGoon` (1–3, shared animations), `ShotgunGoon`, `KnifeGoon`, `Gunman1`, `Gunman2` & Flamethrower (`FlameStream`), `Mercenary` (1–3), `SkidooDriver` (black snowmobile entity with separate rider animation, dual guns, crash/dismount spawning rideable `VEHICLE_SNOWMOBILE_BLACK`), `ClubThug` (1–2, 2–4 click climb/drop), `Yeti` (climb + kill animation), `BirdGuardian` (ends level on death), `Monk` (1–2), `Winston` (freezer lock), `Dog`, `Tiger`, `Mouse`, `Spider` (leap + non-fiery shatter), `SpiderGiant`, `Crow` / `Eagle`, `Moray` (1–2, untargetable, `walledFrom() = false`), `Diver` (harpoon + float on death), `Shark` (kill animation) & `Barracuda`, `XianSpearman` & `XianKnight` (layer-1 statue mesh-swap awakening/petrification, Knight flight when out of ground1 zone), and **Bartoli → Dragon** (`Bartoli` 3x `SphereOfDoom` transformation → `Dragon` + synchronized `DragonBack`, 300 HP, resurrection after 330 ticks unless Lara pulls the dagger within the side window, halting animation during sink, spawning `DRAGON_BONES_FRONT/BACK`, and firing a `HEAVY` trigger at `-240`).
  * **TR3 (`src/enemy_tr3.h`, `src/enemy_tr2.h`)**: `Monkey` — peaceful until damaged by Lara, 2–4 click climb/drop, absorbs overlapping AI markers (`AI_GUARD`/`AMBUSH`/`PATROL_1`/`MODIFY`/`FOLLOW`), steals `MEDIKIT_SMALL` to ambush markers or `KEY_ITEM_4` until death with head/mesh swaps, persisted in `SaveEntity::monkey`. `Cobra` — coiled/awake/strike states inflicting TR3 `poison` (pulsing yellow-green health bar, gradual drain, cured by medikits). `Shiva` — statue awakening, dual-sword slashes, frontal shot deflection (`Character::deflectsShot()`) with additive `RicochetSpark` particles while rear shots deal damage, dropping twin scimitars on death. `ENEMY_VULTURE` reuses TR2 `Crow` (`eagle = true`, 18 HP, preserving mid-air spawn).

### 12.5 Triggers, Level Progression & Script Rules

| Trigger Type | Finalized Condition & Behavior (`Lara::checkTrigger`) |
|---|---|
| `ACTIVATE` | Always activates (`flags.active \|= mask`). |
| `HEAVY` | Fires **only** for `heavy == true` controllers (boulders, pushblocks, enemies, snowmobiles, bells/gongs, etc.). Non-`HEAVY` triggers are ignored by `heavy` callers. |
| `PAD` | Fires only when Lara stands on the floor (`pos.y == info.floor`). |
| `ANTIPAD` | Fires when `pos.y == info.floor`; clears mask (`flags.active &= ~mask`). |
| `ANTITRIGGER` | TR2+ sector-wide deactivation (`flags.active &= ~mask`) regardless of Lara's height. |
| `COMBAT` | Fires only when weapons are drawn and ready (`wpnReady() && !emptyHands()`). |
| `SWITCH` | Accepts input only when idle (`asNone`). On completion (`asInactive`), toggles mask (`^=`) when `setTimer` fires. The TR3 wheel `WHEEL_SWITCH` (turned with Lara's special animation) fires the same way once it has turned and she stands again. The TR2 airlock `AIRLOCK_SWITCH` fires once, as soon as its wheel turns (tested in `updateExtra`), so its door opens with the wheel. |
| `KEY` | Branches to `useDetonator()` for `DETONATOR`; otherwise activates when key/puzzle hole reaches `asInactive`. |
| `PICKUP` | Fires only once the target pickup entity has been collected (`flags.invisible == true`). |
| `DUMMY` | Returns immediately (used solely as an object floor reference). |

* **One-Shot (`flags.once`)**: Standard triggers set `flags.once |= trigInfo.once` upon reaching `TR::ACTIVE`. In TR1/TR2, one-shot `ANTIPAD`/`ANTITRIGGER` immediately marks `flags.once = 1` on deactivation so deactivated traps stay permanently off. In TR3 the one-shot switches and antitriggers are spent apart from the others and from each other (`Controller::onceSpent`), so a door shut by a one-shot trigger still opens by its switches.
* **Timed Switches**: Returning switches enter `asInactive` first and process their return toggle in `checkTrigger()` before returning to `asNone`, preventing an input press on the return frame from swallowing the toggle and inverting door states.
* **Flipmaps & Flip Effects**: Flip triggers run `Level::flipMap()` (which also refreshes lava surfaces, pushblocks, and sets `bodiesFall = true`). When a trigger contains any flip command (`canFlip`), its `Action::EFFECT` executes only if a flip actually occurred (`needFlip`). TR2 effects 5–10 remap to `TR2_FLOOD`..`TR2_SET_CHANGE`; timed/looping effect sounds stop cleanly via `stopEffectSound()`.
* **Deferred `CAMERA_TARGET`**: Recorded during the command loop and applied after all trigger commands finish whenever the resulting camera is `MODE_STATIC` or `MODE_HEAVY`, eliminating command-order sensitivity.
* **Level Progression & Data Fixes**:
  * **Start Items (`addStartItems`)**: Restores pistols on non-empty levels, `KEY_ITEM_1` on `LVL_TR2_HOUSE`, and `PUZZLE_4` (Seraph) on `SKIDOO`/`MONASTRY` — including when loading level-start saves — and gives the script's `give_item`s of the first levels (TR2 `WALL` shotgun, medipacks, 2 flares; TR3 `JUNGLE` medipacks, 2 flares) and the small medipack of `LVL_TR3_COMPOUND`. These gifts add to what the level-start save holds, so the save must never hold them: it is written from the previous level. Excludes `QUEST_ITEM_1/2` from cross-level carryover.
  * **Start removals (`Inventory::keepsAtStart`)**: The level-start save of the next level drops what its script removes (`remove_weapons`: the levels of `TR::isEmptyLevel`; `remove_ammo`/`remove_flares`/`remove_medipacks`: TR2 `HOUSE`, TR3 `COMPOUND`; `remove_scions`: TR1 `10A` scion, TR3 `MINES` artefacts). A gun is stored with its rounds, so a gun taken while its ammo stays is written as its ammo item, `rounds / clip` boxes.
  * **TR2 Secrets**: Ignores floor `Action::SECRET`; collecting `SECRET_1..3` dragons sets `saveStats.secrets` bits, plays `TRACK_TR2_SECRET (47)`, and awards level-specific items on collecting all 3 (`giveSecretReward()`).
  * **Start & Ending Sequences**: Runs `LARA_EXTRA_START` / `START_HOUSE` (with dagger swap + `PUZZLE_1`) on fresh level starts unless `--pos` is given. On `LVL_TR2_HOUSE`, `CombatEnd` waits for all non-boss enemies to die, activates the shotgun boss, waits 150 ticks after boss death, then triggers the shower ending cutscene (`LARA_EXTRA_END_HOUSE` + `EndShotgun`) and finishes the game.
  * **Floor & Format Fixes**: `fixFloorData()` patches 6 missing lava floor sectors in `LVL_TR2_EMPRTOMB` room 91; `isPickup()` includes `QUEST_ITEM_1/2`; TR3 `boxIndex == 0x7FF` maps to `NO_BOX`.

### 12.6 Objects, Traps, Mechanisms & Vehicles

* **Vehicles (`src/objects_tr2.h`, `src/objects_tr3.h`: `Vehicle`, `SpeedBoat`, `Snowmobile`, `Quadbike`)**:
  * Shared fixed-30fps physics (up to 4 substeps/frame) using original integer angles and trig tables. `Vehicle::getHeight()` merges `getFloorInfo()` so vehicles drive across object floors (trapdoor bridges, etc.) without falling through.
  * **Speedboat**: 5-point buoyancy pitch/roll, speeds (`90` normal / `30` walk / `140` boost / `-20` reverse), gondola push (< 80) or smash (`>= 80`), physical water ripples or wake sprites, hull depth occluder (`renderBoatWaterOccluders`) keeping water out of the hull, and `TrapMine` detonation (destroys boat/Lara, triggers `HEAVY`, chain-detonates all mines).
  * **Snowmobile (Red & Armed Black)**: Momentum drift and slope sliding (`100` / `50` / `150` boost / `-30` reverse), runs over ground enemies, pushes off enemy snowmobiles, animated track belt & snow sprites, auto-aiming dual machine guns on the black model (`±30°`, 8 blocks, 3 dmg/tick), and lethal-drop `letGo` (> 154 fall speed) causing the abandoned vehicle to explode on impact.
  * **Quadbike (TR3 `VEHICLE_QUADBIKE`)**: Reuses `Vehicle` physics with TR3's 29-animation `LARA_UPV` (slot 11) state machine, stationary turbo rev-boost (`DASH` + gas), enemy ramming, water bail-out (`FLAG_SUBMERGED`, sinking to the floor), and engine audio (`152..156`). Mounts skip same-frame `move()` and `checkInteraction()`; dismounts and save loads restore `Lara::animModel` (`LARA`, base 0) rather than `LARA_SKIN` (`2315`) so TR3 animations never index out of bounds.
  * **Save/Load**: The kayak, the mine cart and the underwater propeller keep Lara on them in a save. The other mounted states (boats, snowmobiles, quadbike, zipline, special anims) are not serialized into Lara's state; loading dismounts Lara cleanly and restores `animModel` before `Character::setSaveData()` while preserving vehicle world positions.
* **Traps & Mechanisms**:

| Object / Trap | Finalized Condition & Processing (`objects.h`, `objects_tr1/2/3.h`) |
|---|---|
| **Springboard** | Triggers when Lara is alive, grounded (`stand != STAND_AIR`), on the same sector & floor height, and board is `STATE_OFF`. Launches at `vy = -240` (`ANIM_FALL_FORTH`); horizontal speed uses current anim speed (negative if walking/hopping back), or `ANIM_LANDING_RUN` speed if holding `FORTH` during landing. Re-arms once `STATE_ON` returns to `STATE_OFF` (29 frames). Also launches snowmobiles (`vy = -200`). |
| **Darts & Floating Discs** | `Dart` updates `roomIndex` across portals every frame via `getSector()` and destroys only on `pos.y >= info.floor` (walls/floors, ignoring ceiling so Floating Islands discs spawned above ceiling fly properly). Deals 50 damage once. |
| **Rolling Boulders / Drums** | Activates from idle into rolling (TR2 moves by anim speed and traverses object floors), triggers `HEAVY` each tick, stops via `testStopTR2()` wall/ceiling checks. If a flipmap removes the floor beneath a stopped boulder (`isFloorGone()`), `Level::updateBodies()` reactivates it to hop and fall onto the new floor. |
| **Blades & Spikes** | `TrapSpindle` reverses 180° at `NO_FLOOR`; `TrapBladeWall`/`TrapBladeStatue` damage via blade/sword mesh masks; `TrapSpikeWall`/`TrapSpikeCeiling` advance until floor change or 1024 above floor and reset on deactivation; all traps check `touchLara()` (adjacent room + expanded local bounds + optional sphere check). |
| **Icicles** | Triggered `STATE_BREAK → STATE_FALL` (gravity, `200×30dt` damage); on landing, switches to shard mask `0x2B` (persisted in saves). |
| **Propellers, Fans & Saw** | Active while `isActive() && !flags.once`; `SAW` is always solid; spinning propellers/fans deal `200×30dt` damage, and air/plane propellers disable `isCollider()` immediately upon stopping (`PROPELLER_WATER` after stop anim finishes). |
| **Breakable Windows** | `WINDOW_1` shatters on Lara/enemy gunfire (`getShotHit`) or Lara running impact (`>= 50` normal speed); `WINDOW_2` shatters on trigger. Shatters panes without fire fx, leaving frame mesh 8. In TR3 `WINDOW_1` also shatters by rockets, grenades and harpoons, and `WINDOW_2` (the exit walls of *Crash Site*, `isRocketWall`) only by the rockets of the mounted gun (`Projectile::mounted`: radius 2048, damage 60), with no glass sound. |
| **Bell, Gong & Lava Bowl** | `Bell` rings on Lara gunfire and fires `HEAVY` while swinging. `Gong` accepts `KEY_ITEM_2`, spawns `GongBonger` (plays track 61 + shake at frame 41, fires `HEAVY` at frame 79). `LavaBowl` pours `HotLiquid` for 210 ticks, forces flipmap 4 at tick 150, and stops loop audio when the last drop lands. |
| **Elevator (Opera House)** | 2×2 shaft dynamically computes floor/ceiling per door state (`liftFloor()`, closed doors act as walls); waits 3 s then descends `22×256` when active or returns when inactive, syncing Lara's Y position. |
| **Earthquake, Helicopter, Alarms & Ambient** | `EarthquakeTR2` shakes/plays rumble and randomly activates same-room `TRAP_FLAME_EMITTER` or `TRAP_CEILING_1`; `Helicopter` spins until `flags.once` then takes off and hides; `SoundAlarm` (flashing light + loop), `ClockChimes`, `DoorBell`, `BurglarAlarm`, `SoundSource` (birds/water drops). |
| **Keyhole Alignment** | For TR2 (TR3 draws no key in the hole), `KeyItemInv::initPose()` runs 3×3 Jacobi eigendecomposition on the key mesh vertices to orient the narrower blade end into the keyhole plate (40% inset) and locks its transform matrix. |
| **TR3 Objects (`objects_tr3.h`)** | `TorchFlame` (harmless core + up to 16 rising flame licks using 4 puff sprites + dynamic light/sound), `SideFlame` (`PARTICLE_FIRE_4` horizontal flame jet: 60 frames resting, a 64-frame burst; Lara in the box along the jet from 512 behind the emitter, 256 to each side, between 384 over and 128 under it catches fire, or takes 5 in the last 9 frames, as `M_TR3_SideFlameDetection`), `FireEmitter` (`PARTICLE_FIRE_1`/`3` floor fires: 5 damage a frame and ignition within 450 only when Lara is within 600 across and the emitter lies between the top of her bounding box and 100 under her feet, as `Lara_IsNearItem`; the puffs are visual only), `PiranhaShoal` (1 leader + 24 boids, attacks Lara in `anchorRoom` at 4 dmg/tick within 256 radius, or the fallen raptor carcass at its height, rendered as shimmering dynamic triangles with half a sprite each: `MISC_SPRITES` 10 piranhas, 11 tropical fish), `Quadbike` (reusing `Vehicle`), plus TR2 trap reuse for `TRAP_WALL_KNIFE_BLADE` and `TRAP_SPIKES_VERT` with TR3 spike audio (`147`/`145`). |

### 12.7 Graphics, Shaders & Rendering

See also Section 8.9 (Lighting & Shading Pipeline) and Section 8.10 (Performance & Optimization Mechanisms).

* **HD Texture Packs (`Level::loadHDTiles`, `blendHDTile`)**: Loads `texture/<LEVEL>_<tile>.png` (and `.jpg` on OpenGL via `stb_image`). Takes the picture of the pack plus the tone of the original (`orig - down(hd)` per original texel, blurred over 5×5 texels so the texel noise stays out), faded to the bilinearly upscaled opaque original near texture edges (`OL_TEXTURE_PACK_MIX`, default `1.0`). Auto-downscales to fit `min(8192, GL_MAX_TEXTURE_SIZE)`, processes in parallel (`parallelFor`, up to 16 threads), and exports padded originals via `OL_DUMP_TEXTURES=1` (automated by `src/tools/texture_pack.py`). The script exports with the software renderer and SDL's `offscreen` driver (no window, no D3D12 under WSL), a temporary `HOME`, and the levels of `data/` and `cuts/` in any case; the game runs in a temporary folder of links to them, so it doesn't load (or fail on) the old pack. It upscales in `texture/.pack-<model>/`, kept after a stop to go on from, and moves the tiles over only when all are done. Where there is no `realesrgan-ncnn-vulkan` (ARM64) the script starts itself again (`--worker`) with the Python of a venv in `~/.local/share/openlara/ncnn` and runs the models in the `ncnn` package, in parts of 128 texels when less than 4 GB is free; a result whose 8×8 block colors are off the original is refused (GPU: again on the CPU). An `ncnn.Mat` made of a numpy array doesn't keep the array alive: hold it until `extract()`, or parts of the picture smear. The Real-ESRGAN downloads are pinned by SHA-256.
* **Normal Maps (`Atlas::makeNormalMap`, `compose.glsl`)**: Generates tangent-space normal maps in parallel via 3×3 smoothing, `makeHeights` and a Sobel filter. `makeHeights` lets only thin dark lines sink in (morphological closing less the luminance, depth limited), as luminance taken for height embossed the outlines of wall paintings (*Lud's Gate*); its reach stays inside the 4-texel atlas border; applies screen-space derivative (`dFdx`/`dFdy`) bump lighting to `TYPE_ROOM`. The strength is fixed (`BUMP_STRENGTH`, `0.8`); `OL_NORMAL_MAP=0` turns it off, `OL_BUMP` changes it.
* **Surface Stains (`stainColor` in `compose.glsl`, `Atlas::darkColor`)**: The *Surface Stains* setting (`effects.grime`, `0..10`, default `4`; the shader takes half the value shown) lays procedural noise over the room faces: large stains, streaks down the walls and fine grain, by world position so it goes on across textures; grain fades out before it gets finer than a pixel. The stains take the color of the darkest quarter of each texture, not black; `Atlas::darkColor` works it out at load and keeps its red and green parts in blue and alpha of the normal map (the shader gets the normal's z from x and y). The brighter a texel, the less it takes (down to a fifth), as grain on a bright smooth texture looks like paper; bright blue ones (snow, ice) stay nearly clean. Rooms pass `uMaterial.z` = `0` for flat (reflections, animated textures of TR3) or `1 + strength`. Drawn at filtering `HIGH` only (`Settings::getGrime`); below it the option reads *Off* and keeps its value. Needs normal maps, so desktop OpenGL and GLES with derivatives only.
* **Distance Fog & Sky (`compose.glsl`, `sky.glsl`)**: Quadratic exponential fog starting after 3 blocks (`3072`), configurable via *Fog Distance* / *Fog Color* settings or `OL_FOG` / `OL_FOG_COLOR`. TR1 preserves original black clear color for open ceilings; TR2+ matches clear color to fog color. Sky smoothly blends into horizon fog and bridges the TR2 sky band seam; cloud/sun presets added for TR2 outdoor levels.
* **Dynamic Lights (`EffectLight`)**: Room-tracking dynamic lights (lighting quality `MEDIUM`+) attached to `Flame`, `TrapLavaEmitter`, `Explosion`, `FlameStream`, and `TorchFlame`.
* **Molten Lava & Shader Flames (`water.glsl`, `Level::renderLava`, `renderFlames`)**:
  * Rooms with lava floors (`room.lava`) are excluded from water shaders, caustics, and underwater tint; when water quality is `HIGH` (OpenGL/WebGL), procedural FBM flowing lava with floating crust, glowing veins, and bursting bubbles renders on top, while lava emitters spawn cooling blobs + sparks + flickering light. Submerging the camera in lava applies a dark red overlay (`renderLavaTint`).
  * Burning Lara and flame traps render procedural FBM billboard flames and rising embers/smoke (falling back to original sprites on lower quality). The fixed fires of TR2 (`TRAP_FLAME_EMITTER`: torches and fire traps) are drawn at half the size about their foot (`Flame::scale`, `FLAME_FIXED_SCALE` = `0.5`); the damage distances (`FLAME_NEAR` etc.) and the light do not depend on it.
  * Water shader adds crest/wake foam (`calcFoam`) and half-sector room-edge wave fade (`calcEdgeFade`).
  * **Murky water**: Seen from above, the picture under the surface is mixed by `0.48` with a tint that follows its own brightness, and the glints of the waves are gone (`water.glsl`).
  * **Caustics (`compose.glsl`)**: The pattern is dimmed by `exp(-depth * WATER_CAUSTICS_DIST)` (a distance of 2 blocks) below the surface, and by the light of the place (`min(1, 2 * luminance)`), so a dark floor gets none. Dim the light here, never the texture of the caustics: clamping that wiped the pattern out.
  * **Shore triangles (TR3)**: The water triangles in the dry sectors of a sloped shore are taken out of the room mesh, and the mask of `WaterCache` covers those sectors instead (`hasDryShoreWater`), so there is one surface without a seam.
* **Graphics of TR3** (the lessons and figures are in Sections 8.3 and 8.6):
  * **Water of the falls and the kayak (`water_fx.h`, `WaterFX`)**: The mist, the wake and the splashes of the original. The amount goes by the water quality (about half at low, the original at medium, rising spray besides at high).
  * **Rapids and falling water (`rapids_mist.h`, `WATER_MIST`)**: At water quality `HIGH` the water textures of *Madubu Gorge* are covered by running water (`rapidsWater`) and threads of falling water (`fallWater`). Where a fall ends at a pool, `addPoolCrests` makes the spray and `updateDrops` the waves in the water simulation.
  * **Falls without an item (`pool_falls.h`, `PoolFalls`)**: Falls that are only animated faces get the mist and waves of a `WATERFALL` item where they end at a pool, less for the low ones, the 8 nearest within 10 blocks. Water quality `HIGH` only, as it is an addition to the original. Those with an item within a block are left to its trigger, *Madubu Gorge* to `RapidsMist`.
  * **Rain and snow (`weather.h`)**: Fall in outdoor rooms only, the *Weather* option (`effects.weather`) turns them off. Rain in *Jungle*, *The River Ganges*, *Madubu Gorge*, *Thames Wharf* and *City*, snow in *Antarctica* and *Meteorite Cavern*. Drops that hit water near the camera make small ripples in the water simulation (`WaterCache::addDrop`).
  * **Sky (`TR::getSkyParams`)**: At lighting quality `HIGH`, clouds and a sun set for each level (`SKY_CLOUDS`) over the original sky.
  * **Lights and electricity**: Turning alarm lamps, flickering tubes and pulsing lights (`DynamicLight`), the arcs of the electric floors and fences (`electric_fx.h`), and the ribbons of Puna's lightning.
* **Visual Polish & Robustness**:
  * **Interactive Object Highlight (`getInteractGlow`)**: Subtle sine-wave brightness lift on switches, unused key/puzzle holes, unused detonators, and Midas Hand (turns off once used), and on the items to pick up except the TR3 artefacts, crystals and flares, which have a light of their own. Not in the original.
  * **HD Lara Face**: Optional `texture/LARA_HEAD.png` (+ `LARA_HEAD_ANGRY.png` and `LARA_HEAD.txt`) mapped exclusively to head polygons via cloned `HEAD_CLUT`.
  * **Visible Room Deduplication**: `getVisibleRooms()` merges portal bounds when re-entering an already-visible room, eliminating room overflow flicker in large open levels (e.g., *Floating Islands*).
  * **Animated Texture Crossfade**: Blends between consecutive animated texture frames using `animTexFrac` overlay. The frames shift every 5 of the 30 Hz ticks (1/6 s) in TR1 and TR2, every 5 of the 60 Hz ticks (1/12 s) in TR3.
  * **TR3 Blood Spray (`BloodSpray`)**: 6–13 flat billboard particles simulating gravity and color fade over 24 ticks. In water it is a red cloud lying level that spreads for 180 ticks (at most 16 at once); seen from above it is drawn before the water surface (`renderSubmergedBlood`), and additive sprites get no underwater haze.
  * **Hardware Clamping & GLES 2 Fallback**: Settings (`SETTINGS_VERSION = 11`, backward-compatible with v7–v10) clamp to GPU capabilities on load; WSL Mesa D3D12 caps water quality at `MEDIUM` to avoid GPU hangs; SDL2 falls back from GLES 3 to GLES 2 during both window and context creation for GPUs without GLES 3 (e.g., Raspberry Pi 3 VideoCore IV).

### 12.8 Audio & Music

* **Deduplication & Per-Instance Loop Control (`src/sound.h`)**:
  * `Sound::playAgain()` updates existing playing `UNIQUE`/`REPLAY` channels before allocating a sample stream, avoiding per-frame allocations (ignoring stopped channels pending release).
  * `Sound::stop(id, &pos)` stops only the channel bound to a specific object's position pointer — applied across flames, boulders, flip effects, alarms, propellers/saws, spindles, lava bowls, snowmobile drivers, Xian knights, and the Dragon.
  * `Sound::noOutput` immediately drops playback requests when no audio device can be opened (preventing channel exhaustion). SDL2 dynamically allocates buffers to match `obtained.samples`.
* **PC Music Packs & SFX**: Searches `music/TrackNN.ogg` automatically for TR2 PC tracks, adds `TRACK_TR2_SECRET (47)`, TR2 cutscene subtitle mappings, missing TR1 SFX (raising block, sand, power-up, trapdoor), and TR2 ambient/event SFX (birds, water drops, clock chimes, doorbell, alarms, flood, chandelier).

### 12.9 Code Architecture & Known Differences

* **Modular Headers**: Game-specific enemy and object classes are separated into `src/enemy_tr1.h`, `src/enemy_tr2.h`, `src/enemy_tr3.h` and `src/objects_tr1.h`, `src/objects_tr2.h`, `src/objects_tr3.h`, keeping shared base logic in `src/enemy.h` and `src/objects.h`.
* **Known TR3 Differences**: the best assault and lap times aren't kept in a file; Lara's lean on the boat, the ribbon wake of the propeller and the pilot flame of the wall jets are missing; Sophia's shield is drawn with puffs and rings; the boat of Antarctica and the quad bike aren't saved while she rides them; the axe warriors (`TribesmanAxe`) and the crocodiles still have simpler rules than the original; the kill-all triggers of Coastal Village and Temple Ruins do nothing.
* **Looped samples of TR3**: a sound of mode 3 plays on until `Sound::stop(id, &pos)`, whoever plays one stops it once it is done (the flamethrower, the cleaning robot, the earthquake).
* **Ticks**: code behind `think()` runs 30 times a second, so it counts ticks and never multiplies by `Core::deltaTime` (the lightning of Puna took twice as long at 60 frames a second).
* **TR3 creature framework (`src/creature_tr3.h`)**: `CreatureTR3` thinks 30 times a second in the units of the original (65536 in a circle, squared distances): `control()` alive, `die()` and `dying()` dead, `chooseFoe()`, `goal`/`required` states, AI markers as bits, `Joint` turns on top of the animation. Used by `src/humans_tr3.h`, `src/bosses_tr3.h`, `src/mutants_tr3.h` and `src/gym_tr3.h`; `src/traps_tr3.h` has `TrapTR3::tick()` and `src/rides_tr3.h` the vehicles.
* **Trigger time as a setting**: `Controller::setTriggerTime()` takes the time of the triggers of the ceiling spikes, pendulums and fire heads. `flags.unused` has 3 bits only, so a trap that needs the number itself keeps and saves its own (`FireHead::time`).
* **Boxes**: `Character::box` and `zone` start as 0 (they were left unset for a creature placed out of the boxes), and `Level::getRandomBox()` returns `NO_BOX` for a zone without any, which divided by zero.
* **Known Minor TR2 Differences** (no impact on main progression):
  * No Assault Course timer clock in Lara's Home.
  * Directional hit-flinch animations remain TR1-only.
  * No fade-out at the end of the *Home Sweet Home* ending scene.
  * Fixed-camera "locked against Look/weapons" flag is not enforced (TR1 & TR2).
  * Dropped underwater flares drift slowly on the seabed, so pickup position may differ slightly.
  * Birds/bats attacking a wading Lara aim for her head above water rather than diving underwater to her feet (behavior matches original on water surface and across different fly zones).

---

## 13. Standing Jump Teleporting to the Top of a Wall

### 13.1 Symptom
Lara jumps straight up at the foot of a wall and, instead of catching the ladder or the ledge, stands at once on the floor at its top (*The Great Wall* room 83: 12,800 units up). It came only now and then, more or less often by platform. Action and Forward have no part in it; the jump alone does it.

### 13.2 Cause
1. In a standing jump (`STATE_UP_JUMP`) Lara drifts about 2 units ahead per 1/30 s.
2. `Collision::checkHeight` took a ceiling ahead for a wall only when it was lower than her feet (`info.ceiling > pos.y`), not her head. A wall open at its foot, with the opening higher than the floor she stands on, did not stop her.
3. The room in the air follows the middle of her body. When it changes to the room above and her center crosses the sector border on the next update, the floor of that room beyond the border, high above, is the one she gets.
4. As she starts to fall, `getStand` puts her on that floor.

She has to cross the border in just that one update. The spot is as wide as the drift of one frame: about 2 units at 30 FPS, 1 at 60, 0.5 at 120. This is why it depends on the platform and seems random.

### 13.3 Fix
The original stops a jump straight up at a ceiling ahead that comes more than `192` below the top of the head (`bad_ceiling` in `M_UpJump`, TRX `lara/col/jump.c`). `Collision` takes this limit as `maxCeiling`, checked on the front probe only, and `Lara` passes `LARA_JUMP_CEILING` (`192`) while `stand == STAND_AIR && state == STATE_UP_JUMP`. Every other move passes no limit and collides as before.

Commit: `4fa8f54`.

### 13.4 Scope: Standing Jump Only
- Forward, back, side and running jumps are left as they are **on purpose**. The scan of all levels found the same teleport at 74 places for the forward jump (218 for the standing one), but the spot is hard to hit in play, while the jump-and-grab rules of Section 8.8 were tuned over many fixes and would all need checking again.
- Should a forward jump ever be reported, pass the limit for that state too and repeat the comparison of 13.6.
- *Area 51* room 134 (the pit under the guard tower) showed it in the scan too, but no way leads into that room.

### 13.5 Test Locations
Start the game with the option, do not move first, and press Jump only. After a try start the game again, as the jump itself moves her out of the spot. For 60 FPS change the one coordinate shown.

**Ladder of the report** (*The Great Wall* room 83): Jump, hold Action in the air, then Forward once she hangs. Before the fix she comes out at the top at once; now she catches the ladder and climbs it.

```
OpenLara.exe data/wall.tr2 --pos=83,58340.25,24576,67121,85
```

**Jump only**: before the fix each of these teleported Lara, now she comes down where she stood.

| Game | Command Line (120 FPS) | Rise before the fix | 60 FPS | Before the fix she |
|---|---|---|---|---|
| TR2 | `wall.tr2 --pos=83,58340.25,24576,66772,90` | 12,800 | x 58339.25 | stays at the top |
| TR1 | `END2.PHD --pos=2,34788.25,6400,37076,90` | 5,120 | x 34787.25 | stays at the top |
| TR1 | `LEVEL5.PHD --pos=29,42796,256,60400.25,0` | 4,502 | z 60399.25 | stays at the top |
| TR2 | `assault.tr2 --pos=0,37076,3833,94235.25,180` | 3,833 | the same | stays at the top |
| TR1 | `LEVEL7A.PHD --pos=9,24548.25,-6656,54484,90` | 3,584 | x 24547.25 | stays at the top |
| TR3 | `COMPOUND.TR2 --pos=65,75564,1280,60388.25,0` | 3,328 | z 60387.25 | stays at the top |
| TR3 | `STPAUL.TR2 --pos=58,49179.75,5632,64300,270` | 3,328 | x 49180.75 | stays at the top |
| TR1 | `LEVEL3A.PHD --pos=57,45040.25,-512,20692,90` | 2,816 | x 45039.25 | stays at the top |
| TR2 | `opera.tr2 --pos=117,63515.75,6656,57132,270` | 2,816 | x 63516.75 | stays at the top |
| TR1 | `LEVEL8B.PHD --pos=53,52436,2560,64539.75,180` | 2,560 | z 64540.75 | stays at the top |
| TR3 | `ANTARC.TR2 --pos=2,29727.25,-3803,21292,270` | 2,341 | the same | stays at the top |
| TR1 | `LEVEL8A.PHD --pos=42,49179.75,0,34604,270` | 2,304 | x 49180.75 | stays at the top |
| TR3 | `QUADCHAS.TR2 --pos=83,63472.25,1536,45268,90` | 2,304 | x 63471.25 | stays at the top |
| TR2 | `living.tr2 --pos=50,67556.25,0,80084,90` | 2,048 | x 67555.25 | stays at the top |
| TR2 | `floating.tr2 --pos=63,42980.25,-3072,49964,90` | 7,318 | x 42979.25 | falls back down |
| TR3 | `JUNGLE.TR2 --pos=92,44003.75,25607,84180,90` | 5,526 | x 44003.50 | falls back down |
| TR3 | `ROOFS.TR2 --pos=159,43820,-18180,50160.25,0` | 5,372 | z 50159.25 | falls back down |
| TR3 | `OFFICE.TR2 --pos=14,38884.25,-12032,54060,90` | 4,291 | x 38883.25 | falls back down |
| TR2 | `icecave.tr2 --pos=15,49364,7115,50200,180` | 3,991 | z 50200.25 | falls back down |
| TR2 | `monastry.tr2 --pos=88,68820,-2048,39951.75,180` | 3,072 | z 39952.75 | falls back down |
| TR3 | `RAPIDS.TR2 --pos=18,81892.25,-21760,24364,90` | 2,907 | x 81891 | falls back down |
| TR2 | `catacomb.tr2 --pos=3,22524.75,1792,37376,90` | 2,432 | the same | falls back down |
| TR1 | `LEVEL1.PHD --pos=9,57371.75,6656,56532,270` | 1,996 | x 57372.75 | falls back down |

- *Jungle* depends least on the frame rate, and *Assault Course* has one place for both.
- To compare, build the commit before `4fa8f54` and put it beside the new one under another name (e.g. `OpenLara_before.exe`), then start both with the same option.

### 13.6 Verification
The same jump from the same place, once with the old rule and once with the new one, comparing where it ends: 60 levels at 60 and 120 FPS, with Jump alone, with Action, and with Action and Forward (`VICT.TR2` did not load and is left out).

| Check | Result |
|---|---|
| Scan of the 218 places found before | None left |
| 48 launches of the game (24 places, those of 13.5 among them, at 120 and 60 FPS) | Teleport in 46 before, in none after |
| Jumps compared | 4,313,643 |
| Jumps that end hanging | 24,229 before, 24,247 after |
| Catches lost / gained | 8 (4 places) / 26 |
| New teleports | 0 |

- The 8 lost catches came from Lara drifting in under a lower ceiling ahead and catching what is there (*Madubu Gorge* rooms 79 and 102, *Nevada Desert* room 30). By the rule of the original the ceiling stops her there; step under it and jump.
- Nearly all the other differences are that she comes down where she jumped, and no longer creeps in under a low ceiling or over an edge.
- **Not covered by this fix**: Lara pushed aside by a solid static mesh in the air can still come out on a higher floor (up to 982, beside the meshes of *The Deck* room 15), and so she does when a test starts her inside such a mesh. Both are the same before and after, and were not seen in play.
- Checked in play on Windows with the options of 13.5: it came back with the build before the fix, and is gone with the new one.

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
