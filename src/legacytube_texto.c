// Ver legacytube.h: a parte pura (JSON da extracao e do SponsorBlock).
#include "legacytube.h"
#include "js.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int legacytube_ler_itens(const char *json, LtItem *out, int max, char *erro, size_t nErro) {
  const char *p;
  char e[200] = "";
  int n = 0;
  if (erro && nErro) erro[0] = 0;
  if (!json) { if (erro && nErro) snprintf(erro, nErro, "sem resposta"); return -1; }
  if (js_texto_raiz(json, "erro", e, sizeof e) && e[0]) {
    if (erro && nErro) snprintf(erro, nErro, "%s", e);
    return -1;
  }
  for (p = js_array(json, NULL, "itens"); p && n < max; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p);
    LtItem *it = &out[n];
    if (!f || *p != '{') break;
    memset(it, 0, sizeof *it);
    js_texto_raiz_em(p, f, "id", it->id, sizeof it->id);
    js_texto_raiz_em(p, f, "titulo", it->titulo, sizeof it->titulo);
    js_texto_raiz_em(p, f, "canal", it->canal, sizeof it->canal);
    js_texto_raiz_em(p, f, "capa", it->capa, sizeof it->capa);
    js_texto_raiz_em(p, f, "canalUrl", it->canalUrl, sizeof it->canalUrl);
    js_texto_raiz_em(p, f, "avatar", it->avatar, sizeof it->avatar);
    it->duracao = (long)js_num(p, f, "duracao", 0);
    it->vivo = js_num(p, f, "vivo", 0) > 0;           // 0/1 (o Kotlin nao manda booleano)
    it->quando = (long long)js_num(p, f, "quando", 0);
    it->views = (long long)js_num(p, f, "views", 0);
    it->curto = js_num(p, f, "short", 0) > 0;
    if (it->id[0] && it->titulo[0]) n++;
  }
  return n;
}

int legacytube_ler_trechos(const char *json, LtTrecho *out, int max) {
  const char *p;
  int n = 0;
  if (!json) return 0;
  for (p = js_raiz_array(json); p && n < max; p = js_prox(js_fim(p))) {
    const char *f = js_fim(p), *seg;
    char acao[24] = "skip";
    int poi;
    LtTrecho t;
    if (!f || *p != '{') break;
    memset(&t, 0, sizeof t);
    js_texto_raiz_em(p, f, "category", t.categoria, sizeof t.categoria);
    js_texto_raiz_em(p, f, "actionType", acao, sizeof acao);
    poi = !strcmp(acao, "poi");
    if (strcmp(acao, "skip") && !poi) continue;
    seg = js_valor_raiz_em(p, f, "segment");   // [inicio, fim] (js_array so le objetos e textos)
    if (!seg || seg >= f || *seg != '[') continue;
    t.ini = strtod(seg + 1, NULL);
    { const char *v = strchr(seg, ',');
      if (!v || v >= f) continue;
      t.fim = strtod(v + 1, NULL); }
    if (poi) t.fim = t.ini;                     // o Destaque e um ponto
    else if (t.fim - t.ini < 1.0) continue;     // trecho de menos de 1 s nao vale o salto
    out[n++] = t;
  }
  return n;
}

int legacytube_trecho_indice(const LtTrecho *t, int n, double pos, unsigned pulado) {
  for (int i = 0; i < n && i < 32; i++) {
    if (pulado & (1u << i)) continue;
    if (t[i].fim - t[i].ini < 1.0) continue;   // o Destaque nao se pula
    if (pos >= t[i].ini && pos < t[i].fim - 0.4) return i;
  }
  return -1;
}

double legacytube_trecho_em(const LtTrecho *t, int n, double pos, unsigned *pulado, int *qual) {
  for (int i = 0; i < n && i < 32; i++) {
    if (pulado && (*pulado & (1u << i))) continue;
    if (pos >= t[i].ini && pos < t[i].fim - 0.4) {
      if (pulado) *pulado |= 1u << i;
      if (qual) *qual = i;
      return t[i].fim;
    }
  }
  return -1.0;
}

int legacytube_trechos_fracoes(const LtTrecho *t, int n, double dur, float *ini, float *fim, int max) {
  int k = 0;
  if (!t || dur <= 0.0) return 0;
  for (int i = 0; i < n && k < max; i++) {
    double a = t[i].ini / dur, b = t[i].fim / dur;
    if (a < 0.0) a = 0.0;
    if (b > 1.0) b = 1.0;
    if (b - a <= 0.0005) continue;
    ini[k] = (float)a; fim[k] = (float)b; k++;
  }
  return k;
}

// O link recusado (2004: o YouTube responde 403) e' renovado na hora, sem esperar as reaberturas
// do player: reabrir o mesmo link da o mesmo 403. Formato que a TV nao toca (3000 a 6999) nao
// melhora com outro link.
int legacytube_regra_parou(int cod, int falhou, unsigned semAbrirMs, int vez, unsigned desdeVezMs, int vivo) {
  if (cod != 2004 && !falhou && semAbrirMs < LT_NAO_ABRE_MS) return LT_SEGUE;
  if (vivo || (cod >= 3000 && cod < 7000)) return falhou || semAbrirMs >= LT_NAO_ABRE_MS ? LT_DESISTE : LT_SEGUE;
  if (vez > 0 && desdeVezMs < 5000u) return LT_SEGUE;   // a fonte nova ainda esta entrando
  return vez < LT_RENOVA_MAX ? LT_RENOVA : LT_DESISTE;
}
int legacytube_regra_fim(double pos, double dur) {
  return dur > 30.0 && pos > 0.0 && (pos >= dur - 20.0 || pos >= dur * 0.95);
}
