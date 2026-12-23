#!/bin/bash
# De onde cada musica da LegacyMusic toca: src/lmusica.c e src/lmaddon.c de
# verdade, no caminho do Android, com rede, Kotlin, disco e tocador dublados.
#
#   bash tests/lmusica_fontes.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-lmusica-fontes.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
LMUSICA="${LMUSICA:-src/lmusica.c}"      # para provar que o teste ve um defeito antigo
mkdir -p "$d/inc/SDL2" "$d/inc/GLES2" "$d/dados"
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
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -DNV_ANDROID -DNV_GLES_NO_MAC "$LMUSICA" src/lmaddon.c src/lmaddon_core.c src/lmstudio_core.c \
  src/js.c src/redeurl.c tests/lmusica_fontes.c -I"$d/inc" -Isrc -lpthread -lm -o "$d/t" -O1 -g
"$d/t" "$d/dados" > "$d/saida" 2>&1 || { grep -v '^\[legacymusic\]\|^\[lmaddon\]' "$d/saida"; exit 1; }
grep -v '^\[legacymusic\]\|^\[lmaddon\]' "$d/saida"
