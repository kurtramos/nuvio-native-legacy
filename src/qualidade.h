// QUALITY BADGES (Legacy+): what the source Play would open is made of, said on
// the title page BEFORE Play (4K, Dolby Vision, Atmos, 7.1…), the "best source"
// line under the buttons and the "Why this source" panel. The rules are in
// qualsel.h; the choice itself stays the one of streams.c (stream_play_candidata).
// The player's own format row (Settings > Playback) is another thing: it tells
// what is already playing.
//
// All drawing takes the active layer's units. `fone` = the upright phone page,
// whose text is sized in points of its 466 pt wide drawing.
#ifndef NV_QUALIDADE_H
#define NV_QUALIDADE_H
#include <SDL2/SDL.h>
#include "gfx.h"

// Once a frame with the open page: `alvo` is the stream id asked for ("tt1" or
// "tt1:2:3"), `imdb` the title, `serie` 1 for a series. Cheap: it looks at the
// list four times a second and reads a slice of it at a time.
void qualidade_atualizar(const char *alvo, const char *imdb, int serie);
void qualidade_sair(void);           // page closed: the panel goes too

// THE PAGE. Heights are eased, 0 when there is nothing to show; the drawing
// starts at the top left corner. centro 1 = each line centred in `larg`.
float qualidade_selos_altura(float larg, int fone);
void  qualidade_selos_desenhar(float x, float y, float larg, int centro, int fone, float a);
// The badges in one line of their own (landscape pages): the width drawn.
float qualidade_ao_lado(float x, float y, float larg, float h, float a);
float qualidade_linha_altura(int fone);
int   qualidade_linha_tem(void);     // the line is there to take the focus
GfxRect qualidade_linha_desenhar(float x, float y, float larg, int fone, float foco, float a);

// OK on the line. 1 = the panel opened; 0 = nothing to explain: open the sources.
int  qualidade_painel_abrir(void);
int  qualidade_painel_aberto(void);  // takes the keys
int  qualidade_painel_na_tela(void); // also while it leaves
void qualidade_painel_fechar(void);
void qualidade_painel_soltar_ok(void);
void qualidade_painel_evento(const SDL_Event *e);
void qualidade_painel_desenhar(int fone);
enum { QUAL_NADA = 0, QUAL_TOCAR, QUAL_FONTES };
int  qualidade_painel_pediu(void);   // once

// HOME: what a title showed the last time its page was open. Returns the width
// (0 = never seen, or turned off). a = 0 only measures.
float qualidade_home(const char *imdb, int serie, int fone, float x, float y, float larg, float h, float a);

// SETTINGS PREVIEW: a fixed sample (4K, Dolby Vision, Atmos, 7.1; faded ones when
// asked) in the chosen style. Returns the width.
float qualidade_amostra(int estilo, int apagados, float x, float y, float larg, float h, float a);
#endif
