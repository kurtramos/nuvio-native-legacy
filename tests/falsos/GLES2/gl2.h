// O minimo do GLES2 para os mesmos testes (ver SDL2/SDL.h ao lado): nada desenha.
#pragma once
typedef unsigned GLuint, GLenum; typedef int GLint, GLsizei; typedef float GLfloat;
enum { GL_TEXTURE_2D, GL_UNPACK_ALIGNMENT, GL_RGB, GL_UNSIGNED_BYTE, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER,
       GL_NEAREST, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE };
static inline void glGenTextures(GLsizei n, GLuint *t) { (void)n; *t = 1; }
static inline void glDeleteTextures(GLsizei n, const GLuint *t) { (void)n; (void)t; }
static inline void glBindTexture(GLenum a, GLuint t) { (void)a; (void)t; }
static inline void glPixelStorei(GLenum a, GLint b) { (void)a; (void)b; }
static inline void glTexParameteri(GLenum a, GLenum b, GLint c) { (void)a; (void)b; (void)c; }
static inline void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei w, GLsizei h, GLint e, GLenum f, GLenum t, const void *p) {
  (void)a; (void)b; (void)c; (void)w; (void)h; (void)e; (void)f; (void)t; (void)p; }
static inline void glTexSubImage2D(GLenum a, GLint b, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, const void *p) {
  (void)a; (void)b; (void)x; (void)y; (void)w; (void)h; (void)f; (void)t; (void)p; }
