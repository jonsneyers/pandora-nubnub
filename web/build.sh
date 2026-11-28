#!/bin/bash
# Web build of Pandora NubNub (Emscripten + SDL2 ports)
set -e
cd "$(dirname "$0")"
mkdir -p out
SRC="src/sdl12compat.cpp src/webui.cpp src/util.cpp src/geom.cpp src/text.cpp src/menu.cpp src/sound.cpp src/game.cpp src/draw.cpp src/main.cpp"
FLAGS="${OPT:--O2} --profiling-funcs -Isrc -DPANDORA -D__LINUX__ -sUSE_SDL=2 -sUSE_SDL_IMAGE=2 -sSDL2_IMAGE_FORMATS=[\"png\"] -sUSE_SDL_TTF=2 -sUSE_SDL_MIXER=2 -sSDL2_MIXER_FORMATS=[\"ogg\",\"mod\"] -fexceptions"
emcc -c src/SDL_gfx/SDL_gfxPrimitives.c -o out/SDL_gfxPrimitives.o -O2 -std=gnu89 -Wno-implicit-int -Isrc -sUSE_SDL=2
emcc -c src/SDL_gfx/SDL_framerate.c -o out/SDL_framerate.o -O2 -Isrc -sUSE_SDL=2
emcc -c src/SDL_gfx/neon_fallback.c -o out/neon_fallback.o -O2 -sUSE_SDL=2
em++ $FLAGS $SRC out/SDL_gfxPrimitives.o out/SDL_framerate.o out/neon_fallback.o -o out/nubnub.js \
  -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=1048576 \
  -lidbfs.js -sEXPORTED_RUNTIME_METHODS=[\"FS\",\"callMain\"] -sEXPORTED_FUNCTIONS=[\"_main\"] -sFORCE_FILESYSTEM \
  --preload-file gfx@/app/gfx --preload-file music@/app/music --preload-file sound@/app/sound \
  --preload-file icon.png@/app/icon.png --preload-file fonts@/usr/share/fonts/truetype
rm -f out/*.o
cp shell/index.html out/index.html
cp shell/manifest.webmanifest out/manifest.webmanifest
cp icon.png out/icon.png
