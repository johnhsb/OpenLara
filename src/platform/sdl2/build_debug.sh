#!/bin/bash
# The debug build, OpenLara_debug: with symbols and the testing options --pos, --give and --activate.
# ./build_debug.sh     GLES, as build.sh
# ./build_debug.sh gl  desktop OpenGL
set -e
cd "$(dirname "$0")"

if [ "$1" = "gl" ]; then
    GAPI="-D_SDL2_OPENGL"
    LIBS="-lGL"
else
    GAPI="-DSDL2_GLES"
    LIBS="-lGLESv2 -lEGL"
fi

clang++ $GAPI -std=c++11 `sdl2-config --cflags` -O1 -g -fno-exceptions -fno-rtti -Wno-invalid-source-encoding -DNDEBUG -DDEBUG -D__SDL2__ main.cpp ../../libs/stb_vorbis/stb_vorbis.c ../../libs/minimp3/minimp3.cpp ../../libs/tinf/tinflate.c -I../../ -o OpenLara_debug `sdl2-config --libs` $LIBS -lm -lrt -lpthread -lasound -ludev
