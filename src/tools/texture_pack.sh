#!/bin/bash
# Builds an upscaled texture pack for the levels of a game folder.
#
#   texture_pack.sh [--yes] <game folder> [upscaler] [scale] [model] [format]
#   texture_pack.sh --check [upscaler] [scale] [model] [format]
#
# 1. checks all that the work needs, shows what is missing and asks before it installs it: OpenLara (next to this
#    script, else the build of src/platform/sdl2, built when there is none) and its libraries, ffmpeg, the upscaler and
#    the Vulkan driver it runs on
# 2. writes the original texture tiles of every level to <game folder>/texture/original/ (OL_DUMP_TEXTURES=1, drawn in
#    software without a window)
# 3. with an upscaler given, upscales them with Real-ESRGAN into <game folder>/texture/, where OpenLara takes them in
#    place of the original tiles. Other pictures there (LARA_HEAD.png) stay as they are
#
# upscaler: auto (looks for Real-ESRGAN, downloads it to ~/.local/share/openlara/realesrgan when there is none) or the
#           path of realesrgan-ncnn-vulkan (the .exe of Windows works from WSL on the GPU of Windows)
# scale:    4 (default) or 2 (the x4 result scaled down, a quarter of the texture memory)
# model:    realesrgan-x4plus (default) or realesrgan-x4plus-anime
# format:   jpg (default, about a tenth of the size of PNG, the cut-outs come from the original tiles) or png
#
# --check   only checks (upscaler: auto): exit 0 when all is there, 1 when something is missing, 2 when the system
#           can't do it
# --yes     installs what is missing without asking
set -e

usage() { sed -n '2,/^set -e/{s/^# \{0,1\}//;/^set -e/!p}' "$0"; }
fail() { echo "$1" >&2; exit "${2:-1}"; }
have() { command -v "$1" > /dev/null 2>&1; }

MODE=ask
ARGS=()
for arg in "$@"; do
    case "$arg" in
        --check)   MODE=check ;;
        --yes|-y)  MODE=yes ;;
        --help|-h) usage; exit 0 ;;
        -*)        usage; fail "unknown option: $arg" ;;
        *)         ARGS+=("$arg") ;;
    esac
done

if [ $MODE = check ]; then
    ARGS=("" "${ARGS[@]}") # no game folder
    ARGS[1]=${ARGS[1]:-auto}
elif [ -z "${ARGS[0]}" ]; then
    usage
    exit 1
fi

ESRGAN=${ARGS[1]}
SCALE=${ARGS[2]:-4}
MODEL=${ARGS[3]:-realesrgan-x4plus}
FORMAT=${ARGS[4]:-jpg}
HERE=$(cd "$(dirname "$0")" && pwd)
GAMEDIR=$HERE # of OpenLara, build.sh and install-deps.sh
[ -x "$HERE/OpenLara" ] || [ ! -d "$HERE/../platform/sdl2" ] || GAMEDIR=$(cd "$HERE/../platform/sdl2" && pwd)
BIN=$GAMEDIR/OpenLara
TOOLS=${XDG_DATA_HOME:-$HOME/.local/share}/openlara/realesrgan

[ "$(uname -s)" = Linux ] || fail "This script is for Linux and WSL, this system is $(uname -s)." 2
case "$SCALE" in 2|4) ;; *) fail "scale: 2 or 4, not $SCALE" ;; esac
case "$FORMAT" in jpg|png) ;; *) fail "format: jpg or png, not $FORMAT" ;; esac

# the levels, before any download: the folders are data and cuts (TR3), DATA on some discs
LEVELS=()
if [ $MODE != check ]; then
    GAME=$(cd "${ARGS[0]}" 2> /dev/null && pwd) || fail "no such folder: ${ARGS[0]}"
    for level in "$GAME"/[dD][aA][tT][aA]/* "$GAME"/[cC][uU][tT][sS]/*; do
        case "$level" in
            *.[tT][rR]2|*.[pP][hH][dD]|*.[tT][rR]4) [ -f "$level" ] && LEVELS+=("${level#"$GAME"/}") ;;
        esac
    done
    [ ${#LEVELS[@]} -gt 0 ] || fail "no levels (.PHD, .TR2, .TR4) in the data folder of $GAME"
    mkdir -p "$GAME/texture" && [ -w "$GAME/texture" ] || fail "can't write to $GAME/texture"
fi

WSL=
grep -qi microsoft /proc/version 2> /dev/null && have wslpath && WSL=1

# ---- what is missing ----

NEED=()     # packages by what they give, see pkg()
TODO=()     # what will be done, for the user
BUILD= LIBS= DOWNLOAD=
need() { NEED+=("$1"); TODO+=("install $2"); }

# OpenLara itself
canBuild() {
    have clang++ && have sdl2-config && have strip || return 1
    printf '#include <SDL2/SDL.h>\n#include <GL/gl.h>\n#include <GLES3/gl3.h>\n#include <EGL/egl.h>\n#include <alsa/asoundlib.h>\n#include <libudev.h>\nint main(int, char**) { return 0; }\n' |
        clang++ -x c++ - $(sdl2-config --cflags --libs) -lGL -lGLESv2 -lEGL -lasound -ludev -o /dev/null > /dev/null 2>&1
}
if [ ! -x "$BIN" ]; then
    [ -f "$GAMEDIR/main.cpp" ] || fail "OpenLara is not next to this script: put both in one folder."
    canBuild || need build "the compiler and the libraries to build OpenLara"
    BUILD=1
    TODO+=("build $BIN")
fi
if [ -x "$GAMEDIR/install-deps.sh" ]; then
    code=0
    out=$("$GAMEDIR/install-deps.sh" --check 2>&1) || code=$?
    [ $code -lt 2 ] || fail "$out" 2
    if [ $code = 1 ]; then
        LIBS=1
        TODO+=("install the libraries of OpenLara ($(echo "$out" | sed -n 's/^Missing: *//p'))")
    fi
fi

# the upscaler
findUpscaler() {
    local names=(realesrgan-ncnn-vulkan) name dir
    [ -n "$WSL" ] && names=(realesrgan-ncnn-vulkan.exe realesrgan-ncnn-vulkan) # Vulkan has no GPU inside of WSL
    for name in "${names[@]}"; do
        if have "$name"; then command -v "$name"; return; fi
        for dir in "$TOOLS" "$HOME/tools/realesrgan"; do
            if [ -f "$dir/$name" ]; then echo "$dir/$name"; return; fi
        done
    done
}
isExe() { case "$1" in *.[eE][xX][eE]) return 0 ;; esac; return 1; }

if [ -n "$ESRGAN" ]; then
    if [ "$ESRGAN" = auto ]; then
        ESRGAN=$(findUpscaler)
        if [ -z "$ESRGAN" ]; then
            [ "$(uname -m)" = x86_64 ] || fail "There is no ready Real-ESRGAN for $(uname -m): build https://github.com/xinntao/Real-ESRGAN-ncnn-vulkan and give its path, or upscale texture/original on a PC." 2
            # the builds with the models in them, https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0
            if [ -n "$WSL" ]; then
                DOWNLOAD=realesrgan-ncnn-vulkan-20220424-windows.zip
                SHA256=abc02804e17982a3be33675e4d471e91ea374e65b70167abc09e31acb412802d
                ESRGAN=$TOOLS/realesrgan-ncnn-vulkan.exe
            else
                DOWNLOAD=realesrgan-ncnn-vulkan-20220424-ubuntu.zip
                SHA256=e5aa6eb131234b87c0c51f82b89390f5e3e642b7b70f2b9bbe95b6a285a40c96
                ESRGAN=$TOOLS/realesrgan-ncnn-vulkan
            fi
            have curl || have wget || need curl "curl"
            have unzip || have python3 || need unzip "unzip"
            TODO+=("download Real-ESRGAN (45 MB) to $TOOLS")
        fi
    elif [ -f "$ESRGAN" ]; then
        ESRGAN=$(realpath "$ESRGAN") # the work goes on in the game folder
    elif have "$ESRGAN"; then
        ESRGAN=$(command -v "$ESRGAN")
    else
        fail "no such upscaler: $ESRGAN (auto looks for one or downloads it)"
    fi

    if isExe "$ESRGAN"; then
        [ -n "$WSL" ] || fail "$ESRGAN is for Windows, it runs from WSL only"
    else
        PATH=$PATH:/sbin:/usr/sbin # ldconfig
        ldconfig -p 2> /dev/null | grep -q 'libvulkan\.so\.1 ' || need vulkan "the Vulkan loader"
        ldconfig -p 2> /dev/null | grep -q 'libgomp\.so\.1 ' || need gomp "libgomp"
        if [ -z "$VK_ICD_FILENAMES$VK_DRIVER_FILES" ] &&
           ! ls /usr/share/vulkan/icd.d/*.json /etc/vulkan/icd.d/*.json 2> /dev/null | grep -q .; then
            need icd "the Vulkan drivers"
        fi
        if [ -n "$WSL" ] || ! ls /dev/dri/renderD* > /dev/null 2>&1; then
            echo "note: Vulkan finds no GPU here, $(basename "$ESRGAN") will be very slow"
        fi
    fi

    if [ "$SCALE" != 4 ] || [ "$FORMAT" = jpg ]; then
        have ffmpeg || need ffmpeg "ffmpeg"
    fi
fi

# the packages of a need
pkg() {
    case "$PM:$1" in
        apt:build)     echo clang libsdl2-dev libgl-dev libgles-dev libegl-dev libasound2-dev libudev-dev ;;
        dnf:build)     echo "clang 'pkgconfig(sdl2)' libglvnd-devel alsa-lib-devel systemd-devel" ;;
        zypper:build)  echo "clang 'pkgconfig(sdl2)' Mesa-libGL-devel Mesa-libGLESv2-devel Mesa-libEGL-devel alsa-devel systemd-devel" ;;
        pacman:build)  echo clang sdl2-compat libglvnd alsa-lib systemd-libs ;;
        apt:vulkan)    echo libvulkan1 ;;
        dnf:vulkan)    echo vulkan-loader ;;
        zypper:vulkan) echo libvulkan1 ;;
        pacman:vulkan) echo vulkan-icd-loader ;;
        apt:icd|dnf:icd) echo mesa-vulkan-drivers ;;
        zypper:icd)    echo libvulkan_lvp libvulkan_radeon libvulkan_intel ;;
        pacman:icd)    echo vulkan-swrast vulkan-radeon vulkan-intel ;;
        dnf:gomp|pacman:gomp) echo libgomp ;;
        *:gomp)        echo libgomp1 ;;
        dnf:ffmpeg)    echo ffmpeg-free ;;
        *)             echo "$1" ;; # curl, unzip, ffmpeg
    esac
}

INSTALL=
if [ ${#NEED[@]} -gt 0 ]; then
    SUDO=
    if [ "$(id -u)" -ne 0 ]; then have sudo && SUDO="sudo "; fi
    if   have apt-get; then PM=apt;    INSTALL="${SUDO}apt-get update && ${SUDO}apt-get install -y"
    elif have dnf;     then PM=dnf;    INSTALL="${SUDO}dnf install -y"
    elif have zypper;  then PM=zypper; INSTALL="${SUDO}zypper --non-interactive install"
    elif have pacman;  then PM=pacman; INSTALL="${SUDO}pacman -Syu --needed --noconfirm" # Arch installs on an up to date system
    fi
    if [ -n "$INSTALL" ]; then
        for n in "${NEED[@]}"; do INSTALL="$INSTALL $(pkg "$n")"; done
    fi
fi

if [ ${#TODO[@]} -gt 0 ]; then
    echo "Missing, to do:"
    printf '  - %s\n' "${TODO[@]}"
    [ -n "$INSTALL" ] && echo "Install command: $INSTALL"
    [ $MODE = check ] && exit 1
    if [ ${#NEED[@]} -gt 0 ] && [ -z "$INSTALL" ]; then
        fail "No known package manager (apt, dnf, zypper, pacman): install the above, then start again."
    fi
    if [ $MODE = ask ]; then
        printf "Do it now? [y/N] "
        read -r answer || answer=
        case "$answer" in y|Y|yes|YES) ;; *) echo "Nothing installed."; exit 1 ;; esac
    fi
fi

# ---- set up ----

TMP=$(mktemp -d)
WORK=
trap 'rm -rf "$TMP" ${WORK:+"$WORK"}' EXIT
trap 'exit 130' INT TERM

if [ -n "$INSTALL" ]; then
    eval "$INSTALL" || fail "the packages were not installed"
fi
if [ -n "$BUILD" ]; then
    echo "build OpenLara"
    (cd "$GAMEDIR" && bash ./build.sh) || fail "the build of OpenLara failed"
fi
if [ -n "$LIBS" ] || { [ -n "$BUILD" ] && [ -x "$GAMEDIR/install-deps.sh" ]; }; then
    "$GAMEDIR/install-deps.sh" --yes || fail "the libraries of OpenLara are missing"
fi

if [ -n "$DOWNLOAD" ]; then
    url=https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/$DOWNLOAD
    echo "download $url"
    if have curl; then
        curl -fL --retry 3 -o "$TMP/esrgan.zip" "$url" || fail "the download failed"
    else
        wget -O "$TMP/esrgan.zip" "$url" || fail "the download failed"
    fi
    echo "$SHA256  $TMP/esrgan.zip" | sha256sum -c --status || fail "the download is damaged (SHA-256), nothing installed"
    mkdir "$TMP/esrgan"
    if have unzip; then
        unzip -q "$TMP/esrgan.zip" -d "$TMP/esrgan"
    else
        python3 -I -m zipfile -e "$TMP/esrgan.zip" "$TMP/esrgan"
    fi
    chmod +x "$TMP/esrgan/$(basename "$ESRGAN")" # the zip of Linux has no such flag
    mkdir -p "$TOOLS"
    cp -r "$TMP/esrgan/." "$TOOLS/"
fi

if [ -n "$ESRGAN" ]; then
    # does it start at all (the libraries, the Vulkan driver of Windows, WSL allowed to run Windows programs)
    [ -x "$ESRGAN" ] || fail "$ESRGAN is not executable: chmod +x it"
    out=$("$ESRGAN" -h 2>&1 < /dev/null) || true # the help exits with an error
    case "$out" in
        *model-name*) ;;
        *) echo "$out"; fail "$ESRGAN does not start" ;;
    esac
    models=$(dirname "$(realpath "$ESRGAN")")/models
    if [ -d "$models" ] && ! [ -f "$models/$MODEL.param" -a -f "$models/$MODEL.bin" ]; then
        fail "no model $MODEL in $models"
    fi
fi

if [ $MODE = check ]; then
    echo "All that the texture pack needs is there${ESRGAN:+ (upscaler: $ESRGAN)}."
    exit 0
fi

# ---- the original tiles ----

cd "$GAME"
mkdir "$TMP/home" # the settings and saves of the user stay out of it
export XAUTHORITY=${XAUTHORITY:-$HOME/.Xauthority}

# The tiles are made by the CPU: the software renderer is enough, and under WSL the game would take the GPU through D3D12
dump() {
    { HOME="$TMP/home" OL_DUMP_TEXTURES=1 SDL_AUDIODRIVER=dummy GALLIUM_DRIVER=llvmpipe LIBGL_ALWAYS_SOFTWARE=1 \
        timeout 300 env "$@" "$BIN" -l "$level" > "$TMP/log" 2>&1 < /dev/null; } 2> /dev/null &&
        grep -q '^save texture/original/' "$TMP/log"
}

VIDEO=SDL_VIDEODRIVER=offscreen
FAILED=()
for level in "${LEVELS[@]}"; do
    echo "export $level"
    if ! dump $VIDEO; then
        # an SDL without the offscreen driver: with a window
        if [ -n "$VIDEO" ] && [ ! -s "$TMP/tiles" ] && dump; then
            VIDEO=
        else
            tail -n 15 "$TMP/log"
            echo "no tiles from $level"
            FAILED+=("$level")
            continue
        fi
    fi
    sed -n 's/^save //p' "$TMP/log" >> "$TMP/tiles"
done

[ -s "$TMP/tiles" ] || fail "no level gave its tiles, see the messages above"

finish() {
    echo "$1"
    [ ${#FAILED[@]} -eq 0 ] || fail "without these levels: ${FAILED[*]}"
    exit 0
}
[ -n "$ESRGAN" ] || finish "the original tiles are in $GAME/texture/original"

# ---- the upscaled ones, in a folder of their own until they are done ----

WORK=$(mktemp -d "$GAME/texture/.pack.XXXXXX")
mkdir "$WORK/in" "$WORK/out"
while IFS= read -r f; do cp "$f" "$WORK/in/"; done < "$TMP/tiles"

osPath() { if isExe "$ESRGAN"; then wslpath -w "$1"; else echo "$1"; fi; }

echo "upscale x4 with $MODEL"
"$ESRGAN" -i "$(osPath "$WORK/in")" -o "$(osPath "$WORK/out")" -n "$MODEL" -s 4 -f png < /dev/null || true

for f in "$WORK"/in/*.png; do # its exit code doesn't tell
    [ -s "$WORK/out/${f##*/}" ] || fail "the upscaler made no ${f##*/}, see its messages above. $GAME/texture is as it was"
done

SIZE=$((256 * SCALE))
if [ "$SCALE" != 4 ] || [ "$FORMAT" = jpg ]; then
    echo "to x$SCALE $FORMAT"
    mkdir "$WORK/done"
    [ "$FORMAT" = jpg ] && options=(-q:v 3) || options=(-pix_fmt rgba)
    for f in "$WORK"/out/*.png; do
        name=${f##*/}
        ffmpeg -nostdin -loglevel error -y -i "$f" -vf scale=$SIZE:$SIZE:flags=lanczos "${options[@]}" "$WORK/done/${name%.png}.$FORMAT" ||
            fail "ffmpeg failed on $name. $GAME/texture is as it was"
        rm "$f"
    done
else
    mv "$WORK/out" "$WORK/done"
fi

[ "$FORMAT" = jpg ] && other=png || other=jpg
for f in "$WORK/done"/*."$FORMAT"; do
    name=${f##*/}
    mv -f "$f" "texture/$name"
    rm -f "texture/${name%.*}.$other" # the tile of an older pack, the game would take the PNG of the two
done

finish "the texture pack is in $GAME/texture"
