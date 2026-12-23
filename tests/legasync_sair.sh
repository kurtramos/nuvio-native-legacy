#!/bin/bash
# Sair da conta com a LegaSync ligada (src/legasync.c de verdade), com disco,
# conta e Drive dublados. Sem rede, sem SDL e sem OpenGL.
#
#   bash tests/legasync_sair.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legasync-sair.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
mkdir -p "$d/inc/SDL2" "$d/inc/GLES2" "$d/dados"
cat > "$d/inc/SDL2/SDL.h" <<'H'
#pragma once
typedef unsigned Uint32; typedef int Sint32; typedef unsigned char Uint8;
typedef union { int type; } SDL_Event;
Uint32 SDL_GetTicks(void);
H
cat > "$d/inc/GLES2/gl2.h" <<'H'
#pragma once
typedef unsigned GLuint, GLenum; typedef int GLint, GLsizei; typedef float GLfloat;
static inline void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei w, GLsizei h, GLint e, GLenum f, GLenum t, const void *p) { (void)a; (void)b; (void)c; (void)w; (void)h; (void)e; (void)f; (void)t; (void)p; }
static inline void glTexSubImage2D(GLenum a, GLint b, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, const void *p) { (void)a; (void)b; (void)x; (void)y; (void)w; (void)h; (void)f; (void)t; (void)p; }
H
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -DNV_GLES_NO_MAC src/legasync.c src/legasync_texto.c src/js.c src/jsw.c tests/legasync_sair.c \
  -I"$d/inc" -Isrc -lpthread -lm -o "$d/t" -O1 -g
mkdir "$d/dados2"
{ "$d/t" "$d/dados" && "$d/t" "$d/dados2" fora; } > "$d/saida" 2>&1 || { cat "$d/saida"; exit 1; }
grep -v '^\[legasync\]' "$d/saida"
