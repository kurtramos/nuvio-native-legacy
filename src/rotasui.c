// See rotasui.h. Sizes are the px of the approved drawing times `U` (paginakit.inc).
#include "rotasui.h"
#include "casavivo.h"
#pragma weak casavivo_pasta
#pragma weak casavivo_cartao
#pragma weak casavivo_banner
#include "ajustes.h"
#include "anim.h"
#include "anos.h"
#include "arteurl.h"
#include "catalogo.h"
#include "contalib.h"
#include "dados.h"
#include "descoberta.h"
#include "escala.h"
#include "gpunivel.h"
#include "idioma.h"
#include "js.h"
#include "layout.h"
#include "listas.h"
#include "perfilinfantil.h"
#include "perfiltv.h"
#include "perfis.h"
#include "pessoas.h"
#include "ponteiro.h"
#include "progresso.h"
#include "qrtex.h"
#include "rede.h"
#include "rotas.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include "visto.h"
#include "vistoep.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int cel(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float laEsc(void) { return cel() ? escala_min(1.75f) * layout_toque_fator() : 1.0f; }
#define LW (NV_LAYOUT_REAL_W / laEsc())
#define LH (NV_LAYOUT_REAL_H / laEsc())
#define TOQUE_MIN (120.0f * layout_toque_fator())
#define PK_PARADO 0
#define PK_ITENS 110
static float U = 1.5f;
enum { F_FECHADO = 0, F_MAPA, F_PARADA, F_ESCOLHA, F_EDITA, F_LINHA, F_LISTA, F_FIM, F_DA };
enum { I_VOLTAR = 1, I_CONT = 10, I_HIST, I_LANC, I_FALTAM, I_MAIS,
       I_TOCA = 20, I_PAGINA, I_VISTO, I_PULA, I_SOBE, I_DESCE, I_TIRA,
       I_CASA = 40, I_ORDEM, I_EXTRA, I_FUTURO, I_NOVA, I_CODIGO,
       I_POR = 50, I_SAGA, I_TRAKT, I_MDB, I_NUVIO, I_COPIA, I_NOME, I_APAGA,
       I_FTOCA = 70, I_FMAPA, I_FNAO, I_DA = 80, I_LINK, I_CAPA, I_ROTA = 100, I_STOP = 200, I_OPC = 300 };
static int fase, foco;
// Every label here goes through i18n() by hand: what is drawn may be a film's title.
#define txt_linha txt_linha_cru
#define txt_linha_corta txt_linha_corta_cru
#define txt_largura txt_largura_cru
#define txt_bloco_corta txt_bloco_corta_cru
#include "paginakit.inc"

static int sel, parada, veioEscolha, parVolta;       // the map, the stop (index in p), where Back goes
static float rol, rolMax, rolH;
static int focarFoco;
static Uint32 okEm;
static int segurou, pega = -1;                       // the row being moved on "make your own"
static RotaPedido ped;
static int pediu, apagar;

// --- file, watched marks, progress ----------------------------------------------------
static int perfil = -1;
static Uint32 lidoEm;
static void nomeArq(char *d, size_t n, int p) { snprintf(d, n, "rotas-p%d.txt", p > 0 ? p : 1); }
static ProgRegistro *prog; static int nProg; static unsigned progRev = ~0u;
static void progLer(void) {
  if (progRev == prog_revisao() && prog) return;
  if (!prog && !(prog = malloc(sizeof *prog * PROG_MAX))) return;
  progRev = prog_revisao();
  nProg = prog_ler(prog, PROG_MAX);
}
static int pctDe(const ProgRegistro *r) { return r->durSeg > 1.0 ? (int)(r->posSeg * 100.0 / r->durSeg) : 0; }
static int fTitulo(const char *id, char tipo) {
  int v = cat_historico_estado_id(id, tipo == 's' ? "series" : "movie");
  if (v >= 0 || tipo == 's') return v;
  for (int i = 0; i < nProg; i++) if (!strcmp(prog[i].contentId, id) && pctDe(&prog[i]) >= 90) return 1;
  return -1;
}
static void fEps(const char *id, const RotaParada *p, unsigned long long b[ROTA_TEMPS + 1]) {
  int n = contalib_n_vistos();
  for (int i = 0; i < n; i++) {
    const ContaVisto *v = contalib_visto(i);
    if (v && v->temporada > 0 && v->temporada <= ROTA_TEMPS && v->episodio > 0 && v->episodio <= 64 && !strcmp(v->id, id)) b[v->temporada] |= 1ull << (v->episodio - 1);
  }
  for (int i = 0; i < nProg; i++) if (prog[i].temporada > 0 && prog[i].temporada <= ROTA_TEMPS && prog[i].episodio > 0 && prog[i].episodio <= 64 && !strcmp(prog[i].contentId, id) && pctDe(&prog[i]) >= 90) b[prog[i].temporada] |= 1ull << (prog[i].episodio - 1);
  // What the app's own episode list says wins: there an unmark is an answer too.
  if (vistoep_conhecido(id)) for (int t = 1; t <= ROTA_TEMPS; t++) for (int e = 1; e <= p->ep[t]; e++) {
    int s = vistoep_estado(id, t, e);
    if (s == 1) b[t] |= 1ull << (e - 1); else if (s == 0) b[t] &= ~(1ull << (e - 1));
  }
}
static int fPonto(const char *id, char tipo, int temp, int *t, int *e, int *pct, int *falta) {
  const ProgRegistro *m = NULL;
  for (int i = 0; i < nProg; i++) {
    const ProgRegistro *r = &prog[i];
    if (strcmp(r->contentId, id) || (tipo == 's' ? r->episodio <= 0 || (temp && r->temporada != temp) : r->episodio > 0)) continue;
    if (!m || r->lastWatchedMs > m->lastWatchedMs) m = r;
  }
  if (!m || pctDe(m) < 1 || pctDe(m) >= 90) return 0;
  *t = m->temporada; *e = m->episodio; *pct = pctDe(m); *falta = (int)((m->durSeg - m->posSeg) / 60.0 + 0.5);
  return 1;
}
static int hojeN(void) { time_t a = time(NULL); struct tm *l = localtime(&a); return l ? (l->tm_year + 1900) * 10000 + (l->tm_mon + 1) * 100 + l->tm_mday : 20261226; }
static void recalcular(int i) { progLer(); rota_calcular(i, hojeN()); }
static void ler(void) {
  static const RotaFonte f = { fTitulo, fEps, fPonto };
  char nome[40], *t;
  rotas_fonte(&f);
  nomeArq(nome, sizeof nome, perfil);
  t = dados_ler(nome);
  rotas_ler(t);
  free(t);
  for (int i = 0; i < rotas_n(); i++) recalcular(i);
}
static void guardar(void) {
  char nome[40], *t;
  if (!rotas_mudou() || perfil < 0 || !(t = malloc(200000))) return;
  nomeArq(nome, sizeof nome, perfil);
  if (rotas_escrever(t, 200000)) dados_gravar(nome, t);
  free(t);
}
void rotasui_recarregar(void) { if (perfil >= 0) { ler(); if (fase == F_EDITA || fase == F_LINHA || fase == F_LISTA || fase == F_DA) { fase = F_ESCOLHA; foco = I_CASA; } else if (fase == F_PARADA) fase = F_MAPA; if (sel >= rotas_n()) sel = 0; } }

// --- words --------------------------------------------------------------------------
// "Before X" and "After X" are said in the person's language; X is a film and stays.
static const char *capTxt(const char *c, char *d, size_t n) {
  if (!strncmp(c, "Before ", 7)) { snprintf(d, n, i18n("Antes de %s"), c + 7); return d; }
  if (!strncmp(c, "After ", 6)) { snprintf(d, n, i18n("Depois de %s"), c + 6); return d; }
  if (!strcmp(c, "Fall of the Republic")) return i18n("A queda da República");
  if (!strcmp(c, "Rise of the Empire")) return i18n("A ascensão do Império");
  if (!strcmp(c, "The Rebellion")) return i18n("A Rebelião");
  if (!strcmp(c, "The New Republic")) return i18n("A Nova República");
  if (!strcmp(c, "The First Order")) return i18n("A Primeira Ordem");
  return c;
}
static const char *nomeRota(const Rota *r, char *d, size_t n) {
  if (strcmp(r->id, "doomsday")) { snprintf(d, n, "%s", r->nome); return d; }
  snprintf(d, n, i18n("O que ver antes de %s"), r->nome);
  return d;
}
static const char *nomeParada(const RotaParada *p, char *d, size_t n) {
  if (!p->temp) { snprintf(d, n, "%s", p->nome); return d; }
  snprintf(d, n, "%s · %s", p->nome, i18n("Temporada")); { size_t k = strlen(d); snprintf(d + k, n - k, " %d", p->temp); }
  return d;
}
static const char *minTxt(int m, char *d, size_t n) { if (m >= 60) snprintf(d, n, i18n("%d h %d min"), m / 60, m % 60); else snprintf(d, n, i18n("%d min"), m); return d; }
static const char *dataTxt(int rel, char *d, size_t n) { static const char *const M[] = { "jan", "fev", "mar", "abr", "mai", "jun", "jul", "ago", "set", "out", "nov", "dez" }; int m = rel / 100 % 100; if (m < 1 || m > 12) m = 1; snprintf(d, n, "%d %s %d", rel % 100, i18n(M[m - 1]), rel / 10000); return d; }
// The grey line of a stop: "2005", "3 seasons", "S1 E7", "Up next".
static const char *subParada(const RotaParada *p, char *d, size_t n) {
  char q[48] = "";
  int nt = 0;
  if (p->estado == RP_PULADO) return i18n("Pulado");
  if (p->estado == RP_FUTURO) return dataTxt(p->rel, d, n);
  if (p->estado == RP_AGORA && p->t > 0 && (p->vistos || p->pct)) { snprintf(q, sizeof q, i18n("T%d:E%d"), p->t, p->e); if (p->falta > 0) { char f[40]; snprintf(f, sizeof f, i18n("%d min restantes"), p->falta); snprintf(d, n, "%s · %s", q, f); } else snprintf(d, n, "%s", q); return d; }
  if (p->estado == RP_AGORA && p->pct) { snprintf(d, n, i18n("%d min restantes"), p->falta); return d; }
  for (int t = 1; t <= ROTA_TEMPS; t++) nt += p->ep[t] > 0;
  if (p->tipo == 's' && p->vistos && p->vistos < p->total) snprintf(q, sizeof q, i18n("%d de %d"), p->vistos, p->total);
  else if (p->tipo == 's' && !p->temp && nt > 1) snprintf(q, sizeof q, i18n("%d temporadas"), nt);
  else if (p->tipo == 's' && p->total > 1) snprintf(q, sizeof q, i18n("%d episódios"), p->total);
  else if (p->rel) snprintf(q, sizeof q, "%d", p->rel / 10000);
  if (p->estado == RP_AGORA) snprintf(d, n, "%s%s%s", i18n("A seguir"), q[0] ? " · " : "", q); else snprintf(d, n, "%s", q);
  return d;
}
static void poster(const char *id, char *d, size_t n) { if (!strncmp(id, "tt", 2)) snprintf(d, n, "https://images.metahub.space/poster/medium/%s/img", id); else d[0] = 0; }
static void fundoDe(const char *id, char *d, size_t n) { if (!strncmp(id, "tt", 2)) snprintf(d, n, "https://images.metahub.space/background/medium/%s/img", id); else d[0] = 0; }
static const RotaParada *cara(const Rota *r) { const RotaParada *p = rota_vis(r, r->atual); for (int k = 0; r->capa[0] && k < r->n; k++) if (!strcmp(r->p[k].id, r->capa)) return &r->p[k]; return p ? p : r->n ? &r->p[0] : NULL; }   // whose picture the map wears
static int numero(const Rota *r, const RotaParada *q) {   // the number of a stop, skipped ones do not count
  int n = 0, o = rotas_ordem() == ROTA_LANCAMENTO && !r->propria;
  if (q->extra && !rotas_extras() && !r->propria) return 0;
  for (int k = 0; k < r->n; k++) {
    const RotaParada *p = &r->p[k];
    if ((p->extra && !rotas_extras() && !r->propria) || (p->estado == RP_FUTURO && rotas_esconde_futuro())) continue;
    if (p == q) { n++; if (!o) break; } else if (o ? p->rel < q->rel || (p->rel == q->rel && p < q) : 1) n++;
  }
  return n;
}
static int totalDe(const Rota *r) { return r->contam > 0 ? r->contam : r->n; }
static void porque(int i, const RotaParada *q, char *d, size_t n) {
  const Rota *r = rota(i);
  const RotaParada *a = NULL, *b = NULL;
  char na[140], nb[140];
  size_t k = 0;
  d[0] = 0;
  if (!r) return;
  for (int j = 0; j < r->n; j++) { const RotaParada *p = &r->p[j]; if (p == q) continue; if (p->extra && !rotas_extras() && !r->propria) continue; if (p < q) a = p; else if (!b) b = p; }
#define JUNTA(...) do { if (k + 1 < n) { int z_ = snprintf(d + k, n - k, __VA_ARGS__); if (z_ > 0) k = (size_t)z_ >= n - k ? n - 1 : k + (size_t)z_; } } while (0)
  if (!strcmp(r->id, "doomsday") && b) JUNTA("%s ", i18n("Está na lista da própria Marvel para antes do filme."));
  if (q->gente[0]) { JUNTA(i18n("Aqui aparecem: %s."), q->gente); JUNTA(" "); }
  if (a && b) JUNTA(i18n("Na ordem da história, vem depois de %s e antes de %s."), nomeParada(a, na, sizeof na), nomeParada(b, nb, sizeof nb));
  else if (b) JUNTA(i18n("A história começa aqui. Depois vem %s."), nomeParada(b, nb, sizeof nb));
  else if (a) JUNTA(i18n("O último do caminho, depois de %s."), nomeParada(a, na, sizeof na));
#undef JUNTA
}

// --- the row on Home ------------------------------------------------------------------
static ColFolder casaP[ROTA_MAX]; static ColSource casaF[ROTA_MAX]; static unsigned casaHash; static int casaOk;
static unsigned mistura(unsigned h, const char *s) { while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static void casaPassar(void) {
  int ix[ROTA_MAX], n = perfil_infantil_ativo() ? 0 : rotas_na_home(ix, ROTA_MAX);
  unsigned h = 2166136261u;
  char nome[160];
  memset(casaP, 0, sizeof casaP); memset(casaF, 0, sizeof casaF);
  for (int k = 0; k < n; k++) {
    const Rota *r = rota(ix[k]);
    const RotaParada *p = cara(r);
    ColFolder *v = &casaP[k];
    snprintf(v->group, sizeof v->group, "%s", i18n("Roteiros"));
    snprintf(v->groupId, sizeof v->groupId, "%s", ROTASUI_GRUPO);
    snprintf(v->id, sizeof v->id, "roadmap_%s", r->id);
    snprintf(v->title, sizeof v->title, "%s", nomeRota(r, nome, sizeof nome));
    if (p) fundoDe(p->id, v->cover, sizeof v->cover);
    snprintf(v->hero, sizeof v->hero, "%s", v->cover);
    v->hideTitle = 1; v->forma = COL_FORMA_PAISAGEM;
    v->sources = &casaF[k]; v->nSources = 1;
    snprintf(casaF[k].prov, sizeof casaF[k].prov, "roadmap"); snprintf(casaF[k].catId, sizeof casaF[k].catId, "%s", r->id); snprintf(casaF[k].title, sizeof casaF[k].title, "%s", v->title); snprintf(casaF[k].midia, sizeof casaF[k].midia, "MOVIE");
    h = mistura(mistura(mistura(h, v->id), v->title), v->cover); h = mistura(h, v->group);
  }
  if (casaOk && h == casaHash) return;
  casaOk = 1; casaHash = h;
  col_extra_definir_grupo(ROTASUI_GRUPO, casaP, n);
}
int rotasui_pasta(const ColFolder *f) { return f && (!strcmp(f->groupId, ROTASUI_GRUPO) || (casavivo_pasta && casavivo_pasta(f))); }   // my live channels draw and open the same way
static int daPasta(const ColFolder *f) { return rotasui_pasta(f) && !strncmp(f->id, "roadmap_", 8) ? rota_achar(f->id + 8) : -1; }

// --- network: one job at a time, in a thread of its own --------------------------------
enum { J_NADA = 0, J_SINOPSE, J_TITULOS, J_SAGAS, J_PARTES, J_CODIGO };
typedef struct { char id[48], nome[128], sub[96]; char tipo; int rel, min; long num; } Achado;
#define ACHADOS ROTA_PARADAS
static struct { int que, seq; char arg[700], chave[80], lang[16]; int n; Achado a[ACHADOS]; char texto[700]; } job, pronto;
static SDL_mutex *trava; static int fioVivo, temJob, temPronto, seq, espera;
static void anoDe(const char *b, const char *f, const char *k, Achado *x) { char q[24] = ""; js_texto(b, f, k, q, sizeof q); if (strlen(q) >= 4 && isdigit((unsigned char)q[0])) { int a = atoi(q), m = strlen(q) >= 7 ? atoi(q + 5) : 1, d = strlen(q) >= 10 ? atoi(q + 8) : 1; x->rel = a * 10000 + m * 100 + d; } }
static void codUrl(char *d, size_t n, const char *s) { static const char H[] = "0123456789ABCDEF"; size_t k = 0; for (; *s && k + 4 < n; s++) { unsigned char c = (unsigned char)*s; if (isalnum(c)) d[k++] = (char)c; else { d[k++] = '%'; d[k++] = H[c >> 4]; d[k++] = H[c & 15]; } } d[k] = 0; }
#define TM "https://api.themoviedb.org/3"
static int porRel(const void *a, const void *b) { int x = ((const Achado *)a)->rel, y = ((const Achado *)b)->rel; if (!x) x = 99999999; if (!y) y = 99999999; return x < y ? -1 : x > y; }
static int trocou(void) { int v; SDL_LockMutex(trava); v = temJob || !espera; SDL_UnlockMutex(trava); return v; }   // the person left, or asked for something else
static void fazer(int que, const char *arg, const char *ch, const char *lang) {   // fills `job` (this thread's own)
  char url[900], q[600], *t;
  codUrl(q, sizeof q, arg);
  if (que == J_SINOPSE) {      // arg = "m|tt..."
    if (ch[0]) {
      snprintf(url, sizeof url, TM "/find/%s?api_key=%s&external_source=imdb_id&language=%s", arg + 2, ch, lang);
      if ((t = rede_baixar(url, 12))) { const char *b = js_array(t, NULL, arg[0] == 's' ? "tv_results" : "movie_results"); if (b) js_texto(b, js_fim(b), "overview", job.texto, sizeof job.texto); free(t); }
    }
    if (!job.texto[0]) {
      snprintf(url, sizeof url, "https://v3-cinemeta.strem.io/meta/%s/%s.json", arg[0] == 's' ? "series" : "movie", arg + 2);
      if ((t = rede_baixar(url, 12))) { js_texto(t, NULL, "description", job.texto, sizeof job.texto); free(t); }
    }
  } else if (que == J_TITULOS) {
    for (int v = 0; v < 2; v++) {
      snprintf(url, sizeof url, "https://v3-cinemeta.strem.io/catalog/%s/top/search=%s.json", v ? "series" : "movie", q);
      if (!(t = rede_baixar(url, 12))) continue;
      { int n = 0;
        for (const char *b = js_array(t, NULL, "metas"); b && n < 12 && job.n < ACHADOS; b = js_prox(js_fim(b)), n++) {
          Achado *x = &job.a[job.n];
          const char *f = js_fim(b);
          memset(x, 0, sizeof *x);
          js_texto(b, f, "id", x->id, sizeof x->id); js_texto(b, f, "name", x->nome, sizeof x->nome); anoDe(b, f, "releaseInfo", x);
          x->tipo = v ? 's' : 'm';
          if (x->id[0] && x->nome[0]) job.n++;
        } }
      free(t);
    }
  } else if (que == J_SAGAS && ch[0]) {
    snprintf(url, sizeof url, TM "/search/collection?api_key=%s&language=%s&query=%s", ch, lang, q);
    if ((t = rede_baixar(url, 12))) {
      for (const char *b = js_array(t, NULL, "results"); b && job.n < 20; b = js_prox(js_fim(b))) {
        Achado *x = &job.a[job.n];
        const char *f = js_fim(b);
        memset(x, 0, sizeof *x);
        x->num = (long)js_num(b, f, "id", 0); js_texto(b, f, "name", x->nome, sizeof x->nome);
        if (x->num > 0 && x->nome[0]) job.n++;
      }
      free(t);
    }
  } else if (que == J_PARTES && ch[0]) {
    long ids[ACHADOS]; int n = 0;
    snprintf(url, sizeof url, TM "/collection/%s?api_key=%s", arg, ch);
    if ((t = rede_baixar(url, 12))) { for (const char *b = js_array(t, NULL, "parts"); b && n < ACHADOS; b = js_prox(js_fim(b))) { long i = (long)js_num(b, js_fim(b), "id", 0); if (i > 0) ids[n++] = i; } free(t); }
    for (int i = 0; i < n; i++) {
      Achado *x = &job.a[job.n];
      snprintf(url, sizeof url, TM "/movie/%ld?api_key=%s", ids[i], ch);
      if (!(t = rede_baixar(url, 12))) continue;
      memset(x, 0, sizeof *x);
      js_texto_raiz(t, "imdb_id", x->id, sizeof x->id); js_texto_raiz(t, "title", x->nome, sizeof x->nome); anoDe(t, NULL, "release_date", x);
      x->min = js_int(t, NULL, "runtime", 0); x->tipo = 'm';
      free(t);
      if (!strncmp(x->id, "tt", 2) && x->nome[0]) job.n++;
    }
    qsort(job.a, (size_t)job.n, sizeof *job.a, porRel);
  } else if (que == J_CODIGO) {   // arg = "<code> <one 0 or 1 a stop: 1 = a ready map knows its name>"
    RotaItem it[ROTA_PARADAS];
    char cod[ROTA_CODIGO + 4], nome[64];
    const char *sabe = strchr(arg, ' ');
    int n;
    if (!sabe || (size_t)(sabe - arg) >= sizeof cod) return;
    memcpy(cod, arg, (size_t)(sabe - arg)); cod[sabe - arg] = 0; sabe++;
    n = rota_codigo_ler(cod, nome, it, ROTA_PARADAS, NULL);
    for (int i = 0; i < n && sabe[i]; i++) {
      Achado *x = &job.a[job.n++];
      int s = it[i].tipo == 's';
      memset(x, 0, sizeof *x);
      snprintf(x->id, sizeof x->id, "%s", it[i].id); x->tipo = it[i].tipo; x->num = it[i].temp;
      if (sabe[i] == '1' || trocou()) continue;
      if (ch[0]) {
        snprintf(url, sizeof url, TM "/find/%s?api_key=%s&external_source=imdb_id&language=%s", x->id, ch, lang);
        if ((t = rede_baixar(url, 12))) { const char *b = js_array(t, NULL, s ? "tv_results" : "movie_results"); if (b) { js_texto(b, js_fim(b), s ? "name" : "title", x->nome, sizeof x->nome); anoDe(b, js_fim(b), s ? "first_air_date" : "release_date", x); } free(t); }
      }
      if (x->nome[0] || trocou()) continue;
      snprintf(url, sizeof url, "https://v3-cinemeta.strem.io/meta/%s/%s.json", s ? "series" : "movie", x->id);
      if ((t = rede_baixar(url, 12))) { const char *b = strstr(t, "\"meta\":{"); if (b) { js_texto_raiz(b + 7, "name", x->nome, sizeof x->nome); anoDe(b, NULL, "releaseInfo", x); x->min = js_int(b, NULL, "runtime", 0); } free(t); }
    }
  }
}
static int fio(void *arg) {
  (void)arg;
  for (;;) {
    char a[700], c[80], l[16];
    int q, s;
    SDL_LockMutex(trava);
    if (!temJob) { fioVivo = 0; SDL_UnlockMutex(trava); return 0; }
    temJob = 0; q = job.que; s = job.seq; memcpy(a, job.arg, sizeof a); memcpy(c, job.chave, sizeof c); memcpy(l, job.lang, sizeof l);
    SDL_UnlockMutex(trava);
    job.n = 0; job.texto[0] = 0;
    fazer(q, a, c, l);
    SDL_LockMutex(trava);
    if (!temJob || job.seq == s) { pronto = job; pronto.que = q; pronto.seq = s; temPronto = 1; }
    SDL_UnlockMutex(trava);
  }
}
static void pedir(int que, const char *arg) {
  SDL_Thread *t;
  const char *c = desc_chave_tmdb();
  if (!trava && !(trava = SDL_CreateMutex())) return;
  SDL_LockMutex(trava);
  job.que = que; job.seq = ++seq; temJob = 1; temPronto = 0; espera = que;
  snprintf(job.arg, sizeof job.arg, "%s", arg); snprintf(job.chave, sizeof job.chave, "%s", c ? c : ""); snprintf(job.lang, sizeof job.lang, "%s", desc_tmdb_idioma());
  if (!fioVivo) { fioVivo = 1; t = SDL_CreateThread(fio, "nv-rotas", NULL); if (t) SDL_DetachThread(t); else { fioVivo = 0; espera = 0; } }
  SDL_UnlockMutex(trava);
}

// --- making one's own -------------------------------------------------------------------
enum { L_NADA = 0, L_TITULOS, L_SAGAS, L_FONTE, L_PRONTAS, L_CODIGO };
enum { T_NADA = 0, T_TITULO, T_SAGA, T_NOME, T_NOVA, T_CODIGO };
static int lista, digita, fonteL, lendoItens, deuErro;
static Achado achados[ACHADOS]; static int nAch;
static char sinTxt[700], sinId[52], aviso[160]; static Uint32 avisoEm;
#define ALFA "abcdefghijklmnopqrstuvwxyz0123456789 '&-.,:!?"
static void digitar(int que, const char *titulo, const char *dica, const char *ini) { digita = que; teclado_abrir_com(titulo, dica, 60, ALFA, ini); teclado_aceitar_utf8(1); }
static void irPara(int f, int alvo) { fase = f; foco = alvo; rol = 0.0f; okEm = 0; focarFoco = 1; }
static void avisar(const char *s) { snprintf(aviso, sizeof aviso, "%s", s); avisoEm = SDL_GetTicks(); if (!avisoEm) avisoEm = 1; }
void rotasui_avisar(const char *s) { avisar(s); }
static void juntarN(int n) { char q[160]; if (!n) { avisar(i18n("Nada novo para juntar.")); return; } snprintf(q, sizeof q, i18n("%d adicionados"), n); avisar(q); recalcular(sel); }
// A friend's map: what is in the code, then the names of its titles.
static char codNome[64]; static int codCapa = -1, nCod;
void rotasui_receber(const char *cod) {
  RotaItem it[ROTA_PARADAS];
  char arg[700], limpoC[ROTA_CODIGO + 4];
  const char *s;
  size_t k = 0;
  if (perfil_infantil_ativo()) return;
  if (!fase) irPara(F_ESCOLHA, I_CODIGO);
  nCod = rota_codigo_ler(cod, codNome, it, ROTA_PARADAS, &codCapa);
  if (!nCod) { avisar(i18n("Este código não é de um roteiro.")); return; }
  { int q = 0; for (int i = 0; i < rotas_n(); i++) q += rota(i)->propria; if (q >= ROTA_PROPRIAS) { avisar(i18n("Já são 12 roteiros seus. Apague um para fazer outro.")); return; } }
  if ((s = strstr(cod, "/map/"))) cod = s + 5;
  while (*cod == ' ') cod++;
  while (cod[k] && cod[k] > ' ' && k + 1 < sizeof limpoC) { limpoC[k] = cod[k]; k++; }
  limpoC[k] = 0;
  k = (size_t)snprintf(arg, sizeof arg, "%s ", limpoC);
  for (int i = 0; i < nCod; i++) arg[k++] = rota_nome_pronto(it[i].id) ? '1' : '0';
  arg[k] = 0;
  lista = L_CODIGO; nAch = 0;
  pedir(J_CODIGO, arg);
  irPara(F_LISTA, I_VOLTAR);
}
static void codigoPronto(void) {
  int i, n = 0;
  for (int k = 0; k < nAch; k++) if (!achados[k].nome[0]) { const char *s = rota_nome_pronto(achados[k].id); if (s) snprintf(achados[k].nome, sizeof achados[k].nome, "%s", s); }
  for (int k = 0; k < nAch; k++) n += achados[k].nome[0] != 0;
  if (!n) { avisar(i18n("Não deu para buscar os títulos agora. Tente de novo.")); irPara(F_ESCOLHA, I_CODIGO); return; }
  i = rota_nova(codNome);
  if (i < 0) { irPara(F_ESCOLHA, I_CASA); return; }
  for (int k = 0; k < nAch; k++) rota_por_temp(i, achados[k].id, achados[k].tipo, (int)achados[k].num, achados[k].nome, achados[k].rel, achados[k].min);
  if (codCapa >= 0 && codCapa < nAch) rota_definir_capa(i, achados[codCapa].id);
  recalcular(i);
  sel = i; veioEscolha = 1; rolH = -1.0f;
  irPara(F_MAPA, rota(i)->atual >= 0 ? I_CONT : I_MAIS);
  if (n < nCod) { char q[160]; snprintf(q, sizeof q, i18n("%d adicionados"), n); avisar(q); } else avisar(i18n("Roteiro guardado. Agora ele é seu."));
}
static void receber(void) {
  int q = 0;
  if (!trava) return;
  SDL_LockMutex(trava);
  if (temPronto) {
    temPronto = 0;
    if (pronto.seq == seq) {
      q = pronto.que; espera = 0;
      if (q == J_SINOPSE) { snprintf(sinTxt, sizeof sinTxt, "%s", pronto.texto); snprintf(sinId, sizeof sinId, "%s", pronto.arg); }
      else { nAch = pronto.n; memcpy(achados, pronto.a, sizeof achados); }
    }
  }
  SDL_UnlockMutex(trava);
  if (q == J_PARTES) {
    int n = 0;
    for (int i = 0; i < nAch; i++) n += rota_por(sel, achados[i].id, 'm', achados[i].nome, achados[i].rel, achados[i].min);
    juntarN(n);
    irPara(F_EDITA, I_POR);
  } else if (q == J_CODIGO) { if (fase == F_LISTA && lista == L_CODIGO) codigoPronto();
  } else if ((q == J_TITULOS || q == J_SAGAS) && fase == F_LISTA) { foco = nAch ? I_OPC : I_VOLTAR; focarFoco = 1; }
}
static void lerItensDaLista(void) {   // a Trakt / MDBList / Library list being copied
  int n = 0;
  CatItem *c;
  if (!lendoItens || lst_itens_carregando()) return;
  lendoItens = 0;
  if (!(c = malloc(sizeof *c))) return;
  for (int i = 0; i < lst_itens_n() && i < ROTA_PARADAS; i++) if (lst_item(i, c)) n += rota_por(sel, c->imdb, !strcmp(c->tipo, "series") ? 's' : 'm', c->titulo, nv_ano_meta(c->meta) * 10000, 0);
  free(c);
  juntarN(n);
  irPara(F_EDITA, I_POR);
}
static void teclou(void) {
  int que = digita;
  char s[700];
  if (!digita || teclado_aberto()) return;
  digita = T_NADA;
  if (teclado_resultado() != TECLADO_PRONTO) return;
  teclado_texto_aparado(s, sizeof s);
  if (!s[0]) return;
  if (que == T_NOME) { rota_renomear(sel, s); return; }
  if (que == T_CODIGO) { rotasui_receber(s); return; }
  if (que == T_NOVA) { int i = rota_nova(s); if (i < 0) { avisar(i18n("Já são 12 roteiros seus. Apague um para fazer outro.")); return; } sel = i; recalcular(i); irPara(F_EDITA, I_POR); return; }
  nAch = 0; lista = que == T_SAGA ? L_SAGAS : L_TITULOS;
  pedir(que == T_SAGA ? J_SAGAS : J_TITULOS, s);
  irPara(F_LISTA, I_VOLTAR);
}

void rotasui_passo(Uint32 agora) {
  static int vez;
  static unsigned a, b, c; static int d;
  static Uint32 quando; static unsigned feita;
  int p = perfis_ativo();
  if (p != perfil) { if (fase) rotasui_fechar(); perfil = p; ler(); casaOk = 0; lidoEm = agora; }
  receber(); teclou(); lerItensDaLista();
  { int na = 0; for (int i = 0; i < rotas_n(); i++) na += rota(i)->na && rota(i)->n; ajustes_rotas_estado(rotas_home() ? na : -1); }
  guardar();
  if (fase == F_PARADA || fase == F_MAPA) { if (agora - quando > 1500u) { quando = agora; recalcular(sel); } }
  else if (a != prog_revisao() || b != vistoep_revisao() || c != cat_revisao_conteudo() || d != contalib_n_vistos() || agora - lidoEm > 30000u) {
    a = prog_revisao(); b = vistoep_revisao(); c = cat_revisao_conteudo(); d = contalib_n_vistos(); lidoEm = agora; vez = rotas_n();
  }
  // One map a frame: a long history never costs a whole frame.
  if (vez > 0 && fase != F_PARADA) { if (--vez < rotas_n()) recalcular(vez); if (!vez) feita = 0; }
  if ((feita != rotas_revisao() || !casaOk) && !vez) { feita = rotas_revisao(); casaPassar(); }
}
int rotasui_aberto(void) { return fase != F_FECHADO && fase != F_FIM; }
void rotasui_fechar(void) { fase = F_FECHADO; okEm = 0; pega = -1; digita = T_NADA; lendoItens = 0; }
static void pedirCodigo(void) {
  char *c = SDL_HasClipboardText() ? SDL_GetClipboardText() : NULL;
  digita = T_CODIGO;
  teclado_abrir_com(i18n("Tenho um código"), i18n("Cole aqui o link do roteiro do seu amigo."), ROTA_CODIGO + 30, TECLADO_ALFA_URL, c && strstr(c, "nuvio-legacy://map/") == c && strlen(c) < ROTA_CODIGO + 30 ? c : NULL);
  SDL_free(c);
}
int rotasui_pediu(RotaPedido *p) { if (!pediu) return 0; pediu = 0; *p = ped; return 1; }
static void tocar(const RotaParada *p, int detalhes) {
  if (!p) return;
  snprintf(ped.id, sizeof ped.id, "%s", p->id); snprintf(ped.tipo, sizeof ped.tipo, "%s", p->tipo == 's' ? "series" : "movie");
  ped.t = p->t; ped.e = p->e; ped.detalhes = detalhes; pediu = 1;
  if (p->tipo == 's' && !ped.t && p->temp) { ped.t = p->temp; ped.e = 1; }
}
static void irAtual(void) { const Rota *r = rota(sel); foco = I_CONT; rolH = -1.0f; (void)r; }
void rotasui_abrir(const char *id) {
  int i = rota_achar(id);
  if (i < 0) return;
  sel = i; veioEscolha = fase == F_ESCOLHA; recalcular(i);
  irPara(F_MAPA, I_CONT); irAtual();
}
void rotasui_abrir_escolha(void) { for (int i = 0; i < rotas_n(); i++) recalcular(i); veioEscolha = 0; irPara(F_ESCOLHA, I_ROTA); }
static void marcar(int i, const RotaParada *p, int v) {
  char tipo[8];
  int temLista = 0;
  snprintf(tipo, sizeof tipo, "%s", p->tipo == 's' ? "series" : "movie");
  for (int t = 1; t <= ROTA_TEMPS; t++) temLista += p->ep[t] > 0;
  if (p->tipo == 's' && temLista) {
    VistoPar *l = malloc(sizeof *l * (ROTA_TEMPS * 64)), *env = malloc(sizeof *env * (ROTA_TEMPS * 64));
    int n = 0, k, ja = 0;
    if (l && env) {
      for (int t = 1; t <= ROTA_TEMPS; t++) if (!p->temp || p->temp == t) for (int e = 1; e <= p->ep[t]; e++) l[n++] = (VistoPar){ (short)t, (short)e };
      k = vistoep_aplicar(p->id, l, n, v, env, &ja);
      if (k > 0) visto_episodios(p->id, tipo, env, k, v, visto_destinos());
      if (!v && cat_historico_estado_id(p->id, tipo) == 1) cat_historico_definir_id(p->id, tipo, 0);
    }
    free(l); free(env);
  } else {
    visto_titulo(p->id, tipo, NULL, 0, v, visto_destinos());
    cat_historico_definir_id(p->id, tipo, v);
  }
  recalcular(i);
}
#include "rotasui_tela.inc"
