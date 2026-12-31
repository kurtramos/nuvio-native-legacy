// DVR (nosso, pre-2.1) — o motor. Ver dvr.h (desenho e nota do merge com o
// DVR que o upstream prepara para a 2.1).
//
// FIOS: o indice (itens[]) so e mexido no fio principal (dvrl_passo, as acoes
// da tela, o player). Cada gravacao tem um DvrFio: o fio de trabalho so toca
// o proprio DvrFio, e os campos que o principal le sao atomicos. Assim nao ha
// trava no caminho do desenho.
#include "dvrlegacy.h"
#include "dvrnucleo.h"
#include <stdio.h>
#include <string.h>

const char *dvrl_motivo_texto(int m) {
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

const char *dvrl_erro_texto(int e) {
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
int  dvrl_disponivel(void) { return 0; }
void dvrl_iniciar(void) {}
void dvrl_passo(void) {}
void dvrl_encerrar(void) {}
int  dvrl_gravar_agora(const char *a, const char *b, const char *c, const char *d, const char *e, time_t f) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return DVR_E_INDISPONIVEL;
}
int  dvrl_agendar(const char *a, const char *b, const char *c, time_t d, time_t e) {
  (void)a; (void)b; (void)c; (void)d; (void)e; return DVR_E_INDISPONIVEL;
}
int  dvrl_canal_agendavel(const char *a) { (void)a; return 0; }
int  dvrl_achar(const char *a, time_t b) { (void)a; (void)b; return 0; }
int  dvrl_gravando_canal(const char *a) { (void)a; return 0; }
int  dvrl_parar(int id) { (void)id; return 0; }
int  dvrl_cancelar(int id) { (void)id; return 0; }
int  dvrl_apagar(int id) { (void)id; return 0; }
int  dvrl_lista(DvrItem *o, int m) { (void)o; (void)m; return 0; }
int  dvrl_item(int id, DvrItem *o) { (void)id; (void)o; return 0; }
int  dvrl_n_gravando(void) { return 0; }
int  dvrl_caminho(int id, char *d, size_t n) { (void)id; if (d && n) d[0] = 0; return 0; }
long long dvrl_usado(void) { return 0; }
long long dvrl_livre(void) { return 0; }
long long dvrl_limite(void) { return 0; }
void dvrl_pedir_tocar(int id) { (void)id; }
int  dvrl_tocar_consumir(DvrItem *it, char *u, size_t n) { (void)it; (void)u; (void)n; return 0; }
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

int dvrl_disponivel(void) { return 1; }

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

long long dvrl_limite(void) { return dvrn_limite_bytes(ajustes_dvr_espaco()); }
long long dvrl_livre(void) {
  const char *b = dados_dir();
  return livreEm(b && b[0] ? b : NULL);
}
long long dvrl_usado(void) {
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

void dvrl_iniciar(void) { carregar(); }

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
  atomic_store(&limiteAtual, dvrl_limite());
}

// Ha espaco para comecar? DVR_E_* ou 0.
static int espacoParaComecar(void) {
  long long livre = dvrl_livre();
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
  avisar(ILHA_INFO, "Gravando: %s", it->titulo[0] ? it->titulo : it->canal);
  return it->id;
}

// A URL do canal, montada no fio principal (o guia e o Xtream nao sao de
// outro fio). O canal que o player toca agora usa a fonte que ja abriu —
// qualquer tipo de lista. Fora disso, so Xtream e M3U: a URL nasce do cadastro.
static int resolverUrl(const char *id, char *url, size_t nu, char *cabs, size_t nc) {
  const char *pid = player_id_canal(), *va = player_fonte_url();   // the real one, not the player's local proxy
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

int dvrl_canal_agendavel(const char *id) {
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

int dvrl_gravar_agora(const char *canalId, const char *canal, const char *titulo,
                     const char *url, const char *cabs, time_t fim) {
  DvrItem *it;
  int e, r;
  carregar();
  if (!url || strncmp(url, "http", 4)) return DVR_E_CANAL;
  if (dvrl_gravando_canal(canalId)) return DVR_E_JA;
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

int dvrl_agendar(const char *canalId, const char *canal, const char *titulo, time_t ini, time_t fim) {
  DvrItem *it;
  int m = dvrn_margem_min(ajustes_dvr_margem()) * 60;
  time_t agora = time(NULL);
  carregar();
  if (!dvrl_canal_agendavel(canalId) && !(player_id_canal()[0] && !strcmp(player_id_canal(), canalId)))
    return DVR_E_CANAL;
  if (fim && fim <= agora) return DVR_E_PASSADO;
  if (dvrl_achar(canalId, ini)) return DVR_E_JA;
  if (!(it = novoItem(canalId, canal, titulo))) return DVR_E_CHEIO;
  it->ini = ini - m;
  it->fim = fim ? fim + m : 0;
  if (it->ini < agora) it->ini = agora;
  // Guarda o inicio do PROGRAMA (sem margem) em `comecou` enquanto agendada:
  // e por ele que dvrl_achar reconhece o mesmo programa.
  it->comecou = ini;
  it->estado = DVR_AGENDADA;
  gravarIndice();
  ultimoPassoS = 0;   // o passo seguinte ja confere se e hora
  return it->id;
}

int dvrl_achar(const char *canalId, time_t ini) {
  int i;
  carregar();
  for (i = 0; i < nItens; i++)
    if (!strcmp(itens[i].canalId, canalId ? canalId : "") &&
        (itens[i].estado == DVR_AGENDADA || itens[i].estado == DVR_GRAVANDO) &&
        (itens[i].comecou == ini || (itens[i].estado == DVR_GRAVANDO && itens[i].ini <= ini && (!itens[i].fim || itens[i].fim > ini))))
      return itens[i].id;
  return 0;
}

int dvrl_gravando_canal(const char *canalId) {
  int i;
  if (!canalId || !canalId[0]) return 0;
  for (i = 0; i < nItens; i++)
    if (itens[i].estado == DVR_GRAVANDO && !strcmp(itens[i].canalId, canalId)) return itens[i].id;
  return 0;
}

int dvrl_parar(int id) {
  DvrFio *f = fioDe(id);
  if (!f) return 0;
  atomic_store(&f->motivo, DVR_M_PESSOA);
  atomic_store(&f->parar, DVR_M_PESSOA);
  ultimoPassoS = 0;
  return 1;
}

int dvrl_cancelar(int id) {
  DvrItem *it = porId(id);
  if (!it || it->estado != DVR_AGENDADA) return 0;
  tirar(id);
  gravarIndice();
  return 1;
}

int dvrl_apagar(int id) {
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

int dvrl_lista(DvrItem *out, int max) {
  int n;
  carregar();
  n = nItens < max ? nItens : max;
  if (!out || n <= 0) return 0;
  memcpy(out, itens, sizeof *out * (size_t)n);
  qsort(out, (size_t)n, sizeof *out, ordem);
  return n;
}

int dvrl_item(int id, DvrItem *out) {
  DvrItem *it = porId(id);
  if (!it) return 0;
  if (out) *out = *it;
  return 1;
}

int dvrl_n_gravando(void) {
  int i, n = 0;
  for (i = 0; i < nItens; i++) n += itens[i].estado == DVR_GRAVANDO;
  return n;
}

int dvrl_caminho(int id, char *dst, size_t n) {
  DvrItem *it = porId(id);
  if (dst && n) dst[0] = 0;
  if (!it || !it->arquivo[0] || !dst || !n) return 0;
  caminhoArquivo(it->arquivo, dst, n);
  return 1;
}

void dvrl_pedir_tocar(int id) { pedidoTocar = id; }
int dvrl_tocar_consumir(DvrItem *out, char *url, size_t n) {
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

void dvrl_passo(void) {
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
                  i18n("Conta Xtream de uma tela só: a gravação pode parar este canal"),
                  7000u, 0);
    r = comecar(it, url, cabs);
    memset(url, 0, sizeof url);   // a URL pode ter usuario e senha
    if (r < 0) continue;
  }
  if (sujo) gravarIndice();
}

void dvrl_encerrar(void) {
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
