// THE PAGES OF JANUARY 2027 (approved mockups "New features January 2027", version 2): VPN,
// world radio, My Files, My channels, phone remote, Last.fm, TV Home screen and sharper anime.
// One full page over the app, made with the page kit; app.c opens and plays what is asked here.
// Each page has its own p27_*.inc. Main thread only.
#ifndef NV_P27_H
#define NV_P27_H
#include <SDL2/SDL.h>
#include <stddef.h>
enum { P27_NADA = 0, P27_VPN, P27_RADIO, P27_ARQUIVOS, P27_CANAIS, P27_CONTROLE, P27_LASTFM, P27_CASA, P27_ANIME, P27_CASAVIVO, P27_N };
int  p27_tem(int pag);                  // this device has it
void p27_arte(const char *dir);         // the folder of the art of the package
int  p27_aberto(void);
void p27_radio_aparelho(void);   // the radio page, on the radio itself: a station is playing
void p27_abrir(int pag);
void p27_casa_tv(void);                 // the Home button of the remote: Nuvio is the home screen of this TV
void p27_fechar(void);
void p27_evento(const SDL_Event *e);
void p27_passo(Uint32 agora);           // each frame, open or not
void p27_desenhar(Uint32 agora);
void p27_avisar(const char *s);
const char *p27_estado(int pag);        // the value at the right of its row in Settings ("" = none)
// What app.c has to do. The texts live until the next call of p27_passo.
enum { P27P_NADA = 0, P27P_VIDEO, P27P_PAUSAR, P27P_CANAL, P27P_LINK, P27P_TELA };   // LINK: url is a link of deeplink.h; TELA: id = inicio, musica, tube, arena, perfil
typedef struct { int que; char id[64], tipo[8], titulo[200], sub[200], capa[512]; int t, e; double ini; char url[2048], cab[500]; } P27Pedido;
int  p27_pediu(P27Pedido *p);
int  p27_anime_nivel(void);             // sharper anime: the choice, never more than this device takes
void p27_anime_pesou(int nivel);
int  p27_vpn_ligada(void);              // for the small shield beside the clock
#endif
