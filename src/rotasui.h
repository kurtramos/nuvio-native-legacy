// The pages of the franchise road maps (rotas.h): the map itself, the card of a stop, the
// choice of maps (Settings > Home) and the person's own maps. Also the row on Home and the
// card at the end of a film. app.c opens and plays what is asked for here.
#ifndef NV_ROTASUI_H
#define NV_ROTASUI_H
#include <SDL2/SDL.h>
#include "colecoes.h"
#include "gfx.h"
#define ROTASUI_GRUPO "roadmaps"     // groupId of the row on Home
typedef struct { char id[48], tipo[8]; int t, e, detalhes; } RotaPedido;   // detalhes: 1 = its page, 2 = open the map of the card
// Weak: Home and LegaSync are also built without this page (tests).
#define ROTAS_FRACO __attribute__((weak))

void rotasui_passo(Uint32 agora);                 // each frame: file, progress, the row on Home
void rotasui_recarregar(void) ROTAS_FRACO;                    // LegaSync brought another copy
int  rotasui_aberto(void);
void rotasui_abrir(const char *id) ROTAS_FRACO;               // one map
void rotasui_abrir_escolha(void);                 // the choice of maps
void rotasui_fechar(void);
void rotasui_evento(const SDL_Event *e);
void rotasui_desenhar(Uint32 agora);
int  rotasui_pediu(RotaPedido *p);
void rotasui_receber(const char *cod);            // a friend's map: the code or the whole link
void rotasui_avisar(const char *s);               // a short line at the bottom of the page
// Home: is this folder a road map? Its card, over the picture; the texts of the banner.
int  rotasui_pasta(const ColFolder *f) ROTAS_FRACO;
void rotasui_cartao(const ColFolder *f, GfxRect r, float alfa) ROTAS_FRACO;
int  rotasui_banner(const ColFolder *f, char *meta, size_t nm, char *linha, size_t nl) ROTAS_FRACO;
// End of a film (or of the last episode of a stop).
int  rotasui_fim_oferecer(const char *id, const char *tipo, int t, int e, int segundos);   // 1 = the card is up
int  rotasui_fim_aberto(void);
int  rotasui_fim_mapa(char *d, size_t n);         // the map of the last card (asked with detalhes == 2)
void rotasui_fim_fechar(void);
void rotasui_fim_evento(const SDL_Event *e);
void rotasui_fim_desenhar(Uint32 agora);
#endif
