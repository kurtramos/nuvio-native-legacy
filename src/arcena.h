#ifndef NV_ARCENA_H
#define NV_ARCENA_H
// THE STADIUM OF THE LEGACY ARENA (look V2): each place is a picture in three layers, painted here
// with the colours of the two teams. art/arena/<place>.jpg is the place with no team light;
// <place>-cor.jpg has the light of the home colour in red and of the away colour in green:
//     pixel = neutral + home light * home colour + away light * away colour
// The mixing runs on a thread of its own; the page only uploads the result and draws ONE picture.
enum { ARCENA_QUADRA = 0, ARCENA_GELO, ARCENA_LISO, ARCENA_CAMPO, ARCENA_AMERICANO, ARCENA_GRAMA,
       ARCENA_ANTES, ARCENA_CESTAS, ARCENA_CESTAS_GELO,
       ARCENA_CAPA, ARCENA_CAPA_PE,          // the two sheets of the Front page (arena_capa.inc), wide and upright
       ARCENA_N };
typedef struct { float x, y, w, h; } ArcQuadro;   // fractions of the picture

int   arcena_lugar(int esporte);                  // JG_ESP_* -> a place with a board
float arcena_aspecto(int lugar, int emPe);        // width / height of the whole picture
ArcQuadro arcena_quadro(int lugar, int emPe);     // where the board is
// A point of the court (feet from the middle: x -47..47 along, z -25..25 across) on ARCENA_CESTAS*,
// in fractions of the picture. `alt` = feet above the floor.
void  arcena_projetar(float x, float alt, float z, float *fx, float *fy);
// The picture for a rectangle of `largPx` real pixels and width/height `asp` (wider than the picture:
// the bottom is cut). While it is painted: an older or the small picture, 0 without one. *alfa = 0..1, the entrance.
unsigned arcena_obter(int lugar, int emPe, float asp, float largPx, const float *casa, const float *fora,
                      unsigned agora, int semEntrada, float *alfa);
void  arcena_passo(void);     // GL thread, once per frame: at most one upload
void  arcena_soltar(void);    // GL thread: the page closed, free the textures

// The mixing itself (tests/arcena.c): `f` pixels of the picture become one (1, 2, 3...).
void  arcena_compor(const unsigned char *n, const unsigned char *c, int w, int linhas, int f,
                    const unsigned char casa[3], const unsigned char fora[3], unsigned char *rgba);
#endif
