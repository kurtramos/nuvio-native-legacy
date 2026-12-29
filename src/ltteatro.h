#ifndef NV_LTTEATRO_H
#define NV_LTTEATRO_H
// THE CINEMA OF LEGACYTUBE (look "Theatre", ltteatro_ui.inc). The room is a picture in two layers,
// like the places of the Stadium: art/teatro/sala.jpg is the dark room and sala-cor.jpg has, in red,
// the light that the LEFT half of the screen throws on it and, in green, that of the right half:
//     pixel = neutral + left light * left colour + right light * right colour
// The mixing runs on a thread of its own, once per video on the screen; the page draws one picture.
// The curved edges of the screen are four thin black masks over the flat thumbnail.
typedef struct { float x, y, w, h; } LttRet;
typedef struct {
  LttRet sala, tela;      // where the picture goes (it may pass the edges) and the screen in it
  float topo, base, lado; // the masks: heights and width, in the same unit
} LttSala;

// --- the sums (tests/ltteatro.c) --------------------------------------------------------------
// The room for a page of `w` x `h`; `emPe` = the upright picture, as wide as the page.
void ltteatro_sala(float w, float h, int emPe, LttSala *s);
// The two colours of a picture, from its 16x16 averages (tex_cores, RGBA): what the left and the
// right half throw on the walls. The black bars of a 4:3 thumbnail do not count.
void ltteatro_luz(const unsigned char c[16 * 16 * 4], float esq[3], float dir[3]);
// THE FILM STRIP: `n` chapters in `larg`, the one playing 2.4 times as wide as the others, none
// narrower than `mn` (then the strip is longer than `larg` and scrolls). Returns the whole width.
float ltteatro_tira(int n, int atual, float larg, float vao, float mn, float *x, float *w);
// How far chapter `i` has played, 0..1.
float ltteatro_capitulo_frac(const double *ini, int n, int i, double dur, double pos);
// The scroll that shows [x, x+w] in `vis`, moving as little as possible.
float ltteatro_rolar(float rol, float x, float w, float vis, float total, float folga);
// "Up next" of the home: the items after `atual` in a row of `n` (going round, never `atual`).
int  ltteatro_seguir(int n, int atual, int *out, int max);
void ltteatro_compor(const unsigned char *n, const unsigned char *c, int px,
                     const unsigned char esq[3], const unsigned char dir[3], unsigned char *rgba);

// --- the picture (GL thread) ------------------------------------------------------------------
// The texture for these colours, or the last one while the new one is being painted. *antes = the
// one that is leaving (0 = none) and *mix = how much of the new one shows, 0..1.
unsigned ltteatro_textura(int emPe, const float esq[3], const float dir[3], unsigned agora, int semEntrada,
                          unsigned *antes, float *mix);
// The four masks of the curved screen: top, bottom, left, right (black shapes in the alpha). 0 = no art.
int  ltteatro_mascaras(int emPe, unsigned t[4]);
void ltteatro_passo(unsigned agora);   // every frame, on any screen: 3 s without use give the memory back
#endif
