// See lmcol.h.
#include "lmcol.h"
#include "dados.h"
#include "perfis.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static LmpCartao rec[LMCOL_RECENTES], sal[LMCOL_SALVOS];
static int nRec, nSal, nLis, perfil = -1000, mudou, mudouR;
static LmcolLista lis[LMCOL_LISTAS];

// Two files: what is kept goes along with LegaSync, what was opened stays on this device. Together,
// opening an album on a TV that had not synced yet would put its old playlists over the new ones.
static void nomeArq(int p, char *d, size_t n) { snprintf(d, n, "legacymusic-colecao-p%d.txt", p); }
static void nomeRec(int p, char *d, size_t n) { snprintf(d, n, "legacymusic-recentes-p%d.txt", p); }
static const char *campo(const char *p, char *d, size_t n) {
  size_t k = 0;
  while (*p && *p != '\t' && *p != '\n') { if (k + 1 < n) d[k++] = *p; p++; }
  if (n) d[k] = 0;
  return *p == '\t' ? p + 1 : p;
}
static void limpo(char *s) { for (; *s; s++) if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' '; }
static void limparTudo(void) {
  for (int i = 0; i < nLis; i++) free(lis[i].fx);
  memset(lis, 0, sizeof lis);
  nRec = nSal = nLis = 0;
}
static void lerMais(const char *l) {
  while (l && *l) {
    char t[4], q[24];
    const char *c = campo(l, t, sizeof t);
    if ((!strcmp(t, "r") && nRec < LMCOL_RECENTES) || (!strcmp(t, "s") && nSal < LMCOL_SALVOS)) {
      LmpCartao *x = t[0] == 'r' ? &rec[nRec] : &sal[nSal];
      memset(x, 0, sizeof *x);
      c = campo(c, x->id, sizeof x->id); c = campo(c, q, sizeof q); x->tipo = q[0];
      c = campo(c, q, sizeof q); x->ano = atoi(q);
      c = campo(c, x->tit, sizeof x->tit); c = campo(c, x->quem, sizeof x->quem); campo(c, x->capa, sizeof x->capa);
      if (x->id[0] && x->tipo && x->tit[0]) { if (t[0] == 'r') nRec++; else nSal++; }
    } else if (!strcmp(t, "l") && nLis < LMCOL_LISTAS) {
      LmcolLista *x = &lis[nLis];
      c = campo(c, x->chave, sizeof x->chave); campo(c, x->nome, sizeof x->nome);
      if (x->chave[0]) nLis++;
    } else if (!strcmp(t, "f") && nLis && lis[nLis - 1].n < LMCOL_FX) {
      LmcolLista *x = &lis[nLis - 1];
      LmpFaixa *f;
      if (!x->fx && !(x->fx = calloc(LMCOL_FX, sizeof *x->fx))) return;
      f = &x->fx[x->n];
      memset(f, 0, sizeof *f);
      c = campo(c, f->it.id, sizeof f->it.id); c = campo(c, q, sizeof q); f->it.duracao = atol(q);
      c = campo(c, f->it.titulo, sizeof f->it.titulo); c = campo(c, f->it.canal, sizeof f->it.canal);
      c = campo(c, f->artId, sizeof f->artId); c = campo(c, f->albId, sizeof f->albId); c = campo(c, f->alb, sizeof f->alb);
      campo(c, f->it.capa, sizeof f->it.capa);
      if (f->artId[0]) snprintf(f->it.canalUrl, sizeof f->it.canalUrl, "https://www.youtube.com/channel/%s", f->artId);
      if (f->it.id[0]) x->n++;
    }
    l = strchr(l, '\n');
    if (l) l++;
  }
}
void lmcol_ler(const char *l) { limparTudo(); lerMais(l); }
static size_t cartaoTxt(char *d, size_t n, char t, const LmpCartao *x) {
  return (size_t)snprintf(d, n, "%c\t%s\t%c\t%d\t%s\t%s\t%s\n", t, x->id, x->tipo, x->ano, x->tit, x->quem, x->capa);
}
static char *texto(int comRec, int resto) {
  size_t cap = 64 + (size_t)(nRec + nSal) * 760, k = 0;
  char *t;
  for (int i = 0; i < nLis; i++) cap += 160 + (size_t)lis[i].n * 1180;
  if (!(t = malloc(cap))) return NULL;
  t[0] = 0;
  for (int i = 0; comRec && i < nRec; i++) k += cartaoTxt(t + k, cap - k, 'r', &rec[i]);
  for (int i = 0; resto && i < nSal; i++) k += cartaoTxt(t + k, cap - k, 's', &sal[i]);
  for (int i = 0; resto && i < nLis; i++) {
    k += (size_t)snprintf(t + k, cap - k, "l\t%s\t%s\n", lis[i].chave, lis[i].nome);
    for (int j = 0; j < lis[i].n; j++) {
      const LmpFaixa *f = &lis[i].fx[j];
      k += (size_t)snprintf(t + k, cap - k, "f\t%s\t%ld\t%s\t%s\t%s\t%s\t%s\t%s\n", f->it.id, f->it.duracao, f->it.titulo, f->it.canal, f->artId, f->albId, f->alb, f->it.capa);
    }
  }
  return t;
}
char *lmcol_texto(void) { return texto(1, 1); }
static void carregar(void) {
  int p = perfis_ativo();
  char nome[48], *t;
  if (p == perfil) return;
  lmcol_passo();
  perfil = p; mudou = mudouR = 0;
  nomeArq(p, nome, sizeof nome);
  t = dados_ler(nome);
  lmcol_ler(t);
  free(t);
  nomeRec(p, nome, sizeof nome);
  t = dados_ler(nome);
  lerMais(t);
  free(t);
}
void lmcol_passo(void) {
  char nome[48], *t;
  if (perfil == -1000) return;
  if (mudouR) {
    mudouR = 0;
    nomeRec(perfil, nome, sizeof nome);
    if (!nRec) dados_apagar(nome); else if ((t = texto(1, 0)) != NULL) { dados_gravar(nome, t); free(t); }
  }
  if (!mudou) return;
  mudou = 0;
  nomeArq(perfil, nome, sizeof nome);
  if (!nSal && !nLis) { dados_apagar(nome); return; }
  if ((t = texto(0, 1)) != NULL) { dados_gravar(nome, t); free(t); }
}
void lmcol_recarregar(void) { mudou = mudouR = 0; perfil = -1000; }

// The address of a picture on the person's own server is signed: it never goes to the file.
static int capaGuarda(const char *id, const char *capa) { return !strncmp(capa, "lib:", 4) || (strncmp(id, "L:", 2) && strncmp(id, "sub:", 4) && strncmp(id, "loc:", 4) && !strncmp(capa, "https://", 8)); }
static void porCartao(LmpCartao *v, int *n, int max, const LmpCartao *c) {
  LmpCartao x = *c;
  limpo(x.id); limpo(x.tit); limpo(x.quem); limpo(x.capa);
  if (!capaGuarda(x.id, x.capa)) x.capa[0] = 0;
  for (int i = 0; i < *n; i++) if (!strcmp(v[i].id, x.id)) { memmove(&v[i], &v[i + 1], sizeof *v * (size_t)(*n - i - 1)); --*n; break; }
  if (*n == max) --*n;
  memmove(&v[1], &v[0], sizeof *v * (size_t)*n);
  v[0] = x; ++*n;
  if (v == rec) mudouR = 1; else mudou = 1;
}
const LmpCartao *lmcol_recentes(int *n) { carregar(); *n = nRec; return rec; }
const LmpCartao *lmcol_salvos(int *n) { carregar(); *n = nSal; return sal; }
void lmcol_abriu(const LmpCartao *c) {
  if (!c || !c->id[0] || !c->tit[0] || !c->tipo) return;
  carregar();
  porCartao(rec, &nRec, LMCOL_RECENTES, c);
}
int lmcol_salvo(const char *id) { carregar(); for (int i = 0; i < nSal; i++) if (!strcmp(sal[i].id, id)) return 1; return 0; }
int lmcol_salvar_alternar(const LmpCartao *c) {
  if (!c || !c->id[0] || !c->tit[0]) return 0;
  carregar();
  for (int i = 0; i < nSal; i++) if (!strcmp(sal[i].id, c->id)) { memmove(&sal[i], &sal[i + 1], sizeof *sal * (size_t)(nSal - i - 1)); nSal--; mudou = 1; return 0; }
  porCartao(sal, &nSal, LMCOL_SALVOS, c);
  return 1;
}
int lmcol_listas(void) { carregar(); return nLis; }
const LmcolLista *lmcol_lista(int i) { carregar(); return i >= 0 && i < nLis ? &lis[i] : NULL; }
int lmcol_achar(const char *ch) { carregar(); for (int i = 0; i < nLis; i++) if (!strcmp(lis[i].chave, ch)) return i; return -1; }
int lmcol_criar(const char *nome) {
  LmcolLista *x;
  static unsigned conta;
  carregar();
  if (!nome || !nome[0] || nLis >= LMCOL_LISTAS) return -1;
  x = &lis[nLis];
  memset(x, 0, sizeof *x);
  do snprintf(x->chave, sizeof x->chave, "%08x%02x", (unsigned)time(NULL), conta++ & 255u); while (lmcol_achar(x->chave) >= 0);
  snprintf(x->nome, sizeof x->nome, "%s", nome); limpo(x->nome);
  mudou = 1;
  return nLis++;
}
int lmcol_por(int i, const LmpFaixa *v, int n) {
  int foi = 0;
  carregar();
  if (i < 0 || i >= nLis) return 0;
  if (!lis[i].fx && !(lis[i].fx = calloc(LMCOL_FX, sizeof *lis[i].fx))) return 0;
  for (int k = 0; k < n && lis[i].n < LMCOL_FX; k++) {
    LmpFaixa *f = &lis[i].fx[lis[i].n];
    int ja = !v[k].it.id[0] || !strncmp(v[k].it.id, "adn:", 4);
    for (int j = 0; j < lis[i].n && !ja; j++) ja = !strcmp(lis[i].fx[j].it.id, v[k].it.id);
    if (ja) continue;
    *f = v[k];
    limpo(f->it.titulo); limpo(f->it.canal); limpo(f->alb); limpo(f->it.capa);
    if (!capaGuarda(f->it.id, f->it.capa)) f->it.capa[0] = 0;
    lis[i].n++; foi++;
  }
  if (foi) mudou = 1;
  return foi;
}
void lmcol_tirar(int i, int k) {
  carregar();
  if (i < 0 || i >= nLis || k < 0 || k >= lis[i].n) return;
  memmove(&lis[i].fx[k], &lis[i].fx[k + 1], sizeof *lis[i].fx * (size_t)(lis[i].n - k - 1));
  lis[i].n--; mudou = 1;
}
void lmcol_mover(int i, int k, int dir) {
  LmpFaixa t;
  carregar();
  if (i < 0 || i >= nLis || k < 0 || k >= lis[i].n || k + dir < 0 || k + dir >= lis[i].n) return;
  t = lis[i].fx[k]; lis[i].fx[k] = lis[i].fx[k + dir]; lis[i].fx[k + dir] = t; mudou = 1;
}
void lmcol_renomear(int i, const char *nome) {
  carregar();
  if (i < 0 || i >= nLis || !nome || !nome[0]) return;
  snprintf(lis[i].nome, sizeof lis[i].nome, "%s", nome); limpo(lis[i].nome); mudou = 1;
}
void lmcol_apagar(int i) {
  char id[24];
  carregar();
  if (i < 0 || i >= nLis) return;
  snprintf(id, sizeof id, "C:%s", lis[i].chave);
  free(lis[i].fx);
  memmove(&lis[i], &lis[i + 1], sizeof *lis * (size_t)(nLis - i - 1));
  nLis--; memset(&lis[nLis], 0, sizeof *lis);
  for (int k = 0; k < nRec; k++) if (!strcmp(rec[k].id, id)) { memmove(&rec[k], &rec[k + 1], sizeof *rec * (size_t)(nRec - k - 1)); nRec--; mudouR = 1; break; }
  mudou = 1;
}
