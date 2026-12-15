# 개발 지원 문서

[English](DEVELOPMENT.md) | **한국어 (Korean)**

OpenLara 포크(TR1·TR2는 `main`, TR3는 `tr3` 진행 중)를 고치고 확인할 때 필요한 정보입니다: 빌드와 배포, 실행 옵션, 테스트 위치, 테스트 하네스, 크래시 분석, 그동안의 시행착오. 무엇이 바뀌었는지는 [CHANGES.ko.md](CHANGES.ko.md)에 있습니다.

| 장 | 내용 |
|---|---|
| 1 | 작업 원칙 |
| 2 | 빌드와 배포 |
| 3 | 실행 옵션과 환경 변수 |
| 4 | 테스트 위치 |
| 5 | 테스트 하네스 |
| 6 | 크래시 분석 |
| 7 | 웹 빌드 확인 |
| 8 | 시행착오 사례와 유의사항 |
| 9 | 디버깅·테스트 절차 |
| 10 | 객체 하나를 끝낼 때의 확인 목록 |
| 11 | 플레이로 확인하지 못한 항목 |
| 부록 | 블록 단위 스테이징 스크립트 |

---

## 1. 작업 원칙

- **브랜치**: `main`은 TR1·TR2 버그 수정용이고 릴리즈는 여기서 냅니다. TR3 전용 신규 기능은 `tr3` 브랜치에서 구현합니다.
  TR3 작업 중 찾은 공용 버그는 `main`에 먼저 커밋한 뒤 `tr3`로 병합합니다. 병합은 `main` → `tr3` 한 방향입니다.
- **원작 동작이 기준**입니다. TR3는 [tomb3](https://github.com/Trxyebeep/tomb3), TR1·TR2는 [TRX](https://github.com/LostArtefacts/TRX)(GPLv3)를 동작을 확인하는 참고로만 보고 코드를 옮기지 않습니다. 커밋 메시지에 "as in the original"과 원작 함수명(`Object_Collision`, `ItemPushLara`, `GetHeight`, `CobraControl` 등)을 남겨 근거를 기록합니다.
- **TR1과 TR2 규칙이 다르면 버전으로 분기**합니다 (`level->version & TR::VER_TR1`). TR1 원작과 다른 동작을 TR1에 퍼뜨리지 않습니다 (예: 매복 숨김은 TR2+만).
- **공통 코드는 공통 헤더, 게임 전용은 전용 헤더**: `enemy.h`/`objects.h`는 공용, `enemy_tr1.h`/`objects_tr1.h`, `enemy_tr2.h`/`objects_tr2.h`, `enemy_tr3.h`/`objects_tr3.h`는 각 게임 전용.
- **커밋은 논리 단위로 나눕니다.** 한 커밋은 한 가지 동작 변화와 그 원인을 설명합니다. 메시지는 영어입니다.
- **원인을 확인한 뒤 고칩니다.** 로그나 수치로 원인을 확정하고, 같은 조건에서 켠/끈 결과를 비교합니다(9장).

---

## 2. 빌드와 배포

소스는 WSL에 두고, 플레이와 확인은 Windows 실행 파일로 합니다.

| 대상 | 방법 | 결과물 |
|---|---|---|
| Windows x64 | 소스 트리를 Windows 쪽 임시 폴더(예: `%TEMP%\olbuild`)에 복사한 뒤 `src\platform\win\build_msvc.bat` (Visual Studio Community 18, 없으면 `vswhere`가 찾은 최신 버전) | `OpenLara.exe`, `OpenLara.pdb` |
| Linux / WSL | `src/platform/sdl2/build.sh` (SDL2, GLES 3 및 GLES 2 폴백) | `src/platform/sdl2/OpenLara` |
| 웹 | `src/platform/web/build.sh [TR1 폴더] [TR2 폴더]` (Emscripten) | `src/platform/web/out/` |
| macOS | `src/platform/osx/build.sh` (`-d`는 디버그, `-u` / `--universal`은 인텔 겸용) | `OpenLara.app` |

Windows 빌드를 WSL에서 돌리는 순서:

```bash
rm -rf "$WINTMP/olbuild/src" && tar cf - src | tar xf - -C "$WINTMP/olbuild"     # WINTMP=/mnt/c/Users/<사용자>/AppData/Local/Temp
cd "$WINTMP" && /mnt/c/Windows/System32/cmd.exe /c '%TEMP%\olbuild\src\platform\win\build_msvc.bat'
```

- `cmd.exe`는 전체 경로로 부릅니다(WSL의 PATH에 없을 수 있음).
- 배치 파일은 `/Zi /DEBUG`로 빌드해 PDB를 만들고, 로컬 인증서(`"OpenLara Local Build"`)가 있으면 서명합니다.
- **배포**: `OpenLara.exe`와 `OpenLara.pdb`, Linux 바이너리를 게임 폴더에 복사하고 `md5sum`으로 확인합니다. `main` 빌드는 TR1·TR2 폴더에, `tr3` 빌드는 TR3 폴더에 넣습니다. PDB가 실행 파일과 같은 빌드여야 크래시 로그에 함수 이름과 줄 번호가 나옵니다.
- 게임이 실행 중이면 복사가 `Permission denied`로 실패합니다. 게임을 닫고 다시 복사합니다.

### 릴리즈

- 릴리즈는 `main`에서 냅니다. `README.md`, `README.ko.md`, `docs/CHANGES.md`, `docs/CHANGES.ko.md`의 커밋 수를 갱신하고, 기본적으로 영문으로 작성한 릴리즈 노트(별도 한글 설명 불필요)와 함께 `gh release create <태그> --target main`으로 릴리즈를 만들면 태그가 올라갑니다. 묶음은 모두 워크플로가 만듭니다. 로컬 빌드는 개발과 확인용입니다.
- `main`에 push하면 `.github/workflows/pages.yml`이 웹 버전을 데이터 없이 빌드해 GitHub Pages(<https://johnhsb.github.io/OpenLara/>)에 올립니다. 수동 실행은 `gh workflow run pages.yml --ref main`.
- `v*` 태그가 올라가면 `.github/workflows/release.yml`이 아래 5종을 빌드해 같은 릴리즈에 추가합니다. 묶음 이름은 업스트림 OpenLara 릴리즈와 구분되도록 `OpenLara-johnhsb-<태그>-…`입니다.
  - **Windows x64** (`windows-2025` 러너, `build_msvc.bat`, 서명 없음, PDB는 `…-windows-x64-pdb.zip`으로 따로)
  - **Linux x64·ARM64** (`ubuntu-22.04` / `ubuntu-22.04-arm`, `OpenLara`, `src/platform/sdl2/install-deps.sh`, `LICENSE` 포함, 작업 중 `install-deps.sh --check` 실행)
  - **웹** (`ubuntu-24.04`, Emscripten 7.0.1, `OpenLara-johnhsb-<태그>-web.zip` 안에 `index.html`, `OpenLara.js`, `OpenLara.wasm`, `serve.py`, `src/platform/web/README.txt`, `LICENSE`)
  - **macOS Universal** (`macos-15`, `build.sh --universal`, ad-hoc 서명)
  - 이미 있는 릴리즈에 다시 올릴 때는 `gh workflow run release.yml -f tag=<태그>`, 태그 없이 돌리면 빌드만 합니다.
- **Linux x64를 로컬(WSL)에서 빌드하지 않는 이유**: 빌드한 시스템의 glibc 버전이 실행 조건이 됩니다. v1.0.5까지의 x64 묶음은 WSL(Ubuntu 24.04)에서 빌드해 glibc 2.38을 요구했고 Ubuntu 22.04·Debian 12에서 실행되지 않았습니다. 22.04 러너에서 빌드하면 glibc 2.34까지만 요구합니다.
- `install-deps.sh`는 실행 파일 옆에 있으면 `ldd`로 빠진 라이브러리와 glibc 버전 부족을 찾고, 없으면 `ldconfig -p`로 찾습니다. `apt`는 패키지 이름(Ubuntu 24.04·Debian 13은 `libasound2t64`), `dnf`·`zypper`는 라이브러리 이름(`libSDL2-2.0.so.0()(64bit)`), `pacman`은 패키지 이름으로 설치합니다. 컨테이너(`ubuntu:22.04`·`24.04`, `debian:13`, `fedora:41`, `archlinux`, `opensuse/tumbleweed`)에서 확인했습니다. 최소 이미지에는 `awk`가 없을 수 있어 쓰지 않습니다.
- SDL이 실행 중에 `dlopen`으로 여는 그래픽 부품(`libgbm`, `libdrm`, Mesa EGL `libEGL_mesa`, GPU 드라이버 `*_dri.so`·`libgallium*`)은 `ldd`에 보이지 않아 `install-deps.sh`가 따로 찾습니다. 데스크톱이 없으면(라즈베리파이 콘솔, DietPi) SDL은 KMS/DRM으로 그리므로 `/dev/dri/card*`(파이는 `dtoverlay=vc4-kms-v3d`)와 그 접근 권한(`video`·`render`·`input` 그룹)도 알려 줍니다. 패키지로 고칠 수 없어 `--check`의 결과에는 넣지 않습니다.
- 정적 링크로는 그래픽 문제가 풀리지 않습니다: GPU 드라이버는 시스템의 것을 써야 하고 SDL은 어차피 그것을 실행 중에 엽니다.
- 러너 이름은 GitHub가 주기적으로 없앱니다(`macos-14`가 없어져 작업이 시작도 못 하고 취소된 적이 있음). 작업이 단계 없이 취소되면 러너 이름부터 확인합니다.

---

## 3. 실행 옵션과 환경 변수

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

| 옵션 | 뜻 |
|---|---|
| 첫 인자 (Linux는 `-l`) | 시작할 레벨 파일 |
| `--pos=room,x,y,z,angle` | 라라의 시작 위치, 각도는 도 (Windows, macOS 디버그) |
| `--give=item[,item...]` | 시작할 때 인벤토리에 넣을 아이템 (Windows, macOS 디버그). `KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, 무기 `SHOTGUN` `MAGNUMS` `UZIS` `AUTOPISTOLS` `HARPOON` `M16` `GRENADE`(탄창 하나와 함께), `MEDIKIT_SMALL` `MEDIKIT_BIG` `FLARES`, 탄약 `*_AMMO`, `LEADBAR` 또는 타입 번호(TR2는 1000을 더한 값, 예: `1140`). 같은 이름을 반복하면 그 수만큼 들어감(모두 31개까지). `이름:N`은 인벤토리 단위(무기는 탄 수, 탄약은 탄창 수, 조명탄은 개수)로 `N`이 될 때까지 채움(이미 `N` 이상이면 그대로, `F11`이 이 형식으로 씀). 모르는 이름은 로그에 `! --give: unknown item`. `ALL`은 그 레벨의 열쇠 1..4·퍼즐 1..4·퀘스트 1..2(TR1은 납 막대도)를 각각 "레벨에 놓인 수"와 "받는 곳의 수(열쇠·퍼즐 구멍, 징·기폭 장치는 열쇠 2, 마이다스의 손은 납 막대)" 중 큰 만큼, 가진 수를 빼고 줌(`Lara::giveLevelItems`). 받는 곳으로 세므로 다른 레벨에서 가져오거나 스크립트가 주는 아이템(수도원의 세라프, 저택 열쇠)도 들어감 |
| `--activate=index[,index...]` | 레벨 시작 1초 뒤 작동시킬 엔티티 번호 |
| `--load` (Linux는 `-s`도) | 로고와 인트로 영상을 건너뛰고, 타이틀 메뉴가 열리면 메뉴에서 고른 것처럼 마지막 세이브를 바로 불러옴(현재 위치 → 가장 나중 레벨 → 마지막에 쓴 슬롯 순, 없으면 메뉴 유지). 레벨 파일을 함께 주면 쓰이지 않음 |
| `-d dir`, `-f` (Linux) | 데이터 폴더, 전체 화면 |
| `--high-dpi` (Windows) | 고해상도 DPI 인식 |

| 환경 변수 | 뜻 |
|---|---|
| `OL_NORMAL_MAP=0` | 노멀 맵 끔 |
| `OL_BUMP=<강도>` | 설정 대신 쓸 노멀 맵 강도 |
| `OL_FOG=<시작>,<범위>` | 원경 안개(블록 단위), `OL_FOG=0`은 끔 |
| `OL_FOG_COLOR=<r>,<g>,<b>` | 안개 색 (`0..1`) |
| `OL_TEXTURE_PACK_MIX=0..1` | 텍스처 팩에서 업스케일 디테일이 원본 위에 보이는 정도 |
| `OL_DUMP_TEXTURES=1` | 레벨의 원본 타일을 `texture/original/`에 저장하고 종료 |
| `GALLIUM_DRIVER=llvmpipe` | (WSL, Mesa) 소프트웨어 렌더링 — **자동 테스트는 반드시 이것으로 돌립니다(5장)** |

- **`--give`와 세이브**: 아이템은 라라가 처음 업데이트될 때 들어갑니다(`Lara::update`, [lara.h](../src/lara.h)). 타이틀 레벨에는 라라가 없으므로, 레벨 없이 실행해 메뉴에서 세이브(체크포인트 포함)를 불러오면 세이브가 인벤토리를 복원한 뒤 아이템이 들어옵니다. 사용자의 세이브에 퀘스트 아이템이 빠져 진행이 막혔을 때는 세이브 파일을 고치지 말고 이 방법을 먼저 안내합니다(예: 바르캉 수도원의 세라프 `OpenLara.exe --give=PUZZLE_4`).
- Linux(SDL2) 빌드에는 `--pos`, `--give`, `--activate`가 없습니다(`--load`/`-s`는 있음). 자동 테스트는 임시 환경 변수 훅으로 시작 위치를 줍니다(5장).
- **사용자의 세이브 위치에서 재현**: 세이브를 스크래치 폴더에 복사하고 `HOME`을 그 폴더로 바꿔 `--load`로 실행합니다. 메뉴 조작이나 `LOADCP` 훅 없이 세이브 위치에서 바로 시작합니다.
- 세이브와 설정, 스크린샷: Windows `%APPDATA%\OpenLara\tr1`, `tr2`; Linux `~/.openlara/tr1`, `tr2`; macOS `~/Library/Application Support/OpenLara/tr1`, `tr2`.
- 키: `F` FPS 표시, `F12` 스크린샷(세이브 폴더에 `screenshot_NNNN.jpg`, 저장한 경로는 로그에 남음).
- **`F11` 위치·아이템 표시**(토글, 모든 빌드): 레벨 파일, 방·좌표·각도·체력, 인벤토리(권총 제외)를 화면 왼쪽 위에 매 프레임 표시합니다(`Level::stateInfo`, `UI::renderHelp`). 켤 때마다 그 자리에서 시작하는 실행 줄(`<레벨> --pos=… --give=이름:N,…`)을 로그(`info: …`)와 세이브 폴더의 `positions.txt`에 덧붙입니다(영상·컷신 중 무시). 문·적·플립맵 같은 레벨 상태와 매달림·수영 같은 자세는 담지 않으므로, 그것까지 필요하면 세이브와 `--load`를 씁니다. 글꼴에 밑줄이 없어 화면에서는 `KEY ITEM 2`처럼 공백으로 보입니다.
- SDL2(Linux) 빌드에는 `_OS_LINUX`가 정의되지 않아 `H` 도움말이 나오지 않지만, `F11` 표시는 그 조건 밖에 두었습니다.
- 화면의 FPS 줄은 로그에도 남습니다: `FPS: 120 DIP: 20 TRI: 4384 RT: 2` (드로 콜, 삼각형, 렌더 타깃 전환 수).

---

## 4. 테스트 위치

`--pos`와 함께 쓰는, 바닥을 확인해 둔 위치입니다. 새 위치는 9장의 "테스트 위치 함정"을 보고 고릅니다.

| 대상 | 명령행 |
|---|---|
| 빨간 스노모빌 옆 (액션 키로 탑승) | `skidoo.tr2 --pos=12,71168,1024,41000,0` |
| 무장 스노모빌 용병 (우지와 탄약) | `skidoo.tr2 --pos=112,23040,3072,17920,135 --activate=88 --give=87,91,91,91` |
| 석상 창병 둘 (앞의 초록 구역은 산성 웅덩이) | `floating.tr2 --pos=86,31744,-1280,75264,0 --activate=70,71` |
| 석상 검병의 비행 (기둥 위) | `floating.tr2 --pos=1,78336,-5888,52736,270 --activate=2` |
| 석상 검병 (다른 위치) | `floating.tr2 --pos=1,73216,-2816,50688,90 --activate=2` |
| 부유섬 허공 낙하 | `floating.tr2 --pos=1,76288,-3000,57856,180` |
| 바르톨리와 드래곤 | `xian.tr2 --pos=18,47616,-7168,39424,90 --activate=43,45 --give=1140,1147,1147,1147` |
| 얼음 궁전 새 괴물 (탈리온 옆, 탈리온을 주우면 창이 깨지고 깨어남, 죽으면 레벨 끝) | `icecave.tr2 --pos=127,58880,9984,30208,270 --give=M16,M16,M16,GRENADE,GRENADE,MEDIKIT_BIG,MEDIKIT_BIG` |
| 얼음 궁전 큰 그릇 | `icecave.tr2 --pos=28,34304,5888,48640,270 --activate=34` |
| 난파선 갑판의 경사 구덩이 (미끄러져 턱 위로 빠져나옴) | `deck.tr2 --pos=84,30619,1905,29595,90` |
| 부유섬 원반 발사기 60 (방 73의 1회성 트리거 칸, 발사기 60·82를 켬) | `floating.tr2 --pos=73,38400,-2560,64000,0` (세이브에서는 `--load --activate=60`) |
| 베니스 (README 예시) | `venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2` |
| TR3 사원 유적 (시바, 함정) | `data/TEMPLE.TR2` (macOS/Windows CLI는 `--level=` 없이 `.tr2` 경로를 위치 인자로 전달) |
| TR3 갠지스 강 (쿼드바이크·독수리) | `data/QUADCHAS.TR2` |

- 해상 플랫폼(`rig.tr2`)의 점프 후 잡기 확인 위치: 방 22의 `(28772, -5376, 73393)`에서 서쪽을 보고 선 자리. 방 23의 턱(`y = -6912`)까지 한 칸짜리 해치를 건너뛰며, 점프 정점에서 손이 턱보다 `5`만큼만 높아 점프 수치가 조금만 달라도 실패합니다.
- 저택 엔딩은 숨어 있는 적도 남은 적으로 세므로 레벨을 끝까지 진행해야 합니다. 하네스에서는 적을 모두 죽이는 임시 훅으로 확인했습니다.
- 시안 사원과 저택은 레벨 전에 영상(`JEEP`, `END`)을 재생합니다. 테스트 폴더에서 `fmv`를 빼면 바로 시작합니다.

---

## 5. 테스트 하네스

사람이 조작하지 않고 같은 상황을 되풀이해 수치를 재는 방법입니다. 스크래치 폴더는 세션마다 지워지므로 필요할 때 다시 만듭니다.

### 구성

- `src`를 스크래치 폴더에 복사하고, 임시 훅은 그 복사본에만 넣어 Linux 바이너리로 빌드합니다. 저장소의 코드에는 훅을 남기지 않습니다.
- 게임 데이터(`audio`, `data`, `music`)는 링크로 연결하고 `fmv`는 뺍니다.
- `HOME`을 스크래치 폴더로 바꿔 실제 세이브와 설정을 건드리지 않습니다.
- **WSL에서는 `GALLIUM_DRIVER=llvmpipe`를 명시**합니다. 지정하지 않으면 `d3d12`(GPU) 경로가 선택될 수 있고, 그 경로의 자동 테스트가 Windows 화면 전체를 멈춘 적이 있습니다. GPU에서의 동작은 Windows 실행 파일로 직접 확인합니다.

```bash
S=<스크래치 폴더>
mkdir -p $S/run $S/home && cd $S/run
for d in audio data music; do ln -sf <TR2 게임 폴더>/$d $d; done     # fmv는 일부러 뺌
HOME=$S/home GALLIUM_DRIVER=llvmpipe timeout 30 stdbuf -oL $S/t/platform/sdl2/OpenLara -l data/rig.tr2 > $S/run.log 2>&1
```

### 자주 쓰는 임시 훅 (모두 환경 변수로 켜고, 끝나면 지움)

| 훅 | 넣는 곳 | 하는 일 |
|---|---|---|
| 고정 시간 간격 | 플랫폼 `main`의 프레임 시간 계산 | 프레임 시간을 1/30, 1/60, 1/120, 1/144초로 고정해 프레임률별 결과를 비교 |
| 시작 위치 | `Lara` 초기화 | Linux 빌드에는 `--pos`가 없어 환경 변수로 방·좌표·각도를 줌 |
| 입력 주입 | `Lara`의 `networkInput` | 시간대별 입력 (`"1.5-2:128,4-8:8"`, 값은 `Character::Key` 비트) |
| 상태 출력 | `Lara::update()` 머리 | 위치·속도·상태·애니메이션 프레임을 매 틱 출력 |
| 최신 세이브 로드 | `level.h`의 `if (loadSlot > -1 && nextLevel == TR::LVL_MAX) {` 앞 | `loadSlot = saveSlots.length - 1` |
| 엔티티·애니메이션 덤프 | `level.h`의 `initEntities()`에서 `initCarriedItems();` 뒤 | 출력 후 `exit(0)`. TR2 타입은 1000 오프셋을 반영해 이름을 붙임 |
| 바닥 덤프 | 레벨 로드 뒤 | 방의 칸별 바닥 높이, 아래 방으로 통하는 칸은 `v방번호` |
| 영상 건너뛰기 | 영상 재생 시작 | 레벨 전 영상에서 멈추지 않게 함 |
| 화면 저장 | `Game::render()` 뒤 | `glReadPixels`로 지정 시각의 프레임 저장 |

- 강제 입력은 `Input::state`를 직접 읽는 코드(스위치, 퍼즐 판정)에는 닿지 않습니다. 인벤토리도 조작할 수 없습니다.
- 프레임률에 따라 달라지는 문제(점프 높이, 잡기)는 30/60/120/144 Hz 네 가지로 모두 확인합니다.
- Linux 빌드는 OpenGL ES 3(셰이더는 WebGL2와 같은 `#version 300 es`)로 돕니다. WebGL1(`#version 100`)에서 셰이더가 도는지는 `build.sh`에 `-D_GAPI_GLES2`를 주어 따로 빌드해 화면을 찍어 확인합니다(용암 셰이더를 이렇게 확인함).
- GLES 3이 없는 GPU(라즈베리파이 3 이하의 VideoCore IV, `vc4`)에서는 GLES 2로 돕니다. KMS/DRM의 SDL은 창을 만들 때 요청한 GLES 버전의 EGL 설정을 찾으므로 창 생성부터 실패합니다(`"Can't window GBM/EGL surfaces on window creation."`). 그래서 창 생성과 컨텍스트 생성 둘 다 GLES 2로 다시 시도하고(`2fdbbbd`), 렌더러는 `SDL_GL_CONTEXT_MAJOR_VERSION`을 읽어 3D 텍스처(하늘 구름)를 끕니다. 초기화가 실패하면 SDL 오류를 찍고 종료합니다.

### 레벨·세이브 파일을 직접 읽기

위치를 고르거나 원인을 좁힐 때는 게임을 돌리지 않고 레벨 파일을 읽는 편이 빠릅니다.

- TR2 레벨: 버전(4) → 팔레트(768 + 1024) → 텍스처 타일 수 `n`과 타일(`n × 65536`, `n × 131072`) → 4바이트 → 방 수.
- 방: `x, z, yBottom, yTop`(각 int32), 데이터 워드 수와 데이터, 포털(32바이트), `zSectors, xSectors`와 섹터(8바이트, 인덱스는 `x * zSectors + z`), 조명(24바이트), 정적 메시(20바이트), 대체 방, 플래그.
- 방 뒤: 바닥 데이터, 메시, 애니메이션(32), 상태 변화(6), 디스패치(8), 명령(2), 메시 트리(4), 프레임(2), 모델(18), 정적 메시(32), 오브젝트 텍스처(20), 스프라이트(16, 8), 카메라(16), 사운드 소스(16), 박스(8), 오버랩(2), 존(`박스 × 20`), 애니메이션 텍스처, 엔티티(24바이트: 타입, 방, x, y, z, 각도, 밝기 2개, 플래그).
- 엔티티 타입은 코드에서 `TR2_TYPES_START`(1000)를 더한 값입니다.
- 스크립트 이름을 `types.py`처럼 표준 모듈과 같은 이름으로 지으면 `import re`부터 실패합니다.

---

## 6. 크래시 분석

Windows 빌드는 크래시가 나면 실행 파일 옆에 두 파일을 남깁니다.

| 파일 | 내용 |
|---|---|
| `OpenLara.log` | 실행 로그 끝에 `*** CRASH: exception 0x… at …`, 읽거나 쓰려던 주소, 호출 스택(함수 이름과 소스 줄 번호) |
| `OpenLara.dmp` | 미니덤프(`MiniDumpNormal`): 모듈 목록, 스레드, 각 스레드의 스택. 힙은 없음 |

### 순서

1. **게임을 다시 실행하기 전에** 두 파일을 다른 곳에 복사합니다. 다시 실행하면 로그가 덮어써집니다.
2. 로그의 호출 스택 맨 위를 봅니다. OpenLara 함수가 있으면 그 줄에서 시작합니다.
3. 스택에 OpenLara 함수가 없고 `Drv…`, `D3D11…` 같은 이름만 있으면 드라이버 스레드에서 난 것입니다. 덤프의 모듈 목록으로 각 주소가 어느 DLL인지 확인합니다.
4. 주소를 직접 풀 때는 `llvm-symbolizer --obj=OpenLara.exe --relative-address 0x<오프셋>`(오프셋 = 주소 − 실행 파일의 로드 주소, 같은 빌드의 PDB가 옆에 있어야 함).

### 덤프에서 모듈과 예외 스레드 읽기

```python
import struct
d = open('OpenLara.dmp', 'rb').read()
sig, ver, n, rva = struct.unpack_from('<IIII', d, 0)
name = lambda r: d[r + 4 : r + 4 + struct.unpack_from('<I', d, r)[0]].decode('utf-16le')
for i in range(n):
    t, sz, r = struct.unpack_from('<III', d, rva + i * 12)
    if t == 4:                                   # 모듈 목록: 108바이트씩
        for j in range(struct.unpack_from('<I', d, r)[0]):
            base, size, chk, ts, nr = struct.unpack_from('<QIIII', d, r + 4 + j * 108)
            print('%016x %08x %s' % (base, size, name(nr)))
    if t == 6:                                   # 예외: 스레드, 코드, 주소
        tid, pad, code, flags, rec, addr = struct.unpack_from('<IIIIQQ', d, r)
        print('exception thread %d code %x at %x' % (tid, code, addr))
    if t == 3:                                   # 스레드 목록: 48바이트씩 (id, …, 스택 시작·크기·위치, 컨텍스트)
        pass
```

- 덤프에는 힙이 없어 **라라의 위치 같은 게임 상태는 복원할 수 없습니다.** 위치가 필요하면 상태 출력 훅이나 크래시 직전의 스크린샷을 씁니다.
- 메인 스레드는 스택에 `WndProc`, `Game::frameBegin` 같은 실행 파일 주소가 가장 많은 스레드입니다.

### 사례

| 증상 | 원인 | 구분하는 법 |
|---|---|---|
| 스노모빌을 몰다가 GPU 드라이버 안에서 크래시 | `Core::setBasis`가 포인터만 보관하는데 함수 스택의 임시 배열을 넘김. 게임 코드의 버그 | 크래시 스레드가 메인 스레드이고 스택에 OpenLara의 그리기 함수가 있음 |
| 티베트 산기슭 플레이 중 크래시 (2026-11-15) | NVIDIA OpenGL 드라이버의 화면 출력 스레드 → `dxgi` → `d3d11` → 내장 AMD 드라이버(`amdxx64.dll`)에서 주소 `FFFFFFFFFFFFFFFF` 읽기. 하이브리드 그래픽 노트북의 출력 경로 | 크래시 스레드가 드라이버가 만든 스레드이고 스택에 OpenLara 함수가 없음. 직전 로그는 정상 FPS |

두 번째 경우는 NVIDIA 제어판에서 `OpenLara.exe`의 "Vulkan/OpenGL 표시 방법"을 "네이티브 선호"로 바꿔 그 경로를 피하게 했습니다.

---

## 7. 웹 빌드 확인

```bash
source ~/emsdk/emsdk_env.sh
src/platform/web/build.sh <TR1 게임 폴더> <TR2 게임 폴더>
cd src/platform/web/out && python3 -m http.server 8765 --bind 127.0.0.1
```

- 주소: `http://127.0.0.1:8765/`, 레벨 지정은 `?level=level/2/WALL.TR2`처럼 줍니다. 빌드 스크립트가 데이터 파일을 대문자 이름으로 `out/level/N`, `out/audio/N`에 링크합니다.
- 웹은 파일을 비동기로 내려받아 메모리 파일 시스템에 넣습니다. **동기 `Stream`으로 여는 파일은 미리 내려받지 않으면 없는 것으로 처리됩니다.** 첫 레벨은 내려받은 뒤에 `Game::init`을 부르도록 했고, 텍스처 팩과 라라 얼굴 텍스처는 이 이유로 웹에서 적용되지 않습니다.
- **게임 폴더 열기**: 페이지의 Open Game Folder는 고른 폴더의 파일을 `build.sh`의 링크와 같은 이름(`level/N/대문자이름`, `audio/N/MAIN.SFX`, `audio/N/*.ogg`, `music/TrackNN.ogg` → `audio/N/track_NN.ogg`)으로 IndexedDB `openlara-data`에 넣고 페이지를 다시 엽니다. 없는 파일을 열 때(`osDownload`) 이 저장소를 먼저 보고(`olReadLocal` → `local_file_read`), 없으면 캐시(`db`)와 서버를 봅니다. TR1이 없고 TR2만 있으면 TR2 타이틀로 시작합니다(판별은 `DATA` 폴더의 `.TR2`/`.PHD` 파일).
- 화면 확인은 헤드리스 Chromium(`--headless=new --use-angle=swiftshader`)을 CDP로 몰아 스크린샷을 찍었습니다(`--screenshot` 옵션은 로딩이 끝나기 전에 찍힘).
- 확인한 것: TR1 타이틀, TR1 첫 레벨, TR2 만리장성 화면. 확인하지 못한 것: 키 입력, 소리와 음악, 세이브, 레벨 전환.

| 겪은 오류 | 원인과 처리 |
|---|---|
| `mkdir` 미선언 | `level.h`에 `<sys/stat.h>` 추가 |
| `querySelector '0'` 오류 | 현재 Emscripten은 이벤트 대상에 선택자 문자열을 받음: `"#canvas"`, `EMSCRIPTEN_EVENT_TARGET_WINDOW` |
| 게임패드 assertion | 읽기 전에 `emscripten_sample_gamepad_data()` |
| 엉뚱한 이름의 파일 요청, 범위 밖 읽기 | 메모리 파일 시스템에 없는 첫 레벨을 동기로 열려 함 → 내려받은 뒤 시작 |
| 파일 쓰기 실패 | 시작할 때 `level`, `audio`, `texture`, `video` 폴더를 만듦 |

---

## 8. 시행착오 사례와 유의사항

### 8.1 수치·범위·좌표

| 사례 | 원인 | 유의사항 | 커밋 |
|---|---|---|---|
| 적의 확률 행동이 거의 일어나지 않음, 부상당한 적이 영영 도망 | macOS의 `rand()` 범위는 `0x7FFFFFFF`인데 원작 확률은 `0x8000` 기준 | 원작 확률은 반드시 `randControl()` (`0..0x7FFF`) 사용 | `b7b2435`, `3508abb` |
| 대각선 물살 속 세이브 로드 시 멈춤 | `normalizeAngle`이 `2π`를 그대로 남겨 사분면이 4가 됨 → 충돌이 범위 밖을 읽어 라라가 거대 좌표로 튐 | 각도에서 인덱스를 뽑을 때는 항상 `% 4` 등 범위 고정 | `c8f25b0` |
| 조명 있는 방에서 플레어 켜면 크래시 | 플레어 불꽃 모델은 애니메이션이 없음 (인덱스 `0xFFFF`) | 모델의 애니메이션·메시 인덱스 `0xFFFF`/음수 처리 확인 | `1c81e0e` |
| 총구 섬광 위치 어긋남 | 오프셋을 총 메시 공간 기준으로 줬는데 섬광은 자체 회전 공간에 배치 | 오프셋이 어느 공간(메시, 관절, 월드) 기준인지 원작과 맞춤 | `faf7225` |
| 검은 스노모빌이 적으로 취급됨 (라라가 통과하고 못 탐) | `isEnemy()`의 TR2 범위(상어~수도승 2)에 차량 타입 `1051`이 끼어 있음 | 타입 번호 범위 판정은 범위 안의 다른 타입을 덤프해 확인 | `852d115` |
| 지진 객체 이름 충돌 | TR1용 `Earthquake`가 이미 있음 | 새 TR2 객체는 기존 클래스 이름을 먼저 검색하고, 겹치면 `…TR2`로 구분 (`EarthquakeTR2`) | `c164510` |
| 점프가 천장에 닿으면 바로 떨어져 짧게 감(오페라 하우스 낮은 통로) | 천장·벽에 닿으면 낙하 속도를 `30`으로 둠. 원작은 `1` | 원작대로 `1` (`Lara_Col_DeflectEdgeJump`) | `2533296` |
| 백 점프로 선반에 오르지 못하고 아래 입구 벽에 부딪힘 | 공중의 라라 방을 발 높이로 정해, 선반 아래 낮은 입구 칸을 벽으로 봄. 원작은 모든 상태에서 몸 가운데 높이로 방을 정함 | 땅과 공중 모두 몸 가운데 높이(`-LARA_HEIGHT/2`)의 방으로 충돌 판정 | `003cd6f` |
| 음악 번호 | `playTrack`은 게임의 트랙 번호를 받아 `remapTrack`으로 파일 번호(`TrackNN.ogg`)로 바꾸는데, TRX 카탈로그(`catalog_music.csv`)의 번호는 파일 번호 | TRX 번호는 TR2 매핑 표에서 거꾸로 찾아 게임 번호로 넘김(목욕 23 → 26, 징 57 → 61). 파일 길이로 대조해 확인 | `8e2b0d0` |
| 비밀 발견 음악이 다른 곡 | `TRACK_TR2_SECRET`에 파일 번호(`43`)를 넣음 | 원본 스크립트 헤더의 `SecretSoundID`(`47`)를 그대로 씀 | `54d75d5` |
| 만리장성 바위가 구르지 않음 | `d4350e4`가 바닥에 놓인 공을 구르기 상태로 바꾸는 코드를 TR1에만 남김 | 원작처럼 바닥에서 작동되면 대기 → 구르기. 동작을 바꾸는 커밋은 같은 객체를 쓰는 다른 레벨에서도 확인 | `b4dea8c` |
| 원작 수치 이식 | 원작은 프레임당(30fps) 값 | `* 30.0f * Core::deltaTime`으로 환산, 각속도는 `DEG2RAD * n * 30` | 전반 |
| y축 | TR 좌표는 y가 아래로 증가, 바닥·천장 값도 같은 방향 | "위로"는 y 감소. 바닥보다 위 = `pos.y < floor` | 전반 |

### 8.2 문·섹터·충돌

| 사례 | 원인 | 유의사항 | 커밋 |
|---|---|---|---|
| 닫힌 문 너머로 적 몸통이 삐져나옴 | 문은 섹터의 박스를 `NO_BOX`로 바꾸지만 박스 자체가 `blockable`이 아니면 열린 채로 남음 | 문 차단은 **박스가 아니라 섹터**(`boxIndex == NO_BOX`, `floor == NO_FLOOR`)로 판정 | `c9e8c75` |
| 닫힌 문 너머 적이 조준됨 | 시야 판정이 `512` 짧게 멈춰도 "보임"으로 처리 | 시야는 정확히 (`trace` 1스텝 `32` 이내) | `a3acfc4` |
| 문 너머 적이 라라를 밀고 때림 | 구체 충돌은 벽을 모름 | 몸통 원점끼리 선이 벽에 막히면 접촉 없음 (`walledFrom`) | `c5a82f6` |
| 함정이 엉뚱한 거리에서 라라를 죽임 (만리장성 사다리 위 회전칼날) | 메시 구체가 실제보다 큼 | 함정은 라라 원점이 **함정 범위+반경 안일 때만** 구체 판정 (`Object_Collision`) | `cb98246`, `27f1982` |
| 밀어내기로 라라가 무대 아래에서 무대 위로 이동 | 한 번의 밀어내기가 섹터 경계를 넘음 | 벽·계단·낮은 천장으로 밀리면 되돌림 (`ItemPushLara`) | `da25ca3` |
| 계단 쪽으로 밀릴 때 끼임 | 이동 충돌을 라라가 보는 방향으로 검사 | 충돌은 **실제 이동 방향**으로 검사 | `b28bfb2` |
| 트랩도어 위에 서면 그 칸 안에만 갇힘 | 발 위치로 방을 잡아 아래 방에 들어감 | 서 있을 때 방은 몸 가운데 기준 | `cf4df9b` |
| 다리·트랩도어를 지나 사다리로 추락 | 사다리 검사가 방 지오메트리만 봄 | 바닥 판정에는 다리·트랩도어 같은 객체 바닥 포함 (`GetHeight`) | `0b5c7c8` |
| 사다리 옆으로 내려서지 못함 | 등반 플래그를 도착 칸에서 읽음 | 원작처럼 **출발 칸** 플래그 | `30cd184` |
| 물 밖 턱으로 못 올라감 | 앞 지점이 물 방 밖일 수 있음 | 앞 지점의 방을 따로 구해 바닥 판정 | `00ad6f0` |
| 다른 물 방이 보일 때 FBO 경고 매 프레임 | 공기 아래가 없는 잠긴 방의 수면 아이템이 음수 크기 텍스처 생성 | 수면이 없는 방(`-32512`)을 항상 고려 | `6aeb5f2` |
| 곰치가 물어도 피해가 거의 없음 | 원점이 벽 속 구멍에 있어 `walledFrom`이 늘 막힘으로 판정, 밀림으로 머리 접촉이 없음 | 구멍 속 적은 `walledFrom`을 꺼 두고(가상 함수), 라라 충돌이 남긴 접촉 비트(`touchBits`)도 함께 판정 | `6f91662` |
| 징을 치면 라라가 징 뒤로 밀려남 | 특수 애니메이션을 시작한 그 프레임에 라라 충돌이 돔 | 특수 애니메이션 중에는 라라 충돌·이동을 건너뜀 | `9ea9aed` |
| 몸체만 다른 모델로 바꿔야 함 (운전자=검은 스노모빌, 검은 스노모빌=빨간 것의 애니메이션) | 엔티티 `modelIndex`를 바꾸면 `resetModels`가 되돌림 | 가상 함수 `getModel()`을 재정의하고 레이어 0(`initMeshOverrides`)으로 그림 | `7eea17e`, `413c120` |
| 드래곤이 나타나자마자 미끄러지듯 빠르게 움직임 | 같은 자리의 뒤쪽 몸(적)과 적끼리 밀어내기가 매 프레임 서로 밀어냄 | 다른 몸이 따라 움직이는 부속 몸은 활성 목록에 넣지 않음(`activate()`가 `false`) | `81ed883` |
| 운명의 구체에 밀린 라라가 벽 칸 안에 들어감 | 원작처럼 구체 가장자리로 위치를 바로 옮김 | 옮길 자리가 벽이거나 높으면 옮기지 않고 속도만 줌 | `81ed883` |
| 단검을 뽑을 수 없음 | 앞쪽 몸이 먼저 라라를 `900` 거리로 밀어내 뒤쪽 몸의 구체와 닿지 않음 | 쓰러진 드래곤은 두 몸 어느 쪽이든 경계 상자(라라 반경 확장) 안이면 단검 조건 검사 | `81ed883` |
| 다트가 날아가다 중간에 사라짐(TR1), 부유섬 원반이 스파크만 남기고 날지 않음 | 다트는 처음 생긴 방을 계속 자기 방으로 보고 그 방 밖이나 천장 위면 지웠음(원반은 발사기 방 77 천장 위에서 생성) | 날아가는 객체는 움직일 때마다 `level->getSector(roomIndex, pos)`로 포털을 따라 방을 갱신하고 바닥·벽에 닿을 때만 부서짐 (`Dart Control`) | `dd81120` |
| 적이 박스 양끝으로 순간 이동 (*Atlantean Stronghold* 방 23) | `clipByBox`가 막힌 쪽이 있으면 적을 **박스** 끝(`+반지름`)으로 옮김 | 지금 **칸의 경계** 기준으로 반지름 안일 때만 반지름까지 밀어냄. 모서리는 향한 방향으로 정함 | `dd81120` |
| 적끼리 겹치면 한 프레임에 300~400씩 튐 | `collideEnemies`가 겹친 만큼 수평으로 밀어냄 | TR1·TR2는 움직이는 적이 같은 방의 움직이는 적과 3D 반지름 안으로 겹치면 그 프레임 이동 취소(`overlapsEnemy`). TR3는 기존 밀어내기 유지 | `d43cc67` |
| 징 채를 골라도 아무 일 없음 | 인벤토리를 열 때 `checkInteraction`이 라라를 미리 징 원점으로 옮겨 선택 후 범위 밖이 됨 | 실제로 행동을 시작할 때만 옮기고 나머지 경로는 위치를 되돌림 | `9ea9aed` |

### 8.3 상태·애니메이션·트리거

| 사례 | 원인 | 유의사항 | 커밋 |
|---|---|---|---|
| TR3 집라인: 손잡이가 먼저 내려가고 라라는 허공에 몇 초 매달렸다가 출발 | TR2 번호(잡기 215, 놓기 217)를 그대로 써서, TR3에서는 215가 타는 동작(상태 70)이라 잡기 없이 매달린 채 손잡이의 잡기(65프레임)가 끝나길 기다림. 217은 웅크리기 | TR3 집라인 묶음은 TR2보다 하나 앞(잡기 214·타기 215·놓기 216, `animZiplineGrab`·`animZiplineFall`). 다른 TR2 번호를 TR3에 쓸 때도 그 레벨의 애니메이션 상태를 확인 | `c96a3be` |
| TR3 얇은 턱(앞 천장이 낮은 턱) 잡기: 몽키바 매달림 자세로 굳어 움직이지 못할 수 있음 | TR2 흔들기 번호 150을 그대로 써서, TR3에서는 150이 몽키바 매달림 상태(75)로 끝나는 느린 흔들기(155프레임)인데 75 상태를 처리하는 코드가 없었음. TR3에는 TR2의 빠른 흔들기가 없음(TRX 목록의 330은 TRX가 넣은 것) | TR3 원작(`Lara_TestHangSwingIn`): 한 칸(256) 앞 발 높이에서 바닥이 발보다 아래, 천장이 400 넘게 위, 그리고 `y - 천장 - 819 > -72`일 때만 150, 아니면 보통 잡기 96. 75 상태는 몽키바가 없으면 턱 매달림처럼 처리(`isHangState`). 150에서는 정해진 프레임에만 올라가기, 234에서는 좌우 이동도 됨. 애니메이션 번호를 TR3에 쓸 때는 `catalog_lara_anims.csv`(TRX)와 레벨 데이터로 확인 | `dbea476` |
| TR3 낮은 틈(기어가기 공간) 턱: 매달려서 앞을 눌러도 올라가지 못함, 기어가다 뒤로 내려가 매달리지도 못함 | 상태 87(매달림→웅크림)·88(기어가기→매달림)은 정의만 있고 그리로 넘어가는 코드가 없었음 | TRX `col/climb.c`·`col/crouch.c`: 87은 매달림에서 앞 또는 웅크리기, 턱이 발 위 650~850, 앞·좌우의 틈이 키−256(506) 이상, 정적 메시 없음. 앞은 일어설 높이면 보통 올라가기가 먼저. 88은 기어가기 대기에서 뒤+액션, 뒤 바닥이 768 넘게 낮고 천장·정적 메시가 막지 않을 때: 축에 맞추고 턱 끝에서 225. 302(끝 프레임)는 한 프레임 반복이라 코드가 턱을 잡음(없으면 떨어짐). 87·88 동안은 애니메이션 명령이 옮기므로 `STAND_HANG`(올라가기처럼). 87이 끝난 첫 프레임은 아직 매달림 스탠드라 `keepDucked`를 그때도 계산해야 낮은 틈에서 일어서지 않음 | `5c8ed2b` |
| TR3 웅크리거나 기어가다 멈춘 자세에서 아이템을 줍지 못함 | `checkInteraction`이 서기·물 위·밀기 준비 자세만 통과시킴. 또 아이템을 가져가는 프레임이 40으로 고정이라 40프레임(0~39)짜리 웅크려 줍기(291)에서는 가져가지 못했을 것 | TRX `objects/general/pickup.c`: 같은 상자(±256, z −256..100)로 판단. 원작은 기어가기 대기에서 액션이면 먼저 웅크리고(상태 71) 웅크려 줍기(291), 가져가는 프레임은 20(기어가며 줍기 292도 20). 판단 코드 앞의 조건만 보고 "된다"고 하지 말고 실제로 주워 봄(하네스: 아이템 앞에 놓고 입력 주입) | `ecc0ab1` |
| TR3 몽키 스윙(천장 매달려 이동) | `controller.h`에서 `FloorData::MONKEY`가 무시되고 있었고, `STATE_MONKEY_HANG`(75)이 얇은 턱 스윙인과 공용이며, `getStateAir`가 앞 벽이 없을 때 조기 반환함 | `FloorData::MONKEY`를 `FloorInfo::monkey`로 파싱(`sBelow`·`sAbove` 모두); 얇은 턱 매달림(`isHangState`: `!onMonkey`)과 천장 몽키 스윙(`inMonkey()`) 분리; `c.side != Collision::FRONT`여도 `testMonkeyGrab()` 실행; 높이는 234번 0프레임 `box.min().y` 기반 `ceiling + getMonkeyHangOffset()`에 맞춤; 낙하 시 `canSetState(STATE_FALL)` 확인 후 `ANIM_FALL_HANG` 폴백 | `6cf4e41` |
| 가면 깡패가 죽은 뒤 절반은 서 있음 | 두 번째 사망 애니메이션이 별도 상태(`13`)라 계속 재시작 | 사망·특수 애니메이션의 상태 번호를 모두 확인 | `b56cf26` |
| 두 번째 TR2 공이 굴러가지 않음 | 정지 포즈가 이미 굴림 상태 | 상태가 아니라 애니메이션 속도로 이동 | `d4350e4` |
| 쥐가 대기 상태를 잃음 | 예약 상태를 도달 전에 덮어씀 | `nextState`는 도달할 때까지 유지 | `5db6f85` |
| 오페라 무대 판자 높이 | TR1은 원점 위 `512`, TR2는 첫 프레임에서 꼭대기 | 재사용 클래스는 TR2 차이를 따로 반영 (`floorOrigin`) | `4918b74` |
| 회로판을 꽂아도 톱이 계속 돎 | 원작은 one-shot 트리거가 객체를 소진 | `flags.once`(소진) 확인, 소진된 객체는 다시 켜지지 않음 | `18c3c89` |
| 멈춘 프로펠러에 막힘 | 원작은 정지 후 충돌 없음 | 정지 상태에서 `isCollider()` 끄기 | `2f942f4` |
| 스위치 뒤 총잡이가 미리 보임 | TR2+는 트리거 전 적이 숨어 있음 | TR2+만 숨김, 기존 세이브도 로드 시 숨김 | `18d5da1` |
| 죽은 적이 플립 후 공중에 뜸 | 사망 애니메이션 끝의 `ANIM_CMD_KILL`로 비활성화되어 업데이트 안 됨 | 죽은 객체를 움직여야 하면 레벨 쪽에서 별도 처리 (`updateBodies`) | `272f246` |
| 죽은 잠수부가 하늘로 사라짐 | 잠긴 방은 수면이 없어 `-32512`까지 떠오름 | 수면이 없으면 천장까지 (물고기와 동일) | `e943147`, `37a7b64` |
| 스노모빌을 몰다가 GPU 드라이버 안에서 크래시 | `Core::setBasis`가 포인터만 보관하는데 함수 스택의 임시 배열을 넘김 | 추가 모델을 그릴 관절 배열은 객체 멤버로 둠 | `7eea17e`, `413c120` |
| 석상 전사가 처음부터 숨어 있음 | TR2 적은 트리거 전까지 숨김 | 트리거 전에도 보여야 하는 적(석상, 바르톨리)은 생성 뒤 `flags.invisible`을 직접 끔 | `9e99a8a`, `81ed883` |
| 석상이 살아나는 모습 | 원작은 메시 비트마다 석상 모델 메시로 바꿔 그림 | 메시 레이어 1에 석상 모델을 두고 살아난 비트만 레이어 0으로 노출. 부서질 때는 폭발 불꽃 없이 조각냄 | `9e99a8a` |
| 샤워 장면의 프레임 처리(옷·음악·산탄총)가 안 됨 | `animation.isFrameActive()`는 `updateAnimation()`이 `framePrev`를 갱신한 뒤 항상 거짓 | 갱신 전 인덱스·프레임을 저장해 넘어감을 비교 | `53aa7b0` |
| 저택 엔딩 객체가 동작하지 않을 것처럼 보임 | 마지막 레벨의 엔딩 객체(100·101)와 보스에는 트리거가 없음 | 트리거 덤프(`TRIGS` 훅)로 확인하고, 없으면 생성자에서 `activate()` | `53aa7b0` |
| 작은 거미가 불꽃을 내며 터짐 | 원작은 `Item_Shatter`로 조용히 조각나 사라짐 | `explode(…, 0)`에 `explodeFx() = false`, 거미 소리 `349` | `90b5a52` |
| 저택 시작 애니메이션의 카메라가 엉뚱한 곳 | 원작은 시작 애니메이션을 레벨 시네마틱 0프레임부터 라라 기준으로 재생 | 시작 시 `doCutscene`, 특수 애니메이션이 끝나면 시네마틱 종료 | `60a4dda` |
| 바르톨리 타이머가 128에서 멈춤 | 변신 애니메이션 끝의 `KILL` 명령이 컨트롤러를 비활성화 | 애니메이션보다 오래 도는 연출은 `deactivate`를 재정의해 막음 | `81ed883` |
| 검병이 비행 상태로 제자리에 멈춤 | 비행 중 `stand`가 공중으로 남아 지상 `think()`가 안 불림 | 나틀라처럼 이동 처리 뒤 항상 `STAND_GROUND`로 되돌림 | `9e99a8a` |
| 부유섬에서 걸을 때 풍경이 깜박임 | 보이는 방 목록에 같은 방이 중복 쌓여 255개 한도에서 잘림 | 방은 한 번만 넣고 다시 도달하면 포털 영역만 넓힘 | `143ecb6` |
| TR2 효과 번호 | TR2 효과 5~10은 TR1과 의미가 다름 | 효과·사운드 번호는 버전별 표로 확인 | `7d271ca` |
| 막대 깡패 2가 뛰어내리다 사라짐 | 모델에 애니메이션이 27개뿐이라 27~30번이 다음 모델의 KILL을 가리킴 | 모델별 애니메이션 표를 먼저 덤프해 비교; 없는 동작은 막대 깡패 1에서 빌려 씀 | `110b721` |
| 스프링보드 재무장 및 착지 방향 | OpenLara `Animation`에는 지속되는 목표 상태가 없음 | 매 프레임 `setState` 재요청; 착지 뒤 발사(앞으로 키 시 `ANIM_LANDING_RUN` 속도, 키 없으면 제자리 반복+낙하 피해), `STATE_OFF` 복귀(29프레임) 시 재무장 | `cfcc96e`, `e3bfa5d` |
| `HEAVY` 트리거 카메라가 안 보임 | ① 라라가 매 프레임 `FOLLOW`로 되돌림 ② 앞선 시선 명령이 버려짐 ③ 고정 카메라를 `STATIC`에만 적용 | 트리거 명령을 모두 처리한 뒤 시선 적용, `MODE_HEAVY`도 고정 카메라로 처리 | `bd1ded9` |

### 8.4 AI

| 사례 | 원인 | 유의사항 | 커밋 |
|---|---|---|---|
| 점프·등반·비행하는 적이 공격 모드에 안 들어감 | 라라의 박스를 지상 zone으로만 비교 | 적마다 **자기 zone 표**에서 라라 박스를 찾음 | `50c98ad` |
| 좁은 통로 모서리에서 왕복 | 박스 사이 경유점을 겹침 영역의 무작위 점으로 잡음 | 다음 박스에 가장 가까운 점, 진입 즉시 다음으로 | `a63df64` |
| 경로 찾을 때의 라라 위치로 감 | 경로 경유점이 지연됨 | TR2는 같은 박스면 매 프레임 라라를 향함 | `179ebab` |
| 라라가 적 입 앞에 못 섬, 공격이 안 닿음 | 적 밀림 박스를 라라 반경만큼 키움 | TR2 적은 적 범위로만 밀고, 밀리기 전 접촉 비트를 공격 판정에 사용 | `8f4bad0` |
| 원작보다 공격적인 까마귀 | 임의로 넣은 리드 조준·연속 공격 | 원작에 없는 "개선"은 넣지 않음, 원작 수치 그대로 | `d1d8d93`, `c06d967`, `354be36` |
| 예티가 라라 주변만 맴돌고 공격이 거의 안 맞음 | 공격 중 회전을 0으로 둠(원작은 달리기 `6°/프레임` 유지) | 원작의 `maximum_turn`처럼 상태가 설정한 회전값을 다음 상태까지 유지 | `a957804` |
| 드래곤 단검 장면이 두 번 나오고 뼈가 두 벌 생김 | 단검을 뽑은 뒤(`phase < 0`)에도 애니메이션을 진행해 일어나는 중 뽑으면 선 자세로 돌아감 | 원작처럼 가라앉는 동안 `Creature_Animate` 전에 return | `716456d` |
| 수정 전후 비교 결과가 뒤바뀜 | 고정 시드 난수라 다른 적의 행동이 바뀌면 난수 소비 순서가 바뀜 | 대조 실험은 방해하는 적을 치우고 같은 조건에서 여러 번 반복 | (문 테스트) |

### 8.5 저장·로드

| 사례 | 유의사항 | 커밋 |
|---|---|---|
| 보트·집라인·스노모빌 탑승 중 세이브 | 탑승은 저장하지 않고 로드하면 내림 | `ef7d117`, `ddc0ed9`, `7eea17e` |
| 실행 중에 생기는 객체 (넘겨받은 무장 스노모빌) | 동적 엔티티도 `getSaveData`가 참이면 저장·재생성됨. 넘겨준 쪽(운전자)은 `flags.unused` 비트로 중복 생성 방지 | `413c120` |
| 플립 상태 | 로드 시 `flipMap()`을 다시 호출함 → 플립에 걸린 처리도 로드 때 실행됨을 이용 | `272f246` |
| TR1·TR2 세이브 충돌 | 게임별 폴더(`tr1/`, `tr2/`)에 저장 | `711fd13` |
| 세이브로 상태 분석 | 레벨 원래 엔티티의 `SaveEntity`는 x·y·z·회전·방·flags를 레벨 파일 값과 **XOR**해 저장(`getSaveData`). 동적 생성 엔티티(다트 등)는 그대로 저장 | - |
| 불러온 뒤 적이 라라에게 오지 않음 | `targetBox`는 저장되지만 `path`는 저장되지 않음 → 경로가 없고 목표 박스가 있으면 다시 찾음 | `dd81120` |
| 새 상태 추가 | 세이브 구조(`SaveEntity`, `SaveState`)를 바꾸면 기존 세이브 호환을 먼저 검토 | - |

### 8.6 데이터·플랫폼

| 사례 | 유의사항 | 커밋 |
|---|---|---|
| TR2 타입 번호 | `TR2_TYPES_START`(1000) 오프셋으로 다시 매핑됨 → 덤프는 숫자 타입으로 하고 오프셋 반영 | - |
| Linux 파일명 대소문자 | 데이터는 대소문자 무시 파일시스템 출신 → 경로 구성요소 단위로 탐색(`osFixPathCase`) | `7790916` |
| 오디오 장치 없음 | 믹서가 안 돌아 채널이 쌓임 → `Sound::noOutput`이면 즉시 버림 | `221a18c` |
| 보트 바닥에 물 비침 | OpenLara는 원작에 없는 수면을 그림 → 선체를 깊이 버퍼에 먼저 기록 | `dacec0e` |
| 시안 사원·저택이 명령행에서 로딩 화면에 멈춤 | 레벨 시작 전 FMV(`JEEP`, `END`) 재생 중. 테스트 폴더에서 `fmv` 링크를 빼면 바로 시작 | - |
| 효과음 번호 | TR2 효과음 번호는 TRX `catalog_samples.csv`와 같음. 표에 없는 소리(예: `SFX_ICICLE`)는 넣지 않음 | `009b2a9` |
| 원작 수신부의 열쇠 | 징과 기폭 장치는 둘 다 열쇠 2(`KEY_ITEM_2`)를 받음 (TRX `object_links.json5`) | `9ea9aed` |
| 섬에서 떨어지면 공중에서 죽음 | 원작은 스크립트의 `NoFloor`(부유섬 `9728`): 그 높이 아래 바닥을 무시하고 넘으면 사망·카메라 멈춤 | `bfff7ce` |
| 하늘 방의 바닥 값 | 부유섬 방 1 같은 하늘 방의 바닥(`-2560`)은 땅이 아니라 아래 방 포털(`roomBelow`) | - |
| 바로 앞의 아이템을 줍지 못함(얼음 궁전 탈리온, 징 망치) | `QUEST_ITEM_1/2`가 `isPickup()`에 누락됨 → 전 레벨 엔티티를 원작 줍기 번호(135~152, 174~177, 190~196, 205~206)와 대조 | `70d2155` |
| 반복 효과음이 멈추지 않음(얼음 궁전 큰 그릇 등 10곳) | 반복 샘플(TR1 mode 2, TR2 mode 3)은 `LOOP \| UNIQUE`로 `&pos` 기준 채널을 만듦 → 소리를 더 틀지 않을 때(상태 변화·비활성화·소멸자) `Sound::stop(id, &pos)`로 자기 채널만 정지 (사라지는 화염 줄기는 `LOOP` 비트 제거) | `a589a54` |
| 매 프레임 트는 소리의 할당 | `Level::playSound`가 샘플 `Stream`을 먼저 만들던 문제 → `Sound::playAgain()`으로 재생 중인 채널을 먼저 찾고 없을 때만 생성(정지 대기 채널 제외) | `a589a54` |
| 얼음 아래 얇은 공기층 | 얼음 궁전 방 29 위의 방 18은 높이 256짜리 공기 방이라 떠올라 숨 쉴 수 있음(원작 규칙과 동일) | - |
| TR3 비·눈(날씨 효과) | 원작처럼 바람 플래그 방의 바닥~천장 사이에만, 물·실내에서 소멸(TRX `fx/weather.c`). 낙하 속도는 원작 그대로 틱당 `vel.y × 8`(16~23). 동적 스프라이트 배치는 6144 인덱스가 차면 그리므로 셰이더·텍스처 설정을 쿼드 추가 전에(`setupDynSprites`). 아틀라스의 `whiteFX`는 작은 쿼드에서 밉맵 번짐 → `Core::whiteTex`·자체 텍스처 사용. 스프라이트 셰이더는 알파 0.5 이하를 버리므로 부드러운 텍스처는 rgb로 밝기를 주고 알파 255. 빗줄기는 꼭짓점 색 그라데이션(위 투명→아래 연청)이어야 흰 선으로 안 보임. 스폰은 라라 주위 원 전체에 고르게(시야 쐐기로 하면 돌 때 양·속도가 달라 보임). 소프트웨어·휴대 GAPI와 float/half 텍스처 없는 GPU는 강제로 끔. 비용 약 0.07 ms/프레임 | `03ff51c` |
| TR3 `LARA_SKIN` vs `LARA` 애니메이션 모델(`animModel`) | TR3/TR4에서 `Lara` 생성자가 스킨 메시 렌더링을 위해 `level->entities[entity].modelIndex`를 `LARA_SKIN`(타입 `2315`, 기준 인덱스 `561/571`, 더미 애니뿐)으로 덮어쓰는 반면 `animation.model`은 `LARA`(`base = 0`)를 유지함. 차량 하차·`reset()`·`setSaveData()`·`updateExtra()`·`updateOverrides()`에서 `animation.setModel(getModel())`을 부르면 `LARA_SKIN`으로 바뀌어 `561 + 11 >= 571` 배열 초과(`frameA` `SIGSEGV` 크래시) 또는 경계 검사 후 더미 0번 포즈 고정 발생 → `laraSkin` 교체 전 `animModel = animation.model`을 저장해 애니메이션 복원은 항상 `animModel` 사용 | `tr3` |
| TR3 쿼드바이크(`VEHICLE_QUADBIKE`, `LARA_UPV` 슬롯 11) 및 차량 공용 안전성 | TR3 슬롯 11의 탑승/하차 키프레임 루트 X 오프셋 부호가 TR2 스노모빌과 반대(`GET_ON_R=9`/`GET_OFF_R=10` `+385/+367`, `GET_ON_L=23`/`GET_OFF_L=24` `-370/-359`, `QUAD_GET_OFF_DIST=360`). 하차 애니(`fr=4`)가 0번 시트 키프레임으로 루프하므로 `Controller::updateAnimation(true)` 뒤 `frameIndex >= framesCount - fr`에서 하차해 끝 프레임 움찔거림 제거. `checkCollisions()` 탑승 시 `collisionOffset`/`flowVelocity` 초기화 후 같은 프레임 `move()` 건너뛰기, `setSaveData()`에서 `Character::setSaveData()` 전 `animModel` 복원, `checkInteraction()` 차량 차단(차량 상태 `2`/`13`과 도보 `STATE_STOP`/`STATE_TREAD` 번호 충돌 방지), `ANIM_CMD_KILL`의 라라 비활성화 방지 적용. `QUADCHAS.TR2` 원본의 범위 초과 `nextFrame`(`Model 16 anim[5]` → `2@168` vs `110..126`) 대응을 위해 `Animation::setAnim`/`updateInfo`/`getFrame`에 경계 검사 및 클램핑 추가 | `tr3` |
| TR3 시바 방어·함정·몸 불꽃·아이템 이름 | `Character::deflectsShot()`으로 시바의 칼 교차 방어 상태 정면 사격만 튕겨내고 후면 타격 허용, TR3에는 `RICOCHET` 스프라이트가 없어 가산 블렌딩 `RicochetSpark` 입자 사용(`82900a6`). TR3 `FLAME`은 `MISC_SPRITES`를 쓰므로 `renderFlames()`가 프레임을 순환하지 않고 고정 체형 크기로 렌더링(`3c1332e`). 21개 레벨 공식 퍼즐/열쇠/퀘스트 이름은 `TOMBPC.DAT`(XOR `0xA5`)에서 추출하고 `ko_glyphs.py`로 한글 601자 반영(`e7e05a2`). macOS/Windows CLI는 `--level=` 없이 위치 인자(`data/QUADCHAS.TR2`)로 레벨을 지정 | `82900a6`, `e7e05a2`, `3c1332e` |

### 8.7 자막·문자열

- `src/lang.h`는 매크로라 줄 끝에 `\`가 붙고 **마지막 줄에는 없습니다.** 파일이 순수 UTF-8이 아니어서 Python 도구는 `surrogateescape`로 읽습니다.
- `src/lang/ko.h`는 `#if 0` 안의 UTF-8 원문만 고치면 빌드에 반영되지 않습니다. `src/tools/glyphs/ko_glyphs.py`로 글리프 문자열과 `glyph_ko.*`를 다시 만들어야 합니다(`glyph_ko.txt`가 글리프 순서를 유지).
- 새 문자열을 넣을 때 `ko.h`의 인코딩된 표(`#endif` 뒤)에 빠뜨리면 그 뒤 한국어 문자열이 모두 하나씩 밀립니다. `cn.h`·`ja.h`·`gr.h`도 표가 둘이니 둘 다 넣습니다. 이미 있는 글리프만 쓰는 문자열은 `ko_glyphs.py`의 `glyph_code` 공식으로 직접 인코딩해도 같습니다.
- 자막 형식은 `"[ms]대사"`, `@`는 줄바꿈. 싱크 편집은 `src/tools/subtitles/serve.py`(TR2 음성 `--music`, TR3 음성 `--wad`).
- TR3 컷씬 자막은 `STR_TR3_SUB_*` 11개로, `cdaudio.wad` 트랙 62~72 순서(CUT3, 5, 6, 4, 12, 2, 1, 9, 8, 11, 7)입니다. `getSubs`가 트랙 번호로 찾으므로 순서를 바꾸면 안 됩니다. 영어는 `lang.h`의 `STR_TR3_SUBS`, 한국어는 `ko.h`의 `// TR3 subtitles`에 있고, 대사가 없으면 `""`로 자리만 지킵니다(CUT9·CUT12). 영어 대사는 컷신 음성을 Whisper large-v3로 받아 적어 만들었습니다. 단어별 시각으로 문장 끝과 쉼에서 자막을 나누고, 말이 시작되기 0.5초 전에 띄우고 마지막 단어 0.6초 뒤에 지웁니다. 잘못 들은 말과 이름 철자는 손으로 고쳤고, 한 줄 36자 안팎에서 `@`로 나눴습니다(게임은 자막을 자동으로 줄바꿈하지 않음). 컷신 카메라 길이는 11개 모두 음성 트랙 길이와 같습니다.
- 컷씬 레벨(`data/cut3.TR2` 등)을 직접 실행하면 끝날 때 자동 저장되어 체크포인트가 지워질 수 있습니다.

### 8.8 점프, 잡기, 미끄러짐 및 Look 카메라

원작 수치(30fps 기준, 4장의 해상 플랫폼 방 22 기준으로 확인):

| 항목 | 원작 |
|---|---|
| 앞 점프 | 수직 속도 `-100`, 수평 `50`, 최대 `784` 상승 |
| 잡기 자세의 손 높이 | 발 위 `757` |
| 도움닫기 | 3프레임, 지면 속도 약 `100` |
| 중력이 시작되는 때 | 도움닫기 애니메이션 끝의 점프 명령. 그 전에는 발밑에 바닥이 없어도 땅 위 상태 |

| 사례 | 원인 | 유의사항 | 커밋 |
|---|---|---|---|
| 프레임률에 따라 점프 높이가 달라짐 | 프레임 시간 단위로 계산한 결과가 원작의 30fps 틱 결과와 다름 | 어느 프레임률에서도 원작과 같은 높이가 되게 보정하고, 30/60/120/144 Hz로 확인 | `232d2a2` |
| 턱 끝에서 뛴 점프가 28 낮게 시작 | 도움닫기 중 발이 턱을 벗어나면 바로 공중 상태가 되거나 바닥 따라가기가 내려앉힘 | 도움닫기(`isTakeOff`) 동안은 `STAND_GROUND` 유지 및 바닥 따라가기 생략 | `89b5ef9` |
| 내리막 경사에서 뛴 점프가 125~140 낮게 시작(*바르톨리의 은신처* 방 18) | 도약 애니메이션 중 속도가 가파른 내리막 경사를 따라 아래로 꺾임 | 내리막 도약에서도 수평 속도를 유지하고, `STAND_SLIDE`에서 시작한 도약도 점프 명령까지 땅 위 유지 | `aea4753` |
| 턱을 지나쳐 떨어질 때 잡지 못함 | 턱을 찾는 높이 기준 | 턱 모서리 위에서부터 찾고, 손이 지나가는 프레임에만 잡음 | `6ffb589`, `232d2a2` |
| 경사 미끄러짐이 원작보다 느림(*시안의 사원* 볼이 2~3배 빨리 따라잡음) | 애니메이션 속도(`50`)를 경사면 빗변에 적용해 가파른 경사에서 수평 28~40으로 느려짐 | 경사 벡터를 수평 크기로 정규화해 수평 속도가 애니메이션 속도와 같게 유지 | `d6b3beb` |
| 원작(`M_Look`)대로 몸체 기준점 뒤 `1536`에 둔 Look 카메라(`0ebe8e8`)가 둘러보기에 너무 멂 | `M_LOOK_DISTANCE`를 그대로 따라 몸이 화면을 많이 가림 | 머리 뒤 `512`로 되돌리고, `256` 안으로 밀리면 라라의 눈 위치로 전환(`384` 초과 시 복귀) | `b0f5001` |

### 8.9 조명·음영 메커니즘

방·정적 메쉬·엔티티 전반에 걸친 OpenLara 조명 파이프라인 기준입니다([compose.glsl](../src/shaders/compose.glsl), [format.h](../src/format.h), [mesh.h](../src/mesh.h), [controller.h](../src/controller.h), [level.h](../src/level.h)).

- **셰이더 전역 2배 증폭**: `compose.glsl`은 `TYPE_ROOM`과 `TYPE_ENTITY` **모두**에 `vDiffuse.xyz *= 2.0;`을 적용합니다. 따라서 OpenLara의 `0..1` 정규화 조명 공간(`aLight`, `uMaterial.y`, `uAmbient`)에서는 **`0.5`가 중립(텍스처 원색 1.0×)** 이고 **`1.0`은 2.0× 과노출**입니다. TR3의 15비트 RGB555(`0..31`) 값을 실수로 바꿀 때는 `Color16 → Color32`와 동일하게 반드시 **`31.0`** 으로 나눠야 합니다(`16.0`으로 나누면 셰이더 `× 2.0`과 겹쳐 2배 과노출됨).

| 대상 | 셰이더 타입 및 입력 | TR1 / TR2 형식과 변환 | TR3 형식과 변환 |
|---|---|---|---|
| **방 정점** | `TYPE_ROOM` (`aLight` → `vLightMap`) | 반전 13비트 `0..0x1FFF`(`0`=최대 밝기) → `255 - (l >> 5)` | 15비트 RGB555 (`Color16`, `0..31` → `0..255`) |
| **정적 메쉬** (방에 베이크) | `TYPE_ROOM` (`aLight` 사용, `uAmbient` 미사용) | 반전 `0..0x1FFF` + 정점별 내부 음영 가감 `clamp(l + ((4096 - shade) >> 5), 0, 255)` (`shades` 범위 `2048..6137`, 중심 `4096`) | 15비트 RGB555 `m.color` × 정점별 내부 음영 곱셈 `(l * (8192 - shade)) >> 13` (`shades` 전 범위 `0..8191`) |
| **동적 엔티티** (`e.intensity == -1`) | `TYPE_ENTITY` (`aColor`, `uAmbient[6]`, `uLightColor[0..3]`; `aLight` 미사용) | `Controller::updateLights()` → `intensityf(room.ambient)` + `AmbientCache` 큐브(문·블럭·픽업은 균일 `uMaterial.y`) + 점광원 | 동일 (`room.ambient` + `AmbientCache`/균일 앰비언트 + 점광원) |
| **고정 조명 엔티티** (`e.intensity != -1`) | `TYPE_ENTITY` (문·블럭은 균일 `uAmbient = uMaterial.y`) | `intensityf(e.intensity)` (`0..0x1FFF` 반전) | `Controller`에서 15비트 RGB555 `(r+g+b) / (3 * 31)` 계산 후 `mesh.internalLight`일 때 평균 내부 음영 `(8192 - shade) / 8192` 곱셈 |

- **정점별 내부 음영 (`nCount < 0`, `TR::Mesh::internalLight`)**:
  - `initMesh()`가 정점별 내부 음영(`0..8191`, `0`=가장 밝음, `8191`=가장 어두움)을 `v.coord.w`에 저장하고 `mesh.internalLight = (nCount < 0)` 플래그를 기록합니다. `buildMesh()`가 공유 `TR::Mesh`의 `v.normal.w`를 `f.triangle ? 1 : 0`으로 제자리 덮어쓰므로 `v.normal.w == 0`으로 판별하면 안 됩니다. 영벡터 법선은 `RECALC_ZERO_NORMALS`에서 면 법선으로 복원됩니다.
  - **`TYPE_ENTITY`의 `aColor`에 `internalLight`를 직접 곱하지 말 것**: TR3에서 `nCount < 0`인 6개 모델(`TRAP_BOULDER`, `BLOCK_4`, `DOOR_2/3/5/7`)은 고정 조명(`e.intensity != -1`) 83개와 동적 조명(`e.intensity == -1`) 268개가 모델 메쉬를 공유합니다(`MUZZLE_FLASH_MP5` 포함). 동적 인스턴스는 이미 `room.ambient` 기반 밝기를 쓰므로 `buildMesh()`에서 `aColor`를 줄이면 동적 바위·문·블럭과 총구 섬광이 절반으로 어두워집니다. `Controller`의 `e.intensity != -1 && VER_TR3` 분기에서만 평균 내부 음영 계수를 곱하면 다른 객체나 TR1·TR2에 전혀 영향을 주지 않습니다.
- **가산 블렌딩 방 쿼드 (`transp == 2`)**: `Level::renderRoom()`에서 거리 안개를 끄지 않으면(`Core::setFog(FOG_NONE)`) 어두운 가산 쿼드(예: TR3 숨겨진 발판)가 안개 색으로 빛납니다.
- **방별 동적 광원 (`Core::lightPos[3]`)**: `EffectLight`(불기둥·횃불·크리스탈·폭발)는 한 방의 `room.addDynLight()`에만 등록됩니다. 포털 경계에서 빛이 칼같이 끊기지 않도록 `Level::getRoomDynLight()`가 자체 동적 광원이 없는 방에서 포털 인접 방(최대 2홉) 중 반경이 포털에 닿는 가장 강한 광원을 조회해 `compose.glsl`의 거리 감쇠가 방 경계를 넘어 자연스럽게 이어지도록 합니다.
- **플립맵 정적 메쉬 데이터 특성**: TR3 일부 alternate 방은 원본 레벨 파일 자체에서 정적 메쉬 `col1` 값이 플립 전과 다르게 저장되어 있습니다(예: *사원 폐허* R133/R134 `0x1084` vs R155/R156 `0x3def`). 임의로 레벨 색을 덮어쓰지 않고 정점별 내부 음영(`buildMesh`)을 정상 적용해 원작과 같은 상하·음각 명암을 재현합니다.

### 8.10 성능·최적화 메커니즘

`main` 브랜치에 적용되어 `tr3`로 병합된 공통 엔진 성능·프레임 최적화 구조입니다.

| 영역 | 최적화 내용 | 주요 파일 | 유지해야 할 불변식 / 주의사항 |
|---|---|---|---|
| **GL / D3D11 GAPI** | 텍스처(면)별 영구 FBO(`Texture::fbo[6]` + `rtCacheGen`), `glCheckFramebufferStatus` `#ifdef _DEBUG` 가드, 프로그램별 유니폼 값 비교(`cbActiveMem`), `dynMesh` `GL_STREAM_DRAW` 오퍼닝, 비-VAO `setupFVF` 캐싱, D3D11 `cbDirty` + `activeIB`/`activeVB` 캐싱, `D3D11_CREATE_DEVICE_DEBUG` `#ifdef _DEBUG` | [gl.h](../src/gapi/gl.h), [d3d11.h](../src/gapi/d3d11.h), [core.h](../src/core.h), [win/main.cpp](../src/platform/win/main.cpp) | `rtCacheGen`으로 RBO 교체·ID 재사용 안전 감지; GL 유니폼은 프로그램별 영속 상태이므로 `bind()`에서 `cbActiveCount`를 초기화하지 않음; `fvfEnabled`/`fvfVBuffer`/`fvfVPtr` 캐시는 **`Core::active.VAO == 0`일 때만 적용**(`initNextRange()`로 VAO를 초기화할 때는 항상 `setupFVF()`를 전체 실행해야 각 VAO의 정점 속성이 정상 활성화됨) |
| **셰이더 컴파일·ALU** | 패스별 `#define` 분리(타 패스 해시 오염 방지); `BUMP_STRENGTH`를 `TYPE_ROOM` `uMaterial.z` 유니폼으로 전환(슬라이더 즉시 반영); `maxVectors >= 10`에서 `OPT_VLIGHTPROJ`/`OPT_VLIGHTVEC` 활성화; 비그림자 동적 광원 1~3 VS 사전 합산; `OPT_CONTACT` 2,048유닛 바운딩 구·반사 조기 종료; `OPT_CAUSTICS` `n.y >= 0` 조기 종료; `calcSpecular` 가드+제곱; `WATER_RAYS` 루프 내 48회 나눗셈 제거; `WATER_LAVA` `OPT_DERIVATIVES` 미분 노멀(-8 `fbm`) + `open > 0.01` 버블 가드; `SKY_CLOUDS` `sum.a > 0.98` 및 `dir.y > 0.03` 조기 종료 | [gl.h](../src/gapi/gl.h), [compose.glsl](../src/shaders/compose.glsl), [water.glsl](../src/shaders/water.glsl), [sky.glsl](../src/shaders/sky.glsl) | `TYPE_ROOM` `uMaterial.z == 0.0`이면 범프 전체 스킵(반사 패스 활용); `uContacts[0].w < 0.0`이면 Contact AO 전체 스킵 |
| **컬링·렌더 패스** | `AmbientCache::processQueue()` 프레임당 1프로브 시간 분할; `Frustum::isVisible()` p-vertex 검사; `renderEntity()` 프러스텀 컬링 선행(`Controller::canFrustumCull()` 예외 지원); `waterCache->setVisible()` `checkPortal()` 가드(+ 수면 근접 예외); `WaterCache` `drop()` AABB 컬링, `step()` 최대 2서브스텝, `GL_R8`(`FMT_LUMINANCE`) 카우스틱스, 경량 `Core::isReflection` 반사 패스; `hasAnyDynLight` O(1) 조기 종료; `passShadow` 가산/블롭 스킵; `renderFlames()`/`renderLava()` 방·프러스텀 컬링 | [cache.h](../src/cache.h), [frustum.h](../src/frustum.h), [level.h](../src/level.h), [controller.h](../src/controller.h), [objects.h](../src/objects.h), [objects_tr1.h](../src/objects_tr1.h), [objects_tr2.h](../src/objects_tr2.h) | `animation.getBoundingBox()` 바깥에 그리는 커스텀 객체(`Lightning`, `MuzzleFlash`, `FlareFlame` 등)는 `canFrustumCull() { return false; }` 오버라이드 필수 |
| **애니메이션·충돌** | `TR::AnimFrame::nextAngle()` O(N) 순차 디코딩; `rotYXZ()` 반각 쿼터니언 직접 계산 + `Animation::getJoints()` `Basis[16]` 스택(관절당 `mat4::getRot()` 제거); `Controller::updateJoints()` 단조 `frameIndex` 사용; `Enemy::collide()` 구/AABB 선행 검사 후 `walledFrom()` 호출; `Lara::checkCollisions()` 적 거리 필터 복원 | [format.h](../src/format.h), [utils.h](../src/utils.h), [animation.h](../src/animation.h), [controller.h](../src/controller.h), [enemy.h](../src/enemy.h), [lara.h](../src/lara.h) | 오버라이드 관절에서도 `cursorA`/`cursorB`를 함께 전진시켜 스트림 동기화 유지; `lerpAngle()`은 보간 쿼터니언 정규화로 체인 축소 방지 |
| **AI 길찾기** | `ZoneCache::findPath()` 존 체크 선행, `visitedStamp` O(1) 초기화(`memset` 제거), 바이너리 민힙(O(E log V)), 이웃 박스 휴리스틱 버그 수정(`nb = boxes[index]`, `g + h`); `Enemy` 도달 불가 목표 `0.5s` 재탐색 쿨다운(`failBox`/`failTimer`) | [cache.h](../src/cache.h), [enemy.h](../src/enemy.h) | 적이 새 박스로 이동하거나 목표 박스가 바뀌면 쿨다운 즉시 해제 |
| **오디오·메인 루프** | `Delay::process()` `% delay` → 분기 래핑; `Reverberation::setRoomSize()` `lastSize` 캐시(매 프레임 32× `powf` 제거); `PCM::decode()` 블록 루프 + `Escape::decode()` `res <= 0` 청크 가드; `Sound::play()` 디코더 생성을 `OS_LOCK` 외부로 분리; `resultSize`/`bufferSize` 안전 재할당; Win32 단조 QPC + `timeBeginPeriod(1)`/`timeEndPeriod(1)` 쌍 + `JOYCAPS` 캐싱 + `SwitchToThread()`; SDL2 단조 `SDL_GetPerformanceCounter` + 무복사 `sndFill` + `SDL_Delay(0)` | [sound.h](../src/sound.h), [video.h](../src/video.h), [win/main.cpp](../src/platform/win/main.cpp), [sdl2/main.cpp](../src/platform/sdl2/main.cpp) | `Sample` 생성자는 락 밖에서 실행되므로 공유 `Sound::` 믹서 전역 상태를 건드리지 말 것; `PCM::decode()`는 EOF 이전 `count > 0`일 때 최소 1개 입력 샘플(`do..while`)을 디코딩해야 함(`logo.rpl` 735샘플 등 홀수 잔여량에서 `0`을 반환하면 `Video::Escape::decode()`가 `Sound::lock`을 잡은 채 데드락 발생) |
| **레벨 로딩·메모리** | `Atlas::add()` O(1) 오픈 어드레싱 해시, `Atlas::layout()` O(N) 안정 카운팅 정렬 + `Node` 아레나 풀(힙 스래싱 제거); `Atlas::makeNormalMap()` `uint8` 높이 버퍼(피크 RAM -75%) + 병렬 루미넌스 + 경계 분리 3×3 블러; `loadHDTiles()` 병렬 디코딩; `WaterCache::Item::init()` GPU 클리어(최대 16MB CPU 버퍼 제거); `Noise::value()` 2의 거듭제곱 비트마스크; `MeshBuilder` `hasMidasHand` 사전 조회; `LoadBMP` 2배 과할당 및 `delete tileData` 수정 | [texture.h](../src/texture.h), [level.h](../src/level.h), [cache.h](../src/cache.h), [utils.h](../src/utils.h), [mesh.h](../src/mesh.h) | `Atlas::nodePoolCap` (`maxTiles * 4 + 16`)은 고유 타일당 최대 4노드 분할 상한을 보장; `WaterCache::Item::init()`은 `clearColor`를 `(0,0,0,0)`으로 설정 후 `data[0]` 클리어 |

---

## 9. 디버깅·테스트 절차

- **세이브 구조** ([savegame.h](../src/savegame.h)):
  - `savegame.dat`: 현재 위치(체크포인트, 게임마다 하나)와 레벨마다의 레벨 시작(레벨을 넘어갈 때 자동, 레벨 다시 시작과 통계). 형식은 예전 그대로입니다.
  - `savegame_01.dat` … `savegame_16.dat`: 플레이어 슬롯. 파일 하나에 `savegame.dat`과 같은 형식(`OLS2`, 크기, 데이터)으로 슬롯 하나가 들어 있습니다. 메모리에서는 `saveSlots`에 함께 들고 `SaveSlot::user`(1..16)로 구분합니다. `getSaveSlot`·`removeSaveSlot`·`writeSaveSlots`는 플레이어 슬롯을 건너뛰므로 레벨이 끝나도 지워지지 않습니다. 예전 빌드는 이 파일들을 모르므로 되돌아가도 `savegame.dat`은 그대로 읽힙니다.
  - 슬롯에 저장하면(`Level::saveGame`의 `user`) 그 파일과 함께 현재 위치도 다시 써서, `9` 키와 `--load`는 늘 가장 최근 저장을 엽니다. 슬롯 파일은 시작할 때 `savegame.dat`을 읽은 뒤 16개를 읽습니다(웹은 비동기).
  - 저장 화면(`PAGE_SAVEGAME`)은 `5` 키와 TR1 세이브 크리스탈이 엽니다. 열던 액션 입력으로 바로 저장되지 않게 `lastKey`를 액션으로 두고 시작합니다.
  - 패스포트 페이지 0(불러오기)은 `optLoadSlots`(현재 위치와 플레이어 슬롯), 페이지 1(새 게임, 게임 중에는 레벨 다시 시작)은 `optLevelSlots`(첫 줄은 `STR_FROM_START` / `STR_RESTART_LEVEL`, 아래는 레벨 시작 세이브; 지나온 레벨이 없으면 바로 동작)입니다.
  - 목록이 `OPTIONS_VISIBLE`(16줄)보다 길면 `Inventory::renderOptionList`가 선택을 가운데 두고 스크롤하며, 위 화살표는 `[`가 자막 태그 끝으로 처리되므로 글리프 80을 `UI::specOut`으로 그립니다(인벤토리 페이지 위 화살표도 동일).
- **세이브 백업이 먼저**입니다. 세이브(Windows `%APPDATA%\OpenLara\tr2\savegame.dat`, Linux `~/.openlara/tr2/savegame.dat`)를 테스트 전에 복사하고, 사용자 동의 없이 바꾸지 않습니다. 테스트가 끝나면 `cmp`로 그대로인지 확인합니다. 하네스는 `HOME`을 스크래치 폴더로 바꿔 실제 세이브를 건드리지 않게 합니다.
- **임시 디버그 코드는 줄 끝에 `// DEBUG_TMP`**를 붙여 독립된 줄로 넣고, 커밋·배포 전에 `sed -i '/DEBUG_TMP/d'`(macOS는 `sed -i '' '/DEBUG_TMP/d'`)로 지웁니다. 원래 코드 줄 끝에 태그를 붙이지 말고, 함수 머리 삽입 시 선언 중복에 주의합니다.
- **재현 수단**:
  - 명령행(3장): 레벨 파일(`d01724f`), `--pos`(`aa16639`), `--activate`(`133a5b9`), `--give`, `--load`.
  - stdout 버퍼링: Linux는 `stdbuf -oL`, macOS는 `setvbuf` dylib을 `DYLD_INSERT_LIBRARIES`로 주입, Windows 빌드는 `OpenLara.log`에 바로 씁니다.
- **대조군**: 수정 효과는 임시 환경 변수 토글로 같은 세이브에서 켠/끈 결과를 여러 번 비교합니다(8.4의 난수 문제).
- **원본 스크립트를 근거로**: TR2의 레벨별 규칙은 `TOMBPC.DAT`에 있습니다(TRosettaStone 11장: XOR 문자열, `SecretSoundID`, `NoFloor`, `StartAnim`, `RemoveWeapons`/`RemoveAmmo`, `KillToComplete`, 시작 아이템 `>= 1000`, 비밀 보상 `< 1000`). 문서 설명과 TRX 디컴파일이 다르면(예: 264번은 `EarthquakeTR2`) 디컴파일을 따릅니다.
- **테스트 위치 함정**:
  - `--pos`의 방 번호가 실제와 다르면 라라가 벽 칸 안에 놓입니다(총구 `trace`가 바로 멈춤). 방 범위(`info.x/z`, `xSectors/zSectors`)를 덤프해 내부 칸을 고릅니다.
  - 칸 경계(`1024` 배수)에 세우면 총구가 옆 칸(벽)에 들어가므로 조금 안쪽으로 둡니다.
  - 물속에서는 `y`를 바닥 높이가 아니라 물 가운데 높이로 줍니다.
  - 적과 라라의 구역(`zone`)이 같아야 적이 다가옵니다.
  - 시작 위치는 엔티티 좌표 대신 항상 바닥 덤프(`ROOMGRID`, `roomBelow != 255`는 `v방번호`)에서 고릅니다.
- **인벤토리는 하네스로 조작할 수 없습니다.** 선택된 뒤는 `usedItem`을 직접 넣어 흉내 내고, 열리는 순간은 따로 확인합니다.
- **섞인 diff를 논리 단위 커밋으로 나누기**: 기준 커밋에서 만든 **임시 `git worktree`에 `-U3` 블록을 골라 `git apply`**하고 커밋마다 빌드하는 것이 가장 안전합니다. 부록의 `-U0` 스크립트를 쓸 때는 앞쪽 순수 추가 블록을 건너뛰면 `+` 줄 번호가 어긋나지 않는지 `git diff --cached -U2`로 확인하고 푸시 전 worktree에서 중간 커밋을 모두 빌드합니다.
- **외부 입력 혼입**: 테스트 중 사용자가 같은 앱 창에 키를 누르면 하네스 로그에 이유 없는 이동이 섞일 수 있으니 이상 결과는 다시 돌려 확인합니다.

---

## 10. 객체 하나를 끝낼 때의 확인 목록

- [ ] 원작 동작(상태, 수치, 트리거·소진, 사망 처리)을 확인했다
- [ ] TR1에 영향이 없거나 버전 분기했다
- [ ] 확률은 `randControl()`, 프레임 수치는 30fps 환산
- [ ] 충돌은 범위+반경 규칙, 닫힌 문(섹터) 차단을 지킨다
- [ ] 세이브·로드 후에도 상태가 맞다 (탑승·진행 중 상태 포함)
- [ ] 같은 세이브에서 켠/끈 비교로 효과를 확인했다
- [ ] `DEBUG_TMP`를 지웠고 세이브 파일이 그대로다
- [ ] Windows 실행 파일(PDB 포함)과 Linux 바이너리를 빌드해 TR1·TR2 폴더에 배포했다
- [ ] 커밋은 논리 단위, 메시지는 영어로 원인과 원작 근거 기록

---

## 11. 플레이로 확인하지 못한 항목

2026-10-28 기준 목록입니다. 그 뒤의 플레이로 이미 확인된 것이 있을 수 있습니다. 문제가 나오면 고치고 이 목록에서 지웁니다.

- **탈것**: 스노모빌로 치어 죽이기, 손 놓기 폭발, 넘겨받은 무장 스노모빌의 세이브·로드, 보트 재검사
- **보스 구간**: 석상 전사·드래곤 전투 중 세이브·로드, 단검을 얻은 뒤 레벨 종료, 운명의 구체 반투명
- **저택**: 시작·엔딩의 실제 플레이, 도난 경보 재생, 엔딩 뒤 `END` 영상
- **2026-11-20 수정**: 난파선 갑판 구덩이에서 미끄러져 나오기, 티베트 산기슭의 트랩도어 다리를 스노모빌로 건너기, 깨진 얼음 위 눈덩이의 낙하
- **2026-11-21 수정**: 바르캉 수도원의 마니차(바닥의 3D 픽업과 인벤토리 모델)
- **2026-11-22 수정**: 레벨을 넘어갈 때 다시 주는 스크립트 아이템(덱 → 티베트 → 수도원의 세라프, 저택 열쇠, 해상 플랫폼 다음 레벨과 TR1 10B의 권총)
- **2026-11-24 수정**: 물속 걷기·수면·수영 상태의 세이브와 로드, 물속을 걸을 때 가파른 오르막을 벽으로 막기, 수면에서 가파른 경사 위를 계속 헤엄치기, 가파른 경사로 물 밖에 나오지 않기(탈론의 지하 묘지 21번 방에서만 하네스로 확인, 다른 물가는 미확인)
- **2026-11-25 수정**: 원작에서 공격적인(violent) 무드를 쓰는 적이 같은 존의 라라에게 거리와 상관없이 다가와 공격하기(얼음 궁전의 독수리 괴물은 플레이로 확인, 예티·큰 거미·산탄총 깡패·드래곤·스노모빌 용병·소총 용병은 미확인)
- **기타**: 부유섬 허공 낙하의 원작 비교, 얼음 궁전 큰 그릇, 가시 천장의 라라 타격, 예티 등반, 조명탄 줍기 화면, 비밀 음악, 한국어 아이템 이름 표시

원작과 다르게 남겨 둔 차이는 [CHANGES.ko.md](CHANGES.ko.md)의 "알려진 차이"에 있습니다.

---

## 부록. 블록 단위 스테이징 스크립트

`python3 stage_hunks.py <파일> list`로 `-U0` 블록을 보고, `python3 stage_hunks.py <파일> 0 3 5:0-32`처럼 블록 번호(또는 순수 추가 블록의 줄 범위)를 골라 스테이징합니다. 커밋할 때마다 번호가 바뀌므로 다시 `list` 합니다.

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
