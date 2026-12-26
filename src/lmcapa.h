// THE COVER OF A SONG, SHARP. Used by both LegacyMusic designs.
//
// Lists bring small pictures: YouTube Music sends 60 to 120 px, YouTube a 4:3 picture
// with black bars. Here the address is turned into the largest one that the size on the
// screen asks for; when that one does not exist, the one from the list stays.
#ifndef NV_LMCAPA_H
#define NV_LMCAPA_H
#include <stddef.h>
#include "gfx.h"

// The address of the same cover for a square of `px` real pixels. Returns `url` itself
// when there is nothing better to ask for. Pure (tests/lmcapa.c).
const char *lmcapa_url(const char *url, int px, char *dst, size_t n);
// The texture for a square of `larg` layout units; `usada` receives the address it came
// from (for tex_aspecto). While the sharp one loads, the small one shows. 0 = none yet.
GLuint lmcapa_tex(const char *url, float larg, char *usada, size_t n);
#endif
