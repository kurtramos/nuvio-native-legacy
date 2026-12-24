#!/bin/bash
# As outras versoes do Nuvio (Ajustes): ler a lista do GitHub (src/outraverrel.c)
# e o fluxo de baixar, conferir e instalar (src/outraver.c), com a rede, o Android
# e o relogio dublados.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-outraver.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
AVISOS="-Wall -Wextra -Werror=implicit-function-declaration"
OUTRAVERREL="${OUTRAVERREL:-src/outraverrel.c}"   # para provar que o teste ve um defeito
OUTRAVER="${OUTRAVER:-$PWD/src/outraver.c}"
$CC ${CFLAGS_TESTE:-} $AVISOS tests/outraverrel.c "$OUTRAVERREL" src/js.c -Isrc -lm -o "$d/lista" -O1 -g
"$d/lista"
mkdir -p "$d/inc/SDL2" "$d/inc/sys" "$d/dados"
cat > "$d/inc/SDL2/SDL.h" <<'F'
#pragma once
#include <stdint.h>
typedef uint32_t Uint32; typedef int32_t Sint32;
typedef struct SDL_mutex SDL_mutex; typedef struct SDL_Thread SDL_Thread;
Uint32 SDL_GetTicks(void); void SDL_Delay(Uint32 ms);
SDL_mutex *SDL_CreateMutex(void); int SDL_LockMutex(SDL_mutex *m); int SDL_UnlockMutex(SDL_mutex *m);
SDL_Thread *SDL_CreateThread(int (*f)(void *), const char *nome, void *p); void SDL_DetachThread(SDL_Thread *t);
F
printf '#pragma once\nstruct statvfs { unsigned long f_bsize, f_frsize, f_bavail; };\nint statvfs(const char *c, struct statvfs *s);\n' > "$d/inc/sys/statvfs.h"
$CC ${CFLAGS_TESTE:-} -std=gnu11 $AVISOS -DNV_ANDROID -DOUTRAVER_C="\"$OUTRAVER\"" -include tests/fios.h tests/outraver.c "$OUTRAVERREL" src/castcripto.c src/js.c tests/fios.c \
  -I"$d/inc" -Isrc -lpthread -lm -o "$d/fluxo" -O2 -g
# A saida vai para um arquivo: num cano, o codigo de erro do teste se perderia.
"$d/fluxo" "$d/dados" > "$d/saida" 2>&1 || { grep -v '^\[outraver\]' "$d/saida"; exit 1; }
grep -v '^\[outraver\]' "$d/saida"
