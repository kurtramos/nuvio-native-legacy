// THE GLOBE of the radio and of the VPN: the land in dots, a light for every station. One
// texture, painted by the processor only when the globe turns. Main thread.
#ifndef NV_GLOBO_H
#define NV_GLOBO_H
#include "gfx.h"
typedef struct { float lon, lat; } GloboPonto;
// The square `r` holds the whole globe, seen from (lon, lat).
void globo_desenhar(GfxRect r, float lon, float lat, const float cor[3], const GloboPonto *luz, int n, unsigned rev);
// Where a place is on the drawing. 0 = behind the globe.
int  globo_onde(GfxRect r, float lon, float lat, GloboPonto p, float *x, float *y);
// The next step of a turn from `de` to `para`, by the short way round.
float globo_gira(float de, float para, float passo);
// Middle of a country ("PH"). 0 = not in the list.
int  globo_pais(const char *cod, GloboPonto *p);
void globo_soltar(void);
#endif
