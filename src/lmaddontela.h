// A PAGINA "ADDONS DE MUSICA" (Ajustes > LegacyMusic) e as pecas que o Studio
// tambem usa. O app nao traz nem sugere addon nenhum: ver lmaddon.h.
#ifndef NV_LMADDONTELA_H
#define NV_LMADDONTELA_H
#include "gfx.h"

// O ladrilho de um addon: a primeira letra do nome, com a cor tirada do nome
// (eles nao trazem figura). nome == NULL = YouTube Music (a nota).
void lmaddon_ladrilho(GfxRect r, const char *nome, float a);

#endif
