# OpenLara (johnhsb fork)

[English](README.md) | **한국어 (Korean)**

[![License](https://img.shields.io/badge/License-BSD%202--Clause-orange.svg)](https://opensource.org/licenses/BSD-2-Clause)

클래식 Tomb Raider 오픈소스 엔진 [XProger/OpenLara](https://github.com/XProger/OpenLara)의 포크입니다.
업스트림 커밋 `3b268ca`(2026-07-26) 위에 `main` 기준 **659개 커밋**(`v2.0beta2`, 파일 123개 변경, 약 +58,000줄 / -5,100줄)을 더해 **Tomb Raider II를 처음부터 엔딩까지 플레이할 수 있게** 하고, **Tomb Raider III(베타)**를 추가하고, 게임플레이·물리·AI·충돌·트리거 규칙을 원작 동작에 맞추었으며, 그래픽 옵션·편의 기능·멀티플랫폼 자동 빌드를 보강했습니다.

- **다운로드**: [릴리즈](https://github.com/johnhsb/OpenLara/releases) (Windows x64, Linux x64·ARM64, macOS Universal, 웹). 업스트림 OpenLara 릴리즈와 구분되도록 묶음 이름은 `OpenLara-johnhsb-<태그>-<플랫폼>`이며, 안의 실행 파일 이름은 그대로 `OpenLara`입니다.
- **브라우저 실행**: <https://johnhsb.github.io/OpenLara/> (로컬 게임 파일을 브라우저 IndexedDB로 불러와 실행)
- **영문 문서**: [README.md](README.md)
- **추가 문서**: [docs/CHANGES.ko.md](docs/CHANGES.ko.md) (상세 변경 내역) · [docs/DEVELOPMENT.ko.md](docs/DEVELOPMENT.ko.md) (엔진·게임플레이 기술 명세, 빌드, 테스트 하네스, 크래시 분석, 개발 메모)
- **세 게임을 한 소스로**: `v2.0beta`부터 Tomb Raider I·II·III를 모두 `main`에서 개발하고 릴리즈합니다. 같은 실행 파일이 놓인 폴더의 게임을 실행합니다.

> 게임 데이터는 포함되어 있지 않습니다. 정식으로 구입한 Tomb Raider I / II / III PC판 데이터가 필요합니다.

---

## 목차

1. [업스트림 대비 주요 변경사항](#업스트림-대비-주요-변경사항)
2. [스크린샷](#스크린샷)
3. [Tomb Raider III 개발 진행 현황](#tomb-raider-iii-개발-진행-현황)
4. [실행](#실행)
5. [빌드](#빌드)
6. [원본 프로젝트 및 참고](#원본-프로젝트-및-참고)

---

## 업스트림 대비 주요 변경사항

업스트림 `3b268ca` 대비 이 포크의 핵심 변경사항은 **Tomb Raider II 완주 지원**, **Tomb Raider III 지원(베타)**, 원작 기준 게임플레이·물리·AI 복원, 그래픽·편의 기능 강화, 멀티플랫폼 자동 빌드입니다.

| 분야 | 주요 변경사항 |
|---|---|
| **Tomb Raider II** | *만리장성*부터 *저택(Home Sweet Home)* 엔딩까지 완주 가능: 적 30여 종, 스피드보트·스노모빌, 함정·장치 전반, TR2 무기·조명탄, 사다리, 집라인, 보스(바르톨리·드래곤 및 단검 추출), 비밀 보상, 엔딩 구현 |
| **라라·물리** | 프레임률 독립 점프 궤적(30/60/120/144+ Hz), 턱 끝·내리막 도약 높이 유지, 손 통과 프레임 모서리 잡기, 정적 메시 등반 차단, 앞점프 30°/s 회전, 원작 기준 경사 미끄러짐 속도, Look/트리거/헤비 카메라 동작 보정 |
| **적 AI·충돌** | 적별 존(zone) 표 선택, 존 전체 추격 무드, 결정적 경로 경유점 및 세이브 로드 후 경로 재탐색, 섹터 경계 벽 클리핑, 벽·닫힌 문 차단, TR1/TR2 적 겹침 처리, 매복 숨김, 진영 전투 및 보유 아이템 드롭 |
| **트리거·오브젝트** | `HEAVY`/`ANTITRIGGER`/`COMBAT` 엄격 적용, 일회성 소진, 시간제 스위치 복귀 처리, 카메라 타깃 지연 적용, 포털 추적 다트·원반, 재무장 스프링보드, 플립 후 볼더·시체 낙하, 열쇠 구멍 자동 자세 정렬 |
| **그래픽·오디오** | 디테일 합성 HD 텍스처 팩, Sobel 노멀 맵, 원경 안개, TR2 야외 하늘·구름, 포털 너머 동적 조명, 절차적 용암·불꽃 셰이더, 상호작용 오브젝트 강조, 라라 고해상도 얼굴, PC 음악 팩(`TrackNN.ogg`), 인스턴스별 반복음 정지 및 중복 디코딩 방지 |
| **세이브·편의·플랫폼** | 저장 슬롯 16개(`savegame_01..16.dat`) 및 레벨 선택·플레이 시간, `F` FPS / `F11` 위치 표시(`positions.txt`) / `F12` 스크린샷, `--pos`/`--give`/`--activate`/`--load`, 게임별 세이브 폴더, 한국어 자막·글리프 확장, Windows x64·PDB 크래시 덤프, Linux x64·ARM64(glibc 2.34 + GLES 2 폴백), macOS Universal, 웹(IndexedDB·`serve.py`) |
| **Tomb Raider III** | 베타 — 20개 레벨과 라라의 저택에 적·보스·함정·퍼즐·탈것(쿼드바이크, 카약, 보트, 광산 수레, 수중 프로펠러)을 구현했고, TR3 동작(웅크리기·기어가기·전력질주·몽키 스윙)과 독·늪·급류도 지원. 런던 이후 레벨은 아직 끝까지 플레이해 보지 않음 |

사용자 기준 상세 변경 내역과 알려진 소소한 차이는 [docs/CHANGES.ko.md](docs/CHANGES.ko.md)를, 물리·AI·트리거·셰이더·조명·최적화 등 세부 기술 명세는 [docs/DEVELOPMENT.ko.md](docs/DEVELOPMENT.ko.md#12-최종-확정된-게임플레이-및-엔진-명세-업스트림-3b268ca-대비)를 참고하세요.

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
| ![급류의 카약](docs/screenshots/tr3-madubu-rapids-kayak.jpg) 급류를 타는 카약 (TR3 Madubu Gorge) | ![고정 포탑](docs/screenshots/tr3-crash-site-gun.jpg) 고정 포탑의 로켓 발사 (TR3 Crash Site) |
| ![마두부 계곡의 폭포](docs/screenshots/tr3-madubu-waterfall.jpg) 떨어지는 물줄기와 물보라 (TR3 Madubu Gorge) | ![몽키 스윙](docs/screenshots/tr3-crash-site-monkey-swing.jpg) 천장을 잡고 이동하는 라라 (TR3 Crash Site) |
| ![루드의 문](docs/screenshots/tr3-luds-gate-stains.jpg) 고해상도 텍스처와 표면 얼룩 (TR3 Lud's Gate) | ![사원 유적](docs/screenshots/tr3-temple-ruins-stains.jpg) 고해상도 텍스처와 표면 얼룩 (TR3 Temple Ruins) |

---

## Tomb Raider III 개발 진행 현황

Tomb Raider III는 `v2.0beta`부터 릴리즈에 들어 있습니다. 아직 베타로, 모든 레벨이 들어 있지만 전부 끝까지 플레이해 본 것은 아닙니다.

| 기능 | 구현 상태 |
|---|---|
| **급류** (*Madubu Gorge*) | 물살이 원작 세기로 카약을 실어 나르고, 라라가 빠지면 휘말려 익사함. 물 품질 높음에서는 급류와 폭포를 물결·거품·물안개·물보라가 있는 하나로 이어진 물살로 그림 |
| **폭포와 물보라** | 물줄기가 원작 속도로 흐르고 물안개와 소리가 남. 물 품질 높음에서는 폭포가 웅덩이에 닿는 곳에 물보라가 피어오르고 물결이 퍼져 나감 |
| **표면 얼룩** | 업스케일한 고해상도 텍스처가 너무 매끈해 보이지 않게 얼룩, 흘러내린 자국, 고운 입자를 노이즈로 입힘. 필터링 높음에서 나오며 옵션에서 강도를 정함. TR1·TR2에도 적용됨 |
| **날씨, 하늘, 조명** | 비와 눈, 야외 레벨의 구름과 해, 도는 비상등과 깜박이는 전등 |
| **카약** | 노 젓기, 방향 잡기, 움직이는 카약 돌리기, 좌우로 내리기. 선체가 벽에서 멈추고 벽을 따라 돌아감. 함정과 높은 낙하에 체력이 줄고, 카약에서 저장한 게임은 탄 채로 이어짐 |
| **고정 포탑** (*Crash Site*) | 열쇠 두 개로 여는 문 안쪽의 스위치를 당기면 나타남. 맨손으로 액션 키를 눌러 타고, 방향키로 조준, 액션 키로 로켓 발사, 구르기 키로 내림. 출구의 벽 두 개는 이 로켓으로만 부서짐 |
| **그 밖의 탈것** | 쿼드바이크, 보트, 광산 수레, 수중 프로펠러 |
| **레벨** | 20개 레벨과 라라의 저택의 적, 보스, 함정, 퍼즐 |
| **동작과 위험 요소** | 웅크리기, 기어가기, 전력질주, 몽키 스윙(천장을 잡고 이동, 전용 카메라 거리), 독, 늪, 차가운 물, 전기 바닥 |
| **남은 일** | 런던 이후 레벨은 아직 처음부터 끝까지 플레이해 보지 않음 |

자세한 내용은 [docs/CHANGES.ko.md](docs/CHANGES.ko.md)의 Tomb Raider III 절을 참고하세요.

---

## 실행

1. [Releases](https://github.com/johnhsb/OpenLara/releases)에서 플랫폼에 맞는 묶음(예: `OpenLara-johnhsb-v2.0beta2-windows-x64.zip`)을 받아 풀고, 실행 파일을 PC판 게임 폴더(`data/`(TR2·TR3) 또는 `DATA/`(TR1), `audio/` 또는 `music/`, `fmv/`가 있는 곳)에 둡니다.
2. 실행합니다. 필요 시 레벨과 시작 조건을 지정할 수 있습니다.

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

### 실행 옵션

| 옵션 | 뜻 |
|---|---|
| 첫 인자 (Linux는 `-l`, 디버그 빌드는 둘 다) | 바로 시작할 레벨 파일 |
| `--pos=room,x,y,z,angle` | 라라의 시작 위치와 각도(도) (Windows; macOS·Linux 디버그) |
| `--give=item[,item...]` | 시작 시 인벤토리에 아이템 지급 (Windows; macOS·Linux 디버그). `ALL`(해당 레벨의 열쇠·퍼즐·퀘스트 아이템 전부), `이름:N`(N개/탄 수까지 보충), 아이템 이름(`KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, `SHOTGUN`, `M16`, `GRENADE`, `MEDIKIT_BIG`, `FLARES` 등) 또는 타입 번호 지원 |
| `--activate=index[,index...]` | 레벨 시작 1초 뒤 작동시킬 엔티티 인덱스 (`--pos`와 같은 빌드) |
| `--load` (Linux는 `-s`) | 로고·인트로를 건너뛰고 가장 최근 세이브를 바로 불러옴 |
| `-d dir`, `-f` (Linux) | 데이터 폴더 지정, 전체 화면 |

`--give`는 메뉴에서 세이브를 불러온 뒤에도 적용됩니다(예: 바르캉 수도원 세라프 `OpenLara.exe --give=PUZZLE_4`, 혹은 `--give=ALL,M16`).

게임 중 **F11**을 누르면 현재 레벨·방·좌표·각도·체력·인벤토리와 그래픽 설정, 프레임 부분별 GPU 시간이 표시되고, 같은 조건으로 재시작하는 실행 줄이 `<saveDir>/positions.txt`에 기록됩니다.

```
DATA/EMPRTOMB.TR2 --pos=74,73610,32256,57115,90 --give=SHOTGUN:302,UZIS:1500,MEDIKIT_SMALL:15,KEY_ITEM_2:1,FLARES:33
```

### 저장 위치

세이브, 설정, `positions.txt`, `F12` 스크린샷은 게임별 폴더에 저장됩니다.

* **Windows**: `%APPDATA%\OpenLara\tr1`, `tr2`, `tr3`
* **Linux**: `~/.openlara/tr1`, `tr2`, `tr3`
* **macOS**: `~/Library/Application Support/OpenLara/tr1`, `tr2`, `tr3`

### Linux

릴리즈 묶음(x64·ARM64)은 glibc 2.34 이상(Ubuntu 22.04, Debian 12, Raspberry Pi OS 12, Fedora 35 이후)과 SDL2, EGL·GLES, ALSA, udev가 필요합니다. 동봉된 `install-deps.sh`로 빠진 라이브러리를 확인·설치할 수 있습니다.

```bash
./install-deps.sh           # 확인 후 설치 명령을 보여 주고 물어본 뒤 설치
./install-deps.sh --check   # 확인만 (0: 모두 있음, 1: 빠진 라이브러리 있음, 2: 미지원 시스템)
./install-deps.sh --yes     # 묻지 않고 설치
```

더 오래된 glibc 또는 musl(Alpine) 환경에서는 `src/platform/sdl2/build.sh`로 직접 빌드합니다.

### 웹 버전

* **바로 실행**: <https://johnhsb.github.io/OpenLara/> 에서 **Open Game Folder**로 PC판 TR1·TR2·TR3 폴더(또는 이들이 든 폴더)를 고르면 브라우저 IndexedDB에만 저장되어 서버 업로드 없이 실행됩니다(**Forget Game Data**로 삭제).
* **로컬 서버 실행**: `OpenLara-johnhsb-<태그>-web.zip`을 풀고 Python 3로 실행합니다.

```bash
python3 serve.py --tr1 <Tomb Raider 1 폴더> --tr2 <Tomb Raider 2 폴더> --tr3 <Tomb Raider 3 폴더>
```

이후 `http://127.0.0.1:8000/`을 브라우저로 엽니다. 한 게임만 지정해도 됩니다. 웹 버전에는 텍스처 팩과 동영상이 지원되지 않습니다. Tomb Raider III는 `v2.0beta2`부터 웹 묶음에 들어 있습니다.

### 텍스처 팩

데이터 폴더의 `texture/`에 `<LEVEL>_<tile>.png` 또는 `.jpg`를 두면 타일을 대체합니다(`texture/LARA_HEAD.png`는 라라 얼굴 텍스처 교체). Linux(x86-64, ARM64)와 WSL에서는 명령 하나로 모든 레벨의 원본 타일을 추출하고 Real-ESRGAN으로 업스케일해 팩을 만듭니다.

```bash
python3 src/tools/texture_pack.py <게임 폴더>               # 텍스처 팩 생성 (4배, JPEG)
python3 src/tools/texture_pack.py <게임 폴더> --scale 2     # 2배, 텍스처 메모리 4분의 1
python3 src/tools/texture_pack.py <게임 폴더> --originals   # 원본 타일만 texture/original/에 저장
python3 src/tools/texture_pack.py --check                  # 확인만 (0: 모두 있음, 1: 빠진 것 있음, 2: 미지원 시스템)
```

빠진 것(OpenLara 빌드와 라이브러리, `ffmpeg`, Vulkan, Real-ESRGAN)을 보여 주고 한 번 물어본 뒤 설치·빌드·다운로드합니다(`--yes`는 묻지 않음). 중단한 뒤 다시 실행하면 이어서 합니다. 이전 팩의 타일은 새 타일로 바뀌고 `texture/`의 다른 그림은 그대로 둡니다.

| 시스템 | Real-ESRGAN |
|---|---|
| **WSL (x86-64)** | `realesrgan-ncnn-vulkan.exe`, Windows의 GPU 사용 |
| **Linux x86-64** | `realesrgan-ncnn-vulkan`, GPU 사용 |
| **Linux ARM64** | 같은 모델을 Python `ncnn` 패키지로 실행(다른 시스템에서는 `--upscaler ncnn`). GPU가 있으면 GPU, 없으면 CPU 사용(`--cpu`는 GPU를 쓰지 않음). 소형 보드에서는 게임 하나에 여러 시간이 걸릴 수 있어 PC에서 만들어 `texture/`를 복사하는 편이 빠름 |

---

## 빌드

| 플랫폼 | 빌드 스크립트 |
|---|---|
| **Windows x64** | `src\platform\win\build_msvc.bat` (Visual Studio MSVC) |
| **Linux / WSL** | `src/platform/sdl2/build.sh` (SDL2, GLES 3 및 GLES 2 런타임 폴백; 디버그 빌드 `OpenLara_debug`는 `build_debug.sh`) |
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
