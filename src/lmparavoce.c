// Ver lmparavoce.h.
#include "lmparavoce.h"
#include "lmusica.h"
#include "ltbib.h"
#include "dados.h"
#include "perfis.h"
#include "ytconta.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { long long quando; char id[24], titulo[200], canal[100]; } Radio;
typedef struct { long long quando; char nome[100], url[160], avatar[300]; } Artista;

static Radio radios[LMPV_RADIOS];
static Artista artistas[LMPV_ARTISTAS];
static int nRadios, nArtistas, perfil = -1000;

static void nomeArquivo(int p, char *d, size_t n) { snprintf(d, n, "legacymusic-sinais-p%d.txt", p); }

// Um campo separado por TAB (sem TAB nem quebra dentro).
static void limpo(char *d, size_t n, const char *s) {
  size_t k = 0;
  for (; s && *s && k + 1 < n; s++) d[k++] = (*s == '\t' || *s == '\n' || *s == '\r') ? ' ' : *s;
  if (n) d[k] = 0;
}
static const char *campo(const char *p, char *d, size_t n) {
  size_t k = 0;
  while (*p && *p != '\t' && *p != '\n') { if (k + 1 < n) d[k++] = *p; p++; }
  if (n) d[k] = 0;
  return *p == '\t' ? p + 1 : p;
}

static void carregar(void) {
  int p = perfis_ativo();
  char nome[48], *txt, *l;
  if (p == perfil) return;
  perfil = p; nRadios = nArtistas = 0;
  nomeArquivo(p, nome, sizeof nome);
  txt = dados_ler(nome);
  for (l = txt; l && *l; ) {
    char tipo[4], q[24];
    const char *c = campo(l, tipo, sizeof tipo);
    c = campo(c, q, sizeof q);
    if (!strcmp(tipo, "r") && nRadios < LMPV_RADIOS) {
      Radio *r = &radios[nRadios];
      r->quando = atoll(q);
      c = campo(c, r->id, sizeof r->id); c = campo(c, r->titulo, sizeof r->titulo); c = campo(c, r->canal, sizeof r->canal);
      if (r->id[0]) nRadios++;
    } else if (!strcmp(tipo, "a") && nArtistas < LMPV_ARTISTAS) {
      Artista *a = &artistas[nArtistas];
      a->quando = atoll(q);
      c = campo(c, a->nome, sizeof a->nome); c = campo(c, a->url, sizeof a->url); c = campo(c, a->avatar, sizeof a->avatar);
      if (a->url[0]) nArtistas++;
    }
    l = strchr(l, '\n');
    if (l) l++;
  }
  free(txt);
}

static void gravar(void) {
  char nome[48], *t;
  size_t cap = (size_t)(nRadios * 360 + nArtistas * 600 + 16), k = 0;
  if (perfil == -1000) return;
  nomeArquivo(perfil, nome, sizeof nome);
  if (!nRadios && !nArtistas) { dados_apagar(nome); return; }
  if (!(t = malloc(cap))) return;
  t[0] = 0;
  for (int i = 0; i < nRadios && k < cap; i++)
    k += (size_t)snprintf(t + k, cap - k, "r\t%lld\t%s\t%s\t%s\n", radios[i].quando, radios[i].id, radios[i].titulo, radios[i].canal);
  for (int i = 0; i < nArtistas && k < cap; i++)
    k += (size_t)snprintf(t + k, cap - k, "a\t%lld\t%s\t%s\t%s\n", artistas[i].quando, artistas[i].nome, artistas[i].url, artistas[i].avatar);
  dados_gravar(nome, t);
  free(t);
}

void lmpv_recarregar(void) { perfil = -1000; }

void lmpv_radio_iniciado(const LtItem *s) {
  Radio r;
  if (!s || !s->id[0]) return;
  carregar();
  memset(&r, 0, sizeof r);
  r.quando = (long long)time(NULL);
  limpo(r.id, sizeof r.id, s->id); limpo(r.titulo, sizeof r.titulo, s->titulo); limpo(r.canal, sizeof r.canal, s->canal);
  // O mais recente primeiro, sem repetir a mesma semente.
  for (int i = 0; i < nRadios; i++)
    if (!strcmp(radios[i].id, r.id)) { memmove(&radios[i], &radios[i + 1], sizeof *radios * (size_t)(nRadios - i - 1)); nRadios--; break; }
  if (nRadios == LMPV_RADIOS) nRadios--;
  memmove(&radios[1], &radios[0], sizeof *radios * (size_t)nRadios);
  radios[0] = r; nRadios++;
  gravar();
}

int lmpv_pode_seguir(const LtItem *it) { return it && it->canalUrl[0] && strstr(it->canalUrl, "youtube.com/") != NULL; }

static int achar(const LtItem *it) {
  for (int i = 0; i < nArtistas; i++) if (!strcmp(artistas[i].url, it->canalUrl)) return i;
  return -1;
}
int lmpv_segue(const LtItem *it) {
  if (!lmpv_pode_seguir(it)) return 0;
  carregar();
  return achar(it) >= 0;
}
int lmpv_seguir_alternar(const LtItem *it) {
  int i;
  if (!lmpv_pode_seguir(it)) return 0;
  carregar();
  if ((i = achar(it)) >= 0) {
    memmove(&artistas[i], &artistas[i + 1], sizeof *artistas * (size_t)(nArtistas - i - 1));
    nArtistas--;
    gravar();
    return 0;
  }
  if (nArtistas == LMPV_ARTISTAS) nArtistas--;   // sai o mais antigo
  memmove(&artistas[1], &artistas[0], sizeof *artistas * (size_t)nArtistas);
  memset(&artistas[0], 0, sizeof *artistas);
  artistas[0].quando = (long long)time(NULL);
  limpo(artistas[0].nome, sizeof artistas[0].nome, it->canal);
  limpo(artistas[0].url, sizeof artistas[0].url, it->canalUrl);
  limpo(artistas[0].avatar, sizeof artistas[0].avatar, it->avatar);
  nArtistas++;
  gravar();
  return 1;
}
int lmpv_n_artistas(void) { carregar(); return nArtistas; }
int lmpv_artista(int i, LtItem *o) {
  carregar();
  if (i < 0 || i >= nArtistas) return 0;
  memset(o, 0, sizeof *o);
  snprintf(o->canal, sizeof o->canal, "%s", artistas[i].nome);
  snprintf(o->canalUrl, sizeof o->canalUrl, "%s", artistas[i].url);
  snprintf(o->avatar, sizeof o->avatar, "%s", artistas[i].avatar);
  return 1;
}

size_t lmpv_argumento(const char *const *curtidas, int nc, const char *const *rad, int nr,
                      const char *const *art, int na, unsigned giro, char *dst, size_t n) {
  size_t k = 0;
  int usadas = 0;
  if (!dst || !n) return 0;
  dst[0] = 0;
#define LINHA(t, v) do { int w_ = snprintf(dst + k, n - k, "%c %s\n", t, v); \
                         if (w_ < 0 || (size_t)w_ >= n - k) { dst[k] = 0; return k; } k += (size_t)w_; } while (0)
  // Duas curtidas recentes (diferentes), um radio, dois artistas que giram.
  for (int i = 0; i < nc && usadas < 2; i++) {
    int rep = 0;
    if (!curtidas[i] || !curtidas[i][0]) continue;
    for (int j = 0; j < i; j++) rep |= curtidas[j] && !strcmp(curtidas[j], curtidas[i]);
    if (rep) continue;
    LINHA('l', curtidas[i]); usadas++;
  }
  for (int i = 0; i < nr && i < 1; i++) if (rad[i] && rad[i][0]) LINHA('r', rad[i]);
  if (na > 0) {
    int a = (int)(giro % (unsigned)na);
    LINHA('a', art[a]);
    if (na > 1) LINHA('a', art[(a + 1) % na]);
  }
#undef LINHA
  return k;
}

int lmpv_pedir(void) {
  static LtItem curt[LT_MAX_ITENS];
  const char *c[8], *r[1], *a[LMPV_ARTISTAS];
  char arg[640];
  int nc = 0, nr = 0;
  LtBib *b = legacytube_bib();
  carregar();
  for (int i = 0; i < b->nDepois && nc < 4; i++) if (b->depois[i].modo == LT_MUSICA) c[nc++] = b->depois[i].it.id;
  if (ytconta_ligada()) {
    int k = ytconta_curtidos(curt, 4, 1);
    for (int i = 0; i < k && nc < 8; i++) c[nc++] = curt[i].id;
  }
  if (nRadios) r[nr++] = radios[0].id;
  for (int i = 0; i < nArtistas; i++) a[i] = artistas[i].url;
  if (!nc && !nr && !nArtistas) return 0;
  lmpv_argumento(c, nc, r, nr, a, nArtistas, (unsigned)(time(NULL) / 86400), arg, sizeof arg);
  lmus_lista_pedir(LM_L_PARAVOCE, "paraVoce", arg);
  return 1;
}
