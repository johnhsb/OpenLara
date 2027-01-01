# 개발 지원 문서

[English](DEVELOPMENT.md) | **한국어 (Korean)**

OpenLara 포크(TR1·TR2·TR3 모두 `main`)를 고치고 확인할 때 필요한 정보입니다: 빌드와 배포, 실행 옵션, 테스트 위치, 테스트 하네스, 크래시 분석, 그동안의 시행착오, 최종 확정된 게임플레이·엔진 기술 명세. 사용자 기준 변경 요약은 [CHANGES.ko.md](CHANGES.ko.md)에 있습니다.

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
| 12 | 최종 확정된 게임플레이 및 엔진 명세 (업스트림 `3b268ca` 대비) |
| 13 | 제자리 점프 중 벽 꼭대기로 순간이동하는 문제 |
| 부록 | 블록 단위 스테이징 스크립트 |

---

## 1. 작업 원칙

- **브랜치**: TR1·TR2·TR3를 모두 `main`에서 개발하고 릴리즈도 여기서 냅니다. 이전의 `tr3` 브랜치는 `v2.0beta`에서 `main`에 병합하고 삭제했습니다(마지막 커밋 `cae8f05`).
  공용 코드를 고치면 세 게임에서 모두 확인합니다.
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
| Linux / WSL | `src/platform/sdl2/build.sh` (SDL2, GLES 3 및 GLES 2 폴백; 디버그 빌드 `OpenLara_debug`는 `build_debug.sh`) | `src/platform/sdl2/OpenLara` |
| 웹 | `src/platform/web/build.sh [TR1 폴더] [TR2 폴더]` (Emscripten) | `src/platform/web/out/` |
| macOS | `src/platform/osx/build.sh` (`-d`는 디버그, `-u` / `--universal`은 인텔 겸용) | `OpenLara.app` |

Windows 빌드를 WSL에서 돌리는 순서:

```bash
rm -rf "$WINTMP/olbuild/src" && tar cf - src | tar xf - -C "$WINTMP/olbuild"     # WINTMP=/mnt/c/Users/<사용자>/AppData/Local/Temp
cd "$WINTMP" && /mnt/c/Windows/System32/cmd.exe /c '%TEMP%\olbuild\src\platform\win\build_msvc.bat'
```

- `cmd.exe`는 전체 경로로 부릅니다(WSL의 PATH에 없을 수 있음).
- 배치 파일은 `/Zi /DEBUG`로 빌드해 PDB를 만들고, 로컬 인증서(`"OpenLara Local Build"`)가 있으면 서명합니다.
- **배포**: `OpenLara.exe`와 `OpenLara.pdb`, Linux 바이너리를 게임 폴더에 복사하고 `md5sum`으로 확인합니다. 같은 빌드를 TR1·TR2·TR3 폴더에 넣습니다. PDB가 실행 파일과 같은 빌드여야 크래시 로그에 함수 이름과 줄 번호가 나옵니다.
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
- **릴리즈 순서**: 각 작업이 `gh release upload`로 파일을 올리므로 태그보다 릴리즈가 먼저 있어야 합니다. 시험 빌드(`gh workflow run release.yml --ref main`, `tag` 없이)를 먼저 돌리고, 초안을 만든 뒤(`gh release create <태그> --draft --target main`, 베타는 `--prerelease` 추가), 시험한 커밋에 태그를 올리고, 파일 6개를 확인하고 나서 공개합니다(`gh release edit <태그> --draft=false`). 시험판은 *Latest*가 되지 않습니다.
- **macOS 작업이 15분쯤 뒤 단계 없이 취소될 때**: 빈 러너를 받지 못한 것으로 빌드 오류가 아닙니다(연달아 여러 번 생기기도 함). 그 작업만 다시 돌립니다: `gh run rerun <실행 번호> --failed`. 계속 안 되면 `src`가 같은 시험 빌드의 macOS 파일을 받아(`gh run download <실행 번호> -n macos`) 릴리즈 이름으로 바꿔 올려도 됩니다. 나중에 재실행이 성공하면 그 파일로 바뀝니다(`--clobber`).
- **CI가 통과해도 셰이더는 확인되지 않음**: 셰이더는 실행할 때 컴파일됩니다. Linux 묶음은 GLES 빌드이므로, 릴리즈 전에 GLES 빌드(`gl` 없이 `build_debug.sh`)로 게임마다 레벨 몇 개를 실행해 봅니다.

---

## 3. 실행 옵션과 환경 변수

```
OpenLara.exe data/venice.tr2 --pos=73,37376,3840,18944,0 --give=KEY_ITEM_2
```

| 옵션 | 뜻 |
|---|---|
| 첫 인자 (Linux는 `-l`, 디버그 빌드는 둘 다) | 시작할 레벨 파일 |
| `--pos=room,x,y,z,angle` | 라라의 시작 위치, 각도는 도 (Windows, macOS·Linux 디버그) |
| `--give=item[,item...]` | 시작할 때 인벤토리에 넣을 아이템 (Windows, macOS·Linux 디버그). `KEY_ITEM_1..4`, `PUZZLE_1..4`, `QUEST_ITEM_1..2`, 무기 `SHOTGUN` `MAGNUMS` `UZIS` `AUTOPISTOLS` `HARPOON` `M16` `GRENADE`(탄창 하나와 함께), `MEDIKIT_SMALL` `MEDIKIT_BIG` `FLARES`, 탄약 `*_AMMO`, `LEADBAR` 또는 타입 번호(TR2는 1000을 더한 값, 예: `1140`). 같은 이름을 반복하면 그 수만큼 들어감(모두 31개까지). `이름:N`은 인벤토리 단위(무기는 탄 수, 탄약은 탄창 수, 조명탄은 개수)로 `N`이 될 때까지 채움(이미 `N` 이상이면 그대로, `F11`이 이 형식으로 씀). 모르는 이름은 로그에 `! --give: unknown item`. `ALL`은 그 레벨의 열쇠 1..4·퍼즐 1..4·퀘스트 1..2(TR1은 납 막대도)를 각각 "레벨에 놓인 수"와 "받는 곳의 수(열쇠·퍼즐 구멍, 징·기폭 장치는 열쇠 2, 마이다스의 손은 납 막대)" 중 큰 만큼, 가진 수를 빼고 줌(`Lara::giveLevelItems`). 받는 곳으로 세므로 다른 레벨에서 가져오거나 스크립트가 주는 아이템(수도원의 세라프, 저택 열쇠)도 들어감 |
| `--activate=index[,index...]` | 레벨 시작 1초 뒤 작동시킬 엔티티 번호 (`--pos`와 같은 빌드) |
| `--load` (Linux는 `-s`도) | 로고와 인트로 영상을 건너뛰고, 타이틀 메뉴가 열리면 메뉴에서 고른 것처럼 마지막 세이브를 바로 불러옴(현재 위치 → 가장 나중 레벨 → 마지막에 쓴 슬롯 순, 없으면 메뉴 유지). 레벨 파일을 함께 주면 쓰이지 않음 |
| `-d dir`, `-f` (Linux) | 데이터 폴더, 전체 화면 (X11·Wayland 데스크톱의 기본값은 `1280×720` 창, KMS/DRM은 항상 전체 화면) |
| `--high-dpi` (Windows) | 고해상도 DPI 인식 |

| 환경 변수 | 뜻 |
|---|---|
| `OL_NORMAL_MAP=0` | 노멀 맵 끔 |
| `OL_BUMP=<강도>` | `0.8` 대신 쓸 노멀 맵 강도 (`0`이면 얼룩도 꺼짐) |
| `OL_FOG=<시작>,<범위>` | 원경 안개(블록 단위), `OL_FOG=0`은 끔 |
| `OL_FOG_COLOR=<r>,<g>,<b>` | 안개 색 (`0..1`) |
| `OL_TEXTURE_PACK_MIX=0..1` | 텍스처 팩의 그림이 원본 대신 보이는 정도 (`0`은 원본) |
| `OL_DUMP_TEXTURES=1` | 레벨의 원본 타일을 `texture/original/`에 저장하고 종료 |
| `GALLIUM_DRIVER=llvmpipe` | (WSL, Mesa) 소프트웨어 렌더링 — **자동 테스트는 반드시 이것으로 돌립니다(5장)** |

- **`--give`와 세이브**: 아이템은 라라가 처음 업데이트될 때 들어갑니다(`Lara::update`, [lara.h](../src/lara.h)). 타이틀 레벨에는 라라가 없으므로, 레벨 없이 실행해 메뉴에서 세이브(체크포인트 포함)를 불러오면 세이브가 인벤토리를 복원한 뒤 아이템이 들어옵니다. 사용자의 세이브에 퀘스트 아이템이 빠져 진행이 막혔을 때는 세이브 파일을 고치지 말고 이 방법을 먼저 안내합니다(예: 바르캉 수도원의 세라프 `OpenLara.exe --give=PUZZLE_4`).
- Linux(SDL2) 릴리즈 빌드에는 `--pos`, `--give`, `--activate`가 없습니다(`--load`/`-s`는 있음). 디버그 빌드(`build_debug.sh`)에는 있습니다. 자동 테스트는 임시 환경 변수 훅으로 시작 위치를 줍니다(5장).
- **사용자의 세이브 위치에서 재현**: 세이브를 스크래치 폴더에 복사하고 `HOME`을 그 폴더로 바꿔 `--load`로 실행합니다. 메뉴 조작이나 `LOADCP` 훅 없이 세이브 위치에서 바로 시작합니다.
- 세이브와 설정, 스크린샷: Windows `%APPDATA%\OpenLara\tr1`, `tr2`, `tr3`; Linux `~/.openlara/tr1`, `tr2`, `tr3`; macOS `~/Library/Application Support/OpenLara/tr1`, `tr2`, `tr3`.
- 키: `F` FPS 표시(조작 키 미바인딩 시; 디버그 플립맵은 `Shift+F`), `F12` 스크린샷(세이브 폴더에 `screenshot_NNNN.jpg`, 저장한 경로는 로그에 남음).
- **`F11` 위치·아이템 표시**(토글, 모든 빌드): 레벨 파일, 방·좌표·각도·체력, 인벤토리(권총 제외)를 화면 왼쪽 위에 매 프레임 표시합니다(`Level::stateInfo`, `UI::renderHelp`). 켤 때마다 그 자리에서 시작하는 실행 줄(`<레벨> --pos=… --give=이름:N,…`)을 로그(`info: …`)와 세이브 폴더의 `positions.txt`에 덧붙입니다(영상·컷신 중 무시). 문·적·플립맵 같은 레벨 상태와 매달림·수영 같은 자세는 담지 않으므로, 그것까지 필요하면 세이브와 `--load`를 씁니다. 글꼴에 밑줄이 없어 화면에서는 `KEY ITEM 2`처럼 공백으로 보입니다.
- `F11`은 그래픽 상태도 표시합니다: 창 크기, 해상도 배율과 실제 렌더링 크기, 품질 4종, 얼룩, 안개, 수직 동기화. 그 아래는 **GPU 시간**(ms)으로, 합계와 부분별(Scene, Water, Effects, Shadow, Reflection, Ambient, UI) 30프레임 평균입니다. `Level::renderPrepare`와 `Level::renderView`의 `GPU_PART(...)`가 부분의 시작을 표시하고, `GAPI::GpuTimer`(`gapi/gl.h`)가 `GL_TIME_ELAPSED` 쿼리로 잽니다. 결과는 몇 프레임 뒤에 읽으므로 게임이 기다리지 않습니다. `F11`이 켜져 있을 때만, 데스크톱 OpenGL 빌드(Windows, SDL2 `gl` 디버그)에서만 재며 다른 빌드에는 이 줄이 나오지 않습니다. 부하가 낮으면 GPU가 클럭을 낮추므로, 두 설정은 바뀌지 않은 부분(Shadow, Reflection)의 시간이 같을 때만 비교합니다.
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
- GLES 3이 없는 GPU(라즈베리파이 3 이하의 VideoCore IV, `vc4`)에서는 GLES 2로 돕니다. KMS/DRM의 SDL은 창을 만들 때 요청한 GLES 버전의 EGL 설정을 찾으므로 창 생성부터 실패합니다(`"Can't window GBM/EGL surfaces on window creation."`). 그래서 창 생성과 컨텍스트 생성 둘 다 GLES 2로 다시 시도하고(`2fdbbbd`), 렌더러는 `SDL_GL_CONTEXT_MAJOR_VERSION`을 읽어 3D 텍스처(하늘 구름)를 끕니다. `libGLESv2`는 GLES 2 컨텍스트에서도 `glGetStringi`를 내보내지만 `GL_NUM_EXTENSIONS`가 오류라 개수가 0으로 남으므로, 이때 `extSupport`는 `GL_EXTENSIONS` 문자열 하나를 읽습니다(전에는 모든 확장이 없는 것으로 나와 깊이 텍스처·NPOT·미분이 꺼지고 물 품질이 낮음에 묶였음). RG 텍스처와 `glInvalidateFramebuffer`는 GLES 3의 것이라 끄고, 부동소수점 타깃은 크기 없는 `GL_RGBA`를 씁니다. PC에서는 `MESA_GLES_VERSION_OVERRIDE=2.0`으로 시험하고, `MESA_EXTENSION_OVERRIDE`로 부동소수점 텍스처를 빼면 VideoCore IV와 같은 조건입니다(물 품질은 낮음). 초기화가 실패하면 SDL 오류를 찍고 종료합니다.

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
| 획득한 아이템이 표시되는 동안 체력바·자막·`F` FPS가 사라짐 (2026-12-29) | `UI::setupInventoryShading`이 `Core::mProj`를 자체 원근 투영으로 바꾸는데, `UI::renderPickups`가 UI 투영 대신 그 값으로 되돌려 나머지 UI가 화면 밖에 그려짐 | `renderPickups`가 투영을 보관했다가 복원 |

두 번째 경우는 NVIDIA 제어판에서 `OpenLara.exe`의 "Vulkan/OpenGL 표시 방법"을 "네이티브 선호"로 바꿔 그 경로를 피하게 했습니다.

---

## 7. 웹 빌드 확인

```bash
source ~/emsdk/emsdk_env.sh
src/platform/web/build.sh <TR1 게임 폴더> <TR2 게임 폴더>
cd src/platform/web/out && python3 -m http.server 8765 --bind 127.0.0.1

# 세 게임 모두: serve.py를 빌드 결과 옆에 두고 실행
cp src/platform/web/serve.py src/platform/web/out/
python3 src/platform/web/out/serve.py --tr1 <폴더> --tr2 <폴더> --tr3 <폴더> --port 8765
```

- 주소: `http://127.0.0.1:8765/`, 레벨 지정은 `?level=level/2/WALL.TR2`처럼 줍니다. 빌드 스크립트가 데이터 파일을 대문자 이름으로 `out/level/N`, `out/audio/N`에 링크합니다.
- 웹은 파일을 비동기로 내려받아 메모리 파일 시스템에 넣습니다. **동기 `Stream`으로 여는 파일은 미리 내려받지 않으면 없는 것으로 처리됩니다.** 첫 레벨은 내려받은 뒤에 `Game::init`을 부르도록 했고, 텍스처 팩과 라라 얼굴 텍스처는 이 이유로 웹에서 적용되지 않습니다.
- **게임 폴더 열기**: 페이지의 Open Game Folder는 고른 폴더의 파일을 `build.sh`의 링크와 같은 이름(`level/N/대문자이름`, `audio/N/MAIN.SFX`, `audio/N/*.ogg`, `music/TrackNN.ogg` → `audio/N/track_NN.ogg`)으로 IndexedDB `openlara-data`에 넣고 페이지를 다시 엽니다. 없는 파일을 열 때(`osDownload`) 이 저장소를 먼저 보고(`olReadLocal` → `local_file_read`), 없으면 캐시(`db`)와 서버를 봅니다. 가진 게임 중 첫 번째(TR1, TR2, TR3 순)의 타이틀로 시작합니다. 게임은 `DATA` 폴더의 파일로 판별합니다: `.PHD`는 TR1, `.TR2`는 TR2, 그중 `JUNGLE`, `CRASH`, `RAPIDS`가 있으면 TR3.
- **웹의 TR3**: 음악은 `audio/cdaudio.wad` 한 파일이며, 맨 앞에 트랙 번호 순서로 268바이트 항목(이름 260, 크기, 위치)의 표가 있습니다. 페이지는 파일을 보관할 때 `audio/3/track_NN.wav`로 잘라 넣고(`wadTracks`), `serve.py`는 요청받은 트랙만 읽어 보냅니다(`wad_track`). `cuts/*.TR2`는 `level/3/`으로, `pix/*.BMP`는 게임이 찾는 `.PNG` 이름으로 보냅니다(`Texture::LoadDATA`는 내용으로 형식을 판별). `build.sh`는 TR3 데이터를 링크하지 않습니다.
- **웹의 세이브**: IndexedDB `db`에 저장합니다. TR1과 TR2는 처음부터 같은 이름(`savegame*.dat`)을 함께 쓰고, TR3는 `tr3/` 아래에 따로 둡니다(`main.cpp`의 `getSlotKey`, 페이지가 시작하는 레벨로 구분).
- 페이지에 릴리즈 이름이 적혀 있으므로(`index.html`의 제목과 맨 아래 줄) 릴리즈마다 고칩니다.
- 화면 확인은 헤드리스 Chromium(`--headless=new --use-angle=swiftshader`)을 CDP로 몰아 스크린샷을 찍었습니다(`--screenshot` 옵션은 로딩이 끝나기 전에 찍힘).
- 확인한 것: 세 게임의 타이틀, TR1 첫 레벨, TR2 만리장성, TR3 *Jungle*·*Madubu Gorge*·*Area 51*·*Antarctica*와 자막이 나오는 컷씬 하나, TR2·TR3 폴더 가져오기, 키보드로 TR3 새 게임 시작, TR1·TR3 세이브를 새로고침 뒤 다시 읽기. 확인하지 못한 것: 실제로 들리는 소리, 실제 GPU에서의 속도, 레벨을 끝낸 뒤의 전환, Firefox와 Safari.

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
| 닫힌 문 앞의 적 몸이 절반쯤 문을 통과해 보임 | `checkPoint`가 적이 선 박스만 봐서, 박스가 문 너머까지 이어지면 반경 검사를 통과함. 중심만 막아도 팔다리와 머리는 여전히 나옴 | 문이 있는 섹터(`NO_BOX`)도 검사. 닫힌 문 앞에서는 현재 애니메이션과 다음에 올 수 있는 애니메이션에서 몸이 뻗는 거리(`animReach`)에 `DOOR_GAP`을 더해 물러섬(뒤에 자리가 있는 만큼). 벽은 그대로 둠 | `f232d12` |
| 닫힌 문 너머 적이 조준됨 | 시야 판정이 `512` 짧게 멈춰도 "보임"으로 처리 | 시야는 정확히 (`trace` 1스텝 `32` 이내) | `a3acfc4` |
| 문 너머 적이 라라를 밀고 때림 | 구체 충돌은 벽을 모름 | 몸통 원점끼리 선이 벽에 막히면 접촉 없음 (`walledFrom`) | `c5a82f6` |
| 함정이 엉뚱한 거리에서 라라를 죽임 (만리장성 사다리 위 회전칼날) | 메시 구체가 실제보다 큼 | 함정은 라라 원점이 **함정 범위+반경 안일 때만** 구체 판정 (`Object_Collision`) | `cb98246`, `27f1982` |
| 밀어내기로 라라가 무대 아래에서 무대 위로 이동 | 한 번의 밀어내기가 섹터 경계를 넘음 | 벽·계단·낮은 천장으로 밀리면 되돌림 (`ItemPushLara`) | `da25ca3` |
| 무너지는 바닥판 밑에서 제자리 점프하면 벽 속으로 밀려 그 위 발판에 올라섬(TR3 `SEWER`, `--pos=1,44544,2816,18535,180`) | `checkCollisions`가 라라를 `TRAP_FLOOR`의 경계 상자 밖으로 밀었고(옆으로 246, 섹터 경계를 넘음), `canPushTo`는 땅에서 밀릴 때만 확인함 | 원작의 무너지는 바닥판에는 미는 충돌이 없고 밟는 바닥만 있으므로 `TRAP_FLOOR`와 `TRAP_BOARDS`를 제외. `canPushTo`는 공중에서도 적용(`ItemPushLara`도 구분하지 않음) | `1d10738` |
| 턱 모서리의 창살을 뚫고 올라서고, 뒤쪽 창살도 통과해 나감(TR3 `ROOFS`, `--pos=86,37787,-16384,41438`) | 매달린 라라의 몸은 창살 앞면에 닿기만 해 겹치지 않는 것으로 판정됨. 원작은 벽 쪽으로 4 옮겨 검사함(`LaraHangTest`). `checkCollisions()`는 라라가 있는 방의 고정 물체만 검사했는데, 턱 위의 라라는 131번 방에 있고 창살은 아래 86번 방에 속함 | 올라설 때는 `hitStaticHang()`으로 검사. `checkCollisions()`는 `hitStatic()`처럼 주변 방까지 검사(`getStaticRooms`, `overlapStatic`)하며, 웅크리거나 헤엄칠 때의 키를 쓰고, 닿기만 한 면은 겹침으로 보지 않고, 같은 자리의 물체 둘은 한 번만 밀고, 사다리에서는 검사하지 않음. 60개 레벨의 바닥을 훑은 결과 새로 막힌 자리는 전체의 0.02%, 가장 많은 레벨도 0.2% | `f8b282f` |
| TR3 *Thames Wharf*의 청소 로봇이 여는 뚜껑문이 보이지 않음(72번 방 25088,-2048,65024의 heavy 트리거, 카메라 14) | 카메라 시간 1을 아이템의 타이머처럼 한 프레임(`EPS`)으로 처리함. 원작은 카메라 시간을 1이어도 초로 계산함 | `camera->timer = float(cam.timer)`. TR1·TR2에는 시간이 1인 카메라가 없고, TR3에는 이것과 `SEWER`의 카메라 0뿐 | `7c1ad93` |
| TR3 *Thames Wharf*의 비밀 4번에 갈 수 없음: 0번 방의 경사면(56320,-22272,45056)을 넘는 도움닫기 점프가 꼭대기에서 25~100 모자란 곳에 떨어져 미끄러짐 | 경사면에 닿자마자 미끄러뜨렸음. 원작은 착지할 때 애니메이션을 한 번 더 진행하고(`lara_col_forwardjump`) 다음 프레임에도 달리기의 충돌 판정 전에 진행함: 앞 키를 누르고 있으면 47씩 두 걸음. 앞의 경사가 더 이어지면 두 번째 걸음은 취소됨 | `getLandRun()`이 정하는 `landRun`: 경사를 판정하기 전에 달리는 거리. 원작이 평균 반 프레임만큼 경사면을 지나 착지하는 거리도 더함. 144fps에서는 모두, 60fps에서는 약 90%, 30fps에서는 도약이 최대 한 프레임(47) 짧아 절반 정도 넘어감 | `2c49e2a` |
| TR2·TR3: 라라 뒤쪽 100~256에 있는 아이템을 줍지 못함 | `Limits::PICKUP`이 세 게임 모두 TR1의 상자(z 최대 100)였음. TR2·TR3는 256. 또 두 게임은 옮길 자리의 바닥이 256 넘게 차이 나거나 천장이 762보다 낮으면 라라를 옮기지 않음(`AlignLaraPosition`). TR1에는 이 검사가 없음 | `pickupLimit()`이 고르는 `Limits::PICKUP_TR2`, `canStepTo()`. 첫 아이템에만 자리를 맞추고 나머지는 그 자리에서 주움(`canPickup()`의 `align`) | `aefeca0` |
| 밀어 넣은 블록이 구멍을 꽉 채운 벽을 타고 오르다 중간에 멈춤(TR3 `SEWER` 110번 방, 블록 213을 69120,85504로 민 상태에서 `--pos=110,68508,-9194,85527,90`) | 블록이 칸의 바닥만 1024 올려 천장과 같은 높이가 됨: `testClimbUpPos()`가 블록 윗면을 공간 없는 턱으로 봄. 원작은 바닥이 천장에 닿은 칸을 벽으로 바꿈(`AlterFloorHeight`) | `Block`과 `MovingBlock`이 쓰는 `Level::alterFloor()`: 천장은 윗방까지 포함해 봄(그 칸의 천장만 보면 윗방으로 뚫린 곳도 막힘). 내릴 때는 천장에서 바닥을 되살리므로 어떤 순서로 올리고 내려도 됨(세이브, `flipMap()`). 이 칸의 박스는 그대로라 걸어 들어간 적이 `NO_FLOOR`까지 끝없이 떠오름: `canEnter()`가 그런 바닥을 거부함. 41개 레벨에서 1728번 밀고 당긴 위치가 이전과 같음 | `226d098` |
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
| 겹친 늑대 두 마리가 제자리에서 달리기만 하고 라라에게 오지 못함 (*Lost Valley*) | `overlapsEnemy`가 모든 적을 검사해 두 마리가 서로 상대 때문에 매 프레임 이동을 취소 | 원작처럼 한쪽만 검사(엔티티 번호가 더 큰 적). 대칭으로 멈추는 규칙은 교착 상태가 됨 | `cd880db` |
| 징 채를 골라도 아무 일 없음 | 인벤토리를 열 때 `checkInteraction`이 라라를 미리 징 원점으로 옮겨 선택 후 범위 밖이 됨 | 실제로 행동을 시작할 때만 옮기고 나머지 경로는 위치를 되돌림 | `9ea9aed` |
| 라라가 물속에서 수면에 뜬 것처럼 선헤엄침 (TR3 *Coastal Village*, (33844, 256, 28030)) | 두 가지 문제. (1) `getWaterInfo`가 섹터 천장의 기본값을 수면으로 씀. 물 위로 바위가 걸친 곳은 천장이 삼각형으로 나뉘고 그 기본값이 수면보다 256 낮아, 거기서 "떠오른" 것으로 처리됨. (2) 그 뒤 깊이를 바로잡는 처리가 없어 그대로 헤엄침. TR3 물살이 수면의 라라를 끌어내려도 같은 상태가 됨 | (1) `Level::getWaterSurface`: TR3는 원작 `GetMinimumCeiling`처럼 섹터의 삼각형 높이를 더함. TR1·TR2는 원작대로 기본값 유지. (2) 수면보다 100 이상 아래면 잠수함(`LaraSurfaceCollision`). `getStateOnwater()`에서 매 프레임 검사: 이동 뒤에 두면 세이브에서 불러와 가만히 있는 라라를 놓침. 전 레벨의 물에서 무작위 조작(맵 전환 전후, 버전마다 10초씩 39,000회): 수면 아래에서 수면 동작 TR3 1,403 → 0, TR1·TR2 0 → 0 | `e5b5682`, `f6577e4` |
| 라라가 얕은 물의 가파른 비탈에 그대로 서 있음 (TR3 *Coastal Village*, (33999, 508, 28811), 기울기 3/3) | 수심 512 이하로 헤엄쳐 가면 일어서는 것은 원작도 같음. 원작은 그다음 서 있는 상태의 충돌 처리에서 비탈을 검사하지만(`TestLaraSlide`), 여기서는 `getStand()`가 미끄러짐 검사 전에 `STAND_WADE`를 반환함 | `Lara::isWadeSlide()`: 얕은 물에서 원작이 검사하는 상태(서기, 돌기, 옆걸음, 걷기, 미끄러지기)면 미끄러지고, 수심이 730을 넘으면 수면에서 헤엄침. 물속 걷기 상태와 늪은 원작처럼 검사하지 않음. 전 레벨의 물에서 무작위 조작(버전마다 10초씩 25,050회): 그런 비탈에 서 있던 시험 TR1 18 → 0, TR2 4 → 0, TR3 53 → 0 | `2fb41c5` |
| 헤엄치던 라라가 바닥을 뚫고 레벨 밖으로 내려감 | `Collision`이 벽에서 옆으로 밀어낼 때 그 자리의 바닥을 검사하지 않음. 바로 위의 바닥으로만 올려 주고, 그보다 깊으면 막는 처리가 없었음. 헤엄 키를 누르고 있으면 위의 미끄러짐이 물로 뛰어드는 뒤로 점프로 이어져 400회 중 88회 발생(미끄러짐 추가 전 23회) | `Lara::keepOverFloor()`: 원작 `LaraSwimCollision`처럼 몸 기울기에 따른 높이의 절반까지는 바닥 위로 올리고, 그보다 깊으면 이전 위치로 되돌림. 같은 400회에서 0회. 전 레벨에서 바닥 아래 300 넘게 내려간 시험: TR1 117 → 2, TR2 100 → 60, TR3 163 → 100. 남은 경우는 분석하지 않음 | `91477de` |
| 오를 수 있는 벽에 매달린 라라가 한쪽으로 이동하지 못함 (TR3 *Crash Site*, (52223, -1326, 56220), 왼쪽) | 매달린 라라의 속도는 앞쪽 바닥의 기울기를 따름. 오를 수 있는 벽에서는 그 바닥이 벽 꼭대기이고, 여기서는 손보다 약 3,000 위에 있음. 그 비탈이 높아지는 쪽으로 가면 세로 속도가 -1.9가 되고, `testLadderHang()`은 올라가는 중인 라라를 벽을 보기 전에 거부함 | `moveLadderHang()`이 벽을 따라 수평으로 이동시킴. 원작도 매달린 동안 세로 속도를 0으로 유지함. 점프 중 벽을 잡을 때의 검사는 그대로임. 양쪽으로 4초씩 이동을 이전 코드와 비교: TR1은 오를 수 있는 벽이 없고 난간 25,876회 모두 동일, TR2는 그런 벽 1,688회 중 60 넘게 달라진 경우 없음, TR3는 1,918회 중 12회가 더 멀리 이동하고(*Crash Site*, *Madubu Gorge*, *Antarctica*) 덜 가는 경우는 없음 | `8c22f74` |
| 점프해서 오를 수 있는 벽을 원작보다 높은 곳에서 잡음 (256, 때로는 512) | 상승이 멈추자마자 벽을 잡고 손을 **위쪽** 격자선으로 끌어올림 | `Lara_TestEdgeCatch`처럼 내려올 때만, 다음 1/30초에 손이 지나는 선을 잡음. 정점에서 4 이내의 선은 원작에서 두 프레임 사이로 지나가므로 `velocity.y > GRAVITY + 1`로 프레임 속도와 무관하게 건너뜀 | `07dfd9b` |
| 턱에 매달린 라라가 완만한 경사 쪽으로 이동하지 못함 (TR3 *Madubu Gorge*, (68507, -21805, 39012), 왼쪽) | 벽 방향 경사를 라라 각도의 `cosf`/`sinf`로 계산함. 벽 방향 `1`, 벽 쪽 `-3`인 경사가 `1.0000002`로 나와 기준 `1.0`을 넘음. 보는 방향에 따라 달라짐 | 정수에 대한 기준이라도 실수로 계산한 값과 비교하면 정수 위가 아니라 사이에 둘 것(`1.5`). 세 게임의 레벨에서 이동 거리가 늘어나기만 함 | `0a383f0` |
| 열린 문의 문간에서 저장한 게임을 불러오면 라라가 하늘에서 떨어져 죽음 (TR3, 문 33번, (56562, -1024, 67418)) | 문은 닫힌 채로 만들어지며 문간 칸을 벽으로 바꿈. 불러올 때 문의 상태는 복원되지만 칸은 문의 첫 갱신 때에야 풀림. 먼저 갱신된 라라가 벽의 바닥 높이(-32512)로 옮겨졌다가 문이 칸을 풀면 거기서 떨어짐. TR1·TR2는 박스가 없는 칸이면 라라를 되돌려 놓지만, TR3는 가파른 비탈에도 박스가 없어 되돌리지 않음 | `Door::setSaveData()`가 복원된 상태에 맞춰 칸을 바로 열거나 막음. 원작은 물체를 모두 갱신한 뒤 라라를 갱신함. 모든 문을 열린 상태로 불러오고 라라를 문간에 둔 시험: TR3 455곳 모두 튕겨 올라감 → 문 때문인 경우 0(1곳은 불러오기와 무관하게 비탈에서 내려섬), TR1 344곳과 TR2 464곳은 전후 모두 없음. 열리고 닫히는 동안 7프레임마다 저장한 문도 저장 당시 상태로 돌아옴(일부는 전환 순간 한 프레임 차이) | `0f6d49e` |
| 라라가 사다리 중간에서 멈춤 (TR3 *High Security Compound*, 92번 방) | `getFloor()`가 벽 섹터의 바닥 데이터에 있는 기울기를 `NO_FLOOR`에 더해, 손 위의 벽이 올라설 공간 없는 턱으로 보임 | 벽에는 기울기가 있어도 바닥이 없음. 가장 아래 섹터가 `NO_FLOOR`이면 `Lara::getClimbFloor()`가 `CLIMB_NO_HEIGHT`를 반환. 원작과 같고, 천장 검사는 이미 그렇게 하고 있었음 | `f438b64` |
| 낮은 통로에서 웅크린 라라가 머리 위로 올라간 문에 밀려남 (TR3 *Area 51*, 12번 방) | 문과의 충돌을 서 있는 키로 검사함 | 웅크리거나 기는 동안(`isCrouchState()`, `LARA_HEIGHT_DUCK`) 머리 위의 것은 건너뜀 | `ba09263` |
| 낮은 통로에서 기어가다 급경사에 올라가 미끄러지는 동작으로 갇힘 (TR3 *Area 51*, `--pos=132,37365,6912,58722,4`) | 100 앞의 턱 높이(127까지)만 보아 경사의 시작 부분을 통과시킴. 미끄러질 때는 선 키(762)가 필요한데 통로 높이는 512라 모든 방향이 막히고, 경사에서 벗어나지 못함 | 원작 `lara_col_all4s`·`lara_col_crawl`처럼 급한 오르막은 벽(`slopesAreWalls`, 그전에는 물속을 걸을 때만), 급한 내리막은 낭떠러지(`slopesArePits`)로 판정. `move()`와 `testCrawl()` 모두 적용 | `9703725` |

### 8.3 상태·애니메이션·트리거

| 사례 | 원인 | 유의사항 | 커밋 |
|---|---|---|---|
| TR3 집라인: 손잡이가 먼저 내려가고 라라는 허공에 몇 초 매달렸다가 출발 | TR2 번호(잡기 215, 놓기 217)를 그대로 써서, TR3에서는 215가 타는 동작(상태 70)이라 잡기 없이 매달린 채 손잡이의 잡기(65프레임)가 끝나길 기다림. 217은 웅크리기 | TR3 집라인 묶음은 TR2보다 하나 앞(잡기 214·타기 215·놓기 216, `animZiplineGrab`·`animZiplineFall`). 다른 TR2 번호를 TR3에 쓸 때도 그 레벨의 애니메이션 상태를 확인 | `c96a3be` |
| TR3 얇은 턱(앞 천장이 낮은 턱) 잡기: 몽키바 매달림 자세로 굳어 움직이지 못할 수 있음 | TR2 흔들기 번호 150을 그대로 써서, TR3에서는 150이 몽키바 매달림 상태(75)로 끝나는 느린 흔들기(155프레임)인데 75 상태를 처리하는 코드가 없었음. TR3에는 TR2의 빠른 흔들기가 없음(TRX 목록의 330은 TRX가 넣은 것) | TR3 원작(`Lara_TestHangSwingIn`): 한 칸(256) 앞 발 높이에서 바닥이 발보다 아래, 천장이 400 넘게 위, 그리고 `y - 천장 - 819 > -72`일 때만 150, 아니면 보통 잡기 96. 75 상태는 몽키바가 없으면 턱 매달림처럼 처리(`isHangState`). 150에서는 정해진 프레임에만 올라가기, 234에서는 좌우 이동도 됨. 애니메이션 번호를 TR3에 쓸 때는 `catalog_lara_anims.csv`(TRX)와 레벨 데이터로 확인 | `dbea476` |
| TR3 낮은 틈(기어가기 공간) 턱: 매달려서 앞을 눌러도 올라가지 못함, 기어가다 뒤로 내려가 매달리지도 못함 | 상태 87(매달림→웅크림)·88(기어가기→매달림)은 정의만 있고 그리로 넘어가는 코드가 없었음 | TRX `col/climb.c`·`col/crouch.c`: 87은 매달림에서 앞 또는 웅크리기, 턱이 발 위 650~850, 앞·좌우의 틈이 키−256(506) 이상, 정적 메시 없음. 앞은 일어설 높이면 보통 올라가기가 먼저. 88은 기어가기 대기에서 뒤+액션, 뒤 바닥이 768 넘게 낮고 천장·정적 메시가 막지 않을 때: 축에 맞추고 턱 끝에서 225. 302(끝 프레임)는 한 프레임 반복이라 코드가 턱을 잡음(없으면 떨어짐). 87·88 동안은 애니메이션 명령이 옮기므로 `STAND_HANG`(올라가기처럼). 87이 끝난 첫 프레임은 아직 매달림 스탠드라 `keepDucked`를 그때도 계산해야 낮은 틈에서 일어서지 않음 | `5c8ed2b` |
| TR3 웅크리거나 기어가다 멈춘 자세에서 아이템을 줍지 못함 | `checkInteraction`이 서기·물 위·밀기 준비 자세만 통과시킴. 또 아이템을 가져가는 프레임이 40으로 고정이라 40프레임(0~39)짜리 웅크려 줍기(291)에서는 가져가지 못했을 것 | TRX `objects/general/pickup.c`: 같은 상자(±256, z −256..100)로 판단. 원작은 기어가기 대기에서 액션이면 먼저 웅크리고(상태 71) 웅크려 줍기(291), 가져가는 프레임은 20(기어가며 줍기 292도 20). 판단 코드 앞의 조건만 보고 "된다"고 하지 말고 실제로 주워 봄(하네스: 아이템 앞에 놓고 입력 주입) | `ecc0ab1` |
| TR3 몽키 스윙(천장 매달려 이동) | `controller.h`에서 `FloorData::MONKEY`가 무시되고 있었고, `STATE_MONKEY_HANG`(75)이 얇은 턱 스윙인과 공용이며, `getStateAir`가 앞 벽이 없을 때 조기 반환함 | `FloorData::MONKEY`를 `FloorInfo::monkey`로 파싱(`sBelow`·`sAbove` 모두); 얇은 턱 매달림(`isHangState`: `!onMonkey`)과 천장 몽키 스윙(`inMonkey()`) 분리; `c.side != Collision::FRONT`여도 `testMonkeyGrab()` 실행; 높이는 234번 0프레임 `box.min().y` 기반 `ceiling + getMonkeyHangOffset()`에 맞춤; 낙하 시 `canSetState(STATE_FALL)` 확인 후 `ANIM_FALL_HANG` 폴백 | `6cf4e41` |
| TR3 몽키 스윙: 카메라가 라라 바로 뒤에 붙어 주변이 보이지 않음 | 카메라는 라라 키의 3/4 지점에서 256 위를 바라봄. 손이 천장에 닿아 있으면 이 점이 천장 속이 되어, 거기서 뒤로 물러나는 거리가 잘림: 설정값 1536 중 837(중간값). 거리만 늘려서는 변화 없음 | `Lara::isUnderCeiling()`인 동안 `Camera::getViewPoint()`가 256을 더하지 않음(원작의 추적 카메라에는 이 값이 없음). 옆 이동과 회전은 10° 아래에서 봄. 15개 레벨 1,320곳에서 잡기·대기·전진·옆 이동·회전·놓기 시험(거리 중간값): 대기 626 → 1528, 전진 796 → 1574, 옆 이동 965 → 1535, 회전 964 → 1534, 카메라가 벽 속에 들어간 경우 없음. 따르지 않은 점: 원작은 대기 때 60°, 전진 때 10° 위에서 보는데, 천장에 막혀 카메라가 다시 가까워짐 | `a457f57` |
| TR3 비상등이 흰빛으로 깜박이기만 하고 소리, 경광등, 회전하는 빛이 없음(*Crash Site*, (52736, -256, 50688)의 스위치). 다른 TR3 조명도 종류가 뒤바뀜 | `DynamicLight`가 추측으로 만들어짐: `LIGHT_1`은 단순 점멸, `LIGHT_2`(깜박이는 전등)와 `LIGHT_4`(맥동하는 주황색 빛)가 서로 바뀌고 `LIGHT_5`는 붉은빛. `getModelIndex()`가 이 물체들의 모델을 모두 숨김 | 원작의 `objlight.cpp`대로 구현. `LIGHT_1`은 프레임당 16° 회전하고 32프레임마다 경보음(208번)을 내며, 비추는 벽과 등 주변을 밝힘. 방 하나에는 동적 빛이 하나만 보이므로 벽의 빛이 우선. 모델은 이 등만 보임. *Area 51*에서는 레이저에 닿을 때(`SecurityLaser::triggerSecurityAlarm()`) 켜지고 1,800프레임 뒤 꺼짐. `LIGHT_2`, `LIGHT_4`, `LIGHT_5`(64프레임 중 3프레임 흰빛)도 원작대로. 13개 레벨에 놓인 조명 전부 확인 | `2d8e43d` |
| TR3 *Crash Site*: 랩터 생성기가 움직이지 않는 랩터 한 마리만 내보내고 멈춤 | `activate()` 전에 랩터를 활성 상태로 표시해 활성화가 무시되었고, 그 랩터가 계속 빈자리로 취급됨. 트리거의 타이머는 여기서 내보낼 랩터 수인데 초 단위 시간으로 줄어듦 | `activate()` 전에 목록에서 뺄 것(`deactivate(true)`). 타이머가 개수인 객체에서는 `isActive()`를 부르지 말 것. 이전 세이브에서 이미 소진된 생성기는 그대로임 | `0b9d728` |
| TR3 *Madubu Gorge*: 급류에 빠지면 라라 몸에 불이 붙음 | 급류 바닥도 용암 기능을 쓰고, 실제 효과는 레벨 스크립트가 정함(tomb3의 `GF_DeathTile`: 용암·급류·전기) | `RAPIDS`에서는 `TR::Level::getDeathTile()`이 `HIT_RAPIDS`를 돌려줌(탈것 모델의 25번 애니메이션). 불투명한 수면에 라라가 다 가려져서 원작의 384 대신 128만 가라앉힘. `NEVADA`, `OFFICE`, `AREA51`에서는 `HIT_ELECTRIC`을 돌려주며 전기 울타리도 이것을 씀(`electric_fx.h`). `HIT_LIGHTNING`은 때린 객체를 무조건 TR1의 `Lightning`으로 여겨 울타리의 엉뚱한 메모리를 읽었으므로 이제 종류를 확인함 | - |
| TR3 *Madubu Gorge*: 급류와 잔잔한 물 사이에 용암 띠가 보임(물 품질 높음) | 바닥에 용암 기능이 있는 물 섹터는 모두 수면을 용암으로 그리는데(`initLava`) 급류 바닥도 같은 기능을 씀 | `getDeathTile()`을 `TR::Level`로 옮기고, 죽는 바닥이 용암이 아닌 레벨에서는 `isLavaFloor`가 false. `RAPIDS`의 물방 11곳이 해당했고 TR3의 다른 레벨에는 없음 | - |
| TR3 도마뱀 인간(`RAPIDS`, `TRIBOSS`)이 라라 아래에서 맴돌고 가스가 체력을 깎음 | `LizardMan`의 단차가 걷는 적의 값(256)이고 오르기가 없었음. 원작은 단차 1024에 `CreatureVault`를 쓰고, 가스는 350 안에서 틱마다 독을 4 더하는 불꽃임 | `stepHeight`/`dropHeight` 1024, 애니메이션 27..30으로 `vaultTo`. `LizardMan::Cloud`가 20틱 날아가며 `addPoison`을 부름. `aimGas`가 제자리에서 라라 쪽으로 돌림(`turn()`은 속도가 0이면 돌지 않아 가스가 빗나갔음). 독이 256이면 가스를 쓰지 않으나, 라라의 박스가 적에게 막힌 곳이면 계속 씀(`canGas`) | - |
| TR3 `TRIBOSS`: 푸나가 소환한 도마뱀 인간이 멈춰 있음 | `summonLizardMan`이 `activate()` 전에 `flags.state`를 활성으로 두어 `activate()`가 바로 돌아가고, 활성 컨트롤러 목록에 들어가지 못했음. `flags.active`도 없었는데, 이것이 없으면 `Character::update`가 아무것도 움직이지 않음. 소환 여부는 세이브에 남지 않는 static에 있었음 | `activate()` 전에는 `flags.active`만 설정. 푸나는 도마뱀 자체의 상태로 소환 여부를 판단하므로 불러온 뒤에도 맞음 | - |
| TR3 `TRIBOSS`: 도마뱀 인간이 구덩이에서 제자리를 달리고 푸나가 계속 보호막 뒤에 머묾 | 가장자리 바닥이 대각선으로 나뉘어 한쪽 절반이 아래 방으로 뚫려 있음. 섹터의 박스는 양쪽을 모두 덮지만 아래 섹터에는 박스가 없어, `Enemy::canEnter`가 뚫린 절반으로 걸어가게 했고 생물이 빠져 아무 데도 못 감(시험 45초에 4회와 5회 추락, 수정 후 0회) | 아래 섹터에 박스가 없으면 `getFloorInfo`가 뚫린 절반에 `FloorInfo::hole`을 표시하고(`isSplitPortal`), `canEnter`가 땅을 걷는 생물을 막음. 이미 빠진 채 저장된 게임에서는 그대로 구덩이에 있으며 가장자리에서 쏘아 죽일 수 있음 | `64b7cbd` |
| TR3 `TRIBOSS`: 불러온 뒤 라라가 다가갈 때까지 푸나가 공격하지 않고, 보호막을 쏘아도 표시가 없음 | 원작은 `bossdata`를 저장하지만 여기서는 `attackFlag`와 횟수가 사라졌음. `hit()`는 도탄만 만들었는데 원작은 맞은 곳 옆의 `TribeBossShield` 점을 밝힘 | `getSaveData`가 전투 상태를 `extra.monkey`에 저장. `Character::onDeflect`가 튕겨 낸 총알이 맞은 점을 받아 `Puna::lightShield`가 그 점과 주변 네 점을 밝히고(센 무기일수록 밝게) `renderShield`가 그림. 권총은 원작처럼 옅고 짧음. 푸나는 피를 흘리지 않음 | `57aca19` |
| TR3 `TRIBOSS`: 푸나의 번개가 원작처럼 뚜렷하지 않고 흐릿함 | 흐린 연기 스프라이트 32개를 한 줄로 늘어놓았음. 원작의 `TriggerElectricBeam`은 8~24마디의 단색 띠 두 줄을 전기 점으로 꺾어 그리고, 마디마다 밝기가 무작위이며 틱마다 새로 만듦 | `Puna::setBeam`이 AI 틱에서 띠를 만들고 `renderBeam`이 `addDynQuadFX`로 그림. 소환 번개는 폭이 절반이고 손(14번 관절)에서 시작함. 가면의 전기(`TriggerTribeBossHeadElectricity`)는 라라의 감전과 함께 쓰는 `ElectricFX::addArc`로 그림. 띠의 검은 점은 llvmpipe에서만 보임(모든 꼭짓점의 텍스처 좌표가 같을 때의 비등방 필터) | `affc2e2` |
| TR3 `ANTARC`: 라라가 보트에 타지 못함 | `mountBoat`가 TR2의 `LARA_BOAT` 모델을 찾았는데 TR3 레벨에는 없음. TR3는 레벨의 탈것 애니메이션을 모두 슬롯 11(`LARA_UPV`)에 둠 | TR3에서는 `LARA_UPV` 사용. `SpeedBoat::isRubber`가 `boat.cpp`의 속도(110, 느림 36, 빠름 185)를 쓰고 프로펠러(메시 2)를 돌림 | - |
| TR3 `ANTARC`: 보트가 비스듬한 얼음벽을 뚫고 바닥으로 가라앉음 | `Level::getSector`가 칸의 기본 높이로 아래 방에 내려갔음. 삼각형으로 나뉜 칸에서는 그 높이가 물로 열린 쪽 절반보다 높을 수 있음. 물보다 5 위에 있는 보트가 벽 위치가 다른 물속 방으로 들어감 | `getSectorMaxFloor`와 `getSectorMinCeiling`(원작의 `GetMaximumFloor`, `GetMinimumCeiling`), TR3에만 적용. 21개 레벨의 약 3,800만 지점을 비교해 5만 2천 지점이 달라졌고 더 나빠진 지점은 없음 | - |
| TR3: 카약에서 저장하면 불러온 뒤 라라가 익사 | 탑승 상태를 저장하지 않아 카약 자리에 서 있는 상태로 놓임 | 라라 저장 데이터의 `spec.kayak`에 엔티티 번호 + 1을 저장(이전 세이브는 0)하고 속도 칸에 카약의 속도·낙하·회전을 저장. 모든 아이템을 읽은 뒤 `Lara::restoreKayak`이 다시 태움. 다른 탈것은 불러오면 여전히 그 자리에 서 있음 | - |
| TR3: 가시는 카약에 피해가 없고 고드름은 즉사 수준이며 악어가 카약의 라라를 묾 | 함정이 라라가 그 자리에 서 있는 것처럼 검사함. 원작은 `KayakToBaddieCollision`만 적용 | 카약에서는 `touchLara`가 아무것도 찾지 않고(`inKayak`), `Kayak::hitTraps`가 선체 상자와 그 둘레 256으로 틱마다 5를 깎음. `Alligator`는 닿았을 때만 한 번 물 때마다 한 번 피해를 주고, 탈것에 탄 라라는 물지 않음 | - |
| TR3: 트리거 전까지 숨어 있어야 할 크리스탈과 가시가 처음부터 있음 | 생성자가 부르는 `activate()`가 `flags.invisible`을 지움 | 플래그를 되돌리고, 비트가 모두 켜지면 `update`가 나타나게 함(`flags.unused`: 크리스탈이 이미 나타남) | - |
| TR3 *Madubu Gorge*: `KILL_ALL_TRIGGERS`가 아무 일도 안 함 | 빈 객체였음 | `KillAllTriggers`: 활성화된 적은 없애고 폭포, 불길, 칼날, 다트 발사기는 끔. `RAPIDS`와 `TRIBOSS`에만 적용(`TRIBOSS`에서는 지진도 끝냄). `SHORE`, `TEMPLE`에도 있으나 원작은 활성 아이템을 모두 없애므로 시험 전까지 적용하지 않음 | - |
| TR3: 보너스 레벨 `STPAUL`로 이어지지 않고, 그 레벨을 끝내면 게임이 멈춤 | `loadNextLevel()`이 마지막 레벨 `CHAMBER`에서 항상 타이틀로, `STPAUL`에서는 `level.id + 1`인 TR4 타이틀로 넘어감. 끝낸 레벨의 비밀도 남지 않았음: `saveGame(..., updateStats)`가 레벨 번호만 기록 | `isBonusLevelOpen()`이 레벨 시작 슬롯들의 비밀을 합산하며, 원작(`GameStats`)처럼 하나까지는 놓쳐도 됨. `STPAUL`은 타이틀로 감. 레벨 시작은 슬롯의 통계를 읽지 않으므로 다시 플레이할 때 되살아나지 않고, 레벨을 끝내면 새 값으로 바뀜. 하네스로 전체 레벨을 이어서 실행: 비밀 60개와 59개는 `STPAUL`, 58개는 타이틀로 가며 게임을 다시 켜도 같음 | `5a0cb50` |
| TR3 *Thames Wharf*: 물속 통로의 프로펠러(`--pos=76,26088,-568,54585`)가 느려지지 않음 | 앞쪽 통로(76번 방)의 일회성 트리거가 끄는 구조. 원작 `PropellerControl`은 `IFL_INVISIBLE`이 있으면 끄는데, 그 이름은 원작에서 일회성 플래그를 뜻함. `TR3Fan`은 다른 플래그인 `flags.invisible`을 검사 | TR2의 `TrapPropeller`처럼 `flags.once`를 검사. 꺼진 뒤에도 이 둘은 3/8 속도로 계속 돌지만(상태 1의 애니메이션이 반복됨) 해가 없고, `TOWER`와 `CHAMBER`의 것은 완전히 멈춤 | `b932791` |
| TR3 *Thames Wharf*: 청소 로봇과 옮기는 중인 블록이 서로 통과함 | 움직이는 블록은 자기 자리의 바닥을 낮추므로 로봇에게 빈 칸으로 보임. 원작은 블록과 로봇이 쓰는 칸을 `FLOOR_INFO::stopper`로 표시함 | `Controller::isTaken()`이 블록과 로봇이 쓰는 칸(`isTaking`)을 위치로 판단하므로 따로 저장할 것이 없음. `Block::doMove()`와 `CleanerRobot::isFree()`가 이를 검사 | `ca7027e` |
| TR3 *Thames Wharf*: 유리 덮개 너머로 버튼이 눌림(70번 방, 덮개 79 아래의 버튼 78) | 움직이는 장식물(`ANIMATING_1`~`6`)에 충돌이 없었음. 원작은 `ObjectCollision`을 씀 | `AnimatingObject::isCollider()`와 `Lara::pushOutOf()`. 원작처럼 라라와 장식물의 높이를 비교하므로, 머리 위로 열린 덮개는 막지 않음 | `565ba54` |
| TR3: 라라의 발소리가 거의 들리지 않음 | TR1용 음량 곡선은 작은 소리일수록 더 많이 줄임(효과음 15/20에서 발소리는 원작보다 8dB, 진흙은 15dB 작음). 거리도 카메라에서부터 8칸을 기준으로 줄였음 | `Sound::TR3`: `getGain()`은 원작의 `CalcVolume`(바닥에서 최대까지 24dB, 끝부분은 서서히 사라지게 함), `getFallOff()`는 원작 `SoundEffect`의 거리 감쇠로 소리마다의 범위를 쓰고 카메라 앞쪽 지점에서 들음 | `23a927e` |
| TR3 *Madubu Gorge*: 노를 저어도 카약에 속도가 안 붙고 급류에도 거의 안 떠내려감 | `updateKayak`이 애니메이션 프레임을 자기 자신과 비교해 노 젓기가 한 번도 인정되지 않음. `applyCurrent`는 싱크 속도에 64를 곱했는데 원작은 1024. 속도가 붙자 카약이 벽에 파고들고 바닥 없는 섹터의 높이로 튀어 오름(중심점만 검사). 라라가 앉은 높이가 바닥 높이와 같아지면 즉사 바닥 판정이 남 | `Kayak::trackFrame`/`passedFrame`이 두 업데이트 사이의 프레임을 기억하고, 노 젓기와 조향은 tomb3의 `KayakUserInput`을 따름. `Kayak::step`은 `KayakToBackground`를 옮긴 것으로 선체 8점을 검사해 `doShift`로 벽에서 밀어냄. 카약에서는 `checkTrigger`가 즉사 바닥을 건너뜀. 노는 `LARA_UPV` 모델의 오른손에 붙어 있어, `Kayak::paddle`인 동안 `Lara::render`가 라라의 손 대신 그 손을 그리고 다리를 숨김 | - |
| TR3 *Madubu Gorge*: 노에 날이 없고 자루만 보임 | 날은 투명 텍스처로 오려낸 면임. 라라 몸에는 그런 면이 없어 투명 단계에서 라라를 통째로 건너뛰었고, 손에 든 것까지 함께 빠짐 | 어떤 단계에서 그릴 것이 있는지는 자기 모델의 형상이 아니라 `Controller::hasGeometry()`로 확인할 것. 모델과 `layers` 말고 따로 그리는 것은 재정의에 추가(`Lara::hasGeometry`) | `a2c358b` |
| TR3 *Madubu Gorge*: 카약으로 급류에서 떨어져도 체력이 줄지 않음 | `Kayak::step`이 `trueWater`를 요구했으나, 급류는 대부분 물 방이 아니라 물 그림을 입힌 바닥임. 원작 `KayakControl`은 어떤 표면이든 받음 | 물과 바닥 모두 (낙하 속도 - 160) * 8. 물결만 진짜 물에서 만듦. 벽에 부딪히면 속도만 줄고 체력은 그대로인 것이 원작 동작임 | `8f3a4ef` |
| TR3 *Madubu Gorge*: 천장에서 웅덩이로 떨어지는 물줄기에 물보라가 없음 | `WATERFALL` 아이템이 아니라 방의 면으로 된 물줄기임. 원작은 아이템에서만 물안개를 만들므로 원작에도 없음. `RapidsMist`는 웅덩이 수면을 제외하므로 물줄기 아래쪽 변이 물가로 처리되었음. 이런 변이 방 7곳에 52개 | `addPoolCrests`가 폭포 아래의 웅덩이를 찾아(`isOverPool`) 그 변을 물마루로 바꿈: 얇은 띠와 면마다 물보라 4개, 반투명 폭포는 양쪽으로 퍼짐. 어두운 방에서 보이지 않아 밝기에 하한을 둠(`RAPIDS_POOL_LIGHT`). 폭포 뒤의 벽에 잘리지 않도록 물보라는 화면 위치를 유지한 채 시점 쪽으로 당겨 그림. `updateDrops`가 그 변을 따라 수면 시뮬레이션에 물방울을 떨어뜨려 물결이 웅덩이로 퍼짐(틱마다 최대 4개, 10섹터 안의 폭포만). 물 품질 높음에서만 동작 | `a9587a2` |
| TR3 *Madubu Gorge*: 같은 방의 물기둥이 줄무늬 없이 회색 안개처럼 보임 | `initAcross`는 폭포의 가로 위치(`Point::across`)를 모든 면의 변에 맞춰 구함. 기둥은 면이 한 바퀴 이어져 각 점이 양쪽으로 당겨지므로 어디서나 같은 값이 됨 | 맞춘 폭이 실제의 절반보다 작은 폭포(이 기둥은 0.24, 나머지는 0.95 이상)는 비스듬한 투영 x + 0.75 z를 씀. 정점에 담을 수 있는 값이 65534까지라 폭포의 한 점을 기준으로 함. 반투명 폭포의 아래쪽은 밝기에 하한을 두고(`RAPIDS_POOL_FALL`) 위쪽은 이어지는 물의 밝기를 유지 | `a9587a2` |
| TR3 랩터·콤피가 죽음 첫 프레임에서 멈춤 | `getStateDeath`가 `state == STATE_DEATH`로 판정했지만 레벨 데이터의 죽음 애니메이션은 다른 상태값(콤피 6번은 0, 랩터 9·10번)이라 매 프레임 죽음 애니메이션을 다시 시작함. 원작은 `current_anim_state`를 직접 지정 | **애니메이션 번호**로 판정(`Cobra`와 같음). 상태값에 기대기 전에 레벨별로 적의 죽음 애니메이션 상태를 덤프해 확인(나머지 TR3 적은 일치 확인) | `9639ab3`, `4b669f0` |
| TR3 생물이 약 30배 느리게 회전(라라를 지나쳐 달리거나 맴돎) | 원작 `maximum_turn`은 TR 각도 단위의 프레임당 값(`546` = 프레임당 3°), `turn()`은 초당 라디안 | 프레임당 각도에 30을 곱함(`N * DEG2RAD * 30`) | `3c71565` |
| TR3 랩터가 지나갈 수 없는 틈으로 계속 달림 | 원작 추적에 대안 없음 | 선택 기능 `Enemy::detours`: 3초간 경유점에 가까워지지 못하면 같은 zone에서 2048~8192 떨어지고 라라에게서 더 먼, 막힌 박스를 지나지 않는 박스로 최대 5초 우회 | `e659ec3` |
| 랩터가 모두 죽은 뒤 TR3 병사에서 비정상 종료 | `ArmySMG::chooseTarget`이 대상을 반환하지 않음 | 라라를 대상으로 두되 병사가 라라에게 맞기 전까지는 공격하지 않음(`hasEnemy`), 원작 `ArmySMGControl`과 같음 | `3259e95` |
| TR3 T-Rex가 라라 앞에서 끝없이 킁킁댐 | 루프 첫 프레임에 정한 다음 동작을 이후 프레임에서 상태를 반환해 덮어씀 | 원작처럼 루프 동안 정한 동작 유지(`sniffNext`) | `159c269` |
| TR3 라라가 풀밭에서 자갈 소리로 걷고 기본 발소리가 없음 | 발걸음 사운드 명령(`SFX_LARA_FEET`, 0)을 순서가 어긋난 재질 표의 소리로 바꿔치기했고(풀 → 290 자갈), 발걸음 이펙트 32는 무시함 | `AddFootprint`처럼 기본 발소리는 그대로 두고, 이펙트 32에서 발 아래 바닥의 `288 + footsounds[재질]`을 재생(`0x4000` = 왼발), 재질 5·6·9·11은 소리 없음. 사운드 번호는 tomb3 `sound.h`로 확인 | `3d49a20` |
| TR3 음악 트리거 위에서 움직일 때마다 짧은 음악("빠밤")이 다시 나옴 | TR2·TR3는 트리거 비트가 하나라도 켜져 있으면 트랙을 재생해, 곡이 끝나 배경음으로 돌아가면 트리거가 다시 시작함 | TR3 `TriggerNormalCDTrack`: 트랙 플래그에 트리거의 코드 비트(one-shot 포함)가 모두 있으면 트리거 종류와 상관없이 건너뜀. 배경음 트랙은 따로 처리 | `71650ec` |
| TR3 *Coastal Village* 가시 구덩이가 위험하지 않음 | 바닥 가시가 활성화 비트가 모두 켜졌을 때만 움직임. 레벨이 켜진 채로 시작해 로드 시 반전 상태(비트 없음)가 되므로, 첫 프레임에 머물러 구덩이 바닥 밑에 묻혀 있었음 | `SpikeControl`이 `TriggerActive`를 쓰듯 `isActive()`로 판단. 활성화 비트를 `ACTIVE`와 직접 비교하지 말 것(가시 애니메이션은 한 번 솟고 마지막 프레임에 머묾) | `e4ab8e9` |
| TR3 Crash Site 어두운 랩터 굴에 검은 방패가 서 있음 | 랩터 출현 지점은 레벨에 자리표시 모델이 있는데, 원작은 그리지 않음(`DrawDummyItem`). 말벌 출현 지점, 지진도 같음 | 이런 객체를 `TR::Entity::isDummy`에 모아(다트 발사기 포함) `renderEntity`에서 건너뜀. 객체마다 `render`를 재정의하지 말 것 | `d340336` |
| TR3 *Crash Site*: 열쇠를 얻은 뒤 스위치 3개 방에 갇힘 | 문을 닫은 일회성 트리거가 스위치에 대해서도 문을 소진시킴(`flags.once`) | TR3는 객체의 일회성 스위치와 안티트리거를 따로 소진: `Controller::onceSpent`(`ONCE_SWITCH`, `ONCE_ANTI`). 나머지 트리거는 `flags.once` | `0aa183f` |
| TR3 *Crash Site*: 출구 벽이 부서지지 않음 | 폭발이 벽(과 매달린 랩터)을 활성 객체 목록(`Controller::first`)에서 찾았는데, 깨지지 않은 창문은 활성 상태가 아님 | 비활성으로 기다리는 객체는 레벨의 엔티티(`entitiesBaseCount`)에서 찾을 것 | `499451e` |
| TR3: 고정 대포에서 내릴 수 없음 | 내리는 애니메이션이 타는 애니메이션으로 이어져 `animation.isEnded`가 잡히지 않음 | 다음 애니메이션이 있으면 `isEnded`와 함께 상태를 벗어났는지(`STATE_GETOFF`)도 검사 | `499451e` |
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
| TR3 *Coastal Village* 가시 구덩이 바퀴를 돌리면 선반이 닫히는 장면이 한 프레임만 보임 | 바퀴가 돌기 시작할 때 라라의 특수 애니메이션 중에 트리거를 발동. 카메라는 트리거를 매 프레임 다시 검사하지 않으면 `FOLLOW`로 돌아가는데, 특수 애니메이션 중에는 검사하지 않음 | 바퀴가 다 돌고 라라가 다시 선 뒤 일반 스위치처럼 발동(원작 `LaraAboveWater`는 특수 애니메이션 중 트리거를 검사하지 않고, `SwitchTrigger`는 스위치가 멈출 때까지 기다림) | `b2cf9dd` |
| TR2 에어록: 바퀴만 먼저 뒤로 빠지고 바퀴 없는 문짝이 라라가 손을 뗄 때까지 남음 | TR2 에어록과 TR3 바퀴가 한 타입(`WHEEL_KNOB`)이라 TR3 수정이 에어록 문까지 늦춤 | 원작처럼 두 타입으로 분리: `AIRLOCK_SWITCH`(`O_SWITCH_TYPE_AIRLOCK`, 바퀴가 첫 상태를 벗어날 때 발동)와 `WHEEL_SWITCH`(`O_SWITCH_TYPE_WHEEL`, 일반 스위치처럼 발동). 공유 타입이 원작에서 어떤 오브젝트인지 TRX로 확인할 것 | `874dd4e` |
| 불이 바닥 너머나 라라 머리 위 멀리서 피해를 줌 (TR3 *Coastal Village* 선반 아래 바닥 불) | 라라 몸 상자에 구(또는 솟는 불꽃)를 충돌 검사 | 모든 불이 `Controller::nearPoint`(원작 `Lara_IsNearItem`) 사용: 가로 거리, 그리고 불이 라라 상자 위끝~발밑 100 사이. 피해·점화는 원작 수치로 프레임 단위(TRX `flame.c`, `missile.c`, `ember.c`) | |
| TR2 열쇠가 구멍 옆으로 어긋나 보임 (*Wreck of the Maria Doria*, 아래로 58, 벽 앞으로 95) | `KeyItemInv::updatePose()`는 관절 계산이 끝났다는 표시로 `Core::stats.frame`을 적는데, `2fe0167`부터 `updateJoints()`는 `Core::stats.frameIndex`를 비교함. 그래서 다시 계산하며 인벤토리 모델의 프레임이 더해짐 | `jointsFrame`에 `stats.frameIndex`를 적음. `joints`를 직접 채우는 코드는 모두 이래야 함. 열쇠 모델이 있는 TR2 구멍 30곳이 모두 어긋났고, 지금은 `initPose()`의 위치와 일치 | `b86d448` |
| TR3 급류와 폭포가 갈라진 돌처럼 보이고 면을 따라 검은 점선이 생김 | 노멀맵(표면 요철)은 텍스처에서 만들어짐. 물의 어두운 줄무늬가 홈이 되고, 텍스처 가장자리에서 요철이 두드러짐 | `renderRoomGeometry`가 TR3의 애니메이션 면을 요철 0으로 그림. TR1·TR2는 그대로 | `2904aa7` |
| TR3 *Area 51*, *High Security Compound*의 보안 레이저가 보이지 않은 채 피해를 줌 | 스프라이트 엔티티라 `render`가 호출되지 않았고, 광선은 벽 앞의 마지막 온전한 걸음에서 끝남 | 레벨이 아이템과 따로 `SecurityLaser::renderBeams()`를 부름(가산, `transp` 2). `traceBeamEnd()`는 걸음을 절반씩 줄여 벽까지 닿으며 피해 판정에도 쓰임. 일부는 편집기 표시용 검은 화살표 모델이 있어 `render`는 비워 둠. 트리거의 시간이 광선 수이므로 `--activate`로는 하나만 나옴 | `51a414f` |
| TR3 *Area 51*의 녹색 광선이 높은 단 앞에서 끊기고 다른 하나는 보이지 않는데, 단 가장자리에서는 걸림 (`--pos=75,18623,5120,52244,77 --activate=130,131`) | 광선 높이가 바닥과 똑같음(4864). `isBlocked()`는 `y >= 바닥`이면 막힌 것으로 보므로 단 앞에서 끝나거나, 그런 바닥에서 시작하면 길이가 0이 됨. 닿는 판정은 광선 둘레 24까지라 끊긴 끝이 단 위의 라라에 닿음 | `SecurityLaser::isBeamBlocked()`: 바닥이 광선보다 높거나 천장이 더 낮을 때만 막음(원작 `zLOS`·`xLOS`). `getBeam()`은 `LaraOnLOS`처럼 두께 없이, 라라 상자의 위아래 사이를 지날 때만 닿은 것으로 봄(상자의 가로세로는 보는 방향의 사분면에 따라 맞바꿈). 달릴 때는 발이 바닥의 광선보다 위에 있고, 걸을 때는 닿음. 광선은 원작처럼 라라에서 끝남 | `c1bb156` |
| TR3 *Area 51*의 로켓이 발사 뒤에도 발사대 위 공중에 떠 있음(50번 방). 발사 도중 저장한 게임을 불러오면 그 높이에서 다시 점화됨 | `Area51Rocket`이 끝에 `deactivate()`만 불러서 계속 그려짐. 발사 진행 상태는 저장되지 않음 | 끝날 때 `flags.invisible`을 켬(원작의 `KillItem`, 제 높이에서 멈추고 약 4초 뒤). 발사 후 저장한 게임은 `setSaveData()`에서도 켬. `getSaveData()`는 타이머·폭발 반경·속도와 두 플래그를 `extra.ride`에 저장. 발사 재현: `--pos=75,13700,4864,54350,90 --activate=70` (x가 14336보다 크면 어디서든 폭발에 죽음) | `7a79ef8` |
| TR3 박쥐 떼(*Madubu Gorge*, *Aldwych*, *All Hallows*)가 보이지 않음 | 출현 지점에 모델이 없어 `renderEntity`가 건너뜀. 나는 속도도 4배 빨랐음 | 레벨이 `BatSwarm::renderBats()`를 부름(`transp` 1): `MISC_SPRITES` 12번 스프라이트로 몸통과 퍼덕이는 날개 둘. 30Hz 틱으로 움직이고 그 사이를 보간하며, 틱마다 `speed`의 4분의 1만큼 이동. 모델도 스프라이트도 없는 객체는 레벨이 직접 그려야 함 | `cae8f05` |
| TR3 *Aldwych*: 잠수부가 공중에 떠 있음 | 이 레벨의 `TR3_FAN`은 단 위에 앉은 잠수부로, 팬이 "느려질" 때 뛰어내림. 애니메이션이 공중에서 끝남 | `TR3Fan::hideDiver()`가 마지막 프레임에 숨김. 이전에 저장한 게임을 위해 `setSaveData()`에서도 호출 | `534f25c` |
| TR3 *City*: 소피아가 최후의 고리가 끝나기 전에 사라지고, 레벨에 자리표시 모델이 서 있음 | 죽음 애니메이션의 제거 명령이 바로 실행됨. `ELECTRIC_FILER`에는 자리표시 모델이 있음 | `BossTR3::deactivate()`가 `exploded` 전에는 그 명령을 무시하고, 끝나면 고리·구체·광선을 지움(`onExploded()`). `ELECTRIC_FILER`는 `isDummy`에 추가 | `c698f1c` |
| TR3 수중 추진기: 거품과 물안개가 너무 크고 물속에서 산소가 다시 참 | 거품을 스프라이트 원래 크기로 그림. 탈것에 타면 모두 산소를 채웠음 | `Bubble::render()`가 6~12에서 4.2초 동안 3.5배로 키움(TR3만), 물안개는 절반 크기. `HYDRO_PROPELLER`에서는 산소를 채우지 않고, 탈것에서는 무기와 조명탄을 쓸 수 없음(`inVehicle()`) | `56f4d7e` |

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
| 얕은 물로 들어간 적이 라라를 포기하고 갇힘 (TR3 Crash Site 늪) | 박스를 발 위치, 즉 물 방 안에서 읽었고 물 방 박스는 주변 땅과 따로 떨어진 zone | `Creature_Animate`처럼 **몸 윗부분**(`pos.y + bounds.min.y`) 섹터를 `roomAbove`를 따라 올라가며 읽음(`Enemy::bodyBox`). 단, 물 방에서만 올라감(다음 행 참고). 대각선으로 반만 열린 천장 포털도 올라감: 한 점만 보면 대각선을 따라 달리는 T-Rex가 땅·물 zone을 번갈아 잡아 늪 가장자리에 멈춤 | `666a90f` |
| TR3 Crash Site의 T-Rex가 블록 위(섹터 34304, 62976)에서 영원히 제자리걸음 | 마른 땅에서도 몸 윗부분의 박스를 썼음. 머리가 반만 열린 천장을 지나 위쪽 방의 막힌 모서리(박스 1개짜리 zone)에 닿아, 주변 섹터가 모두 막히고 라라는 다른 zone이 됨. 그 zone에는 다른 박스가 없어 우회 로직으로도 풀리지 않음 | **물 방**에서만 위쪽 박스로 올라감. 달리는 애니메이션인데 움직이지 않는 적은 먼저 `box`, `zone`, 라라의 zone을 기록해 볼 것 | `eecc1c5` |
| TR3 Crash Site의 얕은 물속 랩터가 물가에 부딪히며 제자리걸음하고 나오지 못함 | 앞 칸을 물 방 안에서만 검사했음. 물 방은 벽으로 끝나지만 땅은 그 위쪽 방에서 이어지므로, 경로는 물가로 나가라고 하는데 `clipByBox()`/`canEnter()`가 막음 | 물 방에서 막혔을 때만 몸 윗부분이 있는 방도 검사하고, 바닥이 한 걸음 높이 이내이며 사이에 닫힌 문이 없을 때 통과(`Enemy::getWadeFloor`). [검토한 사례](#얕은-물을-걷는-적-검토한-사례) 참고 | `56d561d` |
| 수정 전후 비교 결과가 뒤바뀜 | 고정 시드 난수라 다른 적의 행동이 바뀌면 난수 소비 순서가 바뀜 | 대조 실험은 방해하는 적을 치우고 같은 조건에서 여러 번 반복 | (문 테스트) |

#### 얕은 물을 걷는 적: 검토한 사례

`getWadeFloor()`를 원작 규칙 그대로가 아니라 보조 검사로 넣은 이유입니다. 이 코드는 TR1·TR2·TR3가 함께 씁니다.

**문제 사례.** TR3 Crash Site, 물 방 52의 (45475, 1792, 71339)에 있는 랩터. 경로는 +z 방향 물가로 나갑니다. 앞 칸은 방 52에서는 벽(`NO_BOX`)이지만, 위쪽 방 50에는 한 걸음 높이 이내의 바닥이 있고 그 박스 660은 라라와 같은 zone입니다. 랩터는 매 프레임 섹터 경계에서 반지름만큼 되밀렸습니다.

**이전 수정으로 해결되지 않은 이유.** `bodyBox()`(`666a90f`, `eecc1c5`)는 적이 *지금 있는* zone을 바로잡은 것이고, *가려는* 칸의 검사는 그대로였습니다. 우회 로직(`Enemy::detours`, TR3 전용)은 작동했지만 새 경로도 대부분 같은 물가를 지났습니다.

| 방법 | 결과 | 결정 |
| :--- | :--- | :--- |
| 이동 후 `updateZone()`이 `box`/`zone`을 발밑 값으로 덮어쓰지 않게 함 | 랩터가 여전히 갇힘. 채택안에 더해도 추가 이득이 확인되지 않음 | 제외 |
| 원작처럼 항상 몸 윗부분의 방에서 검사 | 랩터는 나오지만 다른 적이 나빠짐. TR1 켄타우로스는 깊은 물에서 훨씬 위쪽 구조물로 올라갔고, TR2에서는 물길이 다리 밑으로 이어지는 곳에서 적이 새로 막힘(베니스 보트 레벨, 방 66 → 97: 위쪽 방은 그 자리에서 벽으로 끝남) | 기각 |
| **물 방을 먼저 검사하고, 막혔을 때만 위쪽 방을 검사** | 열려 있던 길은 그대로 열려 있고, 막히던 물가만 추가로 열림 | **채택** |

**보조 검사의 조건.**

* 물 방을 걷는 적에게만 적용합니다. 마른 땅과 날거나 헤엄치는 적은 그대로이므로 위 표의 T-Rex 문제가 되살아나지 않습니다.
* 바닥이 그 적의 `stepHeight`/`dropHeight` 이내여야 합니다. 깊은 물 위의 구조물로 올라가지 않게 합니다.
* 사이에 닫힌 문이 없어야 합니다(`Door::isBetween`). 길이 위쪽 방에서만 이어지는 곳에서는 물속에 선 문이 어떤 섹터도 닫지 않습니다(`emprtomb.tr2`, 방 85/86/99/100). 섹터 비교만으로는 부족해, 문틀을 가로지르는 이동도 막습니다.

**이전 코드와의 비교.** 세 게임의 레벨에서 걷는 적을 무작위 위치에 놓고(맵 전환 전후 모두) 10초씩, 두 버전을 같은 시작 조건과 난수 시드로 돌렸습니다.

| 물에서 출발 | 시험 수 | 갇힘 | 라라에게 도달 |
| :--- | ---: | :--- | :--- |
| TR1 | 526 | 3 → 3, 모든 시험이 동일 | 312 → 312 |
| TR2 | 5,973 | 89 → 89, 모든 시험이 동일 | 2,339 → 2,339 |
| TR3 | 3,556 | 235 → 212 | 2,279 → 2,304 |
| Crash Site 랩터 | 772 | 65 → 51 | 688 → 702 |
| Crash Site T-Rex | 1,097 | 28 → 25 | 746 → 760 |

물에서 출발한 시험에서 벽 속이나 잘못된 높이로 간 경우는 늘지 않았습니다. 문 736개를 양방향으로 지나는 1,472건은 닫혔을 때 모두 막혔고, 열었을 때 1,469건이 통과했습니다(나머지 3건은 조사하지 않음). 문제 사례의 세이브에서는 3번 모두 랩터가 물에서 나왔습니다.

**다루지 못한 것.** 남은 갇힘은 원인이 다르며 분석하지 않았습니다. TR1 `LEVEL4`는 시험기가 이전 코드에서도 멈춰 비교를 끝내지 못했고, 이 레벨에는 보조 검사로 열릴 물가가 없습니다. TR2 `deck`은 같은 이유로 적 한 종류를 빼고 돌렸습니다. 문과 블록이 움직이는 도중은 시험하지 않았습니다.

### 8.5 저장·로드

| 사례 | 유의사항 | 커밋 |
|---|---|---|
| 보트·집라인·스노모빌 탑승 중 세이브 | 탑승은 저장하지 않고 로드하면 내림 (TR3의 카약·광산 수레·수중 추진기는 탄 상태를 저장) | `ef7d117`, `ddc0ed9`, `7eea17e` |
| 실행 중에 생기는 객체 (넘겨받은 무장 스노모빌) | 동적 엔티티도 `getSaveData`가 참이면 저장·재생성됨. 넘겨준 쪽(운전자)은 `flags.unused` 비트로 중복 생성 방지 | `413c120` |
| 플립 상태 | 로드 시 `flipMap()`을 다시 호출함 → 플립에 걸린 처리도 로드 때 실행됨을 이용 | `272f246` |
| TR1·TR2 세이브 충돌 | 게임별 폴더(`tr1/`, `tr2/`)에 저장 | `711fd13` |
| 세이브로 상태 분석 | 레벨 원래 엔티티의 `SaveEntity`는 x·y·z·회전·방·flags를 레벨 파일 값과 **XOR**해 저장(`getSaveData`). 동적 생성 엔티티(다트 등)는 그대로 저장 | - |
| 불러온 뒤 적이 라라에게 오지 않음 | `targetBox`는 저장되지만 `path`는 저장되지 않음 → 경로가 없고 목표 박스가 있으면 다시 찾음 | `dd81120` |
| Windows에서 공격하는 적이 경로를 따라가지 않고 벽으로 달림(TR3 `SEWER`: 펑크 58이 70144,1024,32870에 멈춰 `AI_AMBUSH` 67에 가지 못함. 그곳의 heavy 트리거가 플립맵 2를 켜야 28번 방의 `FLIPOFF` 2가 작동하므로, 플립된 방인 86번 방의 승차권 게이트가 열린 채로 남음) | `Enemy::think()`의 지역 변수 `int box`가 멤버를 가렸고 `MOOD_ATTACK`에서는 값이 없었음. MSVC 빌드에서는 이전 틱의 목표 박스가 남아 `box == targetBox`가 참이 되고 웨이포인트가 목표 자체가 됨. clang·gcc 빌드에서는 나타나지 않았고 UBSan도 알리지 않음. → 지역 변수는 `newBox`, `box`는 멤버. 56개 레벨에서 걷는 적이 30초 안에 라라에게 도달한 비율(MSVC의 값 → 멤버): TR1 57 → 61%, TR2 35 → 47%, TR3 28 → 43% | `2d96290` |
| 새 상태 추가 | 세이브 구조(`SaveEntity`, `SaveState`)를 바꾸면 기존 세이브 호환을 먼저 검토 | - |
| TR3의 일회성 스위치·안티트리거 (`onceSpent`) | 레벨 원래 엔티티의 `SaveEntity.type`(항상 0이던 값)에 저장. 세이브 크기가 그대로라 예전 세이브도 불러와짐 | `0aa183f` |

### 8.6 데이터·플랫폼

| 사례 | 유의사항 | 커밋 |
|---|---|---|
| TR2 타입 번호 | `TR2_TYPES_START`(1000) 오프셋으로 다시 매핑됨 → 덤프는 숫자 타입으로 하고 오프셋 반영 | - |
| Linux 파일명 대소문자 | 데이터는 대소문자 무시 파일시스템 출신 → 경로 구성요소 단위로 탐색(`osFixPathCase`) | `7790916` |
| 오디오 장치 없음 | 믹서가 안 돌아 채널이 쌓임 → `Sound::noOutput`이면 즉시 버림 | `221a18c` |
| 보트 바닥에 물 비침 | OpenLara는 원작에 없는 수면을 그림 → 선체를 깊이 버퍼에 먼저 기록 | `dacec0e` |
| 시안 사원·저택이 명령행에서 로딩 화면에 멈춤 | 레벨 시작 전 FMV(`JEEP`, `END`) 재생 중. 테스트 폴더에서 `fmv` 링크를 빼면 바로 시작 | - |
| 컷씬 배우가 안 보이거나 엉뚱한 곳에 있음(TR3 `CUT3` 오두막의 남자, TR2 `CUT3`의 승려) | 배우는 모두 장면의 기준점 `cutMatrix`를 함께 씀. `Controller::getMatrix()`가 자기 자리에 놓이는 TR1 `CUT4`의 사이온 때문에 `CUT_4`를 제외했는데, 타입 번호가 재매핑되므로 TR2·TR3에서는 `CUT_4`도 일반 배우임. 배치 위치나 방향이 라라와 다른 장면에서만 드러남. 예외는 TR1에만 적용 | `4b1965d` |
| TR3 컷씬 배우가 새까만 실루엣으로 나옴(`CUT3`, 눈밭으로 나간 남자) | 배우의 방이 처음 배치된 방에 머물러, 그 방 밖의 위치에서 주변광을 찾았음. 원작 `ControlCinematicPlayer`처럼 `Controller::update()`가 매 틱 관절 0의 위치로 방을 다시 찾음(`fixRoomIndex()`, TR2·TR3). 이 때문에 어두워지는 장면은 원작 방식으로 보고 받아들임: 오두막 안 남자의 얼굴(TR3 `CUT3`), TR3 `CUT12`의 초록 빛, TR2 `CUT2`의 조종석. 두 방 중 밝은 쪽을 쓰는 방식은 시험 후 제외 | `b1be486` |
| 효과음 번호 | TR2 효과음 번호는 TRX `catalog_samples.csv`와 같음. 표에 없는 소리(예: `SFX_ICICLE`)는 넣지 않음 | `009b2a9` |
| 원작 수신부의 열쇠 | 징과 기폭 장치는 둘 다 열쇠 2(`KEY_ITEM_2`)를 받음 (TRX `object_links.json5`) | `9ea9aed` |
| 섬에서 떨어지면 공중에서 죽음 | 원작은 스크립트의 `NoFloor`(부유섬 `9728`): 그 높이 아래 바닥을 무시하고 넘으면 사망·카메라 멈춤 | `bfff7ce` |
| 하늘 방의 바닥 값 | 부유섬 방 1 같은 하늘 방의 바닥(`-2560`)은 땅이 아니라 아래 방 포털(`roomBelow`) | - |
| 바로 앞의 아이템을 줍지 못함(얼음 궁전 탈리온, 징 망치) | `QUEST_ITEM_1/2`가 `isPickup()`에 누락됨 → 전 레벨 엔티티를 원작 줍기 번호(135~152, 174~177, 190~196, 205~206)와 대조 | `70d2155` |
| 반복 효과음이 멈추지 않음(얼음 궁전 큰 그릇 등 10곳) | 반복 샘플(TR1 mode 2, TR2 mode 3)은 `LOOP \| UNIQUE`로 `&pos` 기준 채널을 만듦 → 소리를 더 틀지 않을 때(상태 변화·비활성화·소멸자) `Sound::stop(id, &pos)`로 자기 채널만 정지 (사라지는 화염 줄기는 `LOOP` 비트 제거) | `a589a54` |
| 매 프레임 트는 소리의 할당 | `Level::playSound`가 샘플 `Stream`을 먼저 만들던 문제 → `Sound::playAgain()`으로 재생 중인 채널을 먼저 찾고 없을 때만 생성(정지 대기 채널 제외) | `a589a54` |
| 얼음 아래 얇은 공기층 | 얼음 궁전 방 29 위의 방 18은 높이 256짜리 공기 방이라 떠올라 숨 쉴 수 있음(원작 규칙과 동일) | - |
| TR3 비·눈(날씨 효과) | 원작처럼 바람 플래그 방의 바닥~천장 사이에만, 물·실내에서 소멸(TRX `fx/weather.c`). 낙하 속도는 원작 그대로 틱당 `vel.y × 8`(16~23, 비의 틱은 1/60초, 아래 참고). 동적 스프라이트 배치는 6144 인덱스가 차면 그리므로 셰이더·텍스처 설정을 쿼드 추가 전에(`setupDynSprites`). 아틀라스의 `whiteFX`는 작은 쿼드에서 밉맵 번짐 → `Core::whiteTex`·자체 텍스처 사용. 스프라이트 셰이더는 알파 0.5 이하를 버리므로 부드러운 텍스처는 rgb로 밝기를 주고 알파 255. 빗줄기는 꼭짓점 색 그라데이션(위 투명→아래 연청)이어야 흰 선으로 안 보임. 눈의 스폰은 라라 주위 원 전체에 고르게(비는 시야 안에만, 아래 참고; 시야 쐐기로 하면 돌 때 양·속도가 달라 보임). 소프트웨어·휴대 GAPI와 float/half 텍스처 없는 GPU는 강제로 끔. 비용 약 0.07 ms/프레임 | `03ff51c` |
| TR3: 비가 느린 눈처럼 보임 | 낙하 속도는 원작과 같지만, 최대 60개(원작 256개)를 틱 사이까지 보간해 그려 한 방울씩 눈으로 따라가게 되고 가까운 빗줄기는 굵었음. → `WEATHER_RAIN_TICK`을 1/60초로: 속도와 생성량이 함께 두 배라 개수는 그대로이고, 틱당 이동은 전과 같아(바닥 두께 256 미만) 바닥을 뚫지 않음. 굵기는 절반 정도, 끊겨 보이지 않게 최소 1픽셀. 지붕 아래의 비는 방의 플래그만 보는 원작 그대로(`ROOFS` 0번 방) | `b11af51` |
| TR3: 라라가 돌 때 일부 빗방울이 사선으로 떨어짐 | 빗방울은 수직으로 떨어지지만 카메라가 라라 둘레를 초당 약 180도, 3000유닛으로 돎: 화면에서 라라 부근의 빗방울은 그대로이고 멀수록 옆으로 밀림(5000 이상에서 60도). 빗줄기 하나하나는 수직이라 스크린샷에는 안 보임. → `Weather::follow()`가 빗방울을 카메라의 이동·회전(yaw)만큼 함께 옮겨 화면에서 수직 유지(1~2도). 카메라 시야 안 4096까지만 내려 60개 대신 30개로 보이는 양은 비슷함. 벽이나 실내로 옮겨진 빗방울은 없앰. 협동 플레이와 VR은 사방에 내리고 옮기지 않음 | `b40d96c` |
| TR3: 죽은 펑크의 횃불이 정지 화면처럼 남고 불빛도 꺼지지 않음(`SEWER` 37번 방), 화염방사병의 점화 불꽃도 같음 | 죽는 애니메이션이 끝나면 시체가 갱신 목록에서 빠져 마지막 불꽃이 다시는 움직이지 않고, `deactivate()` 뒤에 불린 `updateLight()`가 불빛을 다시 켜 놓음. → `CreatureTR3::update()`가 마지막 갱신에서 불빛을 끄고, 남은 불꽃이 다 사라질 때까지 시체를 목록에 둠(`burnout`). 원작의 불꽃도 스스로 타서 사라짐 | `21e78e4` |
| TR3 폭포와 카약의 물(`water_fx.h`) | `Level`이 가진 풀 하나(물안개 256개, 물살 점 32쌍, 물보라 4개)를 `IGame::getWaterFX()`로 씀. `WATERFALL`은 모델이 없어 `render`가 불리지 않고, 엔티티 여유 슬롯은 128개뿐임. 30 Hz로 갱신하고 가산 패스에서 그림(반사 제외). 폭포 객체는 물이 흘러내리는 벽을 향함. 여기서는 수면이 깊이 버퍼에 있어 물안개 아래 절반이 잘리므로 최대 한 칸 카메라 쪽으로 당겨 그림. 소리(79)는 가장 가까운 폭포 하나만 반복 재생하고, 같은 소리의 레벨 음원이 네 칸 안에 있으면 내지 않음. TR3의 `ANIM_TEX_TIMESTEP`은 1/12초(60 Hz 틱 5개) | - |
| TR3 급류의 물살과 물안개 (`rapids_mist.h`, `WATER_MIST`) | 원작에 없는 추가 효과. 물 품질 높음과 GL에서만(`Core::lavaShader()`), `getDeathTile()`이 `HIT_RAPIDS`인 레벨에서만 동작(`RAPIDS`뿐, 플립맵 뒤 다시 계산하되 환경광 프로브가 맵을 잠시 되돌릴 때는 제외: `init`은 PC에서도 15ms가 걸려 조명 높음의 프로브마다 2~12번 돌게 됨). `RapidsMist::init`은 애니메이션이 3프레임보다 많은 불투명 면(`isWater`)과 반투명 폭포(`initAdditive`: 가파른 면에 쓰인 8프레임 가산 텍스처, 나머지 가산 텍스처는 물 위의 빛)를 모음. 물속 방은 제외. 아래에 거품이 묻은 바위 강둑도 애니메이션이지만 3프레임임. 1,684면. **물**: 면마다 12 위에 사각형을 그려 텍스처를 가림. `rapidsWater`가 흐름 방향으로 늘인 노이즈로 물결 높이를 만들고(두 위상이 번갈아 나타남) 법선·거품·반짝임을 그 높이에서 얻음(흙빛 물색은 `rapidsWater`의 `deep`). 방향이 엇갈리는 곳에서는 흐름을 짧게 둠. 길이를 맞추면 소용돌이 얼룩이 생김. 노이즈가 월드 좌표를 써서 타일이 없음. **폭포**(normal.y < 0.6, `fallWater`): 폭포를 가로지르는 좌표와 y로 물줄기를 만들며, 초속 6~8칸으로 내려옴(게임 중력으로 4~6칸 떨어진 속도). 면마다 방향이 달라 `initAcross`가 모서리들의 최소제곱으로 폭포 전체에 이어지는 좌표를 구함(면의 법선으로 무늬를 펼치면 접힌 곳마다 끊어짐). `initClear`는 아래에 죽음의 바닥이 없으면(웅덩이) 맑은 물, 급류 위면 흙빛으로 정함. 여기서 그리는 반투명 폭포는 가산 패스에서 건너뜀(`MeshBuilder::hiddenTextures`). **흐름**: 비탈에서 얻고 48회 평균으로 평평한 물에 퍼뜨림. 꼭짓점은 공유하며, 주위 면의 각이 한 바퀴가 안 되면 물가로 봄(거품이 많고 안개 없음). **모서리**: `initEdges`가 면의 모서리마다 그 너머가 물인지, 폭포와 평평한 물이 만나는 곳(crest)인지, 물가인지 찾음. 셰이더는 모서리·꼭짓점의 종류와 면 안의 위치를 받아 거리를 잼(`rapidsEdges`). 물가에서는 물이 옅어져 밑에 있는 텍스처의 거품과 섞이고(폭포는 텍스처의 모양이 달라 0.8까지만), 꺾이는 곳에는 거품이 늘어남. 폭포의 윗선과 아랫선에는 카메라를 향한 물보라 띠를 두며 폭은 폭포 높이를 따름. **안개**: 물 위 24~284에 네 겹(그중 둘은 8블록 이내만)과 물보라. 흰 물에는 더할 수 없어 프리멀티플라이드 알파를 씀. 모두 `MeshBuilder`의 동적 버퍼로 몇 번에 묶어 수면 다음, 가산 패스 앞에 그리고 반사에는 그리지 않음. 물결은 음영일 뿐이며 카약을 위해 면은 평평함. 셰이더가 읽는 varying은 GLES 2가 보장하는 8개를 모두 씀: `vViewVec`은 프래그먼트 셰이더에서 계산하고, 새 값은 남는 성분에 넣을 것. 소프트웨어 렌더링(1280x720, 12스레드)에서 급류가 화면을 채울 때 프레임당 약 10 → 23 ms, GPU에서는 측정하지 않음 | - |
| TR3 `LARA_SKIN` vs `LARA` 애니메이션 모델(`animModel`) | TR3/TR4에서 `Lara` 생성자가 스킨 메시 렌더링을 위해 `level->entities[entity].modelIndex`를 `LARA_SKIN`(타입 `2315`, 기준 인덱스 `561/571`, 더미 애니뿐)으로 덮어쓰는 반면 `animation.model`은 `LARA`(`base = 0`)를 유지함. 차량 하차·`reset()`·`setSaveData()`·`updateExtra()`·`updateOverrides()`에서 `animation.setModel(getModel())`을 부르면 `LARA_SKIN`으로 바뀌어 `561 + 11 >= 571` 배열 초과(`frameA` `SIGSEGV` 크래시) 또는 경계 검사 후 더미 0번 포즈 고정 발생 → `laraSkin` 교체 전 `animModel = animation.model`을 저장해 애니메이션 복원은 항상 `animModel` 사용 | `tr3` |
| TR3 쿼드바이크(`VEHICLE_QUADBIKE`, `LARA_UPV` 슬롯 11) 및 차량 공용 안전성 | TR3 슬롯 11의 탑승/하차 키프레임 루트 X 오프셋 부호가 TR2 스노모빌과 반대(`GET_ON_R=9`/`GET_OFF_R=10` `+385/+367`, `GET_ON_L=23`/`GET_OFF_L=24` `-370/-359`, `QUAD_GET_OFF_DIST=360`). 하차 애니(`fr=4`)가 0번 시트 키프레임으로 루프하므로 `Controller::updateAnimation(true)` 뒤 `frameIndex >= framesCount - fr`에서 하차해 끝 프레임 움찔거림 제거. `checkCollisions()` 탑승 시 `collisionOffset`/`flowVelocity` 초기화 후 같은 프레임 `move()` 건너뛰기, `setSaveData()`에서 `Character::setSaveData()` 전 `animModel` 복원, `checkInteraction()` 차량 차단(차량 상태 `2`/`13`과 도보 `STATE_STOP`/`STATE_TREAD` 번호 충돌 방지), `ANIM_CMD_KILL`의 라라 비활성화 방지 적용. `QUADCHAS.TR2` 원본의 범위 초과 `nextFrame`(`Model 16 anim[5]` → `2@168` vs `110..126`) 대응을 위해 `Animation::setAnim`/`updateInfo`/`getFrame`에 경계 검사 및 클램핑 추가 | `tr3` |
| TR3 시바 방어·함정·몸 불꽃·아이템 이름 | `Character::deflectsShot()`으로 시바의 칼 교차 방어 상태 정면 사격만 튕겨내고 후면 타격 허용, TR3에는 `RICOCHET` 스프라이트가 없어 가산 블렌딩 `RicochetSpark` 입자 사용(`82900a6`). TR3 `FLAME`은 `MISC_SPRITES`를 쓰므로 `renderFlames()`가 프레임을 순환하지 않고 고정 체형 크기로 렌더링(`3c1332e`). 21개 레벨 공식 퍼즐/열쇠/퀘스트 이름은 `TOMBPC.DAT`(XOR `0xA5`)에서 추출하고 `ko_glyphs.py`로 한글 601자 반영(`e7e05a2`). macOS/Windows CLI는 `--level=` 없이 위치 인자(`data/QUADCHAS.TR2`)로 레벨을 지정 | `82900a6`, `e7e05a2`, `3c1332e` |

### 8.7 자막·문자열

- `src/lang.h`는 매크로라 줄 끝에 `\`가 붙고 **마지막 줄에는 없습니다.** 파일이 순수 UTF-8이 아니어서 Python 도구는 `surrogateescape`로 읽습니다.
- `src/lang/ko.h`는 `#if 0` 안의 UTF-8 원문만 고치면 빌드에 반영되지 않습니다. `src/tools/glyphs/ko_glyphs.py`로 글리프 문자열과 `glyph_ko.*`를 다시 만들어야 합니다(`glyph_ko.txt`가 글리프 순서를 유지; 현재 719자). 글꼴은 Windows의 `malgun.ttf`(맑은 고딕 Regular)이며, 도구가 다른 글꼴은 거부합니다. 다른 글꼴로 만든 51자가 16픽셀 칸 안에서 1~3픽셀 작아, 이름 속 한두 글자만 작게 보인 적이 있습니다(`9a99f20`). 도구를 다시 돌려도 이미 있는 칸은 그대로 두므로, 글자를 다시 그리려면 그 칸에 `render()` 결과를 직접 넣습니다.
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
| 라라가 점프해 머리 위 철망을 잡고 뚫고 올라섬(TR3, (34916, -21504, 41430), 25번 방) | 같은 높이의 `BRIDGE_1` 두 개가 머리 위와 앞 칸에 나란히 있음. 모서리는 손 높이에서 찾는데 다리 아래 128까지는 다리 윗면을 바닥으로 보며, 라라 바로 위의 천장은 확인하지 않았음 | 원작의 `mid_ceiling > -384`와 같음(TR1과 TR3 동일): 천장이 라라 키보다 384(`LARA_HEAD_SPACE`) 이상 높아야 잡음. 키는 제자리 점프에서 870(`LARA_HEIGHT_JUMP`), 앞으로 점프에서 762(`LARA_HEIGHT`)이며, 앞으로 점프에도 870을 쓰면 천장이 512 위에 있는 틈을 잡지 못함. TRX는 제자리 점프에서 일부러 32로 완화함. 틈 자체의 높이는 여기서 보지 않으므로(올라설 수 있는지는 `getStateHang`과 `testHangToCrawl`이 판단) 높이 256~641의 틈은 전과 같이 잡힘. 라라 위 천장이 모서리보다 256만 높은 곳은 잡히지 않게 됨 | `faba579` |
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
| **고정 조명 엔티티** (`e.intensity != -1`) | `TYPE_ENTITY` (문·블럭은 균일 `uAmbient = uMaterial.y`) | `intensityf(e.intensity)` (`0..0x1FFF` 반전) | 15비트 BGR555(아래 5비트가 빨강)를 채널마다 `/ 31`로 바꿔 `Controller::fixedColor`에 색으로 보관(`intensity`는 그 평균)하고 `ambient`의 모든 면에 넣음. `mesh.internalLight`일 때 평균 내부 음영 `(8192 - shade) / 8192` 곱셈 |

- **정점별 내부 음영 (`nCount < 0`, `TR::Mesh::internalLight`)**:
  - `initMesh()`가 정점별 내부 음영(`0..8191`, `0`=가장 밝음, `8191`=가장 어두움)을 `v.coord.w`에 저장하고 `mesh.internalLight = (nCount < 0)` 플래그를 기록합니다. `buildMesh()`가 공유 `TR::Mesh`의 `v.normal.w`를 `f.triangle ? 1 : 0`으로 제자리 덮어쓰므로 `v.normal.w == 0`으로 판별하면 안 됩니다. 영벡터 법선은 `RECALC_ZERO_NORMALS`에서 면 법선으로 복원됩니다.
  - **`TYPE_ENTITY`의 `aColor`에 `internalLight`를 직접 곱하지 말 것**: TR3에서 `nCount < 0`인 6개 모델(`TRAP_BOULDER`, `BLOCK_4`, `DOOR_2/3/5/7`)은 고정 조명(`e.intensity != -1`) 83개와 동적 조명(`e.intensity == -1`) 268개가 모델 메쉬를 공유합니다(`MUZZLE_FLASH_MP5` 포함). 동적 인스턴스는 이미 `room.ambient` 기반 밝기를 쓰므로 `buildMesh()`에서 `aColor`를 줄이면 동적 바위·문·블럭과 총구 섬광이 절반으로 어두워집니다. `Controller`의 `e.intensity != -1 && VER_TR3` 분기에서만 평균 내부 음영 계수를 곱하면 다른 객체나 TR1·TR2에 전혀 영향을 주지 않습니다.
- **가산 블렌딩 방 쿼드 (`transp == 2`)**: `Level::renderRoom()`에서 거리 안개를 끄지 않으면(`Core::setFog(FOG_NONE)`) 어두운 가산 쿼드(예: TR3 숨겨진 발판)가 안개 색으로 빛납니다.
- **방별 동적 광원 (`Core::lightPos[3]`)**: `EffectLight`(불기둥·횃불·크리스탈·폭발)는 한 방의 `room.addDynLight()`에만 등록됩니다. 포털 경계에서 빛이 칼같이 끊기지 않도록 `Level::getRoomDynLight()`가 자체 동적 광원이 없는 방에서 포털 인접 방(최대 2홉) 중 반경이 포털에 닿는 가장 강한 광원을 조회해 `compose.glsl`의 거리 감쇠가 방 경계를 넘어 자연스럽게 이어지도록 합니다.
- **플립맵 정적 메쉬 데이터 특성**: TR3 일부 alternate 방은 원본 레벨 파일 자체에서 정적 메쉬 `col1` 값이 플립 전과 다르게 저장되어 있습니다(예: *사원 폐허* R133/R134 `0x1084` vs R155/R156 `0x3def`). 임의로 레벨 색을 덮어쓰지 않고 정점별 내부 음영(`buildMesh`)을 정상 적용해 원작과 같은 상하·음각 명암을 재현합니다.

### 8.10 성능·최적화 메커니즘

공통 엔진 성능·프레임 최적화 구조입니다.

| 영역 | 최적화 내용 | 주요 파일 | 유지해야 할 불변식 / 주의사항 |
|---|---|---|---|
| **GL / D3D11 GAPI** | 텍스처(면)별 영구 FBO(`Texture::fbo[6]` + `rtCacheGen`), `glCheckFramebufferStatus` `#ifdef _DEBUG` 가드, 프로그램별 유니폼 값 비교(`cbActiveMem`), `dynMesh` `GL_STREAM_DRAW` 오퍼닝, 비-VAO `setupFVF` 캐싱, D3D11 `cbDirty` + `activeIB`/`activeVB` 캐싱, `D3D11_CREATE_DEVICE_DEBUG` `#ifdef _DEBUG` | [gl.h](../src/gapi/gl.h), [d3d11.h](../src/gapi/d3d11.h), [core.h](../src/core.h), [win/main.cpp](../src/platform/win/main.cpp) | `rtCacheGen`으로 RBO 교체·ID 재사용 안전 감지; GL 유니폼은 프로그램별 영속 상태이므로 `bind()`에서 `cbActiveCount`를 초기화하지 않음; `fvfEnabled`/`fvfVBuffer`/`fvfVPtr` 캐시는 **`Core::active.VAO == 0`일 때만 적용**(`initNextRange()`로 VAO를 초기화할 때는 항상 `setupFVF()`를 전체 실행해야 각 VAO의 정점 속성이 정상 활성화됨) |
| **셰이더 컴파일·ALU** | 패스별 `#define` 분리(타 패스 해시 오염 방지); `BUMP_STRENGTH`를 `TYPE_ROOM` `uMaterial.z` 유니폼으로 전환(얼룩 강도 변경 즉시 반영); `maxVectors >= 10`에서 `OPT_VLIGHTPROJ`/`OPT_VLIGHTVEC` 활성화; 비그림자 동적 광원 1~3 VS 사전 합산; `OPT_CONTACT` 2,048유닛 바운딩 구·반사 조기 종료; `OPT_CAUSTICS` `n.y >= 0` 조기 종료; `calcSpecular` 가드+제곱; `WATER_RAYS` 루프 내 48회 나눗셈 제거; `WATER_LAVA` `OPT_DERIVATIVES` 미분 노멀(-8 `fbm`) + `open > 0.01` 버블 가드; `SKY_CLOUDS` `sum.a > 0.98` 및 `dir.y > 0.03` 조기 종료 | [gl.h](../src/gapi/gl.h), [compose.glsl](../src/shaders/compose.glsl), [water.glsl](../src/shaders/water.glsl), [sky.glsl](../src/shaders/sky.glsl) | `TYPE_ROOM` `uMaterial.z == 0.0`이면 범프 전체 스킵(반사 패스 활용); `uContacts[0].w < 0.0`이면 Contact AO 전체 스킵 |
| **컬링·렌더 패스** | `AmbientCache::processQueue()` 프레임당 1프로브 시간 분할, OpenGL ES에서는 프레임당 1면만 그리고 3프레임 뒤에 6색을 한 번에 읽음(`AMBIENT_SLICED`: VideoCore IV 같은 타일 방식 GPU는 그리는 중인 프레임의 픽셀을 읽으면 멈춰 기다림); `Frustum::isVisible()` p-vertex 검사; `renderEntity()` 프러스텀 컬링 선행(`Controller::canFrustumCull()` 예외 지원); `waterCache->setVisible()` `checkPortal()` 가드(+ 수면 근접 예외); `WaterCache` `drop()` AABB 컬링, `step()` 최대 2서브스텝, `GL_R8`(`FMT_LUMINANCE`) 카우스틱스, 경량 `Core::isReflection` 반사 패스; `hasAnyDynLight` O(1) 조기 종료; `passShadow` 가산/블롭 스킵; `renderFlames()`/`renderLava()` 방·프러스텀 컬링 | [cache.h](../src/cache.h), [frustum.h](../src/frustum.h), [level.h](../src/level.h), [controller.h](../src/controller.h), [objects.h](../src/objects.h), [objects_tr1.h](../src/objects_tr1.h), [objects_tr2.h](../src/objects_tr2.h) | `animation.getBoundingBox()` 바깥에 그리는 커스텀 객체(`Lightning`, `MuzzleFlash`, `FlareFlame` 등)는 `canFrustumCull() { return false; }` 오버라이드 필수 |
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
- [ ] Windows 실행 파일(PDB 포함)과 Linux 바이너리를 빌드해 TR1·TR2·TR3 폴더에 배포했다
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
- **2026-12-23 수정 (TR3 *Crash Site*)**: 랩터 떨어뜨리기, 스위치 3개 방, 고정 대포부터 종료 트리거까지는 리눅스 하네스로 구간별로 확인. 레벨 전체 플레이와 윈도우 빌드는 미확인. 랩터 생성기는 원작처럼 레벨의 랩터 3마리를 되풀이해 쓰며 생성기마다 10마리씩 내보냄
- **기타**: 부유섬 허공 낙하의 원작 비교, 얼음 궁전 큰 그릇, 가시 천장의 라라 타격, 예티 등반, 조명탄 줍기 화면, 비밀 음악, 한국어 아이템 이름 표시

원작과 다르게 남겨 둔 차이는 [CHANGES.ko.md](CHANGES.ko.md)의 "알려진 차이"와 아래 12.9절에 있습니다.

---

## 12. 최종 확정된 게임플레이 및 엔진 명세 (업스트림 `3b268ca` 대비)

아래 내용은 중간 시행착오를 제외하고 **최초 업스트림(`3b268ca`) 대비 현재 최종 소스코드에 확정·반영된 동작과 기술 명세만**을 정리한 것입니다. 원작 기준은 *Tomb Raider I–III Remastered*와 원본 스크립트·레벨 데이터(`TOMBPC.DAT`)입니다. 빌드·CI·플랫폼은 2장, 실행 옵션·단축키는 3장, 웹 IndexedDB 로드는 7장, 조명·최적화 파이프라인은 8.9~8.10절, 저장 슬롯 파일 구조는 9장을 참고하세요.

### 12.1 라라 움직임, 물리 및 특수 이동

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
  * 공중 벽 잡기(내려오며 손이 지나는 256 격자선), 지상 등반 시작(`STATE_CLIMB_START`) 및 사다리 점프(`CLIMB_LADDER_JUMP = -116`), 매달림↔등반 전환, 프레임 주기 보정(`getLadderStep`), 시작·도착 칸 플래그 OR 기반 옆 바닥 출입, 상단 턱 없는 벽면 옆이동, 사다리 백플립(`ANIM_LADDER_BACKFLIP`)을 지원합니다.
* **TR2 집라인 (`getZipline`, `releaseZipline`)**:
  * `STATE_STOP` + `ACTION` + 빈손에서 `ZIPLINE_HANDLE`을 잡아(`ANIM_ZIPLINE_GRAB`) `STAND_HANG`으로 이동하며, 해제/종료 시 `ANIM_ZIPLINE_FALL`로 전방 속도와 `0.25 * speed`의 수직 속도를 유지하며 낙하합니다.
* **물속 걷기(Wade), 수면, 수영 및 물살**:
  * 기준 상수: `LARA_SURF_HEIGHT = 700`, `LARA_SURF_FLOOR = 316`.
  * TR2+에서는 바닥이 가파르지 않을 때(`!isFloorSteep()`)만 수면(`STAND_ONWATER`)에서 물속 걷기(`STAND_WADE`)로 전환합니다. `STAND_WADE`에서는 `Collision::slopesAreWalls`로 가파른 오르막 경사를 벽으로 막습니다.
  * 물 밖 올라오기(`waterOut`)는 필요 시 `roomAbove`의 바닥을 조회하고 가파른 경사(`|slantX| > 2 || |slantZ| > 2`)를 차단하며 높이에 따라 `ANIM_SURF_STAND`/`ANIM_WATER_OUT`을 선택합니다.
  * `SaveEntity::lara.stand`에 물속/수면/도하 상태를 저장·복원합니다.
  * **물살 (`applyFlow`)**: TR1/TR2는 라라가 이미 포함된 경로 박스를 건너뛰고 다음 박스 안쪽(최대 256 인셋)으로 운반합니다. TR3는 `sink.speed * 4`를 틱당 `1/16` 보간(이탈 시 `15/16` 감쇠)하고 수면 수영자를 잠수시킵니다.
  * **수면 높이 (`Level::getWaterSurface`)**: 라라, 보트, 카약, 물속 생물이 모두 여기서 수면을 얻습니다. TR3에서는 나뉜 천장의 삼각형 높이를 포함합니다. 수면에서 헤엄치던 라라가 수면보다 100 이상 아래에 있으면 잠수합니다.
* **TR3 기본 동작 (`VER_TR3` 전용)**:
  * **웅크리기·기어가기**: `LARA_HEIGHT_DUCK = 400`, 5점 천장 여유 검사(`testKeepDucked`), `testCrawl`(오름 127 / 내림 255 / 급경사 불가 / 회전 45°/s), 앞뒤 기어가기, 양손 무기 수납 후 전환, 웅크리기/기어가기 줍기.
  * **전력질주 (`STATE_DASH` / `STATE_DASH_DIVE`)**: 4.0초(120틱) 대시 바. 완충 시에만 `STATE_RUN`에서 시작, 질주 중 소모 및 정지/보행 시 회복.
  * **몽키 스윙 (`onMonkey`, `inMonkey()`)**: `FloorData::MONKEY`가 있는 천장을 점프해 잡고(`testMonkeyGrab()`) 전진·좌우 이동·회전·180° 돌기를 하며, 액션을 놓으면 떨어집니다. 높이는 `ceiling + getMonkeyHangOffset()`에 맞춥니다. 매달린 동안(`isUnderCeiling()`) `Camera::getViewPoint()`가 시선을 256 올리지 않아 카메라가 원작 거리(1536)를 지킵니다(8.3절).
  * **늪 (`inSwamp`)**: 무조건 `STAND_WADE`, 이동 속도 절반, 낙하 속도 감쇠(`0.75/틱`) 및 `max(2.0, swampFall)/틱` 침몰, 점프·옆걸음·빠른 회전·웅크리기 차단, 머리가 수면 아래 `775` 초과 시 산소 6배 소모 후 초당 300 피해.

### 12.2 충돌 판정, 방 판정 및 카메라

* **몸 가운데 높이 방 판정 (`Lara::updateRoom`)**:
  * `STAND_GROUND`, `STAND_AIR`, `STATE_HANG_UP`, `STATE_HANDSTAND`에서 발 대신 `pos.y - LARA_HEIGHT * 0.5f`로 방(`roomIndex`)을 판정해, 트랩도어 위나 방 경계 턱에서 아래 방으로 잘못 넘어가지 않게 합니다.
* **밀어내기 검증 (`Lara::canPushTo`) 및 이동 방향 충돌**:
  * `STAND_GROUND`와 `STAND_AIR`에서 밀어내기 전 목표 위치와 `LARA_RADIUS` 앞이 벽·높은 턱(`pos.y - floor > 384`) 또는 낮은 천장(`floor - ceiling < LARA_HEIGHT` 또는 `ceiling > pos.y - LARA_HEIGHT`)이면 밀림을 적용하지 않습니다.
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
  * **컷씬·늪·용암·심연**: `doCutscene()`은 마지막 프레임 정지(`hold`, 저택 엔딩)와 종료 시 기본 FOV 복원(`90°`/`65°`)을 지원합니다. `liftOverSwamp()`은 TR3 카메라를 늪 천장 1블록 위로 유지하고, 원작 `MoveCamera`처럼 천장 위·바닥 아래·방 높이 밖의 카메라는 라라에서 벽까지 물러나고 단단한 섹터에서는 잘린 위치로 바로 가며(`isBlocked`는 섹터가 속한 방의 높이 밖 점을 막힌 것으로 봄: 아래 방으로 뚫린 구멍 위의 블록), `isUnderwater()`는 `room.flags.water && !room.lava`로 용암 방을 제외하며, `NoFloor` 추락 시 카메라 위치를 고정하고 라라만 바라봅니다.

### 12.3 애니메이션, 모델, 전투 및 상호작용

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
  * TR3에서 라라의 사격에는 아직 매달린 랩터(`ENEMY_RAPTOR_HUNG`, 떨어짐)와 *Crash Site*의 부서지지 않은 벽(`WINDOW_2`, 총알은 도탄·로켓은 그 자리에서 폭발)도 돌려줍니다.
* **상호작용 및 피격 규칙**:
  * `hitTouch`로 적 접촉당 피격음(`TR::SND_HIT`)을 1회만 재생합니다. 방향별 움찔(`hitDir`)은 TR1 전용이며, TR3에서는 높이 `<= 256`인 작은 적에 대한 움찔을 생략합니다.
  * TR2 열쇠는 손 정렬 대신 구멍 위치에서 `KEY_FRAME(110)`에 나타나며 `KeyItemInv::initPose()`로 모델 모양에 맞춰 자동 정렬됩니다. TR3는 원작처럼 열쇠를 전혀 그리지 않습니다. 열쇠 모양이 다양해 구멍에 꽂힌 모습이 어색하기 때문이며, 이전 세이브의 구멍에 남아 있는 열쇠도 그리지 않습니다. 퍼즐 구멍은 그대로 `PUZZLE_DONE` 모델로 바뀝니다(예: *Temple Ruins* 시바 석상의 손에 쥐이는 칼).
  * 스위치는 완전 정지(`asNone`) 상태에서만 눌립니다.
  * TR2 특수 상호작용(`LARA_SPEC`): **에어록 휠**(`AIRLOCK_SWITCH`), **기폭 장치**(`DETONATOR`), **징**, **드래곤 단검 뽑기**, 레벨 시작·엔딩 연출 구현.
  * `useItem()` 기본 반환값을 `true`로 두어 사용처가 아닌 곳에서 퀘스트 아이템이 사라지지 않습니다.

### 12.4 적 AI, 움직임 및 충돌 판정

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
  * **몸 박스(`Enemy::bodyBox`)**: 걷는 적은 발밑 섹터에서 박스와 zone을 얻습니다. 물 방에서는 몸 윗부분(`pos.y + bounds.min.y`)이 섹터 천장보다 위인 동안 물 밖으로 나올 때까지 `roomAbove`로 올라갑니다(대각선으로 나뉜 반쪽 포털 포함). 원작은 자기 박스를 발에서 512 위로 정하고, 몸 윗부분은 이동할 섹터를 검사할 때만 씁니다(`Creature_Animate`). `canEnter()`는 후보 위치마다 이 박스를 검사합니다. 날거나 헤엄치는 적은 자기 위치의 박스를 그대로 씁니다.
  * **얕은 물에서 나오기(`Enemy::getWadeFloor`)**: 물 방에서 걷는 적의 길이 막히면 `checkPoint()`와 `updatePosition()`이 같은 지점을 몸 윗부분이 있는 방(`wadeRoom`)에서 다시 검사합니다. 바닥이 `stepHeight`/`dropHeight` 이내이고 같은 zone이며 사이에 닫힌 문이 없으면(`Door::isBetween`) 통과하고, 적은 그 방으로 옮겨 갑니다. 원작은 항상 몸 윗부분에서 검사하며, 여기서 보조 검사로만 쓰는 이유는 8.4절에 있습니다.
  * `clipByBox()`는 박스 전체 끝이 아니라 **현재 1024×1024 섹터 경계에서 `radius` 안쪽**을 기준으로 밀어내며, `NO_BOX`(닫힌 문 섹터)·대형 적 `blockable`·타 존·단차 초과를 차단합니다. 대각 모서리 차단은 진행 방향 기준으로 해소하고, 지상 이동은 축별 슬라이딩 후 실패 시에만 되돌립니다.
  * `vaultTo()`로 등반/낙하 적(`ClubThug`, `Yeti`, `Monkey`)을 섹터 경계와 90° 정면으로 정렬합니다.
* **적 간 충돌 및 라라-적 접촉**:
  * **TR1·TR2 (`overlapsEnemy`)**: 이동 중인 적이 같은 방의 다른 이동 중인 적과 3D `radius` 이내로 겹치면 밀어내지 않고 해당 프레임 이동을 취소합니다. 엔티티 번호가 더 큰 적만 검사해(원작 `M_GetBaddieOverlap`은 방 목록에서 자기보다 앞선 아이템만 검사하고, 목록은 레벨의 아이템을 나중 것부터 담음) 겹친 두 적 중 하나만 기다리고 다른 하나는 움직입니다. **TR3**는 기존 밀어내기(`collideEnemies`)를 유지합니다.
  * **밀림 전 접촉 마스크 (`touchBits` / `touching()`)**: 라라가 밀려나기 전에 접촉 비트를 적에게 기록해 근접 공격 판정 누락을 방지합니다.
  * **매복 숨김 (`hideAmbush`)**: TR2+ 미발동 적은 생성 및 로드 시 비가시화되며 활성화 시 나타납니다(`XianWarrior` 석상과 `Bartoli`는 초기 가시 유지).
  * **깊은 물 (TR2+)**: 헤엄치지 않는 적(`isWaterCreature()`가 아닌 적)은 발에서 512 위 지점이 물 방에 들어가면 죽고 지닌 아이템을 떨어뜨립니다(원작과 같음). TR1에서는 익사하지 않습니다(`VER_TR1` 제외). 나는 적은 물과 늪 위에서 256만큼 떠오릅니다.
  * **진영 전투 및 아이템 드롭**: `Mercenary 1/2`와 `Monk 1/2`는 `nearestOf()`로 상호 교전합니다(적 간 총격 피해 `1/10`; 수도승은 라라에게 10 초과 피해·사망·수면 중 피격 시 전역 `alliesHostile` 전환). TR2+ 적과 동일한 `(room, x, y, z)`에 놓인 픽업(`Moray` 제외)은 `carried[]`에 숨겨졌다가 사망 시(드래곤은 단검 추출 시) 바닥에 드롭됩니다.
  * **TR2 총격 (`Human::doShot`)**: 사격선상의 `WINDOW_1`을 깨고 원작 거리·횡이동 기반 명중 확률(`shotHitTR2`, 최대 8블록)을 계산합니다.
* **게임별 적 구현**:
  * **TR1 (`src/enemy_tr1.h`)**: TR1 전용 적 19종 분리, `targetZone()`/`randControl()` 및 `Bat` 비행 고도 보정.
  * **TR2 (`src/enemy_tr2.h`)**: 전 적 구현 — `MaskedGoon`(1~3, 애니메이션 공유), `ShotgunGoon`, `KnifeGoon`, `Gunman1`, `Gunman2`·화염방사병(`FlameStream`), `Mercenary`(1~3), `SkidooDriver`(블랙 스노모빌 본체+별도 운전자 애니메이션, 양쪽 기관총, 사망 시 탑승 가능한 `VEHICLE_SNOWMOBILE_BLACK` 생성), `ClubThug`(1~2, 2~4클릭 등반/낙하), `Yeti`(등반+처형 연출), `BirdGuardian`(사망 시 레벨 종료), `Monk`(1~2), `Winston`(냉동고 빙결), `Dog`, `Tiger`, `Mouse`, `Spider`(도약+비폭발 파편 분해), `SpiderGiant`, `Crow`/`Eagle`, `Moray`(1~2, 조준 불가·`walledFrom() = false`), `Diver`(작살+사망 부상), `Shark`(처형 연출)·`Barracuda`, `XianSpearman`/`XianKnight`(레이어 1 석상 메시 스왑 기상·석화, 검병 타 존 시 비행 전환), **바르톨리 → 드래곤**(3단 `SphereOfDoom` 변신 → `Dragon`+`DragonBack`, HP 300, 330틱 후 부활 전 측면에서 단검 추출 시 애니메이션 정지 후 침강하며 `DRAGON_BONES_FRONT/BACK` 생성 및 `-240`틱 `HEAVY` 트리거).
  * **TR3 (`src/enemy_tr3.h`, `src/enemy_tr2.h`)**: `Monkey` — 라라에게 피격 전까지 평화, 2~4클릭 등반/낙하, `AI_GUARD`/`AMBUSH`/`PATROL_1`/`MODIFY`/`FOLLOW` 마커 해석, `MEDIKIT_SMALL` 매복 지점 운반 및 `KEY_ITEM_4` 탈취(메시 스왑·`SaveEntity::monkey` 저장 포함). `Cobra` — 똬리·경계·공격 상태 및 TR3 독(`poison`) 부여(황녹색 맥동 체력바·지속 피해·구급약 해독). `Shiva` — 석상 기상, 쌍검 베기, 칼 교차 방어 중 정면 사격 도탄(`Character::deflectsShot()`) 및 가산 블렌딩 `RicochetSpark` 불꽃 연출(후면 사격은 정상 피해), 처치 시 쌍검 드롭. `ENEMY_VULTURE`는 TR2 `Crow` 재활용(`eagle = true`, HP 18, 공중 스폰 유지).

### 12.5 트리거, 레벨 진행 및 스크립트 규칙

| 트리거 종류 | 최종 확정 조건 및 처리방식 (`Lara::checkTrigger`) |
|---|---|
| `ACTIVATE` | 조건 없이 활성화 (`flags.active \|= mask`). |
| `HEAVY` | `heavy == true` 객체(볼더, 밀기 블록, 적, 스노모빌, 종·징 등)만 발동. `heavy` 객체는 `HEAVY` 외 트리거를 모두 무시. |
| `PAD` | 라라가 바닥 접지(`pos.y == info.floor`)일 때만 발동. |
| `ANTIPAD` | `pos.y == info.floor`일 때 비트 해제 (`flags.active &= ~mask`). |
| `ANTITRIGGER` | TR2+ 전용. 라라 높이와 무관하게 섹터 위에서 비트 해제 (`flags.active &= ~mask`). |
| `COMBAT` | 무기를 꺼내 준비한 상태(`wpnReady() && !emptyHands()`)일 때만 발동. |
| `SWITCH` | 정지(`asNone`) 상태에서만 입력 허용. 동작 완료(`asInactive`) 및 `setTimer` 시 비트 토글(`^=`). TR3 바퀴 `WHEEL_SWITCH`(라라의 특수 애니메이션으로 돌림)도 다 돌고 라라가 다시 선 뒤 같은 방식으로 발동. TR2 에어록 `AIRLOCK_SWITCH`는 바퀴가 돌기 시작하자마자 한 번 발동(`updateExtra`에서 검사)해 문이 바퀴와 함께 열림. |
| `KEY` | `DETONATOR`는 `useDetonator()`로 분기; 일반 열쇠·퍼즐 구멍은 사용 완료(`asInactive`) 시 발동. |
| `PICKUP` | 대상 픽업 엔티티가 이미 획득(`flags.invisible == true`)된 경우에만 발동. |
| `DUMMY` | 실행하지 않고 즉시 반환(오브젝트 바닥 참조용). |

* **일회성(`flags.once`) 소진**: 일반 트리거는 `TR::ACTIVE` 도달 시 `flags.once |= trigInfo.once`를 설정합니다. TR1/TR2의 일회성 `ANTIPAD`/`ANTITRIGGER`는 비활성화 즉시 `flags.once = 1`을 기록해 꺼진 함정이 다시 켜지지 않게 합니다. TR3의 일회성 스위치와 안티트리거는 다른 트리거와, 그리고 서로 따로 소진되므로(`Controller::onceSpent`), 일회성 트리거로 닫힌 문도 스위치로 열립니다.
* **시간제 스위치 복귀**: 타이머 만료로 돌아온 스위치는 먼저 `asInactive` 상태로 복귀 토글을 실행한 뒤 `asNone`이 되므로, 복귀 프레임에 누른 입력이 복귀 토글을 삼켜 문 상태가 반전되지 않습니다.
* **플립맵과 플립 효과**: `Level::flipMap()`은 용암 면·블록 갱신과 함께 `bodiesFall = true`를 설정합니다. 트리거에 플립 명령이 포함된 경우(`canFlip`) 실제로 플립이 발생했을 때(`needFlip`)만 `Action::EFFECT`를 실행합니다. TR2 효과 5~10번은 `TR2_FLOOD`~`TR2_SET_CHANGE`로 재매핑되며, 시간제/반복 효과음은 `stopEffectSound()`로 정리됩니다.
* **`CAMERA_TARGET` 지연 적용**: 명령 루프에서 타깃만 기록해 두고 모든 트리거 명령 처리 후 카메라가 `MODE_STATIC`/`MODE_HEAVY`일 때 반영해 명령 순서 의존성을 제거했습니다.
* **레벨 진행 및 데이터 보정**:
  * **시작 아이템 (`addStartItems`)**: 비어 있지 않은 레벨의 권총, `LVL_TR2_HOUSE`의 저택 열쇠(`KEY_ITEM_1`), `SKIDOO`/`MONASTRY`의 세라프(`PUZZLE_4`)를 레벨 시작 세이브 로드 시에도 복원하고, 첫 레벨의 스크립트 `give_item`(TR2 `WALL` 샷건·메디팩·조명탄 2개, TR3 `JUNGLE` 메디팩·조명탄 2개)과 `LVL_TR3_COMPOUND`의 작은 메디팩을 줍니다. 이 지급은 레벨 시작 세이브의 아이템에 더해지므로, 세이브(이전 레벨에서 기록)에는 들어가면 안 됩니다. `QUEST_ITEM_1/2`는 다음 레벨로 이월하지 않습니다.
  * **시작 시 제거 (`Inventory::keepsAtStart`)**: 다음 레벨의 시작 세이브에서 그 스크립트가 빼는 것을 제외합니다(`remove_weapons`: `TR::isEmptyLevel`의 레벨, `remove_ammo`/`remove_flares`/`remove_medipacks`: TR2 `HOUSE`·TR3 `COMPOUND`, `remove_scions`: TR1 `10A` 스키온·TR3 `MINES` 유물). 총은 탄약을 품은 채 저장되므로, 탄약은 남기고 총만 빼는 레벨에서는 탄약 아이템 `탄 수 / 상자당 탄 수`개로 기록합니다.
  * **TR2 비밀**: 바닥 `Action::SECRET`을 무시하고 `SECRET_1..3` 드래곤 픽업 시 `saveStats.secrets` 기록 + `TRACK_TR2_SECRET(47)` 재생, 3개 모두 수집 시 레벨별 보상(`giveSecretReward()`)을 즉시 지급합니다.
  * **시작·엔딩 연출**: `--pos` 미지정 새 레벨 시작 시 `LARA_EXTRA_START`/`START_HOUSE`(단검 메시 스왑 + `PUZZLE_1`)를 재생합니다. `LVL_TR2_HOUSE`에서는 `CombatEnd`가 보스 제외 모든 적 전멸 시 샷건 보스를 활성화하고, 보스 사망 150틱 후 샤워 엔딩(`LARA_EXTRA_END_HOUSE` + `EndShotgun`)을 실행해 게임을 완료합니다.
  * **바닥·포맷 보정**: `fixFloorData()`가 황제의 무덤(`LVL_TR2_EMPRTOMB`) 방 91의 누락된 용암 6칸을 자동 패치하며, `isPickup()`에 `QUEST_ITEM_1/2`를 포함하고, TR3 `boxIndex == 0x7FF`를 `NO_BOX`로 매핑합니다.

### 12.6 오브젝트, 함정, 장치 및 탈것

* **탈것 (`src/objects_tr2.h`, `src/objects_tr3.h`: `Vehicle`, `SpeedBoat`, `Snowmobile`, `Quadbike`)**:
  * 30fps 고정 스텝(프레임당 최대 4스텝)과 원작 정수 각도·삼각함수를 공유합니다. `Vehicle::getHeight()`가 `getFloorInfo()`를 함께 조회해 닫힌 트랩도어·다리 같은 오브젝트 바닥 위를 정상 주행합니다.
  * **스피드보트**: 5점 부력 피치/롤, 속도(기본 `90` / 걷기 `30` / 부스트 `140` / 후진 `-20`), 곤돌라 밀어내기(< 80) 및 충돌 파괴(`>= 80`), 물리 물보라·항적 스프라이트, 보트 선체 깊이 오클루더(`renderBoatWaterOccluders`), 기뢰(`TrapMine`) 충돌 시 보트·라라 폭파 + `HEAVY` 트리거 + 전 기뢰 연쇄 폭발.
  * **스노모빌(적색·무장 흑색)**: 관성 드리프트·경사 미끄러짐(`100`/`50`/`150` 부스트/`-30`), 일반 적 로드킬, 적 스노모빌 측면 밀어내기, 트랙 벨트·눈보라 렌더링, 무장형 양쪽 기관총 자동 조준(전방 ±30°·8블록·발당 3 피해), 치명 낙하(`> 154`) 시 공중 이탈(`letGo`) 및 착지 폭발.
  * **쿼드바이크 (TR3 `VEHICLE_QUADBIKE`)**: `Vehicle` 물리를 재활용하며 TR3 29개 애니메이션(`LARA_UPV` 슬롯 11) 상태 머신, 정지 터보 부스트(`DASH` + 가속), 적 로드킬, 침수 하차(`FLAG_SUBMERGED`, 바닥 침강), 엔진음(`152..156`)을 지원합니다. 탑승 프레임 `move()` 중복 실행 및 주행 중 `checkInteraction()` 오동작을 차단하고, 하차·세이브 로드 시 `LARA_SKIN`(`2315`)이 아닌 `Lara::animModel`(`LARA`, 기준 0)로 복원해 TR3 애니메이션 배열 초과 크래시를 방지합니다.
  * **세이브/로드**: 카약, 광산 수레, 수중 추진기는 탄 상태를 저장해 불러온 뒤에도 탄 채로 이어집니다. 보트·스노모빌·쿼드바이크와 집라인·특수 애니메이션은 저장하지 않고 로드 시 `Character::setSaveData()` 이전에 하차 및 `animModel` 복원을 처리하며, 탈것 자체 위치는 복원합니다.
* **함정 및 장치**:

| 오브젝트 / 함정 | 최종 확정 작동 조건 및 처리방식 (`objects.h`, `objects_tr1/2/3.h`) |
|---|---|
| **스프링보드** | 라라 생존·지상(`stand != STAND_AIR`)·동일 섹터·동일 바닥 높이·보드 `STATE_OFF`일 때 발동. `vy = -240`(`ANIM_FALL_FORTH`), 수평 속도는 현재 애니메이션 속도(후진 시 음수) 또는 착지 애니메이션 중 전진(`FORTH`) 입력 시 `ANIM_LANDING_RUN` 속도 적용. `STATE_ON`이 `STATE_OFF`로 복귀(29프레임)하면 재무장. 스노모빌도 도약(`vy = -200`). |
| **다트·원반** | `Dart`가 매 프레임 `getSector()`로 포털을 따라 방 번호를 갱신하며, 천장을 검사하지 않고 바닥·벽(`pos.y >= info.floor`) 충돌 시에만 파괴(부유섬 천장 위 스폰 원반 정상 비행). 라라 접촉 시 1회 50 피해. |
| **구르는 공·드럼통** | 대기→구름 전이(TR2는 애니메이션 속도로 구르며 오브젝트 바닥 지원), 매 틱 `HEAVY` 트리거, `testStopTR2()`로 벽·낮은 천장 정지. 플립맵 등으로 정지된 공 아래 바닥이 꺼지면(`isFloorGone()`) `Level::updateBodies()`가 재활성화해 새 바닥으로 낙하. |
| **칼날·가시 함정** | `TrapSpindle`은 `NO_FLOOR`에서 180° 반전, `TrapBladeWall`/`TrapBladeStatue`는 칼날 메시 마스크로 피해, `TrapSpikeWall`/`TrapSpikeCeiling`은 바닥 변화/바닥 위 1024까지 이동 후 비활성 시 원위치 복귀. 모든 함정은 `touchLara()`(인접 방 + 확장 바운드 + 구체 선택 검사) 적용. |
| **고드름** | `STATE_BREAK → STATE_FALL`(중력, `200×30dt` 피해), 착지 시 파편 마스크 `0x2B` 전환(세이브 복원). |
| **프로펠러·환풍기·전기톱** | `isActive() && !flags.once` 동안 회전·`200×30dt` 피해. `SAW`는 항상 고체이며, 비행기 프로펠러·공기 환풍기는 정지(`STATE_OFF`) 즉시 `isCollider()` 해제(`PROPELLER_WATER`는 정지 애니메이션 종료 후 해제). |
| **깨지는 창문** | `WINDOW_1`은 라라/적 사격(`getShotHit`) 또는 라라 정면 돌진(속도 성분 `>= 50`) 시, `WINDOW_2`는 트리거 시 비폭발 파편 분해 후 창틀(메시 8)만 남김. TR3의 `WINDOW_1`은 로켓·유탄·작살에도 깨지고, `WINDOW_2`(*Crash Site* 출구 벽, `isRocketWall`)는 고정 대포의 로켓(`Projectile::mounted`, 반경 2048·피해 60)에만 유리 소리 없이 부서짐. |
| **종·징·큰 그릇** | `Bell`은 라라 사격에 울리며 스윙 중 `HEAVY` 발동. `Gong`은 `KEY_ITEM_2` 사용 시 `GongBonger`를 생성(41프레임 트랙 61+진동, 79프레임 `HEAVY`). `LavaBowl`은 210틱 `HotLiquid` 투하, 150틱에 플립맵 4 강제 전환, 마지막 방울 착지 시 반복음 정지. |
| **엘리베이터 (오페라)** | 2×2 샤프트의 바닥·천장을 문 개폐에 따라 동적 계산(`liftFloor()`, 닫힌 문은 벽 차단). 3초 대기 후 `22×256` 하강/복귀하며 라라 Y 위치 동기화. |
| **지진·헬리콥터·경보·환경음** | `EarthquakeTR2`는 진동·지진음과 함께 같은 방 `TRAP_FLAME_EMITTER`/`TRAP_CEILING_1` 무작위 활성화; `Helicopter`는 `flags.once` 시 이륙 후 숨김; `SoundAlarm`(점멸 광원+경보음), `ClockChimes`, `DoorBell`, `BurglarAlarm`, `SoundSource`(새소리·물방울). |
| **열쇠 구멍 모델 장착** | TR2에서(TR3는 구멍에 열쇠를 그리지 않음) `KeyItemInv::initPose()`가 정점 공분산 3×3 야코비 고유값 분해로 좁은 날 방향을 벽 안쪽 40% 깊이에 자동 정렬 후 변환 행렬 고정. |
| **TR3 오브젝트 (`objects_tr3.h`)** | `TorchFlame`(벽 횃불 코어 + 최대 16개 상승 불길 퍼프 + 동적 광원/소리), `SideFlame`(`PARTICLE_FIRE_4` 수평 화염 분사기: 60프레임 쉬고 64프레임 분사. 분사기 512 뒤부터 분사 방향 좌우 256, 분사기 위 384~아래 128 상자 안의 라라는 불이 붙고 마지막 9프레임에는 5 피해, `M_TR3_SideFlameDetection`), `FireEmitter`(`PARTICLE_FIRE_1`/`3` 바닥 불: 원작 `Lara_IsNearItem`처럼 가로 600 안이고 분출구가 라라 경계 상자 위끝~발밑 100 사이일 때만 프레임당 5 피해, 450 안이면 점화. 퍼프는 표시만), `PiranhaShoal`(리더 1+피라냐 24마리, `anchorRoom` 진입 시 추적·반경 256 내 4 피해/틱, 떨어진 랩터가 있으면 그 높이로 몰려감. 스프라이트를 반씩 입힌 반짝이는 동적 삼각형 렌더링: `MISC_SPRITES` 10 피라냐, 11 열대어), `Quadbike`(`Vehicle` 재활용), TR2 함정을 재활용한 `TRAP_WALL_KNIFE_BLADE`·`TRAP_SPIKES_VERT` 및 TR3 가시 효과음(`147`/`145`). |

### 12.7 그래픽, 셰이더 및 렌더링

조명·음영 파이프라인은 8.9절, 성능·최적화 메커니즘은 8.10절을 함께 참고하세요.

* **HD 텍스처 팩 (`Level::loadHDTiles`, `blendHDTile`)**: `texture/<LEVEL>_<tile>.png`(OpenGL에서는 `stb_image`로 `.jpg` 포함) 로드. 팩의 그림에 원본의 색조(원본 텍셀마다 `orig - down(hd)`, 텍셀 잡음이 돌아오지 않게 5×5 텍셀로 흐림)를 더하고, 텍스처 경계에서는 원본 불투명 텍셀의 쌍선형 확대로 옮겨 감(`OL_TEXTURE_PACK_MIX`, 기본 `1.0`). `min(8192, GL_MAX_TEXTURE_SIZE)` 초과 시 자동 축소, 멀티스레드 병렬 처리(`parallelFor`, 최대 16스레드), `OL_DUMP_TEXTURES=1` 추출 및 `src/platform/sdl2/texture_pack.sh` 자동화 지원.
* **노멀 맵 (`Atlas::makeNormalMap`, `compose.glsl`)**: 3×3 평활화, `makeHeights`, Sobel 필터로 탄젠트 공간 노멀 맵을 병렬 생성하고(`makeHeights`는 가늘고 어두운 선만 파이게 함: 모폴로지 닫힘에서 밝기를 뺀 값, 깊이 제한. 밝기를 그대로 높이로 쓰면 *Lud's Gate* 벽화의 윤곽이 양각처럼 보였음. 미치는 범위는 아틀라스 테두리 4텍셀 안), `TYPE_ROOM`에서 화면 미분(`dFdx`/`dFdy`) 기반 범프 조명을 적용합니다. 강도는 고정(`BUMP_STRENGTH`, `0.8`)이며 `OL_NORMAL_MAP=0`으로 끄고 `OL_BUMP`로 바꿉니다.
* **표면 얼룩 (`compose.glsl`의 `stainColor`, `Atlas::darkColor`)**: *얼룩 강도(Surface Stains)* 설정(`effects.grime`, `0..10`, 기본 `4`, 셰이더에는 표시값의 절반으로 들어감)이 방 표면에 절차적 노이즈(큰 얼룩, 벽을 타고 흐른 자국, 고운 입자)를 입힙니다. 월드 좌표 기준이라 텍스처 경계를 넘어 이어지고, 입자는 픽셀보다 작아지기 전에 사라집니다. 얼룩은 검정이 아니라 텍스처마다 가장 어두운 4분의 1의 색을 띱니다. `Atlas::darkColor`가 로딩 때 구해 빨강·초록 비율을 노멀 맵의 파랑·알파에 담습니다(노멀의 z는 셰이더가 x, y로 계산). 밝은 텍셀일수록 옅게(최소 5분의 1) 들어갑니다. 밝고 매끈한 텍스처의 입자는 종이처럼 보이기 때문입니다. 밝고 푸른 텍셀(눈, 얼음)은 거의 깨끗하게 둡니다. 방은 `uMaterial.z`에 평평한 면(반사, TR3의 애니메이션 텍스처)이면 `0`, 아니면 `1 + 강도`를 넘깁니다. 필터링이 `HIGH`일 때만 그리며(`Settings::getGrime`), 그 아래에서는 옵션이 *꺼짐*으로 보이고 값은 그대로 남습니다. 노멀 맵이 필요하므로 데스크톱 OpenGL과 미분을 지원하는 GLES에서만 나옵니다.
* **원경 안개 및 하늘 (`compose.glsl`, `sky.glsl`)**: 3블록(`3072`) 밖부터 제곱 지수 감쇠하는 원경 안개(*안개 거리*/*안개 색* 설정 및 `OL_FOG`/`OL_FOG_COLOR`). TR1은 검정 클리어 색을 유지하고 TR2+는 안개 색과 맞춥니다. 하늘 셰이더는 지평선 안개 연결과 TR2 하늘 띠 이음새 보간을 지원하며 TR2 야외 레벨용 구름·태양 프리셋을 추가했습니다.
* **동적 조명 (`EffectLight`)**: 조명 품질 `MEDIUM` 이상에서 방 이동을 추적하며 `Flame`, `TrapLavaEmitter`, `Explosion`, `FlameStream`, `TorchFlame`의 동적 광원을 갱신합니다.
* **용암 셰이더 및 불꽃 셰이더 (`water.glsl`, `Level::renderLava`, `renderFlames`)**:
  * 용암 바닥 방(`room.lava`)은 물 셰이더·코스틱·수중 색조에서 제외되며, 물 품질 `HIGH`(OpenGL·WebGL)에서 FBM 흐름·껍질·발광 균열·터지는 거품을 그립니다. 용암 분출기는 식어가는 방울·잔상·불티·깜빡이는 주황빛을 생성하고, 용암 안 카메라에는 짙은 붉은 오버레이(`renderLavaTint`)를 덮습니다.
  * 불타는 라라와 불꽃 함정은 절차적 FBM 빌보드 불꽃과 상승 불씨·연기를 렌더링합니다(하위 품질에서는 원본 스프라이트 폴백). TR2의 고정 불(`TRAP_FLAME_EMITTER`: 횃대와 불 함정)은 `Flame::scale`(`FLAME_FIXED_SCALE`, `0.5`)로 밑부분을 기준 삼아 절반 크기로 그립니다. 피해 거리(`FLAME_NEAR` 등)와 빛은 크기와 무관합니다.
  * 물 셰이더에 파도·보트 항적 거품(`calcFoam`)과 방 경계 파도 감쇠(`calcEdgeFade`)를 추가했습니다.
  * **탁한 물**: 위에서 볼 때 수면 아래 그림에 그 밝기를 따르는 물색을 `0.48`만큼 섞고, 파도의 반짝임은 없앴습니다(`water.glsl`).
  * **커스틱 (`compose.glsl`)**: 수면에서 깊어질수록 `exp(-깊이 * WATER_CAUSTICS_DIST)`(기준 거리 2블록)로, 또 그곳의 밝기(`min(1, 2 * 휘도)`)만큼 약해져 어두운 바닥에는 나오지 않습니다. 세기는 여기서 줄이고 커스틱 텍스처는 건드리지 않습니다. 텍스처 값을 제한했을 때는 무늬가 사라졌습니다.
  * **물가의 삼각형 (TR3)**: 비탈진 물가의 마른 섹터에 있는 물 삼각형은 방 메쉬에서 빼고, `WaterCache`의 마스크가 그 섹터까지 덮습니다(`hasDryShoreWater`). 그래서 이음새 없는 한 수면이 됩니다.
* **TR3 그래픽 효과** (시행착오와 수치는 8.3·8.6절):
  * **폭포와 카약의 물 (`water_fx.h`, `WaterFX`)**: 원작의 물안개·물살·착수 물보라. 양은 물 품질을 따릅니다(낮음은 절반 안팎, 중간은 원작, 높음은 피어오르는 물보라 추가).
  * **급류와 떨어지는 물 (`rapids_mist.h`, `WATER_MIST`)**: 물 품질 `HIGH`에서 *Madubu Gorge*의 물 텍스처를 셰이더 물살(`rapidsWater`)과 물줄기(`fallWater`)로 덮습니다. 웅덩이에 닿는 폭포는 `addPoolCrests`가 물보라를, `updateDrops`가 수면 시뮬레이션의 물결을 만듭니다.
  * **아이템 없는 폭포 (`pool_falls.h`, `PoolFalls`)**: 애니메이션 면으로만 된 폭포가 웅덩이에 닿는 곳에 `WATERFALL` 아이템과 같은 물안개와 물결을 만듭니다. 낮은 폭포는 옅게, 10블록 안의 가까운 8개까지입니다. 원작에 없는 효과라 물 품질 `HIGH`에서만 나옵니다. 1블록 안에 아이템이 있으면 그 트리거에, *Madubu Gorge*는 `RapidsMist`에 맡깁니다.
  * **비와 눈 (`weather.h`)**: 야외 방에서만 내리고 *날씨*(`effects.weather`) 옵션으로 끕니다. 비는 *Jungle*, *The River Ganges*, *Madubu Gorge*, *Thames Wharf*, *City*, 눈은 *Antarctica*, *Meteorite Cavern*. 카메라 가까이에서 물에 떨어진 빗방울은 수면 시뮬레이션에 작은 물결을 만듭니다(`WaterCache::addDrop`).
  * **하늘 (`TR::getSkyParams`)**: 조명 품질 `HIGH`에서 원본 하늘 위에 레벨별 구름과 해(`SKY_CLOUDS`)를 그립니다.
  * **조명과 전기**: 도는 비상등·깜박이는 전등·맥동하는 빛(`DynamicLight`), 전기 바닥과 울타리의 감전(`electric_fx.h`), 푸나의 띠 모양 번개.
* **시각 보강 및 안정성**:
  * **상호작용 오브젝트 강조 (`getInteractGlow`)**: 스위치, 미사용 열쇠/퍼즐 구멍, 미사용 기폭 장치, 마이다스의 손을 사인파 맥동으로 은은하게 밝힙니다(사용 후 해제). 주울 수 있는 아이템도 밝히되 자체 빛이 있는 TR3 유물·크리스털·조명탄은 뺍니다. 원작에는 없는 효과입니다.
  * **라라 얼굴 텍스처**: `texture/LARA_HEAD.png`(+ `LARA_HEAD_ANGRY.png`, `LARA_HEAD.txt`)를 복제 `HEAD_CLUT`로 머리 폴리곤에만 적용합니다.
  * **가시 방 중복 제거**: `getVisibleRooms()`가 이미 보이는 방의 포털 영역을 합집합으로 병합해 대형 개방 레벨(*부유섬* 등)의 방 목록 넘침 깜박임을 제거했습니다.
  * **애니메이션 텍스처 블렌딩**: `animTexFrac`으로 연속 프레임 간 크로스페이드를 적용합니다. TR1·TR2의 프레임은 30Hz 틱 5개(1/6초), TR3는 60Hz 틱 5개(1/12초)마다 넘어갑니다.
  * **TR3 피 스프레이 (`BloodSpray`)**: 6~13개 플랫 빌보드 입자로 중력·페이드를 24틱 시뮬레이션합니다. 물속에서는 180틱 동안 퍼지는 수평의 붉은 구름(동시에 최대 16개)이며, 물 밖에서 볼 때는 수면보다 먼저 그리고(`renderSubmergedBlood`), 가산 스프라이트에는 물속 안개색을 더하지 않습니다.
  * **하드웨어 클램핑 및 GLES 2 폴백**: 설정(`SETTINGS_VERSION = 11`, v7~v10 호환)을 하드웨어 지원 범위로 제한하고, WSL Mesa D3D12는 수면 품질을 `MEDIUM`으로 상한 제한합니다. SDL2는 GLES 3 미지원 GPU(라즈베리파이 3 VideoCore IV 등)에서 창·컨텍스트 생성을 자동으로 GLES 2로 폴백합니다.

### 12.8 사운드 및 음악

* **중복 디코딩 방지 및 객체별 반복음 정지 (`src/sound.h`)**:
  * `Sound::playAgain()`이 샘플 스트림 생성 전에 재생 중인 `UNIQUE`/`REPLAY` 채널을 재사용해 매 프레임 할당을 제거합니다(정지 대기 채널 제외).
  * `Sound::stop(id, &pos)`로 특정 객체 주소(`&pos`)에 묶인 반복음 채널만 정지합니다(불꽃, 볼더, 플립 효과, 경보, 프로펠러/전기톱, 회전 칼날, 큰 그릇, 스노모빌 용병, 시안 검병, 드래곤).
  * `Sound::noOutput`으로 오디오 장치를 열 수 없을 때 재생 요청을 즉시 폐기해 채널 고갈을 막고, SDL2는 `obtained.samples`에 맞춰 버퍼를 동적 할당합니다.
* **PC 음악 팩 및 효과음**: TR2 PC 음악 팩(`music/TrackNN.ogg`) 자동 탐색, `TRACK_TR2_SECRET(47)`, TR2 컷신 자막 매핑, TR1 누락 효과음(상승 블록·모래·파워업·트랩도어), TR2 환경음·이벤트음(새소리·물방울·시계 종소리·초인종·경보·홍수·샹들리에)을 추가했습니다.

### 12.9 코드 구조 및 알려진 차이

* **헤더 분리**: 게임별 적·오브젝트를 `src/enemy_tr1.h`, `src/enemy_tr2.h`, `src/enemy_tr3.h` 및 `src/objects_tr1.h`, `src/objects_tr2.h`, `src/objects_tr3.h`로 분리하고 공용 코드는 `src/enemy.h`, `src/objects.h`에 유지합니다.
* **알려진 TR3 차이**: 어설트 코스와 랩 최고 기록을 파일에 저장하지 않음. 보트에서 라라가 기울이는 동작, 추진기의 띠 모양 물살, 벽 화염 분사기의 점화 불꽃이 없음. 소피아의 방패는 연기와 고리로 그림. 남극 보트와 쿼드 바이크는 탄 상태로 저장되지 않음. 도끼 부족(`TribesmanAxe`)과 악어는 아직 원작보다 규칙이 단순함. Coastal Village와 Temple Ruins의 전체 정지 트리거는 아무 일도 하지 않음.
* **TR3의 반복 효과음**: 모드 3인 소리는 `Sound::stop(id, &pos)`를 부를 때까지 계속 나므로, 소리를 낸 쪽이 끝날 때 꺼야 함(화염방사병, 청소 로봇, 지진).
* **틱**: `think()` 뒤의 코드는 초당 30번 도므로 틱으로 세고 `Core::deltaTime`을 곱하지 않음(푸나의 번개가 초당 60프레임에서 두 배 오래 걸렸음).
* **TR3 생물 기반 (`src/creature_tr3.h`)**: `CreatureTR3`는 원작 단위(한 바퀴 65536, 제곱 거리)로 초당 30번 판단함. 살아 있을 때 `control()`, 죽었을 때 `die()`·`dying()`, 상대 선택 `chooseFoe()`, `goal`/`required` 상태, 비트로 관리하는 AI 표식, 애니메이션 위에 더하는 `Joint` 회전. `src/humans_tr3.h`, `src/bosses_tr3.h`, `src/mutants_tr3.h`, `src/gym_tr3.h`에서 사용. 함정은 `src/traps_tr3.h`의 `TrapTR3::tick()`, 탈것은 `src/rides_tr3.h`.
* **설정값으로 쓰는 트리거 시간**: `Controller::setTriggerTime()`이 천장 가시·추·불 뿜는 석상의 트리거 시간을 받음. `flags.unused`는 3비트뿐이므로 숫자 자체가 필요한 함정은 직접 보관하고 저장함(`FireHead::time`).
* **박스**: `Character::box`와 `zone`은 0으로 시작함(박스 밖에 놓인 생물에서 초기화되지 않았음). `Level::getRandomBox()`는 박스가 없는 구역이면 `NO_BOX`를 돌려줌(이전에는 0으로 나눔).
* **알려진 소소한 TR2 원작 차이** (본편 진행에 영향 없음):
  * 저택 어설트 코스의 기록 시계가 없습니다.
  * 맞은 방향에 따른 움찔 동작은 TR1에만 있습니다.
  * 저택 엔딩 장면 끝의 화면 페이드가 없습니다.
  * 고정 카메라의 "룩·무기로 벗어날 수 없음" 플래그를 처리하지 않습니다 (TR1·TR2 공통).
  * 물속에 떨어진 조명탄은 바닥에서도 천천히 떠밀려 줍는 위치가 원작과 다소 다를 수 있습니다.
  * 물속에 선 라라를 공격하는 새·박쥐는 물 밖 머리를 노리고 수면 아래로 내려가지 않습니다(수면에 뜬 라라와 비행 구역 제한은 원작과 동일).

---

## 13. 제자리 점프 중 벽 꼭대기로 순간이동하는 문제

### 13.1 증상
벽 바로 앞에서 제자리 점프를 하면 사다리나 모서리를 잡지 않고 꼭대기 바닥에 바로 올라섰습니다(*만리장성* 83번 방: 12,800 위). 가끔씩만 나타났고 빈도는 플랫폼마다 달랐습니다. 액션 키와 전진 키는 관계가 없으며 점프만으로 발생합니다.

### 13.2 원인
1. 제자리 점프(`STATE_UP_JUMP`) 중 라라는 1/30초마다 약 2씩 앞으로 밀려갑니다.
2. `Collision::checkHeight`는 앞쪽 천장이 머리가 아니라 발보다 낮을 때(`info.ceiling > pos.y`)만 벽으로 보았습니다. 그래서 아래쪽이 열린 벽은, 열린 틈의 위쪽 끝이 발보다 높으면 라라를 막지 못했습니다.
3. 공중에서는 몸 가운데 높이로 방을 정합니다. 위쪽 방으로 바뀐 바로 다음 갱신에서 몸 중심이 섹터 경계를 넘으면, 경계 너머 훨씬 위에 있는 그 방의 바닥이 라라의 바닥이 됩니다.
4. 떨어지기 시작할 때 `getStand`가 라라를 그 바닥에 세웁니다.

바로 그 한 번의 갱신에서 경계를 넘어야 하므로, 발생 구간의 폭은 한 프레임에 밀리는 거리와 같습니다. 30fps에서 약 2, 60fps에서 1, 120fps에서 0.5입니다. 플랫폼마다 빈도가 다르고 무작위처럼 보인 이유입니다.

### 13.3 수정
원작의 수직 점프는 앞쪽 천장이 머리 위 끝보다 `192` 넘게 내려오면 막힙니다(TRX `lara/col/jump.c`, `M_UpJump`의 `bad_ceiling`). 이 한도를 `Collision`의 `maxCeiling`으로 받아 앞쪽 검사에만 쓰고, `Lara`는 `stand == STAND_AIR && state == STATE_UP_JUMP`일 때만 `LARA_JUMP_CEILING`(`192`)을 넘깁니다. 나머지 동작은 한도를 넘기지 않으므로 충돌 판정이 이전과 같습니다.

커밋: `4fa8f54`

### 13.4 적용 범위: 제자리 점프만
- 앞·뒤·옆 점프와 달리며 뛰는 점프는 **의도적으로** 그대로 두었습니다. 전 레벨 검사에서 앞 점프도 74곳에서 같은 현상이 나왔지만(제자리 점프는 218곳), 플레이 중에 그 구간에 들기는 어렵습니다. 반면 8.8절의 점프·잡기 규칙은 여러 번 고치며 다듬은 것이라 모두 다시 확인해야 합니다.
- 앞 점프에서 실제로 보고되면 그 상태에도 한도를 넘기고 13.6의 비교를 다시 합니다.
- *51구역* 134번 방(감시탑 아래 구덩이)도 검사에는 나왔지만 들어가는 길이 없습니다.

### 13.5 테스트 위치
옵션으로 게임을 띄운 뒤 먼저 움직이지 말고 점프 키만 누릅니다. 점프하면 위치가 밀려 발생 구간을 벗어나므로 다시 시험할 때는 게임을 새로 띄웁니다. 60fps에서는 표시된 좌표 하나만 바꿉니다.

**처음 보고된 사다리**(*만리장성* 83번 방): 점프 → 공중에서 액션 유지 → 매달린 뒤 전진. 수정 전에는 바로 꼭대기로 올라서고, 이제는 사다리를 잡고 올라갑니다.

```
OpenLara.exe data/wall.tr2 --pos=83,58340.25,24576,67121,85
```

**점프만**: 수정 전에는 모두 순간이동했고, 이제는 뛴 자리로 내려옵니다.

| 게임 | 실행 옵션 (120fps) | 수정 전 상승 | 60fps | 수정 전 동작 |
|---|---|---|---|---|
| TR2 | `wall.tr2 --pos=83,58340.25,24576,66772,90` | 12,800 | x 58339.25 | 꼭대기에 올라섬 |
| TR1 | `END2.PHD --pos=2,34788.25,6400,37076,90` | 5,120 | x 34787.25 | 꼭대기에 올라섬 |
| TR1 | `LEVEL5.PHD --pos=29,42796,256,60400.25,0` | 4,502 | z 60399.25 | 꼭대기에 올라섬 |
| TR2 | `assault.tr2 --pos=0,37076,3833,94235.25,180` | 3,833 | 같음 | 꼭대기에 올라섬 |
| TR1 | `LEVEL7A.PHD --pos=9,24548.25,-6656,54484,90` | 3,584 | x 24547.25 | 꼭대기에 올라섬 |
| TR3 | `COMPOUND.TR2 --pos=65,75564,1280,60388.25,0` | 3,328 | z 60387.25 | 꼭대기에 올라섬 |
| TR3 | `STPAUL.TR2 --pos=58,49179.75,5632,64300,270` | 3,328 | x 49180.75 | 꼭대기에 올라섬 |
| TR1 | `LEVEL3A.PHD --pos=57,45040.25,-512,20692,90` | 2,816 | x 45039.25 | 꼭대기에 올라섬 |
| TR2 | `opera.tr2 --pos=117,63515.75,6656,57132,270` | 2,816 | x 63516.75 | 꼭대기에 올라섬 |
| TR1 | `LEVEL8B.PHD --pos=53,52436,2560,64539.75,180` | 2,560 | z 64540.75 | 꼭대기에 올라섬 |
| TR3 | `ANTARC.TR2 --pos=2,29727.25,-3803,21292,270` | 2,341 | 같음 | 꼭대기에 올라섬 |
| TR1 | `LEVEL8A.PHD --pos=42,49179.75,0,34604,270` | 2,304 | x 49180.75 | 꼭대기에 올라섬 |
| TR3 | `QUADCHAS.TR2 --pos=83,63472.25,1536,45268,90` | 2,304 | x 63471.25 | 꼭대기에 올라섬 |
| TR2 | `living.tr2 --pos=50,67556.25,0,80084,90` | 2,048 | x 67555.25 | 꼭대기에 올라섬 |
| TR2 | `floating.tr2 --pos=63,42980.25,-3072,49964,90` | 7,318 | x 42979.25 | 튀었다가 다시 내려옴 |
| TR3 | `JUNGLE.TR2 --pos=92,44003.75,25607,84180,90` | 5,526 | x 44003.50 | 튀었다가 다시 내려옴 |
| TR3 | `ROOFS.TR2 --pos=159,43820,-18180,50160.25,0` | 5,372 | z 50159.25 | 튀었다가 다시 내려옴 |
| TR3 | `OFFICE.TR2 --pos=14,38884.25,-12032,54060,90` | 4,291 | x 38883.25 | 튀었다가 다시 내려옴 |
| TR2 | `icecave.tr2 --pos=15,49364,7115,50200,180` | 3,991 | z 50200.25 | 튀었다가 다시 내려옴 |
| TR2 | `monastry.tr2 --pos=88,68820,-2048,39951.75,180` | 3,072 | z 39952.75 | 튀었다가 다시 내려옴 |
| TR3 | `RAPIDS.TR2 --pos=18,81892.25,-21760,24364,90` | 2,907 | x 81891 | 튀었다가 다시 내려옴 |
| TR2 | `catacomb.tr2 --pos=3,22524.75,1792,37376,90` | 2,432 | 같음 | 튀었다가 다시 내려옴 |
| TR1 | `LEVEL1.PHD --pos=9,57371.75,6656,56532,270` | 1,996 | x 57372.75 | 튀었다가 다시 내려옴 |

- `JUNGLE.TR2`가 프레임률의 영향을 가장 적게 받고, `assault.tr2`는 두 프레임률에서 좌표가 같습니다.
- 전후를 비교하려면 `4fa8f54` 직전 커밋을 빌드해 다른 이름(예: `OpenLara_before.exe`)으로 새 실행 파일 옆에 두고, 같은 옵션으로 둘 다 실행합니다.

### 13.6 확인
같은 자리에서 같은 점프를 이전 규칙과 새 규칙으로 한 번씩 실행해 끝난 결과를 비교했습니다. 60개 레벨, 60·120fps, 점프만 / 액션 / 액션+전진 조건입니다(`VICT.TR2`는 불러오지 못해 제외).

| 확인 | 결과 |
|---|---|
| 앞서 찾은 218곳 재검사 | 남은 곳 없음 |
| 게임 실행 48회(13.5를 포함한 24곳, 120·60fps) | 순간이동이 수정 전 46회, 수정 후 0회 |
| 비교한 점프 | 4,313,643회 |
| 매달린 횟수 | 수정 전 24,229회, 수정 후 24,247회 |
| 잃은 잡기 / 새로 생긴 잡기 | 8회(4곳) / 26회 |
| 새로 생긴 순간이동 | 0회 |

- 잃은 8회는 앞쪽의 더 낮은 천장 밑으로 밀려 들어가 그곳에 있는 것을 잡던 경우입니다(*Madubu Gorge* 79번·102번 방, *Nevada Desert* 30번 방). 원작 규칙으로도 그 천장에 막히는 자리이므로, 그 아래로 걸어 들어가 뛰면 됩니다.
- 그 밖의 차이는 거의 모두 뛴 자리에 그대로 내려온다는 것입니다. 낮은 천장 밑이나 턱 너머로 조금씩 밀려가지 않습니다.
- **이 수정으로 해결되지 않는 것**: 공중에서 단단한 고정 물체에 옆으로 밀리면 여전히 더 높은 바닥에 올라설 수 있습니다(*난파선 갑판* 15번 방의 물체 옆에서 최대 982). 시험을 물체 안쪽에서 시작할 때도 같습니다. 둘 다 수정 전후가 같으며 플레이 중에 확인된 적은 없습니다.
- Windows에서 13.5의 옵션으로 직접 플레이해 확인했습니다. 수정 전 빌드에서는 재현되고 새 빌드에서는 사라졌습니다.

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
