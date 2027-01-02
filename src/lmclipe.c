// See lmclipe.h.
#include "lmclipe.h"
#include "js.h"
#include "lmaddon.h"
#include "lmpag.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int lmk_tipo_nome(const char *s) {
  if (!s || !s[0]) return LMK_NAO_SEI;
  if (strstr(s, "_ATV")) return LMK_MUSICA;
  if (strstr(s, "_OMV") || strstr(s, "_OFFICIAL_SOURCE_MUSIC")) return LMK_CLIPE;
  return LMK_OUTRO;
}
int lmk_tipo_ler(const char *json, const char *id) {
  char s[60] = "", v[40] = "";
  const char *p = json ? strstr(json, "\"playlistPanelVideoRenderer\"") : NULL, *f;
  if (!p || !(p = strchr(p, '{'))) return LMK_NAO_SEI;
  f = js_fim(p);
  if (!js_texto(p, f, "videoId", v, sizeof v) || strcmp(v, id)) return LMK_NAO_SEI;
  return js_texto(p, f, "musicVideoType", s, sizeof s) ? lmk_tipo_nome(s) : LMK_NAO_SEI;
}
// Words over a still picture: the label calls it official too, but it is not the music video.
static int soLetreiro(const char *t) {
  static const char *const P[] = { "lyric", "visualizer", "visualiser", "official audio", NULL };
  for (; *t; t++) for (int i = 0; P[i]; i++) { size_t k = 0; while (P[i][k] && (t[k] | 32) == P[i][k]) k++; if (!P[i][k]) return 1; }
  return 0;
}
int lmk_escolher(const void *pag, int quer, const char *titulo, const char *artista, long dur) {
  const LmpPagina *p = pag;
  int m = -1, mn = 0;
  for (int i = 0; p && i < p->nFx && i < 20; i++) {
    const LmpFaixa *f = &p->fx[i];
    long d = f->it.duracao, clipe = quer == LMK_CLIPE ? d : dur, musica = quer == LMK_CLIPE ? dur : d;
    int n;
    if (f->clipe != quer || !f->it.id[0] || d <= 0) continue;
    // The video may tell a story around the song, or leave a verse out; not more than that.
    if (dur > 0 && (clipe < musica - 40 || clipe > musica + 600)) continue;
    n = lma_casar(titulo, artista, d, f->it.titulo, f->it.canal, d) - i;   // the lengths were judged above
    if (n < 55) continue;
    if (quer == LMK_CLIPE && soLetreiro(f->it.titulo)) n -= 40;   // only when there is nothing better
    if (m < 0 || n > mn) { mn = n; m = i; }
  }
  return m;
}

// --- places --------------------------------------------------------------------------------------
static int fora(const LtTrecho *t) { return !strcmp(t->categoria, "music_offtopic"); }
// The parts may touch or overlap, and come in any order: each second counts once.
double lmk_fora(const LtTrecho *t, int n, double ate) {
  double s = 0.0, pos = 0.0;
  while (pos < ate) {
    double ini = ate, fim = -1.0;
    for (int i = 0; i < n; i++) {
      double a = t[i].ini > pos ? t[i].ini : pos;
      if (!fora(&t[i]) || t[i].fim <= pos || a >= ate) continue;
      if (a < ini || (a == ini && t[i].fim > fim)) { ini = a; fim = t[i].fim; }
    }
    if (fim < 0.0) break;
    if (fim > ate) fim = ate;
    s += fim - ini; pos = fim;
  }
  return s;
}
int lmk_casa(const LtTrecho *t, int n, double clipe, double musica) {
  double d;
  if (clipe < 20.0 || musica < 20.0) return 0;
  d = clipe - lmk_fora(t, n, clipe) - musica;
  return d > -3.5 && d < 3.5;
}
double lmk_para_musica(const LtTrecho *t, int n, double pos) { double r = pos - lmk_fora(t, n, pos); return r > 0.0 ? r : 0.0; }
double lmk_para_clipe(const LtTrecho *t, int n, double pos) {
  double v = 0.0;
  // Walks over the parts: the music between them is what is spent.
  for (int k = 0; k <= n; k++) {
    double ini = 1e12, fim = v;
    for (int i = 0; i < n; i++) if (fora(&t[i]) && t[i].fim > v) { double a = t[i].ini > v ? t[i].ini : v; if (a < ini || (a == ini && t[i].fim > fim)) { ini = a; fim = t[i].fim; } }
    if (pos < ini - v) break;
    pos -= ini - v; v = fim;
  }
  return v + pos;
}

// --- asking --------------------------------------------------------------------------------------
#define N_TIPO 700
#define N_PAR 48
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct { char id[16]; unsigned char t; } tipos[N_TIPO];
static int nTipos, iTipos;
// `tem` 1 = the song was looked for, 2 = the video was. est: 0 free, 1 a thread is asking, 2 done, 3 no answer.
typedef struct { char id[64]; int est, tem; Uint32 em; unsigned uso; LmkPar p; } Ent;
static Ent ents[N_PAR];
static unsigned uso;

static int eYt(const char *id) { return id && strlen(id) == 11 && !strchr(id, ':'); }
static int tipoCom(const char *id) { for (int i = 0; i < nTipos; i++) if (!strcmp(tipos[i].id, id)) return tipos[i].t; return LMK_NAO_SEI; }
int lmk_tipo_sabido(const char *id) { int t; pthread_mutex_lock(&trava); t = tipoCom(id ? id : ""); pthread_mutex_unlock(&trava); return t; }
void lmk_saber(const char *id, int tipo) {
  if (!eYt(id) || tipo == LMK_NAO_SEI) return;
  pthread_mutex_lock(&trava);
  if (!tipoCom(id)) {
    snprintf(tipos[iTipos].id, sizeof tipos[0].id, "%s", id); tipos[iTipos].t = (unsigned char)tipo;
    iTipos = (iTipos + 1) % N_TIPO; if (nTipos < N_TIPO) nTipos++;
  }
  pthread_mutex_unlock(&trava);
}
static char *pedir(const char *metodo, const char *corpo, int *st) {
  static const char *const CAB[] = { "Content-Type: application/json", "Origin: https://music.youtube.com", "Referer: https://music.youtube.com/", NULL };
  char url[96];
  snprintf(url, sizeof url, "https://music.youtube.com/youtubei/v1/%s?prettyPrint=false", metodo);
  return rede_postar_st(url, 8, CAB, corpo, st);
}
static int tipoDe(const LtItem *it, int *mudo) {
  int t = lmk_tipo_sabido(it->id), st = 0;
  size_t n = strlen(it->canal);
  char c[260], *j;
  if (t) return t;
  if (n > 8 && !strcmp(it->canal + n - 8, " - Topic")) t = LMK_MUSICA;   // YouTube's own channel for album songs
  else {
    snprintf(c, sizeof c, "{\"context\":{\"client\":{\"clientName\":\"WEB_REMIX\",\"clientVersion\":\"1.20241202.01.00\",\"hl\":\"en\"}},\"videoId\":\"%s\",\"isAudioOnly\":true}", it->id);
    j = pedir("next", c, &st);
    if (st == 200 && j) { t = lmk_tipo_ler(j, it->id); if (!t) t = LMK_OUTRO; } else *mudo = 1;
    free(j);
  }
  lmk_saber(it->id, t);
  return t;
}
static void versaoDe(const LtItem *it, LmkVersao *v) {
  snprintf(v->id, sizeof v->id, "%s", it->id); snprintf(v->titulo, sizeof v->titulo, "%s", it->titulo);
  snprintf(v->canal, sizeof v->canal, "%s", it->canal); snprintf(v->capa, sizeof v->capa, "%.399s", it->capa);
  v->dur = it->duracao;
}
static int procurarCom(int quer, const char *mais, const char *titulo, const char *artista, long dur, LmkVersao *v) {   // 0 = no answer
  char q[300], id[340], m[16], c[900], *j;
  LmpPagina p;
  int st = 0, k;
  lma_consulta(titulo, artista, q, sizeof q);
  if (!q[0]) return 1;
  snprintf(id, sizeof id, "?%c:%s%s", quer == LMK_CLIPE ? 'v' : 's', q, mais);
  if (!lmp_corpo(id, "", m, sizeof m, c, sizeof c)) return 1;
  j = pedir(m, c, &st);
  if (st == 200 && j && lmp_ler(j, id, &p)) {
    for (int i = 0; i < p.nFx; i++) lmk_saber(p.fx[i].it.id, p.fx[i].clipe);
    if ((k = lmk_escolher(&p, quer, titulo, artista, dur)) >= 0) versaoDe(&p.fx[k].it, v);
    lmp_liberar(&p);
  }
  free(j);
  return st == 200;
}
// The plain words bring the lyric video, the audio over a picture or a TV show first; asked for by
// name, the music video comes first. A few songs only answer to the plain words.
static int procurar(int quer, const char *titulo, const char *artista, long dur, LmkVersao *v) {
  if (quer != LMK_CLIPE) return procurarCom(quer, "", titulo, artista, dur, v);
  if (!procurarCom(quer, " official music video", titulo, artista, dur, v)) return 0;
  return v->id[0] ? 1 : procurarCom(quer, "", titulo, artista, dur, v);
}
static Ent *achar(const char *id) { for (int i = 0; i < N_PAR; i++) if (ents[i].est && !strcmp(ents[i].id, id)) return &ents[i]; return NULL; }
static Ent *lugar(const char *id) {
  Ent *e = achar(id);
  if (e) return e;
  for (int i = 0; i < N_PAR; i++) if (ents[i].est != 1 && (!e || !ents[i].est || (e->est && ents[i].uso < e->uso))) e = &ents[i];
  if (e) { memset(e, 0, sizeof *e); snprintf(e->id, sizeof e->id, "%s", id); }
  return e;
}
void lmk_par_agora(const LtItem *it, int querM, int querC, LmkPar *o) {
  int tem = 0, mudo = 0, de, tipoAntes;
  Ent *e;
  memset(o, 0, sizeof *o);
  if (!it->id[0] || !strncmp(it->id, "loc:", 4) || !strncmp(it->id, "sub:", 4) || !strncmp(it->id, "rad:", 4)) return;
  pthread_mutex_lock(&trava);
  if ((e = achar(it->id))) { *o = e->p; tem = e->tem; e->uso = ++uso; }
  pthread_mutex_unlock(&trava);
  de = tem; tipoAntes = o->tipo;
  if (eYt(it->id)) {
    if (!o->tipo) o->tipo = tipoDe(it, &mudo);
    // Only the first time: later the queue may already show the names of the other one.
    if (o->tipo == LMK_MUSICA && !(tem & 1)) { versaoDe(it, &o->musica); tem |= 1; }
    if (o->tipo == LMK_CLIPE && !(tem & 2)) { versaoDe(it, &o->clipe); tem |= 2; }
  } else o->tipo = LMK_MUSICA;   // of a music add-on: it is a song, and only its video is on YouTube
  // Somebody's own upload has no pair: what it is, a concert or a cover, only its author knows.
  if (o->tipo == LMK_OUTRO || !o->tipo) querM = querC = 0;
  if (!eYt(it->id)) querM = 0;
  if (querM && !(tem & 1)) { if (procurar(LMK_MUSICA, it->titulo, it->canal, it->duracao, &o->musica)) tem |= 1; else mudo = 1; }
  if (querC && !(tem & 2)) { if (procurar(LMK_CLIPE, it->titulo, it->canal, it->duracao, &o->clipe)) tem |= 2; else mudo = 1; }
  if (tem == de && !mudo && e && (o->tipo == tipoAntes || !eYt(it->id))) return;   // a kind just learnt is kept too, or it would be asked for ever
  pthread_mutex_lock(&trava);
  if ((e = lugar(it->id))) { int era = e->est; e->p = *o; e->tem |= tem; e->em = SDL_GetTicks(); e->uso = ++uso; e->est = mudo ? 3 : era == 1 ? 1 : 2; }
  pthread_mutex_unlock(&trava);
  printf("[legacymusic] versions of %.24s: %d, song %d, video %d%s\n", it->id, o->tipo, o->musica.id[0] != 0, o->clipe.id[0] != 0, mudo ? ", no answer" : "");
  fflush(stdout);
}
static void *fio(void *a) {
  LtItem *it = a;
  LmkPar o;
  Ent *e;
  lmk_par_agora(it, 1, 1, &o);
  pthread_mutex_lock(&trava);
  if ((e = achar(it->id)) && e->est == 1) e->est = 2;
  pthread_mutex_unlock(&trava);
  free(it);
  return NULL;
}
int lmk_par(const LtItem *it, LmkPar *o) {
  Ent *e;
  LtItem *c;
  pthread_t t;
  int r = 0;
  memset(o, 0, sizeof *o);
  if (!it->id[0] || !it->titulo[0] || it->vivo || !strncmp(it->id, "loc:", 4) || !strncmp(it->id, "sub:", 4) || !strncmp(it->id, "rad:", 4)) return -1;
  pthread_mutex_lock(&trava);
  e = achar(it->id);
  if (e) {
    e->uso = ++uso;
    if (e->est == 1) r = 2;
    else if (e->est == 3 && SDL_GetTicks() - e->em < 30000u) r = -1;
    else if (e->est == 2 && (e->tem == 3 || e->p.tipo == LMK_OUTRO || (!eYt(it->id) && e->tem & 2))) { *o = e->p; r = 1; }
  }
  if (!r) { if ((e = lugar(it->id))) e->est = 1; else r = 2; }
  pthread_mutex_unlock(&trava);
  if (r) return r == 2 ? 0 : r;
  if ((c = malloc(sizeof *c))) { *c = *it; if (!pthread_create(&t, NULL, fio, c)) { pthread_detach(t); return 0; } free(c); }
  pthread_mutex_lock(&trava); if ((e = achar(it->id))) { e->est = 3; e->em = SDL_GetTicks(); } pthread_mutex_unlock(&trava);
  return -1;
}
