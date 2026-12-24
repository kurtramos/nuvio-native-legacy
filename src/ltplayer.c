// Ver ltplayer.h.
#include "ltplayer.h"
#include "js.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const int LTP_VEL[LTP_VEL_N] = { 25, 50, 75, 100, 125, 150, 175, 200 };

void ltp_zerar(LtpInfo *o) {
  memset(o, 0, sizeof *o);
  o->likes = o->views = o->inscritos = -1;
}

// Numero de uma chave da RAIZ (as escadas e listas tem chaves com nomes que
// se repetem dentro dos objetos).
static double numRaiz(const char *json, const char *chave, double padrao) {
  const char *v = js_valor_raiz_em(json, NULL, chave);
  char *fim = NULL;
  double d;
  if (!v) return padrao;
  d = strtod(v, &fim);
  return fim && fim != v ? d : padrao;
}
static double numEm(const char *p, const char *f, const char *chave, double padrao) {
  const char *v = js_valor_raiz_em(p, f, chave);
  char *fim = NULL;
  double d;
  if (!v || v >= f) return padrao;
  d = strtod(v, &fim);
  return fim && fim != v ? d : padrao;
}

static const char *fimCadeia(const char *p) {
  const char *q = p + 1;
  while (*q && *q != '"') q += (*q == '\\' && q[1]) ? 2 : 1;
  return *q ? q + 1 : q;
}

int ltp_ler_info(const char *json, LtpInfo *o) {
  const char *p;
  ltp_zerar(o);
  if (!json) return 0;
  o->atualItag = (int)numRaiz(json, "atualItag", 0);
  o->autoItag = (int)numRaiz(json, "autoItag", 0);
  o->likes = (long long)numRaiz(json, "likes", -1);
  o->views = (long long)numRaiz(json, "views", -1);
  o->inscritos = (long long)numRaiz(json, "inscritos", -1);
  o->fraco = numRaiz(json, "fraco", 0) > 0;
  o->tela = (int)numRaiz(json, "tela", 0);
  js_texto_raiz(json, "audioAtual", o->audioAtual, sizeof o->audioAtual);
  { char *d = malloc(sizeof o->descricao * 2);   // js_texto_linhas falha sem caber: corta antes
    if (d) {
      if (js_texto_linhas(json, NULL, "descricao", d, sizeof o->descricao * 2))
        snprintf(o->descricao, sizeof o->descricao, "%s", d);
      free(d);
    } }
  for (p = js_array(json, NULL, "qualidades"); p && o->nq < LTP_QUAL_MAX; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    LtpQual *q = &o->q[o->nq];
    if (!f || *p != '{') break;
    memset(q, 0, sizeof *q);
    q->itag = (int)numEm(p, f, "itag", 0);
    q->altura = (int)numEm(p, f, "h", 0);
    q->fps = (int)numEm(p, f, "fps", 0);
    q->hdr = numEm(p, f, "hdr", 0) > 0;
    q->kbps = (int)numEm(p, f, "kbps", 0);
    js_texto_raiz_em(p, f, "codec", q->codec, sizeof q->codec);
    if (q->itag > 0 && q->altura > 0) o->nq++;
  }
  for (p = js_array(json, NULL, "audios"); p && o->na < LTP_AUDIO_MAX; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    LtpAudio *a = &o->a[o->na];
    if (!f || *p != '{') break;
    memset(a, 0, sizeof *a);
    js_texto_raiz_em(p, f, "id", a->id, sizeof a->id);
    js_texto_raiz_em(p, f, "nome", a->nome, sizeof a->nome);
    js_texto_raiz_em(p, f, "tipo", a->tipo, sizeof a->tipo);
    js_texto_raiz_em(p, f, "codec", a->codec, sizeof a->codec);
    a->kbps = (int)numEm(p, f, "kbps", 0);
    if (a->id[0]) o->na++;
  }
  for (p = js_array(json, NULL, "capitulos"); p && o->nc < LTP_CAP_MAX; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    LtpCap *c = &o->c[o->nc];
    if (!f || *p != '{') break;
    memset(c, 0, sizeof *c);
    c->t = numEm(p, f, "t", -1);
    js_texto_raiz_em(p, f, "nome", c->nome, sizeof c->nome);
    if (c->t >= 0 && (o->nc == 0 || c->t > o->c[o->nc - 1].t)) o->nc++;
  }
  if (o->nc < 2) o->nc = 0;   // um capitulo so nao tem para onde pular
  o->sbW = (int)numRaiz(json, "sbW", 0);
  o->sbH = (int)numRaiz(json, "sbH", 0);
  o->sbN = (int)numRaiz(json, "sbN", 0);
  o->sbMs = (int)numRaiz(json, "sbMs", 0);
  o->sbX = (int)numRaiz(json, "sbX", 0);
  o->sbY = (int)numRaiz(json, "sbY", 0);
  // As folhas sao TEXTOS do array: js_fim nao anda em texto, o fim da cadeia
  // e a proxima aspa sem escape (fimCadeia).
  for (p = js_array(json, NULL, "sbUrls"); p && *p == '"' && o->nSb < LTP_SB_MAX; p = js_prox(fimCadeia(p))) {
    if (js_cadeia(p, o->sb[o->nSb], LTP_SB_URL) && o->sb[o->nSb][0]) o->nSb++;
  }
  if (o->sbW <= 0 || o->sbH <= 0 || o->sbMs <= 0 || o->sbX <= 0 || o->sbY <= 0 || o->sbN <= 0) o->nSb = 0;
  return o->nq > 0 || o->na > 0;
}

int ltp_ler_comentarios(const char *json, LtpComent *o, int max, long long *total, int *mais, int *desligados) {
  const char *p;
  char e[160] = "";
  int n = 0;
  if (total) *total = -1;
  if (mais) *mais = 0;
  if (desligados) *desligados = 0;
  if (!json) return -1;
  if (js_texto_raiz(json, "erro", e, sizeof e) && e[0]) return -1;
  if (total) *total = (long long)numRaiz(json, "total", -1);
  if (mais) *mais = numRaiz(json, "mais", 0) > 0;
  if (desligados) *desligados = numRaiz(json, "desligados", 0) > 0;
  for (p = js_array(json, NULL, "itens"); p && n < max; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    LtpComent *c = &o[n];
    if (!f || *p != '{') break;
    memset(c, 0, sizeof *c);
    js_texto_raiz_em(p, f, "autor", c->autor, sizeof c->autor);
    js_texto_raiz_em(p, f, "texto", c->texto, sizeof c->texto);
    js_texto_raiz_em(p, f, "quando", c->quando, sizeof c->quando);
    c->likes = (long long)numEm(p, f, "likes", -1);
    c->respostas = (int)numEm(p, f, "respostas", -1);
    c->fixado = numEm(p, f, "fixado", 0) > 0;
    c->coracao = numEm(p, f, "coracao", 0) > 0;
    js_texto_raiz_em(p, f, "avatar", c->avatar, sizeof c->avatar);
    js_texto_raiz_em(p, f, "rid", c->rid, sizeof c->rid);
    if (c->texto[0]) n++;
  }
  return n;
}

int ltp_ler_votos(const char *json, long long *likes, long long *dislikes) {
  double l, d;
  if (!json) return 0;
  l = numRaiz(json, "likes", -1);
  d = numRaiz(json, "dislikes", -1);
  if (l < 0 || d < 0) return 0;
  if (likes) *likes = (long long)l;
  if (dislikes) *dislikes = (long long)d;
  return 1;
}

void ltp_numero_curto(long long n, char *dst, size_t len) {
  static const char suf[] = { 'K', 'M', 'B' };
  long long div = 1000;
  int k = 0;
  if (!len) return;
  if (n < 0) { dst[0] = 0; return; }
  if (n < 1000) { snprintf(dst, len, "%lld", n); return; }
  while (k < 2 && n >= div * 1000) { div *= 1000; k++; }
  if (n < div * 10) {
    // Uma casa decimal, truncada (1.299 -> 1.2K, como o YouTube); ".0" sai.
    long long dec = (n * 10) / div;
    if (dec % 10) snprintf(dst, len, "%lld.%lld%c", dec / 10, dec % 10, suf[k]);
    else snprintf(dst, len, "%lld%c", dec / 10, suf[k]);
  } else snprintf(dst, len, "%lld%c", n / div, suf[k]);
}

int ltp_capitulo_em(const LtpCap *c, int n, double pos) {
  int r = -1;
  for (int i = 0; i < n; i++) if (c[i].t <= pos + 0.25) r = i;
  return r;
}

int ltp_storyboard_quadro(const LtpInfo *i, double pos, int *folha, int *col, int *lin) {
  long long q;
  int porFolha;
  if (!i || i->nSb <= 0 || i->sbMs <= 0 || i->sbX <= 0 || i->sbY <= 0) return 0;
  if (pos < 0) pos = 0;
  q = (long long)(pos * 1000.0) / i->sbMs;
  if (i->sbN > 0 && q >= i->sbN) q = i->sbN - 1;
  porFolha = i->sbX * i->sbY;
  if (q / porFolha >= i->nSb) q = (long long)i->nSb * porFolha - 1;
  if (folha) *folha = (int)(q / porFolha);
  if (col) *col = (int)((q % porFolha) % i->sbX);
  if (lin) *lin = (int)((q % porFolha) / i->sbX);
  return 1;
}

void ltp_qual_rotulo(const LtpQual *q, char *dst, size_t n) {
  if (!n) return;
  snprintf(dst, n, "%dp%s%s", q->altura, q->fps > 30 ? (q->fps >= 60 ? "60" : "50") : "", q->hdr ? " HDR" : "");
}

int ltp_qual_atual(const LtpInfo *i) {
  for (int k = 0; i && k < i->nq; k++) if (i->q[k].itag == i->atualItag) return k;
  return -1;
}

int ltp_altura_do_ajuste(int idx) {
  static const int H[] = { 0, 2160, 1440, 1080, 720, 480, 360 };
  return idx >= 0 && idx < (int)(sizeof H / sizeof *H) ? H[idx] : 0;
}

int ltp_vel_indice(int cent) {
  int m = 3, d = 1 << 30;
  for (int i = 0; i < LTP_VEL_N; i++) {
    int x = LTP_VEL[i] > cent ? LTP_VEL[i] - cent : cent - LTP_VEL[i];
    if (x < d) { d = x; m = i; }
  }
  return m;
}

const char *ltp_audio_lingua(int idx, const char *iface) {
  static const char *const L[] = { "en", "es", "pt", "fr", "de", "it", "fil", "id" };
  if (idx <= 0) return NULL;
  if (idx == 1) return iface && iface[0] ? iface : NULL;
  idx -= 2;
  return idx < (int)(sizeof L / sizeof *L) ? L[idx] : NULL;
}

int ltp_fraco(int ajuste, int gpuFraca) {
  if (ajuste == 1) return 1;
  if (ajuste == 2) return 0;
  return gpuFraca ? 1 : 2;
}

void ltp_arg_resolver(char *dst, size_t n, const char *id, int altura, int legendas, int formato,
                      int fraco, int itag, const char *audio, const char *traduzir) {
  char a[64] = "", t[16] = "";
  // '|' separa os campos: nada que venha de fora pode trazer um.
  if (audio) for (size_t i = 0, k = 0; audio[i] && k + 1 < sizeof a; i++) if (audio[i] != '|') { a[k++] = audio[i]; a[k] = 0; }
  if (traduzir) for (size_t i = 0, k = 0; traduzir[i] && k + 1 < sizeof t; i++) if (traduzir[i] != '|') { t[k++] = traduzir[i]; t[k] = 0; }
  snprintf(dst, n, "%s|%d|%d|%d|%d|%d|%s|%s", id ? id : "", altura, legendas ? 1 : 0, formato, fraco, itag, a, t);
}
