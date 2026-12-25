#!/bin/bash
# O cartao das outras versoes do Nuvio (Ajustes): rolar o que mudou com a seta, a roda
# do mouse e o dedo, e o aviso que nao pode sair cortado. O codigo do cartao e o da
# rolagem por toque (src/ajustes.c) sao os de verdade; o desenho e o texto, dublados.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ovcartao.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
CARTAO="${CARTAO:-src}"               # a pasta dos dois .inc: para provar que o teste ve um defeito
mkdir -p "$d/inc/SDL2"
cat > "$d/inc/SDL2/SDL.h" <<'F'
#pragma once
#include <stdint.h>
typedef uint32_t Uint32; typedef uint64_t Uint64; typedef int SDL_Keycode;
enum { SDLK_BACKSPACE = 8, SDLK_RETURN = 13, SDLK_ESCAPE = 27, SDLK_SPACE = 32, SDLK_DELETE = 127,
       SDLK_UP = 1000, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_KP_ENTER, SDLK_AC_BACK };
Uint32 SDL_GetTicks(void); Uint64 SDL_GetPerformanceCounter(void); Uint64 SDL_GetPerformanceFrequency(void);
F
sed -n '/^enum { AJT_MENU/,/^#include "ajustes_ux_outraver.inc"/p' src/ajustes.c | sed '$d' | sed '$d' > "$d/inc/ajtoque.inc"
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-function -DNV_ANDROID -DNV_TOUCH_UI \
  tests/outraver_cartao.c src/outraverrel.c src/js.c -I"$d/inc" -I"$CARTAO" -Isrc -lm -o "$d/t" -O1 -g
"$d/t"
