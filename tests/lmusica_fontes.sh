#!/bin/bash
# De onde cada musica da LegacyMusic toca: src/lmusica.c e src/lmaddon.c de
# verdade, no caminho do Android e no da LG e da Samsung, com rede, Kotlin,
# disco e tocador dublados.
#
#   bash tests/lmusica_fontes.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-lmusica-fontes.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
LMUSICA="${LMUSICA:-src/lmusica.c}"      # para provar que o teste ve um defeito antigo
mkdir -p "$d/inc/SDL2" "$d/inc/GLES2"
cat > "$d/inc/SDL2/SDL.h" <<'H'
#pragma once
typedef unsigned Uint32; typedef int Sint32; typedef unsigned char Uint8; typedef int SDL_Keycode;
typedef union { int type; } SDL_Event;
Uint32 SDL_GetTicks(void); void SDL_Delay(Uint32 ms);
void *SDL_AndroidGetJNIEnv(void); void *SDL_AndroidGetActivity(void);
H
cat > "$d/inc/GLES2/gl2.h" <<'H'
#pragma once
typedef unsigned GLuint, GLenum; typedef int GLint, GLsizei; typedef float GLfloat;
static inline void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei w, GLsizei h, GLint e, GLenum f, GLenum t, const void *p) { (void)a; (void)b; (void)c; (void)w; (void)h; (void)e; (void)f; (void)t; (void)p; }
static inline void glTexSubImage2D(GLenum a, GLint b, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, const void *p) { (void)a; (void)b; (void)x; (void)y; (void)w; (void)h; (void)f; (void)t; (void)p; }
H
cat > "$d/inc/jni.h" <<'H'
#pragma once
typedef void *jobject, *jclass, *jstring, *jbyteArray, *jmethodID; typedef int jsize; typedef signed char jbyte;
typedef const struct Tabela *JNIEnv;
struct Tabela {
  jclass (*GetObjectClass)(JNIEnv *, jobject); jmethodID (*GetMethodID)(JNIEnv *, jclass, const char *, const char *);
  int (*ExceptionCheck)(JNIEnv *); void (*ExceptionClear)(JNIEnv *); jstring (*NewStringUTF)(JNIEnv *, const char *);
  jobject (*CallObjectMethod)(JNIEnv *, jobject, jmethodID, ...); void (*DeleteLocalRef)(JNIEnv *, jobject);
  jsize (*GetArrayLength)(JNIEnv *, jbyteArray); void (*GetByteArrayRegion)(JNIEnv *, jbyteArray, jsize, jsize, jbyte *);
};
H
# O teste conta os fios que o app cria (conta_create, em tests/lmusica_fontes.c).
cat > "$d/inc/conta.h" <<'H'
#pragma once
#include <pthread.h>
int conta_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *p);
#define pthread_create conta_create
H
um() {   # flag do alvo, pasta dele
  mkdir -p "$d/$2/dados"
  $CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra "$1" -DNV_GLES_NO_MAC -include "$d/inc/conta.h" "$LMUSICA" src/lmaddon.c src/lmaddon_core.c \
    src/lmstudio_core.c src/legacytube_texto.c src/js.c src/redeurl.c tests/lmusica_fontes.c -I"$d/inc" -Isrc -lpthread -lm -o "$d/$2/t" -O1 -g
  "$d/$2/t" "$d/$2/dados" > "$d/$2/saida" 2>&1 || { grep -v '^\[legacymusic\]\|^\[lmaddon\]' "$d/$2/saida"; exit 1; }
  grep -v '^\[legacymusic\]\|^\[lmaddon\]' "$d/$2/saida"
}
r=0
um -DNV_ANDROID android & a=$!
um -UNV_ANDROID outras & b=$!
wait $a || r=1
wait $b || r=1
exit $r
