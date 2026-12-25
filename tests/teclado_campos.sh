#!/bin/bash
# O que a pessoa digita aparece, chega inteiro e chega ao campo certo: o teclado do app
# (src/teclado.c), o campo que o celular pareado ve (src/celbotao.c), quem abre o teclado
# (Arena, "Meu servidor", guia, categorias, nome para os amigos) e a ilha da musica, que nao
# pode tapar a barra da tela (src/lmilha.c). Tudo de verdade; so o desenho, o texto e o
# sistema sao dublados. Sem SDL, sem OpenGL e sem rede.
#
#   bash tests/teclado_campos.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-teclado-campos.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
FONTES="${FONTES:-src}"      # para provar que o teste ve um defeito antigo
mkdir -p "$d/inc/SDL2" "$d/inc/GLES2"
cat > "$d/inc/SDL2/SDL.h" <<'H'
#pragma once
#include <stdint.h>
typedef uint8_t Uint8; typedef uint16_t Uint16; typedef uint32_t Uint32; typedef uint64_t Uint64;
typedef int32_t Sint32; typedef int64_t Sint64; typedef int SDL_Keycode; typedef int SDL_bool;
typedef struct { int scancode; SDL_Keycode sym; } SDL_Keysym;
typedef struct { Uint32 type; Uint8 repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { Uint32 type; char text[32]; } SDL_TextInputEvent;
typedef union { Uint32 type; SDL_KeyboardEvent key; SDL_TextInputEvent text; } SDL_Event;
enum { SDL_KEYDOWN = 0x300, SDL_KEYUP, SDL_TEXTEDITING, SDL_TEXTINPUT };
enum { SDLK_BACKSPACE = 8, SDLK_RETURN = 13, SDLK_ESCAPE = 27, SDLK_SPACE = 32, SDLK_DELETE = 127,
       SDLK_UP = 1000, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_KP_ENTER, SDLK_AC_BACK, SDLK_HOME,
       SDLK_END, SDLK_PAGEUP, SDLK_PAGEDOWN };
Uint32 SDL_GetTicks(void);
H
cat > "$d/inc/GLES2/gl2.h" <<'H'
#pragma once
typedef unsigned GLuint, GLenum; typedef int GLint, GLsizei; typedef float GLfloat;
enum { GL_TEXTURE_2D, GL_UNPACK_ALIGNMENT, GL_RGB, GL_UNSIGNED_BYTE, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER,
       GL_NEAREST, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE };
static inline void glGenTextures(GLsizei n, GLuint *t) { (void)n; *t = 1; }
static inline void glBindTexture(GLenum a, GLuint t) { (void)a; (void)t; }
static inline void glPixelStorei(GLenum a, GLint b) { (void)a; (void)b; }
static inline void glTexParameteri(GLenum a, GLenum b, GLint c) { (void)a; (void)b; (void)c; }
static inline void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei w, GLsizei h, GLint e, GLenum f, GLenum t, const void *p) {
  (void)a; (void)b; (void)c; (void)w; (void)h; (void)e; (void)f; (void)t; (void)p; }
static inline void glTexSubImage2D(GLenum a, GLint b, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, const void *p) {
  (void)a; (void)b; (void)x; (void)y; (void)w; (void)h; (void)f; (void)t; (void)p; }
H
# Quem abre o teclado e quem le o que voltou, tirados das fontes como estao.
corta() { awk -v ini="$2" 'index($0, ini) == 1 { on = 1 } on { print } on && /^}/ { exit }' "$FONTES/$1"; }
bloco() { awk -v ini="$2" -v fim="$3" 'index($0, ini) == 1 { on = 1 } on { print } on && $0 == fim { exit }' "$FONTES/$1"; }
{
  corta arena_ui.inc 'static int arContem(const char *t, const char *q) {'
  corta arena_ui.inc 'static int arListaItens(int *itens, int max) {'
  corta arena_ui.inc 'static void arAtBusca(int a, int b) {'
  echo 'static void arenaLer(void) {'
  bloco arena_ui.inc '  if (arPedindoBusca && !teclado_aberto()) {' '  }'
  echo '}'
  corta arena2_ui.inc 'static void arAtPhEditarFonte(int idx, int campo) {'
  corta lmstudio_ui.c 'static void ptSrvCampo(int c, int b) {'
  echo 'static void servidorLer(void) {'
  bloco lmstudio_ui.c '  if ((buscando || srvCampoEdit >= 0) && !teclado_aberto()) {' '  }'
  echo '}'
  corta guia.c 'static void buscaAbrir(void) {'
  grep '^static const char \*ALFA_NOME\|^#define SP_NOME_LETRAS\|^enum { TK_NADA' "$FONTES/salvospainel.c"
  corta salvospainel.c 'static void tecladoNome(int para, const char *inicial) {'
  echo 'static void nomeSocial(void) {'
  bloco salvospainel.c '        teclado_abrir_com("Como você aparece",' '        return;'
  echo '}'
} > "$d/inc/campos.inc"
[ "$(wc -l < "$d/inc/campos.inc")" -gt 70 ] || { echo "as funcoes dos campos mudaram de nome nas fontes"; cat "$d/inc/campos.inc"; exit 1; }
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-function -DNV_ANDROID -DNV_TOUCH_UI -DNV_GLES_NO_MAC \
  tests/teclado_campos.c "$FONTES/teclado.c" "$FONTES/celbotao.c" "$FONTES/lmilha.c" src/buscanorm.c src/layout.c \
  -I"$d/inc" -I"$FONTES" -Isrc -lm -o "$d/t" -O1 -g
"$d/t"
