// A parte pura das outras versoes do Nuvio. Ver outraverrel.h.
#include "outraverrel.h"
#include "js.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Conferido em 24/12/2026: o certificado do original e o mesmo nas 1.7.0,
// 2.0.6 e 2.0.8; o do prebuild muda de uma versao para a outra.
static const OvFonte FONTES[OV_N] = {
  { "estavel", "space.nuvio.nativelegacy",
    "https://api.github.com/repos/iqui27/nuvio-native-legacy/releases?per_page=30",
    "https://github.com/iqui27/nuvio-native-legacy/releases/download/",
    "github.com/iqui27/nuvio-native-legacy/releases", "-android.apk",
    "c3c967d4fac138de15126da01ea3ae43b52e6aa23106e336c2acc607ae0f2add" },
  { "prebuild", "space.nuvio.nativelegacy.strictdebug",
    "https://api.github.com/repos/Namer03/NuvioLN-prebuilds/releases?per_page=30",
    "https://github.com/Namer03/NuvioLN-prebuilds/releases/download/",
    "github.com/Namer03/NuvioLN-prebuilds/releases", "-android-debug.apk", NULL },
};
const OvFonte *ov_fonte(int i) { return &FONTES[i >= 0 && i < OV_N ? i : 0]; }

#define OV_BYTES_MAX (1LL << 30)        // nenhum APK disto chega perto: tamanho absurdo e lista torta
static int digito(char c) { return c >= '0' && c <= '9'; }

int ov_mais_nova(const char *a, const char *b) {
  if (!a) a = "";
  if (!b) b = "";
  while (digito(*a) || digito(*b)) {
    long na = 0, nb = 0;
    while (digito(*a)) { if (na < 100000000L) na = na * 10 + (*a - '0'); a++; }
    while (digito(*b)) { if (nb < 100000000L) nb = nb * 10 + (*b - '0'); b++; }
    if (na != nb) return na > nb;
    // So o ponto seguido de numero continua a versao; "-test2" encerra.
    if (*a == '.' && digito(a[1])) a++; else a = "";
    if (*b == '.' && digito(b[1])) b++; else b = "";
  }
  return 0;
}

// "2.0.8": so numeros e pontos, um numero de cada lado de cada ponto, ao menos
// um ponto.
static int versaoLimpa(const char *v, size_t n) {
  size_t i, pontos = 0;
  if (!n || !digito(v[0]) || !digito(v[n - 1])) return 0;
  for (i = 0; i < n; i++) {
    if (v[i] == '.') { if (!digito(v[i + 1])) return 0; pontos++; }
    else if (!digito(v[i])) return 0;
  }
  return pontos > 0;
}

// Um sim/nao da raiz do objeto. Campo ausente ou estranho conta como "sim":
// draft e prerelease so liberam a release quando dizem false com todas as letras.
static int simOuSemResposta(const char *ini, const char *fim, const char *chave) {
  const char *v = js_valor_raiz_em(ini, fim, chave);
  return !v || strncmp(v, "false", 5) != 0;
}

static int hashLimpo(const char *s, char hash[65]) {
  int i;
  if (strncmp(s, "sha256:", 7)) return 0;
  s += 7;
  for (i = 0; i < 64; i++) {
    char c = s[i];
    if (c >= 'A' && c <= 'F') c = (char)(c - 'A' + 'a');
    if (!digito(c) && !(c >= 'a' && c <= 'f')) return 0;
    hash[i] = c;
  }
  hash[64] = 0;
  return s[64] == 0;
}

// Uma lista fechada do comeco ao fim? Resposta cortada ou mensagem de erro
// ({"message":"API rate limit exceeded"}) nao e lista.
static int listaInteira(const char *p) {
  int prof = 0, texto = 0;
  while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
  if (*p != '[') return 0;
  for (; *p; p++) {
    if (texto) { if (*p == '\\' && p[1]) p++; else if (*p == '"') texto = 0; continue; }
    if (*p == '"') texto = 1;
    else if (*p == '[' || *p == '{') prof++;
    else if (*p == ']' || *p == '}') {
      if (--prof == 0) {
        for (p++; *p == ' ' || *p == '\n' || *p == '\r' || *p == '\t'; p++) {}
        return *p == 0;
      }
    }
  }
  return 0;
}

static int terminaEm(const char *s, const char *fim) {
  size_t n = strlen(s), k = strlen(fim);
  return n > k && !strcmp(s + n - k, fim);
}

static long long instante(const char *ini, const char *fim, const char *chave) {
  char t[48] = "";
  return js_texto_raiz_em(ini, fim, chave, t, sizeof t) ? js_ms_iso(t) : 0;
}

static int publicada(const char *p, const char *f) {
  return !simOuSemResposta(p, f, "draft") && !simOuSemResposta(p, f, "prerelease");
}

// O APK desta fonte entre os anexos da release em [ini,fim). As variantes
// "lite" do original terminam em "-android-lite-arm64.apk" e nao casam: a
// universal serve a todo aparelho.
static int lerAnexos(const OvFonte *f, const char *ini, const char *fim, OvRel *r) {
  const char *a = js_valor_raiz_em(ini, fim, "assets"), *g;
  int achou = 0;
  memset(r, 0, sizeof *r);
  if (!a || *a != '[') return 0;
  for (a = js_raiz_array(a); a && a < fim; a = js_prox(g)) {
    char url[sizeof r->url] = "", estado[24] = "", digest[96] = "", hash[65];
    const char *nome, *v, *t;
    size_t n;
    long long bytes;
    g = js_fim(a);
    if (*a != '{') continue;
    if (!js_texto_raiz_em(a, g, "browser_download_url", url, sizeof url)) continue;
    if (strncmp(url, f->base, strlen(f->base)) || !terminaEm(url, ".apk")) continue;
    // Ainda subindo ("open"): o arquivo existe na lista e nao baixa.
    if (js_texto_raiz_em(a, g, "state", estado, sizeof estado) && strcmp(estado, "uploaded")) continue;
    if (!js_texto_raiz_em(a, g, "digest", digest, sizeof digest) || !hashLimpo(digest, hash)) continue;
    if (r->nIrmaos < OV_APKS_MAX) strcpy(r->irmaos[r->nIrmaos++], hash);
    nome = strrchr(url, '/') + 1;
    if (achou || strncmp(nome, "Nuvio-", 6) || !terminaEm(nome, f->sufixo)) continue;
    v = nome + 6;
    n = strlen(v) - strlen(f->sufixo);
    t = js_valor_raiz_em(a, g, "size");
    bytes = t ? strtoll(t, NULL, 10) : 0;
    if (n >= sizeof r->versao || !versaoLimpa(v, n) || bytes <= 0 || bytes > OV_BYTES_MAX) continue;
    memcpy(r->versao, v, n);
    r->versao[n] = 0;
    strcpy(r->url, url);
    strcpy(r->hash, hash);
    r->bytes = bytes;
    r->ms = instante(a, g, "updated_at");
    achou = 1;
  }
  return achou;
}

// A melhor da lista; `onde` recebe o comeco dela (ov_log).
static int escolher(const OvFonte *f, const char *json, OvRel *r, const char **onde) {
  const char *p, *g;
  int achou = 0;
  memset(r, 0, sizeof *r);
  *onde = NULL;
  for (p = js_raiz_array(json); p; p = js_prox(g)) {
    OvRel x;
    g = js_fim(p);
    if (*p != '{' || !publicada(p, g) || !lerAnexos(f, p, g, &x)) continue;
    if (achou && !ov_mais_nova(x.versao, r->versao) &&
        (ov_mais_nova(r->versao, x.versao) || x.ms <= r->ms)) continue;
    *r = x;
    *onde = p;
    achou = 1;
  }
  return achou;
}
int ov_escolher(int fonte, const char *json, OvRel *r) {
  const char *onde;
  if (!r) return -1;
  memset(r, 0, sizeof *r);
  if (!json || !listaInteira(json)) return -1;
  return escolher(ov_fonte(fonte), json, r, &onde);
}

// --- O que mudou --------------------------------------------------------------

typedef struct { char *d; size_t n, tam; int cheio; } Saida;
static void linha(Saida *s, int tipo, const char *t, size_t n) {
  if (s->cheio) return;
  if (s->n + n + 3 > s->tam) { s->cheio = 1; return; }
  s->d[s->n++] = (char)tipo;
  memcpy(s->d + s->n, t, n);
  s->n += n;
  s->d[s->n++] = '\n';
  s->d[s->n] = 0;
}

static int comeca(const char *s, const char *com) { return !strncmp(s, com, strlen(com)); }

// Um trecho de Markdown em linha vira texto corrido: sem negrito, sem crase, o
// link vira o nome dele. Nada abaixo de 0x20 passa: esses bytes sao os
// marcadores de linha da saida.
static size_t emLinha(const char *p, size_t n, char *d, size_t tam) {
  const char *fim = p + n;
  size_t k = 0;
  while (p < fim && k + 5 < tam) {
    unsigned char c = (unsigned char)*p;
    if (c == '\\' && p + 1 < fim && strchr("\\`*_{}[]()#+-.!|<>~", p[1])) { d[k++] = p[1]; p += 2; continue; }
    if (c == '`') { p++; continue; }
    // O asterisco solto entre espacos e um "vezes"; os outros sao negrito.
    if (c == '*') {
      int solto = k && d[k - 1] == ' ' && p + 1 < fim && p[1] == ' ';
      if (solto) d[k++] = '*';
      p++;
      continue;
    }
    if (c == '~' && p + 1 < fim && p[1] == '~') { p += 2; continue; }
    if (c == '!' && p + 1 < fim && p[1] == '[') { p++; continue; }
    if (c == '[') {                                    // [nome](endereco)
      const char *q = p + 1, *e;
      int prof = 1;
      while (q < fim && prof) { if (*q == '[') prof++; else if (*q == ']') prof--; q++; }
      if (!prof && q < fim && *q == '(' && (e = memchr(q, ')', (size_t)(fim - q))) != NULL) {
        k += emLinha(p + 1, (size_t)(q - p - 2), d + k, tam - k);
        p = e + 1;
        continue;
      }
    }
    if (c == '<') {                                    // <https://...> e <br>: fica o endereco, sai a etiqueta
      const char *e = memchr(p, '>', (size_t)(fim - p));
      if (e && comeca(p + 1, "http")) { p++; while (p < e && k + 5 < tam) d[k++] = *p++; p = e + 1; continue; }
      if (e && e - p < 60 && p + 1 < fim && ((p[1] >= 'a' && p[1] <= 'z') || p[1] == '/' || p[1] == '!')) { p = e + 1; continue; }
    }
    if (c == '&') {
      static const struct { const char *de; char para; } E[] = {
        { "&amp;", '&' }, { "&lt;", '<' }, { "&gt;", '>' }, { "&quot;", '"' }, { "&#39;", '\'' }, { "&nbsp;", ' ' } };
      size_t i;
      for (i = 0; i < sizeof E / sizeof *E; i++)
        if ((size_t)(fim - p) >= strlen(E[i].de) && comeca(p, E[i].de)) break;
      if (i < sizeof E / sizeof *E) { d[k++] = E[i].para; p += strlen(E[i].de); continue; }
    }
    // Emoji: nenhuma fonte do app desenha. Sai com o seletor e a juncao dele.
    if (c >= 0xF0) { p++; while (p < fim && ((unsigned char)*p & 0xC0) == 0x80) p++; continue; }
    if (c == 0xEF && p + 2 < fim && (unsigned char)p[1] == 0xB8 && (unsigned char)p[2] == 0x8F) { p += 3; continue; }
    if (c == 0xE2 && p + 2 < fim && (unsigned char)p[1] == 0x80 && (unsigned char)p[2] == 0x8D) { p += 3; continue; }
    if (c < 0x20 || c == 0x7F) c = ' ';
    if (c == ' ' && (!k || d[k - 1] == ' ')) { p++; continue; }
    d[k++] = (char)c;
    p++;
  }
  // Cortado no meio de uma letra acentuada: volta ate o comeco dela.
  if (p < fim) {
    size_t i = k;
    while (i && ((unsigned char)d[i - 1] & 0xC0) == 0x80) i--;
    if (i && (unsigned char)d[i - 1] >= 0xC0) {
      unsigned char c = (unsigned char)d[i - 1];
      size_t quer = c >= 0xE0 ? 3 : 2;
      if (k - (i - 1) < quer) k = i - 1;
    }
  }
  while (k && d[k - 1] == ' ') k--;
  d[k] = 0;
  return k;
}

// Secoes que so servem a quem abre a pagina: centenas de commits, numeros de
// issues e qual arquivo baixar.
static int secaoFora(const char *t) {
  static const char *const F[] = { "commits", "pull request", "community pull request", "issues closed", "closed issues",
    "branches merged", "which file", "install", "how to install", "download", "packages", NULL };
  char m[48];
  size_t i;
  for (i = 0; t[i] && i + 1 < sizeof m; i++) m[i] = (char)(t[i] >= 'A' && t[i] <= 'Z' ? t[i] + 32 : t[i]);
  m[i] = 0;
  for (i = 0; F[i]; i++) if (comeca(m, F[i])) return 1;
  return 0;
}

static int regua(const char *p, size_t n) {
  size_t i, k = 0;
  if (!n || !strchr("-*_", p[0])) return 0;
  for (i = 0; i < n; i++) { if (p[i] == p[0]) k++; else if (p[i] != ' ') return 0; }
  return k >= 3;
}

static void notas(Saida *s, const char *md, const char *nome) {
  char t[2048];
  int fora = 0, codigo = 0;                 // fora: o nivel da secao pulada
  // O titulo de uma secao so sai junto com a primeira linha dela: secao que
  // ficou vazia (so tinha uma tabela) nao aparece.
  char tit[160] = "";
  while (*md) {
    const char *p = md, *fim = strchr(md, '\n');
    size_t n = fim ? (size_t)(fim - md) : strlen(md), recuo = 0, k;
    int tipo = OV_L_TEXTO;
    md = fim ? fim + 1 : md + n;
    while (n && (p[n - 1] == ' ' || p[n - 1] == '\r' || p[n - 1] == '\t')) n--;
    while (n && (*p == ' ' || *p == '\t')) { recuo += *p == '\t' ? 4 : 1; p++; n--; }
    while (n && *p == '>') { p++; n--; while (n && *p == ' ') { p++; n--; } recuo = 0; }   // citacao
    if (!n) continue;
    if (n >= 3 && (comeca(p, "```") || comeca(p, "~~~"))) { codigo = !codigo; continue; }
    if (codigo) continue;
    k = *p == '#' ? strspn(p, "#") : 0;
    if (k && k <= 6 && k < n && p[k] == ' ') {   // "#618 #592" sao numeros de issue, nao um titulo
      int nivel = (int)k;
      if (fora && nivel > fora) continue;
      fora = 0;
      tit[0] = 0;
      if (!emLinha(p + k, n - k, t, sizeof tit)) continue;
      if (secaoFora(t)) fora = nivel;
      else if (nivel > 1 || strcmp(t, nome)) memcpy(tit, t, strlen(t) + 1);
      continue;
    }
    if (fora) continue;
    if (*p == '|' || regua(p, n) || (n > 1 && *p == '!' && p[1] == '[') ||
        (*p == '<' && n > 1 && ((p[1] >= 'a' && p[1] <= 'z') || p[1] == '!' || p[1] == '/') && !comeca(p, "<http"))) continue;
    if (n > 2 && strchr("-*+", *p) && p[1] == ' ') { tipo = recuo >= 2 ? OV_L_SUBITEM : OV_L_ITEM; p += 2; n -= 2; }
    k = emLinha(p, n, t, sizeof t);
    if (!k || strstr(t, "/compare/")) continue;
    if (tit[0]) { linha(s, OV_L_SECAO, tit, strlen(tit)); tit[0] = 0; }
    linha(s, tipo, t, k);
  }
}

typedef struct { const char *p, *f; long long ms; } Rel;
static int maisNovaAntes(const void *a, const void *b) {
  const Rel *x = a, *y = b;
  if (x->ms != y->ms) return x->ms > y->ms ? -1 : 1;
  return x->p < y->p ? -1 : x->p > y->p;
}

size_t ov_log(int fonte, const char *json, char *dst, size_t tam) {
  enum { MUITAS = 100 };                    // o maximo que uma pagina do GitHub traz
  const OvFonte *fo = ov_fonte(fonte);
  const char *p, *f, *daLinha = NULL;
  Rel v[MUITAS];
  OvRel r;
  Saida s;
  int i, n = 0, postas = 0;
  if (!dst || !tam) return 0;
  dst[0] = 0;
  if (!json || !listaInteira(json)) return 0;
  escolher(fo, json, &r, &daLinha);
  for (p = js_raiz_array(json); p && n < MUITAS; p = js_prox(f)) {
    f = js_fim(p);
    if (*p != '{' || !publicada(p, f)) continue;
    v[n].p = p; v[n].f = f; v[n].ms = instante(p, f, "published_at");
    n++;
  }
  qsort(v, (size_t)n, sizeof *v, maisNovaAntes);
  memset(&s, 0, sizeof s);
  s.d = dst;
  for (i = 0; i < n; i++) {
    char nome[200] = "", limpo[200], cab[260];
    const char *corpo;
    char *md;
    size_t k, resta;
    int minha = v[i].p == daLinha;
    if (postas >= OV_LOG_RELEASES && !minha) continue;
    if (!js_texto_raiz_em(v[i].p, v[i].f, "name", nome, sizeof nome) || !nome[0])
      js_texto_raiz_em(v[i].p, v[i].f, "tag_name", nome, sizeof nome);
    if (!emLinha(nome, strlen(nome), limpo, sizeof limpo)) continue;
    // Uma release enorme nao toma o lugar das outras: metade do que resta e
    // dela; a que se instala pode usar tudo.
    resta = tam - s.n;
    s.tam = minha ? tam : s.n + resta / 2;
    s.cheio = 0;
    k = (size_t)snprintf(cab, sizeof cab, "%d%lld\t%s", lerAnexos(fo, v[i].p, v[i].f, &r) ? 1 : 0, v[i].ms, limpo);
    linha(&s, OV_L_VERSAO, cab, k < sizeof cab ? k : sizeof cab - 1);
    postas++;
    corpo = js_valor_raiz_em(v[i].p, v[i].f, "body");
    if (!corpo || *corpo != '"') continue;  // release sem notas: "body": null
    md = malloc((size_t)(v[i].f - corpo) + 1);
    if (!md) continue;
    if (js_cadeia_exata(corpo, md, (size_t)(v[i].f - corpo) + 1)) notas(&s, md, limpo);
    free(md);
    if (s.cheio) { s.cheio = 0; s.tam = tam; linha(&s, OV_L_TEXTO, "\xe2\x80\xa6", 3); }
  }
  return s.n;
}

// --- O app instalado ------------------------------------------------------------

int ov_campo(const char *s, int qual, char *dst, size_t tam) {
  const char *f;
  size_t n;
  if (tam) dst[0] = 0;
  if (!s) return 0;
  while (qual-- > 0) { s = strchr(s, '\t'); if (!s) return 0; s++; }
  f = strchr(s, '\t');
  n = f ? (size_t)(f - s) : strlen(s);
  if (!n || n >= tam) return 0;
  memcpy(dst, s, n);
  dst[n] = 0;
  return 1;
}

void ov_ler_instalado(const char *dados, OvInst *i) {
  OvInst x;
  char v[64], ms[32];
  memset(&x, 0, sizeof x);
  if (ov_campo(dados, 0, v, sizeof v)) {
    size_t n = strspn(v, "0123456789.");
    x.instalado = 1;
    // "2.0.9-strictdebug" se mostra como 2.0.9; um nome sem numero, como veio.
    while (n && v[n - 1] == '.') n--;
    snprintf(x.versao, sizeof x.versao, "%.*s", n ? (int)n : (int)sizeof x.versao - 1, v);
    ov_campo(dados, 1, x.cert, sizeof x.cert);
    x.ms = ov_campo(dados, 2, ms, sizeof ms) ? atoll(ms) : 0;
    ov_campo(dados, 3, x.arquivo, sizeof x.arquivo);
    if (i->instalado && i->ms == x.ms && !strcmp(i->cert, x.cert) && !strcmp(i->arquivo, x.arquivo))
      memcpy(x.hash, i->hash, sizeof x.hash);
  }
  *i = x;
}

int ov_apk_certo(int fonte, const char *dados, char *cert) {
  const OvFonte *f = ov_fonte(fonte);
  char pacote[128];
  cert[0] = 0;
  if (!ov_campo(dados, 0, pacote, sizeof pacote) || strcmp(pacote, f->pacote)) return 0;
  if (!ov_campo(dados, 2, cert, 65) || strlen(cert) != 64) return 0;
  return !f->cert || !strcmp(cert, f->cert);
}

// "2.0.9.1" a "2.0.9.38": so os betas do Legacy+ tem o quarto numero, e da
// 2.0.9.39 em diante eles sao space.nuvio.legacyplus.
static int betaAntigo(int fonte, const char *v) {
  return fonte == OV_NAMER && comeca(v, "2.0.9.") && atoi(v + 6) >= 1 && atoi(v + 6) <= 38;
}

int ov_acao(int fonte, const OvInst *i, const OvRel *r, int *outraBuild) {
  int k;
  *outraBuild = 0;
  if (!i->instalado) return r->versao[0] ? OVA_INSTALAR : OVA_NADA;
  if (!r->versao[0]) return OVA_ABRIR;
  // O arquivo e um dos desta release: em dia, diga o que disser o numero.
  for (k = 0; i->hash[0] && k < r->nIrmaos; k++) if (!strcmp(i->hash, r->irmaos[k])) return OVA_ABRIR;
  if (betaAntigo(fonte, i->versao)) return OVA_TROCAR;
  if (ov_mais_nova(r->versao, i->versao)) return OVA_ATUALIZAR;
  if (i->hash[0] && !ov_mais_nova(i->versao, r->versao)) { *outraBuild = 1; return OVA_ATUALIZAR; }
  return OVA_ABRIR;
}
