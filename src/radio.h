// WORLD RADIO: stations from the public directory radio-browser.info, the person's own list and
// the address the music player asks for. A station is a song of the queue of lmusica.h whose id
// starts with "rad:". Nothing of it goes to an account.
#ifndef NV_RADIO_H
#define NV_RADIO_H
#include "legacytube.h"
typedef struct { char uuid[40], nome[96], lugar[64], genero[40], url[400], capa[400], codec[12], cc[3]; int kbps; float lat, lon, mhz; } RadEst;   // lat 999 = not known; mhz 0 = not known, < 30 = AM
#define RAD_MAX 120
#define RAD_MEUS 40
int  radio_ler(const char *json, RadEst *v, int max);          // the answer of the directory
float radio_frequencia(const char *nome);                     // "90.7 Love Radio" -> 90.7, "DZMM 630" -> 0.63
void radio_endereco(char *d, size_t n, const char *cc, const char *tag, const char *nome, int lim);   // the question
void radio_id(const RadEst *e, char d[24]);
void radio_item(const RadEst *e, LtItem *it);                  // and it is remembered for radio_achar
int  radio_achar(const char *id, RadEst *e);                   // any thread
int  radio_eh(const char *id);
// The list of the person, by profile. Main thread.
int  radio_meus(RadEst *v, int max);
int  radio_meu(const char *uuid);
int  radio_meu_alternar(const RadEst *e);                      // 1 = it is in the list now, 0 = out, -1 = full
unsigned radio_meus_revisao(void);
#endif
