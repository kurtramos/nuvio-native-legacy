// RADIO, LEGACYMUSIC AND LEGACYTUBE ON THE HOME SCREEN OF ANDROID TV: what each row shows, and what
// a card opens. A card carries only a kind and an id; the rest stays in a file of this device, and
// only what was published there can be opened. tvhome.h is the row of titles.
#ifndef NV_TVHOMEMAIS_H
#define NV_TVHOMEMAIS_H
#include "jsw.h"
#include "legacytube.h"
#define THM_MAX 20
// 'r' station, 'm' song, 'c' playlist, album or artist, 'v' video, 'l' playlist of videos
typedef struct { char kind, id[64], title[160], sub[110], art[600]; LtItem it; } ThmItem;
unsigned thm_rev(unsigned now);                 // changes when a row has to be made again; asks the network for what is missing
void thm_write(Jsw *w, int profile);            // the three lists, and the file
int  thm_find(int profile, char kind, const char *id, ThmItem *out);
int  thm_id_ok(char kind, const char *id, size_t n);   // pure
#endif
