// See rotas.h.
#include "rotas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char DADOS[] =
#include "rotas_dados.inc"
;
static Rota R[ROTA_MAX];
static int nR, mudou, casa = 1, ordem, extras, escondeF = 1, soFaltam;
static unsigned rev = 1;
static RotaFonte F;
// "map|title:season" the person skipped.
static char (*pul)[96];
static int nPul, capPul;
static const char *const DE_INICIO[] = { "doomsday", "mcu", "starwars", "fast", "middleearth", "johnwick", "monsterverse", "alien" };

void rotas_fonte(const RotaFonte *f) { if (f) F = *f; else memset(&F, 0, sizeof F); }
static void tocar(void) { mudou = 1; rev++; }
int rotas_mudou(void) { int m = mudou; mudou = 0; return m; }
unsigned rotas_revisao(void) { return rev; }
int rotas_n(void) { return nR; }
Rota *rota(int i) { return i >= 0 && i < nR ? &R[i] : NULL; }
int rota_achar(const char *id) { for (int i = 0; id && i < nR; i++) if (!strcmp(R[i].id, id)) return i; return -1; }
static void soltar(Rota *r) { free(r->p); free(r->cap); memset(r, 0, sizeof *r); }
static void limpo(char *d, size_t n, const char *s) {   // what a name may hold in the file
  size_t k = 0;
  while (s && *s && k + 1 < n) { char c = *s++; if (c == '|' || c == '\n' || c == '\r' || c == '\t') c = ' '; d[k++] = c; }
  while (k && ((unsigned char)d[k - 1] == ' ')) k--;
  if (s && *s) {   // never half a letter: drop one that was cut
    size_t i = k;
    while (i && ((unsigned char)d[i - 1] & 0xC0) == 0x80) i--;
    if (i) { unsigned char c = (unsigned char)d[i - 1]; size_t q = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1; if (k - (i - 1) < q) k = i - 1; }
  }
  d[k] = 0;
}
static RotaParada *vaga(Rota *r) {
  if (r->n >= ROTA_PARADAS) return NULL;
  if (r->n % 16 == 0) {
    RotaParada *q = realloc(r->p, sizeof *q * (size_t)(r->n + 16));
    if (!q) return NULL;
    r->p = q;
  }
  memset(&r->p[r->n], 0, sizeof *r->p);
  return &r->p[r->n++];
}
// One line cut at the '|'. Always NCAMPO strings, the missing ones empty.
#define NCAMPO 9
static void campos(char *l, char *c[NCAMPO]) {
  for (int i = 0; i < NCAMPO; i++) { c[i] = l; l += strcspn(l, "|"); if (*l) *l++ = 0; }
}
static void lerParada(Rota *r, char *c[NCAMPO]) {
  RotaParada *p;
  if (!c[1][0] || !c[7][0] || (c[2][0] != 'm' && c[2][0] != 's') || !(p = vaga(r))) return;
  limpo(p->id, sizeof p->id, c[1]);
  p->tipo = c[2][0]; p->temp = p->tipo == 's' ? atoi(c[2] + 1) : 0;
  if (p->temp < 0 || p->temp > ROTA_TEMPS) p->temp = 0;
  p->rel = atoi(c[3]); p->min = atoi(c[4]);
  for (const char *s = c[5]; *s; ) { int t = 0, n = 0; if (sscanf(s, "%d:%d", &t, &n) == 2 && t > 0 && t <= ROTA_TEMPS && n > 0) p->ep[t] = (unsigned char)(n > 64 ? 64 : n); s += strcspn(s, "+"); if (*s) s++; }
  p->extra = c[6][0] == 'x'; p->cap = r->nCap - 1;
  limpo(p->nome, sizeof p->nome, c[7]); limpo(p->gente, sizeof p->gente, c[8]);
}
static int daCasa(const char *id) { for (size_t i = 0; i < sizeof DE_INICIO / sizeof *DE_INICIO; i++) if (!strcmp(DE_INICIO[i], id)) return 1; return 0; }
static void pularPor(const char *k) {
  for (int i = 0; i < nPul; i++) if (!strcmp(pul[i], k)) return;
  if (nPul >= 600) return;
  if (nPul == capPul) { void *q = realloc(pul, sizeof *pul * (size_t)(capPul + 32)); if (!q) return; pul = q; capPul += 32; }
  snprintf(pul[nPul++], sizeof *pul, "%s", k);
}
static void lerTexto(const char *texto, int propria) {
  Rota *r = NULL;
  char l[700], *c[NCAMPO];
  for (const char *s = texto; s && *s; ) {
    size_t n = strcspn(s, "\n");
    if (n < sizeof l) {
      memcpy(l, s, n); l[n] = 0;
      if (n && l[n - 1] == '\r') l[n - 1] = 0;
      campos(l, c);
      if (!strcmp(c[0], "F")) {
        int q = 0;
        r = NULL;
        for (int i = 0; i < nR; i++) q += R[i].propria;
        if (c[1][0] && c[2][0] && nR < ROTA_MAX && rota_achar(c[1]) < 0 && (!propria || q < ROTA_PROPRIAS)) {
          r = &R[nR++];
          memset(r, 0, sizeof *r);
          limpo(r->id, sizeof r->id, c[1]); limpo(r->nome, sizeof r->nome, c[2]); limpo(r->cat, sizeof r->cat, propria ? "own" : c[3]);
          r->propria = propria; r->na = propria || daCasa(r->id); r->atual = -1;
        }
      } else if (!strcmp(c[0], "C") && r && r->nCap < 16) {
        void *q = realloc(r->cap, sizeof *r->cap * (size_t)(r->nCap + 1));
        if (q) { r->cap = q; limpo(r->cap[r->nCap++], sizeof *r->cap, c[1]); }
      } else if (!strcmp(c[0], "S") && r) lerParada(r, c);
      else if (!strcmp(c[0], "K") && r && propria) limpo(r->capa, sizeof r->capa, c[1]);
      else if (propria && c[0][0] && !c[0][1]) {
        int v = atoi(c[1]) != 0, i;
        switch (c[0][0]) {
          case 'H': casa = v; break;
          case 'O': ordem = v; break;
          case 'X': extras = v; break;
          case 'N': escondeF = v; break;
          case 'Q': soFaltam = v; break;
          case 'E': i = rota_achar(c[1]); if (i >= 0) R[i].na = atoi(c[2]) != 0; break;
          case 'P': { char k[96]; snprintf(k, sizeof k, "%.40s|%.52s", c[1], c[2]); if (c[1][0] && c[2][0]) pularPor(k); break; }
          default: break;
        }
      }
    }
    s += n; if (*s) s++;
  }
}
void rotas_ler(const char *texto) {
  for (int i = 0; i < nR; i++) soltar(&R[i]);
  nR = nPul = 0; casa = 1; ordem = ROTA_HISTORIA; extras = 0; escondeF = 1; soFaltam = 0;
  lerTexto(DADOS, 0);
  lerTexto(texto, 1);
  mudou = 0; rev++;
}
typedef struct { char *d; size_t n, u; int ok; } Sai;
#define SAI(s, ...) do { int q_ = (s)->ok ? snprintf((s)->d + (s)->u, (s)->n - (s)->u, __VA_ARGS__) : 0; \
  if (q_ < 0 || (size_t)q_ >= (s)->n - (s)->u) (s)->ok = 0; else (s)->u += (size_t)q_; } while (0)
static void escreverEps(Sai *s, const RotaParada *p) { int q = 0; for (int t = 1; t <= ROTA_TEMPS; t++) if (p->ep[t]) SAI(s, "%s%d:%d", q++ ? "+" : "", t, p->ep[t]); }
int rotas_escrever(char *dst, size_t n) {
  Sai s = { dst, n, 0, n > 0 };
  SAI(&s, "V|1\nH|%d\nO|%d\nX|%d\nN|%d\nQ|%d\n", casa, ordem, extras, escondeF, soFaltam);
  for (int i = 0; i < nR; i++) {   // the maps before their E lines: reading goes from the top
    const Rota *r = &R[i];
    int cap = -1;
    if (!r->propria) continue;
    SAI(&s, "F|%s|%s\n", r->id, r->nome);
    if (r->capa[0]) SAI(&s, "K|%s\n", r->capa);
    for (int k = 0; k < r->n; k++) {
      const RotaParada *p = &r->p[k];
      if (p->cap != cap && p->cap >= 0 && p->cap < r->nCap) { cap = p->cap; SAI(&s, "C|%s\n", r->cap[cap]); }
      SAI(&s, "S|%s|%c", p->id, p->tipo);
      if (p->temp) SAI(&s, "%d", p->temp);
      SAI(&s, "|%d|%d|", p->rel, p->min);
      escreverEps(&s, p);
      SAI(&s, "|%s|%s|%s\n", p->extra ? "x" : "", p->nome, p->gente);
    }
  }
  for (int i = 0; i < nR; i++) if (R[i].na != (R[i].propria || daCasa(R[i].id))) SAI(&s, "E|%s|%d\n", R[i].id, R[i].na);
  for (int i = 0; i < nPul; i++) SAI(&s, "P|%s\n", pul[i]);
  return s.ok;
}

int rotas_home(void) { return casa; }
int rotas_ordem(void) { return ordem; }
int rotas_extras(void) { return extras; }
int rotas_esconde_futuro(void) { return escondeF; }
int rotas_so_faltam(void) { return soFaltam; }
#define DEFINE(nome, var) void nome(int v) { v = v != 0; if (var != v) { var = v; tocar(); } }
DEFINE(rotas_definir_home, casa)
DEFINE(rotas_definir_ordem, ordem)
DEFINE(rotas_definir_extras, extras)
DEFINE(rotas_definir_esconde_futuro, escondeF)
DEFINE(rotas_definir_so_faltam, soFaltam)
void rota_escolher(int i, int v) { Rota *r = rota(i); v = v != 0; if (r && r->na != v) { r->na = v; tocar(); } }

static void chave(char *d, size_t n, const Rota *r, const RotaParada *p) { snprintf(d, n, "%.40s|%.47s:%d", r->id, p->id, p->temp); }
int rota_pulada(int i, const RotaParada *p) {
  char k[96];
  if (!rota(i) || !p || !nPul) return 0;
  chave(k, sizeof k, &R[i], p);
  for (int j = 0; j < nPul; j++) if (!strcmp(pul[j], k)) return 1;
  return 0;
}
void rota_pular(int i, const RotaParada *p, int v) {
  char k[96];
  if (!rota(i) || !p || rota_pulada(i, p) == (v != 0)) return;
  chave(k, sizeof k, &R[i], p);
  if (v) pularPor(k);
  else for (int j = 0; j < nPul; j++) if (!strcmp(pul[j], k)) { memmove(pul[j], pul[j + 1], sizeof *pul * (size_t)(nPul - j - 1)); nPul--; break; }
  tocar();
}

static int bits(unsigned long long b) { int n = 0; while (b) { b &= b - 1; n++; } return n; }
static void medir(RotaParada *p) {
  int visto = F.titulo ? F.titulo(p->id, p->tipo) : -1;
  p->t = p->e = p->pct = p->falta = p->vistos = 0; p->total = 1;
  if (p->tipo == 'm') {
    p->vistos = visto == 1;
    if (!p->vistos && F.ponto && !F.ponto(p->id, 'm', 0, &p->t, &p->e, &p->pct, &p->falta)) p->pct = p->falta = 0;
    return;
  }
  { unsigned long long b[ROTA_TEMPS + 1] = { 0 };
    int tot = 0, v = 0, pt = 0, pe = 0;
    if (F.eps) F.eps(p->id, p, b);
    for (int t = 1; t <= ROTA_TEMPS; t++) {
      int n = p->ep[t];
      unsigned long long tudo;
      if (!n || (p->temp && p->temp != t)) continue;
      tudo = n >= 64 ? ~0ull : (1ull << n) - 1ull;
      tot += n; v += bits(b[t] & tudo);
    }
    if (!tot) { p->vistos = visto == 1; }              // a series of the person's own list: only the whole title is known
    else { p->total = tot; p->vistos = visto == 1 && !v ? tot : v; }
    if (p->vistos >= p->total) return;
    { int primT = 0, primE = 0, ultT = 0, ultE = 0;     // the first gap after the last one watched, else the first gap
      for (int t = 1; t <= ROTA_TEMPS; t++) if (p->ep[t] && (!p->temp || p->temp == t)) for (int e = 1; e <= p->ep[t]; e++) if (b[t] >> (e - 1) & 1ull) { ultT = t; ultE = e; }
      for (int t = 1; t <= ROTA_TEMPS; t++) if (p->ep[t] && (!p->temp || p->temp == t)) for (int e = 1; e <= p->ep[t]; e++) {
        if (b[t] >> (e - 1) & 1ull) continue;
        if (!primT) { primT = t; primE = e; }
        if (t > ultT || (t == ultT && e > ultE)) { primT = t; primE = e; t = ROTA_TEMPS + 1; break; }
      }
      pt = primT; pe = primE; }
    p->t = pt; p->e = pe;
    { int t = 0, e = 0, pc = 0, fa = 0;
      if (F.ponto && F.ponto(p->id, 's', p->temp, &t, &e, &pc, &fa) && (!p->temp || t == p->temp) &&
          !(t > 0 && t <= ROTA_TEMPS && e > 0 && e <= 64 && (b[t] >> (e - 1) & 1ull))) { p->t = t; p->e = e; p->pct = pc; p->falta = fa; } }
  }
}
static const Rota *ordR;
static int porData(const void *a, const void *b) {
  int x = *(const int *)a, y = *(const int *)b, p = ordR->p[x].rel, q = ordR->p[y].rel;
  if (!p) p = 99999999;
  if (!q) q = 99999999;
  return p != q ? (p < q ? -1 : 1) : x - y;
}
void rota_calcular(int i, int hoje) {
  Rota *r = rota(i);
  int o[ROTA_PARADAS], n = 0, achou = 0;
  if (!r) return;
  for (int k = 0; k < r->n; k++) if (!r->p[k].extra || extras || r->propria) o[n++] = k;
  // A map the person made keeps the person's order.
  if (ordem == ROTA_LANCAMENTO && !r->propria) { ordR = r; qsort(o, (size_t)n, sizeof *o, porData); }
  r->nVis = r->feitas = r->contam = r->faltaMin = 0; r->atual = -1;
  for (int k = 0; k < n; k++) {
    RotaParada *p = &r->p[o[k]];
    medir(p);
    p->estado = p->vistos >= p->total ? RP_VISTO : rota_pulada(i, p) ? RP_PULADO : p->rel > hoje ? RP_FUTURO : RP_NADA;
    if (p->estado == RP_FUTURO && escondeF) continue;
    if (p->estado != RP_PULADO && p->estado != RP_FUTURO) r->contam++;
    if (p->estado == RP_VISTO) r->feitas++;
    if (p->estado == RP_NADA) {
      r->faltaMin += p->tipo == 's' ? p->min * (p->total - p->vistos) : p->falta > 0 ? p->falta : p->min;
      if (!achou) { achou = 1; p->estado = RP_AGORA; }
    }
    if (soFaltam && p->estado == RP_VISTO) continue;
    if (p->estado == RP_AGORA) r->atual = r->nVis;
    r->vis[r->nVis++] = o[k];
  }
}
const RotaParada *rota_vis(const Rota *r, int k) { return r && k >= 0 && k < r->nVis && r->vis[k] < r->n ? &r->p[r->vis[k]] : NULL; }

int rotas_na_home(int *idx, int max) {
  int n = 0;
  if (!casa) return 0;
  for (int vez = 0; vez < 3; vez++) for (int i = 0; i < nR && n < max; i++) {
    const Rota *r = &R[i];
    const RotaParada *p = rota_vis(r, r->atual);
    int classe = r->atual < 0 ? 2 : r->feitas > 0 || (p && (p->pct > 0 || p->vistos > 0)) ? 0 : 1;
    if (r->na && r->n && classe == vez) idx[n++] = i;
  }
  return n;
}
int rotas_seguinte(const char *id, char tipo, int temp, int *mapa, int *agora, int *depois) {
  int melhor = -1;
  if (!id || !id[0]) return 0;
  for (int i = 0; i < nR; i++) {
    const Rota *r = &R[i];
    int a = -1, d = -1;
    if (!r->na || !r->contam) continue;
    for (int k = 0; k < r->nVis; k++) {
      const RotaParada *p = &r->p[r->vis[k]];
      if (a < 0) { if (p->tipo == tipo && !strcmp(p->id, id) && (!p->temp || !temp || p->temp == temp)) a = k; }
      else if (p->estado == RP_NADA || p->estado == RP_AGORA) { d = k; break; }
    }
    if (a < 0 || d < 0) continue;
    // In more than one map: the one the person has gone further in.
    if (melhor < 0 || r->feitas * (R[melhor].contam ? R[melhor].contam : 1) > R[melhor].feitas * r->contam) { melhor = i; *mapa = i; *agora = a; *depois = d; }
  }
  return melhor >= 0;
}

static int novoId(char *d, size_t n) { for (int k = 1; k < 1000; k++) { snprintf(d, n, "own%d", k); if (rota_achar(d) < 0) return 1; } return 0; }
int rota_nova(const char *nome) {
  Rota *r;
  int q = 0;
  for (int i = 0; i < nR; i++) q += R[i].propria;
  if (q >= ROTA_PROPRIAS || nR >= ROTA_MAX) return -1;
  r = &R[nR]; memset(r, 0, sizeof *r);
  if (!novoId(r->id, sizeof r->id)) return -1;
  limpo(r->nome, sizeof r->nome, nome); if (!r->nome[0]) snprintf(r->nome, sizeof r->nome, "%s", "Road map");
  snprintf(r->cat, sizeof r->cat, "own"); r->propria = r->na = 1; r->atual = -1;
  tocar();
  return nR++;
}
int rota_copiar(int de, const char *nome) {
  const Rota *o = rota(de);
  int i = o ? rota_nova(nome) : -1;
  Rota *r = rota(i);
  if (!r) return -1;
  o = rota(de);
  for (int k = 0; k < o->nCap; k++) { void *q = realloc(r->cap, sizeof *r->cap * (size_t)(r->nCap + 1)); if (!q) break; r->cap = q; memcpy(r->cap[r->nCap++], o->cap[k], sizeof *r->cap); }
  for (int k = 0; k < o->n; k++) { RotaParada *p; if (o->p[k].extra && !extras) continue; p = vaga(r); if (!p) break; *p = o->p[k]; if (p->cap >= r->nCap) p->cap = -1; }
  return i;
}
void rota_apagar(int i) {
  Rota *r = rota(i);
  if (!r || !r->propria) return;
  { char k[48]; size_t t; snprintf(k, sizeof k, "%s|", r->id); t = strlen(k);
    for (int j = 0; j < nPul; ) if (!strncmp(pul[j], k, t)) { memmove(pul[j], pul[j + 1], sizeof *pul * (size_t)(nPul - j - 1)); nPul--; } else j++; }
  soltar(r);
  memmove(r, r + 1, sizeof *r * (size_t)(nR - i - 1)); nR--;
  memset(&R[nR], 0, sizeof *R);
  tocar();
}
void rota_renomear(int i, const char *nome) { Rota *r = rota(i); char n[64]; limpo(n, sizeof n, nome); if (r && r->propria && n[0] && strcmp(n, r->nome)) { memcpy(r->nome, n, sizeof n); tocar(); } }
int rota_por(int i, const char *id, char tipo, const char *nome, int rel, int min) {
  const Rota *r = rota(i);
  for (int k = 0; r && id && k < r->n; k++) if (!strcmp(r->p[k].id, id) && r->p[k].tipo == tipo) return 0;   // also when one of its seasons is there
  return rota_por_temp(i, id, tipo, 0, nome, rel, min);
}
int rota_por_temp(int i, const char *id, char tipo, int temp, const char *nome, int rel, int min) {
  Rota *r = rota(i);
  RotaParada *p;
  if (!r || !r->propria || !id || !id[0] || !nome || !nome[0] || strlen(id) >= sizeof p->id || strchr(id, '|')) return 0;
  if (tipo != 's' || temp < 0 || temp > ROTA_TEMPS) temp = 0;
  for (int k = 0; k < r->n; k++) if (!strcmp(r->p[k].id, id) && r->p[k].tipo == tipo && r->p[k].temp == temp) return 0;
  // The same title in a ready map brings its episodes, date and length.
  for (int j = 0; j < nR; j++) for (int k = 0; j != i && k < R[j].n; k++) if (R[j].p[k].temp == temp && !strcmp(R[j].p[k].id, id)) {
    if (!(p = vaga(r))) return 0;
    *p = R[j].p[k]; p->cap = r->nCap - 1; p->extra = 0;
    tocar();
    return 1;
  }
  if (!(p = vaga(r))) return 0;
  snprintf(p->id, sizeof p->id, "%s", id); p->tipo = tipo == 's' ? 's' : 'm'; p->temp = temp; p->rel = rel; p->min = min; p->cap = r->nCap - 1;
  limpo(p->nome, sizeof p->nome, nome);
  tocar();
  return 1;
}
void rota_definir_capa(int i, const char *id) {
  Rota *r = rota(i);
  if (!r || !r->propria || !id) return;
  limpo(r->capa, sizeof r->capa, strcmp(r->capa, id) ? id : "");
  tocar();
}
const char *rota_nome_pronto(const char *id) { for (int i = 0; id && i < nR; i++) for (int k = 0; k < R[i].n; k++) if (!strcmp(R[i].p[k].id, id)) return R[i].p[k].nome; return NULL; }

// --- a map for a friend ------------------------------------------------------------------
// Bytes: 'R', version 1, length of the name, the name, the cover (0 = automatic, else stop
// + 1), then 4 bytes a stop (26 bits of the IMDb number, 1 = series, 5 bits of season) and
// one sum. Written in base64url.
static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
#define COD_BYTES (4 + 30 + ROTA_PARADAS * 4 + 1)
static unsigned char soma(const unsigned char *b, int n) { unsigned s = 0x5a; for (int i = 0; i < n; i++) s = (s * 31u + b[i]) & 0xffffu; return (unsigned char)(s ^ s >> 8); }
int rota_codigo(int i, char *d, size_t n) {
  const Rota *r = rota(i);
  unsigned char b[COD_BYTES];
  char nome[31];
  int u = 0, q = 0, lugar;
  if (!r || !d || !n) return 0;
  d[0] = 0;
  limpo(nome, sizeof nome, r->nome);
  b[u++] = 'R'; b[u++] = 1; b[u++] = (unsigned char)strlen(nome);
  memcpy(b + u, nome, strlen(nome)); u += (int)strlen(nome);
  lugar = u; b[u++] = 0;
  for (int k = 0; k < r->n; k++) {
    const RotaParada *p = &r->p[k];
    char *fim;
    unsigned long v;
    if (strncmp(p->id, "tt", 2) || (p->extra && !extras && !r->propria)) continue;
    v = strtoul(p->id + 2, &fim, 10);
    if (*fim || !v || v >= 1ul << 26) continue;
    q++;
    if (r->capa[0] && !b[lugar] && !strcmp(r->capa, p->id)) b[lugar] = (unsigned char)q;
    v = v << 6 | (p->tipo == 's' ? 32u : 0u) | (unsigned)(p->temp & 31);
    b[u++] = (unsigned char)(v >> 24); b[u++] = (unsigned char)(v >> 16); b[u++] = (unsigned char)(v >> 8); b[u++] = (unsigned char)v;
  }
  if (!q) return 0;
  b[u] = soma(b, u); u++;
  { size_t w = 0;
    if ((size_t)(u * 4 + 2) / 3 + 1 > n) return 0;
    for (int k = 0; k < u; k += 3) {
      unsigned v = (unsigned)b[k] << 16 | (k + 1 < u ? (unsigned)b[k + 1] << 8 : 0u) | (k + 2 < u ? b[k + 2] : 0u);
      d[w++] = B64[v >> 18]; d[w++] = B64[v >> 12 & 63];
      if (k + 1 < u) d[w++] = B64[v >> 6 & 63];
      if (k + 2 < u) d[w++] = B64[v & 63];
    }
    d[w] = 0; }
  return q;
}
int rota_codigo_ler(const char *cod, char nome[64], RotaItem *it, int max, int *capa) {
  unsigned char b[COD_BYTES + 3];
  int u = 0, nb = 0, n = 0, t, c;
  unsigned v = 0;
  const char *s;
  if (!cod || !nome || !it) return 0;
  if ((s = strstr(cod, "/map/"))) cod = s + 5;            // the whole link works too
  while (*cod == ' ' || *cod == '\n') cod++;
  for (; *cod && (s = strchr(B64, *cod)); cod++) {
    v = v << 6 | (unsigned)(s - B64); nb += 6;
    if (nb >= 8) { nb -= 8; if (u >= COD_BYTES) return 0; b[u++] = (unsigned char)(v >> nb); v &= (1u << nb) - 1u; }
  }
  while (*cod == ' ' || *cod == '\n' || *cod == '\r') cod++;
  if (*cod || u < 9 || b[0] != 'R' || b[1] != 1 || b[2] > 30 || soma(b, u - 1) != b[u - 1]) return 0;
  t = 3 + b[2]; u--;
  if (t + 1 >= u || (u - t - 1) % 4) return 0;
  { char q[31]; memcpy(q, b + 3, b[2]); q[b[2]] = 0;
    for (int k = 0; k < b[2]; k++) if ((unsigned char)q[k] < 32) q[k] = ' ';
    limpo(nome, 64, q); }
  c = b[t++];
  for (; t < u && n < max; t += 4) {
    unsigned x = (unsigned)b[t] << 24 | (unsigned)b[t + 1] << 16 | (unsigned)b[t + 2] << 8 | b[t + 3];
    RotaItem *o = &it[n];
    if (!(x >> 6)) return 0;
    snprintf(o->id, sizeof o->id, "tt%07u", x >> 6);
    o->tipo = x & 32u ? 's' : 'm'; o->temp = o->tipo == 's' && (x & 31u) <= ROTA_TEMPS ? (int)(x & 31u) : 0;
    n++;
  }
  if (capa) *capa = c > 0 && c <= n ? c - 1 : -1;
  return n;
}
void rota_tirar(int i, int k) {
  Rota *r = rota(i);
  if (!r || !r->propria || k < 0 || k >= r->n) return;
  memmove(&r->p[k], &r->p[k + 1], sizeof *r->p * (size_t)(r->n - k - 1));
  // vaga() grows the block at multiples of 16; a shorter list keeps the block it has.
  r->n--; r->nVis = 0; r->atual = -1;
  tocar();
}
void rota_mover(int i, int k, int para) {
  Rota *r = rota(i);
  RotaParada t;
  if (!r || !r->propria || k < 0 || k >= r->n || para < 0 || para >= r->n || k == para) return;
  t = r->p[k]; t.cap = r->p[para].cap;
  if (para > k) memmove(&r->p[k], &r->p[k + 1], sizeof t * (size_t)(para - k));
  else memmove(&r->p[para + 1], &r->p[para], sizeof t * (size_t)(k - para));
  r->p[para] = t;
  tocar();
}
