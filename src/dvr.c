<<<<<<< 2a6f33c22
// DVR (nosso, pre-2.1) — o motor. Ver dvr.h (desenho e nota do merge com o
// DVR que o upstream prepara para a 2.1).
//
// FIOS: o indice (itens[]) so e mexido no fio principal (dvr_passo, as acoes
// da tela, o player). Cada gravacao tem um DvrFio: o fio de trabalho so toca
// o proprio DvrFio, e os campos que o principal le sao atomicos. Assim nao ha
// trava no caminho do desenho.
#include "dvr.h"
#include "dvrnucleo.h"
#include <stdio.h>
#include <string.h>

const char *dvr_motivo_texto(int m) {
  switch (m) {
    case DVR_M_PESSOA: return "Parada por você";
    case DVR_M_FIM: return "Terminou no horário";
    case DVR_M_ESPACO: return "Pouco espaço livre no aparelho";
    case DVR_M_LIMITE: return "Chegou ao espaço máximo do DVR";
    case DVR_M_FONTE: return "O canal parou de entregar o vídeo";
    case DVR_M_PROTEGIDO: return "Canal protegido: não dá para gravar";
    case DVR_M_APP_FECHADO: return "O app estava fechado";
    case DVR_M_SEM_URL: return "O canal não estava disponível";
    case DVR_M_DISCO: return "Não deu para gravar no armazenamento";
    case DVR_M_FORMATO: return "Formato do canal não suportado";
    default: return "";
  }
}

const char *dvr_erro_texto(int e) {
  switch (e) {
    case DVR_E_CHEIO: return "A lista de gravações está cheia";
    case DVR_E_ESPACO: return "Sem espaço para gravar";
    case DVR_E_SIMULTANEAS: return "Já há duas gravações ao mesmo tempo";
    case DVR_E_CANAL: return "Este canal só pode ser gravado enquanto toca";
    case DVR_E_JA: return "Este programa já está na lista de gravações";
    case DVR_E_PASSADO: return "Este programa já terminou";
    default: return "Gravação indisponível neste aparelho";
  }
}

#ifndef NV_ANDROID
// Fora do Android o DVR nao existe: tudo vira no-op e a interface esconde.
int  dvr_disponivel(void) { return 0; }
void dvr_iniciar(void) {}
void dvr_passo(void) {}
void dvr_encerrar(void) {}
int  dvr_gravar_agora(const char *a, const char *b, const char *c, const char *d, const char *e, time_t f) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return DVR_E_INDISPONIVEL;
}
int  dvr_agendar(const char *a, const char *b, const char *c, time_t d, time_t e) {
  (void)a; (void)b; (void)c; (void)d; (void)e; return DVR_E_INDISPONIVEL;
}
int  dvr_canal_agendavel(const char *a) { (void)a; return 0; }
int  dvr_achar(const char *a, time_t b) { (void)a; (void)b; return 0; }
int  dvr_gravando_canal(const char *a) { (void)a; return 0; }
int  dvr_parar(int id) { (void)id; return 0; }
int  dvr_cancelar(int id) { (void)id; return 0; }
int  dvr_apagar(int id) { (void)id; return 0; }
int  dvr_lista(DvrItem *o, int m) { (void)o; (void)m; return 0; }
int  dvr_item(int id, DvrItem *o) { (void)id; (void)o; return 0; }
int  dvr_n_gravando(void) { return 0; }
int  dvr_caminho(int id, char *d, size_t n) { (void)id; if (d && n) d[0] = 0; return 0; }
long long dvr_usado(void) { return 0; }
long long dvr_livre(void) { return 0; }
long long dvr_limite(void) { return 0; }
void dvr_pedir_tocar(int id) { (void)id; }
int  dvr_tocar_consumir(DvrItem *it, char *u, size_t n) { (void)it; (void)u; (void)n; return 0; }
#else

#include "dados.h"
#include "rede.h"
#include "mediaurl.h"
#include "fontecab.h"
#include "aes128.h"
#include "ajustes.h"
#include "ilha.h"
#include "idioma.h"
#include "guia.h"
#include "xtream.h"
#include "video.h"
#include "player.h"
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#define DVR_INDICE "dvr.txt"
#define DVR_PASTA "dvr"
#define DVR_SONDA_MAX (2L << 20)        // playlist maior que isto nao e playlist
#define DVR_SEG_TETO REDE_CORPO_MAXIMO  // um segmento nunca passa disto
#define DVR_CONFERIR_BYTES (4LL << 20)  // espaco conferido a cada 4 MB
#define DVR_SEM_NOVO_S 45               // HLS sem segmento novo: a fonte morreu
#define DVR_TENTATIVAS 8                // reconexoes seguidas sem dado nenhum

typedef struct {
  int usado, id, apagar;          // fio principal
  pthread_t fio;
  atomic_int parar;               // motivo pedido pelo principal (0 = segue)
  atomic_int acabou, motivo, mp4;
  atomic_llong bytes;
  time_t inicio, fim;             // fim 0 = manual
  char url[NV_MEDIA_URL_MAX];     // so na memoria: nunca vai ao log nem ao disco
  char cabs[FONTECAB_MAX * 2];
  char pasta[1024];
  // So o fio de trabalho:
  FILE *arq;
  long long conferido;
  int temMapa;
} DvrFio;

static DvrItem itens[DVR_MAX];
static int nItens, proximoId = 1, carregado, sujo;
static DvrFio fios[DVR_SIMULTANEAS];
static atomic_llong usadoBase;    // bytes das gravacoes que nao estao gravando
static atomic_llong limiteAtual;
static int pedidoTocar;
static unsigned ultimoPassoS;

int dvr_disponivel(void) { return 1; }

static long long agoraS(void) { return (long long)time(NULL); }

static void pastaDvr(char *d, size_t n) {
  const char *b = dados_dir();
  snprintf(d, n, "%s/%s", b ? b : "", DVR_PASTA);
}
static void caminhoArquivo(const char *arq, char *d, size_t n) {
  char p[1024];
  pastaDvr(p, sizeof p);
  snprintf(d, n, "%s/%s", p, arq);
}
static long long tamanhoArquivo(const char *arq) {
  char c[1200];
  struct stat st;
  if (!arq || !arq[0]) return -1;
  caminhoArquivo(arq, c, sizeof c);
  return stat(c, &st) == 0 ? (long long)st.st_size : -1;
}
static long long livreEm(const char *pasta) {
  struct statvfs v;
  if (!pasta || !pasta[0] || statvfs(pasta, &v) != 0) return -1;
  return (long long)v.f_bavail * (long long)v.f_frsize;
}

long long dvr_limite(void) { return dvrn_limite_bytes(ajustes_dvr_espaco()); }
long long dvr_livre(void) {
  const char *b = dados_dir();
  return livreEm(b && b[0] ? b : NULL);
}
long long dvr_usado(void) {
  long long t = 0;
  int i;
  for (i = 0; i < nItens; i++) t += itens[i].bytes > 0 ? itens[i].bytes : 0;
  return t;
}

// --- indice ----------------------------------------------------------------------
static void gravarIndice(void) {
  size_t cap = (size_t)nItens * 700 + 64, u = 0;
  char *t = malloc(cap);
  int i;
  if (!t) return;
  t[0] = 0;
  for (i = 0; i < nItens; i++) {
    char l[700];
    if (!dvrn_linha(&itens[i], l, sizeof l)) continue;
    u += (size_t)snprintf(t + u, cap - u, "%s\n", l);
    if (u >= cap) break;
  }
  dados_gravar(DVR_INDICE, t);
  free(t);
  sujo = 0;
}

static void carregar(void) {
  char *t, *p;
  long long agora = agoraS();
  if (carregado) return;
  carregado = 1;
  { char pasta[1024]; pastaDvr(pasta, sizeof pasta); if (dados_dir()[0]) mkdir(pasta, 0700); }
  t = dados_ler(DVR_INDICE);
  if (!t) return;
  for (p = t; *p && nItens < DVR_MAX; ) {
    size_t k = strcspn(p, "\n");
    char linha[800];
    DvrItem it;
    snprintf(linha, sizeof linha, "%.*s", (int)(k < sizeof linha ? k : sizeof linha - 1), p);
    p += k;
    if (*p == '\n') p++;
    if (!dvrn_de_linha(linha, &it)) continue;
    if (it.id >= proximoId) proximoId = it.id + 1;
    if (it.estado == DVR_GRAVANDO) {
      // O app fechou no meio: o que ficou no disco vale como parcial.
      it.bytes = tamanhoArquivo(it.arquivo);
      it.estado = it.bytes > 0 ? DVR_PARCIAL : DVR_FALHOU;
      it.motivo = DVR_M_APP_FECHADO;
      if (!it.terminou) it.terminou = (time_t)agora;
      sujo = 1;
    } else if (it.estado == DVR_AGENDADA && it.fim && (long long)it.fim <= agora) {
      it.estado = DVR_FALHOU; it.motivo = DVR_M_APP_FECHADO; sujo = 1;
    } else if (it.estado == DVR_PRONTA || it.estado == DVR_PARCIAL) {
      long long b = tamanhoArquivo(it.arquivo);
      if (b <= 0) { sujo = 1; continue; }   // apagado por fora: some da lista
      it.bytes = b;
    }
    itens[nItens++] = it;
  }
  free(t);
  printf("[dvr] indice: %d item(ns)\n", nItens);
  fflush(stdout);
}

void dvr_iniciar(void) { carregar(); }

static DvrItem *porId(int id) {
  int i;
  for (i = 0; i < nItens; i++) if (itens[i].id == id) return &itens[i];
  return NULL;
}
static void tirar(int id) {
  int i;
  for (i = 0; i < nItens; i++)
    if (itens[i].id == id) {
      memmove(&itens[i], &itens[i + 1], sizeof itens[0] * (size_t)(nItens - i - 1));
      nItens--;
      sujo = 1;
      return;
    }
}
static DvrFio *fioDe(int id) {
  int i;
  for (i = 0; i < DVR_SIMULTANEAS; i++) if (fios[i].usado && fios[i].id == id) return &fios[i];
  return NULL;
}
static DvrFio *fioLivre(void) {
  int i;
  for (i = 0; i < DVR_SIMULTANEAS; i++) if (!fios[i].usado) return &fios[i];
  return NULL;
}

// --- o fio de gravacao ---------------------------------------------------------------
// "Nome: valor" por linha -> vetor para rede.h. X-Nuvio-* sao recados do app
// ao player e nunca vao ao servidor.
static const char *const *vetorCabs(char *copia, const char **v, int max) {
  char *l, *ctx = NULL;
  int k = 0;
  for (l = strtok_r(copia, "\n", &ctx); l && k < max - 1; l = strtok_r(NULL, "\n", &ctx)) {
    while (*l == ' ' || *l == '\r') l++;
    { size_t n = strlen(l); while (n && (l[n - 1] == '\r' || l[n - 1] == ' ')) l[--n] = 0; }
    if (*l && strchr(l, ':') && strncasecmp(l, "X-Nuvio-", 8)) v[k++] = l;
  }
  v[k] = NULL;
  return k ? v : NULL;
}

static int devoParar(DvrFio *f) {
  if (atomic_load(&f->parar)) return 1;
  if (agoraS() >= (long long)(f->fim ? f->fim : f->inicio + DVR_MANUAL_MAX_S)) {
    atomic_store(&f->motivo, DVR_M_FIM);
    atomic_store(&f->parar, DVR_M_FIM);
    return 1;
  }
  return 0;
}
static int pararRede(void *u) { return devoParar((DvrFio *)u); }

static long long totalGravando(void) {
  long long t = 0;
  int i;
  for (i = 0; i < DVR_SIMULTANEAS; i++) t += atomic_load(&fios[i].bytes);
  return t;
}

static int abrirArquivo(DvrFio *f, int mp4) {
  char c[1200];
  if (f->arq) return 1;
  mkdir(f->pasta, 0700);
  snprintf(c, sizeof c, "%s/g%d.%s", f->pasta, f->id, mp4 ? "mp4" : "ts");
  f->arq = fopen(c, "wb");
  if (!f->arq) { atomic_store(&f->motivo, DVR_M_DISCO); atomic_store(&f->parar, DVR_M_DISCO); return 0; }
  atomic_store(&f->mp4, mp4);
  return 1;
}

// Escreve e confere o espaco: o fio para sozinho antes de encher o disco.
static int escrever(DvrFio *f, const void *b, size_t n) {
  long long total;
  if (!n) return 1;
  if (!f->arq && !abrirArquivo(f, 0)) return 0;
  if (fwrite(b, 1, n, f->arq) != n) {
    atomic_store(&f->motivo, errno == ENOSPC ? DVR_M_ESPACO : DVR_M_DISCO);
    atomic_store(&f->parar, DVR_M_DISCO);
    return 0;
  }
  total = atomic_fetch_add(&f->bytes, (long long)n) + (long long)n;
  if (total - f->conferido >= DVR_CONFERIR_BYTES) {
    long long livre = livreEm(f->pasta);
    f->conferido = total;
    // A gravacao em curso ja toca ate aqui; o disco cheio aparece no flush.
    if (fflush(f->arq) != 0) {
      atomic_store(&f->motivo, errno == ENOSPC ? DVR_M_ESPACO : DVR_M_DISCO);
      atomic_store(&f->parar, DVR_M_DISCO);
      return 0;
    }
    if (livre >= 0 && livre < DVR_LIVRE_MIN) {
      atomic_store(&f->motivo, DVR_M_ESPACO); atomic_store(&f->parar, DVR_M_ESPACO); return 0;
    }
    if (atomic_load(&usadoBase) + totalGravando() >= atomic_load(&limiteAtual)) {
      atomic_store(&f->motivo, DVR_M_LIMITE); atomic_store(&f->parar, DVR_M_LIMITE); return 0;
    }
  }
  return 1;
}

// Pedido buferizado (playlist, segmento, chave). Corpo em r->corpo.
static int pedir(DvrFio *f, const char *url, const char *const *cab, unsigned prazoMs,
                 size_t teto, RedeResposta *r) {
  RedePedido p;
  memset(&p, 0, sizeof p);
  p.url = url;
  p.cabecalhos = cab;
  p.prazo_ms = prazoMs;
  p.max_bytes = teto;
  p.seguir = 1;
  p.rebaixar_midia = 1;
  p.parar = pararRede;
  p.parar_usuario = f;
  if (!rede_pedir(&p, r)) return 0;
  if (r->status < 200 || r->status >= 300 || !r->corpo) return 0;
  return 1;
}

// A SONDA: le o comeco da fonte. Playlist (#EXTM3U) fica inteira no balde;
// qualquer outra coisa (TS 0x47, outro conteiner) corta na hora e vira copia
// de bytes.
typedef struct { char *b; size_t n, cap; int lista, decidiu, pagina; } Sonda;
static int sondaCorpo(const void *d, size_t n, void *u) {
  Sonda *s = u;
  if (s->n + n + 1 > s->cap) {
    size_t nc = s->cap ? s->cap * 2 : 65536;
    char *nb;
    while (nc < s->n + n + 1) nc *= 2;
    if (nc > (size_t)DVR_SONDA_MAX) return 0;
    nb = realloc(s->b, nc);
    if (!nb) return 0;
    s->b = nb; s->cap = nc;
  }
  memcpy(s->b + s->n, d, n);
  s->n += n;
  s->b[s->n] = 0;
  if (!s->decidiu) {
    size_t k = 0;
    while (k < s->n && (s->b[k] == ' ' || s->b[k] == '\r' || s->b[k] == '\n' ||
                        (unsigned char)s->b[k] == 0xEF || (unsigned char)s->b[k] == 0xBB ||
                        (unsigned char)s->b[k] == 0xBF)) k++;
    if (s->n - k >= 7) { s->decidiu = 1; s->lista = !strncmp(s->b + k, "#EXTM3U", 7); }
    else if (s->n >= 64) { s->decidiu = 1; s->lista = 0; }
    // Pagina de erro (HTML/JSON) com 200: nao e video, nao vai para o arquivo.
    if (s->decidiu && !s->lista && k < s->n && (s->b[k] == '<' || s->b[k] == '{')) s->pagina = 1;
    if (s->decidiu && !s->lista) return 0;   // TS: a copia abre a propria conexao
  }
  return 1;
}

typedef struct { DvrFio *f; int deu; } Copia;
static int copiaCorpo(const char *d, size_t n, void *u) {
  Copia *c = u;
  if (devoParar(c->f)) return 0;
  if (!escrever(c->f, d, n)) return 0;
  c->deu = 1;
  return 1;
}

// Uma tentativa de copia de TS continuo. 1 se chegou dado.
static int gravarTs(DvrFio *f, const char *const *cab) {
  Copia c = { f, 0 };
  int st = 0;
  long long n = 0, falta = (long long)(f->fim ? f->fim : f->inicio + DVR_MANUAL_MAX_S) - agoraS();
  if (falta < 30) falta = 30;
  if (falta > 6 * 3600) falta = 6 * 3600;
  rede_baixar_fluxo(f->url, (int)falta + 30, cab, copiaCorpo, &c, 0, &st, &n);
  return c.deu;
}

static void dormir(DvrFio *f, int ms) {
  while (ms > 0 && !devoParar(f)) {
    struct timespec d = { 0, 200 * 1000000L };
    nanosleep(&d, NULL);
    ms -= 200;
  }
}

// HLS AO VIVO: a playlist e relida pelo target duration e cada segmento novo
// entra no arquivo na ordem. Comeca 3 segmentos antes da ponta (como os
// players); catch-up (ENDLIST) grava inteiro. 1 se chegou dado.
static int gravarHls(DvrFio *f, const char *const *cab, const char *texto, const char *base) {
  DvrnHls *l = calloc(1, sizeof *l);
  char lista[NV_MEDIA_URL_MAX], listaBase[NV_MEDIA_URL_MAX];
  unsigned char chaves[4][16];
  int temChave[4] = { 0, 0, 0, 0 }, deu = 0, falhas = 0, i;
  long long prox = -1;
  long long semNovo = agoraS();
  Aes128 aes;
  if (!l) return 0;
  snprintf(lista, sizeof lista, "%s", f->url);
  snprintf(listaBase, sizeof listaBase, "%s", base);
  if (!dvrn_hls_ler(texto, listaBase, l)) { free(l); atomic_store(&f->motivo, DVR_M_FORMATO); return 0; }
  if (l->mestre) {
    RedeResposta r;
    if (l->audioSeparado) { free(l); atomic_store(&f->motivo, DVR_M_FORMATO); atomic_store(&f->parar, DVR_M_FORMATO); return 0; }
    snprintf(lista, sizeof lista, "%s", l->uri[0]);
    if (!pedir(f, lista, cab, 20000, DVR_SONDA_MAX, &r)) { rede_resposta_limpar(&r); free(l); return 0; }
    snprintf(listaBase, sizeof listaBase, "%s", r.final[0] ? r.final : lista);
    i = dvrn_hls_ler(r.corpo, listaBase, l);
    rede_resposta_limpar(&r);
    if (!i || l->mestre) { free(l); atomic_store(&f->motivo, DVR_M_FORMATO); return 0; }
  }
  while (!devoParar(f)) {
    if (l->protegido) { atomic_store(&f->motivo, DVR_M_PROTEGIDO); atomic_store(&f->parar, DVR_M_PROTEGIDO); break; }
    if (prox < 0) prox = l->fim ? l->seq0 : l->seq0 + (l->n > 3 ? l->n - 3 : 0);
    // Ficou para tras da janela (rede lenta): pula para o que ainda existe.
    if (prox < l->seq0) prox = l->seq0;
    // Numeracao recomecou (troca de servidor): recomeca perto da ponta.
    if (prox > l->seq0 + l->n + 30) prox = l->seq0 + (l->n > 3 ? l->n - 3 : 0);
    for (i = 0; i < l->n && !devoParar(f); i++) {
      long long seq = l->seq0 + i;
      RedeResposta r;
      int k = l->segChave[i];
      if (seq < prox) continue;
      if (l->fmp4 && !f->temMapa && l->mapa[0]) {
        if (!pedir(f, l->mapa, cab, 20000, 4u << 20, &r)) { rede_resposta_limpar(&r); break; }
        if (!f->arq && !abrirArquivo(f, 1)) { rede_resposta_limpar(&r); break; }
        escrever(f, r.corpo, r.n_corpo);
        rede_resposta_limpar(&r);
        f->temMapa = 1;
      }
      if (k >= 0 && k < l->nChaves && !temChave[k]) {
        if (!pedir(f, l->chave[k], cab, 15000, 4096, &r) || r.n_corpo != 16) {
          rede_resposta_limpar(&r); atomic_store(&f->motivo, DVR_M_PROTEGIDO); atomic_store(&f->parar, DVR_M_PROTEGIDO); break;
        }
        memcpy(chaves[k], r.corpo, 16); temChave[k] = 1;
        rede_resposta_limpar(&r);
      }
      if (!pedir(f, l->uri[i], cab, 60000, DVR_SEG_TETO, &r)) {
        rede_resposta_limpar(&r);
        if (devoParar(f)) break;
        falhas++;
        if (falhas > 3) { prox = seq + 1; falhas = 0; }   // segmento perdido: segue sem ele
        break;
      }
      falhas = 0;
      if (k >= 0 && k < l->nChaves) {
        unsigned char iv[16];
        if (l->segTemIv[i]) memcpy(iv, l->segIv[i], 16); else dvrn_iv_seq(seq, iv);
        aes128_chave(&aes, chaves[k]);
        aes128_cbc_decifrar(&aes, iv, (unsigned char *)r.corpo, r.n_corpo - r.n_corpo % 16);
        r.n_corpo = aes128_sem_pkcs7((unsigned char *)r.corpo, r.n_corpo);
      }
      if (!f->arq && !abrirArquivo(f, l->fmp4)) { rede_resposta_limpar(&r); break; }
      if (!escrever(f, r.corpo, r.n_corpo)) { rede_resposta_limpar(&r); break; }
      rede_resposta_limpar(&r);
      deu = 1;
      prox = seq + 1;
      semNovo = agoraS();
    }
    if (devoParar(f)) break;
    if (l->fim && prox >= l->seq0 + l->n) {   // catch-up inteiro
      atomic_store(&f->motivo, DVR_M_FIM); atomic_store(&f->parar, DVR_M_FIM); break;
    }
    if (agoraS() - semNovo > DVR_SEM_NOVO_S) break;   // a fonte morreu: o laco de fora tenta de novo
    dormir(f, l->alvo * 500);
    if (devoParar(f)) break;
    {
      RedeResposta r;
      if (!pedir(f, lista, cab, 20000, DVR_SONDA_MAX, &r)) {
        rede_resposta_limpar(&r);
        if (++falhas > 6) break;
        continue;
      }
      if (r.final[0]) snprintf(listaBase, sizeof listaBase, "%s", r.final);
      if (!dvrn_hls_ler(r.corpo, listaBase, l) || l->mestre) { rede_resposta_limpar(&r); break; }
      rede_resposta_limpar(&r);
    }
  }
  free(l);
  return deu;
}

static void *gravarFio(void *u) {
  DvrFio *f = u;
  char copia[sizeof f->cabs];
  const char *v[16];
  const char *const *cab;
  int seguidas = 0;
  snprintf(copia, sizeof copia, "%s", f->cabs);
  cab = vetorCabs(copia, v, 16);
  printf("[dvr] g%d: gravando (%s)\n", f->id, f->fim ? "com fim" : "manual");
  fflush(stdout);
  while (!devoParar(f)) {
    RedeResposta r;
    RedePedido p;
    Sonda s;
    int deu = 0;
    memset(&p, 0, sizeof p);
    memset(&s, 0, sizeof s);
    p.url = f->url;
    p.cabecalhos = cab;
    p.prazo_ms = 20000;
    p.max_bytes = DVR_SONDA_MAX;
    p.seguir = 1;
    p.rebaixar_midia = 1;
    p.parar = pararRede;
    p.parar_usuario = f;
    p.receber_corpo = sondaCorpo;
    p.corpo_usuario = &s;
    rede_pedir(&p, &r);
    if (devoParar(f)) { free(s.b); rede_resposta_limpar(&r); break; }
    if (s.decidiu && s.lista && s.b) deu = gravarHls(f, cab, s.b, r.final[0] ? r.final : f->url);
    else if (s.decidiu && !s.pagina) deu = gravarTs(f, cab);
    else if (s.pagina) printf("[dvr] g%d: a fonte respondeu uma pagina, nao video\n", f->id);
    else printf("[dvr] g%d: fonte nao respondeu (HTTP %d)\n", f->id, r.status);
    free(s.b);
    rede_resposta_limpar(&r);
    if (devoParar(f)) break;
    seguidas = deu ? 0 : seguidas + 1;
    if (seguidas >= DVR_TENTATIVAS) {
      if (!atomic_load(&f->motivo)) atomic_store(&f->motivo, DVR_M_FONTE);
      break;
    }
    if (atomic_load(&f->motivo) == DVR_M_FORMATO || atomic_load(&f->motivo) == DVR_M_PROTEGIDO) break;
    printf("[dvr] g%d: reconectando (%d)\n", f->id, seguidas);
    fflush(stdout);
    dormir(f, deu ? 1000 : 3000 + 1000 * seguidas);
  }
  if (f->arq) { fflush(f->arq); fclose(f->arq); f->arq = NULL; }
  if (!atomic_load(&f->motivo)) atomic_store(&f->motivo, atomic_load(&f->parar) ? atomic_load(&f->parar) : DVR_M_FONTE);
  printf("[dvr] g%d: fim (motivo %d, %lld MB)\n", f->id, atomic_load(&f->motivo),
         (long long)(atomic_load(&f->bytes) >> 20));
  fflush(stdout);
  rede_fio_fechar();
  atomic_store(&f->acabou, 1);
  return NULL;
}

// --- o fio principal -----------------------------------------------------------------
static void avisar(int tipo, const char *fmt, const char *titulo) {
  char m[300];
  snprintf(m, sizeof m, i18n(fmt), titulo && titulo[0] ? titulo : i18n("Gravação"));
  ilha_avisar("dvr", tipo, "aj_circle-dot", m, 5000u, 0);
}

static void atualizarBase(void) {
  long long t = 0;
  int i;
  for (i = 0; i < nItens; i++) if (itens[i].estado != DVR_GRAVANDO) t += itens[i].bytes > 0 ? itens[i].bytes : 0;
  atomic_store(&usadoBase, t);
  atomic_store(&limiteAtual, dvr_limite());
}

// Ha espaco para comecar? DVR_E_* ou 0.
static int espacoParaComecar(void) {
  long long livre = dvr_livre();
  atualizarBase();
  if (livre >= 0 && livre < DVR_LIVRE_MIN + (64LL << 20)) return DVR_E_ESPACO;
  if (atomic_load(&usadoBase) + totalGravando() + (64LL << 20) >= atomic_load(&limiteAtual)) return DVR_E_ESPACO;
  return 0;
}

static int comecar(DvrItem *it, const char *url, const char *cabs) {
  DvrFio *f = fioLivre();
  if (!f) return DVR_E_SIMULTANEAS;
  memset(f, 0, sizeof *f);
  f->usado = 1;
  f->id = it->id;
  f->inicio = time(NULL);
  f->fim = it->fim;
  snprintf(f->url, sizeof f->url, "%s", url);
  snprintf(f->cabs, sizeof f->cabs, "%s", cabs ? cabs : "");
  pastaDvr(f->pasta, sizeof f->pasta);
  atomic_store(&f->parar, 0);
  atomic_store(&f->acabou, 0);
  atomic_store(&f->motivo, 0);
  atomic_store(&f->mp4, 0);
  atomic_store(&f->bytes, 0);
  if (pthread_create(&f->fio, NULL, gravarFio, f) != 0) {
    f->usado = 0;
    return DVR_E_INDISPONIVEL;
  }
  it->estado = DVR_GRAVANDO;
  it->motivo = DVR_M_NADA;
  it->comecou = f->inicio;
  it->bytes = 0;
  snprintf(it->arquivo, sizeof it->arquivo, "g%d.ts", it->id);
  sujo = 1;
  avisar(ILHA_ACENTO, "Gravando: %s", it->titulo[0] ? it->titulo : it->canal);
  return it->id;
}

// A URL do canal, montada no fio principal (o guia e o Xtream nao sao de
// outro fio). O canal que o player toca agora usa a fonte que ja abriu —
// qualquer tipo de lista. Fora disso, so Xtream e M3U: a URL nasce do cadastro.
static int resolverUrl(const char *id, char *url, size_t nu, char *cabs, size_t nc) {
  const char *pid = player_id_canal(), *va = video_url_atual();
  url[0] = 0; cabs[0] = 0;
  if (!id || !id[0]) return 0;
  if (pid && pid[0] && !strcmp(pid, id) && va && !strncmp(va, "http", 4)) {
    snprintf(url, nu, "%s", va);
    snprintf(cabs, nc, "%s", video_cabecalhos() ? video_cabecalhos() : "");
    return 1;
  }
  if (xtream_e_id(id)) {
    const char *ext[2] = { "ts", "m3u8" }, *e = "ts";
    int k = xtream_formatos_canal(id, ext), i;
    if (k > 0) { e = ext[0]; for (i = 0; i < k; i++) if (!strcmp(ext[i], "ts")) e = "ts"; }
    return xtream_url_formato(id, e, url, (unsigned)nu) && url[0];
  }
  if (guia_e_m3u(id)) {
    char ua[256], ref[512];
    size_t u = 0;
    if (!guia_m3u_canal(id, url, nu, ua, sizeof ua, ref, sizeof ref)) return 0;
    if (ua[0]) u += (size_t)snprintf(cabs + u, nc - u, "User-Agent: %s\n", ua);
    if (u < nc) {
      if (strchr(ref, '\n')) snprintf(cabs + u, nc - u, "%s", ref);
      else if (ref[0]) snprintf(cabs + u, nc - u, "Referer: %s\n", ref);
    }
    return url[0] != 0;
  }
  return 0;
}

int dvr_canal_agendavel(const char *id) {
  return id && id[0] && (xtream_e_id(id) || guia_e_m3u(id));
}

static DvrItem *novoItem(const char *canalId, const char *canal, const char *titulo) {
  DvrItem *it;
  if (nItens >= DVR_MAX) return NULL;
  it = &itens[nItens++];
  memset(it, 0, sizeof *it);
  it->id = proximoId++;
  snprintf(it->canalId, sizeof it->canalId, "%s", canalId ? canalId : "");
  snprintf(it->canal, sizeof it->canal, "%s", canal ? canal : "");
  snprintf(it->titulo, sizeof it->titulo, "%s", titulo ? titulo : "");
  sujo = 1;
  return it;
}

int dvr_gravar_agora(const char *canalId, const char *canal, const char *titulo,
                     const char *url, const char *cabs, time_t fim) {
  DvrItem *it;
  int e, r;
  carregar();
  if (!url || strncmp(url, "http", 4)) return DVR_E_CANAL;
  if (dvr_gravando_canal(canalId)) return DVR_E_JA;
  if (!fioLivre()) return DVR_E_SIMULTANEAS;
  if ((e = espacoParaComecar()) != 0) return e;
  if (!(it = novoItem(canalId, canal, titulo))) return DVR_E_CHEIO;
  it->ini = time(NULL);
  it->fim = fim;
  r = comecar(it, url, cabs);
  if (r < 0) tirar(it->id);
  if (sujo) gravarIndice();
  return r;
}

int dvr_agendar(const char *canalId, const char *canal, const char *titulo, time_t ini, time_t fim) {
  DvrItem *it;
  int m = dvrn_margem_min(ajustes_dvr_margem()) * 60;
  time_t agora = time(NULL);
  carregar();
  if (!dvr_canal_agendavel(canalId) && !(player_id_canal()[0] && !strcmp(player_id_canal(), canalId)))
    return DVR_E_CANAL;
  if (fim && fim <= agora) return DVR_E_PASSADO;
  if (dvr_achar(canalId, ini)) return DVR_E_JA;
  if (!(it = novoItem(canalId, canal, titulo))) return DVR_E_CHEIO;
  it->ini = ini - m;
  it->fim = fim ? fim + m : 0;
  if (it->ini < agora) it->ini = agora;
  // Guarda o inicio do PROGRAMA (sem margem) em `comecou` enquanto agendada:
  // e por ele que dvr_achar reconhece o mesmo programa.
  it->comecou = ini;
  it->estado = DVR_AGENDADA;
  gravarIndice();
  ultimoPassoS = 0;   // o passo seguinte ja confere se e hora
  return it->id;
}

int dvr_achar(const char *canalId, time_t ini) {
  int i;
  carregar();
  for (i = 0; i < nItens; i++)
    if (!strcmp(itens[i].canalId, canalId ? canalId : "") &&
        (itens[i].estado == DVR_AGENDADA || itens[i].estado == DVR_GRAVANDO) &&
        (itens[i].comecou == ini || (itens[i].estado == DVR_GRAVANDO && itens[i].ini <= ini && (!itens[i].fim || itens[i].fim > ini))))
      return itens[i].id;
  return 0;
}

int dvr_gravando_canal(const char *canalId) {
  int i;
  if (!canalId || !canalId[0]) return 0;
  for (i = 0; i < nItens; i++)
    if (itens[i].estado == DVR_GRAVANDO && !strcmp(itens[i].canalId, canalId)) return itens[i].id;
  return 0;
}

int dvr_parar(int id) {
  DvrFio *f = fioDe(id);
  if (!f) return 0;
  atomic_store(&f->motivo, DVR_M_PESSOA);
  atomic_store(&f->parar, DVR_M_PESSOA);
  ultimoPassoS = 0;
  return 1;
}

int dvr_cancelar(int id) {
  DvrItem *it = porId(id);
  if (!it || it->estado != DVR_AGENDADA) return 0;
  tirar(id);
  gravarIndice();
  return 1;
}

int dvr_apagar(int id) {
  DvrItem *it = porId(id);
  DvrFio *f = fioDe(id);
  if (!it) return 0;
  if (f) {   // gravando: o fio para e o arquivo some quando ele terminar
    f->apagar = 1;
    atomic_store(&f->motivo, DVR_M_PESSOA);
    atomic_store(&f->parar, DVR_M_PESSOA);
  } else if (it->arquivo[0]) {
    char c[1200];
    caminhoArquivo(it->arquivo, c, sizeof c);
    unlink(c);
  }
  tirar(id);
  gravarIndice();
  atualizarBase();
  return 1;
}

static int ordem(const void *a, const void *b) {
  const DvrItem *x = a, *y = b;
  int gx = x->estado == DVR_GRAVANDO ? 0 : x->estado == DVR_AGENDADA ? 1 : 2;
  int gy = y->estado == DVR_GRAVANDO ? 0 : y->estado == DVR_AGENDADA ? 1 : 2;
  if (gx != gy) return gx - gy;
  if (gx == 1) return x->ini < y->ini ? -1 : x->ini > y->ini;
  { time_t tx = x->comecou ? x->comecou : x->ini, ty = y->comecou ? y->comecou : y->ini;
    return tx > ty ? -1 : tx < ty; }
}

int dvr_lista(DvrItem *out, int max) {
  int n;
  carregar();
  n = nItens < max ? nItens : max;
  if (!out || n <= 0) return 0;
  memcpy(out, itens, sizeof *out * (size_t)n);
  qsort(out, (size_t)n, sizeof *out, ordem);
  return n;
}

int dvr_item(int id, DvrItem *out) {
  DvrItem *it = porId(id);
  if (!it) return 0;
  if (out) *out = *it;
  return 1;
}

int dvr_n_gravando(void) {
  int i, n = 0;
  for (i = 0; i < nItens; i++) n += itens[i].estado == DVR_GRAVANDO;
  return n;
}

int dvr_caminho(int id, char *dst, size_t n) {
  DvrItem *it = porId(id);
  if (dst && n) dst[0] = 0;
  if (!it || !it->arquivo[0] || !dst || !n) return 0;
  caminhoArquivo(it->arquivo, dst, n);
  return 1;
}

void dvr_pedir_tocar(int id) { pedidoTocar = id; }
int dvr_tocar_consumir(DvrItem *out, char *url, size_t n) {
  DvrItem *it;
  char c[1200];
  int id = pedidoTocar;
  pedidoTocar = 0;
  if (!id || !(it = porId(id)) || !it->arquivo[0] || it->bytes <= 0) return 0;
  caminhoArquivo(it->arquivo, c, sizeof c);
  if (out) *out = *it;
  snprintf(url, n, "file://%s", c);
  return 1;
}

// Um fio terminou: o item vira PRONTA / PARCIAL / FALHOU e o aviso sai.
static void colher(DvrFio *f) {
  DvrItem *it = porId(f->id);
  int motivo = atomic_load(&f->motivo);
  long long b = atomic_load(&f->bytes);
  pthread_join(f->fio, NULL);
  if (f->apagar || !it) {
    char c[1200];
    snprintf(c, sizeof c, "%s/g%d.%s", f->pasta, f->id, atomic_load(&f->mp4) ? "mp4" : "ts");
    unlink(c);
  } else {
    if (atomic_load(&f->mp4)) snprintf(it->arquivo, sizeof it->arquivo, "g%d.mp4", it->id);
    it->bytes = b;
    it->terminou = time(NULL);
    it->motivo = motivo;
    if (b <= 0) {
      it->estado = DVR_FALHOU;
      if (it->arquivo[0]) { char c[1200]; caminhoArquivo(it->arquivo, c, sizeof c); unlink(c); }
      it->arquivo[0] = 0;
      avisar(ILHA_ERRO, "Gravação falhou: %s", it->titulo[0] ? it->titulo : it->canal);
    } else if (motivo == DVR_M_FIM || motivo == DVR_M_PESSOA) {
      it->estado = DVR_PRONTA;
      avisar(ILHA_OK, "Gravação concluída: %s", it->titulo[0] ? it->titulo : it->canal);
    } else {
      it->estado = DVR_PARCIAL;
      avisar(ILHA_ERRO, "Gravação interrompida: %s", it->titulo[0] ? it->titulo : it->canal);
    }
    sujo = 1;
  }
  memset(f, 0, sizeof *f);
}

void dvr_passo(void) {
  unsigned agoraSeg;
  time_t agora;
  int i;
  if (!carregado) carregar();
  // Fios que terminaram: a cada quadro (barato, so le atomicos).
  for (i = 0; i < DVR_SIMULTANEAS; i++) {
    DvrFio *f = &fios[i];
    if (!f->usado) continue;
    if (atomic_load(&f->acabou)) colher(f);
    else {
      DvrItem *it = porId(f->id);
      if (it) {
        it->bytes = atomic_load(&f->bytes);
        if (atomic_load(&f->mp4)) snprintf(it->arquivo, sizeof it->arquivo, "g%d.mp4", it->id);
      }
    }
  }
  agoraSeg = (unsigned)(agoraS() & 0x7fffffff);
  if (ultimoPassoS && agoraSeg == ultimoPassoS) { if (sujo) gravarIndice(); return; }
  ultimoPassoS = agoraSeg ? agoraSeg : 1;
  agora = time(NULL);
  atualizarBase();
  // A AGENDA: comeca o que chegou a hora; o que passou com o app fechado falha.
  for (i = 0; i < nItens; i++) {
    DvrItem *it = &itens[i];
    char url[NV_MEDIA_URL_MAX], cabs[FONTECAB_MAX * 2];
    int r;
    if (it->estado != DVR_AGENDADA || it->ini > agora) continue;
    if (it->fim && it->fim <= agora) {
      it->estado = DVR_FALHOU; it->motivo = DVR_M_APP_FECHADO; sujo = 1; continue;
    }
    if (!fioLivre()) continue;   // espera uma vaga ate o fim do programa
    if (espacoParaComecar()) {
      it->estado = DVR_FALHOU; it->motivo = DVR_M_ESPACO; sujo = 1;
      avisar(ILHA_ERRO, "Gravação falhou: %s", it->titulo);
      continue;
    }
    if (!resolverUrl(it->canalId, url, sizeof url, cabs, sizeof cabs)) {
      // A lista do guia pode ainda estar carregando: tenta por 2 minutos.
      if (agora - it->ini < 120) { guia_carregar(); continue; }
      it->estado = DVR_FALHOU; it->motivo = DVR_M_SEM_URL; sujo = 1;
      avisar(ILHA_ERRO, "Gravação falhou: %s", it->titulo);
      continue;
    }
    if (xtream_e_id(it->canalId) && xtream_conexoes_limitadas() && player_id_canal()[0] &&
        xtream_e_id(player_id_canal()))
      ilha_avisar("dvr-tela", ILHA_ERRO, "aj_circle-dot",
                  i18n("A conta Xtream permite uma tela só: a gravação pode parar o canal que está tocando"),
                  7000u, 0);
    r = comecar(it, url, cabs);
    memset(url, 0, sizeof url);   // a URL pode ter usuario e senha
    if (r < 0) continue;
  }
  if (sujo) gravarIndice();
}

void dvr_encerrar(void) {
  int i, mudou = 0;
  for (i = 0; i < DVR_SIMULTANEAS; i++) {
    DvrFio *f = &fios[i];
    DvrItem *it;
    if (!f->usado) continue;
    atomic_store(&f->motivo, DVR_M_APP_FECHADO);
    atomic_store(&f->parar, DVR_M_APP_FECHADO);
    it = porId(f->id);
    if (it) {
      it->bytes = atomic_load(&f->bytes);
      it->estado = it->bytes > 0 ? DVR_PARCIAL : DVR_FALHOU;
      it->motivo = DVR_M_APP_FECHADO;
      it->terminou = time(NULL);
      mudou = 1;
    }
    // Sem join: o fio pode estar preso numa conexao; o processo vai sair.
    pthread_detach(f->fio);
    f->usado = 0;
  }
  if (mudou || sujo) gravarIndice();
}
#endif
||||||| 20df29935
=======
#include "dvr.h"
#include "dados.h"
#include "idioma.h"
#include "proxyts.h"
#include "usbsonda.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#if !defined(_WIN32)
#include <arpa/inet.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

// Weak cross-worker hooks so standalone tests link cleanly without full app/ajustes.
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int ajustes_dvr_smb_ativo(void) __attribute__((weak_import));
extern int dados_gravar(const char *, const char *) __attribute__((weak_import));
extern int guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua,
                          char *ref, size_t nr) __attribute__((weak_import));
extern int xtream_url(const char *id, char *url, unsigned n) __attribute__((weak_import));
#elif (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
extern int ajustes_dvr_smb_ativo(void) __attribute__((weak));
extern int dados_gravar(const char *, const char *) __attribute__((weak));
extern int guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua,
                          char *ref, size_t nr) __attribute__((weak));
extern int xtream_url(const char *id, char *url, unsigned n) __attribute__((weak));
#else
extern int ajustes_dvr_smb_ativo(void);
extern int guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua,
                          char *ref, size_t nr);
extern int xtream_url(const char *id, char *url, unsigned n);
#endif

#define DVR_MAX_AG 64
#define DVR_MAX_GRAV 128
#define DVR_ARQ_AGENDA "dvr-agenda.txt"
#define DVR_ARQ_GRAV "dvr-gravacoes.txt"
#define DVR_ARQ_SMB "dvr-smb.txt"
#define DVR_ARQ_SMB_CHAVE "dvr-smb.key"

typedef struct {
  int configurado;
  char host[160];
  char share[128];
  char user[96];
  char pass[160];
} DvrSmbCfg;

#if !defined(_WIN32)
static pthread_mutex_t dvrTrava = PTHREAD_MUTEX_INITIALIZER;
#define DVR_TRAVA() pthread_mutex_lock(&dvrTrava)
#define DVR_DESTRAVA() pthread_mutex_unlock(&dvrTrava)
#else
#define DVR_TRAVA() ((void)0)
#define DVR_DESTRAVA() ((void)0)
#endif

static DvrAgendamento agLista[DVR_MAX_AG];
static int agTotal;
static DvrGravacao gravLista[DVR_MAX_GRAV];
static int gravTotal;
static int carregado;
static char pastaOverride[512];
static char pastaAtual[512];
static DvrSmbCfg smbCfg;
static DvrSmbOps smbOps;
static int temSmbOps;
static int (*resolverFn)(const char *, char *, size_t);
static time_t (*agoraFn)(void);
static time_t ultimoSmbRetry;
static uint32_t idSeq;

typedef struct {
  DvrSmbCfg cfg;
  DvrSmbOps ops;
  int hasOps;
  char id[96];
  char local[512];
} DvrSmbEnvio;
static int smbEnvioAtivo;
static char smbEnvioId[96];

static time_t dvrAgora(void) {
  return agoraFn ? agoraFn() : time(NULL);
}

static int dvrSmbAtivo(void) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(void) = ajustes_dvr_smb_ativo;
  if (fn) return fn() ? 1 : 0;
  return smbCfg.configurado ? 1 : 0;
#else
  return ajustes_dvr_smb_ativo() ? 1 : 0;
#endif
}

static void limparTab(char *dst, size_t n, const char *src) {
  size_t w = 0;
  if (!dst || !n) return;
  if (!src) { dst[0] = 0; return; }
  for (; *src && w + 1 < n; src++) {
    unsigned char c = (unsigned char)*src;
    if (c == '\t' || c == '\n' || c == '\r') dst[w++] = ' ';
    else if (c >= 0x20) dst[w++] = (char)c;
  }
  dst[w] = 0;
}

static const char *baseDados(void) {
  const char *d = dados_dir();
  if (d && d[0]) return d;
  {
    const char *env = getenv("NUVIO_DADOS");
    return (env && env[0]) ? env : ".";
  }
}

static void arqCaminho(const char *nome, char *out, size_t n) {
  snprintf(out, n, "%s/%s", baseDados(), nome);
}

static void criarPastaRec(const char *path) {
#if !defined(_WIN32)
  char tmp[512];
  size_t len, i;
  if (!path || !path[0]) return;
  snprintf(tmp, sizeof tmp, "%s", path);
  len = strlen(tmp);
  while (len > 1 && tmp[len - 1] == '/') tmp[--len] = 0;
  for (i = 1; i < len; i++) {
    if (tmp[i] == '/') {
      tmp[i] = 0;
      mkdir(tmp, 0755);
      tmp[i] = '/';
    }
  }
  mkdir(tmp, 0755);
#else
  (void)path;
#endif
}

// --- Pure C SHA-256 for SMB local credential obfuscation + MAC ---
static uint32_t rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

static void dvrSha256(const uint8_t *msg, size_t len, uint8_t out[32]) {
  static const uint32_t k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
  };
  uint32_t h[8] = {
    0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
    0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
  };
  size_t total = ((len + 9 + 63) / 64) * 64;
  uint8_t *buf = (uint8_t *)calloc(total ? total : 64, 1);
  if (!buf) { memset(out, 0, 32); return; }
  if (len) memcpy(buf, msg, len);
  buf[len] = 0x80;
  {
    uint64_t bits = (uint64_t)len * 8ULL;
    for (int i = 0; i < 8; i++) buf[total - 1 - i] = (uint8_t)(bits >> (i * 8));
  }
  for (size_t off = 0; off < total; off += 64) {
    uint32_t w[64], a, b, c, d, e, f, g, hh;
    for (int i = 0; i < 16; i++) {
      const uint8_t *p = buf + off + i * 4;
      w[i] = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
    }
    for (int i = 16; i < 64; i++) {
      uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = h[0]; b = h[1]; c = h[2]; d = h[3]; e = h[4]; f = h[5]; g = h[6]; hh = h[7];
    for (int i = 0; i < 64; i++) {
      uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
      uint32_t ch = (e & f) ^ ((~e) & g);
      uint32_t t1 = hh + S1 + ch + k[i] + w[i];
      uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t t2 = S0 + maj;
      hh = g; g = f; f = e; e = d + t1;
      d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d;
    h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
  }
  free(buf);
  for (int i = 0; i < 8; i++) {
    out[i * 4 + 0] = (uint8_t)(h[i] >> 24);
    out[i * 4 + 1] = (uint8_t)(h[i] >> 16);
    out[i * 4 + 2] = (uint8_t)(h[i] >> 8);
    out[i * 4 + 3] = (uint8_t)(h[i]);
  }
}

static int smbChaveSecreta(uint8_t key[32]) {
#if defined(_WIN32)
  (void)key;
  return 0;
#else
  char path[640];
  FILE *f;
  size_t n, feitos;
  int fd, erroAbertura, erroLeitura = 0;
  char tmp[700];
  arqCaminho(DVR_ARQ_SMB_CHAVE, path, sizeof path);
  f = fopen(path, "rb");
  if (f) {
    n = fread(key, 1, 32, f);
    erroLeitura = ferror(f);
    fclose(f);
    if (n == 32) {
      chmod(path, 0600);  // repara chaves escritas por builds anteriores desta branch
      return 1;
    }
    if (erroLeitura) return 0;  // erro transitório não pode apagar uma chave talvez boa
    unlink(path);               // EOF curto: arquivo incompleto/corrompido, recria abaixo
  }
  erroAbertura = errno;
  if (erroAbertura != ENOENT) return 0;
  criarPastaRec(baseDados());
  {
    int rnd = open("/dev/urandom", O_RDONLY);
    ssize_t got = rnd >= 0 ? read(rnd, key, 32) : 0;
    if (rnd >= 0) close(rnd);
    if (got != 32) return 0;
  }
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  unlink(tmp);
  fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fd < 0) {
    if (errno != EEXIST) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    n = fread(key, 1, 32, f);
    fclose(f);
    return n == 32;
  }
  feitos = 0;
  while (feitos < 32) {
    ssize_t w = write(fd, key + feitos, 32 - feitos);
    if (w < 0 && errno == EINTR) continue;
    if (w <= 0) break;
    feitos += (size_t)w;
  }
  if (close(fd) != 0) feitos = 0;
  if (feitos != 32 || rename(tmp, path) != 0) {
    unlink(tmp);
    return 0;
  }
  return 1;
#endif
}

static void smbKeystream(const uint8_t key[32], const uint8_t nonce[8], uint32_t blk, uint8_t out[32]) {
  uint8_t in[44];
  memcpy(in, key, 32);
  memcpy(in + 32, nonce, 8);
  in[40] = (uint8_t)(blk >> 24);
  in[41] = (uint8_t)(blk >> 16);
  in[42] = (uint8_t)(blk >> 8);
  in[43] = (uint8_t)blk;
  dvrSha256(in, sizeof in, out);
}

static void hexEnc(const uint8_t *in, size_t n, char *out, size_t nout) {
  static const char hx[] = "0123456789abcdef";
  size_t w = 0;
  for (size_t i = 0; i < n && w + 2 < nout; i++) {
    out[w++] = hx[(in[i] >> 4) & 0xF];
    out[w++] = hx[in[i] & 0xF];
  }
  if (nout) out[w] = 0;
}

static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static int hexDec(const char *s, uint8_t *out, size_t maxOut, size_t *outN) {
  size_t sl = strlen(s);
  if ((sl & 1u) != 0 || sl / 2 > maxOut) return 0;
  for (size_t i = 0; i < sl / 2; i++) {
    int a = hexVal(s[i * 2]), b = hexVal(s[i * 2 + 1]);
    if (a < 0 || b < 0) return 0;
    out[i] = (uint8_t)((a << 4) | b);
  }
  *outN = sl / 2;
  return 1;
}

static void smbMac(const uint8_t key[32], const uint8_t nonce[8], const DvrSmbCfg *cfg,
                   const uint8_t *cipher, size_t clen, uint8_t macOut[16]) {
  uint8_t dig[32];
  size_t mcap = 64 + strlen(cfg->host) + strlen(cfg->share) + strlen(cfg->user) + clen + 8;
  uint8_t *buf = (uint8_t *)malloc(mcap);
  size_t pos = 0;
  if (!buf) { memset(macOut, 0, 16); return; }
  memcpy(buf + pos, key, 32); pos += 32;
  memcpy(buf + pos, nonce, 8); pos += 8;
  pos += (size_t)snprintf((char *)buf + pos, mcap - pos, "%s|%s|%s|", cfg->host, cfg->share, cfg->user);
  if (clen) { memcpy(buf + pos, cipher, clen); pos += clen; }
  dvrSha256(buf, pos, dig);
  free(buf);
  memcpy(macOut, dig, 16);
}

static int salvarSmb(void) {
  char path[640];
  FILE *f;
  arqCaminho(DVR_ARQ_SMB, path, sizeof path);
  criarPastaRec(baseDados());
  if (!smbCfg.configurado) {
    return remove(path) == 0 || errno == ENOENT;
  }
  uint8_t key[32], nonce[8], cipher[160], mac[16];
  size_t plen = strlen(smbCfg.pass);
  char hNonce[20], hCipher[328], hMac[36];
  if (!smbChaveSecreta(key)) return 0;
#if !defined(_WIN32)
  int fd = open("/dev/urandom", O_RDONLY);
  ssize_t got = fd >= 0 ? read(fd, nonce, sizeof nonce) : 0;
  if (fd >= 0) close(fd);
  if (got != (ssize_t)sizeof nonce) {
#endif
    uint64_t seed = (uint64_t)time(NULL) ^ ((uint64_t)(uintptr_t)&smbCfg << 13) ^ (++idSeq);
    for (int i = 0; i < 8; i++) nonce[i] = (uint8_t)((seed >> (i * 8)) ^ (i * 37));
#if !defined(_WIN32)
  }
#endif
  if (plen >= sizeof cipher) plen = sizeof cipher - 1;
  for (size_t off = 0; off < plen; off += 32) {
    uint8_t ks[32];
    smbKeystream(key, nonce, (uint32_t)(off / 32), ks);
    for (size_t j = 0; j < 32 && off + j < plen; j++)
      cipher[off + j] = (uint8_t)smbCfg.pass[off + j] ^ ks[j];
  }
  smbMac(key, nonce, &smbCfg, cipher, plen, mac);
  hexEnc(nonce, sizeof nonce, hNonce, sizeof hNonce);
  hexEnc(cipher, plen, hCipher, sizeof hCipher);
  hexEnc(mac, sizeof mac, hMac, sizeof hMac);
  char tmp[720];
#if !defined(_WIN32)
  snprintf(tmp, sizeof tmp, "%s.tmp.%ld", path, (long)getpid());
  unlink(tmp);
  int fdOut = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fdOut < 0) return 0;
  f = fdopen(fdOut, "w");
  if (!f) {
    close(fdOut);
    unlink(tmp);
    return 0;
  }
#else
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  f = fopen(tmp, "w");
  if (!f) return 0;
#endif
  int ok = fprintf(f, "%s\t%s\t%s\tnvsmb1:%s:%s:%s\n", smbCfg.host, smbCfg.share, smbCfg.user, hNonce, hCipher, hMac) >= 0;
  if (fclose(f) != 0) ok = 0;
  if (ok && rename(tmp, path) != 0) ok = 0;
  if (!ok) unlink(tmp);
  return ok;
}

static void carregarSmb(void) {
  char path[640], linha[1200];
  FILE *f;
  int macOk = 0;
  memset(&smbCfg, 0, sizeof smbCfg);
  arqCaminho(DVR_ARQ_SMB, path, sizeof path);
  f = fopen(path, "r");
  if (!f) return;
  if (fgets(linha, sizeof linha, f)) {
    char *p = linha, *t1, *t2, *t3, *nl;
    nl = strpbrk(p, "\r\n"); if (nl) *nl = 0;
    t1 = strchr(p, '\t');
    t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    if (t1 && t2 && t3) {
      *t1 = 0; *t2 = 0; *t3 = 0;
      snprintf(smbCfg.host, sizeof smbCfg.host, "%.159s", p);
      snprintf(smbCfg.share, sizeof smbCfg.share, "%.127s", t1 + 1);
      snprintf(smbCfg.user, sizeof smbCfg.user, "%.95s", t2 + 1);
      const char *enc = t3 + 1;
      if (!strncmp(enc, "nvsmb1:", 7)) {
        char copy[700];
        snprintf(copy, sizeof copy, "%s", enc + 7);
        char *c1 = strchr(copy, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
        if (c1 && c2) {
          uint8_t nonce[8], cipher[160], macEsp[16], macGot[16], key[32];
          size_t nn = 0, nc = 0, nm = 0;
          *c1 = 0; *c2 = 0;
          if (hexDec(copy, nonce, sizeof nonce, &nn) && nn == 8 &&
              hexDec(c1 + 1, cipher, sizeof cipher, &nc) &&
              hexDec(c2 + 1, macGot, sizeof macGot, &nm) && nm == 16) {
            if (smbChaveSecreta(key)) {
              smbMac(key, nonce, &smbCfg, cipher, nc, macEsp);
              if (memcmp(macEsp, macGot, 16) == 0) {
                for (size_t off = 0; off < nc; off += 32) {
                  uint8_t ks[32];
                  smbKeystream(key, nonce, (uint32_t)(off / 32), ks);
                  for (size_t j = 0; j < 32 && off + j < nc; j++)
                    smbCfg.pass[off + j] = (char)(cipher[off + j] ^ ks[j]);
                }
                smbCfg.pass[nc] = 0;
                smbCfg.configurado = (smbCfg.host[0] && smbCfg.share[0]) ? 1 : 0;
                macOk = 1;
              }
            }
          }
        }
      }
    }
  }
  if (!macOk) memset(&smbCfg, 0, sizeof smbCfg);
  fclose(f);
}

// Sem dados.c ligado (testes unitários pequenos), ainda assim nunca abrimos o
// arquivo bom com O_TRUNC: o conteúdo inteiro vai a um temporário irmão e só o
// rename substitui o estado anterior. No app real dados_gravar faz esse commit.
static int gravarLocalAtomico(const char *nome, const char *texto) {
#if defined(_WIN32)
  (void)nome; (void)texto;
  return 0;
#else
  char path[640], tmp[656];
  arqCaminho(nome, path, sizeof path);
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "w");
  if (!f) return 0;
  size_t n = strlen(texto);
  int ok = fwrite(texto, 1, n, f) == n && fflush(f) == 0;
#if !defined(__EMSCRIPTEN__)
  if (ok) ok = fsync(fileno(f)) == 0;
#endif
  if (fclose(f) != 0) ok = 0;
  if (ok && rename(tmp, path) != 0) ok = 0;
  if (!ok) unlink(tmp);
  return ok;
#endif
}

static int gravarEstadoTexto(const char *nome, const char *texto) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(const char *, const char *) = dados_gravar;
  if (fn && fn(nome, texto)) return 1;
#endif
  return gravarLocalAtomico(nome, texto);
}

static void salvarAgenda(void) {
  size_t cap = (size_t)DVR_MAX_AG * (sizeof(DvrAgendamento) + 64) + 1, usada = 0;
  char *texto = malloc(cap);
  if (!texto) return;
  texto[0] = 0;
  criarPastaRec(baseDados());
  for (int i = 0; i < agTotal; i++) {
    const DvrAgendamento *a = &agLista[i];
    if (a->estado == DVR_AG_CANCELADO) continue;
    int escrito = snprintf(texto + usada, cap - usada, "%s\t%s\t%s\t%lld\t%lld\t%d\t%d\t%s\n",
                           a->canalId, a->canalNome, a->titulo,
                           (long long)a->ini, (long long)a->fim,
                           a->manterN, a->estado, a->arquivo);
    if (escrito < 0 || (size_t)escrito >= cap - usada) { usada = cap; break; }
    usada += (size_t)escrito;
  }
  if (usada < cap) gravarEstadoTexto(DVR_ARQ_AGENDA, texto);
  free(texto);
}

static void salvarGravacoes(void) {
  size_t cap = (size_t)DVR_MAX_GRAV * (sizeof(DvrGravacao) + 64) + 1, usada = 0;
  char *texto = malloc(cap);
  if (!texto) return;
  texto[0] = 0;
  criarPastaRec(baseDados());
  for (int i = 0; i < gravTotal; i++) {
    const DvrGravacao *g = &gravLista[i];
    if (g->smbEstado == DVR_SMB_REMOVIDO && !g->arquivoLocal[0] && !g->caminhoSmb[0]) continue;
    int escrito = snprintf(texto + usada, cap - usada,
                           "%s\t%s\t%s\t%s\t%s\t%s\t%lld\t%lld\t%llu\t%d\t%d\t%d\n",
                           g->id, g->canalId, g->canalNome, g->titulo, g->arquivoLocal, g->caminhoSmb,
                           (long long)g->ini, (long long)g->fim, g->bytes,
                           g->manterN, g->smbEstado, g->smbTentativas);
    if (escrito < 0 || (size_t)escrito >= cap - usada) { usada = cap; break; }
    usada += (size_t)escrito;
  }
  if (usada < cap) gravarEstadoTexto(DVR_ARQ_GRAV, texto);
  free(texto);
}

static int dividirCampos(char *linha, char **out, int max) {
  int n = 0;
  char *p = linha;
  while (n < max) {
    out[n++] = p;
    char *tab = strchr(p, '\t');
    if (!tab) break;
    *tab = 0;
    p = tab + 1;
  }
  return n;
}

static void carregarDados(void) {
  char path[640], linha[2048];
  FILE *f;
  if (carregado) return;
  carregado = 1;
  agTotal = 0;
  gravTotal = 0;
  carregarSmb();
  arqCaminho(DVR_ARQ_AGENDA, path, sizeof path);
  f = fopen(path, "r");
  if (f) {
    while (agTotal < DVR_MAX_AG && fgets(linha, sizeof linha, f)) {
      char *nl = strpbrk(linha, "\r\n"); if (nl) *nl = 0;
      char *c[8];
      int campos = dividirCampos(linha, c, 8);
      if (campos >= 7) {
        DvrAgendamento *a = &agLista[agTotal++];
        memset(a, 0, sizeof *a);
        snprintf(a->canalId, sizeof a->canalId, "%s", c[0]);
        snprintf(a->canalNome, sizeof a->canalNome, "%s", c[1]);
        snprintf(a->titulo, sizeof a->titulo, "%s", c[2]);
        a->ini = (time_t)atoll(c[3]);
        a->fim = (time_t)atoll(c[4]);
        a->manterN = atoi(c[5]);
        a->estado = atoi(c[6]);
        if (a->estado == DVR_AG_GRAVANDO) a->estado = DVR_AG_PENDENTE; // recovered after restart
        if (campos >= 8) snprintf(a->arquivo, sizeof a->arquivo, "%s", c[7]);
      }
    }
    fclose(f);
  }
  arqCaminho(DVR_ARQ_GRAV, path, sizeof path);
  f = fopen(path, "r");
  if (f) {
    while (gravTotal < DVR_MAX_GRAV && fgets(linha, sizeof linha, f)) {
      char *nl = strpbrk(linha, "\r\n"); if (nl) *nl = 0;
      char *c[12];
      if (dividirCampos(linha, c, 12) >= 12) {
        DvrGravacao *g = &gravLista[gravTotal++];
        memset(g, 0, sizeof *g);
        snprintf(g->id, sizeof g->id, "%s", c[0]);
        snprintf(g->canalId, sizeof g->canalId, "%s", c[1]);
        snprintf(g->canalNome, sizeof g->canalNome, "%s", c[2]);
        snprintf(g->titulo, sizeof g->titulo, "%s", c[3]);
        snprintf(g->arquivoLocal, sizeof g->arquivoLocal, "%s", c[4]);
        snprintf(g->caminhoSmb, sizeof g->caminhoSmb, "%s", c[5]);
        g->ini = (time_t)atoll(c[6]);
        g->fim = (time_t)atoll(c[7]);
        g->bytes = strtoull(c[8], NULL, 10);
        g->manterN = atoi(c[9]);
        g->smbEstado = atoi(c[10]);
        g->smbTentativas = atoi(c[11]);
      }
    }
    fclose(f);
  }
}

void dvr_reiniciar_estado(void) {
  DVR_TRAVA();
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].slotId > 0) proxyts_dvr_parar(agLista[i].slotId);
  }
  agTotal = 0;
  gravTotal = 0;
  carregado = 0;
  memset(&smbCfg, 0, sizeof smbCfg);
  memset(&smbOps, 0, sizeof smbOps);
  temSmbOps = 0;
  pastaOverride[0] = 0;
  pastaAtual[0] = 0;
  resolverFn = NULL;
  agoraFn = NULL;
  ultimoSmbRetry = 0;
  DVR_DESTRAVA();
}

int dvr_suportado(char *motivo, size_t n) {
  const char *msg = "";
  int sup = 1;
#if defined(NV_WEBOS)
  sup = 0;
  msg = i18n("Nesta TV, o webOS não permite gravar em disco nem enviar gravações pela rede.");
#elif defined(NV_TPK)
  sup = 0;
  msg = i18n("Nesta TV, o Tizen não permite gravar em disco nem enviar gravações pela rede.");
#elif defined(__EMSCRIPTEN__) || defined(_WIN32)
  sup = 0;
  msg = i18n("DVR agendado e espelhamento SMB não estão disponíveis nesta plataforma.");
#endif
  if (motivo && n) snprintf(motivo, n, "%s", msg);
  return sup;
}

void dvr_definir_pasta(const char *pasta) {
  DVR_TRAVA();
  snprintf(pastaOverride, sizeof pastaOverride, "%s", pasta ? pasta : "");
  DVR_DESTRAVA();
}

const char *dvr_pasta(void) {
  DVR_TRAVA();
  if (pastaOverride[0]) {
    snprintf(pastaAtual, sizeof pastaAtual, "%s", pastaOverride);
  } else {
    snprintf(pastaAtual, sizeof pastaAtual, "%s/dvr", baseDados());
  }
  DVR_DESTRAVA();
  return pastaAtual;
}

void dvr_definir_resolvedor(int (*resolver)(const char *canalId, char *url, size_t nurl)) {
  DVR_TRAVA();
  resolverFn = resolver;
  DVR_DESTRAVA();
}

void dvr_definir_agora(time_t (*fn)(void)) {
  DVR_TRAVA();
  agoraFn = fn;
  DVR_DESTRAVA();
}

void dvr_smb_definir_ops(const DvrSmbOps *ops) {
  DVR_TRAVA();
  if (ops) {
    smbOps = *ops;
    temSmbOps = 1;
  } else {
    memset(&smbOps, 0, sizeof smbOps);
    temSmbOps = 0;
  }
  DVR_DESTRAVA();
}

int dvr_agendar(const char *canalId, const char *canalNome, const char *titulo,
                time_t ini, time_t fim, int manterN) {
  if (!dvr_suportado(NULL, 0)) return 0;
  if (!canalId || !canalId[0] || fim <= ini) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (!strcmp(agLista[i].canalId, canalId) && agLista[i].ini == ini) {
      limparTab(agLista[i].canalNome, sizeof agLista[i].canalNome, canalNome);
      limparTab(agLista[i].titulo, sizeof agLista[i].titulo, titulo);
      agLista[i].fim = fim;
      agLista[i].manterN = manterN > 0 ? manterN : 0;
      if (agLista[i].estado == DVR_AG_CANCELADO || agLista[i].estado == DVR_AG_CONCLUIDO ||
          agLista[i].estado == DVR_AG_ERRO) {
        agLista[i].estado = DVR_AG_PENDENTE;
        agLista[i].slotId = 0;
        agLista[i].arquivo[0] = 0;
        agLista[i].erroMsg[0] = 0;
      }
      salvarAgenda();
      DVR_DESTRAVA();
      return 1;
    }
  }
  if (agTotal >= DVR_MAX_AG) {
    for (int i = 0; i < agTotal; i++) {
      if (agLista[i].estado == DVR_AG_CANCELADO || agLista[i].estado == DVR_AG_CONCLUIDO ||
          agLista[i].estado == DVR_AG_ERRO) {
        memmove(&agLista[i], &agLista[i + 1], (size_t)(agTotal - 1 - i) * sizeof agLista[0]);
        agTotal--;
        break;
      }
    }
  }
  if (agTotal >= DVR_MAX_AG) { DVR_DESTRAVA(); return 0; }
  {
    DvrAgendamento *a = &agLista[agTotal++];
    memset(a, 0, sizeof *a);
    limparTab(a->canalId, sizeof a->canalId, canalId);
    limparTab(a->canalNome, sizeof a->canalNome, canalNome && canalNome[0] ? canalNome : canalId);
    limparTab(a->titulo, sizeof a->titulo, titulo ? titulo : "");
    a->ini = ini;
    a->fim = fim;
    a->manterN = manterN > 0 ? manterN : 0;
    a->estado = DVR_AG_PENDENTE;
  }
  salvarAgenda();
  DVR_DESTRAVA();
  return 1;
}

static void normalizarShare(const char *src, char *dst, size_t n) {
  const char *p = src ? src : "";
  while (*p == '/' || *p == '\\') p++;
  limparTab(dst, n, p);
  for (char *q = dst; *q; q++) if (*q == '\\') *q = '/';
  size_t l = strlen(dst);
  while (l > 0 && dst[l - 1] == '/') dst[--l] = 0;
}

int dvr_smb_configurar(const char *host, const char *share, const char *user, const char *pass) {
  char h[160], s[128], u[96], pw[160];
  if (!dvr_suportado(NULL, 0)) return 0;
  if (!host || !host[0] || !share || !share[0]) return 0;
  limparTab(h, sizeof h, host);
  normalizarShare(share, s, sizeof s);
  limparTab(u, sizeof u, user ? user : "");
  snprintf(pw, sizeof pw, "%s", pass ? pass : "");
  if (!h[0] || !s[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  DvrSmbCfg antes = smbCfg;
  smbCfg.configurado = 1;
  snprintf(smbCfg.host, sizeof smbCfg.host, "%s", h);
  snprintf(smbCfg.share, sizeof smbCfg.share, "%s", s);
  snprintf(smbCfg.user, sizeof smbCfg.user, "%s", u);
  snprintf(smbCfg.pass, sizeof smbCfg.pass, "%s", pw);
  int ok = salvarSmb();
  if (!ok) smbCfg = antes;
  DVR_DESTRAVA();
  return ok;
}

int dvr_smb_definir_campo(int campo, const char *val) {
  if (!dvr_suportado(NULL, 0) || campo < 0 || campo > 3) return 0;
  const char *v = val ? val : "";
  DVR_TRAVA();
  carregarDados();
  DvrSmbCfg antes = smbCfg;
  if (campo == 0) limparTab(smbCfg.host, sizeof smbCfg.host, v);
  else if (campo == 1) normalizarShare(v, smbCfg.share, sizeof smbCfg.share);
  else if (campo == 2) limparTab(smbCfg.user, sizeof smbCfg.user, v);
  else snprintf(smbCfg.pass, sizeof smbCfg.pass, "%s", v);
  smbCfg.configurado = (smbCfg.host[0] && smbCfg.share[0]) ? 1 : 0;
  int ok = salvarSmb();
  if (!ok) smbCfg = antes;
  DVR_DESTRAVA();
  return ok;
}

int dvr_smb_info(char *host, size_t nhost, char *share, size_t nshare,
                 char *user, size_t nuser, int *temPass) {
  int ok;
  DVR_TRAVA();
  carregarDados();
  ok = smbCfg.configurado;
  if (host && nhost) snprintf(host, nhost, "%s", smbCfg.host);
  if (share && nshare) snprintf(share, nshare, "%s", smbCfg.share);
  if (user && nuser) snprintf(user, nuser, "%s", smbCfg.user);
  if (temPass) *temPass = smbCfg.pass[0] != 0;
  DVR_DESTRAVA();
  return ok;
}

int dvr_smb_limpar(void) {
  DVR_TRAVA();
  carregarDados();
  memset(&smbCfg, 0, sizeof smbCfg);
  salvarSmb();
  DVR_DESTRAVA();
  return 1;
}

static int hostEhLocal(const DvrSmbCfg *c, char *dirOut, size_t nout) {
  if (!c->host[0]) return 0;
  if (!strcmp(c->host, "local")) {
    snprintf(dirOut, nout, "/%s", c->share);
    return 1;
  }
  if (c->host[0] == '/') {
    if (c->share[0]) snprintf(dirOut, nout, "%s/%s", c->host, c->share);
    else snprintf(dirOut, nout, "%s", c->host);
    return 1;
  }
  return 0;
}

static void parseHostPorta(const char *in, char *host, size_t nh, char *porta, size_t np) {
  const char *colon;
  snprintf(porta, np, "445");
  if (!in) { if (nh) host[0] = 0; return; }
  if (in[0] == '[') {
    const char *rb = strchr(in, ']');
    if (rb) {
      size_t hl = (size_t)(rb - (in + 1));
      if (hl >= nh) hl = nh - 1;
      memcpy(host, in + 1, hl); host[hl] = 0;
      if (rb[1] == ':' && rb[2]) snprintf(porta, np, "%s", rb + 2);
      return;
    }
  }
  colon = strrchr(in, ':');
  if (colon && colon[1] && !strchr(in, ']')) {
    size_t hl = (size_t)(colon - in);
    if (hl >= nh) hl = nh - 1;
    memcpy(host, in, hl); host[hl] = 0;
    snprintf(porta, np, "%s", colon + 1);
  } else {
    snprintf(host, nh, "%s", in);
  }
}

#if !defined(_WIN32)
// Sends a canonical SMB2 Negotiate request over TCP and validates SMB1/SMB2 reply banner.
static int smbTcpNegociar(const char *hostRaw, int timeoutMs, char *errMsg, size_t nerr) {
  char host[160], porta[16];
  struct addrinfo hints, *res = NULL, *rp;
  int sock = -1, rc, err = 0;
  static const uint8_t req[106] = {
    0x00, 0x00, 0x00, 0x66, // NetBIOS session length = 102 bytes (64 hdr + 38 neg)
    // SMB2 Header (64 bytes)
    0xFE, 'S', 'M', 'B', 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
    // SMB2 Negotiate Request (StructureSize=36, DialectCount=1, SecurityMode=1)
    0x24, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x4E, 0x55, 0x56, 0x49, 0x4F, 0x44, 0x56, 0x52, 0x01, 0x02, 0x03, 0x04,
    0x05, 0x06, 0x07, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x02, 0x02 // Dialect SMB 2.0.2
  };
  uint8_t rsp[256];
  struct pollfd pfd;
  ssize_t nr;
  parseHostPorta(hostRaw, host, sizeof host, porta, sizeof porta);
  memset(&hints, 0, sizeof hints);
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_family = AF_UNSPEC;
  rc = getaddrinfo(host, porta, &hints, &res);
  if (rc != 0 || !res) {
    snprintf(errMsg, nerr, i18n("Endereço SMB não encontrado: %s"), hostRaw);
    return 0;
  }
  for (rp = res; rp; rp = rp->ai_next) {
    sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sock < 0) continue;
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags >= 0) fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    rc = connect(sock, rp->ai_addr, rp->ai_addrlen);
    if (rc < 0 && errno != EINPROGRESS) { close(sock); sock = -1; continue; }
    if (rc < 0) {
      pfd.fd = sock; pfd.events = POLLOUT; pfd.revents = 0;
      if (poll(&pfd, 1, timeoutMs) <= 0) { close(sock); sock = -1; err = ETIMEDOUT; continue; }
      socklen_t el = sizeof err;
      if (getsockopt(sock, SOL_SOCKET, SO_ERROR, &err, &el) != 0 || err != 0) {
        close(sock); sock = -1; continue;
      }
    }
    break;
  }
  freeaddrinfo(res);
  if (sock < 0) {
    if (err == ETIMEDOUT) snprintf(errMsg, nerr, i18n("Tempo esgotado ao conectar no servidor SMB %s"), hostRaw);
    else snprintf(errMsg, nerr, i18n("Não foi possível conectar ao servidor SMB em %s"), hostRaw);
    return 0;
  }
  if (send(sock, req, sizeof req, 0) != (ssize_t)sizeof req) {
    close(sock);
    snprintf(errMsg, nerr, i18n("Falha ao enviar handshake SMB para %s"), hostRaw);
    return 0;
  }
  pfd.fd = sock; pfd.events = POLLIN; pfd.revents = 0;
  if (poll(&pfd, 1, timeoutMs) <= 0) {
    close(sock);
    snprintf(errMsg, nerr, i18n("Servidor SMB não respondeu em %s"), hostRaw);
    return 0;
  }
  nr = recv(sock, rsp, sizeof rsp, 0);
  close(sock);
  if (nr < 8 || (memcmp(rsp + 4, "\xFE" "SMB", 4) != 0 && memcmp(rsp + 4, "\xFF" "SMB", 4) != 0)) {
    snprintf(errMsg, nerr, i18n("Resposta inválida do servidor SMB em %s"), hostRaw);
    return 0;
  }
  return 1;
}

typedef size_t (*CurlReadFn)(char *, size_t, size_t, void *);
typedef size_t (*CurlWriteFn)(char *, size_t, size_t, void *);
typedef struct {
  void *(*init)(void);
  int (*setopt)(void *, int, ...);
  int (*perform)(void *);
  void (*cleanup)(void *);
  void *(*slist_append)(void *, const char *);
  void (*slist_free)(void *);
} DvrCurl;

static int dvrCurlCarregar(DvrCurl *c) {
  static const char *const libs[] = {
    "libcurl.so.5", "libcurl.so.4", "libcurl.so", "libcurl.dylib", NULL
  };
  void *h = NULL;
  for (int i = 0; libs[i] && !h; i++) h = dlopen(libs[i], RTLD_NOW);
  if (!h) return 0;
  c->init = (void *(*)(void))dlsym(h, "curl_easy_init");
  c->setopt = (int (*)(void *, int, ...))dlsym(h, "curl_easy_setopt");
  c->perform = (int (*)(void *))dlsym(h, "curl_easy_perform");
  c->cleanup = (void (*)(void *))dlsym(h, "curl_easy_cleanup");
  c->slist_append = (void *(*)(void *, const char *))dlsym(h, "curl_slist_append");
  c->slist_free = (void (*)(void *))dlsym(h, "curl_slist_free_all");
  return c->init && c->setopt && c->perform && c->cleanup;
}

static size_t curlLerArq(char *ptr, size_t size, size_t nmemb, void *userdata) {
  return fread(ptr, size, nmemb, (FILE *)userdata);
}
static size_t curlDescCb(char *ptr, size_t size, size_t nmemb, void *userdata) {
  (void)ptr; (void)userdata; return size * nmemb;
}

static int curlEnviarSmb(const DvrSmbCfg *cfg, const char *localPath, const char *remoteName,
                         char *remoteOut, size_t nout, char *err, size_t nerr) {
  DvrCurl c;
  void *eh;
  FILE *fp;
  struct stat st;
  char url[768];
  int rc;
  if (!dvrCurlCarregar(&c)) {
    snprintf(err, nerr, "%s", i18n("Biblioteca SMB/curl indisponível neste dispositivo"));
    return 0;
  }
  if (stat(localPath, &st) != 0) {
    snprintf(err, nerr, "%s", i18n("Arquivo local de gravação não encontrado"));
    return 0;
  }
  fp = fopen(localPath, "rb");
  if (!fp) {
    snprintf(err, nerr, "%s", i18n("Falha ao abrir arquivo local para envio SMB"));
    return 0;
  }
  snprintf(url, sizeof url, "smb://%s/%s/%s", cfg->host, cfg->share, remoteName);
  eh = c.init();
  if (!eh) { fclose(fp); return 0; }
  c.setopt(eh, 10002 /* CURLOPT_URL */, url);
  if (cfg->user[0]) c.setopt(eh, 10173 /* CURLOPT_USERNAME */, cfg->user);
  if (cfg->pass[0]) c.setopt(eh, 10174 /* CURLOPT_PASSWORD */, cfg->pass);
  c.setopt(eh, 46 /* CURLOPT_UPLOAD */, 1L);
  c.setopt(eh, 20012 /* CURLOPT_READFUNCTION */, (CurlReadFn)curlLerArq);
  c.setopt(eh, 10009 /* CURLOPT_READDATA */, fp);
  c.setopt(eh, 30115 /* CURLOPT_INFILESIZE_LARGE */, (long long)st.st_size);
  c.setopt(eh, 78 /* CURLOPT_CONNECTTIMEOUT */, 5L);
  c.setopt(eh, 13 /* CURLOPT_TIMEOUT */, 120L);
  rc = c.perform(eh);
  c.cleanup(eh);
  fclose(fp);
  if (rc != 0) {
    snprintf(err, nerr, i18n("Falha no envio SMB (código %d)"), rc);
    return 0;
  }
  snprintf(remoteOut, nout, "%s", url);
  return 1;
}

static int curlApagarSmb(const DvrSmbCfg *cfg, const char *remoteName, char *err, size_t nerr) {
  DvrCurl c;
  void *eh, *slist = NULL;
  char url[768], cmd[512];
  int rc;
  if (!dvrCurlCarregar(&c)) {
    snprintf(err, nerr, "%s", i18n("Biblioteca SMB/curl indisponível neste dispositivo"));
    return 0;
  }
  snprintf(url, sizeof url, "smb://%s/%s/", cfg->host, cfg->share);
  snprintf(cmd, sizeof cmd, "DELE %s", remoteName);
  eh = c.init();
  if (!eh) return 0;
  if (c.slist_append) slist = c.slist_append(NULL, cmd);
  c.setopt(eh, 10002 /* CURLOPT_URL */, url);
  if (cfg->user[0]) c.setopt(eh, 10173 /* CURLOPT_USERNAME */, cfg->user);
  if (cfg->pass[0]) c.setopt(eh, 10174 /* CURLOPT_PASSWORD */, cfg->pass);
  if (slist) c.setopt(eh, 10028 /* CURLOPT_QUOTE */, slist);
  c.setopt(eh, 44 /* CURLOPT_NOBODY */, 1L);
  c.setopt(eh, 20011 /* CURLOPT_WRITEFUNCTION */, (CurlWriteFn)curlDescCb);
  c.setopt(eh, 78 /* CURLOPT_CONNECTTIMEOUT */, 4L);
  c.setopt(eh, 13 /* CURLOPT_TIMEOUT */, 15L);
  rc = c.perform(eh);
  c.cleanup(eh);
  if (slist && c.slist_free) c.slist_free(slist);
  if (rc != 0) {
    snprintf(err, nerr, i18n("Falha ao remover cópia SMB (código %d)"), rc);
    return 0;
  }
  return 1;
}
#endif

static int copiaLocal(const char *src, const char *dstDir, const char *name,
                      char *dstOut, size_t ndst, char *err, size_t nerr) {
  char tmpPath[768], finalPath[768];
  FILE *fi, *fo;
  uint8_t buf[32768];
  size_t r;
  criarPastaRec(dstDir);
  snprintf(tmpPath, sizeof tmpPath, "%s/.%s.tmp", dstDir, name);
  snprintf(finalPath, sizeof finalPath, "%s/%s", dstDir, name);
  fi = fopen(src, "rb");
  if (!fi) {
    snprintf(err, nerr, "%s", i18n("Arquivo local de gravação indisponível"));
    return 0;
  }
  fo = fopen(tmpPath, "wb");
  if (!fo) {
    fclose(fi);
    snprintf(err, nerr, i18n("Sem permissão de escrita no compartilhamento SMB %s"), dstDir);
    return 0;
  }
  while ((r = fread(buf, 1, sizeof buf, fi)) > 0) {
    if (fwrite(buf, 1, r, fo) != r) {
      fclose(fi); fclose(fo); remove(tmpPath);
      snprintf(err, nerr, "%s", i18n("Erro de E/S ao espelhar gravação no SMB"));
      return 0;
    }
  }
  fclose(fi);
  if (fclose(fo) != 0 || rename(tmpPath, finalPath) != 0) {
    remove(tmpPath);
    snprintf(err, nerr, "%s", i18n("Não foi possível finalizar arquivo no SMB"));
    return 0;
  }
  snprintf(dstOut, ndst, "%s", finalPath);
  return 1;
}

int dvr_smb_testar(char *msg, size_t n) {
  DvrSmbCfg cfg;
  DvrSmbOps ops;
  int hasOps;
  char motivo[160], localDir[512];
  if (!dvr_suportado(motivo, sizeof motivo)) {
    if (msg && n) snprintf(msg, n, "%s", motivo);
    return 0;
  }
  DVR_TRAVA();
  carregarDados();
  cfg = smbCfg;
  ops = smbOps;
  hasOps = temSmbOps;
  DVR_DESTRAVA();
  if (!cfg.configurado || !cfg.host[0] || !cfg.share[0]) {
    if (msg && n) snprintf(msg, n, "%s", i18n("Configure o servidor e o compartilhamento SMB antes de testar."));
    return 0;
  }
  if (hasOps && ops.testar) {
    return ops.testar(cfg.host, cfg.share, cfg.user, cfg.pass, msg, n);
  }
  if (hostEhLocal(&cfg, localDir, sizeof localDir)) {
    char probe[640];
    FILE *fp;
    criarPastaRec(localDir);
    snprintf(probe, sizeof probe, "%s/.nv_smb_probe", localDir);
    fp = fopen(probe, "wb");
    if (!fp) {
      if (msg && n) snprintf(msg, n, i18n("Pasta SMB sem permissão de gravação: %s"), localDir);
      return 0;
    }
    fclose(fp);
    remove(probe);
    if (msg && n) snprintf(msg, n, i18n("Compartilhamento SMB acessível em %s"), localDir);
    return 1;
  }
#if !defined(_WIN32)
  {
    char err[160] = "";
    if (!smbTcpNegociar(cfg.host, 2500, err, sizeof err)) {
      if (msg && n) snprintf(msg, n, "%s", err);
      return 0;
    }
    if (msg && n) snprintf(msg, n, i18n("Servidor SMB acessível em %s/%s"), cfg.host, cfg.share);
    return 1;
  }
#else
  if (msg && n) snprintf(msg, n, "%s", i18n("Teste de conexão SMB não suportado nesta plataforma"));
  return 0;
#endif
}

static const char *nomeBase(const char *path) {
  const char *s = path ? strrchr(path, '/') : NULL;
  return s ? s + 1 : (path ? path : "");
}

static int smbEnviarArquivo(const DvrSmbCfg *cfg, const DvrSmbOps *ops, int hasOps,
                            const char *localPath, char *remoteOut, size_t nout,
                            char *err, size_t nerr) {
  const char *base = nomeBase(localPath);
  char localDir[512];
  if (!cfg->configurado || !localPath || !localPath[0] || !base[0]) return 0;
  if (hasOps && ops->enviar)
    return ops->enviar(localPath, base, cfg->host, cfg->share, cfg->user, cfg->pass, remoteOut, nout, err, nerr);
  if (hostEhLocal(cfg, localDir, sizeof localDir))
    return copiaLocal(localPath, localDir, base, remoteOut, nout, err, nerr);
#if !defined(_WIN32)
  return curlEnviarSmb(cfg, localPath, base, remoteOut, nout, err, nerr);
#else
  (void)err; (void)nerr; (void)remoteOut; (void)nout; return 0;
#endif
}

static int smbApagarArquivo(const DvrSmbCfg *cfg, const DvrSmbOps *ops, int hasOps,
                            const char *caminhoSmb, const char *arquivoLocal,
                            char *err, size_t nerr) {
  const char *base = nomeBase(caminhoSmb[0] ? caminhoSmb : arquivoLocal);
  char localDir[512];
  if (!cfg->configurado || !base[0]) return 1;
  if (hasOps && ops->apagar)
    return ops->apagar(base, cfg->host, cfg->share, cfg->user, cfg->pass, err, nerr);
  if (hostEhLocal(cfg, localDir, sizeof localDir)) {
    char p[768];
    snprintf(p, sizeof p, "%s/%s", localDir, base);
    if (remove(p) == 0 || errno == ENOENT) return 1;
    snprintf(err, nerr, i18n("Falha ao apagar arquivo SMB (%s)"), strerror(errno));
    return 0;
  }
#if !defined(_WIN32)
  return curlApagarSmb(cfg, base, err, nerr);
#else
  (void)err; (void)nerr; return 0;
#endif
}

#if !defined(_WIN32)
// O envio SMB pode demorar minutos; ele nunca pode ocupar o fio da UI.
static void *smbEnvioFio(void *p) {
  DvrSmbEnvio *job = (DvrSmbEnvio *)p;
  char remote[512] = "", err[160] = "";
  int encontrado = 0;
  int okUp = smbEnviarArquivo(&job->cfg, &job->ops, job->hasOps, job->local,
                              remote, sizeof remote, err, sizeof err);
  DVR_TRAVA();
  smbEnvioAtivo = 0;
  smbEnvioId[0] = 0;
  for (int j = 0; j < gravTotal; j++) {
    if (!strcmp(gravLista[j].id, job->id)) {
      encontrado = 1;
      if (gravLista[j].smbEstado != DVR_SMB_REMOVIDO) {
        if (okUp) {
          gravLista[j].smbEstado = DVR_SMB_ENVIADO;
          snprintf(gravLista[j].caminhoSmb, sizeof gravLista[j].caminhoSmb, "%s", remote);
          gravLista[j].erroSmb[0] = 0;
        } else {
          gravLista[j].smbEstado = DVR_SMB_ERRO;
          gravLista[j].smbTentativas++;
          snprintf(gravLista[j].erroSmb, sizeof gravLista[j].erroSmb, "%s", err);
        }
      } else if (okUp) {
        // A remocao foi pedida durante o envio: guarda o destino para a limpeza.
        snprintf(gravLista[j].caminhoSmb, sizeof gravLista[j].caminhoSmb, "%s", remote);
      }
      salvarGravacoes();
      break;
    }
  }
  DVR_DESTRAVA();
  if (okUp && !encontrado) {
    char errDel[160] = "";
    smbApagarArquivo(&job->cfg, &job->ops, job->hasOps, remote, job->local, errDel, sizeof errDel);
  }
  free(job);
  return NULL;
}
#endif

static int apagarGravacaoIndiceTrava(int idx) {
  DvrGravacao g;
  DvrSmbCfg cfg;
  DvrSmbOps ops;
  int hasOps;
  char err[160] = "";
  if (idx < 0 || idx >= gravTotal) return 0;
  g = gravLista[idx];
  cfg = smbCfg;
  ops = smbOps;
  hasOps = temSmbOps;
  DVR_DESTRAVA();
  if (g.arquivoLocal[0]) remove(g.arquivoLocal);
  int smbOk = 1;
  if ((g.smbEstado == DVR_SMB_ENVIADO || g.caminhoSmb[0]) && cfg.configurado)
    smbOk = smbApagarArquivo(&cfg, &ops, hasOps, g.caminhoSmb, g.arquivoLocal, err, sizeof err);
  DVR_TRAVA();
  // Re-locate by id after unlocking
  for (int i = 0; i < gravTotal; i++) {
    if (!strcmp(gravLista[i].id, g.id)) {
      if (smbOk) {
        memmove(&gravLista[i], &gravLista[i + 1], (size_t)(gravTotal - 1 - i) * sizeof gravLista[0]);
        gravTotal--;
      } else {
        gravLista[i].arquivoLocal[0] = 0;
        gravLista[i].smbEstado = DVR_SMB_REMOVIDO;
        snprintf(gravLista[i].erroSmb, sizeof gravLista[i].erroSmb, "%s", err);
      }
      salvarGravacoes();
      return 1;
    }
  }
  return 0;
}

int dvr_apagar_gravacao(const char *id) {
  int rc = 0;
  if (!id || !id[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < gravTotal; i++) {
    if (!strcmp(gravLista[i].id, id)) {
      rc = apagarGravacaoIndiceTrava(i);
      break;
    }
  }
  DVR_DESTRAVA();
  return rc;
}

static void aplicarRetencaoTrava(const char *canalId, int manterN) {
  if (!canalId || !canalId[0] || manterN <= 0) return;
  for (;;) {
    int count = 0, oldest = -1;
    for (int i = 0; i < gravTotal; i++) {
      if (!strcmp(gravLista[i].canalId, canalId) && gravLista[i].smbEstado != DVR_SMB_REMOVIDO) {
        count++;
        if (oldest < 0 || gravLista[i].ini < gravLista[oldest].ini) oldest = i;
      }
    }
    if (count <= manterN || oldest < 0) break;
    if (!apagarGravacaoIndiceTrava(oldest)) break;
  }
}

int dvr_cancelar(const char *canalId, time_t ini) {
  if (!canalId || !canalId[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (!strcmp(agLista[i].canalId, canalId) && agLista[i].ini == ini &&
        agLista[i].estado != DVR_AG_CANCELADO) {
      int slot = agLista[i].slotId;
      char arq[512];
      snprintf(arq, sizeof arq, "%s", agLista[i].arquivo);
      agLista[i].estado = DVR_AG_CANCELADO;
      agLista[i].slotId = 0;
      salvarAgenda();
      DVR_DESTRAVA();
      if (slot > 0) proxyts_dvr_parar(slot);
      if (arq[0]) remove(arq);
      return 1;
    }
  }
  DVR_DESTRAVA();
  return 0;
}

int dvr_agendado(const char *canalId, time_t ini) {
  int r = 0;
  if (!canalId || !canalId[0]) return 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (!strcmp(agLista[i].canalId, canalId) && agLista[i].ini == ini &&
        (agLista[i].estado == DVR_AG_PENDENTE || agLista[i].estado == DVR_AG_GRAVANDO)) {
      r = 1;
      break;
    }
  }
  DVR_DESTRAVA();
  return r;
}

int dvr_listar_agendados(DvrAgendamento *out, int max) {
  int n = 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].estado == DVR_AG_CANCELADO) continue;
    if (out && n < max) out[n] = agLista[i];
    n++;
  }
  DVR_DESTRAVA();
  return out && max > 0 ? (n < max ? n : max) : n;
}

int dvr_listar_gravacoes(DvrGravacao *out, int max) {
  int n = 0;
  DVR_TRAVA();
  carregarDados();
  for (int i = 0; i < gravTotal; i++) {
    if (gravLista[i].smbEstado == DVR_SMB_REMOVIDO) continue;
    if (out && n < max) out[n] = gravLista[i];
    n++;
  }
  DVR_DESTRAVA();
  return out && max > 0 ? (n < max ? n : max) : n;
}

static void limparNomeArq(const char *src, char *dst, size_t n) {
  size_t w = 0;
  for (; src && *src && w + 1 < n; src++) {
    unsigned char c = (unsigned char)*src;
    if (isalnum(c) || c == '-' || c == '_') dst[w++] = (char)c;
    else dst[w++] = '_';
  }
  if (w == 0 && n > 1) dst[w++] = 'c';
  dst[w] = 0;
}

static int resolverCanalUrl(const char *canalId, char *url, size_t nurl, char *cabs, size_t ncabs) {
  if (cabs && ncabs) cabs[0] = 0;
  if (resolverFn) return resolverFn(canalId, url, nurl);
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  {
    int (*gm)(const char *, char *, size_t, char *, size_t, char *, size_t) = guia_m3u_canal;
    char ua[256] = "", ref[256] = "";
    if (gm && gm(canalId, url, nurl, ua, sizeof ua, ref, sizeof ref)) {
      if (cabs && ncabs && (ua[0] || ref[0])) {
        snprintf(cabs, ncabs, "%s%s%s%s%s%s",
                 ua[0] ? "User-Agent: " : "", ua, (ua[0] && ref[0]) ? "\n" : "",
                 ref[0] ? "Referer: " : "", ref, "");
      }
      return 1;
    }
    int (*xu)(const char *, char *, unsigned) = xtream_url;
    if (xu && xu(canalId, url, (unsigned)nurl)) return 1;
  }
#else
  {
    char ua[256] = "", ref[256] = "";
    if (guia_m3u_canal(canalId, url, nurl, ua, sizeof ua, ref, sizeof ref)) return 1;
    if (xtream_url(canalId, url, (unsigned)nurl)) return 1;
  }
#endif
  return 0;
}

static void registrarGravacaoTrava(const DvrAgendamento *a, unsigned long long bytes) {
  DvrGravacao g;
  memset(&g, 0, sizeof g);
  snprintf(g.id, sizeof g.id, "%lld-%u", (long long)a->ini, ++idSeq);
  snprintf(g.canalId, sizeof g.canalId, "%s", a->canalId);
  snprintf(g.canalNome, sizeof g.canalNome, "%s", a->canalNome);
  snprintf(g.titulo, sizeof g.titulo, "%s", a->titulo);
  snprintf(g.arquivoLocal, sizeof g.arquivoLocal, "%s", a->arquivo);
  g.ini = a->ini;
  g.fim = a->fim;
  g.bytes = bytes;
  g.manterN = a->manterN;
  g.smbEstado = (smbCfg.configurado && dvrSmbAtivo()) ? DVR_SMB_PENDENTE : DVR_SMB_NAO_CONFIGURADO;
  if (gravTotal >= DVR_MAX_GRAV) {
    apagarGravacaoIndiceTrava(0);
  }
  if (gravTotal < DVR_MAX_GRAV) {
    gravLista[gravTotal++] = g;
  }
  aplicarRetencaoTrava(a->canalId, a->manterN);
  salvarGravacoes();
}

void dvr_passo(void) {
  time_t agora;
  if (!dvr_suportado(NULL, 0)) return;
  DVR_TRAVA();
  carregarDados();
  agora = dvrAgora();

  // 1. Acompanhar gravacoes ativas e concluir ao atingir o horario final ou EOF.
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].estado != DVR_AG_GRAVANDO || agLista[i].slotId <= 0) continue;
    int slot = agLista[i].slotId;
    int deveParar = agora >= agLista[i].fim;
    ProxytsDvrEstado st;
    int tem = proxyts_dvr_estado(slot, &st);
    if (!tem || !st.ativo || deveParar) {
      DvrAgendamento copia = agLista[i];
      DVR_DESTRAVA();
      if (tem && st.ativo) proxyts_dvr_parar(slot);
      tem = proxyts_dvr_estado(slot, &st);
      DVR_TRAVA();
      unsigned long long bytes = tem ? st.bytes : 0;
#if !defined(_WIN32)
      struct stat sb;
      if (copia.arquivo[0] && stat(copia.arquivo, &sb) == 0 && (unsigned long long)sb.st_size > bytes)
        bytes = (unsigned long long)sb.st_size;
#endif
      for (int j = 0; j < agTotal; j++) {
        if (!strcmp(agLista[j].canalId, copia.canalId) && agLista[j].ini == copia.ini &&
            agLista[j].estado == DVR_AG_GRAVANDO && agLista[j].slotId == slot) {
          agLista[j].slotId = 0;
          if (tem && st.erro && bytes == 0) {
            agLista[j].estado = DVR_AG_ERRO;
            snprintf(agLista[j].erroMsg, sizeof agLista[j].erroMsg, "%s", st.erroMsg);
            if (agLista[j].arquivo[0]) remove(agLista[j].arquivo);
          } else {
            agLista[j].estado = DVR_AG_CONCLUIDO;
            registrarGravacaoTrava(&agLista[j], bytes);
          }
          salvarAgenda();
          break;
        }
      }
    }
  }

  // 2. Iniciar agendamentos cuja janela esta aberta agora.
  for (int i = 0; i < agTotal; i++) {
    if (agLista[i].estado != DVR_AG_PENDENTE) continue;
    if (agora >= agLista[i].fim) {
      agLista[i].estado = DVR_AG_ERRO;
      snprintf(agLista[i].erroMsg, sizeof agLista[i].erroMsg, "%s",
               i18n("Horário do agendamento expirou antes da captura"));
      salvarAgenda();
      continue;
    }
    if (agora >= agLista[i].ini) {
      char url[1024] = "", cabs[512] = "", idSafe[64], dir[384], arq[512];
      char canalId[96];
      time_t ini = agLista[i].ini, fim = agLista[i].fim;
      snprintf(canalId, sizeof canalId, "%s", agLista[i].canalId);
      snprintf(dir, sizeof dir, "%.383s", pastaOverride[0] ? pastaOverride : baseDados());
      if (!pastaOverride[0]) snprintf(dir, sizeof dir, "%.360s/dvr", baseDados());
      DVR_DESTRAVA();
      if (!resolverCanalUrl(canalId, url, sizeof url, cabs, sizeof cabs) || !url[0]) {
        DVR_TRAVA();
        for (int j = 0; j < agTotal; j++) {
          if (!strcmp(agLista[j].canalId, canalId) && agLista[j].ini == ini &&
              agLista[j].estado == DVR_AG_PENDENTE) {
            agLista[j].estado = DVR_AG_ERRO;
            snprintf(agLista[j].erroMsg, sizeof agLista[j].erroMsg, "%s",
                     i18n("Canal indisponível para iniciar gravação DVR"));
            salvarAgenda();
            break;
          }
        }
        continue;
      }
      criarPastaRec(dir);
      limparNomeArq(canalId, idSafe, sizeof idSafe);
      snprintf(arq, sizeof arq, "%s/%s_%lld.ts", dir, idSafe, (long long)ini);
      {
        long long wallFim = (long long)time(NULL) + (long long)(fim > agora ? (fim - agora) : 1);
        int slot = proxyts_dvr_iniciar(url, cabs[0] ? cabs : NULL, arq, wallFim);
      DVR_TRAVA();
      for (int j = 0; j < agTotal; j++) {
        if (!strcmp(agLista[j].canalId, canalId) && agLista[j].ini == ini &&
              agLista[j].estado == DVR_AG_PENDENTE) {
          if (slot > 0) {
            agLista[j].estado = DVR_AG_GRAVANDO;
            agLista[j].slotId = slot;
            snprintf(agLista[j].arquivo, sizeof agLista[j].arquivo, "%s", arq);
          } else {
            agLista[j].estado = DVR_AG_ERRO;
            snprintf(agLista[j].erroMsg, sizeof agLista[j].erroMsg, "%s",
                     i18n("Falha ao iniciar captura do DVR"));
          }
          salvarAgenda();
          break;
        }
      }
      }
    }
  }

  // 3. Processar fila de espelhamento SMB e remocoes sincronizadas pendentes.
  if (smbCfg.configurado && dvrSmbAtivo()) {
    DvrSmbCfg cfg = smbCfg;
    DvrSmbOps ops = smbOps;
    int hasOps = temSmbOps;
    for (int i = 0; i < gravTotal; i++) {
      if (gravLista[i].smbEstado == DVR_SMB_REMOVIDO) {
        char cid[96], csmb[512], aloc[512], err[160] = "";
        if (smbEnvioAtivo && !strcmp(gravLista[i].id, smbEnvioId)) continue;
        snprintf(cid, sizeof cid, "%s", gravLista[i].id);
        snprintf(csmb, sizeof csmb, "%s", gravLista[i].caminhoSmb);
        snprintf(aloc, sizeof aloc, "%s", gravLista[i].arquivoLocal);
        DVR_DESTRAVA();
        int okDel = smbApagarArquivo(&cfg, &ops, hasOps, csmb, aloc, err, sizeof err);
        DVR_TRAVA();
        if (okDel) {
          for (int j = 0; j < gravTotal; j++) {
            if (!strcmp(gravLista[j].id, cid)) {
              memmove(&gravLista[j], &gravLista[j + 1], (size_t)(gravTotal - 1 - j) * sizeof gravLista[0]);
              gravTotal--;
              salvarGravacoes();
              break;
            }
          }
          i = -1;
        }
        continue;
      }
      if (!smbEnvioAtivo &&
          (gravLista[i].smbEstado == DVR_SMB_PENDENTE ||
           (gravLista[i].smbEstado == DVR_SMB_ERRO && gravLista[i].smbTentativas < 3 &&
            agora - ultimoSmbRetry >= 2))) {
        ultimoSmbRetry = agora;
#if !defined(_WIN32)
        {
          DvrSmbEnvio *job = calloc(1, sizeof *job);
          if (job) {
            pthread_t t;
            job->cfg = cfg;
            job->ops = ops;
            job->hasOps = hasOps;
            snprintf(job->id, sizeof job->id, "%s", gravLista[i].id);
            snprintf(job->local, sizeof job->local, "%s", gravLista[i].arquivoLocal);
            snprintf(smbEnvioId, sizeof smbEnvioId, "%s", job->id);
            smbEnvioAtivo = 1;
            if (pthread_create(&t, NULL, smbEnvioFio, job) == 0) pthread_detach(t);
            else {
              smbEnvioAtivo = 0;
              smbEnvioId[0] = 0;
              free(job);
            }
          }
        }
#else
        // Sem pthreads neste alvo; o backend SMB ja esta indisponivel nele.
#endif
        break; // um envio por vez para manter o fio principal leve
      }
    }
  }
  DVR_DESTRAVA();
}
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
