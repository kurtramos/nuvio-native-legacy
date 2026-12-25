#!/bin/bash
# As travas da conta (sair ou entrar enquanto o Trakt responde nao congela o app) e o
# dono dos pedidos da fila (outra pessoa entra no meio). Ver tests/sessao_trava.c.
# sessao.c, perfis.c, visto.c, contapend.c e vistoep.c de verdade; sem rede.
#   SESSAO_C=<arquivo> CONTAPEND_C=<arquivo>   para provar que o teste ve o defeito
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sessao-trava.XXXXXX")"
trap 'rm -rf "$d"' EXIT
mkdir -p "$d/inc/SDL2" "$d/inc/GLES2"
# visto.c traz ajustes.h, e com ele SDL e GLES: aqui so se usam os tipos.
printf "#pragma once\ntypedef unsigned Uint32; typedef unsigned char Uint8; typedef unsigned long long Uint64;\n" > "$d/inc/SDL2/SDL_stdinc.h"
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
${CC:-cc} ${CFLAGS_TESTE:-} -std=gnu11 -O1 -g -Wall -Wextra -Wno-deprecated-declarations -DNV_GLES_NO_MAC \
  "${SESSAO_C:-src/sessao.c}" src/perfis.c src/visto.c "${CONTAPEND_C:-src/contapend.c}" src/vistoep.c src/js.c src/jsw.c \
  tests/sessao_trava.c -I"$d/inc" -Isrc -lpthread -o "$d/t"
falhou=0
for caso in sair entrar recusada recusado renova lista vistos repetir; do
  if ! "$d/t" "$caso" > "$d/saida" 2>&1; then falhou=1; fi
  grep -v '^\[' "$d/saida" || true
done
[ $falhou = 0 ] || exit 1
echo "sessao_trava ok"
