// THE SONG AND ITS OFFICIAL VIDEO. YouTube Music keeps both, each with an id of its own, and says
// what each id is: the album's song or the official video. It does not say which goes with which,
// so the other one is looked for by the title and the artist (lma_casar: the same rules as the music
// add-ons). NOT SURE = no pair: another recording is never put in its place.
//
// A video is often longer than its song: a story before it, a break, credits after it. SponsorBlock
// knows those parts ("music_offtopic"). Taken out, what is left is the song, and a place in one is a
// place in the other; that is how the words of the song fit the video. When what is left is not as
// long as the song the two do not line up, and nobody pretends that they do.
//
// PRIVACY: the title and the artist, or the YouTube id, go to YouTube Music. Nothing else.
#ifndef NV_LMCLIPE_H
#define NV_LMCLIPE_H
#include "legacytube.h"

enum { LMK_NAO_SEI = 0, LMK_MUSICA = 1, LMK_CLIPE = 2, LMK_OUTRO = 3 };   // what a YouTube id is
typedef struct { char id[24], titulo[200], canal[100], capa[400]; long dur; } LmkVersao;
typedef struct { int tipo; LmkVersao musica, clipe; } LmkPar;   // id "" = there is none, or nobody is sure

// --- pure (tests/lmclipe.c) ---------------------------------------------------------------------
int  lmk_tipo_nome(const char *musicVideoType);          // "MUSIC_VIDEO_TYPE_OMV" -> LMK_CLIPE
int  lmk_tipo_ler(const char *json, const char *id);     // from the answer of "next"
// What goes with a song (quer = LMK_CLIPE) or with a video (LMK_MUSICA) in a page of results: its index, or -1.
int  lmk_escolher(const void *lmpPagina, int quer, const char *titulo, const char *artista, long dur);
double lmk_fora(const LtTrecho *t, int n, double ate);   // seconds without music before `ate`
int    lmk_casa(const LtTrecho *t, int n, double durClipe, double durMusica);   // 1 = they line up
double lmk_para_musica(const LtTrecho *t, int n, double pos);                   // a place in the video -> in the song
double lmk_para_clipe(const LtTrecho *t, int n, double pos);

// --- asking ---------------------------------------------------------------------------------------
void lmk_saber(const char *id, int tipo);                // a page already said what this id is (any thread)
int  lmk_tipo_sabido(const char *id);
// Any thread but the screen's: waits for the network. querMusica / querClipe: which one is needed.
void lmk_par_agora(const LtItem *it, int querMusica, int querClipe, LmkPar *o);
// The screen: 1 = `o` is ready, 0 = being looked for (call again), -1 = no answer now.
int  lmk_par(const LtItem *it, LmkPar *o);
#endif
