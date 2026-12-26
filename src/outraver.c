// Instalar, atualizar e abrir as outras versoes do Nuvio. Ver outraver.h.
#include "outraver.h"

#ifdef NV_ANDROID
#include "android.h"
#include "castcripto.h"
#include "dados.h"
#include "rede.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#define OV_LISTA_MS          20000u
#define OV_PEDACO            (8LL << 20)              // o arquivo vem em pedacos, um por pedido
#define OV_PEDACO_S          90
#define OV_TENTATIVAS        3                        // falhas seguidas, sem o download andar entre elas
#define OV_ANDOU             (1LL << 20)              // andar e passar de onde ja se esteve, por ao menos isto
// O ESPACO QUE A INSTALACAO PEDE: este arquivo, a copia que o Android guarda e
// o que ele desempacota dela. Medido nos APKs 2.0.8 e 2.0.9: 2,7 a 2,8 vezes o
// tamanho do arquivo.
#define OV_ESPACO            3
#define OV_FOLGA             (16LL << 20)
#define OV_LER_MS            2000u                    // de quanto em quanto se rele o app instalado
#define OV_AUSENTE_MS        1500u                    // sem passo por isto: a pessoa esteve fora daqui
#define OV_REPETIR_MS        (3600u * 1000u)          // a pagina aberta consulta de novo
#define OV_REPETIR_FALHA_MS  (10u * 60u * 1000u)
#define OV_VELHA_MS          (5u * 60u * 1000u)       // o cartao, ao abrir, quer uma lista mais fresca

typedef struct {
  // Sob o mutex:
  int estado, pct, faltaMb;
  int fio;                          // o fio desta versao esta vivo (nunca dois)
  int querLista, querHash, querBaixar, cancelar;
  int abrirSozinho;                 // o OK que comecou o download ainda vale: o cartao segue aberto
  int lista;
  Uint32 listaTk;
  OvRel rel;                        // versao "" = nenhuma
  char *log;
  unsigned logGer;
  OvInst inst;
  long long semHashMs;              // a instalacao cujo arquivo nao deu para ler: nao insistir
  char arq[640], arqHash[65], arqCert[65], arqVersao[32];   // o APK baixado e conferido; "" = nenhum
  long long arqBytes;
  int removendo;                    // a antiga esta saindo para esse APK entrar no lugar dela
  int entregue;                     // o instalador recebeu esse APK
  long long entregueMs;             // a instalacao que havia nessa hora (0 = nenhuma)
  // So do fio da tela:
  int leu;
  Uint32 leuTk;
} Ov;
static Ov ov[OV_N];
static SDL_mutex *mtx;
static int temPasso, cartaoAgora = -1;
static Uint32 ultPasso;

static int garantir(void) {
  if (!mtx) mtx = SDL_CreateMutex();
  return mtx != NULL;
}
static int valida(int i) { return i >= 0 && i < OV_N && garantir(); }

static void por(Ov *o, int e, int p) {
  SDL_LockMutex(mtx);
  o->estado = e; o->pct = p;
  SDL_UnlockMutex(mtx);
}
static int cancelou(Ov *o) {
  int c;
  SDL_LockMutex(mtx); c = o->cancelar; SDL_UnlockMutex(mtx);
  return c;
}
// `desde` pode ser um pouco DEPOIS de `agora`: um fio o carimbou depois de o
// quadro comecar. So um pouco: com a diferenca de sinal, o que tinha mais de 24
// dias "ainda nao tinha passado", e a TV que nunca desliga parava de consultar.
static int passou(Uint32 agora, Uint32 desde, Uint32 ms) {
  Uint32 d = agora - desde;
  return d >= ms && d < (Uint32)-60000;
}

// Com o mutex: o APK conferido segue no disco? "Limpar cache" e o proprio
// Android, sem espaco, o apagam.
static int temArquivo(const Ov *o) {
  struct stat st;
  return o->arq[0] && stat(o->arq, &st) == 0 && S_ISREG(st.st_mode) && (long long)st.st_size == o->arqBytes;
}
static int esperaArquivo(int e) { return e == OVE_PRONTO || e == OVE_PERMISSAO || e == OVE_REMOVER; }
// Com o mutex: o APK baixado ja nao serve, e o cartao volta a oferecer o download.
static void largarArquivo(Ov *o) {
  if (esperaArquivo(o->estado)) { o->estado = OVE_PARADO; o->abrirSozinho = 0; }
}
// Com o mutex: a pagina ja tem outro arquivo, entao vale o de agora. Senao a
// antiga sairia para entrar um que ja nasce velho. Mas com a antiga ja saindo,
// quem entra e o que esta aqui: a pessoa nao pode ficar sem nenhuma.
static void conferirPagina(Ov *o) {
  if (o->arq[0] && !o->removendo && strcmp(o->arqHash, o->rel.hash)) largarArquivo(o);
}
// Com o mutex: a pessoa voltou sem remover a antiga, ou saiu do cartao.
static void acabarRemocao(Ov *o) {
  if (!o->removendo) return;
  o->removendo = 0;
  conferirPagina(o);
}

// --- O fio: a lista, o hash do instalado e o download ---------------------------

// A LISTA VEM POR CONEXAO VERIFICADA (rede_pedir confere o certificado do
// servidor; o rede_baixar comum nao): e dela que sai o sha256 com que o APK e
// conferido. Sem a libcurl, a pilha do Android, que tambem confere.
static char *baixarLista(const char *url) {
  static const char *const cab[] = { "Accept: application/vnd.github+json", NULL };
  RedePedido p;
  RedeResposta r;
  char *c = NULL;
  int st;
  memset(&p, 0, sizeof p);
  p.url = url; p.cabecalhos = cab; p.prazo_ms = OV_LISTA_MS; p.seguir = 1;
  if (rede_pedir(&p, &r) && r.status == 200 && r.corpo) { c = r.corpo; r.corpo = NULL; }
  st = r.status;
  rede_resposta_limpar(&r);
  if (!c && !st) {                 // nem resposta houve: o servidor nao disse nao
    long n = 0;
    c = android_http("GET", url, "Accept: application/vnd.github+json", NULL, (int)OV_LISTA_MS, &st, NULL, &n, NULL, 0);
    if (c && st != 200) { free(c); c = NULL; }
  }
  if (!c) { printf("[outraver] sem a lista do GitHub (HTTP %d)\n", st); fflush(stdout); }
  return c;
}

static int hashDoArquivo(const char *caminho, char hex[65]) {
  enum { PEDACO = 65536 };
  unsigned char h[CC_SHA_N], *buf;
  CcSha s;
  size_t n;
  int ok;
  FILE *f = caminho[0] ? fopen(caminho, "rb") : NULL;
  hex[0] = 0;
  if (!f) return 0;
  buf = malloc(PEDACO);
  if (!buf) { fclose(f); return 0; }
  cc_sha_ini(&s);
  while ((n = fread(buf, 1, PEDACO, f)) > 0) cc_sha_mais(&s, buf, n);
  ok = !ferror(f);
  fclose(f);
  free(buf);
  cc_sha_fim(&s, h);
  if (ok) cc_hex(h, CC_SHA_N, hex);
  return ok;
}

// Qual arquivo esta instalado: o numero da versao nao basta (o Namer troca o
// APK sem mudar o numero). O APK instalado e legivel por qualquer app.
static void fazerHash(Ov *o) {
  char arquivo[sizeof o->inst.arquivo], hex[65];
  long long ms;
  int quer;
  SDL_LockMutex(mtx);
  quer = o->inst.instalado && !o->inst.hash[0];
  ms = o->inst.ms;
  memcpy(arquivo, o->inst.arquivo, sizeof arquivo);
  SDL_UnlockMutex(mtx);
  if (!quer) return;
  hashDoArquivo(arquivo, hex);
  SDL_LockMutex(mtx);
  if (o->inst.instalado && o->inst.ms == ms && !strcmp(o->inst.arquivo, arquivo)) {
    if (hex[0]) memcpy(o->inst.hash, hex, sizeof hex); else o->semHashMs = ms;
  }
  SDL_UnlockMutex(mtx);
}

static void listar(int i) {
  Ov *o = &ov[i];
  const OvFonte *f = ov_fonte(i);
  OvRel r;
  char *json = baixarLista(f->lista), *log = NULL;
  int achou = ov_escolher(i, json, &r);
  if (achou >= 0 && (log = malloc(OV_LOG_MAX)) != NULL) ov_log(i, json, log, OV_LOG_MAX);
  free(json);
  if (achou > 0) fazerHash(o);     // antes de publicar: a linha ja nasce certa
  SDL_LockMutex(mtx);
  o->listaTk = SDL_GetTicks();
  o->lista = achou >= 0 ? OVC_OK : OVC_SEM_RESPOSTA;
  // O GitHub nao respondeu agora: vale o que ele ja disse antes.
  if (achou >= 0) { o->rel = r; conferirPagina(o); }
  if (log && (!o->log || strcmp(log, o->log))) { char *velho = o->log; o->log = log; log = velho; o->logGer++; }
  SDL_UnlockMutex(mtx);
  free(log);
  printf("[outraver] %s: %s\n", f->id, achou > 0 ? r.versao : achou == 0 ? "nenhum arquivo para Android" : "sem resposta");
  fflush(stdout);
}

typedef struct { Ov *o; FILE *f; CcSha sha; long long n, total; int pct, erro; } Baixa;
static int receberPedaco(const char *dados, size_t n, void *u) {
  Baixa *b = u;
  int p;
  if (cancelou(b->o)) return 0;
  errno = 0;
  if (fwrite(dados, 1, n, b->f) != n) { b->erro = errno ? errno : EIO; return 0; }
  cc_sha_mais(&b->sha, dados, n);
  b->n += (long long)n;
  p = b->total > 0 ? (int)(b->n * 100 / b->total) : 0;
  if (p > 100) p = 100;
  if (p != b->pct) { b->pct = p; por(b->o, OVE_BAIXANDO, p); }
  return 1;
}
// O arquivo volta aos primeiros `n` bytes, com o sha256 que eles tinham.
static void voltarPara(Baixa *b, long long n, const CcSha *sha) {
  b->n = n;
  b->sha = *sha;
  errno = 0;
  if (fflush(b->f) || ftruncate(fileno(b->f), (off_t)n) || fseeko(b->f, (off_t)n, SEEK_SET))
    b->erro = errno ? errno : EIO;
}

// OVE_PRONTO = o arquivo inteiro e certo ficou em `parcial`; OVE_PARADO = a
// pessoa cancelou; senao o motivo. EM PEDACOS (Range), um por pedido: sao 70 a
// 85 MB no Wi-Fi de uma TV, e a rede corta o corpo que passa 8 s parado (vigiar,
// rede.c); assim o corte so custa o que falta do pedaco. E na TV em que a libcurl
// nao sobe (fluxoViaAndroid, rede.c) a resposta passa inteira pela memoria do
// Java, que nao aguenta o arquivo de uma vez, e o cancelar so e visto entre uma e
// outra.
static int baixarPara(Ov *o, const char *parcial, const OvRel *r) {
  CcSha zero;
  Baixa b;
  long long maior = 0;               // ate onde ja se chegou
  int falhas = 0, e = OVE_FALHOU;
  memset(&b, 0, sizeof b);
  cc_sha_ini(&zero);
  b.o = o; b.total = r->bytes; b.sha = zero;
  errno = 0;
  b.f = fopen(parcial, "wb");
  if (!b.f) return errno == ENOSPC ? OVE_SEM_ESPACO : OVE_FALHOU;
  por(o, OVE_BAIXANDO, 0);
  while (falhas < OV_TENTATIVAS) {
    CcSha antesSha = b.sha;
    long long antes = b.n, ate = antes + OV_PEDACO < r->bytes ? antes + OV_PEDACO : r->bytes;
    char faixa[64];
    const char *cab[2] = { faixa, NULL };
    int st = 0, k;
    // Logo depois de um anexo novo o GitHub responde 504 por uns minutos (ver atualizacao.c).
    for (k = 0; k < falhas * 16 && !cancelou(o); k++) SDL_Delay(250);
    if (cancelou(o)) { e = OVE_PARADO; break; }
    snprintf(faixa, sizeof faixa, "Range: bytes=%lld-%lld", antes, ate - 1);
    rede_baixar_fluxo_ate(r->url, OV_PEDACO_S, cab, receberPedaco, &b, r->bytes - antes, &o->cancelar, &st, NULL);
    if (cancelou(o)) { e = OVE_PARADO; break; }
    // So um 206 continua o que ja havia. Quem ignora a faixa manda o arquivo
    // desde o comeco (200), o que so serve ao primeiro pedido, e a pagina de um
    // 504 tambem passa pelo recebedor.
    if (!b.erro && st != 206 && !(st == 200 && !antes)) voltarPara(&b, st == 200 ? 0 : antes, st == 200 ? &zero : &antesSha);
    if (b.erro) break;
    if (b.n < ate) { printf("[outraver] HTTP %d: parou em %lld de %lld bytes\n", st, b.n, r->bytes); fflush(stdout); }
    if (b.n >= r->bytes) {
      unsigned char h[CC_SHA_N];
      char hex[65];
      cc_sha_fim(&b.sha, h);
      cc_hex(h, CC_SHA_N, hex);
      e = strcmp(hex, r->hash) ? OVE_NAO_CONFERE : OVE_PRONTO;
      break;
    }
    if (b.n - maior >= OV_ANDOU) { maior = b.n; falhas = 0; } else falhas++;
  }
  errno = 0;
  if (fclose(b.f) != 0 && !b.erro) b.erro = errno ? errno : EIO;
  if (b.erro && e != OVE_PARADO) {
    printf("[outraver] nao consegui gravar o APK (erro %d)\n", b.erro); fflush(stdout);
    e = b.erro == ENOSPC ? OVE_SEM_ESPACO : OVE_FALHOU;
  }
  if (e != OVE_PRONTO) remove(parcial);
  return e;
}

// Com o mutex: o app que esta aqui precisa sair para um APK assinado por `cert`
// entrar (NULL = ainda nao se sabe por quem)? O Android nao troca a assinatura
// de um app, nem volta a um numero menor, como o do prebuild depois de um beta
// antigo do Legacy+.
static int saiAntes(const Ov *o, const char *cert) {
  const OvInst *i = &o->inst;
  int outra;
  return i->instalado && (!cert || (i->cert[0] && strcmp(i->cert, cert)) ||
                          ov_acao((int)(o - ov), i, &o->rel, &outra) == OVA_TROCAR);
}

// O APK mora em <cache>/atualizacao, a pasta que o FileProvider entrega ao
// instalador. O arranque do app a limpa (ApkCache.prune): estas versoes tem
// numero menor que a nossa, entao nada disto sobra de uma sessao para outra. O
// parcial tambem termina em .apk para cair nessa limpeza.
static int baixar(int i, const OvRel *r) {
  Ov *o = &ov[i];
  const OvFonte *f = ov_fonte(i);
  char dir[520], parcial[640], pronto[640], velho[640], hex[65], dados[256] = "", cert[65];
  struct statvfs fs;
  struct stat st;
  OvInst apk;
  int e = OVE_PRONTO;
  // O que se baixou antes ja nao serve (a pagina trocou o arquivo).
  SDL_LockMutex(mtx);
  memcpy(velho, o->arq, sizeof velho);
  o->arq[0] = 0;
  SDL_UnlockMutex(mtx);
  if (!dados_caminho(dir, sizeof dir, "atualizacao")) return OVE_FALHOU;
  mkdir(dir, 0755);
  snprintf(parcial, sizeof parcial, "%s/outra-%s-parcial.apk", dir, f->id);
  snprintf(pronto, sizeof pronto, "%s/outra-%s-%s.apk", dir, f->id, r->versao);
  if (velho[0] && strcmp(velho, pronto)) remove(velho);
  if (stat(pronto, &st) == 0) por(o, OVE_CONFERINDO, 0);
  if (!hashDoArquivo(pronto, hex) || strcmp(hex, r->hash)) {
    long long quer = r->bytes * OV_ESPACO + OV_FOLGA;
    remove(pronto);
    remove(parcial);
    SDL_LockMutex(mtx); o->faltaMb = (int)(quer >> 20) + 1; SDL_UnlockMutex(mtx);
    if (statvfs(dir, &fs) == 0 && (long long)fs.f_bavail * (long long)fs.f_frsize < quer) return OVE_SEM_ESPACO;
    e = baixarPara(o, parcial, r);
    if (e != OVE_PRONTO) return e;
    por(o, OVE_CONFERINDO, 100);
    if (rename(parcial, pronto) != 0) { remove(parcial); return OVE_FALHOU; }
  }
  if (!android_apk_dados(pronto, dados, sizeof dados) || !ov_apk_certo(i, dados, cert)) {
    printf("[outraver] %s: o APK nao e deste app, ou outra pessoa o assinou: apagado\n", f->id); fflush(stdout);
    remove(pronto);
    return OVE_NAO_CONFERE;
  }
  // Depois do pacote, o que se le do APK tem a forma do que se le do instalado.
  memset(&apk, 0, sizeof apk);
  ov_ler_instalado(strchr(dados, '\t') + 1, &apk);
  SDL_LockMutex(mtx);
  snprintf(o->arq, sizeof o->arq, "%s", pronto);
  memcpy(o->arqHash, r->hash, sizeof o->arqHash);
  memcpy(o->arqCert, cert, sizeof o->arqCert);
  memcpy(o->arqVersao, apk.versao, sizeof o->arqVersao);
  o->arqBytes = r->bytes;
  o->entregue = o->removendo = 0;
  if (saiAntes(o, cert)) e = OVE_REMOVER;
  SDL_UnlockMutex(mtx);
  return e;
}

static int trabalho(void *arg) {
  int i = (int)((Ov *)arg - ov);
  Ov *o = &ov[i];
  for (;;) {
    OvRel r;
    int lista, hash, baixa, serve = 0, e;
    SDL_LockMutex(mtx);
    lista = o->querLista;
    hash = !lista && o->querHash;
    baixa = !lista && !hash && o->querBaixar;
    if (lista) o->querLista = 0;
    if (hash) o->querHash = 0;
    if (baixa) {
      // De novo, com a lista de agora: a versao que o botao oferecia pode ter saido da pagina,
      // e o que ficou nela ser igual ou mais velho que a instalada.
      int outra, a = ov_acao(i, &o->inst, &o->rel, &outra);
      serve = a == OVA_INSTALAR || a == OVA_ATUALIZAR || a == OVA_TROCAR;
      o->querBaixar = 0;
    }
    r = o->rel;
    if (!lista && !hash && !baixa) o->fio = 0;
    SDL_UnlockMutex(mtx);
    if (lista) listar(i);
    else if (hash) fazerHash(o);
    else if (baixa) {
      e = serve ? baixar(i, &r) : OVE_PARADO;
      SDL_LockMutex(mtx);
      o->estado = e; o->pct = 0; o->cancelar = 0;
      if (e != OVE_PRONTO) o->abrirSozinho = 0;
      SDL_UnlockMutex(mtx);
      printf("[outraver] %s: download terminou em %d\n", ov_fonte(i)->id, e); fflush(stdout);
    } else return 0;
  }
}

// Com o mutex na mao, diz se um fio precisa nascer; quem chama o cria depois.
static int precisaFio(Ov *o) {
  if (o->fio) return 0;
  o->fio = 1;
  return 1;
}
static void nascerFio(Ov *o) {
  SDL_Thread *t = SDL_CreateThread(trabalho, "nv-outraver", o);
  if (t) { SDL_DetachThread(t); return; }
  SDL_LockMutex(mtx);
  o->fio = 0;
  if (o->querLista) { o->querLista = 0; o->lista = OVC_SEM_RESPOSTA; o->listaTk = SDL_GetTicks(); }
  if (o->querBaixar) { o->querBaixar = 0; o->estado = OVE_FALHOU; o->abrirSozinho = 0; }
  o->querHash = 0;
  SDL_UnlockMutex(mtx);
}
static void pedirLista(Ov *o) {
  int nasce;
  SDL_LockMutex(mtx);
  o->querLista = 1; o->lista = OVC_PROCURANDO;
  nasce = precisaFio(o);
  SDL_UnlockMutex(mtx);
  if (nasce) nascerFio(o);
}

// --- O fio da tela ----------------------------------------------------------------

static void lerInstalado(int i, Uint32 agora) {
  Ov *o = &ov[i];
  char d[800] = "", apagar[sizeof o->arq] = "";
  int nasce = 0;
  android_app_versao(ov_fonte(i)->pacote, d, sizeof d);
  o->leu = 1; o->leuTk = agora;
  SDL_LockMutex(mtx);
  ov_ler_instalado(d, &o->inst);
  if (o->arq[0]) {
    // A versao tambem: com a mesma assinatura, a pessoa pode ter posto outra a mao.
    int nossa = o->inst.instalado && !strcmp(o->inst.cert, o->arqCert) && !strcmp(o->inst.versao, o->arqVersao);
    if (o->entregue && nossa && o->inst.ms != o->entregueMs) {
      // Instalou o APK que saiu daqui: ele ja cumpriu o papel (sao 70 a 85 MB).
      memcpy(o->inst.hash, o->arqHash, sizeof o->inst.hash);
      memcpy(apagar, o->arq, sizeof apagar);
      o->arq[0] = 0; o->entregue = 0; o->abrirSozinho = 0;
      if (o->estado == OVE_PRONTO || o->estado == OVE_PERMISSAO) o->estado = OVE_PARADO;
    } else if (!temArquivo(o)) {
      // Apagado por fora. Sem ele, remover a antiga deixaria a pessoa sem nenhuma.
      o->arq[0] = 0; o->entregue = 0;
      largarArquivo(o);
    } else if (o->estado == OVE_REMOVER && !saiAntes(o, o->arqCert)) {
      // A antiga saiu: segue para o instalador, se a pessoa ainda esta no cartao.
      o->estado = OVE_PRONTO;
      o->abrirSozinho = cartaoAgora == i;
    } else if ((o->estado == OVE_PRONTO || o->estado == OVE_PERMISSAO) && saiAntes(o, o->arqCert)) {
      o->estado = OVE_REMOVER;
      o->abrirSozinho = 0;
    }
  }
  if (o->inst.instalado && !o->inst.hash[0] && o->rel.versao[0] && o->semHashMs != o->inst.ms &&
      !o->querLista && o->lista != OVC_PROCURANDO) {
    o->querHash = 1;
    nasce = precisaFio(o);
  }
  SDL_UnlockMutex(mtx);
  if (apagar[0]) remove(apagar);
  if (nasce) nascerFio(o);
}

void outraver_info(int i, OvInfo *x) {
  Ov *o;
  int temApk;
  memset(x, 0, sizeof *x);
  if (!valida(i)) return;
  o = &ov[i];
  if (!o->leu) lerInstalado(i, SDL_GetTicks());   // a busca dos Ajustes mostra a linha fora da pagina
  SDL_LockMutex(mtx);
  x->estado = o->estado; x->pct = o->pct; x->lista = o->lista; x->faltaMb = o->faltaMb;
  x->acao = ov_acao(i, &o->inst, &o->rel, &x->outraBuild);
  // Quem troca de chave a cada versao (cert NULL) nunca atualiza por cima; com o
  // APK da pagina ja aqui, vale a assinatura dele.
  temApk = o->arq[0] && !strcmp(o->arqHash, o->rel.hash);
  x->tiraAntes = o->estado == OVE_REMOVER ||
    ((x->acao == OVA_ATUALIZAR || x->acao == OVA_TROCAR) && saiAntes(o, temApk ? o->arqCert : ov_fonte(i)->cert));
  snprintf(x->instalada, sizeof x->instalada, "%s", o->inst.versao);
  snprintf(x->nova, sizeof x->nova, "%s", o->rel.versao);
  x->novaMs = o->rel.ms;
  x->mb = (int)((o->rel.bytes + (1 << 19)) >> 20);
  x->logGer = o->logGer;
  SDL_UnlockMutex(mtx);
}

char *outraver_log(int i) {
  char *c = NULL;
  if (!valida(i)) return NULL;
  SDL_LockMutex(mtx);
  if (ov[i].log) c = strdup(ov[i].log);
  SDL_UnlockMutex(mtx);
  return c;
}

int outraver_botoes(const OvInfo *o, int b[OV_BOTOES]) {
  int n = 0, tem = o->instalada[0] != 0, por = tem && o->acao != OVA_TROCAR ? OVB_ATUALIZAR : OVB_INSTALAR;
  switch (o->estado) {
    case OVE_BAIXANDO: b[n++] = OVB_CANCELAR; break;
    case OVE_CONFERINDO: break;
    case OVE_PRONTO: case OVE_PERMISSAO: b[n++] = por; break;
    case OVE_REMOVER: b[n++] = OVB_REMOVER; break;
    case OVE_SEM_ESPACO: case OVE_NAO_CONFERE: case OVE_FALHOU: b[n++] = OVB_REPETIR; break;
    default:
      if (o->acao == OVA_INSTALAR || o->acao == OVA_ATUALIZAR || o->acao == OVA_TROCAR) b[n++] = por;
      else if (o->lista == OVC_SEM_RESPOSTA && !tem) b[n++] = OVB_REPETIR;
  }
  if (tem) b[n++] = OVB_ABRIR;
  if (tem && o->estado == OVE_PARADO && o->acao == OVA_ABRIR && o->lista == OVC_SEM_RESPOSTA) b[n++] = OVB_REPETIR;
  return n;
}

static void abrirInstalador(Ov *o) {
  char cam[sizeof o->arq];
  int r;
  SDL_LockMutex(mtx);
  memcpy(cam, o->arq, sizeof cam);
  o->abrirSozinho = o->removendo = 0;
  o->entregue = 1;
  o->entregueMs = o->inst.instalado ? o->inst.ms : 0;
  SDL_UnlockMutex(mtx);
  r = cam[0] ? android_instalar_outro_apk(cam) : 0;
  SDL_LockMutex(mtx);
  o->estado = r == 1 ? OVE_PRONTO : r == 2 ? OVE_PERMISSAO : OVE_FALHOU;
  if (r != 1) o->entregue = 0;
  if (!r) o->arq[0] = 0;           // pode ter saido com "Limpar cache": o proximo OK baixa de novo
  SDL_UnlockMutex(mtx);
  if (!r && cam[0]) remove(cam);
}

// O Android deixa instalar? Senao, a tela dele abriu (falta permitir) ou nao ha
// como (o aparelho nao tem essa tela, ou o perfil nao pode instalar apps).
static int instalarPermitido(Ov *o) {
  int r = android_pode_instalar();
  if (r != 1) por(o, r == 2 ? OVE_PERMISSAO : OVE_FALHOU, 0);
  return r == 1;
}

// A ANTIGA SO SAI COM A NOVA PRONTA PARA ENTRAR: o arquivo esta no disco
// (lerInstalado acabou de olhar) e o Android deixa instalar.
static void removerAntiga(int i) {
  Ov *o = &ov[i];
  if (!instalarPermitido(o)) return;
  SDL_LockMutex(mtx); o->removendo = 1; SDL_UnlockMutex(mtx);
  if (android_remover_app(ov_fonte(i)->pacote)) return;
  SDL_LockMutex(mtx); o->removendo = 0; o->estado = OVE_FALHOU; SDL_UnlockMutex(mtx);
}

// `comLista`: antes, a lista de novo. A pagina pode ter trocado o arquivo desde
// a ultima vez, e entao o que se conhecia nunca conferiria.
static void baixarAgora(Ov *o, int comLista) {
  int pronto, sai, nasce;
  SDL_LockMutex(mtx);
  // Em OVE_PRONTO vale o que esta aqui, mesmo com outro na pagina (ver conferirPagina).
  pronto = o->arq[0] && (o->estado == OVE_PRONTO || !strcmp(o->arqHash, o->rel.hash));
  sai = pronto && saiAntes(o, o->arqCert);
  SDL_UnlockMutex(mtx);
  if (sai) { por(o, OVE_REMOVER, 0); return; }
  if (pronto) { abrirInstalador(o); return; }
  // A PERMISSAO ANTES DO DOWNLOAD: do Android 11 em diante, conceder a permissao
  // de instalar encerra o app, e o arranque seguinte apaga o APK baixado.
  if (!instalarPermitido(o)) return;
  SDL_LockMutex(mtx);
  if (comLista) { o->querLista = 1; o->lista = OVC_PROCURANDO; }
  o->querBaixar = 1; o->cancelar = 0; o->abrirSozinho = 1;
  o->estado = OVE_BAIXANDO; o->pct = 0;
  nasce = precisaFio(o);
  SDL_UnlockMutex(mtx);
  if (nasce) nascerFio(o);
}

void outraver_apertar(int i, int botao) {
  Ov *o;
  int estado, tem, sabe;
  if (!valida(i)) return;
  o = &ov[i];
  lerInstalado(i, SDL_GetTicks());   // pode ter mudado por fora
  SDL_LockMutex(mtx);
  estado = o->estado; tem = o->inst.instalado; sabe = o->rel.versao[0] != 0;
  if (botao == OVB_CANCELAR && estado == OVE_BAIXANDO) {
    o->abrirSozinho = 0;
    // Em "Tentar de novo" o fio pede antes a lista, e com o GitHub mudo isso leva ate 40 s. O
    // download que ainda nao comecou sai da fila agora, sem esperar por ela.
    if (o->querBaixar) { o->querBaixar = o->cancelar = 0; o->estado = OVE_PARADO; o->pct = 0; }
    else o->cancelar = 1;
  }
  SDL_UnlockMutex(mtx);
  if (estado == OVE_BAIXANDO || estado == OVE_CONFERINDO) { if (botao != OVB_ABRIR) return; }
  switch (botao) {
    case OVB_ABRIR:
      if (tem) android_abrir_app(ov_fonte(i)->pacote);
      break;
    case OVB_REMOVER:
      if (estado == OVE_REMOVER) removerAntiga(i);
      break;
    case OVB_REPETIR:
      if (!sabe || estado == OVE_PARADO) { por(o, OVE_PARADO, 0); pedirLista(o); break; }
      baixarAgora(o, 1);
      break;
    case OVB_INSTALAR: case OVB_ATUALIZAR:
      if (sabe || estado == OVE_PRONTO) baixarAgora(o, 0);
      break;
    default: break;
  }
}

// Com o mutex: o recado que a pessoa ja leu (nao deu, falta permitir) sai.
static void esquecerRecado(Ov *o) {
  if (o->estado >= OVE_SEM_ESPACO) o->estado = OVE_PARADO;
  if (o->estado == OVE_PERMISSAO) o->estado = o->arq[0] ? OVE_PRONTO : OVE_PARADO;
}

void outraver_cartao(int i) {
  Ov *o;
  Uint32 agora = SDL_GetTicks();
  int velha;
  if (!valida(i)) return;
  o = &ov[i];
  cartaoAgora = i;
  lerInstalado(i, agora);
  SDL_LockMutex(mtx);
  esquecerRecado(o);
  velha = o->lista != OVC_PROCURANDO && (o->lista != OVC_OK || passou(agora, o->listaTk, OV_VELHA_MS));
  SDL_UnlockMutex(mtx);
  if (velha) pedirLista(o);
}

void outraver_passo(Uint32 agora, int naTela, int cartao) {
  int i, voltou = !temPasso || passou(agora, ultPasso, OV_AUSENTE_MS);
  if (!garantir()) return;
  temPasso = 1; ultPasso = agora; cartaoAgora = cartao;
  for (i = 0; i < OV_N; i++) {
    Ov *o = &ov[i];
    int ver = naTela || cartao == i, instalar, vence;
    SDL_LockMutex(mtx);
    if (voltou || cartao != i) o->abrirSozinho = 0;
    if (cartao != i && voltou) esquecerRecado(o);
    if (cartao != i) acabarRemocao(o);
    SDL_UnlockMutex(mtx);
    if (ver && (!o->leu || voltou || passou(agora, o->leuTk, OV_LER_MS))) lerInstalado(i, agora);
    SDL_LockMutex(mtx);
    if (voltou && o->estado == OVE_REMOVER) acabarRemocao(o);   // disse nao na tela do Android
    instalar = o->abrirSozinho && o->estado == OVE_PRONTO && !o->fio;
    vence = ver && o->lista != OVC_PROCURANDO &&
            (o->lista == OVC_NUNCA ||
             passou(agora, o->listaTk, o->lista == OVC_OK ? OV_REPETIR_MS : OV_REPETIR_FALHA_MS));
    SDL_UnlockMutex(mtx);
    if (instalar) abrirInstalador(o);
    else if (vence) pedirLista(o);
  }
}
#else
typedef int outraver_so_no_android;   // ISO C nao aceita arquivo vazio
#endif
