// HOW THE LEGACYMUSIC V3 PLAYER LOOKS, one choice per profile and per device.
//
// Kept apart from Settings: every choice is made on the player itself (Player style, What to
// show, Rotate). The four styles that V1 and V2 do not have are kept here as an "extra" over
// the nearest one they do have (ajustes_lm_skin), so changing the style there still works.
#ifndef NV_LMVISUAL_H
#define NV_LMVISUAL_H

enum { LMV_CAPA = 0, LMV_VINIL, LMV_FIGURA, LMV_POSTER, LMV_FOTO, LMV_FITA, LMV_CAIXA, LMV_MAQUINA, LMV_TELE, LMV_ESTILOS };
enum { LMV_LADO_ESQ = 0, LMV_LADO_DIR, LMV_GIRO_DIR, LMV_GIRO_ESQ };   // TV
enum { LMV_CEL_AUTO = 0, LMV_CEL_PE, LMV_CEL_DEITADO };               // phone and tablet
enum { LMV_VEL_CALMA = 0, LMV_VEL_NORMAL, LMV_VEL_LP, LMV_VEL_SINGLE, LMV_VELS };   // how fast the record turns
enum { LMV_2A_NADA = 0, LMV_2A_SENTIDO, LMV_2A_LEITURA };

typedef struct {
  int extra;        // LMV_FIGURA, LMV_FOTO, LMV_CAIXA, LMV_TELE or -1
  int corDaCapa;    // the record takes the colour of the cover: 1, 0, or -1 = not chosen yet
  int letra;        // lines of lyrics in the player: 0 none, 1, 3
  int numeros;      // the full stats
  int etiqueta;     // the quality label
  int marcas;       // the small marks on the time line of Full photo
  int volume;       // the volume bar (phone and tablet)
  int botaoGirar;   // the Rotate button
  int tv;           // LMV_LADO_* / LMV_GIRO_*
  int cel;          // LMV_CEL_*
  int vel;          // LMV_VEL_*: V2 and V3
  int capaViva;     // the moving cover (lmmove.h): LMM_PARADA, LMM_SUAVE, LMM_VIVA
  int capaModo;     // LMM_DERIVA..LMM_POEIRA
  int capaFilme;    // 1 = my own videos first
  int capaPeca;     // 1 = a piece of the official video
  int capaAnimada;  // 1 = the animated cover of the album, when there is one
  int capaBatida;   // 1 = moves with the bass
} LmVisual;

const LmVisual *lmvisual(void);              // of the present profile
void lmvisual_por(const LmVisual *v);        // changes and saves it
void lmvisual_provar(int tv, int volta);     // a turned TV, not saved until lmvisual_provado(1); (0) goes back to `volta`
void lmvisual_provado(int fica);

int  lmvisual_estilo(void);                  // LMV_*: the style the player shows
void lmvisual_estilo_por(int e);
int  lmvisual_disco(void);                   // 0 = colour of the cover, 1..16 = finish of ajustes_lm_vinil + 1
void lmvisual_disco_por(int d);
int  lmvisual_segunda(void);                 // LMV_2A_*: kept in Settings (Translate, Romanize)
void lmvisual_segunda_por(int s);

float lmvisual_vel(float normal);            // radians a second for the choice; `normal` = what this design always did

// Pure (tests/lmvisual.c).
float lmvisual_vel_de(int vel, float normal);
void lmvisual_padrao(LmVisual *v);
void lmvisual_ler(const char *t, LmVisual *v);
int  lmvisual_escrever(const LmVisual *v, char *t, unsigned n);
int  lmvisual_base(int estilo);              // the ajustes_lm_skin that stands for a style
int  lmvisual_resolver(int extra, int skin); // the style from both
#endif
