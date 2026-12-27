// See lmcharts.h.
#include "lmcharts.h"
#include "dados.h"
#include "js.h"
#include "rede.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// The countries of the chooser, their names in the app's own language and Deezer's list.
static const struct { char cod[3]; const char *nome; long long dz; } PAISES[] = {
  { "PH", "Filipinas", 1362518895 }, { "US", "Estados Unidos", 1313621735 }, { "JP", "Japão", 1362508955 },
  { "KR", "Coreia do Sul", 1362510315 }, { "GB", "Reino Unido", 1111142221 }, { "AU", "Austrália", 1313616925 },
  { "CA", "Canadá", 1652248171 }, { "SG", "Singapura", 1313620765 }, { "SA", "Arábia Saudita", 1362521285 },
  { "BR", "Brasil", 1111141961 }, { "PT", "Portugal", 1362519755 }, { "ES", "Espanha", 1116190041 },
  { "FR", "França", 1109890291 }, { "DE", "Alemanha", 1111143121 }, { "IT", "Itália", 1116187241 },
  { "NL", "Países Baixos", 1266971851 }, { "MX", "México", 1111142361 }, { "AR", "Argentina", 1279119721 },
  { "CO", "Colômbia", 1116188451 }, { "IN", "Índia", 0 }, { "ID", "Indonésia", 1116188761 },
  { "MY", "Malásia", 1362515675 }, { "TH", "Tailândia", 1362524475 }, { "VN", "Vietnã", 0 },
  { "TW", "Taiwan", 0 }, { "HK", "Hong Kong", 0 }, { "AE", "Emirados Árabes Unidos", 0 },
  { "TR", "Turquia", 1116189071 }, { "PL", "Polônia", 1266972311 }, { "SE", "Suécia", 1313620305 },
  { "NO", "Noruega", 1313619885 }, { "DK", "Dinamarca", 1313618905 }, { "IE", "Irlanda", 1313619455 },
  { "GR", "Grécia", 0 }, { "NZ", "Nova Zelândia", 0 }, { "ZA", "África do Sul", 1362528775 },
  { "EG", "Egito", 1362501615 },
};
#define N_PAISES ((int)(sizeof PAISES / sizeof *PAISES))
#define DZ_MUNDO 3155776842LL
int lmc_paises(void) { return N_PAISES; }
const char *lmc_pais_cod(int i) { return i >= 0 && i < N_PAISES ? PAISES[i].cod : ""; }
static int paisN(const char *c) { for (int i = 0; i < N_PAISES; i++) if (!strcmp(PAISES[i].cod, c)) return i; return -1; }
const char *lmc_pais_nome(const char *c) { int i = paisN(c); return i >= 0 ? PAISES[i].nome : c; }
static long long deezerDe(const char *c) { int i = paisN(c); return !strcmp(c, LMC_MUNDO) ? DZ_MUNDO : i >= 0 ? PAISES[i].dz : 0; }
int lmc_existe(int fonte, int tipo, const char *p) {
  int mundo = !strcmp(p, LMC_MUNDO);
  if (strlen(p) != 2) return 0;
  if (tipo == LMC_ALBUNS) return fonte == LMC_APPLE && !mundo;
  return fonte == LMC_SPOTIFY || (fonte == LMC_DEEZER ? deezerDe(p) != 0 : !mundo);
}

// --- names -------------------------------------------------------------------------------
static int comeca(const char *s, const char *p) { return !strncasecmp(s, p, strlen(p)); }
// What is said between brackets about a recording, and not its name.
static int enfeite(const char *s) {
  static const char *const E[] = { "feat", "ft.", "ft ", "w/", "with ", "official", "lyric", "audio", "video", "visuali", "music video", "mv", "m/v", "prod" };
  for (size_t i = 0; i < sizeof E / sizeof *E; i++) if (comeca(s, E[i])) return 1;
  return 0;
}
// Small letters and digits, one space between words; accents of Latin letters keep their letter.
static void norma(const char *s, char *d, size_t n) {
  size_t k = 0;
  int esp = 0;
  for (; *s && k + 3 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c == '(' || c == '[') && enfeite(s + 1)) { const char *f = strchr(s, c == '(' ? ')' : ']'); if (!f) break; s = f; esp = 1; continue; }
    if (c == ' ' && k && (comeca(s, " feat. ") || comeca(s, " feat ") || comeca(s, " ft. ") || comeca(s, " ft "))) break;
    if (c == '\'' || c == '`') continue;
    if (c == 0xE2 && (unsigned char)s[1] == 0x80 && (unsigned char)s[2] && ((unsigned char)s[2] & 0xFE) == 0x98) { s += 2; continue; }   // the curly '
    if (c < 0x80 && !isalnum(c)) { esp = 1; continue; }
    if (esp && k) d[k++] = ' ';
    esp = 0;
    if (c == 0xC3 && s[1]) {
      static const char L[] = "aaaaaa\0ceeeeiiii\0nooooo\0ouuuuy\0";   // from U+00C0
      unsigned v = (unsigned char)*++s & 0x1Fu;
      char l = v < sizeof L ? L[v] : 0;
      if (l) d[k++] = l; else { d[k++] = (char)0xC3; d[k++] = (char)(0xA0 | v); }
    } else d[k++] = (char)tolower(c);
  }
  d[k] = 0;
}
static void primeiro(const char *q, char *d, size_t n) {   // the first of the artists
  static const char *const S[] = { ", ", " & ", " x ", " feat", " ft.", " and ", " with ", " \xC2\xB7 " };
  size_t m = strlen(q);
  char b[120];
  for (size_t i = 0; i < sizeof S / sizeof *S; i++) for (size_t j = 1; j < m; j++) if (comeca(q + j, S[i])) { m = j; break; }
  snprintf(b, sizeof b, "%.*s", (int)(m < sizeof b ? m : sizeof b - 1), q);
  norma(b, d, n);
}
static int contemPal(const char *a, const char *b) {   // `b` in `a`, whole words
  size_t n = strlen(b);
  if (!n) return 0;
  for (const char *p = a; (p = strstr(p, b)) != NULL; p++) if ((p == a || p[-1] == ' ') && (!p[n] || p[n] == ' ')) return 1;
  return 0;
}
int lmc_mesma(const char *t1, const char *q1, const char *t2, const char *q2) {
  char a[200], b[200], x[120], y[120], j[330];
  norma(t1, a, sizeof a); norma(t2, b, sizeof b); primeiro(q1, x, sizeof x); primeiro(q2, y, sizeof y);
  if (!a[0] || !b[0]) return 0;
  if (!strcmp(a, b)) { char i[200], k[200]; norma(q1, i, sizeof i); norma(q2, k, sizeof k); return contemPal(i, y) || contemPal(k, x) || !x[0] || !y[0]; }
  // The title of a video: "Artist - Title".
  if (y[0]) { snprintf(j, sizeof j, "%s %s", y, b); if (!strcmp(j, a)) return 1; }
  if (x[0]) { snprintf(j, sizeof j, "%s %s", x, a); if (!strcmp(j, b)) return 1; }
  return 0;
}
static unsigned hashDe(const char *t, const char *q) {
  char a[200], x[120];
  unsigned h = 2166136261u;
  norma(t, a, sizeof a); primeiro(q, x, sizeof x);
  for (const char *s = a; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  h = (h ^ '|') * 16777619u;
  for (const char *s = x; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h ? h : 1u;
}
int lmc_escolher(const LmpPagina *p, const char *titulo, const char *quem) {
  static const char *const RUIM[] = { "karaoke", "instrumental", "cover", "sped up", "slowed", "nightcore", "tribute", "8d", "remix", "live" };
  char t[200], q[120], a[200], b[200];
  int m = -1, mp = 0;
  norma(titulo, t, sizeof t); primeiro(quem, q, sizeof q);
  for (int i = 0; p && i < p->nFx && i < 10; i++) {
    const LmpFaixa *f = &p->fx[i];
    int s = 0, ar;
    if (!f->it.id[0]) continue;
    norma(f->it.titulo, a, sizeof a); norma(f->it.canal, b, sizeof b);
    ar = !q[0] || contemPal(b, q) || (b[0] && contemPal(q, b)) || contemPal(a, q);
    if (!strcmp(a, t)) s = 60; else if (contemPal(a, t) || contemPal(t, a)) s = 36; else continue;
    if (ar) s += 40; else if (s < 60 || i > 2) continue;   // another script may write the name otherwise: only an equal title, near the top
    for (size_t k = 0; k < sizeof RUIM / sizeof *RUIM; k++) if (contemPal(a, RUIM[k]) && !contemPal(t, RUIM[k])) s -= 45;
    s -= i;
    if (s > mp) { mp = s; m = i; }
  }
  return m;
}

// --- reading -------------------------------------------------------------------------------
void lmc_liberar(LmcLista *l) { if (!l) return; free(l->fx); free(l->lg); free(l->base); l->fx = NULL; l->lg = NULL; l->base = NULL; l->n = l->nBase = 0; }
static int abre(LmcLista *o) {
  o->fx = calloc(LMC_MAX, sizeof *o->fx); o->lg = calloc(LMC_MAX, sizeof *o->lg); o->n = 0;
  return o->fx && o->lg;
}
static void limpo(char *s) { for (; *s; s++) if ((unsigned char)*s < 32) *s = ' '; }
static LmpFaixa *poe(LmcLista *o, const char *t, const char *q) {
  LmpFaixa *f;
  if (o->n >= LMC_MAX || !t[0]) return NULL;
  f = &o->fx[o->n];
  snprintf(f->it.titulo, sizeof f->it.titulo, "%s", t); snprintf(f->it.canal, sizeof f->it.canal, "%s", q);
  limpo(f->it.titulo); limpo(f->it.canal);
  o->lg[o->n].mud = LMC_SEM;
  o->n++;
  return f;
}
static void lerApple(const char *c, LmcLista *o) {
  const char *fim = c + strlen(c);
  for (const char *p = js_array(c, fim, "results"); p && *p == '{'; ) {
    const char *f = js_fim(p);
    char t[200] = "", q[160] = "";
    LmpFaixa *x;
    if (!f) break;
    js_texto_raiz_em(p, f, "name", t, sizeof t); js_texto_raiz_em(p, f, "artistName", q, sizeof q);
    if ((x = poe(o, t, q)) != NULL) js_texto_raiz_em(p, f, "artworkUrl100", x->it.capa, sizeof x->it.capa);
    p = js_prox(f);
  }
}
static void lerDeezer(const char *c, LmcLista *o) {
  const char *fim = c + strlen(c);
  for (const char *p = js_array(c, fim, "data"); p && *p == '{'; ) {
    const char *f = js_fim(p), *a, *b;
    char t[200] = "", q[160] = "";
    LmpFaixa *x;
    if (!f) break;
    js_texto_raiz_em(p, f, "title", t, sizeof t);
    a = js_valor_raiz_em(p, f, "artist"); b = js_valor_raiz_em(p, f, "album");
    if (a && *a == '{') js_texto_raiz_em(a, js_fim(a), "name", q, sizeof q);
    if ((x = poe(o, t, q)) != NULL) {
      if (b && *b == '{') js_texto_raiz_em(b, js_fim(b), "cover_big", x->it.capa, sizeof x->it.capa);
      x->it.duracao = (long)js_num(p, f, "duration", 0);
    }
    p = js_prox(f);
  }
}
static void semTags(const char *a, const char *b, char *d, size_t n) {   // the text of a piece of HTML
  size_t k = 0;
  static const struct { const char *e; char c; } X[] = { { "&amp;", '&' }, { "&lt;", '<' }, { "&gt;", '>' }, { "&quot;", '"' }, { "&#39;", '\'' }, { "&#039;", '\'' }, { "&#x27;", '\'' }, { "&apos;", '\'' }, { "&nbsp;", ' ' } };
  for (; a < b && k + 1 < n; ) {
    if (*a == '<') { while (a < b && *a != '>') a++; if (a < b) a++; continue; }
    if (*a == '&') { size_t i = 0; for (; i < sizeof X / sizeof *X; i++) if (!strncmp(a, X[i].e, strlen(X[i].e))) break; if (i < sizeof X / sizeof *X) { d[k++] = X[i].c; a += strlen(X[i].e); continue; } }
    d[k++] = *a++;
  }
  while (k && isspace((unsigned char)d[k - 1])) k--;
  d[k] = 0;
  for (k = 0; isspace((unsigned char)d[k]); k++) { }
  if (k) memmove(d, d + k, strlen(d + k) + 1);
}
static void lerSpotify(const char *c, LmcLista *o) {   // place | change | <a>artist</a> - <a>title</a> (w/ others) | days | ...
  const char *p = strstr(c, "<tbody"), *fimT = p ? strstr(p, "</tbody") : NULL;
  if (!fimT) fimT = c + strlen(c);
  while (p && o->n < LMC_MAX && (p = strstr(p, "<tr")) != NULL && p < fimT) {
    const char *f = strstr(p, "</tr"), *q = p, *cel[4][2];
    char m[24], t[260], a[160], d[16];
    int k = 0;
    if (!f) break;
    for (; k < 4 && (q = strstr(q, "<td")) != NULL && q < f; k++) {
      const char *i = strchr(q, '>'), *e = i ? strstr(i, "</td") : NULL;
      if (!e || e > f) break;
      cel[k][0] = i + 1; cel[k][1] = e; q = e;
    }
    p = f;
    if (k < 4) continue;
    semTags(cel[1][0], cel[1][1], m, sizeof m); semTags(cel[3][0], cel[3][1], d, sizeof d);
    { const char *s = strstr(cel[2][0], "</a>");   // the name of the artist may have " - " in it: it ends with its link
      if (!s || s > cel[2][1]) continue;
      semTags(cel[2][0], s, a, sizeof a); semTags(s, cel[2][1], t, sizeof t); }
    { const char *s = t; if (*s == '-') s++; while (*s == ' ') s++;
      if (!poe(o, s, a)) continue; }
    { LmcLugar *l = &o->lg[o->n - 1];
      l->dias = atoi(d);
      if (!strcasecmp(m, "NEW") || !strcasecmp(m, "RE")) { l->novo = 1; l->mud = 0; } else l->mud = m[0] == '+' || m[0] == '-' ? atoi(m) : 0; }
  }
}
int lmc_yt_lista(const char *j, char *d, size_t n) {
  static const char *const NOME[3] = { "Trending 20 ", "Daily Top Music Videos", "Top 100 Music Videos" };
  int m = 3;
  d[0] = 0;
  for (const char *p = j; p && (p = strstr(p, "\"musicTwoRowItemRenderer\"")) != NULL; ) {
    const char *a = strchr(p, '{'), *f = a ? js_fim(a) : NULL, *t;
    char nome[160] = "", id[64] = "";
    if (!f) break;
    t = js_valor_raiz_em(a, f, "title");
    if (t && *t == '{') { const char *g = js_fim(t); js_texto(t, g, "text", nome, sizeof nome); js_texto(t, g, "browseId", id, sizeof id); }
    if (!id[0]) js_texto(a, f, "browseId", id, sizeof id);
    if (!strncmp(id, "VL", 2)) for (int i = 0; i < m; i++) if (!strncmp(nome, NOME[i], strlen(NOME[i]))) { m = i; snprintf(d, n, "%s", id); }
    p = f;
  }
  return m < 3;
}
int lmc_ler(int fonte, int tipo, const char *c, LmcLista *o) {
  memset(o, 0, sizeof *o);
  o->fonte = fonte; o->tipo = tipo;
  if (!c || !c[0] || !abre(o)) return 0;
  if (fonte == LMC_APPLE) lerApple(c, o);
  else if (fonte == LMC_SPOTIFY) lerSpotify(c, o);
  else if (fonte == LMC_DEEZER) lerDeezer(c, o);
  else {
    LmpPagina *p = calloc(1, sizeof *p);
    if (p && lmp_ler(c, "VL", p)) for (int i = 0; i < p->nFx && o->n < LMC_MAX; i++) { o->lg[o->n].mud = LMC_SEM; o->fx[o->n++] = p->fx[i]; }
    if (p) { lmp_liberar(p); free(p); }
  }
  return o->n;
}

// --- yesterday and today --------------------------------------------------------------------
int lmc_dia(long long em) {
  time_t t = (time_t)em;
  struct tm *l = em > 0 ? localtime(&t) : NULL;
  return l ? (l->tm_year + 1900) * 400 + l->tm_yday : 0;
}
// `velha` is the list kept until now. Of another day: it is what today is compared with. Of today:
// the comparison it had goes on.
void lmc_comparar(LmcLista *nova, const LmcLista *velha) {
  if (!velha || !velha->n) return;
  free(nova->base); nova->base = NULL; nova->nBase = 0; nova->baseDia = 0;
  if (velha->dia == nova->dia) {
    if (velha->nBase && (nova->base = malloc(sizeof *nova->base * (size_t)velha->nBase)) != NULL) { memcpy(nova->base, velha->base, sizeof *nova->base * (size_t)velha->nBase); nova->nBase = velha->nBase; nova->baseDia = velha->baseDia; }
  } else if ((nova->base = malloc(sizeof *nova->base * (size_t)velha->n)) != NULL) {
    for (int i = 0; i < velha->n; i++) { nova->base[i].h = hashDe(velha->fx[i].it.titulo, velha->fx[i].it.canal); nova->base[i].pos = i; }
    nova->nBase = velha->n; nova->baseDia = velha->dia;
  }
  if (nova->fonte == LMC_SPOTIFY || !nova->nBase) return;   // that list says it itself
  for (int i = 0; i < nova->n; i++) {
    unsigned h = hashDe(nova->fx[i].it.titulo, nova->fx[i].it.canal);
    nova->lg[i].novo = 1; nova->lg[i].mud = 0;
    for (int k = 0; k < nova->nBase; k++) if (nova->base[k].h == h) { nova->lg[i].novo = 0; nova->lg[i].mud = nova->base[k].pos - i; break; }
  }
}
char *lmc_texto(const LmcLista *l) {
  size_t cap = 200 + (size_t)l->n * 1100 + (size_t)l->nBase * 24, k;
  char *t = malloc(cap);
  if (!t) return NULL;
  k = (size_t)snprintf(t, cap, "1\t%lld\t%d\t%d\n", l->em, l->dia, l->baseDia);
  for (int i = 0; i < l->n && k < cap; i++) {
    const LmpFaixa *f = &l->fx[i];
    k += (size_t)snprintf(t + k, cap - k, "i\t%d\t%d\t%d\t%ld\t%.24s\t%.31s\t%.31s\t%.200s\t%.120s\t%.590s\n", l->lg[i].mud, l->lg[i].novo, l->lg[i].dias, (long)f->it.duracao, l->fonte == LMC_YOUTUBE ? f->it.id : "", f->artId, f->albId, f->it.titulo, f->it.canal, f->it.capa);
  }
  for (int i = 0; i < l->nBase && k < cap; i++) k += (size_t)snprintf(t + k, cap - k, "b\t%08x\t%d\n", l->base[i].h, l->base[i].pos);
  if (k >= cap) { free(t); return NULL; }
  return t;
}
static const char *campo(const char *p, char *d, size_t n) {   // up to the tab or the end of the line
  size_t k = strcspn(p, "\t\r\n");
  if (n) snprintf(d, n, "%.*s", (int)(k < n ? k : n - 1), p);
  return p[k] == '\t' ? p + k + 1 : p + k;
}
int lmc_do_texto(const char *t, LmcLista *o) {   // fonte, tipo and pais are of who knows the name of the file
  char b[32];
  if (!t || strncmp(t, "1\t", 2) || !abre(o)) return 0;
  o->base = calloc(LMC_MAX, sizeof *o->base); o->nBase = 0;
  t = campo(t + 2, b, sizeof b); o->em = atoll(b); t = campo(t, b, sizeof b); o->dia = atoi(b); campo(t, b, sizeof b); o->baseDia = atoi(b);
  while ((t = strchr(t, '\n')) != NULL && *++t) {
    if (t[0] == 'i' && t[1] == '\t' && o->n < LMC_MAX) {
      LmpFaixa *f = &o->fx[o->n]; LmcLugar *l = &o->lg[o->n];
      const char *p = campo(t + 2, b, sizeof b); l->mud = atoi(b);
      p = campo(p, b, sizeof b); l->novo = atoi(b) != 0; p = campo(p, b, sizeof b); l->dias = atoi(b); p = campo(p, b, sizeof b); f->it.duracao = atol(b);
      p = campo(p, f->it.id, sizeof f->it.id); p = campo(p, f->artId, sizeof f->artId); p = campo(p, f->albId, sizeof f->albId);
      p = campo(p, f->it.titulo, sizeof f->it.titulo); p = campo(p, f->it.canal, sizeof f->it.canal); campo(p, f->it.capa, sizeof f->it.capa);
      if (f->it.titulo[0]) o->n++; else memset(f, 0, sizeof *f);
    } else if (t[0] == 'b' && t[1] == '\t' && o->base && o->nBase < LMC_MAX) {
      const char *p = campo(t + 2, b, sizeof b);
      o->base[o->nBase].h = (unsigned)strtoul(b, NULL, 16); campo(p, b, sizeof b); o->base[o->nBase++].pos = atoi(b);
    }
  }
  return o->n;
}

// --- the songs found -------------------------------------------------------------------------
#define N_PAR 600
#define PAR_VOO 3
typedef struct { unsigned h, uso; int est; long long em; LmpFaixa f; } Par;   // est: 0 free, 1 being asked, 2 found, 3 not there, 4 no answer
static Par *par;
static int voo, parMudou; static unsigned parUso, ger_;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
typedef struct Resp { struct Resp *prox; int que, est; unsigned h; LmpFaixa f; LmcLista *l; char chave[8]; } Resp;   // que: 0 a song, 1 a list
static Resp *respostas;
static void entregar(Resp *r) { pthread_mutex_lock(&trava); r->prox = respostas; respostas = r; pthread_mutex_unlock(&trava); }
#define ARQ_PAR "legacymusic-charts-pares.txt"
static void parLer(void) {
  char *t, b[32];
  int n = 0;
  if (par || !(par = calloc(N_PAR, sizeof *par))) return;
  if (!(t = dados_ler(ARQ_PAR))) return;
  for (const char *p = t; p && *p && n < N_PAR; p = strchr(p, '\n'), p = p ? p + 1 : NULL) {
    Par *x = &par[n];
    const char *q = campo(p, b, sizeof b);
    x->h = (unsigned)strtoul(b, NULL, 16); q = campo(q, x->f.it.id, sizeof x->f.it.id); q = campo(q, b, sizeof b); x->f.it.duracao = atol(b);
    q = campo(q, x->f.artId, sizeof x->f.artId); q = campo(q, x->f.albId, sizeof x->f.albId); q = campo(q, x->f.alb, sizeof x->f.alb); campo(q, x->f.it.capa, sizeof x->f.it.capa);
    if (x->h && x->f.it.id[0]) { x->est = 2; n++; } else memset(x, 0, sizeof *x);
  }
  free(t);
}
static void parGravar(void) {
  size_t cap = N_PAR * 860 + 1, k = 0;
  char *t;
  static long long ult;
  long long ag = (long long)time(NULL);
  if (!parMudou || voo || ag - ult < 5 || !par || !(t = malloc(cap))) return;
  ult = ag; parMudou = 0; t[0] = 0;
  for (int i = 0; i < N_PAR; i++) if (par[i].est == 2) k += (size_t)snprintf(t + k, cap - k, "%08x\t%.24s\t%ld\t%.31s\t%.31s\t%.119s\t%.590s\n", par[i].h, par[i].f.it.id, (long)par[i].f.it.duracao, par[i].f.artId, par[i].f.albId, par[i].f.alb, par[i].f.it.capa);
  dados_gravar_leve(ARQ_PAR, t);
  free(t);
}
static Par *parDe(unsigned h) { for (int i = 0; par && i < N_PAR; i++) if (par[i].est && par[i].h == h) return &par[i]; return NULL; }
static void juntar(LmpFaixa *o, const LmpFaixa *a) {   // the names stay the ones of the chart
  snprintf(o->it.id, sizeof o->it.id, "%s", a->it.id);
  if (a->it.duracao > 0) o->it.duracao = a->it.duracao;
  snprintf(o->artId, sizeof o->artId, "%s", a->artId); snprintf(o->albId, sizeof o->albId, "%s", a->albId); snprintf(o->alb, sizeof o->alb, "%s", a->alb);
  if (!o->it.capa[0]) snprintf(o->it.capa, sizeof o->it.capa, "%s", a->it.capa);
}
static const char *const CAB[] = { "Content-Type: application/json", "Origin: https://music.youtube.com", "Referer: https://music.youtube.com/", NULL };
typedef struct { unsigned h; char q[300], t[200], a[160]; } PedPar;
static void *fioPar(void *v) {
  PedPar *p = v;
  Resp *r = calloc(1, sizeof *r);
  LmpPagina *o = calloc(1, sizeof *o);
  char m[16], url[96], c[900], *j;
  int st = 0;
  if (r) { r->h = p->h; r->est = 4; }
  if (r && o && lmp_corpo(p->q, "", m, sizeof m, c, sizeof c)) {
    snprintf(url, sizeof url, "https://music.youtube.com/youtubei/v1/%s?prettyPrint=false", m);
    j = rede_postar_st(url, 15, CAB, c, &st);
    if (st == 200 && j) {
      int k = lmp_ler(j, p->q, o) ? lmc_escolher(o, p->t, p->a) : -1;
      r->est = k >= 0 ? 2 : 3;
      if (k >= 0) r->f = o->fx[k];
    }
    free(j);
  }
  if (o) { lmp_liberar(o); free(o); }
  free(p);
  if (r) entregar(r); else { pthread_mutex_lock(&trava); voo--; pthread_mutex_unlock(&trava); }
  return NULL;
}
int lmc_par(const LmpFaixa *f, LmpFaixa *o) {
  unsigned h;
  Par *x;
  PedPar *p;
  pthread_t t;
  long long ag = (long long)time(NULL);
  if (o && o != f) *o = *f;
  if (f->it.id[0]) return 1;
  if (!f->it.titulo[0]) return -1;
  parLer();
  if (!par) return -1;
  h = hashDe(f->it.titulo, f->it.canal);
  x = parDe(h);
  if (x) {
    x->uso = ++parUso;
    if (x->est == 2) { if (o) juntar(o, &x->f); return 1; }
    if (x->est == 1) return 0;
    if (ag - x->em < (x->est == 3 ? 1800 : 20)) return -1;
  }
  pthread_mutex_lock(&trava);
  if (voo >= PAR_VOO) { pthread_mutex_unlock(&trava); return 0; }
  voo++;
  pthread_mutex_unlock(&trava);
  if (!x) {
    for (int i = 0; i < N_PAR; i++) if (par[i].est != 1 && (!x || !par[i].est || (x->est && par[i].uso < x->uso))) { x = &par[i]; if (!x->est) break; }
    memset(x, 0, sizeof *x);
  }
  x->h = h; x->est = 1; x->uso = ++parUso; x->em = ag;
  if ((p = calloc(1, sizeof *p)) != NULL) {
    char a[200], b[120];
    norma(f->it.titulo, a, sizeof a); primeiro(f->it.canal, b, sizeof b);
    p->h = h;
    snprintf(p->q, sizeof p->q, "?s:%.160s %.100s", a[0] ? a : f->it.titulo, b[0] ? b : f->it.canal);
    snprintf(p->t, sizeof p->t, "%.199s", f->it.titulo); snprintf(p->a, sizeof p->a, "%.159s", f->it.canal);
    if (!pthread_create(&t, NULL, fioPar, p)) { pthread_detach(t); return 0; }
    free(p);
  }
  x->est = 4;
  pthread_mutex_lock(&trava); voo--; pthread_mutex_unlock(&trava);
  return -1;
}

// --- the lists ---------------------------------------------------------------------------------
static struct { char chave[8]; int lido, pedindo, erro; unsigned uso; long long tentou; LmcLista *l; } cache[LMC_CACHE];   // chave: source, kind, country
static unsigned conta;
static LmcLista *lixo[2][LMC_CACHE * 2]; static int nLixo[2];
static int listasVoo;
#define LISTA_VOO 2
static int jogar(LmcLista *l) { if (!l) return 1; if (nLixo[0] >= LMC_CACHE * 2) return 0; lixo[0][nLixo[0]++] = l; return 1; }
static void chaveDe(int fonte, int tipo, const char *p, char *d) { snprintf(d, 8, "%d%d%.2s", fonte % 10, tipo % 10, p); }
static void arquivoDe(const char *chave, char *d, size_t n) { snprintf(d, n, "legacymusic-charts-%s.txt", chave); }
typedef struct { int fonte, tipo; char pais[3], chave[8]; } PedLista;
static char *baixar(const PedLista *p, int *st) {
  char u[200], cc[3];
  *st = 0;
  snprintf(cc, sizeof cc, "%c%c", tolower((unsigned char)p->pais[0]), tolower((unsigned char)p->pais[1]));
  if (p->fonte == LMC_APPLE) { snprintf(u, sizeof u, "https://rss.marketingtools.apple.com/api/v2/%s/music/most-played/%d/%s.json", cc, LMC_MAX, p->tipo == LMC_ALBUNS ? "albums" : "songs"); return rede_baixar_st(u, 20, NULL, st); }
  if (p->fonte == LMC_SPOTIFY) { snprintf(u, sizeof u, "https://kworb.net/spotify/country/%s_daily.html", !strcmp(p->pais, LMC_MUNDO) ? "global" : cc); return rede_baixar_st(u, 20, NULL, st); }
  if (p->fonte == LMC_DEEZER) { snprintf(u, sizeof u, "https://api.deezer.com/playlist/%lld/tracks?limit=%d", deezerDe(p->pais), LMC_MAX); return rede_baixar_st(u, 20, NULL, st); }
  { char c[900], m[16], id[64], *j;
    snprintf(c, sizeof c, "{\"context\":{\"client\":{\"clientName\":\"WEB_REMIX\",\"clientVersion\":\"1.20241202.01.00\",\"hl\":\"en\",\"gl\":\"%s\"}},\"browseId\":\"FEmusic_charts\",\"formData\":{\"selectedValues\":[\"%s\"]}}", p->pais, p->pais);
    j = rede_postar_st("https://music.youtube.com/youtubei/v1/browse?prettyPrint=false", 20, CAB, c, st);
    if (*st != 200 || !lmc_yt_lista(j ? j : "", id, sizeof id)) { free(j); return NULL; }
    free(j);
    if (!lmp_corpo(id, p->pais, m, sizeof m, c, sizeof c)) return NULL;
    return rede_postar_st("https://music.youtube.com/youtubei/v1/browse?prettyPrint=false", 20, CAB, c, st); }
}
static void *fioLista(void *v) {
  PedLista *p = v;
  Resp *r = calloc(1, sizeof *r);
  LmcLista *l = calloc(1, sizeof *l);
  int st = 0, ok = 0;
  char *c = r && l ? baixar(p, &st) : NULL;
  if (c && st == 200) ok = lmc_ler(p->fonte, p->tipo, c, l) > 0;
  free(c);
  if (l) { l->fonte = p->fonte; l->tipo = p->tipo; snprintf(l->pais, sizeof l->pais, "%s", p->pais); l->em = (long long)time(NULL); l->dia = lmc_dia(l->em); }
  printf("[legacymusic] chart %s: http %d, %d line(s)\n", p->chave, st, ok ? l->n : 0);
  fflush(stdout);
  if (!ok && l) { lmc_liberar(l); free(l); l = NULL; }
  if (r) { r->que = 1; r->l = l; snprintf(r->chave, sizeof r->chave, "%s", p->chave); entregar(r); }
  else { if (l) { lmc_liberar(l); free(l); } pthread_mutex_lock(&trava); listasVoo--; pthread_mutex_unlock(&trava); }
  free(p);
  return NULL;
}
static void aplicarPares(LmcLista *l) {
  if (l->tipo != LMC_MUSICAS || !par) return;
  for (int i = 0; i < l->n; i++) if (!l->fx[i].it.id[0]) { Par *x = parDe(hashDe(l->fx[i].it.titulo, l->fx[i].it.canal)); if (x && x->est == 2) juntar(&l->fx[i], &x->f); }
}
// The list of Spotify brings no pictures: another list of the same country may have them.
static void capasDe(LmcLista *l) {
  for (int i = 0; i < l->n; i++) for (int k = 0; k < LMC_CACHE && !l->fx[i].it.capa[0]; k++) {
    const LmcLista *o = cache[k].l;
    if (!o || o == l || o->tipo != l->tipo) continue;
    for (int j = 0; j < o->n; j++) if (o->fx[j].it.capa[0] && lmc_mesma(l->fx[i].it.titulo, l->fx[i].it.canal, o->fx[j].it.titulo, o->fx[j].it.canal)) { snprintf(l->fx[i].it.capa, sizeof l->fx[i].it.capa, "%s", o->fx[j].it.capa); break; }
  }
}
static int lugarDe(int fonte, int tipo, const char *p) {
  char c[8], arq[64], *t;
  int k = -1;
  if (!lmc_existe(fonte, tipo, p)) return -1;
  chaveDe(fonte, tipo, p, c);
  for (int i = 0; i < LMC_CACHE; i++) if (!strcmp(cache[i].chave, c)) { cache[i].uso = ++conta; return i; }
  for (int i = 0; i < LMC_CACHE; i++) if (!cache[i].pedindo && (k < 0 || cache[i].uso < cache[k].uso)) k = i;
  if (k < 0 || !jogar(cache[k].l)) return -1;
  memset(&cache[k], 0, sizeof cache[k]);
  snprintf(cache[k].chave, sizeof cache[k].chave, "%s", c); cache[k].uso = ++conta;
  arquivoDe(c, arq, sizeof arq);
  if ((t = dados_ler(arq)) != NULL) {
    LmcLista *l = calloc(1, sizeof *l);
    if (l && lmc_do_texto(t, l)) { l->fonte = fonte; l->tipo = tipo; snprintf(l->pais, sizeof l->pais, "%s", p); parLer(); aplicarPares(l); cache[k].l = l; capasDe(l); ger_++; }
    else if (l) { lmc_liberar(l); free(l); }
    free(t);
  }
  return k;
}
const LmcLista *lmc_ver(int fonte, int tipo, const char *p) {
  int k = lugarDe(fonte, tipo, p), vencida;
  long long ag = (long long)time(NULL), idade;
  if (k < 0) return NULL;
  idade = cache[k].l ? ag - cache[k].l->em : 0;
  vencida = !cache[k].l || idade > LMC_VALE || idade < -86400 || cache[k].l->dia != lmc_dia(ag);
  if (vencida && !cache[k].pedindo && (!cache[k].tentou || ag - cache[k].tentou >= (cache[k].l ? 600 : 60)) && listasVoo < LISTA_VOO) {
    PedLista *q = calloc(1, sizeof *q);
    pthread_t t;
    cache[k].tentou = ag;
    if (q) {
      q->fonte = fonte; q->tipo = tipo; snprintf(q->pais, sizeof q->pais, "%s", p); snprintf(q->chave, sizeof q->chave, "%s", cache[k].chave);
      pthread_mutex_lock(&trava); listasVoo++; pthread_mutex_unlock(&trava);
      if (!pthread_create(&t, NULL, fioLista, q)) { pthread_detach(t); cache[k].pedindo = 1; cache[k].erro = 0; }
      else { free(q); pthread_mutex_lock(&trava); listasVoo--; pthread_mutex_unlock(&trava); cache[k].erro = 1; }
    }
  }
  return cache[k].l;
}
int lmc_estado(int fonte, int tipo, const char *p) {
  int k = lugarDe(fonte, tipo, p);
  if (k < 0) return LT_ERRO;
  return cache[k].l ? LT_PRONTO : cache[k].erro ? LT_ERRO : LT_CARREGANDO;
}
const LmcLista *lmc_melhor(int fonte, const char *p, int *est) {
  static const int ORD[LMC_FONTES] = { LMC_APPLE, LMC_SPOTIFY, LMC_DEEZER, LMC_YOUTUBE };
  int e = LT_ERRO;
  if (est) *est = LT_PRONTO;
  if (lmc_existe(fonte, LMC_MUSICAS, p)) {
    const LmcLista *l = lmc_ver(fonte, LMC_MUSICAS, p);
    if (l) return l;
    e = lmc_estado(fonte, LMC_MUSICAS, p);
  }
  for (int i = 0; i < LMC_FONTES && e == LT_ERRO; i++) if (ORD[i] != fonte && lmc_existe(ORD[i], LMC_MUSICAS, p)) {
    const LmcLista *l = lmc_ver(ORD[i], LMC_MUSICAS, p);
    if (l) return l;
    e = lmc_estado(ORD[i], LMC_MUSICAS, p);
  }
  if (est) *est = e;
  return NULL;
}
void lmc_repetir(void) {
  for (int i = 0; i < LMC_CACHE; i++) if (cache[i].erro) { cache[i].erro = 0; cache[i].tentou = 0; }
  for (int i = 0; par && i < N_PAR; i++) if (par[i].est == 4) par[i].em = 0;
}
unsigned lmc_geracao(void) { return ger_; }
int lmc_onde(const char *t, const char *q, LmcOnde *v, int max) {
  int n = 0;
  for (int k = 0; k < LMC_CACHE; k++) {
    const LmcLista *l = cache[k].l;
    if (!l || l->tipo != LMC_MUSICAS) continue;
    for (int i = 0; i < l->n; i++) if (lmc_mesma(t, q, l->fx[i].it.titulo, l->fx[i].it.canal)) {
      LmcOnde o = { l->fonte, i + 1, l->lg[i].mud, l->lg[i].dias, "" };
      int j;
      snprintf(o.pais, sizeof o.pais, "%s", l->pais);
      for (j = n; j > 0 && (v[j - 1].pos > o.pos || (v[j - 1].pos == o.pos && v[j - 1].fonte > o.fonte)); j--) if (j < max) v[j] = v[j - 1];
      if (j < max) { v[j] = o; if (n < max) n++; }
      break;
    }
  }
  return n;
}
void lmc_passo(void) {
  Resp *r;
  for (int i = 0; i < nLixo[1]; i++) { lmc_liberar(lixo[1][i]); free(lixo[1][i]); }
  memcpy(lixo[1], lixo[0], sizeof lixo[0]); nLixo[1] = nLixo[0]; nLixo[0] = 0;
  pthread_mutex_lock(&trava);
  r = respostas; respostas = NULL;
  for (Resp *x = r; x; x = x->prox) { if (x->que) listasVoo--; else voo--; }
  pthread_mutex_unlock(&trava);
  while (r) {
    Resp *p = r->prox;
    if (!r->que) {
      Par *x = parDe(r->h);
      if (x) {
        x->est = r->est; x->em = (long long)time(NULL);
        if (r->est == 2) { x->f = r->f; parMudou = 1; for (int k = 0; k < LMC_CACHE; k++) if (cache[k].l) aplicarPares(cache[k].l); }
        ger_++;
      }
    } else {
      int k = -1;
      for (int i = 0; i < LMC_CACHE; i++) if (!strcmp(cache[i].chave, r->chave)) k = i;
      if (k >= 0) cache[k].pedindo = 0;
      if (k >= 0 && r->l) {
        char arq[64], *t;
        lmc_comparar(r->l, cache[k].l);
        if (jogar(cache[k].l)) {
          cache[k].l = r->l; cache[k].erro = 0; r->l = NULL;
          parLer(); aplicarPares(cache[k].l);
          for (int i = 0; i < LMC_CACHE; i++) if (cache[i].l && cache[i].l->fonte == LMC_SPOTIFY) capasDe(cache[i].l);
          arquivoDe(r->chave, arq, sizeof arq);
          if ((t = lmc_texto(cache[k].l)) != NULL) { dados_gravar_leve(arq, t); free(t); }
          ger_++;
        }
      } else if (k >= 0) { cache[k].erro = !cache[k].l; ger_++; }
      if (r->l) { lmc_liberar(r->l); free(r->l); }
    }
    free(r);
    r = p;
  }
  parGravar();
}
