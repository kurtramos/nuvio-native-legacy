// Ver ltfiltro.h.
#include "ltfiltro.h"
#include "js.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- SponsorBlock -----------------------------------------------------------
static const char *const SB_API[LTF_SB_N] = {
  "sponsor", "selfpromo", "interaction", "intro", "outro", "preview", "music_offtopic", "filler", "poi_highlight"
};
static const char *const SB_NOME[LTF_SB_N] = {
  "Patrocínio", "Autopromoção", "Lembretes de inscrição", "Abertura", "Encerramento", "Prévia",
  "Música fora do tema", "Enrolação", "Destaque"
};
static const char *const SB_PULADO[LTF_SB_N] = {
  "Patrocínio pulado", "Autopromoção pulada", "Pedido de inscrição pulado", "Abertura pulada",
  "Encerramento pulado", "Prévia pulada", "Trecho sem música pulado", "Enrolação pulada", "Trecho pulado"
};
// As cores do proprio SponsorBlock (as que a extensao usa na barra).
static const unsigned SB_COR[LTF_SB_N] = {
  0x00D400, 0xFFFF00, 0xCC00FF, 0x00FFFF, 0x0202ED, 0x008FD6, 0xFF9900, 0x7300FF, 0xFF1684
};

const char *ltf_sb_api(int i) { return i >= 0 && i < LTF_SB_N ? SB_API[i] : ""; }
const char *ltf_sb_nome(int i) { return i >= 0 && i < LTF_SB_N ? SB_NOME[i] : ""; }
const char *ltf_sb_pulado(int i) { return i >= 0 && i < LTF_SB_N ? SB_PULADO[i] : "Trecho pulado"; }
unsigned ltf_sb_cor(int i) { return i >= 0 && i < LTF_SB_N ? SB_COR[i] : 0x00D400; }
int ltf_sb_indice(const char *api) {
  if (!api) return -1;
  for (int i = 0; i < LTF_SB_N; i++) if (!strcmp(api, SB_API[i])) return i;
  return -1;
}
int ltf_sb_mascara(int gravado) { return (gravado ^ LTF_SB_PADRAO) & LTF_SB_TODAS; }
int ltf_sb_gravado(int mascara) { return (mascara ^ LTF_SB_PADRAO) & LTF_SB_TODAS; }

int ltf_sb_url(int mascara, const char *id, char *dst, size_t n) {
  char cats[400];
  size_t k = 0;
  int q = 0;
  if (n) dst[0] = 0;
  if (!id || !id[0] || !n) return 0;
  cats[0] = 0;
  for (int i = 0; i < LTF_SB_N; i++) {
    if (!(mascara & (1 << i))) continue;
    k += (size_t)snprintf(cats + k, sizeof cats - k, "%s%%22%s%%22", q ? "%2C" : "", SB_API[i]);
    if (k >= sizeof cats) return 0;
    q++;
  }
  if (!q) return 0;
  snprintf(dst, n, "https://sponsor.ajay.app/api/skipSegments?videoID=%s&categories=%%5B%s%%5D&actionTypes=%s", id, cats,
           (mascara & (1 << LTF_SB_HIGHLIGHT)) ? "%5B%22skip%22%2C%22poi%22%5D" : "%5B%22skip%22%5D");
  return 1;
}

// --- feed ---------------------------------------------------------------------
int ltf_eh_short(const LtItem *it) {
  if (!it) return 0;
  return it->curto || (!it->vivo && it->duracao > 0 && it->duracao <= 60);
}

int ltf_visto(double pos, double dur) {
  if (dur <= 0.0 || pos < 1.0) return 0;
  return pos >= dur * 0.9 || pos >= dur - 30.0;
}

void ltf_minusculas(const char *s, char *d, size_t n) {
  size_t k = 0;
  if (!n) return;
  for (; s && *s && k + 1 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (c >= 'A' && c <= 'Z') d[k++] = (char)(c + 32);
    else if (c == 0xC3 && k + 2 < n && (unsigned char)s[1] >= 0x80 && (unsigned char)s[1] <= 0x9E &&
             (unsigned char)s[1] != 0x97) {
      // A-grave..Thorn (sem o sinal de vezes): a minuscula fica 0x20 adiante.
      d[k++] = (char)c; d[k++] = (char)((unsigned char)s[1] + 0x20); s++;
    } else d[k++] = (char)c;
  }
  d[k] = 0;
}

int ltf_palavra_casa(const char *tituloMin, const char *palavra) {
  char w[LTB_PALAVRA_MAX * 2];
  if (!tituloMin || !palavra || !palavra[0]) return 0;
  ltf_minusculas(palavra, w, sizeof w);
  return w[0] && strstr(tituloMin, w) != NULL;
}

// As palavras em minusculas, uma vez por filtragem.
typedef struct { char w[LTB_PALAVRAS][LTB_PALAVRA_MAX * 2]; int n; } Palavras;
static void palavrasMin(const LtBib *b, Palavras *p) {
  p->n = 0;
  if (!b) return;
  for (int i = 0; i < b->nPalavras && p->n < LTB_PALAVRAS; i++) {
    ltf_minusculas(b->palavras[i], p->w[p->n], sizeof p->w[0]);
    if (p->w[p->n][0]) p->n++;
  }
}

static int passa(const LtfFiltro *f, const Palavras *pal, const LtItem *it) {
  if (!f || !it) return 1;
  if (f->semShorts && ltf_eh_short(it)) return 0;
  if (!f->bib) return 1;
  if (f->bib->nBloq && ltbib_bloq_tem(f->bib, it->canalUrl, it->canal)) return 0;
  if (f->semVistos && !it->vivo) {
    const LtbEntrada *h = ltbib_hist_achar(f->bib, it->id);
    if (h && ltf_visto(h->pos, h->dur > 0 ? h->dur : (double)h->it.duracao)) return 0;
  }
  if (pal && pal->n) {
    char t[sizeof it->titulo * 2];
    ltf_minusculas(it->titulo, t, sizeof t);
    for (int i = 0; i < pal->n; i++) if (strstr(t, pal->w[i])) return 0;
  }
  return 1;
}

int ltf_passa(const LtfFiltro *f, const LtItem *it) {
  Palavras *p = f && f->bib && f->bib->nPalavras ? malloc(sizeof *p) : NULL;
  int r;
  if (p) palavrasMin(f->bib, p);
  r = passa(f, p, it);
  free(p);
  return r;
}

int ltf_filtrar_par(const LtfFiltro *f, LtItem *v, float *par, int n) {
  Palavras *p;
  int k = 0;
  if (!f || !v || n <= 0) return n > 0 ? n : 0;
  if (!f->semShorts && !f->semVistos && (!f->bib || (!f->bib->nPalavras && !f->bib->nBloq))) return n;
  p = f->bib && f->bib->nPalavras ? malloc(sizeof *p) : NULL;
  if (p) palavrasMin(f->bib, p);
  for (int i = 0; i < n; i++) {
    if (!passa(f, p, &v[i])) continue;
    if (k != i) { v[k] = v[i]; if (par) par[k] = par[i]; }
    k++;
  }
  free(p);
  return k;
}

int ltf_filtrar(const LtfFiltro *f, LtItem *v, int n) { return ltf_filtrar_par(f, v, NULL, n); }

// --- abas -----------------------------------------------------------------------
static int ehAba(char c) {
  char m = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
  return m && strchr(LTF_ABAS_PADRAO, m) != NULL;
}
static char minus(char c) { return (char)(c >= 'A' && c <= 'Z' ? c + 32 : c); }

void ltf_abas_normalizar(const char *in, char *out, size_t n) {
  char r[LTF_ABAS_N + 1];
  int k = 0;
  if (!out || !n) return;
  for (const char *p = in ? in : ""; *p && k < LTF_ABAS_N; p++) {
    int dup = 0;
    if (!ehAba(*p)) continue;
    for (int j = 0; j < k; j++) if (minus(r[j]) == minus(*p)) dup = 1;
    if (!dup) r[k++] = *p;
  }
  for (const char *p = LTF_ABAS_PADRAO; *p && k < LTF_ABAS_N; p++) {
    int tem = 0;
    for (int j = 0; j < k; j++) if (minus(r[j]) == *p) tem = 1;
    if (!tem) r[k++] = *p;
  }
  r[k] = 0;
  for (int j = 0; j < k; j++) if (minus(r[j]) == 'i') r[j] = 'i';
  snprintf(out, n, "%s", r);
}

int ltf_abas_visiveis(const char *cfg, char *letras, int max) {
  char c[LTF_ABAS_N + 1];
  int k = 0;
  ltf_abas_normalizar(cfg, c, sizeof c);
  for (int i = 0; c[i] && k < max; i++) if (c[i] >= 'a' && c[i] <= 'z') letras[k++] = c[i];
  return k;
}

int ltf_abas_n_visiveis(const char *cfg) {
  char l[LTF_ABAS_N + 1];
  return ltf_abas_visiveis(cfg, l, LTF_ABAS_N);
}

void ltf_abas_mover(char *cfg, int de, int para) {
  int n = (int)strlen(cfg);
  char c;
  if (de < 0 || de >= n || para < 0 || para >= n || de == para) return;
  c = cfg[de];
  if (de < para) memmove(cfg + de, cfg + de + 1, (size_t)(para - de));
  else memmove(cfg + para + 1, cfg + para, (size_t)(de - para));
  cfg[para] = c;
}

int ltf_abas_alternar(char *cfg, int i) {
  int n = (int)strlen(cfg);
  if (i < 0 || i >= n || minus(cfg[i]) == 'i') return 0;
  cfg[i] = (char)(cfg[i] >= 'a' && cfg[i] <= 'z' ? cfg[i] - 32 : cfg[i] + 32);
  return 1;
}

const char *ltf_aba_nome(char letra) {
  switch (minus(letra)) {
    case 'i': return "Início";
    case 's': return "Inscrições";
    case 'v': return "Ao vivo";
    case 'm': return "Música";
    case 'g': return "Jogos";
    case 'n': return "Notícias";
    case 'e': return "Esportes";
    case 'h': return "Shorts";
    case 'b': return "Biblioteca";
    default: return "";
  }
}
const char *ltf_aba_icone(char letra) {
  switch (minus(letra)) {
    case 'i': return "aj_house";
    case 's': return "aj_list-video";
    case 'v': return "aj_radio";
    case 'm': return "aj_music";
    case 'g': return "aj_gamepad-2";
    case 'n': return "aj_newspaper";
    case 'e': return "aj_trophy";
    case 'h': return "aj_smartphone";
    case 'b': return "aj_library";
    default: return "aj_bookmark";
  }
}

// --- DeArrow ----------------------------------------------------------------------
static int jsVerdade(const char *p, const char *f, const char *chave) {
  const char *v = js_valor_raiz_em(p, f, chave);
  return v && v < f && !strncmp(v, "true", 4);
}
// A comunidade marca com '>' a palavra que nao deve ser reformatada: na tela
// a marca sai. Espacos repetidos viram um.
static void tituloLimpo(const char *s, char *d, size_t n) {
  size_t k = 0;
  int espaco = 1;
  if (!n) return;
  for (; s && *s && k + 1 < n; s++) {
    if (*s == '>' && espaco) continue;
    if (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') {
      if (espaco) continue;
      d[k++] = ' '; espaco = 1; continue;
    }
    d[k++] = *s; espaco = 0;
  }
  while (k && d[k - 1] == ' ') k--;
  d[k] = 0;
}

int ltf_dearrow_ler(const char *json, char *titulo, size_t n, double *tempo) {
  const char *p, *f;
  int r = 0;
  if (titulo && n) titulo[0] = 0;
  if (tempo) *tempo = -1.0;
  if (!json) return 0;
  // A primeira entrada e a que vale, se nao for o "original" e se a comunidade
  // nao a derrubou (votos >= 0 ou travada por um moderador).
  p = js_array(json, NULL, "titles");
  if (p && *p == '{' && (f = js_fim(p)) && titulo && n) {
    char t[400] = "";
    if (!jsVerdade(p, f, "original") && (jsVerdade(p, f, "locked") || js_num(p, f, "votes", 0) >= 0) &&
        js_texto_raiz_em(p, f, "title", t, sizeof t)) {
      tituloLimpo(t, titulo, n);
      if (titulo[0]) r |= 1;
    }
  }
  p = js_array(json, NULL, "thumbnails");
  if (p && *p == '{' && (f = js_fim(p)) && tempo) {
    if (!jsVerdade(p, f, "original") && (jsVerdade(p, f, "locked") || js_num(p, f, "votes", 0) >= 0)) {
      double t = js_num(p, f, "timestamp", -1.0);
      if (t >= 0.0) { *tempo = t; r |= 2; }
    }
  }
  return r;
}

void ltf_dearrow_capa_url(const char *id, double tempo, char *dst, size_t n) {
  if (!n) return;
  snprintf(dst, n, "https://dearrow-thumb.ajay.app/api/v1/getThumbnail?videoID=%s&time=%.3f", id ? id : "",
           tempo < 0.0 ? 0.0 : tempo);
}
