#ifndef NV_TVHOME_H
#define NV_TVHOME_H
#include "catalogo.h"
#include "progresso.h"
#define TVHOME_MAX 24
#define TVHOME_CANAIS 20
#define TVHOME_POPULAR 15   /* titles from Home after Continue watching, only in our own row */
/* Only title identity, public artwork and playback progress cross JNI. */
typedef struct {
  char id[24], type[8], title[160], episodeTitle[120];
  char poster[NV_ARTE_URL_MAX], backdrop[512], logo[512];   /* logo: the title design, "" without one */
  int season, episode, next, popular;
  long long positionMs, durationMs, watchedMs;
} TvHomeItem;
int tvhome_select(const ProgRegistro *records, int count, const CatItem *cards, int cardCount,
                  int profile, int minimum, int completed, TvHomeItem *out, int capacity);
/* Appends up to `limit` Home titles after the n items; none twice. Returns the new count. */
int tvhome_popular(const CatItem *cards, int count, TvHomeItem *out, int n, int capacity, int limit);
#endif
