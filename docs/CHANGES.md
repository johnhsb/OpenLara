# Changes Against Upstream

**English** | [한국어 (Korean)](CHANGES.ko.md)

Baseline: [XProger/OpenLara](https://github.com/XProger/OpenLara) `3b268ca` (2026-07-26) → `main` (`v2.0beta2`).
659 commits between 2026-10-11 and 2027-01-02 across 123 files, ~58,000 insertions / ~5,100 deletions. Since `v2.0beta` Tomb Raider I, II and III share `main`.

Original gameplay behavior is the reference. When cross-checking original rules, the original script (`TOMBPC.DAT`), [tomb3](https://github.com/Trxyebeep/tomb3) (TR3), and [TRX](https://github.com/LostArtefacts/TRX) behavior were consulted without porting code. Build procedures, test harnesses, crash analysis, and lessons learned are documented in [DEVELOPMENT.md](DEVELOPMENT.md).

---

## 1. Tomb Raider II

Upstream OpenLara could load Tomb Raider II levels and walk around, while most enemies stood still and level progression was incomplete.
This fork implements what is needed to play from *The Great Wall* through the *Home Sweet Home* ending.

![Venice](screenshots/tr2-venice-goon.jpg)

### Lara
- TR2 weapons (Auto Pistols, M16, Grenade Launcher, Harpoon Gun), flares, and picking up dropped flares on land and underwater
- Ladders (climbable walls): climbing up/down, shimmying, hanging traverse, stepping off onto side floors, ladder jump and backflip
- Zipline, dedicated Airlock Wheel turning animation, Detonator plunger animation
- Picking up items in shallow water and across room portals, picking up quest items

### Vehicles
- **Speedboat**: physics, engine audio, mounting from docks/water, water spray and wake (physical ripples or sprites), gondola push/smash, Venice canal sea mine detonation
- **Snowmobile**: rideable red/black snowmobiles and armed mercenary snowmobile driver (sharing fixed-step `Vehicle` physics with the boat)

![Speedboat](screenshots/tr2-venice-speedboat.jpg)

*Speedboat in the Venice canals. Wake and foam feed into the water simulation.*

### Enemies
- **Venice & Opera House**: Masked Goons (1–3), Club Thugs (1–2), Shotgun Goon, Dogs, Rats
- **Offshore Rig & Wreck**: Gunmen (1–2), Flamethrower Goon, Scuba Divers with harpoons, Sharks, Barracudas, Moray Eels (1–2)
- **Tibet**: Mercenaries (1–3), Yetis, Bird Guardian (Talion guardian), Monks (1–2), Eagles
- **China**: Xian Statue Warriors (Spearmen & Sword Knights), Giant & Small Spiders, Knife Throwers, Tigers, Marco Bartoli and the Dragon
- Original pursuit/escape mood decisions, gunfire accuracy, attack ranges, ambush hiding before trigger, and faction combat (Mercenaries vs. Monks)
- Violent enemies (Bird Guardian, Yeti, Giant Spider, Shotgun Goon, Dragon, Snowmobile Mercenary, Rifle Mercenaries, Tiger, Shark, Xian Warriors) pursue Lara anywhere in the same zone regardless of distance
- Dead enemies drop items they were carrying (placed at the same room and coordinates)

### Traps & Mechanisms
- Rolling spindle blades, wall blades, statue blades, spike walls, spike ceilings, icicles, saws & hooks, rolling boulders & drums
- Breakable windows, springboards, bells & gongs, lava bowl, alarms & flashing beacons, propellers & fans
- **Springboards**: launch Lara in the direction she faces at her current speed once grounded (forward even when sliding backward; backward only when walking/hopping back). Holding Forward upon landing launches her forward at running-landing speed, while no directional key bounces her in place (matching Remastered, with fall damage per landing). Re-arms once the pad returns to rest (29 frames, ~1 s). Also launches snowmobiles
- **Opera House**: crumbling stage boards, swinging sandbags/crates, elevator shaft and doors
- **Dragon's Lair** earthquakes, **Diving Area** helicopter and dying monk

### Progression
- Script-granted starting items (the Seraph in Tibet/Monastery, Home Key, pistols after weapon-stripped levels) are preserved across level transitions and level-start saves
- The start of a level gives and takes what the script of the original does: *The Great Wall* starts with the shotgun, a medipack of each kind and two flares (TR3 *Jungle* with the medipacks and flares), the Nevada prison leaves a small medipack. A level that takes the guns takes only what its script names: *Natla's Mines* the guns and the scion (Lara keeps her ammo and medipacks), the *Offshore Rig* the guns (ammo, medipacks and flares stay, the ammo of a gun as its boxes), the house and the Nevada prison everything but the artefacts, and *RX-Tech Mines* the artefacts
- Collecting all 3 secrets awards level-specific secret rewards, plays the secret chime (`TRACK_TR2_SECRET`), and shows TR2 level statistics and original script level names
- Level start cutscenes (Offshore Rig cell wakeup, Home Sweet Home), and *Home Sweet Home* ending sequence (`KillToComplete`)
- PC music pack (`music/TrackNN.ogg`) playback and ambient sounds (birds, water drops, clock chimes, doorbells, alarms)
- TR2 anti-triggers, `HEAVY` triggers, and `COMBAT` triggers (only when weapons are drawn)
- Keys inserted into keyholes automatically align to the keyhole plate based on their mesh geometry (TR2). TR3 leaves no key in the hole, as in the original
- The keys of TR2 sit in the middle of their holes again, also in older saved games; since 2026-12-15 they were drawn up to 111 units off

---

## 2. Original Behavior (TR1 & TR2 Common)

![Bartoli's Hideout roofs](screenshots/tr2-venice-roofs.jpg)

*Bartoli's Hideout roofs. Before detonation, jumping should not reach the ledge, matching the original.*

### Jumping & Ledge Grabbing
- **Jump height**: The original adds one tick (1/30 s) of gravity before moving. Compensated high-frame-rate displacement so jumps follow the exact original trajectory at any refresh rate instead of climbing ~4% higher
- **Ledge grab**: Grabs only on the tick the hands cross the ledge; removed snapping upward from below the ledge
- **Head room for a ledge**: A ledge is caught only with free space over her own place too, as in the original; under a grating that goes on over the next sector she took its top there for a ledge and climbed up through it (London in TR3)
- **Take-off**: Take-off animations maintain height past ledge edges and when started on a downward slope until the jump command executes (preventing the 125+ drop before liftoff in *Bartoli's Hideout*)
- **Standing jump at a wall**: A ceiling ahead lower than Lara's head stops a jump straight up, as in the original; at a wall open at its foot she could come out at once on the floor at its top (*The Great Wall*: the ladder of room 83)
- Jumps hitting a ceiling start falling slowly (`velocity.y = 1`), and airborne room resolution uses mid-body height
- Hanging and pulling up across stacked rooms, steep ledges, low ceilings, and room-border ledges
- Sliding allows up to 2 clicks (`512`) of ascent so Lara does not get trapped in sloped pits (*The Deck*)
- Sliding moves horizontally at the full animation speed (`50`) rather than along the slope surface, so steep slopes do not slow Lara down to 28–40 and let chasing boulders (*Temple of Xian*) catch up 2–3× too fast
- Forward-jump left/right steering turns at 1°/frame (30°/s), curving the jump trajectory with Lara's facing
- Mid-jump ledge probes look `LARA_RADIUS` (`100`) ahead after movement and collision pushback, preserving pre-wall jump speed so ledges blocked underneath by closed doors cannot be grabbed (*Emperor's Tomb* barred gate)
- Backward jump + Action searches the ledge Lara faces, grabbing the edge she just jumped off
- Solid static meshes in nearby rooms overlapping Lara's body (`hitStatic`) block both ledge grabs and pull-ups (preventing climbing onto pedestals holding statues to hit flip triggers in *Emperor's Tomb* room 17)
- A fence standing right on the edge of a ledge keeps Lara from pulling up through it, she can only hang there, and fences and other solid static meshes stop her also when they belong to a neighboring room (TR3 *Thames Wharf* room 86: she climbed through the fence and walked out through the one behind)
- Lara no longer gets stuck in a crate that stands next to a wall or a fence when she jumps down onto it (TR3 *Antarctica* rooms 47 and 127): it pushes her out on the other side as in the original, in all three games. A game saved with her stuck in there gets her out too
- A camera of a trigger set to 1 second shows its place that long, not for a single frame (TR3 *Thames Wharf*: the trapdoors that open as the cleaning robot runs into the electric panel)
- Landing a jump on a steep slope with forward held, Lara runs two more steps before she slides, as in the original: they take her over the top of a slope the jump just reaches (TR3 *Thames Wharf*: secret 4 in the bell tower)
- TR2 and TR3: Lara picks up an item up to 256 behind her (a quarter of a sector, it was 100, the reach of TR1), as in the original; near a ledge or a wall she takes it from where she stands

### Collision & Movement
- Pushback into walls, steps, or low ceilings is rejected (`canPushTo`); static meshes with zero-size collision boxes are passable
- A pushed block that fills its place up to the ceiling is a wall, as in the original: Lara climbs on over it where the climbable wall continues (TR3 *Aldwych* room 110: with the block in the opening she stopped halfway up to the secret), and enemies no longer walk into it
- A crumbling floor over her head no longer pushes Lara sideways into the wall when she jumps, and up onto the ledge beyond it (*Aldwych* in TR3, *Living Quarters* in TR2); a push into a wall is rejected in the air too
- Lara cannot walk through enemies; dead T-Rex blocks movement; enemies behind closed doors cannot push or hit Lara (`walledFrom`)
- Shimmying stops where the ledge slopes more than `1` click per block along the wall (the original stops where the hands are `60` apart in height), and a blocked shimmy keeps her where she hangs: on slopes of `3` and more the shimmy went on while she rose up (or sank down) along the slope. A slope of `1` lets her pass whichever way she faces (a rounding error could stop her facing three of the four ways)
- Objects and enemies do not push Lara while hanging, shimmying, climbing ladders, or pulling up (fixing closed doors underneath ledges pushing Lara off in *Emperor's Tomb*)
- Swimming sideways out of a water room into a dry room (over the edge of a waterfall) makes Lara fall forward at her swimming speed instead of swimming on in the air (`LaraControl`)
- Ladder climbs stop under closed trapdoors (the climb ceiling includes object ceilings such as `TrapDoorCeiling`), and shimmying sideways on a ladder next to a solid wall sector no longer reads the wall's tilted no-height ceiling as a gap, which made Lara let go with her feet
- The tilted no-height floor of a wall sector above a ladder is no longer read as a ledge, which stopped Lara halfway up the ladder (TR3 *High Security Compound*, room 92)
- Wading stops at near-surface ledges and treats steep uphill slopes as walls; climbing out of water rejects steep slopes; water currents carry Lara cleanly across overlapping path boxes
- Lara no longer swims below the surface as if she were on it, after coming up under a rock over the water or being pulled down by a current (TR3 *Coastal Village*); she dives instead, as in the original
- Lara slides down a steep slope in shallow water instead of standing on it, and no longer swims through the floor when pushed aside from a wall
- Lara hanging on a climbable wall moves to both sides under a sloped top (TR3 *Crash Site*)
- Jumping at a climbable wall Lara catches it as low as in the original (TR2 and TR3): falling, at the line her hands pass, a click (256) or two under the place she was pulled up to
- A game saved in the doorway of an open door no longer drops Lara from the sky when loaded (TR3)
- Traps deal damage only when Lara is actually inside their room/bounds (`touchLara`)
- Wall checks between two bodies test the floor at each step along the line so lower enemies on slopes are not falsely occluded
- Vehicles drive across triggered object floors such as closed trapdoor bridges (*Tibetan Foothills*)
- Stopped rolling boulders drop when the floor beneath them disappears (e.g., snowballs over cracked ice)
- **Darts & Floating Discs**: Update `roomIndex` across portals while flying and break only on floors or walls (fixing TR1 darts vanishing at room borders and *Floating Islands* discs spawning above room ceilings and exploding into sparks without flying)

### Triggers, Enemies, Audio & Camera
- Only `heavy` objects fire `HEAVY` triggers; one-shot anti-triggers permanently disable their target
- Returning timed switches process their return toggle before accepting a new press (preventing inverted door states)
- Flip effects run only when a flip actually occurs; looping flip-effect sounds stop cleanly and missing TR1/TR2 effects were added
- TR2 objects with looping sounds (Ice Palace lava bowl, snowmobile driver engine, Dragon fire, flame streams, burning Lara, propellers/fans/saws, rolling blades, alarms, flying Xian Knights) stop their own channels (`Sound::stop(id, &pos)`) when done; `Sound::playAgain()` reuses active channels without per-frame stream allocations
- Lara plays the hit sound once per enemy contact in TR2
- Original aiming line of sight (`trace`), head-aim fallback when an enemy's chest is occluded, and deterministic path waypoints preventing corner pacing
- Enemies rebuild their path after loading a save (saves store `targetBox` but not `path`, fixing enemies running toward stale waypoints in *Atlantean Stronghold*)
- Attacking enemies follow their path around the walls in the Windows build too: they often ran straight at their target and stuck at a wall between (in TR3 *Aldwych* a punk never got to the point where he sets off the train, and the ticket gate stood open without a ticket)
- **Enemies in shallow water**: A walking enemy in a water room takes its box from the sector at the top of its body rather than its feet (`Creature_Animate`), so an enemy wading in shallow water stays in the ground zone above the water and keeps chasing Lara instead of being shut in the water room's separate zone (TR3 Crash Site swamp T-Rex and raptors). On dry land the box is the one at its feet: the T-Rex no longer runs on the spot for good where its head reaches into the room above
- **Enemies at a closed door**: They went up to the door with their centre, so half of the body came out on the other side. At a shut door they now keep back by the reach of their arms, legs and head, as far as there is room behind them
- **Enemies leaving shallow water**: Where the water room ends in a wall but the ground goes on in the room above, a wading enemy now walks out over the bank instead of running against it for good (TR3 Crash Site raptors). Ways that were open before are unchanged, and shut doors still stop it
- **Enemies in deep water (TR2 & TR3)**: A land creature whose head gets into a water room drowns and drops what it carries, as in the original; in TR1 they never drown. Flying creatures pull up over water and swamps
- Wall clipping pushes enemies away from their **current sector edges** by `radius` instead of box ends, fixing enemies teleporting between opposite ends of long boxes
- Moving enemies overlapping another moving enemy within 3D `radius` in the same room cancel that frame's move in TR1/TR2 (`overlapsEnemy`), preventing hundreds-of-units push jumps; as in the original only one of the two waits (it tests the creatures ahead of it in the room's item list), so two overlapping enemies no longer both freeze in place (*Lost Valley* wolves)
- Pulling the dagger from the Dragon halts its animation while sinking (preventing it from standing back up if pulled during resurrection and triggering a duplicate dagger scene/skeleton)
- Trigger and `HEAVY` cameras retain their viewpoint properly; default FOV restores after cutscenes
- The TR2 airlock (`AIRLOCK_SWITCH`) and the TR3 wheel (`WHEEL_SWITCH`) are two objects, as in the original. The airlock fires its trigger once, as soon as its wheel turns, so the door opens with the wheel; the wheel fires as any switch once it has turned and Lara stands again: it fired as it began to turn, in her special animation where no trigger is tested again, so its camera showed what it moved for a single frame (the shelves closing over the spike pit of TR3 *Coastal Village*)
- A TR3 wheel turns back again, as in the original: it turned once only, so a wrong one of the four wheels of *Antarctica* left the door of the generator room shut for good
- A used puzzle hole plays the animation of its done model, as in the original: the barrier Lara breaks with the crowbar in *Antarctica* stayed whole, the prayer wheels of the *Barkhang Monastery* stood still
- Fires find Lara as the original `Lara_IsNearItem` does (`Controller::nearPoint`): within the distance across and with the fire between the top of her body and 100 under her feet, not a sphere around her body. A fixed flame (`TRAP_FLAME_EMITTER`) burns her 3 a frame in TR1 and 5 in TR2 within 600, sets her on fire within 300 (TR1) / 450 (TR2) and then leaves her alone 100 frames; a flame on her burns 5 a frame in TR1 and 7 later; the flamethrower and dragon fire (`FlameStream`) reach her within 350; a lava ember (`TrapLavaEmitter`) hits within 200 for 10 and goes out on the floor or the ceiling, as the original, instead of bouncing on and hurting her where it lay
- The camera no longer stays inside solid blocks it cuts through while moving (`MoveCamera`: outside its room's height it moves back toward Lara to the wall), and a point inside a block standing over a hole to the room below counts as blocked for line of sight

---

## 3. Graphics

![Upscaled textures](screenshots/tr1-lost-valley-textures.jpg)

- **Texture Packs**: `texture/<LEVEL>_<tile>.png|jpg` replaces level tiles with the picture of the pack in the tone of the original, keeping original colors, tile seams, and cutout edges intact without doubled outlines; loaded across all CPU cores; nets of wires a texel thin (chain-link fences) are cut along straight lines through their texels instead of their steps
- **Normal Maps**: Generated from the thin dark lines of the textures (joints, cracks) via Sobel filtering to add surface relief to rooms; paintings on the walls stay flat
- **Surface Stains**: Stains, streaks and fine grain over the rooms, in the dark color of each texture and fainter on bright ones, so that upscaled textures don't look too clean; drawn at high filtering only, strength configurable in options (it takes the place of *Surface Relief*, whose strength is now fixed)
- **Distance Fog**: Starts 3 blocks out with smooth quadratic falloff and blends seamlessly into the horizon sky; distance and color configurable in options
- **Sky**: Clouds and sun for TR2 outdoor levels, toggleable in options
- **Dynamic Lighting**: Fire, explosions, lava emitters, torches, and flares illuminate surrounding and neighboring rooms
- **Cutscene actors (TR2 & TR3)**: The fourth actor stood in the wrong place and was not to be seen (`CUT3` of both games), it is in its place now. An actor who walks into another room takes the light of that room, as in the original (the man in the snow of TR3 `CUT3` was black)
- **HD Lara Face**: `texture/LARA_HEAD.png` (and optional `LARA_HEAD_ANGRY.png`) replaces Lara's normal and angry facial textures
- **Animated textures (TR2)**: The water and the other animated textures run at the speed of the original, 6 frames a second as in TR1 (it was 3)
- **Water**: Seen from above the water is a little murky, with a tint that follows the light of the scene, and without the bright glints on the waves. The caustics on the floor fade with the depth of the water and with the light of the place. The triangles of water at a sloped shore (TR3) are part of the same surface, with no seam to the rest
- Crossfaded animated textures, cutout edge refinement, and speedboat wake/foam in the water simulation
- **Molten Lava Pits**: Water sectors above lava floors are excluded from the water shader (*Temple of Xian*, etc.). On High water quality (OpenGL/WebGL), a procedural lava shader renders flowing magma, floating crust plates, and bursting bubbles (original crust geometry renders otherwise). Lava emitter blobs trail from yellow to dark red with occasional sparks and subtle flickering orange light. Submerging the camera in lava applies a dark red tint instead of underwater cyan fog and air bubbles. The 6 sectors missing lava floor data in *Emperor's Tomb* room 91 are patched automatically
- **Shader Flames**: Burning Lara and flame traps render procedural noise flames on High water quality (OpenGL/WebGL) with rising embers and smoke (falling back to original sprites otherwise). The torches and fire traps of TR2 are drawn at half the size of the original sprite, the distances at which they hurt stay those of the original

![Sky and fog](screenshots/tr1-vilcabamba-sky.jpg)

![Water](screenshots/tr1-cistern-water.jpg)

![Molten lava](screenshots/tr2-xian-lava.jpg)

*Molten lava pit in Temple of Xian: flowing lava, crust plates, bursting bubbles, and emitter blobs/light.*

![Burning Lara in lava](screenshots/tr2-xian-lava-death.jpg)

*Inside a lava pit: dark red view replaces underwater tint while shader flames engulf Lara.*

---

## 4. Quality of Life

![Midas hand](screenshots/tr1-midas-hand.jpg)

- **Interactive Object Highlight**: Switches, keyholes, puzzle holes, detonators, and the Midas Hand glow subtly to stand out from walls without ever darkening below room lighting; highlight turns off once used. The items to pick up glow the same way, but for those with a light of their own (the artefacts of TR3, the crystals, the flares)
- **Look First-Person Switch**: Looking up or down where a low ceiling or a wall holds the camera more than `20°` off the height Lara looks at, the view moves to her eyes (Lara hidden, same FOV), returning to the camera behind her head under `10°`. Leaning her head into a wall no longer throws the camera out of the level
- **`F`**: Toggle FPS display · **`F12`**: Save JPG screenshot to the game's save folder
- Separate save/config/screenshot folders per game (`tr1/`, `tr2/`, with automatic one-time migration from legacy files)
- CLI options for level, starting position (`--pos`), inventory items (`--give`, including `--give=ALL` for all level key/puzzle/quest items), entity activation (`--activate`), and direct load (`--load`)
- The debug build of Linux (`src/platform/sdl2/build_debug.sh`) takes `--pos`, `--give` and `--activate` too, and the level without `-l`
- **16 Save Slots**: Press `5` (or use a TR1 save crystal) to open the 16-slot save list. The Passport Load page shows *Current Position* plus numbered slots with level play time; the Level Select page (*New Game* slot on title, *Restart Level* in-game) lists *From the Start* / *Restart Level* plus completed level starts. Long lists scroll smoothly with fixed up-arrow glyphs. Slots save separately to `savegame_01.dat`..`savegame_16.dat`, preserving compatibility with legacy `savegame.dat`
- **`F11`**: Toggle on-screen level, coordinates, health, graphics settings, GPU time per part of a frame, and inventory overlay, and append a reproducible launch command (`--pos=... --give=ITEM:N,...`) to `positions.txt`

![FPS display](screenshots/tr2-venice-room-fps.jpg)

---

## 5. Platforms & Builds

- **Windows**: Visual Studio 64-bit MSVC build script, optional local certificate signing, `OpenLara.log` output, and PDB-symbolized crash stack traces + `OpenLara.dmp` minidumps
- **Linux / WSL**: SDL2 GLES 3 build that opens a `1280×720` window on X11/Wayland desktops (`-f` for fullscreen; KMS/DRM stays fullscreen), with automatic **GLES 2 fallback** for both window and context creation on GPUs without GLES 3 (such as Raspberry Pi 3 VideoCore IV under KMS/DRM) that uses the extensions of the GPU, WSL GPU (`d3d12`) rendering with safe water quality cap, case-insensitive data lookup, safe audio drop when no audio device is available, bundled dependency checker/installer (`install-deps.sh`, also verifying runtime GBM/DRM/Mesa DRI libraries and `/dev/dri` access), and Ubuntu 22.04 CI builds targeting glibc 2.34+ (x64 & ARM64)
- **macOS**: Xcode project fixes (`MACOSX_DEPLOYMENT_TARGET=12.0`), Universal (arm64 + x86_64) build script, CLI level/position arguments, and F1–F12 + numpad input support
- **Web**: Emscripten 7.0.1 WebGL2 build reading PC game data, deployed to GitHub Pages; **Open Game Folder** stores files locally in IndexedDB with no server required, plus `serve.py` for local serving and PC title artwork support. Tomb Raider III runs there too, with its music, cutscenes, title artwork and saves of its own (in the archives since `v2.0beta2`)
- Quality settings read from config files are clamped to what the current hardware supports

---

## 6. Korean Localization

- Korean and English subtitles with audio sync for TR2 cutscenes 1–3
- Browser-based waveform subtitle sync editor (`src/tools/subtitles/`) and cross-platform Python Korean glyph generator (`src/tools/glyphs/ko_glyphs.py`, 719 glyphs, all in one font: 51 of them were smaller than the rest)
- HD texture pack builder for Linux and WSL (`src/tools/texture_pack.py`): one command checks, installs and builds what it needs (`--check`, `--yes`), gets Real-ESRGAN (x86-64 and ARM64), goes on after a stop, takes the cutscene levels of TR3 too, and keeps the other pictures of `texture/` such as `LARA_HEAD.png`

---

## 7. Code Architecture

- Separated TR1, TR2, and TR3 enemies and objects into dedicated headers (`enemy_tr1.h`, `enemy_tr2.h`, `enemy_tr3.h`, `objects_tr1.h`, `objects_tr2.h`, `objects_tr3.h`), keeping shared logic in `enemy.h` and `objects.h`
- Unified vehicle physics under a shared `Vehicle` base class used by the Speedboat, Snowmobile, and TR3 Quadbike

---

## 8. Tomb Raider III (beta)

### Graphics

![Surface stains](screenshots/tr3-luds-gate-stains.jpg)

*Lud's Gate. Stains and fine grain made of noise keep the stone and the paintings of the HD textures from looking smeared and smooth.*

![Temple Ruins](screenshots/tr3-temple-ruins-stains.jpg)

*Temple Ruins. Moss, pebbles and reliefs get the same treatment. The noise follows the place in the world, so it does not break at the seams of the textures.*

- **Surface stains**: The noise laid over the surfaces of HD textures (Section 3). It works in the levels of TR1 and TR2 too
- **Waterfalls & rapids**: Animated textures (the water and all the others) run at the speed of the original (12 frames a second, it was 3). The waterfalls have their mist and sound, the kayak its wake, the mist of the rapids and the splash of a drop. The water quality sets the amount: half the waterfall mist, less mist of the rapids and no blending of the frames at low, as in the original at medium, with rising spray besides at high, also where a fall ends at a pool, with waves that run out from there. At high the falls that end at a pool with no waterfall item, bare in the original, have both too (five levels, *Nevada Desert* among them)
- **White water in the rapids**: At high water quality the rapids and falls of *Madubu Gorge* are drawn as one running surface of muddy water with waves, foam and highlights instead of the tiles of the texture. It thins out into the foam of the banks, and spray covers the sharp edges of the falls. All the falls are of the same threads of water, whatever texture they had, clear where they run into a pool and muddy over the rapids. Mist drifts down them in layers with spray rising between, in the color of the light there. The relief of the surfaces is off on animated textures such as the rapids and the waterfalls at any quality: it made them look like stone with cracks and black seams

![Waterfall](screenshots/tr3-madubu-waterfall.jpg)

*Madubu Gorge. Water falls from the ceiling into a pool: spray rises where it lands and waves run out from there.*

- **Rapids drawn as lava**: At high water quality the edges between the rapids and the calm water of *Madubu Gorge* were strips of molten lava, they are water now
- **Alarm lamps & lights**: The alarm lamps turn, throw amber light on the walls and ring (in *Area 51* once a laser is touched, for a minute); flickering tubes, pulsing lights and flashing beacons act as in the original
- **Colored objects**: Objects with a fixed light of their own keep its color as in the original (only its brightness was taken)
- The rain falls twice as fast and in thinner streaks, it looked like slow snow, and straight down on the screen while Lara turns
- Raindrops make small ripples where they fall into water near the camera
- **Weather and sky**: It rains outdoors in *Jungle*, *The River Ganges*, *Madubu Gorge*, *Thames Wharf* and *City*, and snows in *Antarctica* and *Meteorite Cavern* (can be turned off in the options). The outdoor levels have clouds and a sun of their own over the original sky (at high lighting quality)
- The torch of a punk and the flame of a flamethrower burn out once their owner lies dead (they froze and went on lighting the room)

### Lara and her moves

- **Lara & Systems**: Duck/crawl/sprint, monkey swing on overhead climbable ceilings, TR3 poison system (pulsing yellow-green health bar, gradual drain, medikit cure), official puzzle/key/quest item names across all 21 levels (from `TOMBPC.DAT`, Korean glyphs expanded to 719), `Lara::animModel` separation from `LARA_SKIN`, and `Animation` bounds clamping/checks

![Monkey swing](screenshots/tr3-crash-site-monkey-swing.jpg)

*Crash Site. Lara hangs from the ceiling and swings along it.*

- **Monkey swing camera**: Stands as far behind Lara as in the original while she hangs on the ceiling, instead of right at her back
- **Doors over low passages**: Lara ducks or crawls under a door that has opened upwards. The raised door was tested with her standing height and pushed her out of the passage (*Area 51*, room 12)
- **Steep slopes on all fours**: Crawling, Lara stops at a steep slope, up or down, as in the original. She went onto it and slid, and in a low passage she was stuck there for good (*Area 51*, room 132)
- **Cold water**: In the water of *Antarctica* and *RX-Tech Mines* Lara loses her warmth, and her health once it is gone
- **Drowning in the rapids**: In *Madubu Gorge* the rapids whirl Lara around and drown her as in the original, she caught fire as on lava
- **Electrocution**: The electric floors of the levels `NEVADA`, `AREA51` and `OFFICE` and the electric fences kill Lara with arcs of electricity and a blue light as in the original (and the sound of it in the levels that have it, as `NEVADA`), the floors set her on fire
- **Weapons**: Desert Eagle, MP5 and Rocket Launcher

### Vehicles

- **Kayak**: Lara holds the paddle: she takes it as she sits down and puts it away before she climbs out, as in the original (her hands were empty). Paddling drives the kayak now (it never gained speed), and the current of the rapids carries it at the strength of the original (it was 16 times weaker). Forward with left or right steers, the walk key with left or right turns the moving kayak, and the hull stops at the walls and turns along them. The roll key with left or right gets her out on that side (it did nothing), not in a current or onto a bank. The floor of the rapids no longer kills Lara at random in the kayak, and the blades hurt her as little there as in the original. The paddle has its blades: only its shaft was drawn. The see-through faces of the MP5, in her hands and on her back, were left out the same way. A drop of about two blocks or more down the rapids costs health as in the original, with the splash and its sound: only a drop into real water did
- **Kayak saves and traps**: A game saved in the kayak goes on in the kayak (Lara was put into the rapids on foot and drowned). Spikes, icicles, blades and darts take 5 health a tick from her there as in the original: the spikes did nothing, an icicle took 600 at once. Crocodiles no longer bite her in the kayak
- **Boat of Antarctica**: Lara gets on the boat, from the water or by jumping onto it (she fell through it), drives it and jumps off. It goes at the speeds of the original, its propeller turns, and it no longer goes through the slanted ice walls and down to the bottom of the water
- **Mine carts and the propeller**: The mine cart of *RX-Tech Mines* rides on its rails with its levers, brake, jumps and crashes, the underwater propeller of *Lud's Gate* steers, rises, dives and shoots harpoons. A game saved on them goes on with Lara on them
- **Underwater propeller**: Its bubbles start small and grow as in the original, and its mist is half as large. The camera stands a little above it under water. Lara's air no longer fills up again while she rides it under water. On any vehicle she can't draw a weapon or light a flare

### Enemies and bosses

- **Enemies of the later levels**: The people of London, Nevada and Antarctica (punks, guards, mercenaries, soldiers, prisoners, workers, flamethrowers) and the gun turrets act by the rules of the original: the ways and the posts the level gives them, alarm among them, cover, aim and the damage by distance. New are the dogs, the husky, the crawling mutants with their poisonous gas, the brutes, the monsters and the wasps with their nests in the *City of Tinnos*
- **Sophia and Willard**: Sophia climbs her tower and throws her bolts and rings, only the fuse box stops her. Her end plays through all six rings of the blast before she is gone (she vanished too early), and no ring or bolt of hers stays behind. Willard walks around the pit, falls for a while when shot down, and dies once Lara has the four artefacts
- **Enemies**: `Monkey` (AI markers, item theft), `Cobra` (poison strike), `Shiva` (statue awakening, frontal blade deflection + additive `RicochetSpark` particles, twin scimitar drops), and `ENEMY_VULTURE` (reusing TR2 `Crow`)
- **Lizard men**: They climb up blocks and jump down to get at Lara (they circled below her). Their gas poisons her instead of taking health, and once she is poisoned to the full they use their claws
- **Puna**: The lizard man he summons moves and fights (it stood still where it appeared), and once it is dead he goes on with his attacks and summons the next one, after loading a game too. His lightning kills Lara in its way as in the original (it took 180 health), it is drawn from his mask to the wall as the bright jagged ribbons of the original (it was a blurred smoke), the green one that summons comes out of his hand, electricity runs between the spikes of his mask and gathers in front of his face before he strikes, and it charges for the same time at any frame rate, so she can run out of its way. His shield, not to be seen otherwise, lights up where a shot hits it and throws sparks as in the original. The lizard man no longer falls into the pit around the middle of the room, where he ran on the spot and kept Puna behind the shield, and the fight goes on where it was after loading a game
- **Blowpipe warriors**: They keep their distance for their darts, hit with the pipe close up, and back off from Lara once she is full of their poison
- **Crash Site creatures**: Raptors and compsognathi play their death animation (detected by animation index, since their death animations carry another state in the level data), all TR3 creatures turn at the original per-frame `maximum_turn`, a raptor that cannot get closer to Lara for 3 seconds detours through another box before trying again, the T-Rex finishes its sniffing loop, and the allied soldiers fight active dinosaurs only (idle when none is left, hostile to Lara only once she hurts one)
- **Raptor emitters**: In *Crash Site*, the three emitters send their raptors again and again as in the original, at most three at a time and ten from each, while Lara is more than four blocks away

### Traps and objects

- **Rolling balls of TR3**: They stop at the walls by their own size, the ground trembles under them and their rolling sound ends with them. A falling ceiling takes 300 health a tick instead of all of it, a cobra bites only what its head touches
- **Traps of the later levels**: The swinging weights and boxes, the burning bowls, the tube trains, the fire breathing heads (as long as their trigger says), the cleaning robot, the mutant bursting with gas and the turning light of the *City of Tinnos*. The slamming doors, the hooks and the fans hurt only where their meshes touch Lara and as much as in the original, the earthquakes shake softer and harder in turns, the creatures keep out of the way of the security lasers, and the gas of *Lud's Gate* hangs over the floor instead of blowing as a jet
- **Security lasers**: The beams of *Area 51* and the *High Security Compound* are seen: green raises the alarm, yellow hurts as long as it is touched, orange kills at once. They did their harm unseen. They are drawn a little brighter than the faint lines of the original, and reach the wall, for the damage too. Those that lie on the floor are there as in the original (13 were cut at a step or missing, some of them deadly), and a beam touches Lara only where it goes through her
- **The rocket of *Area 51***: Once launched it is gone as in the original, it hung in the air over the launch pad (a game saved with it there is fine too). A game saved during the launch goes on with it from there
- **Bat swarms**: The 32 bats that a trigger startles in *Madubu Gorge*, *Aldwych* and *All Hallows* are seen, a body with two beating wings each, and fly at the speed of the original. They were never drawn, and four times too fast
- **Windows**: The windows of the TR3 levels (`WINDOW_1`) break by rockets, grenades and harpoons too, that fly on
- **Objects, Traps & Vehicles**: `TorchFlame`, `SideFlame` (`PARTICLE_FIRE_4` horizontal flame jets), `PiranhaShoal`, `TRAP_WALL_KNIFE_BLADE` / `TRAP_SPIKES_VERT` (reusing TR2 traps with TR3 audio), fixed TR3 body flame rendering, and `Quadbike` (`VEHICLE_QUADBIKE`, reusing `Vehicle` with TR3 slot-11 animations, turbo rev-boost, enemy ramming, and water bail-out). The floor spikes of *Coastal Village* and *Madubu Gorge* rise once their trigger is on (`SpikeControl` with `TriggerActive`, so the spikes the level starts on stand up from the start instead of lying sunk in the floor of their pit), and the objects the original draws with `DrawDummyItem` (dart, raptor and wasp emitters, electric fence, earthquake) are hidden in one list (`TR::Entity::isDummy`): their placeholder models showed (a black shield in the dark raptor niche of Crash Site). The floor fires (`PARTICLE_FIRE_1` / `PARTICLE_FIRE_3`, the original `FLAME_BIG` / `FLAME_JET`) burn Lara as the original `Lara_IsNearItem` does: within 600 across and with the emitter at the height of her body, never through their rising flames, so the shelf a switch closes over the fire jets of *Coastal Village* is safe to stand on. The wall flame jet (`PARTICLE_FIRE_4`, `FLAME_SIDE`) rests 60 frames and burns 64, its jet growing to 2048 over the first 32, and sets Lara on fire in a box along the jet from 512 behind it, 256 to each side, at the height of the flame (`M_TR3_SideFlameDetection`), not where a puff touches her. A fireball of Tony hits Lara near it (`Lara_IsNearItem` 200) when she isn't burning yet, with no splash, and the blast of the Area 51 rocket reaches everything behind it along x, as the original

### Levels and progression

- **Choice of the region**: After India the next region is chosen among the South Pacific, London and Nevada as in the original, Antarctica follows once all three are done
- **Lara's Home**: The assault course has its clock, its penalties and its seven targets, the race track its lap time and the best lap (kept until the level is left), the voice leads through the exercises in their order, and Winston in his camouflage holds up his tray when Lara aims at him, falls and gets up again, the one in his usual clothes is gone then
- **Crash Site progression**: The raptor hanging over the lake falls by any shot of Lara or a blast and the piranhas tear at it, so she can reach the underwater lever; the fish wear the piranha and tropical fish sprites of the level, and blood in the water is a red cloud that spreads (`TriggerUnderwaterBlood`), seen from above the surface too. The one-shot switches and antitriggers of an item are spent apart from its other one-shot triggers, so the entry door of the three-switch room opens again by its switches instead of locking Lara in with the key. The two walls at the exit break by the rockets of the mounted gun, and only those, with the blast (2048) and damage (60) of the original; Roll lets her off the gun, which she could never leave
- **Crash Site Swamp Map**: The script of the original gives the Swamp Map (`pickup_item_1`) at the start of *Crash Site*, so the level has none to pick up; it is now in the items ring there, given again after a load of a save made without it. Chosen, it turns its drawn side to the camera (its rest pose shows the blank back) and stays in view until Action is pressed again (Escape goes back to the ring)
- **Madubu Gorge**: The flames from the walls rest 4 seconds as in the original (2 before), the crystal among the spikes shows up with its trigger, and what was set off in the first stretch of the river stops behind Lara
- **Thames Wharf**: The two propellers of the underwater tunnel slow down and let Lara through once she swims towards them (they went on at full speed and killed her), those of *City* and *Meteorite Cavern* stop by the same kind of trigger
- **Thames Wharf**, the cleaning robot: It goes around a block Lara is moving, and she can't push or pull one to where the robot is or goes (they went through each other)
- **Thames Wharf**, **Area 51**: The glass over a button keeps Lara away from it until it opens (she could press the button through it, in **Thames Wharf** that shut the way on for good), as the other animated props do
- **Aldwych**: The diver sitting on a ledge is gone once he has dived off (his animation ends in the air and he hung there for good), in the games saved before too
- **All Hallows**: The bonus level follows *Meteorite Cavern* once 59 of the 60 secrets are found, as in the original, and goes back to the title at its end (it could only be chosen from the level list, and its end looked for a level of TR4 and stopped there). The secrets of each finished level are kept in the saves for it, those of levels finished before are not known

### Sound and subtitles

- The volume of the sound effects goes by the formula of the original: Lara's steps and the other quiet sounds were hardly heard
- **Audio**: Footsteps play the plain step from the animation's sound command plus, on the step effect (`AddFootprint`), the sound of the floor material under that foot (original table; none on stone, marble, concrete, and puddles). A soundtrack trigger plays its track once for its code bits as in `TriggerNormalCDTrack`, so standing on it after the track ends no longer replays it (Crash Site raptor stinger)
- **Subtitles**: Korean and English subtitles of the cutscenes and the videos

---

## Known Differences

- Tomb Raider III is a beta (every level has its enemies, traps and vehicles; not played through from start to end yet). TR4+ remain as in upstream.
- Minor intentional/remaining differences in TR2 (no impact on completing the game):
  - No Assault Course timer clock in Lara's Home.
  - Directional hit-flinch animations remain TR1-only.
  - No screen fade-out at the end of the *Home Sweet Home* ending scene.
  - Fixed camera "locked against Look/weapons" flag is not enforced (TR1 & TR2).
  - Underwater dropped flares drift slowly on the bottom, so pickup positions can differ slightly from the original.
  - Birds (eagles, crows) and bats attacking Lara in the water stay above its surface (a click, 256, over it) whether she wades, swims or dives, rather than diving underwater to her.
