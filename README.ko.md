# OpenLara (johnhsb fork)

[English](README.md) | **한국어 (Korean)**

[![License](https://img.shields.io/badge/License-BSD%202--Clause-orange.svg)](https://opensource.org/licenses/BSD-2-Clause)

클래식 Tomb Raider 오픈소스 엔진 [XProger/OpenLara](https://github.com/XProger/OpenLara)의 포크입니다.
업스트림 커밋 `3b268ca`(2026-07-26) 위에 `main` 기준 **322개 커밋**(`v1.3.0`, 파일 101개 변경, 약 +34,600줄 / -4,300줄)을 더해 **Tomb Raider II를 처음부터 엔딩까지 플레이할 수 있게** 하고, 게임플레이·물리·AI·충돌·트리거 규칙을 원작 동작에 맞추었으며, 그래픽 옵션·편의 기능·멀티플랫폼 자동 빌드를 보강했습니다.

- **다운로드**: [최신 릴리즈](https://github.com/johnhsb/OpenLara/releases/latest) (Windows x64, Linux x64·ARM64, macOS Universal, 웹). 업스트림 OpenLara 릴리즈와 구분되도록 묶음 이름은 `OpenLara-johnhsb-<태그>-<플랫폼>`이며, 안의 실행 파일 이름은 그대로 `OpenLara`입니다.
- **브라우저 실행**: <https://johnhsb.github.io/OpenLara/> (로컬 게임 파일을 브라우저 IndexedDB로 불러와 실행)
- **영문 문서**: [README.md](README.md)
- **추가 문서**: [docs/CHANGES.ko.md](docs/CHANGES.ko.md) (변경 요약) · [docs/DEVELOPMENT.ko.md](docs/DEVELOPMENT.ko.md) (빌드, 테스트 하네스, 크래시 분석, 개발 메모)
- **브랜치**: `main`은 Tomb Raider I·II 버그 수정 및 릴리즈용이며, [`tr3`](https://github.com/johnhsb/OpenLara/tree/tr3) 브랜치에서 Tomb Raider III를 구현 중입니다(아직 플레이 미지원).

> 게임 데이터는 포함되어 있지 않습니다. 정식으로 구입한 Tomb Raider I / II PC판 데이터가 필요합니다.

---

## 목차

1. [업스트림 대비 변경 요약](#업스트림-대비-변경-요약)
2. [스크린샷](#스크린샷)
3. [최종 확정된 게임플레이 및 엔진 로직 (업스트림 `3b268ca` 대비)](#최종-확정된-게임플레이-및-엔진-로직-업스트림-3b268ca-대비)
   - [1. 라라 움직임, 물리 및 특수 이동](#1-라라-움직임-물리-및-특수-이동)
   - [2. 충돌 판정, 방 판정 및 카메라](#2-충돌-판정-방-판정-및-카메라)
   - [3. 애니메이션, 모델, 전투 및 상호작용](#3-애니메이션-모델-전투-및-상호작용)
   - [4. 적 AI, 움직임 및 충돌 판정](#4-적-ai-움직임-및-충돌-판정)
   - [5. 트리거, 레벨 진행 및 스크립트 규칙](#5-트리거-레벨-진행-및-스크립트-규칙)
   - [6. 오브젝트, 함정, 장치 및 탈것](#6-오브젝트-함정-장치-및-탈것)
   - [7. 그래픽, 셰이더 및 렌더링](#7-그래픽-셰이더-및-렌더링)
   - [8. 사운드 및 음악](#8-사운드-및-음악)
   - [9. 저장 슬롯, UI, 실행 옵션 및 편의 기능](#9-저장-슬롯-ui-실행-옵션-및-편의-기능)
   - [10. 플랫폼, CI/CD 및 한국어 지원](#10-플랫폼-cicd-및-한국어-지원)
   - [11. 코드 구조 및 알려진 차이](#11-코드-구조-및-알려진-차이)
4. [실행](#실행)
5. [빌드](#빌드)
6. [원본 프로젝트 및 참고](#원본-프로젝트-및-참고)

---

## 업스트림 대비 변경 요약

| 분야 | 최종 반영 사항 |
|---|---|
| **Tomb Raider II** | *만리장성*부터 *저택(Home Sweet Home)* 엔딩까지 완주 가능: 적 30여 종, 탈것(스피드보트·스노모빌), 함정·장치, TR2 무기·조명탄, 사다리, 집라인, 보스(바르톨리·드래곤 및 단검 추출), 비밀 보상, 엔딩 구현 |
| **라라·물리** | 프레임률 독립 점프 궤적, 턱 끝·내리막 도약 높이 유지, 손 통과 프레임 모서리 잡기, 정적 메시 등반 차단, 앞점프 30°/s 회전, 경사 미끄러짐 수평 속도 보정, 원작 기준 Look/트리거/헤비 카메라 |
| **적 AI·충돌** | 적별 존(zone) 표 선택, `AI_FIXED` 존 전체 추격, 박스 겹침 경유점 결정화, 세이브 로드 후 경로 재탐색, 섹터 경계 벽 클리핑, TR1/TR2 3D 겹침 이동 취소, 벽·닫힌 문 차단(`walledFrom`), TR2 매복 숨김 및 아이템 드롭 |
| **오브젝트·트리거** | `HEAVY`/`ANTITRIGGER`/`COMBAT` 엄격 적용, 일회성 소진, 시간제 스위치 정지 시에만 재입력, `CAMERA_TARGET` 지연 적용, 포털 추적 다트·원반, 재무장 스프링보드, 플립 후 볼더·시체 낙하, 열쇠 구멍 자동 자세 정렬 |
| **그래픽·오디오** | 디테일 합성 HD 텍스처 팩, Sobel 노멀 맵, 원경 안개, 구름·지평선 하늘, 동적 조명, 절차적 용암·불꽃 셰이더, 상호작용 오브젝트 강조, 라라 고해상도 얼굴, 인스턴스별 반복음 정지 및 `playAgain` 중복 방지 |
| **세이브·CLI·플랫폼** | 저장 슬롯 16개(`savegame_01..16.dat`), 레벨 선택·플레이 시간, `F` FPS / `F11` 위치·`positions.txt` / `F12` 스크린샷, `--pos`/`--give`/`--activate`/`--load`, 게임별 세이브 폴더, Windows x64·PDB 크래시 덤프, Linux x64·ARM64(glibc 2.34 + GLES2 폴백), macOS Universal, 웹(IndexedDB·`serve.py`) |
| **Tomb Raider III** | `tr3` 브랜치 개발 진행 중 — 인도 1~3레벨 구현 완료(웅크리기·기어가기·전력질주·몽키 스윙, 독 시스템, 늪, 원숭이·코브라·시바+도탄 불꽃·독수리, 쿼드바이크, 벽 횃불·수평 화염 분사기·피라냐 떼, 사원 유적 함정, 21개 레벨 공식 아이템 이름, PC 세이브 크리스탈 회복) |

---

## 스크린샷

| | |
|---|---|
| ![텍스처 팩과 물](docs/screenshots/tr1-cistern-water.jpg) 텍스처 팩과 물 표현 (TR1) | ![하늘](docs/screenshots/tr1-vilcabamba-sky.jpg) 하늘과 원경 안개 (TR1) |
| ![Lost Valley](docs/screenshots/tr1-lost-valley-textures.jpg) 업스케일 텍스처와 노멀 맵 (TR1) | ![폭포](docs/screenshots/tr1-valley-waterfall.jpg) 폭포와 하늘 (TR1) |
| ![물 커스틱](docs/screenshots/tr1-caustics.jpg) 물 커스틱 (TR1) | ![마이다스의 손](docs/screenshots/tr1-midas-hand.jpg) 강조 표시된 마이다스의 손 (TR1) |
| ![스피드보트](docs/screenshots/tr2-venice-speedboat.jpg) 스피드보트와 항적 (TR2) | ![FPS 표시](docs/screenshots/tr2-venice-room-fps.jpg) 그림자와 FPS 표시 (TR2) |
| ![티베트 산기슭 절벽](docs/screenshots/tr2-tibet-cliffs.jpg) 티베트 산기슭의 절벽 (TR2) | ![티베트 산기슭 스노모빌](docs/screenshots/tr2-tibet-snowmobile.jpg) 티베트 산기슭의 스노모빌 (TR2) |
| ![용암](docs/screenshots/tr2-xian-lava.jpg) 흐르는 용암, 거품과 분출 (TR2 Temple of Xian) | ![용암에 빠진 라라](docs/screenshots/tr2-xian-lava-death.jpg) 용암 내부 시야와 셰이더 불꽃 (TR2 Temple of Xian) |

---

## 최종 확정된 게임플레이 및 엔진 로직 (업스트림 `3b268ca` 대비)

아래 내용은 중간 시행착오를 제외하고 **최초 업스트림(`3b268ca`) 대비 현재 최종 소스코드에 확정·반영된 동작과 로직만**을 정리한 것입니다. 원작 기준은 *Tomb Raider I–III Remastered*와 원본 스크립트·레벨 데이터(`TOMBPC.DAT`)입니다.

### 1. 라라 움직임, 물리 및 특수 이동

* **프레임률 독립 점프 궤적 (`Lara::move`)**:
  * `STAND_AIR`에서 수직 이동에 중력 보정항 `vel.y += g * (1.0f - h) * 0.5f * h` (`h = deltaTime * 30`, `g = velocity.y < 128 ? 6.0f : 1.0f`)를 적용해, 30/60/120/144Hz 등 어느 프레임률에서도 원작 30fps의 1프레임 중력 선적용 궤적(초기 속도 `-110` 기준 최고점 `954`)과 동일한 점프 높이를 유지합니다.
* **도약 높이 유지 (`Lara::isTakeOff`)**:
  * 애니메이션 0프레임에 수직 점프 명령(`jump.y != 0`)이 있는 동작을 도약 준비(take-off)로 판별합니다. 생존 상태로 `STAND_GROUND`/`STAND_SLIDE`에서 도약하는 동안 발판 끝을 지나도 `STAND_GROUND`를 유지하고, 내리막 경사의 하향 성분(`velocity.y > 0`)을 수평 벡터(`v * speed`)로 유지하며, 점프 명령이 실행될 때까지 바닥 스냅을 건너뜁니다.
* **공중 회전 및 천장·벽 반사 (`Lara::updateVelocity`, `Lara::move`)**:
  * 앞점프(`STATE_FORWARD_JUMP`) 회전 속도를 `TURN_JUMP = PI / 6`(초당 30°, 30fps 기준 1°/프레임)으로 적용하고 `velocity`도 함께 회전해 점프 궤적이 바라보는 방향으로 휩니다.
  * 공중에서 천장(`Collision::TOP`)이나 정면 벽(`ANIM_SMASH_JUMP`)에 닿으면 `velocity.y`를 `30.0f`로 급낙하시키지 않고 `1.0f`로 클램프해 원작처럼 느리게 낙하를 시작합니다.
* **경사 미끄러짐 (`Lara::updateVelocity`, `Lara::move`, `Character::update`)**:
  * `STAND_SLIDE`에서 경사면 벡터를 수평 크기로 정규화(`velocity *= |speed| / sqrt(vx² + vz²)`)하여 가파른 경사에서도 수평 미끄러짐 속도가 애니메이션 속도와 일치합니다.
  * `STAND_SLIDE` 중에는 최대 2클릭(`512`) 오름(`maxAscent`)을 허용해 경사 끝 구덩이에서 낮은 턱 위로 빠져나올 수 있습니다.
  * TR3(`VER_TR3`)에서는 박스가 없는 가파른 경사 섹터에서 `updateZone()`이 실패해도 라라 위치를 롤백하지 않습니다.
* **모서리 잡기, 매달리기 및 올라서기 (`Lara::getStateAir`, `Lara::getStateHang`, `Lara::getLedgeInfo`, `Collision`)**:
  * **탐색 조건**: `STATE_REACH`(`velocity.y >= 0`) 및 `STATE_UP_JUMP`에서 `ACTION`과 빈손일 때 검사합니다. 하강 중(`velocity.y > 0`)에는 1틱 전 높이(`bounds.min.y - (velocity.y + 1)`)에서 탐색합니다.
  * **수평 오프셋 및 뒤점프 처리**: 현재 속도(벽에 막혀 0이 되기 전 저장한 `jumpVelocity` 포함)와 충돌 밀림을 반영해 `LARA_RADIUS` 앞을 탐색합니다. 뒤로 점프하거나 정지한 경우(`v · dir <= 0`)에는 앞쪽(`dir * 128`)을 탐색해 라라가 마주 본 모서리를 잡습니다.
  * **손 통과 프레임 판정**: `|floor - hands| < 256` 확인 및 `getLedgeInfo()`로 경사 턱 재샘플링 후, `h1 = floor - hands`와 `h2 = h1 + stepY`의 부호가 교차하는(손이 모서리를 지나가는) 프레임에만 잡기가 성립합니다.
  * **정적 메시 겹침 차단 (`Lara::hitStatic`)**: 주변 최대 9개 방의 충돌 정적 메시를 `(LARA_RADIUS + 50, height + 50)` 범위에서 검사하여, 라라 몸체와 엄격히 겹치면 모서리 잡기와 올라서기를 모두 차단합니다.
  * **낮은 천장·경사 축·겹친 방**: `getLedgeInfo()`가 턱 위 `ledge - 160` 높이에서 방을 판정하고 필요 시 `roomAbove`를 재조회합니다. 매달림 중에는 `Collision::ledge`로 낮은 천장 해제를 막고 벽 방향 경사(`slantAxis`)만 가파름으로 판정합니다(원작의 손 간격 `SLOPE_DIF = 60`에 맞춰 `1` 초과면 옆 이동을 멈춤). 옆 이동이 막히면 높이까지 매달렸던 위치(`opos`, 원작의 `old_pos`)로 되돌리고 `ANIM_HANG`으로 돌아갑니다. 올라서기(`STATE_HANG_UP`/`STATE_HANDSTAND`) 중에는 턱 아래 방 경계 정면 충돌을 무시합니다.
  * **머리끈(`Braid`)**: 머리가 벽 섹터(`NO_FLOOR`)에 겹칠 때 바닥 보정을 생략합니다.
* **TR2+ 사다리 / 등반 벽 (`Lara`)**:
  * `getClimbStatus`, `getClimbFloor`(다리·트랩도어 오브젝트 바닥 포함), `getClimbCeiling`, `testClimbPos`/`UpPos`/`Stance`, `testLadderHang`으로 전체 등반 시스템을 구현했습니다.
  * 공중 벽 잡기(256 격자 정렬), 지상 등반 시작(`STATE_CLIMB_START`) 및 사다리 점프(`CLIMB_LADDER_JUMP = -116`), 매달림↔등반 전환, 프레임 주기 보정(`getLadderStep`), 시작·도착 칸 플래그 OR 기반 옆 바닥 출입, 상단 턱 없는 벽면 옆이동, 사다리 백플립(`ANIM_LADDER_BACKFLIP`)을 지원합니다.
* **TR2 집라인 (`getZipline`, `releaseZipline`)**:
  * `STATE_STOP` + `ACTION` + 빈손에서 `ZIPLINE_HANDLE`을 잡아(`ANIM_ZIPLINE_GRAB`) `STAND_HANG`으로 이동하며, 해제/종료 시 `ANIM_ZIPLINE_FALL`로 전방 속도와 `0.25 * speed`의 수직 속도를 유지하며 낙하합니다.
* **물속 걷기(Wade), 수면, 수영 및 물살**:
  * 기준 상수: `LARA_SURF_HEIGHT = 700`, `LARA_SURF_FLOOR = 316`.
  * TR2+에서는 바닥이 가파르지 않을 때(`!isFloorSteep()`)만 수면(`STAND_ONWATER`)에서 물속 걷기(`STAND_WADE`)로 전환합니다. `STAND_WADE`에서는 `Collision::slopesAreWalls`로 가파른 오르막 경사를 벽으로 막습니다.
  * 물 밖 올라오기(`waterOut`)는 필요 시 `roomAbove`의 바닥을 조회하고 가파른 경사(`|slantX| > 2 || |slantZ| > 2`)를 차단하며 높이에 따라 `ANIM_SURF_STAND`/`ANIM_WATER_OUT`을 선택합니다.
  * `SaveEntity::lara.stand`에 물속/수면/도하 상태를 저장·복원합니다.
  * **물살 (`applyFlow`)**: TR1/TR2는 라라가 이미 포함된 경로 박스를 건너뛰고 다음 박스 안쪽(최대 256 인셋)으로 운반합니다. TR3는 `sink.speed * 4`를 틱당 `1/16` 보간(이탈 시 `15/16` 감쇠)하고 수면 수영자를 잠수시킵니다.
* **TR3 기본 동작 (`main` 반영분, `VER_TR3` 전용)**:
  * **웅크리기·기어가기**: `LARA_HEIGHT_DUCK = 400`, 5점 천장 여유 검사(`testKeepDucked`), `testCrawl`(오름 127 / 내림 255 / 회전 45°/s), 앞뒤 기어가기, 양손 무기 수납 후 전환, 웅크리기/기어가기 줍기.
  * **전력질주 (`STATE_DASH` / `STATE_DASH_DIVE`)**: 4.0초(120틱) 대시 바. 완충 시에만 `STATE_RUN`에서 시작, 질주 중 소모 및 정지/보행 시 회복.
  * **늪 (`inSwamp`)**: 무조건 `STAND_WADE`, 이동 속도 절반, 낙하 속도 감쇠(`0.75/틱`) 및 `max(2.0, swampFall)/틱` 침몰, 점프·옆걸음·빠른 회전·웅크리기 차단, 머리가 수면 아래 `775` 초과 시 산소 6배 소모 후 초당 300 피해.

### 2. 충돌 판정, 방 판정 및 카메라

* **몸 가운데 높이 방 판정 (`Lara::updateRoom`)**:
  * `STAND_GROUND`, `STAND_AIR`, `STATE_HANG_UP`, `STATE_HANDSTAND`에서 발 대신 `pos.y - LARA_HEIGHT * 0.5f`로 방(`roomIndex`)을 판정해, 트랩도어 위나 방 경계 턱에서 아래 방으로 잘못 넘어가지 않게 합니다.
* **밀어내기 검증 (`Lara::canPushTo`) 및 이동 방향 충돌**:
  * `STAND_GROUND`에서 밀어내기 전 목표 위치와 `LARA_RADIUS` 앞이 벽·높은 턱(`pos.y - floor > 384`) 또는 낮은 천장(`floor - ceiling < LARA_HEIGHT` 또는 `ceiling > pos.y - LARA_HEIGHT`)이면 밀림을 적용하지 않습니다.
  * `Collision::Collision`은 `velocity.x != 0 || velocity.z != 0`일 때 실제 이동 벡터로 충돌 각도를 계산합니다(음수 축 이동·밀림 포함).
  * `stand == STAND_HANG`(매달림·옆이동·사다리·올라서기) 중에는 오브젝트와 적이 라라를 밀어내지 않습니다.
* **정적 메시, 벽 차단 및 인접 방 판정**:
  * `StaticMesh::isCollider()`는 `flags == 2`이면서 바운딩 박스 크기가 0보다 큰 메시만 충돌 처리해 크기 없는 정적 메시를 통과시킵니다.
  * `Controller::walledFrom(c)`는 두 바운딩 박스 중심 높이 사이의 선분을 32유닛 간격으로 포털을 따라 검사해 `[ceiling, floor]` 밖으로 벗어나면 벽/닫힌 문 차단(`true`)으로 판정합니다. 벽 구멍에서 나오는 `Moray`만 `false`로 예외 처리합니다.
  * `Controller::isNearRoom()`으로 동일 방 및 포털 직접 인접 방을 판정해 줍기와 함정 접촉에 사용합니다.
  * **TR2/TR3 적 밀림 박스**: TR2/TR3 적은 라라 반경 확장 없이 적 로컬 바운딩 박스 자체로만 라라를 밀어내 근접 상호작용이 막히지 않으며, 비행 적과 죽은 적(T-Rex 및 쓰러진 드래곤 제외)은 밀어내지 않습니다.
* **심연 / `NoFloor` (`Controller::getFloorInfo`, `Lara::update`)**:
  * `NoFloor` 높이가 지정된 레벨(`LVL_TR2_FLOATING`: `9728`)에서는 라라에 한해 `>= 9728`인 바닥을 `9728 + 26 * 256`으로 취급하고 `pos.y >= 9728` 도달 시 즉사시킵니다(적은 원래 바닥에 정지).
* **카메라 (`src/camera.h`)**:
  * **보기(Look) 카메라**: 머리 관절에서 `128` 위의 점을 기준으로 `CAM_OFFSET_LOOK = 512` 뒤에서 돕니다. 벽, 낮은 천장, 좁은 통로에 밀려 그 점에서 `CAM_LOOK_HEAD_IN = 256` 안으로 들어오면 라라의 눈 위치(`updateFirstPerson`, 머리 숨김, 시야각 유지)에서 보고, 공간이 `CAM_LOOK_HEAD_OUT = 384`보다 넓어지면 돌아옵니다. 그동안에도 3인칭 위치(`lookEye`)를 계속 계산해 돌아올 때 튀지 않습니다.
  * **트리거·헤비·고정 카메라**: `MODE_HEAVY`도 고정 카메라 위치와 `viewTarget`을 사용합니다. `MODE_LOOK`/`MODE_COMBAT` 중에는 트리거 카메라로 전환하지 않고, `MODE_HEAVY`는 타이머 만료 전까지 유지됩니다. 프레임 단위 임시 거리(`ICamera::distance`, 예: 징 치기 `3072`)를 지원합니다.
  * **오페라 하우스 엘리베이터 클리핑 (`Camera::clipLift`)**: 시점→타깃 8단계 샘플링으로 활성 `ELEVATOR`의 `liftFloor()`와 충돌 보정합니다.
  * **컷씬·늪·용암·심연**: `doCutscene()`은 마지막 프레임 정지(`hold`, 저택 엔딩)와 종료 시 기본 FOV 복원(`90°`/`65°`)을 지원합니다. `liftOverSwamp()`은 TR3 카메라를 늪 천장 1블록 위로 유지하고, `isUnderwater()`는 `room.flags.water && !room.lava`로 용암 방을 제외하며, `NoFloor` 추락 시 카메라 위치를 고정하고 라라만 바라봅니다.

### 3. 애니메이션, 모델, 전투 및 상호작용

* **애니메이션 없는 모델 처리 (`src/animation.h`, `src/controller.h`)**:
  * `Animation::setModel()`은 `model->animation < level->animsCount`일 때만 애니메이션을 바인딩하고, 없으면 `model->frame / 2`의 정적 프레임(`anims = NULL`, `framesCount = 1`)을 바인딩하며 갱신·조회·세이브/로드 전반에 안전 가드를 둡니다(TR2 조명탄 불꽃, 바르캉 마니차 3D 모델 등 지원).
* **메시 레이어 확장 (`MAX_LAYERS = 5`)**:
  * 등 무기(레이어 2 `wpnBack`), 왼손 조명탄(레이어 4 `JOINT_MASK_ARM_L3`), 적 메시 스왑(시안 석상 전사, TR3 원숭이)이 충돌 없이 공존합니다.
* **TR2+ 무기 및 조명탄 (`src/lara.h`)**:
  * **자동 권총**(피해 2), **M16**(피해 3, 이동 시 저자세 / 정지 시 상체 오버라이드), **작살총**(피해 4, 4발마다 재장전, 수중·수면 사용 가능), **유탄 발사기**(피해 30) 구현.
  * TR2+ 양손 무기는 전용 `RifleState` 상태 머신으로 발도·조준·발사·재장전·수납을 제어하고 사격 종료 시 루프음을 정지(`wpnStopLoopSounds`)합니다. 탄약 소진 시 권총 보유 여부에 따라 권총 전환 또는 수납합니다.
  * **조명탄**: 꺼내기·점화·보유·투척(`flareAnim`), 동적 광원 및 불꽃을 구현했으며 매달림·사다리·블록 밀기·집라인 중에도 유지되고 사망 시에만 떨어집니다. 바닥/수중 조명탄을 주울 때(`STATE_PICKUP_FLARE` / `ANIM_FLARE_PICKUP_UW`) 남은 연소 시간(`age`)이 보존됩니다.
* **조준 시야선 및 사격 판정**:
  * `checkOcclusion()`이 섹터 단위 `trace()`를 사용해 닫힌 문 너머 적은 차단하고 난간 아래 방 적은 정상 조준합니다.
  * `getVisiblePoint()`는 가슴 높이(`min.y + h/3`)를 먼저 검사하고 가려지면 머리 높이(`min.y + h/10`)를 조준합니다.
  * `getShotHit()`으로 사격선상의 깨지는 창문(`BreakableWindow`) 파괴 및 종(`Bell`) 울림·도탄을 처리합니다.
* **상호작용 및 피격 규칙**:
  * `hitTouch`로 적 접촉당 피격음(`TR::SND_HIT`)을 1회만 재생합니다. 방향별 움찔(`hitDir`)은 TR1 전용이며, TR3에서는 높이 `<= 256`인 작은 적에 대한 움찔을 생략합니다.
  * TR2/TR3 열쇠는 손 정렬 대신 구멍 위치에서 `KEY_FRAME(110)`에 나타나며 `KeyItemInv::initPose()`로 모델 모양에 맞춰 자동 정렬됩니다.
  * 스위치는 완전 정지(`asNone`) 상태에서만 눌립니다.
  * TR2 특수 상호작용(`LARA_SPEC`): **에어록 휠**(`WHEEL_KNOB`), **기폭 장치**(`DETONATOR`), **징**, **드래곤 단검 뽑기**, 레벨 시작·엔딩 연출 구현.
  * `useItem()` 기본 반환값을 `true`로 두어 사용처가 아닌 곳에서 퀘스트 아이템이 사라지지 않습니다.

### 4. 적 AI, 움직임 및 충돌 판정

* **존(Zone) 표 선택 및 공격적 무드 (`src/enemy.h`, `src/character.h`)**:
  * `getZones()`는 비행/수중(`zones.fly`), 1클릭 지상(`zones.ground1`), 4클릭 등반(`zones.ground4`, TR2+ `ClubThug`/`Yeti`/`Monkey`), 일반 지상(`zones.ground2`)을 선택하며, 모든 적이 자신의 존 표로 `targetZone()`을 판별합니다.
  * `AI_FIXED` 적은 같은 존(`zone == targetZone()`)이면 거리와 무관하게 `MOOD_ATTACK`으로 돌입합니다(TR2 `ShotgunGoon`, `Yeti`, `BirdGuardian`, `Mercenary 2/3`, `Shark`, `SpiderGiant`, `Tiger`, `SkidooDriver`, `XianWarrior`, `Dragon`, TR3 `Monkey`).
  * `AI_RANDOM` 적 및 모든 확률 판정은 플랫폼 차이를 없앤 `randControl()`(`rand() & 0x7FFF`)을 사용합니다.
* **경로탐색 및 세이브 로드 후 복구 (`Path`, `Enemy::think`)**:
  * `Path::getNextPoint()`는 두 박스 겹침 구간(폭 > 1024이면 512 인셋)에서 다음 박스 중심에 가장 가까운 결정적 지점을 경유점으로 선택합니다.
  * 존 변경, 경로 이탈(비행 적은 `index - 2` 허용), **세이브 로드 후 경로 부재**(`!path && targetBox != NO_BOX`) 시 자동으로 `findPath()`를 재실행합니다.
  * TR2/TR3는 `targetDist`를 수평(XZ) 거리로 계산하며, 공격 중 목표 박스(및 TR2 마지막 구간)에서는 매 틱 `goalPos()`로 직행합니다. TR3는 수직 겹침 박스 도달(`|pos.y - b.floor| < 512`)도 인정합니다.
  * `updateFlyHeight()`는 물속에 선 라라를 공격하는 비행 적이 수면 아래로 내려가지 않고 `min(머리 높이, waterLevel)`을 노리게 하며, 수면에 뜬 라라에게는 수면 높이로 내려옵니다.
* **회전 유지, 섹터 경계 벽 클리핑 및 등반 정렬**:
  * `Yeti`, `Monk`, `Tiger`, `XianWarrior`, `Dragon`은 직전 이동 상태의 최대 회전 한계(`maxTurn`)를 공격 상태까지 유지합니다.
  * `clipByBox()`는 박스 전체 끝이 아니라 **현재 1024×1024 섹터 경계에서 `radius` 안쪽**을 기준으로 밀어내며, `NO_BOX`(닫힌 문 섹터)·대형 적 `blockable`·타 존·단차 초과를 차단합니다. 대각 모서리 차단은 진행 방향 기준으로 해소하고, 지상 이동은 축별 슬라이딩 후 실패 시에만 되돌립니다.
  * `vaultTo()`로 등반/낙하 적(`ClubThug`, `Yeti`, `Monkey`)을 섹터 경계와 90° 정면으로 정렬합니다.
* **적 간 충돌 및 라라-적 접촉**:
  * **TR1·TR2 (`overlapsEnemy`)**: 이동 중인 적이 같은 방의 다른 이동 중인 적과 3D `radius` 이내로 겹치면 밀어내지 않고 해당 프레임 이동을 취소합니다. **TR3**는 기존 밀어내기(`collideEnemies`)를 유지합니다.
  * **밀림 전 접촉 마스크 (`touchBits` / `touching()`)**: 라라가 밀려나기 전에 접촉 비트를 적에게 기록해 근접 공격 판정 누락을 방지합니다.
  * **매복 숨김 (`hideAmbush`)**: TR2+ 미발동 적은 생성 및 로드 시 비가시화되며 활성화 시 나타납니다(`XianWarrior` 석상과 `Bartoli`는 초기 가시 유지).
  * **진영 전투 및 아이템 드롭**: `Mercenary 1/2`와 `Monk 1/2`는 `nearestOf()`로 상호 교전합니다(적 간 총격 피해 `1/10`; 수도승은 라라에게 10 초과 피해·사망·수면 중 피격 시 전역 `alliesHostile` 전환). TR2+ 적과 동일한 `(room, x, y, z)`에 놓인 픽업(`Moray` 제외)은 `carried[]`에 숨겨졌다가 사망 시(드래곤은 단검 추출 시) 바닥에 드롭됩니다.
  * **TR2 총격 (`Human::doShot`)**: 사격선상의 `WINDOW_1`을 깨고 원작 거리·횡이동 기반 명중 확률(`shotHitTR2`, 최대 8블록)을 계산합니다.
* **게임별 적 구현**:
  * **TR1 (`src/enemy_tr1.h`)**: TR1 전용 적 19종 분리, `targetZone()`/`randControl()` 및 `Bat` 비행 고도 보정.
  * **TR2 (`src/enemy_tr2.h`)**: 전 적 구현 — `MaskedGoon`(1~3, 애니메이션 공유), `ShotgunGoon`, `KnifeGoon`, `Gunman1`, `Gunman2`·화염방사병(`FlameStream`), `Mercenary`(1~3), `SkidooDriver`(블랙 스노모빌 본체+별도 운전자 애니메이션, 양쪽 기관총, 사망 시 탑승 가능한 `VEHICLE_SNOWMOBILE_BLACK` 생성), `ClubThug`(1~2, 2~4클릭 등반/낙하), `Yeti`(등반+처형 연출), `BirdGuardian`(사망 시 레벨 종료), `Monk`(1~2), `Winston`(냉동고 빙결), `Dog`, `Tiger`, `Mouse`, `Spider`(도약+비폭발 파편 분해), `SpiderGiant`, `Crow`/`Eagle`, `Moray`(1~2, 조준 불가·`walledFrom() = false`), `Diver`(작살+사망 부상), `Shark`(처형 연출)·`Barracuda`, `XianSpearman`/`XianKnight`(레이어 1 석상 메시 스왑 기상·석화, 검병 타 존 시 비행 전환), **바르톨리 → 드래곤**(3단 `SphereOfDoom` 변신 → `Dragon`+`DragonBack`, HP 300, 330틱 후 부활 전 측면에서 단검 추출 시 애니메이션 정지 후 침강하며 `DRAGON_BONES_FRONT/BACK` 생성 및 `-240`틱 `HEAVY` 트리거).
  * **TR3 (`src/enemy_tr3.h`, `src/enemy_tr2.h`)**: `Monkey` — 라라에게 피격 전까지 평화, 2~4클릭 등반/낙하, `AI_GUARD`/`AMBUSH`/`PATROL_1`/`MODIFY`/`FOLLOW` 마커 해석, `MEDIKIT_SMALL` 매복 지점 운반 및 `KEY_ITEM_4` 탈취(메시 스왑·`SaveEntity::monkey` 저장 포함). `Cobra` — 똬리·경계·공격 상태 및 TR3 독(`poison`) 부여(황녹색 맥동 체력바·지속 피해·구급약 해독). `Shiva` — 석상 기상, 쌍검 베기, 칼 교차 방어 중 정면 사격 도탄(`Character::deflectsShot()`) 및 가산 블렌딩 `RicochetSpark` 불꽃 연출(후면 사격은 정상 피해), 처치 시 쌍검 드롭. `ENEMY_VULTURE`는 TR2 `Crow` 재활용(`eagle = true`, HP 18, 공중 스폰 유지).

### 5. 트리거, 레벨 진행 및 스크립트 규칙

| 트리거 종류 | 최종 확정 조건 및 처리방식 (`Lara::checkTrigger`) |
|---|---|
| `ACTIVATE` | 조건 없이 활성화 (`flags.active \|= mask`). |
| `HEAVY` | `heavy == true` 객체(볼더, 밀기 블록, 적, 스노모빌, 종·징 등)만 발동. `heavy` 객체는 `HEAVY` 외 트리거를 모두 무시. |
| `PAD` | 라라가 바닥 접지(`pos.y == info.floor`)일 때만 발동. |
| `ANTIPAD` | `pos.y == info.floor`일 때 비트 해제 (`flags.active &= ~mask`). |
| `ANTITRIGGER` | TR2+ 전용. 라라 높이와 무관하게 섹터 위에서 비트 해제 (`flags.active &= ~mask`). |
| `COMBAT` | 무기를 꺼내 준비한 상태(`wpnReady() && !emptyHands()`)일 때만 발동. |
| `SWITCH` | 정지(`asNone`) 상태에서만 입력 허용. 동작 완료(`asInactive`) 및 `setTimer` 시 비트 토글(`^=`). `WHEEL_KNOB`은 `STATE_UP` 도달 시 1회 발동. |
| `KEY` | `DETONATOR`는 `useDetonator()`로 분기; 일반 열쇠·퍼즐 구멍은 사용 완료(`asInactive`) 시 발동. |
| `PICKUP` | 대상 픽업 엔티티가 이미 획득(`flags.invisible == true`)된 경우에만 발동. |
| `DUMMY` | 실행하지 않고 즉시 반환(오브젝트 바닥 참조용). |

* **일회성(`flags.once`) 소진**: 일반 트리거는 `TR::ACTIVE` 도달 시 `flags.once |= trigInfo.once`를 설정합니다. TR1/TR2의 일회성 `ANTIPAD`/`ANTITRIGGER`는 비활성화 즉시 `flags.once = 1`을 기록해 꺼진 함정이 다시 켜지지 않게 합니다.
* **시간제 스위치 복귀**: 타이머 만료로 돌아온 스위치는 먼저 `asInactive` 상태로 복귀 토글을 실행한 뒤 `asNone`이 되므로, 복귀 프레임에 누른 입력이 복귀 토글을 삼켜 문 상태가 반전되지 않습니다.
* **플립맵과 플립 효과**: `Level::flipMap()`은 용암 면·블록 갱신과 함께 `bodiesFall = true`를 설정합니다. 트리거에 플립 명령이 포함된 경우(`canFlip`) 실제로 플립이 발생했을 때(`needFlip`)만 `Action::EFFECT`를 실행합니다. TR2 효과 5~10번은 `TR2_FLOOD`~`TR2_SET_CHANGE`로 재매핑되며, 시간제/반복 효과음은 `stopEffectSound()`로 정리됩니다.
* **`CAMERA_TARGET` 지연 적용**: 명령 루프에서 타깃만 기록해 두고 모든 트리거 명령 처리 후 카메라가 `MODE_STATIC`/`MODE_HEAVY`일 때 반영해 명령 순서 의존성을 제거했습니다.
* **레벨 진행 및 데이터 보정**:
  * **시작 아이템 (`addStartItems`)**: 비어 있지 않은 레벨의 권총, `LVL_TR2_HOUSE`의 저택 열쇠(`KEY_ITEM_1`), `SKIDOO`/`MONASTRY`의 세라프(`PUZZLE_4`)를 레벨 시작 세이브 로드 시에도 복원합니다. `QUEST_ITEM_1/2`는 다음 레벨로 이월하지 않습니다.
  * **TR2 비밀**: 바닥 `Action::SECRET`을 무시하고 `SECRET_1..3` 드래곤 픽업 시 `saveStats.secrets` 기록 + `TRACK_TR2_SECRET(47)` 재생, 3개 모두 수집 시 레벨별 보상(`giveSecretReward()`)을 즉시 지급합니다.
  * **시작·엔딩 연출**: `--pos` 미지정 새 레벨 시작 시 `LARA_EXTRA_START`/`START_HOUSE`(단검 메시 스왑 + `PUZZLE_1`)를 재생합니다. `LVL_TR2_HOUSE`에서는 `CombatEnd`가 보스 제외 모든 적 전멸 시 샷건 보스를 활성화하고, 보스 사망 150틱 후 샤워 엔딩(`LARA_EXTRA_END_HOUSE` + `EndShotgun`)을 실행해 게임을 완료합니다.
  * **바닥·포맷 보정**: `fixFloorData()`가 황제의 무덤(`LVL_TR2_EMPRTOMB`) 방 91의 누락된 용암 6칸을 자동 패치하며, `isPickup()`에 `QUEST_ITEM_1/2`를 포함하고, TR3 `boxIndex == 0x7FF`를 `NO_BOX`로 매핑합니다.

### 6. 오브젝트, 함정, 장치 및 탈것

* **탈것 (`src/objects_tr2.h`, `src/objects_tr3.h`: `Vehicle`, `SpeedBoat`, `Snowmobile`, `Quadbike`)**:
  * 30fps 고정 스텝(프레임당 최대 4스텝)과 원작 정수 각도·삼각함수를 공유합니다. `Vehicle::getHeight()`가 `getFloorInfo()`를 함께 조회해 닫힌 트랩도어·다리 같은 오브젝트 바닥 위를 정상 주행합니다.
  * **스피드보트**: 5점 부력 피치/롤, 속도(기본 `90` / 걷기 `30` / 부스트 `140` / 후진 `-20`), 곤돌라 밀어내기(< 80) 및 충돌 파괴(`>= 80`), 물리 물보라·항적 스프라이트, 보트 선체 깊이 오클루더(`renderBoatWaterOccluders`), 기뢰(`TrapMine`) 충돌 시 보트·라라 폭파 + `HEAVY` 트리거 + 전 기뢰 연쇄 폭발.
  * **스노모빌(적색·무장 흑색)**: 관성 드리프트·경사 미끄러짐(`100`/`50`/`150` 부스트/`-30`), 일반 적 로드킬, 적 스노모빌 측면 밀어내기, 트랙 벨트·눈보라 렌더링, 무장형 양쪽 기관총 자동 조준(전방 ±30°·8블록·발당 3 피해), 치명 낙하(`> 154`) 시 공중 이탈(`letGo`) 및 착지 폭발.
  * **쿼드바이크 (TR3 `VEHICLE_QUADBIKE`)**: `Vehicle` 물리를 재활용하며 TR3 29개 애니메이션(`LARA_UPV` 슬롯 11) 상태 머신, 정지 터보 부스트(`DASH` + 가속), 적 로드킬, 침수 하차(`FLAG_SUBMERGED`, 바닥 침강), 엔진음(`152..156`)을 지원합니다. 탑승 프레임 `move()` 중복 실행 및 주행 중 `checkInteraction()` 오동작을 차단하고, 하차·세이브 로드 시 `LARA_SKIN`(`2315`)이 아닌 `Lara::animModel`(`LARA`, 기준 0)로 복원해 TR3 애니메이션 배열 초과 크래시를 방지합니다.
  * **세이브/로드**: 탈것·집라인·특수 애니메이션 탑승 상태는 저장하지 않고 로드 시 `Character::setSaveData()` 이전에 하차 및 `animModel` 복원을 처리하며, 탈것 자체 위치는 복원합니다.
* **함정 및 장치**:

| 오브젝트 / 함정 | 최종 확정 작동 조건 및 처리방식 (`objects.h`, `objects_tr1/2/3.h`) |
|---|---|
| **스프링보드** | 라라 생존·지상(`stand != STAND_AIR`)·동일 섹터·동일 바닥 높이·보드 `STATE_OFF`일 때 발동. `vy = -240`(`ANIM_FALL_FORTH`), 수평 속도는 현재 애니메이션 속도(후진 시 음수) 또는 착지 애니메이션 중 전진(`FORTH`) 입력 시 `ANIM_LANDING_RUN` 속도 적용. `STATE_ON`이 `STATE_OFF`로 복귀(29프레임)하면 재무장. 스노모빌도 도약(`vy = -200`). |
| **다트·원반** | `Dart`가 매 프레임 `getSector()`로 포털을 따라 방 번호를 갱신하며, 천장을 검사하지 않고 바닥·벽(`pos.y >= info.floor`) 충돌 시에만 파괴(부유섬 천장 위 스폰 원반 정상 비행). 라라 접촉 시 1회 50 피해. |
| **구르는 공·드럼통** | 대기→구름 전이(TR2는 애니메이션 속도로 구르며 오브젝트 바닥 지원), 매 틱 `HEAVY` 트리거, `testStopTR2()`로 벽·낮은 천장 정지. 플립맵 등으로 정지된 공 아래 바닥이 꺼지면(`isFloorGone()`) `Level::updateBodies()`가 재활성화해 새 바닥으로 낙하. |
| **칼날·가시 함정** | `TrapSpindle`은 `NO_FLOOR`에서 180° 반전, `TrapBladeWall`/`TrapBladeStatue`는 칼날 메시 마스크로 피해, `TrapSpikeWall`/`TrapSpikeCeiling`은 바닥 변화/바닥 위 1024까지 이동 후 비활성 시 원위치 복귀. 모든 함정은 `touchLara()`(인접 방 + 확장 바운드 + 구체 선택 검사) 적용. |
| **고드름** | `STATE_BREAK → STATE_FALL`(중력, `200×30dt` 피해), 착지 시 파편 마스크 `0x2B` 전환(세이브 복원). |
| **프로펠러·환풍기·전기톱** | `isActive() && !flags.once` 동안 회전·`200×30dt` 피해. `SAW`는 항상 고체이며, 비행기 프로펠러·공기 환풍기는 정지(`STATE_OFF`) 즉시 `isCollider()` 해제(`PROPELLER_WATER`는 정지 애니메이션 종료 후 해제). |
| **깨지는 창문** | `WINDOW_1`은 라라/적 사격(`getShotHit`) 또는 라라 정면 돌진(속도 성분 `>= 50`) 시, `WINDOW_2`는 트리거 시 비폭발 파편 분해 후 창틀(메시 8)만 남김. |
| **종·징·큰 그릇** | `Bell`은 라라 사격에 울리며 스윙 중 `HEAVY` 발동. `Gong`은 `KEY_ITEM_2` 사용 시 `GongBonger`를 생성(41프레임 트랙 61+진동, 79프레임 `HEAVY`). `LavaBowl`은 210틱 `HotLiquid` 투하, 150틱에 플립맵 4 강제 전환, 마지막 방울 착지 시 반복음 정지. |
| **엘리베이터 (오페라)** | 2×2 샤프트의 바닥·천장을 문 개폐에 따라 동적 계산(`liftFloor()`, 닫힌 문은 벽 차단). 3초 대기 후 `22×256` 하강/복귀하며 라라 Y 위치 동기화. |
| **지진·헬리콥터·경보·환경음** | `EarthquakeTR2`는 진동·지진음과 함께 같은 방 `TRAP_FLAME_EMITTER`/`TRAP_CEILING_1` 무작위 활성화; `Helicopter`는 `flags.once` 시 이륙 후 숨김; `SoundAlarm`(점멸 광원+경보음), `ClockChimes`, `DoorBell`, `BurglarAlarm`, `SoundSource`(새소리·물방울). |
| **열쇠 구멍 모델 장착** | TR2/TR3에서 `KeyItemInv::initPose()`가 정점 공분산 3×3 야코비 고유값 분해로 좁은 날 방향을 벽 안쪽 40% 깊이에 자동 정렬 후 변환 행렬 고정. |
| **TR3 오브젝트 (`objects_tr3.h`)** | `TorchFlame`(벽 횃불 코어 + 최대 16개 상승 불길 퍼프 + 동적 광원/소리), `SideFlame`(`PARTICLE_FIRE_4` 수평 화염 분사기 퍼프 및 점화/피해), `PiranhaShoal`(리더 1+피라냐 24마리, `anchorRoom` 진입 시 추적·반경 256 내 4 피해/틱, 반짝이는 동적 삼각형 렌더링), `Quadbike`(`Vehicle` 재활용), TR2 함정을 재활용한 `TRAP_WALL_KNIFE_BLADE`·`TRAP_SPIKES_VERT` 및 TR3 가시 효과음(`147`/`145`). |

### 7. 그래픽, 셰이더 및 렌더링

* **HD 텍스처 팩 (`Level::loadHDTiles`, `blendHDTile`)**: `texture/<LEVEL>_<tile>.png`(OpenGL에서는 `stb_image`로 `.jpg` 포함) 로드. 원본 불투명 텍셀의 쌍선형 확대 위에 업스케일 고주파 디테일(`hd - boxBlur(hd)`)만 경계 감쇠와 함께 합성(`OL_TEXTURE_PACK_MIX`, 기본 `1.0`). `min(8192, GL_MAX_TEXTURE_SIZE)` 초과 시 자동 축소, 멀티스레드 병렬 처리(`parallelFor`, 최대 16스레드), `OL_DUMP_TEXTURES=1` 추출 및 `src/platform/sdl2/texture_pack.sh` 자동화 지원.
* **노멀 맵 (`Atlas::makeNormalMap`, `compose.glsl`)**: 3×3 평활화 + Sobel 필터로 탄젠트 공간 노멀 맵을 병렬 생성하고, `TYPE_ROOM`에서 화면 미분(`dFdx`/`dFdy`) 기반 범프 조명을 적용합니다. *표면 질감(Surface Relief)* 설정(`0..10`, 기본 `3`), `OL_NORMAL_MAP=0`, `OL_BUMP`로 제어합니다.
* **원경 안개 및 하늘 (`compose.glsl`, `sky.glsl`)**: 3블록(`3072`) 밖부터 제곱 지수 감쇠하는 원경 안개(*안개 거리*/*안개 색* 설정 및 `OL_FOG`/`OL_FOG_COLOR`). TR1은 검정 클리어 색을 유지하고 TR2+는 안개 색과 맞춥니다. 하늘 셰이더는 지평선 안개 연결과 TR2 하늘 띠 이음새 보간을 지원하며 TR2 야외 레벨용 구름·태양 프리셋을 추가했습니다.
* **동적 조명 (`EffectLight`)**: 조명 품질 `MEDIUM` 이상에서 방 이동을 추적하며 `Flame`, `TrapLavaEmitter`, `Explosion`, `FlameStream`, `TorchFlame`의 동적 광원을 갱신합니다.
* **용암 셰이더 및 불꽃 셰이더 (`water.glsl`, `Level::renderLava`, `renderFlames`)**:
  * 용암 바닥 방(`room.lava`)은 물 셰이더·코스틱·수중 색조에서 제외되며, 물 품질 `HIGH`(OpenGL·WebGL)에서 FBM 흐름·껍질·발광 균열·터지는 거품을 그립니다. 용암 분출기는 식어가는 방울·잔상·불티·깜빡이는 주황빛을 생성하고, 용암 안 카메라에는 짙은 붉은 오버레이(`renderLavaTint`)를 덮습니다.
  * 불타는 라라와 불꽃 함정은 절차적 FBM 빌보드 불꽃과 상승 불씨·연기를 렌더링합니다(하위 품질에서는 원본 스프라이트 폴백).
  * 물 셰이더에 파도·보트 항적 거품(`calcFoam`)과 방 경계 파도 감쇠(`calcEdgeFade`)를 추가했습니다.
* **시각 보강 및 안정성**:
  * **상호작용 오브젝트 강조 (`getInteractGlow`)**: 스위치, 미사용 열쇠/퍼즐 구멍, 미사용 기폭 장치, 마이다스의 손을 사인파 맥동으로 은은하게 밝힙니다(사용 후 해제).
  * **라라 얼굴 텍스처**: `texture/LARA_HEAD.png`(+ `LARA_HEAD_ANGRY.png`, `LARA_HEAD.txt`)를 복제 `HEAD_CLUT`로 머리 폴리곤에만 적용합니다.
  * **가시 방 중복 제거**: `getVisibleRooms()`가 이미 보이는 방의 포털 영역을 합집합으로 병합해 대형 개방 레벨(*부유섬* 등)의 방 목록 넘침 깜박임을 제거했습니다.
  * **애니메이션 텍스처 블렌딩**: `animTexFrac`으로 연속 프레임 간 크로스페이드를 적용합니다.
  * **TR3 피 스프레이 (`BloodSpray`)**: 6~13개 플랫 빌보드 입자로 중력·페이드를 24틱 시뮬레이션합니다.
  * **하드웨어 클램핑 및 GLES 2 폴백**: 설정(`SETTINGS_VERSION = 10`, v7~v9 호환)을 하드웨어 지원 범위로 제한하고, WSL Mesa D3D12는 수면 품질을 `MEDIUM`으로 상한 제한합니다. SDL2는 GLES 3 미지원 GPU(라즈베리파이 3 VideoCore IV 등)에서 창·컨텍스트 생성을 자동으로 GLES 2로 폴백합니다.

### 8. 사운드 및 음악

* **중복 디코딩 방지 및 객체별 반복음 정지 (`src/sound.h`)**:
  * `Sound::playAgain()`이 샘플 스트림 생성 전에 재생 중인 `UNIQUE`/`REPLAY` 채널을 재사용해 매 프레임 할당을 제거합니다(정지 대기 채널 제외).
  * `Sound::stop(id, &pos)`로 특정 객체 주소(`&pos`)에 묶인 반복음 채널만 정지합니다(불꽃, 볼더, 플립 효과, 경보, 프로펠러/전기톱, 회전 칼날, 큰 그릇, 스노모빌 용병, 시안 검병, 드래곤).
  * `Sound::noOutput`으로 오디오 장치를 열 수 없을 때 재생 요청을 즉시 폐기해 채널 고갈을 막고, SDL2는 `obtained.samples`에 맞춰 버퍼를 동적 할당합니다.
* **PC 음악 팩 및 효과음**: TR2 PC 음악 팩(`music/TrackNN.ogg`) 자동 탐색, `TRACK_TR2_SECRET(47)`, TR2 컷신 자막 매핑, TR1 누락 효과음(상승 블록·모래·파워업·트랩도어), TR2 환경음·이벤트음(새소리·물방울·시계 종소리·초인종·경보·홍수·샹들리에)을 추가했습니다.

### 9. 저장 슬롯, UI, 실행 옵션 및 편의 기능

* **저장 슬롯 16개 (`src/savegame.h`, `src/inventory.h`)**:
  * `savegame_01.dat`~`savegame_16.dat`(`OLS2` 형식)을 기존 `savegame.dat`(현재 위치 + 레벨 시작)과 함께 사용합니다. 슬롯 저장 시 현재 위치도 갱신되어 빠른 불러오기(`9`)와 `--load`가 항상 최신 저장을 엽니다.
  * 패스포트 **불러오기** 페이지에는 현재 위치와 번호 슬롯을 레벨 플레이 시간과 함께 표시하고, **새 게임 / 레벨 선택** 페이지에는 *처음부터*(게임 중 *레벨 다시 시작*) 아래에 지나온 레벨 시작을 나열하며, **저장** 페이지(`5` 키 / TR1 세이브 크리스탈)는 마지막 사용 슬롯에서 16슬롯 목록을 엽니다. 16줄 초과 목록은 스크롤되며 위쪽 화살표를 글리프(`UI::specOut(..., 80)`)로 정상 출력합니다.
* **단축키**:
  * **`F`**: FPS 표시 토글(조작 키 미바인딩 시; 디버그 플립맵은 `Shift+F`).
  * **`F11`**: 레벨·방·좌표·각도·체력·인벤토리 화면 표시 토글 및 재현 명령줄(`<level> --pos=... --give=ITEM:N,...`)을 `<saveDir>/positions.txt`에 기록.
  * **`F12`**: 게임별 세이브 폴더에 `screenshot_NNNN.jpg` 저장.
* **게임별 세이브 폴더**: `tr1/`, `tr2/`, `tr3/`, `tr4/` 하위로 세이브·설정·스크린샷을 분리하며, 최초 실행 시 기존 공용 폴더의 `savegame.dat`/`settings`를 자동 복사합니다.

### 10. 플랫폼, CI/CD 및 한국어 지원

* **Windows x64**: `src/platform/win/build_msvc.bat`(Visual Studio x64 `/MT /O2 /LTCG /Zi /DEBUG`, 로컬 인증서 서명 선택); 릴리즈 빌드는 `OpenLara.log` 출력과 크래시 시 PDB 기반 콜스택 기록 + `OpenLara.dmp` 미니덤프 생성을 지원합니다.
* **Linux / WSL**: SDL2 GLES 3→2 폴백, WSL `GALLIUM_DRIVER=d3d12` 자동 감지, 대소문자 무시 파일 탐색(`osFixPathCase`), 의존성 점검·설치 스크립트 `src/platform/sdl2/install-deps.sh`(`apt`/`dnf`/`zypper`/`pacman`), Ubuntu 22.04 CI 기반 **glibc 2.34** 타깃(x64·ARM64).
* **macOS**: Xcode 프로젝트 갱신(`MACOSX_DEPLOYMENT_TARGET=12.0`), `src/platform/osx/build.sh --universal`(arm64 + x86_64), F1~F12·숫자 키패드 입력, 명령줄 옵션 파싱.
* **웹 (Emscripten)**: Emscripten 7.0.1 WebGL2 빌드(`WEB_PC_DATA`), 브라우저 로컬 저장소(IndexedDB `openlara-data`) 기반 **Open Game Folder**, 로컬 전용 서버 `src/platform/web/serve.py`.
* **GitHub Actions**: `.github/workflows/release.yml`이 `v*` 태그 시 5종 묶음(Windows x64 + PDB, Linux x64, Linux ARM64, macOS Universal, 웹)을 자동 빌드·업로드하고, `.github/workflows/pages.yml`이 `main` 푸시 시 GitHub Pages에 웹 버전을 자동 배포합니다.
* **한국어 지원 및 도구**: TR2 컷신 1~3 한국어·영어 자막, 한국어 글리프 확장(`500 → 584`자, 4페이지), Python 한글 글리프 생성기(`src/tools/glyphs/ko_glyphs.py`), 브라우저 파형 기반 자막 싱크 편집기(`src/tools/subtitles/`).

### 11. 코드 구조 및 알려진 차이

* **헤더 분리**: 게임별 적·오브젝트를 `src/enemy_tr1.h`, `src/enemy_tr2.h`, `src/enemy_tr3.h` 및 `src/objects_tr1.h`, `src/objects_tr2.h`, `src/objects_tr3.h`로 분리하고 공용 코드는 `src/enemy.h`, `src/objects.h`에 유지합니다.
* **알려진 소소한 TR2 원작 차이** (본편 진행에 영향 없음):
  * 저택 어설트 코스의 기록 시계가 없습니다.
  * 맞은 방향에 따른 움찔 동작은 TR1에만 있습니다.
  * 저택 엔딩 장면 끝의 화면 페이드가 없습니다.
  * 고정 카메라의 "룩·무기로 벗어날 수 없음" 플래그를 처리하지 않습니다 (TR1·TR2 공통).
  * 물속에 떨어진 조명탄은 바닥에서도 천천히 떠밀려 줍는 위치가 원작과 다소 다를 수 있습니다.
  * 물속에 선 라라를 공격하는 새·박쥐는 물 밖 머리를 노리고 수면 아래로 내려가지 않습니다(수면에 뜬 라라와 비행 구역 제한은 원작과 동일).

---

## 실행

1. [Releases](https://github.com/johnhsb/OpenLara/releases/latest)에서 플랫폼에 맞는 묶음(예: `OpenLara-johnhsb-v1.3.0-windows-x64.zip`)을 받아 풀고, 실행 파일을 PC판 게임 폴더(`data/`(TR2) 또는 `DATA/`(TR1), `audio/` 또는 `music/`, `fmv/`가 있는 곳)에 둡니다.
2. 실행합니다. 필요 시 레벨과 시작 조건을 지정할 수 있습니다.

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

### 실행 옵션

| 옵션 | 뜻 |
|---|---|
| 첫 인자 (Linux는 `-l`) | 바로 시작할 레벨 파일 |
| `--pos=room,x,y,z,angle` | 라라의 시작 위치와 각도(도) (Windows; macOS 디버그) |
| `--give=item[,item...]` | 시작 시 인벤토리에 아이템 지급 (Windows; macOS 디버그). `ALL`(해당 레벨의 열쇠·퍼즐·퀘스트 아이템 전부), `이름:N`(N개/탄 수까지 보충), 아이템 이름(`KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, `SHOTGUN`, `M16`, `GRENADE`, `MEDIKIT_BIG`, `FLARES` 등) 또는 타입 번호 지원 |
| `--activate=index[,index...]` | 레벨 시작 1초 뒤 작동시킬 엔티티 인덱스 |
| `--load` (Linux는 `-s`) | 로고·인트로를 건너뛰고 가장 최근 세이브를 바로 불러옴 |
| `-d dir`, `-f` (Linux) | 데이터 폴더 지정, 전체 화면 |

`--give`는 메뉴에서 세이브를 불러온 뒤에도 적용됩니다(예: 바르캉 수도원 세라프 `OpenLara.exe --give=PUZZLE_4`, 혹은 `--give=ALL,M16`).

게임 중 **F11**을 누르면 현재 레벨·방·좌표·각도·체력·인벤토리가 표시되고, 같은 조건으로 재시작하는 실행 줄이 `<saveDir>/positions.txt`에 기록됩니다.

```
DATA/EMPRTOMB.TR2 --pos=74,73610,32256,57115,90 --give=SHOTGUN:302,UZIS:1500,MEDIKIT_SMALL:15,KEY_ITEM_2:1,FLARES:33
```

### 저장 위치

세이브, 설정, `positions.txt`, `F12` 스크린샷은 게임별 폴더에 저장됩니다.

* **Windows**: `%APPDATA%\OpenLara\tr1`, `tr2`
* **Linux**: `~/.openlara/tr1`, `tr2`
* **macOS**: `~/Library/Application Support/OpenLara/tr1`, `tr2`

### Linux

릴리즈 묶음(x64·ARM64)은 glibc 2.34 이상(Ubuntu 22.04, Debian 12, Raspberry Pi OS 12, Fedora 35 이후)과 SDL2, EGL·GLES, ALSA, udev가 필요합니다. 동봉된 `install-deps.sh`로 빠진 라이브러리를 확인·설치할 수 있습니다.

```bash
./install-deps.sh           # 확인 후 설치 명령을 보여 주고 물어본 뒤 설치
./install-deps.sh --check   # 확인만 (0: 모두 있음, 1: 빠진 라이브러리 있음, 2: 미지원 시스템)
./install-deps.sh --yes     # 묻지 않고 설치
```

더 오래된 glibc 또는 musl(Alpine) 환경에서는 `src/platform/sdl2/build.sh`로 직접 빌드합니다.

### 웹 버전

* **바로 실행**: <https://johnhsb.github.io/OpenLara/> 에서 **Open Game Folder**로 PC판 TR1/TR2 폴더를 고르면 브라우저 IndexedDB에만 저장되어 서버 업로드 없이 실행됩니다(**Forget Game Data**로 삭제).
* **로컬 서버 실행**: `OpenLara-johnhsb-<태그>-web.zip`을 풀고 Python 3로 실행합니다.

```bash
python3 serve.py --tr1 <Tomb Raider 1 폴더> --tr2 <Tomb Raider 2 폴더>
```

이후 `http://127.0.0.1:8000/`을 브라우저로 엽니다. 웹 버전에는 텍스처 팩이 적용되지 않습니다.

### 텍스처 팩

데이터 폴더의 `texture/`에 `<LEVEL>_<tile>.png` 또는 `.jpg`를 두면 타일을 대체합니다(`texture/LARA_HEAD.png`는 라라 얼굴 텍스처 교체). `src/platform/sdl2/texture_pack.sh`로 원본 타일 추출과 Real-ESRGAN 업스케일을 자동화할 수 있습니다.

---

## 빌드

| 플랫폼 | 빌드 스크립트 |
|---|---|
| **Windows x64** | `src\platform\win\build_msvc.bat` (Visual Studio MSVC) |
| **Linux / WSL** | `src/platform/sdl2/build.sh` (SDL2, GLES 3 및 GLES 2 런타임 폴백) |
| **macOS** | `src/platform/osx/build.sh` (`-d` 디버그, `-u` / `--universal` Apple Silicon + Intel) |
| **웹 (WASM)** | `src/platform/web/build.sh` (Emscripten) |

릴리즈 묶음(Windows x64 + PDB, Linux x64·ARM64, macOS Universal, 웹)은 버전 태그(`v*`) 푸시 시 `.github/workflows/release.yml`이 자동 빌드해 업로드합니다.

---

## 원본 프로젝트 및 참고

OpenLara는 [XProger](https://github.com/XProger)가 만든 엔진입니다:
[WebGL 데모](http://xproger.info/projects/OpenLara/) ·
[업스트림 저장소](https://github.com/XProger/OpenLara) ·
[Discord](https://discord.gg/EF8JaQB) ·
[Tomb Raider Forums](http://www.tombraiderforums.com/showthread.php?t=216618)

원작 동작은 *Tomb Raider I–III Remastered*를 기준으로 만들었으며, 일부 게임 로직은 [tomb3](https://github.com/Trxyebeep/tomb3)(TR3)와 [TRX](https://github.com/LostArtefacts/TRX)의 동작을 참고해 확인했고 코드는 옮기지 않았습니다.
