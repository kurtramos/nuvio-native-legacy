// See radio.h.
#include "radio.h"
#include "dados.h"
#include "js.h"
#include "perfis.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
#define SABE 200
static RadEst sabe[SABE]; static int nSabe, prox;
static RadEst meus[RAD_MEUS]; static int nMeus, dono = -99; static unsigned rev = 1;

int radio_eh(const char *id) { return id && !strncmp(id, "rad:", 4); }
void radio_id(const RadEst *e, char d[24]) { snprintf(d, 24, "rad:%.18s", e->uuid); }
// The frequency is part of most names: 87.5 to 108 is FM, 520 to 1710 is AM.
float radio_frequencia(const char *s) {
  float am = 0.0f;
  for (const char *p = s; *p; p++) {
    char *f;
    double v;
    if (!isdigit((unsigned char)*p) || (p > s && (isdigit((unsigned char)p[-1]) || p[-1] == '.'))) continue;
    v = strtod(p, &f);
    if (v >= 87.5 && v <= 108.0 && (memchr(p, '.', (size_t)(f - p)) || strstr(s, "FM") || strstr(s, "fm"))) return (float)v;
    if (v >= 520 && v <= 1710 && !memchr(p, '.', (size_t)(f - p))) am = (float)(v / 1000.0);
    p = f - 1;
  }
  return am;
}
static void limpar(char *s) {      // names come with tabs, double spaces and lines
  char *d = s;
  for (char *p = s; *p; p++) { char c = (unsigned char)*p < 32 ? ' ' : *p; if (c == ' ' && (d == s || d[-1] == ' ')) continue; *d++ = c; }
  while (d > s && d[-1] == ' ') d--;
  *d = 0;
}
static void semFrequencia(char *s) {   // "90.7 Love Radio - Manila" keeps its name; only a bare "(MP3)" goes
  char *p = strstr(s, " (MP3)");
  if (!p) p = strstr(s, " (AAC)");
  if (p) *p = 0;
}
int radio_ler(const char *json, RadEst *v, int max) {
  int n = 0;
  for (const char *b = json ? js_raiz_array(json) : NULL; b && n < max; b = js_prox(js_fim(b))) {
    const char *f = js_fim(b);
    RadEst *e = &v[n];
    char t[200] = "";
    int igual = 0;
    memset(e, 0, sizeof *e);
    js_texto(b, f, "stationuuid", e->uuid, sizeof e->uuid);
    js_texto(b, f, "name", e->nome, sizeof e->nome);
    js_texto(b, f, "url_resolved", e->url, sizeof e->url);
    if (!e->url[0]) js_texto(b, f, "url", e->url, sizeof e->url);
    js_texto(b, f, "favicon", e->capa, sizeof e->capa);
    js_texto(b, f, "state", e->lugar, sizeof e->lugar);
    js_texto(b, f, "countrycode", e->cc, sizeof e->cc);
    js_texto(b, f, "codec", e->codec, sizeof e->codec);
    js_texto(b, f, "tags", t, sizeof t);
    e->kbps = js_int(b, f, "bitrate", 0);
    e->lat = (float)js_num(b, f, "geo_lat", 999); e->lon = (float)js_num(b, f, "geo_long", 999);
    limpar(e->nome); semFrequencia(e->nome); limpar(e->lugar);
    { size_t k = strcspn(t, ","); if (k >= sizeof e->genero) k = sizeof e->genero - 1; memcpy(e->genero, t, k); e->genero[k] = 0; limpar(e->genero); if (e->genero[0]) e->genero[0] = (char)toupper((unsigned char)e->genero[0]); }
    if (strncmp(e->capa, "http", 4)) e->capa[0] = 0;
    if (strlen(e->uuid) < 20 || !e->nome[0] || strncmp(e->url, "http", 4)) continue;
    e->mhz = radio_frequencia(e->nome);
    for (int i = 0; i < n && !igual; i++) igual = !strcmp(v[i].url, e->url) || !strcasecmp(v[i].nome, e->nome);   // the same station put in twice
    if (!igual) n++;
  }
  return n;
}
static size_t esc(char *d, size_t n, const char *s) {
  size_t k = 0;
  for (; *s && k + 4 < n; s++) { unsigned char c = (unsigned char)*s; if (isalnum(c)) d[k++] = (char)c; else k += (size_t)snprintf(d + k, n - k, "%%%02X", c); }
  d[k] = 0;
  return k;
}
void radio_endereco(char *d, size_t n, const char *cc, const char *tag, const char *nome, int lim) {
  char a[160], b[80];
  esc(a, sizeof a, nome ? nome : ""); esc(b, sizeof b, tag ? tag : "");
  snprintf(d, n, "https://all.api.radio-browser.info/json/stations/search?hidebroken=true&order=clickcount&reverse=true&limit=%d%s%s%s%s%s%s", lim,
           cc && cc[0] ? "&countrycode=" : "", cc ? cc : "", b[0] ? "&tag=" : "", b, a[0] ? "&name=" : "", a);
}
static void lembrar(const RadEst *e) {
  char a[24], b[24];
  radio_id(e, a);
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nSabe; i++) { radio_id(&sabe[i], b); if (!strcmp(a, b)) { sabe[i] = *e; pthread_mutex_unlock(&trava); return; } }
  sabe[prox] = *e; prox = (prox + 1) % SABE; if (nSabe < SABE) nSabe++;
  pthread_mutex_unlock(&trava);
}
int radio_achar(const char *id, RadEst *e) {
  char b[24];
  int ok = 0;
  if (!radio_eh(id)) return 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nSabe && !ok; i++) { radio_id(&sabe[i], b); if (!strcmp(id, b)) { if (e) *e = sabe[i]; ok = 1; } }
  pthread_mutex_unlock(&trava);
  return ok;
}
void radio_item(const RadEst *e, LtItem *it) {
  memset(it, 0, sizeof *it);
  radio_id(e, it->id);
  snprintf(it->titulo, sizeof it->titulo, "%s", e->nome);
  snprintf(it->canal, sizeof it->canal, "%s", e->lugar[0] ? e->lugar : e->genero);
  snprintf(it->capa, sizeof it->capa, "%s", e->capa);
  it->vivo = 1;
  lembrar(e);
}

// --- the person's list: one station a line, its fields between tabs ------------------------------
static void arquivo(char *d, size_t n) { snprintf(d, n, "radio-minhas-%d.txt", dono); }
static void ler(void) {
  char a[48], *t;
  if (dono == perfis_ativo()) return;
  dono = perfis_ativo(); nMeus = 0; rev++;
  arquivo(a, sizeof a);
  if (!(t = dados_ler(a))) return;
  for (char *l = t; l && *l && nMeus < RAD_MEUS;) {
    char *f = strchr(l, '\n'), *c[11] = { 0 };
    int k = 0;
    if (f) *f = 0;
    for (char *p = l; p && k < 11;) { c[k++] = p; if ((p = strchr(p, '\t'))) *p++ = 0; }
    if (k >= 10) {
      RadEst *e = &meus[nMeus++];
      memset(e, 0, sizeof *e);
      snprintf(e->uuid, sizeof e->uuid, "%s", c[0]); snprintf(e->nome, sizeof e->nome, "%s", c[1]); snprintf(e->lugar, sizeof e->lugar, "%s", c[2]);
      snprintf(e->genero, sizeof e->genero, "%s", c[3]); snprintf(e->url, sizeof e->url, "%s", c[4]); snprintf(e->capa, sizeof e->capa, "%s", c[5]);
      snprintf(e->codec, sizeof e->codec, "%s", c[6]); snprintf(e->cc, sizeof e->cc, "%s", c[7]);
      e->kbps = atoi(c[8]); e->lat = (float)atof(c[9]); e->lon = k > 10 ? (float)atof(c[10]) : 999.0f;
      e->mhz = radio_frequencia(e->nome);
      lembrar(e);
    }
    l = f ? f + 1 : NULL;
  }
  free(t);
}
static void gravar(void) {
  size_t n = 1, k = 0;
  char a[48], *t;
  for (int i = 0; i < nMeus; i++) n += sizeof(RadEst) + 64;
  if (!(t = malloc(n))) return;
  t[0] = 0;
  for (int i = 0; i < nMeus; i++) { const RadEst *e = &meus[i]; k += (size_t)snprintf(t + k, n - k, "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%.3f\t%.3f\n", e->uuid, e->nome, e->lugar, e->genero, e->url, e->capa, e->codec, e->cc, e->kbps, e->lat, e->lon); }
  arquivo(a, sizeof a);
  dados_gravar(a, t);
  free(t);
}
int radio_meus(RadEst *v, int max) { ler(); int n = nMeus < max ? nMeus : max; if (v) memcpy(v, meus, sizeof *v * (size_t)n); return n; }
unsigned radio_meus_revisao(void) { ler(); return rev; }
int radio_meu(const char *u) { ler(); for (int i = 0; i < nMeus; i++) if (!strcmp(meus[i].uuid, u)) return 1; return 0; }
int radio_meu_alternar(const RadEst *e) {
  ler();
  for (int i = 0; i < nMeus; i++) if (!strcmp(meus[i].uuid, e->uuid)) { memmove(&meus[i], &meus[i + 1], sizeof *meus * (size_t)(--nMeus - i)); rev++; gravar(); return 0; }
  if (nMeus >= RAD_MEUS) return -1;
  meus[nMeus++] = *e; rev++; gravar();
  return 1;
}
