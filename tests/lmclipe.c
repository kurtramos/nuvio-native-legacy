// tests/lmclipe.sh: which song goes with which video, and where in one is a place in the other.
// With "file title artist seconds s|v" it shows what a real page of results gives.
#include "lmclipe.h"
#include "lmpag.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <SDL2/SDL.h>
static Uint32 adianta; static int calado;
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return adianta + (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void SDL_Delay(Uint32 ms) { struct timespec t = { ms / 1000, (long)(ms % 1000) * 1000000L }; nanosleep(&t, NULL); }
static int falhas, pedidos;
#define CHECA(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); falhas++; } } while (0)
void legacytube_acao_pais(const char *a, int m, char *d, size_t n) { (void)m; snprintf(d, n, "%s", a); }
#define LIN(id, tipo, tit, quem, dur) "{\"musicResponsiveListItemRenderer\":{\"overlay\":{\"watchEndpoint\":{\"videoId\":\"" id "\",\"c\":{\"musicVideoType\":\"MUSIC_VIDEO_TYPE_" tipo "\"}}},\"flexColumns\":[{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"" tit "\"}]}}},{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"" quem "\"},{\"text\":\" \xE2\x80\xA2 \"},{\"text\":\"" dur "\"}]}}}]}}"
static const char VIDEOS[] = "{\"c\":[" LIN("aaaaaaaaaa1", "UGC", "Night (lyrics)", "Fan", "3:20") "," LIN("aaaaaaaaaa2", "OMV", "Night (Live)", "Ana", "3:22") "," LIN("aaaaaaaaaa3", "OMV", "Ana - Night (Official Music Video)", "Ana", "3:50") "]}";
static const char SONGS[] = "{\"c\":[" LIN("bbbbbbbbbb1", "ATV", "Night (Remix)", "Ana", "3:20") "," LIN("bbbbbbbbbb2", "ATV", "Night", "Bea", "3:20") "," LIN("bbbbbbbbbb3", "ATV", "Night", "Ana", "3:20") "]}";
static const char SEGUE[] = "{\"x\":{\"playlistPanelVideoRenderer\":{\"n\":{\"musicVideoType\":\"MUSIC_VIDEO_TYPE_OMV\"},\"videoId\":\"cccccccccc1\"}}}";
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) { if (calado) { *st = 0; return NULL; }
  (void)s; (void)c; pedidos++;
  *st = 200;
  if (strstr(u, "/next")) return strdup(strstr(b, "cccccccccc1") ? SEGUE : "{}");
  return strdup(strstr(b, "EgWKAQIQ") ? VIDEOS : SONGS);
}
static int perto(double a, double b) { return fabs(a - b) < 0.05; }
int main(int argc, char **argv) {
  LmpPagina p;
  LmkPar o;
  LtItem it;
  if (argc == 6) {
    FILE *f = fopen(argv[1], "rb");
    char *b = calloc(1, 4u << 20);
    int k;
    if (!f || !b) return 2;
    b[fread(b, 1, (4u << 20) - 1, f)] = 0; fclose(f);
    if (!lmp_ler(b, argv[5][0] == 'v' ? "?v:x" : "?s:x", &p)) { puts("nothing"); return 1; }
    k = lmk_escolher(&p, argv[5][0] == 'v' ? LMK_CLIPE : LMK_MUSICA, argv[2], argv[3], atol(argv[4]));
    for (int i = 0; i < p.nFx && i < 6; i++) printf("%c %d %s '%s' - '%s' %ld\n", i == k ? '>' : ' ', p.fx[i].clipe, p.fx[i].it.id, p.fx[i].it.titulo, p.fx[i].it.canal, p.fx[i].it.duracao);
    if (k > 5) printf("> %d '%s' - '%s' %ld\n", k, p.fx[k].it.titulo, p.fx[k].it.canal, p.fx[k].it.duracao);
    if (k < 0) puts("> none");
    return 0;
  }
  CHECA(lmk_tipo_nome("MUSIC_VIDEO_TYPE_ATV") == LMK_MUSICA && lmk_tipo_nome("MUSIC_VIDEO_TYPE_OMV") == LMK_CLIPE && lmk_tipo_nome("MUSIC_VIDEO_TYPE_UGC") == LMK_OUTRO && !lmk_tipo_nome(""));
  CHECA(lmk_tipo_ler(SEGUE, "cccccccccc1") == LMK_CLIPE && !lmk_tipo_ler(SEGUE, "cccccccccc2") && !lmk_tipo_ler("{", "x"));
  CHECA(lmp_ler(VIDEOS, "?v:x", &p) && p.nFx == 3);
  CHECA(lmk_escolher(&p, LMK_CLIPE, "Night", "Ana", 200) == 2);
  CHECA(lmk_escolher(&p, LMK_CLIPE, "Night", "Bea", 200) < 0 && lmk_escolher(&p, LMK_CLIPE, "Day", "Ana", 200) < 0 && lmk_escolher(&p, LMK_CLIPE, "Night", "Ana", 300) < 0 && lmk_escolher(&p, LMK_CLIPE, "Night", "Ana", 60) == 2);
  lmp_liberar(&p);
  // The music video wins over the lyric video, wherever they stand; alone, the lyric video does.
  { static const char LV[] = "{\"c\":[" LIN("eeeeeeeeee1", "OMV", "Ana - Night (Official Lyric Video)", "Ana", "3:30") "," LIN("eeeeeeeeee2", "UGC", "Night", "Fan", "3:20") "," LIN("eeeeeeeeee3", "OMV", "Night", "Ana", "3:50") "]}";
    static const char LS[] = "{\"c\":[" LIN("eeeeeeeeee1", "OMV", "Ana - Night (Official Lyric Video)", "Ana", "3:30") "]}";
    CHECA(lmp_ler(LV, "?v:x", &p) && lmk_escolher(&p, LMK_CLIPE, "Night", "Ana", 200) == 2); lmp_liberar(&p);
    CHECA(lmp_ler(LS, "?v:x", &p) && lmk_escolher(&p, LMK_CLIPE, "Night", "Ana", 200) == 0); lmp_liberar(&p); }
  // Three parts without music, two of them one over the other: 0-10, 100-115 and 110-120.
  { static const LtTrecho T[] = { { 110, 120, "music_offtopic" }, { 0, 10, "music_offtopic" }, { 50, 55, "sponsor" }, { 100, 115, "music_offtopic" } };
    CHECA(perto(lmk_fora(T, 4, 300), 30) && perto(lmk_fora(T, 4, 105), 15) && perto(lmk_fora(T, 4, 5), 5) && perto(lmk_fora(T, 0, 300), 0));
    CHECA(lmk_casa(T, 4, 230, 200) && lmk_casa(T, 4, 232, 200) && !lmk_casa(T, 4, 240, 200) && lmk_casa(NULL, 0, 200, 202) && !lmk_casa(NULL, 0, 200, 0));
    CHECA(perto(lmk_para_musica(T, 4, 5), 0) && perto(lmk_para_musica(T, 4, 60), 50) && perto(lmk_para_musica(T, 4, 130), 100));
    CHECA(perto(lmk_para_clipe(T, 4, 0), 10) && perto(lmk_para_clipe(T, 4, 50), 60) && perto(lmk_para_clipe(T, 4, 100), 130));
    for (double s = 0; s < 190; s += 0.5) CHECA(perto(lmk_para_musica(T, 4, lmk_para_clipe(T, 4, s)), s)); }
  memset(&it, 0, sizeof it);
  strcpy(it.id, "cccccccccc1"); strcpy(it.titulo, "Night (Official Video)"); strcpy(it.canal, "Ana"); it.duracao = 230;
  lmk_par_agora(&it, 1, 0, &o);
  CHECA(o.tipo == LMK_CLIPE && !strcmp(o.clipe.id, "cccccccccc1") && !strcmp(o.musica.id, "bbbbbbbbbb3") && o.musica.dur == 200 && pedidos == 2);
  lmk_par_agora(&it, 1, 1, &o); CHECA(pedidos == 2 && o.musica.id[0]);   // kept
  strcpy(it.id, "bbbbbbbbbb3"); strcpy(it.titulo, "Night"); it.duracao = 200;   // the search already said it is a song
  { int r = 0; for (int i = 0; i < 400 && !(r = lmk_par(&it, &o)); i++) SDL_Delay(5); CHECA(r == 1 && o.tipo == LMK_MUSICA && !strcmp(o.clipe.id, "aaaaaaaaaa3") && !strcmp(o.musica.id, "bbbbbbbbbb3") && pedidos == 3); }
  strcpy(it.id, "adn:12"); lmk_par_agora(&it, 1, 1, &o); CHECA(!o.musica.id[0] && !strcmp(o.clipe.id, "aaaaaaaaaa3") && pedidos == 4);
  strcpy(it.id, "aaaaaaaaaa1"); lmk_par_agora(&it, 1, 1, &o); CHECA(o.tipo == LMK_OUTRO && !o.musica.id[0] && !o.clipe.id[0] && pedidos == 4);
  // No answer at first, and later it turns out to be somebody's own upload: it must end, not ask for ever.
  { int r = 0, de;
    strcpy(it.id, "ddddddddddd"); calado = 1; lmk_par_agora(&it, 1, 1, &o); CHECA(!o.tipo && lmk_par(&it, &o) == -1);
    calado = 0; adianta = 31000; lmk_saber("ddddddddddd", LMK_OUTRO); de = pedidos;
    for (int i = 0; i < 100 && !(r = lmk_par(&it, &o)); i++) SDL_Delay(5);
    CHECA(r == 1 && o.tipo == LMK_OUTRO && pedidos == de); }
  strcpy(it.id, "loc:1"); CHECA(lmk_par(&it, &o) == -1);
  printf(falhas ? "%d failure(s)\n" : "lmclipe: ok\n", falhas);
  return falhas != 0;
}
