# OpenLara (johnhsb fork)

**English** | [한국어 (Korean)](README.ko.md)

[![License](https://img.shields.io/badge/License-BSD%202--Clause-orange.svg)](https://opensource.org/licenses/BSD-2-Clause)

A fork of [XProger/OpenLara](https://github.com/XProger/OpenLara), the open-source classic Tomb Raider engine.
Built on top of upstream commit `3b268ca` (2026-07-26) with **322 commits** on `main` (`v1.3.0`, 101 files changed, ~34,600 insertions / ~4,300 deletions), this fork makes **Tomb Raider II playable from start to ending**, brings core gameplay, physics, AI, collision, and trigger rules back in line with the original games, and adds graphical enhancements, quality-of-life features, and automated multi-platform desktop/web builds.

- **Downloads**: [Latest release](https://github.com/johnhsb/OpenLara/releases/latest) (Windows x64, Linux x64 / ARM64, macOS Universal, Web). Archives are named `OpenLara-johnhsb-<tag>-<platform>` to keep them apart from upstream OpenLara releases; the executables inside are still `OpenLara`.
- **Play in Browser**: <https://johnhsb.github.io/OpenLara/> (loads your local game files in-browser via IndexedDB)
- **Korean Documentation**: [README.ko.md](README.ko.md)
- **Additional Docs**: [docs/CHANGES.md](docs/CHANGES.md) (change summary) · [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) (build, test harness, crash dumps, notes)
- **Branches**: `main` tracks Tomb Raider I & II fixes and releases; [`tr3`](https://github.com/johnhsb/OpenLara/tree/tr3) is where Tomb Raider III support is actively being developed (not yet playable).

> Game assets are not included. Legally owned PC data files of Tomb Raider I and/or Tomb Raider II are required.

---

## Table of Contents

1. [Summary of Changes vs. Upstream](#summary-of-changes-vs-upstream)
2. [Screenshots](#screenshots)
3. [Finalized Gameplay & Engine Logic (vs. Upstream `3b268ca`)](#finalized-gameplay--engine-logic-vs-upstream-3b268ca)
   - [1. Lara Movement, Physics & Special Moves](#1-lara-movement-physics--special-moves)
   - [2. Collision Detection, Room Resolution & Camera](#2-collision-detection-room-resolution--camera)
   - [3. Animation, Models, Combat & Interaction](#3-animation-models-combat--interaction)
   - [4. Enemy AI, Movement & Collision](#4-enemy-ai-movement--collision)
   - [5. Triggers, Level Progression & Script Rules](#5-triggers-level-progression--script-rules)
   - [6. Objects, Traps, Mechanisms & Vehicles](#6-objects-traps-mechanisms--vehicles)
   - [7. Graphics, Shaders & Rendering](#7-graphics-shaders--rendering)
   - [8. Audio & Music](#8-audio--music)
   - [9. Save Slots, UI, CLI & Quality of Life](#9-save-slots-ui-cli--quality-of-life)
   - [10. Platforms, CI/CD & Localization](#10-platforms-cicd--localization)
   - [11. Code Architecture & Known Differences](#11-code-architecture--known-differences)
4. [Running](#running)
5. [Building](#building)
6. [Original Project & References](#original-project--references)

---

## Summary of Changes vs. Upstream

| Area | Finalized Changes |
|---|---|
| **Tomb Raider II** | Playable from *The Great Wall* through *Home Sweet Home*: 30+ enemies, vehicles (Speedboat & Snowmobile), traps and mechanisms, TR2 weapons & flares, ladders, zipline, bosses (Bartoli / Dragon & dagger sequence), secret rewards, and ending |
| **Lara & Physics** | Frame-rate-independent jump trajectory, ledge/slope take-off preservation, exact hand-crossing ledge grab, static-mesh climb blocking, 30°/s forward-jump turning, horizontal slope-sliding speed, original Look/Trigger/Heavy camera behavior |
| **Enemy AI & Collision** | Per-enemy zone tables, `AI_FIXED` zone-wide violent pursuit, clamped overlap path waypoints, post-load path rebuild, sector-boundary wall clipping, TR1/TR2 3D overlap cancel, wall/closed-door occlusion (`walledFrom`), TR2 ambush hiding & carried item drops |
| **Objects & Triggers** | Strict `HEAVY`/`ANTITRIGGER`/`COMBAT` rules, one-shot exhaustion, timed-switch idle-only re-press, deferred `CAMERA_TARGET`, portal-tracking darts/discs, re-arming springboards, post-flip falling boulders/bodies, automatic key-in-keyhole alignment |
| **Graphics & Audio** | Detail-blended HD texture packs, Sobel normal maps, distance fog, sky clouds/horizon seam, dynamic lights, procedural molten lava & shader flames, interactive object highlight, HD Lara face textures, per-instance loop sound stop & `playAgain` deduplication |
| **Saves, CLI & Platforms** | 16 save slots (`savegame_01..16.dat`), level select & play time, `F` FPS / `F11` position & `positions.txt` / `F12` screenshots, `--pos`/`--give`/`--activate`/`--load`, per-game save dirs, 64-bit Windows/PDB crash dumps, Linux x64/ARM64 (glibc 2.34 + GLES2 fallback), macOS Universal, Web (IndexedDB + `serve.py`) |
| **Tomb Raider III** | Active development on `tr3` — India Levels 1–3 gameplay implemented (duck/crawl/sprint, monkey swing, poison, swamp, Monkey, Cobra, Shiva + ricochet sparks, Vulture, Quadbike, TorchFlame, SideFlame, PiranhaShoal, Temple Ruins traps, official 21-level item names, PC save crystal heal) |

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

---

## Finalized Gameplay & Engine Logic (vs. Upstream `3b268ca`)

This section documents only the **finalized behavior currently present in the codebase** compared to upstream `3b268ca`, excluding intermediate iterations. Original-game rules follow *Tomb Raider I–III Remastered* and original script/level data (`TOMBPC.DAT`).

### 1. Lara Movement, Physics & Special Moves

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
  * Supports air grab onto climbable walls (snapped to 256-unit grid), standing climb start (`STATE_CLIMB_START`) or ladder jump (`CLIMB_LADDER_JUMP = -116`), hanging transition to climb/up/down, step-aligned climbing (`getLadderStep`), lateral exit onto side ledges (OR-ing start/target climb flags), shimmying along climbable walls without a top ledge, and backflip off ladders (`ANIM_LADDER_BACKFLIP`).
* **TR2 Zipline (`getZipline`, `releaseZipline`)**:
  * Grabs `ZIPLINE_HANDLE` from `STATE_STOP` with `ACTION` and empty hands (`ANIM_ZIPLINE_GRAB`), rides in `STAND_HANG`, and detaches on release/stop with `ANIM_ZIPLINE_FALL`, carrying forward speed and `0.25 * speed` vertical momentum.
* **Water Wading, Surface, Swimming & Currents**:
  * Constants: `LARA_SURF_HEIGHT = 700`, `LARA_SURF_FLOOR = 316`.
  * In TR2+, `STAND_ONWATER` transitions into `STAND_WADE` only when the floor is not steep (`!isFloorSteep()`). In `STAND_WADE`, `Collision::slopesAreWalls` blocks steep uphill slopes as walls.
  * Exiting water (`waterOut`) resolves `roomAbove` when needed, rejects steep slopes (`|slantX| > 2 || |slantZ| > 2`), and selects `ANIM_SURF_STAND` or `ANIM_WATER_OUT` by ledge height.
  * Lara's `stand` state (`STAND_WADE`, `STAND_ONWATER`, `STAND_UNDERWATER`, etc.) is stored in `SaveEntity::lara.stand` for accurate save/load restoration.
  * **Water Currents (`applyFlow`)**: TR1/TR2 skip path boxes already containing Lara and steer toward the clamped interior (inset up to 256) of the next box. TR3 smoothly interpolates toward `sink.speed * 4` at `1/16` per tick (`15/16` decay outside currents) and submerges surface swimmers.
* **TR3 Foundation Moves (`VER_TR3` on `main`)**:
  * **Duck & Crawl**: `LARA_HEIGHT_DUCK = 400`, `testKeepDucked()` 5-point ceiling clearance check, `testCrawl()` (`ascent 127`, `descent 255`, `45°/s` turn), forward/backward crawl, holstering rifles on crouch/crawl, and duck/all-fours item pickup.
  * **Sprint (`STATE_DASH` / `STATE_DASH_DIVE`)**: 4.0 s (`120` ticks) dash bar; starts only at full bar from `STATE_RUN`, drains while sprinting, recharges when not sprinting.
  * **Swamp (`inSwamp`)**: Forces `STAND_WADE`, halves walk speed, damps fall speed (`0.75/tick`) and sinks at `max(2.0, swampFall)/tick` to the floor, blocks jumping/sidestepping/fast-turn/ducking, drains air at `6x` once head is `> 775` below surface, then deals `300 HP/s`.

### 2. Collision Detection, Room Resolution & Camera

* **Mid-Body Room Resolution (`Lara::updateRoom`)**:
  * Resolves `roomIndex` at `pos.y - LARA_HEIGHT * 0.5f` while in `STAND_GROUND`, `STAND_AIR`, `STATE_HANG_UP`, or `STATE_HANDSTAND`, preventing premature room transitions into rooms below trapdoors or ledges.
* **Pushback Validation (`Lara::canPushTo`) & Movement-Direction Collision**:
  * In `STAND_GROUND`, object/enemy pushback offsets are rejected if the target point or `LARA_RADIUS` ahead hits a wall/step (`pos.y - floor > 384`) or low ceiling (`floor - ceiling < LARA_HEIGHT` or `ceiling > pos.y - LARA_HEIGHT`).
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
  * **Look Camera**: Turns `CAM_OFFSET_LOOK = 512` behind a point `128` above the head joint. When walls, low ceilings, or narrow passages push it within `CAM_LOOK_HEAD_IN = 256` of that point, the view switches to Lara's eyes (`updateFirstPerson`, head hidden, FOV unchanged) and returns once there is more than `CAM_LOOK_HEAD_OUT = 384` of room; the third-person position keeps updating meanwhile (`lookEye`) so the switch back is smooth.
  * **Trigger / Heavy / Fixed Cameras**: `MODE_HEAVY` uses fixed camera coordinates and `viewTarget`; `MODE_LOOK` and `MODE_COMBAT` block trigger camera overrides; `MODE_HEAVY` persists until its timer expires; temporary per-frame `ICamera::distance` overrides distance (e.g., `3072` for Gong strike).
  * **Opera House Elevator Clipping (`Camera::clipLift`)**: Samples 8 steps between eye and target against active `ELEVATOR` entities using `liftFloor()` to keep the camera out of elevator shafts/doors.
  * **Cutscene, Swamp, Lava & Abyss**: `doCutscene()` supports `hold = true` to remain on the final frame (TR2 house ending) and restores default FOV (`90°` 1st-person / `65°` 3rd-person) on exit. `liftOverSwamp()` keeps TR3 camera 1 block above swamp ceilings. `isUnderwater()` checks `room.flags.water && !room.lava`. Falling into `NoFloor` freezes the camera position and tracks Lara visually.

### 3. Animation, Models, Combat & Interaction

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
* **Interactions & Hit Feedback**:
  * `hitTouch` ensures enemy contact triggers `TR::SND_HIT` once per contact until separation; directional flinch (`hitDir`) is kept TR1-only; TR3 skips hit-flinch for enemies with bounding height `<= 256`.
  * TR2/TR3 keys stay invisible in Lara's hand and appear directly seated in the keyhole at `KEY_FRAME(110)` using automatic PCA/eigen mesh alignment (`KeyItemInv::initPose`).
  * Switches accept input only at rest (`flags.state == asNone`).
  * Added TR2 special interactions (`LARA_SPEC`): **Airlock Wheel** (`WHEEL_KNOB`), **Detonator** (`DETONATOR`), **Gong**, **Dragon Dagger Pull**, and level start/ending sequences.
  * `useItem()` defaults to `true` so unusable quest items are never consumed by accident.

### 4. Enemy AI, Movement & Collision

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
  * `clipByBox()` clips enemies against their **current 1024×1024 sector edges** inset by `radius`, rejecting `info.boxIndex == NO_BOX` (closed doors), `blockable` boxes for big enemies, cross-zone transitions, and out-of-range steps/drops. Blocked diagonal corners resolve along facing direction; ground movement attempts single-axis wall sliding before reverting.
  * `vaultTo()` snaps climbing/dropping enemies (`ClubThug`, `Yeti`, `Monkey`) cleanly to sector edges and cardinal angles.
* **Enemy-Enemy & Lara Collision**:
  * **TR1 & TR2 (`overlapsEnemy`)**: Moving enemies cancel their current frame's movement (`pos = p`) when overlapping another moving enemy in the same room within 3D `radius`. **TR3** retains push separation (`collideEnemies`).
  * **Pre-Push Touch Mask (`touchBits` / `touching()`)**: Lara records exact contact bits before pushback so enemies still land melee attacks reliably.
  * **Ambush Hiding (`hideAmbush`)**: TR2+ untriggered enemies start invisible (also on save load) until activated, except `XianWarrior` statues and `Bartoli` which explicitly clear `invisible`.
  * **Faction Combat & Drops**: `Mercenary 1/2` and `Monk 1/2` fight each other via `nearestOf()` (`damage / 10` for enemy-vs-enemy gunfire; Monks turn globally hostile via `alliesHostile` if hurt > 10 HP, killed, or hit while sleeping). TR2+ pickups placed at the exact `(room, x, y, z)` of an enemy (excluding `Moray`) are hidden into `carried[]` and dropped onto the floor on death (or Dragon dagger pull).
  * **Enemy Gunfire (`Human::doShot`)**: TR2 gunfire shatters `WINDOW_1` along the shot line and uses the original distance-and-velocity hit probability (`shotHitTR2`, up to 8 blocks).
* **Game-Specific Enemy Implementations**:
  * **TR1 (`src/enemy_tr1.h`)**: 19 TR1-exclusive enemies split out cleanly with `targetZone()`, `randControl()`, and `Bat` `flyHeight` fixes.
  * **TR2 (`src/enemy_tr2.h`)**: Complete roster — `MaskedGoon` (1–3, shared animations), `ShotgunGoon`, `KnifeGoon`, `Gunman1`, `Gunman2` & Flamethrower (`FlameStream`), `Mercenary` (1–3), `SkidooDriver` (black snowmobile entity with separate rider animation, dual guns, crash/dismount spawning rideable `VEHICLE_SNOWMOBILE_BLACK`), `ClubThug` (1–2, 2–4 click climb/drop), `Yeti` (climb + kill animation), `BirdGuardian` (ends level on death), `Monk` (1–2), `Winston` (freezer lock), `Dog`, `Tiger`, `Mouse`, `Spider` (leap + non-fiery shatter), `SpiderGiant`, `Crow` / `Eagle`, `Moray` (1–2, untargetable, `walledFrom() = false`), `Diver` (harpoon + float on death), `Shark` (kill animation) & `Barracuda`, `XianSpearman` & `XianKnight` (layer-1 statue mesh-swap awakening/petrification, Knight flight when out of ground1 zone), and **Bartoli → Dragon** (`Bartoli` 3x `SphereOfDoom` transformation → `Dragon` + synchronized `DragonBack`, 300 HP, resurrection after 330 ticks unless Lara pulls the dagger within the side window, halting animation during sink, spawning `DRAGON_BONES_FRONT/BACK`, and firing a `HEAVY` trigger at `-240`).
  * **TR3 (`src/enemy_tr3.h`, `src/enemy_tr2.h`)**: `Monkey` — peaceful until damaged by Lara, 2–4 click climb/drop, absorbs overlapping AI markers (`AI_GUARD`/`AMBUSH`/`PATROL_1`/`MODIFY`/`FOLLOW`), steals `MEDIKIT_SMALL` to ambush markers or `KEY_ITEM_4` until death with head/mesh swaps, persisted in `SaveEntity::monkey`. `Cobra` — coiled/awake/strike states inflicting TR3 `poison` (pulsing yellow-green health bar, gradual drain, cured by medikits). `Shiva` — statue awakening, dual-sword slashes, frontal shot deflection (`Character::deflectsShot()`) with additive `RicochetSpark` particles while rear shots deal damage, dropping twin scimitars on death. `ENEMY_VULTURE` reuses TR2 `Crow` (`eagle = true`, 18 HP, preserving mid-air spawn).

### 5. Triggers, Level Progression & Script Rules

| Trigger Type | Finalized Condition & Behavior (`Lara::checkTrigger`) |
|---|---|
| `ACTIVATE` | Always activates (`flags.active \|= mask`). |
| `HEAVY` | Fires **only** for `heavy == true` controllers (boulders, pushblocks, enemies, snowmobiles, bells/gongs, etc.). Non-`HEAVY` triggers are ignored by `heavy` callers. |
| `PAD` | Fires only when Lara stands on the floor (`pos.y == info.floor`). |
| `ANTIPAD` | Fires when `pos.y == info.floor`; clears mask (`flags.active &= ~mask`). |
| `ANTITRIGGER` | TR2+ sector-wide deactivation (`flags.active &= ~mask`) regardless of Lara's height. |
| `COMBAT` | Fires only when weapons are drawn and ready (`wpnReady() && !emptyHands()`). |
| `SWITCH` | Accepts input only when idle (`asNone`). On completion (`asInactive`), toggles mask (`^=`) when `setTimer` fires. `WHEEL_KNOB` fires once when reaching `STATE_UP`. |
| `KEY` | Branches to `useDetonator()` for `DETONATOR`; otherwise activates when key/puzzle hole reaches `asInactive`. |
| `PICKUP` | Fires only once the target pickup entity has been collected (`flags.invisible == true`). |
| `DUMMY` | Returns immediately (used solely as an object floor reference). |

* **One-Shot (`flags.once`)**: Standard triggers set `flags.once |= trigInfo.once` upon reaching `TR::ACTIVE`. In TR1/TR2, one-shot `ANTIPAD`/`ANTITRIGGER` immediately marks `flags.once = 1` on deactivation so deactivated traps stay permanently off.
* **Timed Switches**: Returning switches enter `asInactive` first and process their return toggle in `checkTrigger()` before returning to `asNone`, preventing an input press on the return frame from swallowing the toggle and inverting door states.
* **Flipmaps & Flip Effects**: Flip triggers run `Level::flipMap()` (which also refreshes lava surfaces, pushblocks, and sets `bodiesFall = true`). When a trigger contains any flip command (`canFlip`), its `Action::EFFECT` executes only if a flip actually occurred (`needFlip`). TR2 effects 5–10 remap to `TR2_FLOOD`..`TR2_SET_CHANGE`; timed/looping effect sounds stop cleanly via `stopEffectSound()`.
* **Deferred `CAMERA_TARGET`**: Recorded during the command loop and applied after all trigger commands finish whenever the resulting camera is `MODE_STATIC` or `MODE_HEAVY`, eliminating command-order sensitivity.
* **Level Progression & Data Fixes**:
  * **Start Items (`addStartItems`)**: Restores pistols on non-empty levels, `KEY_ITEM_1` on `LVL_TR2_HOUSE`, and `PUZZLE_4` (Seraph) on `SKIDOO`/`MONASTRY` — including when loading level-start saves. Excludes `QUEST_ITEM_1/2` from cross-level carryover.
  * **TR2 Secrets**: Ignores floor `Action::SECRET`; collecting `SECRET_1..3` dragons sets `saveStats.secrets` bits, plays `TRACK_TR2_SECRET (47)`, and awards level-specific items on collecting all 3 (`giveSecretReward()`).
  * **Start & Ending Sequences**: Runs `LARA_EXTRA_START` / `START_HOUSE` (with dagger swap + `PUZZLE_1`) on fresh level starts unless `--pos` is given. On `LVL_TR2_HOUSE`, `CombatEnd` waits for all non-boss enemies to die, activates the shotgun boss, waits 150 ticks after boss death, then triggers the shower ending cutscene (`LARA_EXTRA_END_HOUSE` + `EndShotgun`) and finishes the game.
  * **Floor & Format Fixes**: `fixFloorData()` patches 6 missing lava floor sectors in `LVL_TR2_EMPRTOMB` room 91; `isPickup()` includes `QUEST_ITEM_1/2`; TR3 `boxIndex == 0x7FF` maps to `NO_BOX`.

### 6. Objects, Traps, Mechanisms & Vehicles

* **Vehicles (`src/objects_tr2.h`, `src/objects_tr3.h`: `Vehicle`, `SpeedBoat`, `Snowmobile`, `Quadbike`)**:
  * Shared fixed-30fps physics (up to 4 substeps/frame) using original integer angles and trig tables. `Vehicle::getHeight()` merges `getFloorInfo()` so vehicles drive across object floors (trapdoor bridges, etc.) without falling through.
  * **Speedboat**: 5-point buoyancy pitch/roll, speeds (`90` normal / `30` walk / `140` boost / `-20` reverse), gondola push (< 80) or smash (`>= 80`), physical water ripples or wake sprites, hull depth occluder (`renderBoatWaterOccluders`) keeping water out of the hull, and `TrapMine` detonation (destroys boat/Lara, triggers `HEAVY`, chain-detonates all mines).
  * **Snowmobile (Red & Armed Black)**: Momentum drift and slope sliding (`100` / `50` / `150` boost / `-30` reverse), runs over ground enemies, pushes off enemy snowmobiles, animated track belt & snow sprites, auto-aiming dual machine guns on the black model (`±30°`, 8 blocks, 3 dmg/tick), and lethal-drop `letGo` (> 154 fall speed) causing the abandoned vehicle to explode on impact.
  * **Quadbike (TR3 `VEHICLE_QUADBIKE`)**: Reuses `Vehicle` physics with TR3's 29-animation `LARA_UPV` (slot 11) state machine, stationary turbo rev-boost (`DASH` + gas), enemy ramming, water bail-out (`FLAG_SUBMERGED`, sinking to the floor), and engine audio (`152..156`). Mounts skip same-frame `move()` and `checkInteraction()`; dismounts and save loads restore `Lara::animModel` (`LARA`, base 0) rather than `LARA_SKIN` (`2315`) so TR3 animations never index out of bounds.
  * **Save/Load**: Mounted states (boats, snowmobiles, quadbike, zipline, special anims) are not serialized into Lara's state; loading dismounts Lara cleanly and restores `animModel` before `Character::setSaveData()` while preserving vehicle world positions.
* **Traps & Mechanisms**:

| Object / Trap | Finalized Condition & Processing (`objects.h`, `objects_tr1/2/3.h`) |
|---|---|
| **Springboard** | Triggers when Lara is alive, grounded (`stand != STAND_AIR`), on the same sector & floor height, and board is `STATE_OFF`. Launches at `vy = -240` (`ANIM_FALL_FORTH`); horizontal speed uses current anim speed (negative if walking/hopping back), or `ANIM_LANDING_RUN` speed if holding `FORTH` during landing. Re-arms once `STATE_ON` returns to `STATE_OFF` (29 frames). Also launches snowmobiles (`vy = -200`). |
| **Darts & Floating Discs** | `Dart` updates `roomIndex` across portals every frame via `getSector()` and destroys only on `pos.y >= info.floor` (walls/floors, ignoring ceiling so Floating Islands discs spawned above ceiling fly properly). Deals 50 damage once. |
| **Rolling Boulders / Drums** | Activates from idle into rolling (TR2 moves by anim speed and traverses object floors), triggers `HEAVY` each tick, stops via `testStopTR2()` wall/ceiling checks. If a flipmap removes the floor beneath a stopped boulder (`isFloorGone()`), `Level::updateBodies()` reactivates it to hop and fall onto the new floor. |
| **Blades & Spikes** | `TrapSpindle` reverses 180° at `NO_FLOOR`; `TrapBladeWall`/`TrapBladeStatue` damage via blade/sword mesh masks; `TrapSpikeWall`/`TrapSpikeCeiling` advance until floor change or 1024 above floor and reset on deactivation; all traps check `touchLara()` (adjacent room + expanded local bounds + optional sphere check). |
| **Icicles** | Triggered `STATE_BREAK → STATE_FALL` (gravity, `200×30dt` damage); on landing, switches to shard mask `0x2B` (persisted in saves). |
| **Propellers, Fans & Saw** | Active while `isActive() && !flags.once`; `SAW` is always solid; spinning propellers/fans deal `200×30dt` damage, and air/plane propellers disable `isCollider()` immediately upon stopping (`PROPELLER_WATER` after stop anim finishes). |
| **Breakable Windows** | `WINDOW_1` shatters on Lara/enemy gunfire (`getShotHit`) or Lara running impact (`>= 50` normal speed); `WINDOW_2` shatters on trigger. Shatters panes without fire fx, leaving frame mesh 8. |
| **Bell, Gong & Lava Bowl** | `Bell` rings on Lara gunfire and fires `HEAVY` while swinging. `Gong` accepts `KEY_ITEM_2`, spawns `GongBonger` (plays track 61 + shake at frame 41, fires `HEAVY` at frame 79). `LavaBowl` pours `HotLiquid` for 210 ticks, forces flipmap 4 at tick 150, and stops loop audio when the last drop lands. |
| **Elevator (Opera House)** | 2×2 shaft dynamically computes floor/ceiling per door state (`liftFloor()`, closed doors act as walls); waits 3 s then descends `22×256` when active or returns when inactive, syncing Lara's Y position. |
| **Earthquake, Helicopter, Alarms & Ambient** | `EarthquakeTR2` shakes/plays rumble and randomly activates same-room `TRAP_FLAME_EMITTER` or `TRAP_CEILING_1`; `Helicopter` spins until `flags.once` then takes off and hides; `SoundAlarm` (flashing light + loop), `ClockChimes`, `DoorBell`, `BurglarAlarm`, `SoundSource` (birds/water drops). |
| **Keyhole Alignment** | For TR2/TR3, `KeyItemInv::initPose()` runs 3×3 Jacobi eigendecomposition on the key mesh vertices to orient the narrower blade end into the keyhole plate (40% inset) and locks its transform matrix. |
| **TR3 Objects (`objects_tr3.h`)** | `TorchFlame` (harmless core + up to 16 rising flame licks using 4 puff sprites + dynamic light/sound), `SideFlame` (`PARTICLE_FIRE_4` horizontal flame jet puffs igniting/damaging Lara), `PiranhaShoal` (1 leader + 24 boids, attacks Lara in `anchorRoom` at 4 dmg/tick within 256 radius, rendered as shimmering dynamic sprite triangles), `Quadbike` (reusing `Vehicle`), plus TR2 trap reuse for `TRAP_WALL_KNIFE_BLADE` and `TRAP_SPIKES_VERT` with TR3 spike audio (`147`/`145`). |

### 7. Graphics, Shaders & Rendering

* **HD Texture Packs (`Level::loadHDTiles`, `blendHDTile`)**: Loads `texture/<LEVEL>_<tile>.png` (and `.jpg` on OpenGL via `stb_image`). Preserves original colors and boundaries by bilinearly upscaling opaque original texels and adding only the high-frequency detail (`hd - boxBlur(hd)`) faded away near tile edges (`OL_TEXTURE_PACK_MIX`, default `1.0`). Auto-downscales to fit `min(8192, GL_MAX_TEXTURE_SIZE)`, processes in parallel (`parallelFor`, up to 16 threads), and exports padded originals via `OL_DUMP_TEXTURES=1` (automated by `src/platform/sdl2/texture_pack.sh`).
* **Normal Maps (`Atlas::makeNormalMap`, `compose.glsl`)**: Generates tangent-space normal maps in parallel via 3×3 smoothing + Sobel filter; applies screen-space derivative (`dFdx`/`dFdy`) bump lighting to `TYPE_ROOM`. Controlled via *Surface Relief* setting (`0..10`, default `3`), `OL_NORMAL_MAP=0`, or `OL_BUMP`.
* **Distance Fog & Sky (`compose.glsl`, `sky.glsl`)**: Quadratic exponential fog starting after 3 blocks (`3072`), configurable via *Fog Distance* / *Fog Color* settings or `OL_FOG` / `OL_FOG_COLOR`. TR1 preserves original black clear color for open ceilings; TR2+ matches clear color to fog color. Sky smoothly blends into horizon fog and bridges the TR2 sky band seam; cloud/sun presets added for TR2 outdoor levels.
* **Dynamic Lights (`EffectLight`)**: Room-tracking dynamic lights (lighting quality `MEDIUM`+) attached to `Flame`, `TrapLavaEmitter`, `Explosion`, `FlameStream`, and `TorchFlame`.
* **Molten Lava & Shader Flames (`water.glsl`, `Level::renderLava`, `renderFlames`)**:
  * Rooms with lava floors (`room.lava`) are excluded from water shaders, caustics, and underwater tint; when water quality is `HIGH` (OpenGL/WebGL), procedural FBM flowing lava with floating crust, glowing veins, and bursting bubbles renders on top, while lava emitters spawn cooling blobs + sparks + flickering light. Submerging the camera in lava applies a dark red overlay (`renderLavaTint`).
  * Burning Lara and flame traps render procedural FBM billboard flames and rising embers/smoke (falling back to original sprites on lower quality).
  * Water shader adds crest/wake foam (`calcFoam`) and half-sector room-edge wave fade (`calcEdgeFade`).
* **Visual Polish & Robustness**:
  * **Interactive Object Highlight (`getInteractGlow`)**: Subtle sine-wave brightness lift on switches, unused key/puzzle holes, unused detonators, and Midas Hand (turns off once used).
  * **HD Lara Face**: Optional `texture/LARA_HEAD.png` (+ `LARA_HEAD_ANGRY.png` and `LARA_HEAD.txt`) mapped exclusively to head polygons via cloned `HEAD_CLUT`.
  * **Visible Room Deduplication**: `getVisibleRooms()` merges portal bounds when re-entering an already-visible room, eliminating room overflow flicker in large open levels (e.g., *Floating Islands*).
  * **Animated Texture Crossfade**: Blends between consecutive animated texture frames using `animTexFrac` overlay.
  * **TR3 Blood Spray (`BloodSpray`)**: 6–13 flat billboard particles simulating gravity and color fade over 24 ticks.
  * **Hardware Clamping & GLES 2 Fallback**: Settings (`SETTINGS_VERSION = 10`, backward-compatible with v7–v9) clamp to GPU capabilities on load; WSL Mesa D3D12 caps water quality at `MEDIUM` to avoid GPU hangs; SDL2 falls back from GLES 3 to GLES 2 during both window and context creation for GPUs without GLES 3 (e.g., Raspberry Pi 3 VideoCore IV).

### 8. Audio & Music

* **Deduplication & Per-Instance Loop Control (`src/sound.h`)**:
  * `Sound::playAgain()` updates existing playing `UNIQUE`/`REPLAY` channels before allocating a sample stream, avoiding per-frame allocations (ignoring stopped channels pending release).
  * `Sound::stop(id, &pos)` stops only the channel bound to a specific object's position pointer — applied across flames, boulders, flip effects, alarms, propellers/saws, spindles, lava bowls, snowmobile drivers, Xian knights, and the Dragon.
  * `Sound::noOutput` immediately drops playback requests when no audio device can be opened (preventing channel exhaustion). SDL2 dynamically allocates buffers to match `obtained.samples`.
* **PC Music Packs & SFX**: Searches `music/TrackNN.ogg` automatically for TR2 PC tracks, adds `TRACK_TR2_SECRET (47)`, TR2 cutscene subtitle mappings, missing TR1 SFX (raising block, sand, power-up, trapdoor), and TR2 ambient/event SFX (birds, water drops, clock chimes, doorbell, alarms, flood, chandelier).

### 9. Save Slots, UI, CLI & Quality of Life

* **16 User Save Slots (`src/savegame.h`, `src/inventory.h`)**:
  * Individual files `savegame_01.dat`..`savegame_16.dat` (`OLS2` header) coexist with legacy `savegame.dat` (current position + level starts). Saving to a user slot also updates current position so quickload (`9`) and `--load` always open the latest save.
  * Passport **Load** page lists *Current Position* and numbered slots with level play time; **New Game / Level Select** page lists *From the Start* (or *Restart Level*) plus completed level starts; **Save** page (`5` key / TR1 save crystal) opens the 16-slot selector starting on the last-used slot. Lists over 16 rows scroll cleanly with fixed up-arrow glyph rendering (`UI::specOut(..., 80)`).
* **Hotkeys**:
  * **`F`**: Toggle FPS counter (when unbound from gameplay controls; debug flipmap moved to `Shift+F`).
  * **`F11`**: Toggle on-screen level, room, XYZ, angle, HP, and inventory overlay, and append a reproducible CLI line (`<level> --pos=... --give=ITEM:N,...`) to `<saveDir>/positions.txt`.
  * **`F12`**: Save JPG screenshot (`screenshot_NNNN.jpg`) into the game's save directory.
* **Per-Game Save Directories**: Separates saves, settings, and screenshots into `tr1/`, `tr2/`, `tr3/`, `tr4/` subdirectories, auto-copying legacy `savegame.dat`/`settings` on first run.

### 10. Platforms, CI/CD & Localization

* **Windows x64**: `src/platform/win/build_msvc.bat` (Visual Studio x64 `/MT /O2 /LTCG /Zi /DEBUG`, optional local certificate signing); release builds log to `OpenLara.log` and write PDB-resolved stack traces + `OpenLara.dmp` minidumps on crash.
* **Linux / WSL**: SDL2 GLES 3→2 fallback, automatic WSL `GALLIUM_DRIVER=d3d12` detection, case-insensitive path resolution (`osFixPathCase`), `src/platform/sdl2/install-deps.sh` dependency checker/installer (`apt`/`dnf`/`zypper`/`pacman`), and Ubuntu 22.04 CI builds targeting **glibc 2.34** (x64 & ARM64).
* **macOS**: Updated Xcode project (`MACOSX_DEPLOYMENT_TARGET=12.0`), `src/platform/osx/build.sh --universal` (arm64 + x86_64), F1–F12 and numpad input support, CLI argument parsing.
* **Web (Emscripten)**: Modern Emscripten 7.0.1 WebGL2 build (`WEB_PC_DATA`), in-browser **Open Game Folder** storing PC files locally in IndexedDB (`openlara-data`), and standalone localhost server `src/platform/web/serve.py`.
* **GitHub Actions**: `.github/workflows/release.yml` builds and attaches all 5 release packages on `v*` tags (Windows x64 + PDB, Linux x64, Linux ARM64, macOS Universal, Web); `.github/workflows/pages.yml` deploys the web build to GitHub Pages on pushes to `main`.
* **Korean Localization & Tools**: Korean and English subtitles for TR2 cutscenes 1–3, expanded Korean glyph set (`500 → 584` glyphs across 4 atlas pages), Python glyph generator (`src/tools/glyphs/ko_glyphs.py`), and browser-based waveform subtitle sync editor (`src/tools/subtitles/`).

### 11. Code Architecture & Known Differences

* **Modular Headers**: Game-specific enemy and object classes are separated into `src/enemy_tr1.h`, `src/enemy_tr2.h`, `src/enemy_tr3.h` and `src/objects_tr1.h`, `src/objects_tr2.h`, `src/objects_tr3.h`, keeping shared base logic in `src/enemy.h` and `src/objects.h`.
* **Known Minor TR2 Differences** (no impact on main progression):
  * No Assault Course timer clock in Lara's Home.
  * Directional hit-flinch animations remain TR1-only.
  * No fade-out at the end of the *Home Sweet Home* ending scene.
  * Fixed-camera "locked against Look/weapons" flag is not enforced (TR1 & TR2).
  * Dropped underwater flares drift slowly on the seabed, so pickup position may differ slightly.
  * Birds/bats attacking a wading Lara aim for her head above water rather than diving underwater to her feet (behavior matches original on water surface and across different fly zones).

---

## Running

1. Download the archive for your platform (e.g. `OpenLara-johnhsb-v1.3.0-windows-x64.zip`) from [Releases](https://github.com/johnhsb/OpenLara/releases/latest), extract it, and place the executable in your PC game folder containing `data/` (TR2) or `DATA/` (TR1), `audio/` or `music/`, and `fmv/`.
2. Launch the executable, optionally specifying a level and starting parameters:

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

### Command-Line Options

| Option | Description |
|---|---|
| First argument (`-l` on Linux) | Level file to launch directly |
| `--pos=room,x,y,z,angle` | Starting position and yaw in degrees (Windows; macOS debug) |
| `--give=item[,item...]` | Add inventory items on start (Windows; macOS debug). Supports `ALL` (all key/puzzle/quest items needed by the level), `NAME:N` (fill up to `N` / ammo count), item names (`KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, `SHOTGUN`, `M16`, `GRENADE`, `MEDIKIT_BIG`, `FLARES`, etc.), or numeric type IDs |
| `--activate=index[,index...]` | Entity indices to activate 1 second after level start |
| `--load` (`-s` on Linux) | Skip logos/intro and load the most recent save directly |
| `-d dir`, `-f` (Linux) | Data directory, fullscreen mode |

`--give` also applies after loading a save from the menu (useful if a save is missing a quest item, e.g., `OpenLara.exe --give=PUZZLE_4` for the Seraph in *Barkhang Monastery*, or `--give=ALL,M16`).

Press **F11** in-game to display Lara's room, coordinates, angle, health, and inventory, and append a reproducible launch command to `<saveDir>/positions.txt`:

```
DATA/EMPRTOMB.TR2 --pos=74,73610,32256,57115,90 --give=SHOTGUN:302,UZIS:1500,MEDIKIT_SMALL:15,KEY_ITEM_2:1,FLARES:33
```

### Save Locations

Saves, settings, `positions.txt`, and `F12` screenshots are stored per game:

* **Windows**: `%APPDATA%\OpenLara\tr1`, `tr2`
* **Linux**: `~/.openlara/tr1`, `tr2`
* **macOS**: `~/Library/Application Support/OpenLara/tr1`, `tr2`

### Linux

Prebuilt Linux bundles (x64 & ARM64) require glibc 2.34+ (Ubuntu 22.04, Debian 12, Raspberry Pi OS 12, Fedora 35 or newer) and SDL2, EGL/GLES, ALSA, and udev. Use the bundled `install-deps.sh` to check or install missing libraries:

```bash
./install-deps.sh           # check and prompt before installing missing packages
./install-deps.sh --check   # check only (0: OK, 1: missing libs, 2: unsupported system)
./install-deps.sh --yes     # install without prompting
```

On older glibc or musl (Alpine) systems, build from source using `src/platform/sdl2/build.sh`.

### Web Version

* **Play Online**: Open <https://johnhsb.github.io/OpenLara/> and click **Open Game Folder** to select your local TR1/TR2 folder. Files stay strictly in browser IndexedDB (never uploaded) and persist across visits (**Forget Game Data** clears them).
* **Local Server**: Extract `OpenLara-johnhsb-<tag>-web.zip` and run (Python 3 required):

```bash
python3 serve.py --tr1 <Tomb Raider 1 folder> --tr2 <Tomb Raider 2 folder>
```

Then open `http://127.0.0.1:8000/`. Texture packs are not applied in the web build.

### Texture Packs

Place `<LEVEL>_<tile>.png` or `.jpg` files in `texture/` inside your data folder (`texture/LARA_HEAD.png` replaces Lara's face). `src/platform/sdl2/texture_pack.sh` automates dumping original tiles and upscaling them with Real-ESRGAN.

---

## Building

| Platform | Command / Script |
|---|---|
| **Windows x64** | `src\platform\win\build_msvc.bat` (Visual Studio MSVC) |
| **Linux / WSL** | `src/platform/sdl2/build.sh` (SDL2, GLES 3 with GLES 2 runtime fallback) |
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
