// Ver celular.h para o porque e as regras de seguranca.
#include "celular.h"
#include "posterprov.h"
#include <string.h>

#ifdef __EMSCRIPTEN__
int  celular_disponivel(void) { return 0; }
int  celular_abrir(const char *t) { (void)t; return 0; }
void celular_fechar(void) {}
int  celular_estado(void) { return CEL_PARADO; }
const char *celular_url(void) { return ""; }
int  celular_pegar(char *d, size_t n) { (void)d; (void)n; return 0; }
int  celular_porta(void) { return 0; }
int  celular_modo_pin(void) { return 0; }
const char *celular_pin(void) { return ""; }
const char *celular_endereco(void) { return ""; }
const char *celular_endereco_nome(void) { return ""; }
int  celular_segundos_restantes(void) { return 0; }
#else

#include "idioma.h"
int ajustes_idioma(void);   // ajustes.h puxa SDL; so o idioma interessa aqui
#include "idiomacod.h"
int ajustes_cel_modo(void);
int ajustes_cel_porta(void);
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0   // Mac: SO_NOSIGPIPE no socket
#endif

#define CEL_TOKEN_N   8
#define CEL_CAB_MAX   8192     // cabecalhos de um pedido
#define CEL_PRAZO_MS  5000     // um pedido inteiro, do accept ao fim do corpo

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_t fio;
static int fioVivo, ouvir = -1, acorda[2] = { -1, -1 }, porta;
static volatile int estado = CEL_PARADO;
static char token[CEL_TOKEN_N + 1], url[96], hostLan[64], hostLocal[64], origem[96];
static char recebido[CEL_CORPO_MAX + 1];
static int  modoPin, tentativas;
static char pin[5], endereco[64];
// NUVIO.LOCAL (codigo rapido): um responder mDNS minimo, so enquanto o cartao
// esta aberto. Responde UMA pergunta, "quem e nuvio.local?" (tipo A), com o IP
// da TV; nada mais, e nunca pergunta nada a ninguem. O Android so entrega
// multicast com a MulticastLock (Transmissao.kt a segura com "Receber
// transmissoes" ligado); sem ela o nome so nao resolve e o IP continua valendo.
static int  mdns = -1;
static unsigned char meuIp[4];
static char hostMdns[64], enderecoNome[64];
static int  temRecebido;
static time_t expira;
// Montadas na abertura (thread do app, por causa do i18n); o fio so le.
static char pagina[12288], pagEnviado[8192], pagUsado[8192];

int celular_disponivel(void) { return 1; }
int celular_estado(void) { return estado; }
int celular_porta(void) { return porta; }
const char *celular_url(void) { return estado == CEL_ESPERANDO ? url : ""; }
int celular_modo_pin(void) { return modoPin; }
const char *celular_pin(void) { return estado == CEL_ESPERANDO && modoPin ? pin : ""; }
const char *celular_endereco(void) { return estado == CEL_ESPERANDO ? endereco : ""; }
const char *celular_endereco_nome(void) { return estado == CEL_ESPERANDO ? enderecoNome : ""; }
int celular_segundos_restantes(void) {
  long r = estado == CEL_ESPERANDO ? (long)(expira - time(NULL)) : 0;
  return r > 0 ? (int)r : 0;
}

int celular_pegar(char *dst, size_t n) {
  int r = 0;
  pthread_mutex_lock(&trava);
  if (temRecebido) {
    if (dst && n) snprintf(dst, n, "%s", recebido);
    memset(recebido, 0, sizeof recebido);
    temRecebido = 0;
    r = 1;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

// --- IP da LAN ------------------------------------------------------------------
static int privado(in_addr_t a) {
  unsigned long h = ntohl(a);
  return (h >> 24) == 10 || (h >> 20) == 0xAC1 || (h >> 16) == 0xC0A8;
}
// 100.64.0.0/10, the carrier-grade NAT range (tester's C3, 11/11/2026: the
// TV's only address was 100.80.x.x, from a provider handing that range to
// home networks; VPNs such as Tailscale use it too). Not reachable from the
// internet; only taken when the TV has no private address, and the page
// still needs the secret in the QR code.
static int cgnat(in_addr_t a) {
  unsigned long h = ntohl(a);
  return (h >> 22) == (0x64400000UL >> 22);
}

// A ROTA PADRAO DIZ QUAL INTERFACE A TV USA: connect() num socket UDP so
// escolhe a rota, nao manda pacote nenhum (192.0.2.1 e TEST-NET, ninguem
// responde nem recebe). Sem rota padrao (rede so local), a primeira interface
// IPv4 privada que estiver de pe.
static int ipLan(char *dst, size_t n) {
  struct sockaddr_in alvo, eu;
  socklen_t tam = sizeof eu;
  struct ifaddrs *lista = NULL, *i;
  int s = socket(AF_INET, SOCK_DGRAM, 0), ok = 0;
  in_addr_t achou = 0;
  if (s >= 0) {
    memset(&alvo, 0, sizeof alvo);
    alvo.sin_family = AF_INET;
    alvo.sin_port = htons(9);
    inet_pton(AF_INET, "192.0.2.1", &alvo.sin_addr);
    if (!connect(s, (struct sockaddr *)&alvo, sizeof alvo) &&
        !getsockname(s, (struct sockaddr *)&eu, &tam) && privado(eu.sin_addr.s_addr))
      achou = eu.sin_addr.s_addr;
    close(s);
  }
  if (!achou && !getifaddrs(&lista)) {
    in_addr_t reserva = 0;   /* first CGNAT address: used only with no private one */
    for (i = lista; i; i = i->ifa_next) {
      in_addr_t a;
      if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET) continue;
      if (!(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
      a = ((struct sockaddr_in *)i->ifa_addr)->sin_addr.s_addr;
      if (privado(a)) { achou = a; break; }
      if (!reserva && cgnat(a)) reserva = a;
    }
    freeifaddrs(lista);
    if (!achou && reserva) {
      achou = reserva;
      puts("[celular] no private address: using the carrier-grade NAT one (100.64.0.0/10)");
    }
  }
  if (achou) {
    struct in_addr a; a.s_addr = achou;
    ok = inet_ntop(AF_INET, &a, dst, (socklen_t)n) != NULL;
  }
  return ok;
}

// --- token ----------------------------------------------------------------------
// 31 simbolos sem os que se confundem (0/o, 1/l/i): quem nao tem camera digita
// o endereco. 8 deles = 39 bits.
static int gerarToken(void) {
  static const char A[] = "abcdefghjkmnpqrstuvwxyz23456789";
  unsigned char b[CEL_TOKEN_N * 2];
  int f = open("/dev/urandom", O_RDONLY), i, k = 0;
  size_t lidos = 0;
  if (f < 0) return 0;
  while (lidos < sizeof b) {
    ssize_t r = read(f, b + lidos, sizeof b - lidos);
    if (r <= 0) { close(f); return 0; }
    lidos += (size_t)r;
  }
  close(f);
  // Rejeicao (248 = 8 x 31) para nao enviesar os primeiros simbolos.
  for (i = 0; i < (int)sizeof b && k < CEL_TOKEN_N; i++)
    if (b[i] < 248) token[k++] = A[b[i] % 31];
  token[k] = 0;
  memset(b, 0, sizeof b);
  return k == CEL_TOKEN_N;
}

// PIN de 4 digitos, uniforme (rejeicao: 250 = 25 x 10).
static int gerarPin(void) {
  unsigned char b[16];
  int f = open("/dev/urandom", O_RDONLY), k = 0;
  size_t lidos = 0;
  if (f < 0) return 0;
  while (lidos < sizeof b) {
    ssize_t r = read(f, b + lidos, sizeof b - lidos);
    if (r <= 0) { close(f); return 0; }
    lidos += (size_t)r;
  }
  close(f);
  for (size_t i = 0; i < sizeof b && k < 4; i++) if (b[i] < 250) pin[k++] = (char)('0' + b[i] % 10);
  pin[k] = 0;
  memset(b, 0, sizeof b);
  return k == 4;
}

// --- paginas --------------------------------------------------------------------
static void escapar(char *dst, size_t n, const char *s) {
  size_t k = 0;
  for (; s && *s && k + 7 < n; s++) {
    const char *e = NULL;
    switch (*s) {
      case '<': e = "&lt;"; break;   case '>': e = "&gt;"; break;
      case '&': e = "&amp;"; break;  case '"': e = "&quot;"; break;
      case '\'': e = "&#39;"; break;
    }
    if (e) { size_t m = strlen(e); memcpy(dst + k, e, m); k += m; }
    else dst[k++] = *s;
  }
  dst[k] = 0;
}

// A PAGINA NO CELULAR, na linguagem 2.0 (ilha): fundo quase preto com UMA luz
// suave na cor de realce da TV num canto, e o conteudo num cartao-ilha (raio
// grande, sombra curta, sem contorno). A cor de realce entra por variaveis CSS
// (--a, --at, --l: ver estiloAcento). Tudo embutido: a pagina vem da TV pela
// rede local e a CSP abaixo (default-src 'none') nao deixa buscar nada, nem
// fonte nem imagem.
#define CEL_ESTILO \
  "<meta name=viewport content='width=device-width,initial-scale=1'>" \
  "<meta name=theme-color content='#0b0c0f'>" \
  "<style>*{box-sizing:border-box}html{background:#0b0c0f}" \
  "body{margin:0;min-height:100vh;font:17px -apple-system,system-ui,sans-serif;color:#fff;" \
  "background:radial-gradient(80%% 50%% at 100%% 0%%,var(--l) 0%%,rgba(7,8,11,0) 70%%)," \
  "radial-gradient(70%% 45%% at 0%% 100%%,var(--l2) 0%%,rgba(7,8,11,0) 70%%),#07080b;" \
  "background-attachment:fixed;overflow-x:hidden}" \
  "main{max-width:540px;margin:24px auto;width:calc(100%% - 32px);padding:30px 24px 26px;border-radius:30px;" \
  "background:linear-gradient(140deg,rgba(255,255,255,.14),rgba(255,255,255,.05) 45%%,rgba(255,255,255,.08));" \
  "-webkit-backdrop-filter:blur(30px) saturate(170%%);backdrop-filter:blur(30px) saturate(170%%);" \
  "border:1px solid rgba(255,255,255,.16);box-shadow:inset 0 1px 0 rgba(255,255,255,.3),0 24px 60px rgba(0,0,0,.5)}" \
  "label{display:block;font:700 12px system-ui,sans-serif;letter-spacing:.12em;color:rgba(255,255,255,.6);margin:0 0 8px}" \
  ".pin{display:block;width:100%%;font:800 34px ui-monospace,monospace;letter-spacing:.5em;text-align:center;padding:14px 0 14px .5em;" \
  "border-radius:18px;border:1px solid rgba(255,255,255,.18);background:rgba(255,255,255,.08);color:#fff;outline:0;" \
  "box-shadow:inset 0 1px 0 rgba(255,255,255,.25),inset 0 -3px 0 var(--a);margin:0 0 18px}" \
  ".err{color:#ffb4b4;font-weight:600}" \
  ".k{font:600 12px system-ui,sans-serif;letter-spacing:.16em;color:rgba(255,255,255,.5);margin:0 0 10px}" \
  "h1{font-size:26px;line-height:1.2;font-weight:600;margin:0 0 12px;color:#fff}" \
  "p{color:rgba(255,255,255,.62);margin:0 0 20px;line-height:1.45}" \
  "textarea{display:block;width:100%%;min-height:9em;font:19px ui-monospace,monospace;padding:16px;border-radius:18px;" \
  "border:1px solid rgba(255,255,255,.16);background:rgba(0,0,0,.25);color:#fff;outline:0}" \
  "textarea:focus{box-shadow:0 0 0 2px var(--a)}" \
  "textarea::placeholder{color:rgba(255,255,255,.4)}" \
  "button{font:600 18px system-ui,sans-serif;padding:16px 22px;border-radius:999px;border:0;margin-top:14px;cursor:pointer}" \
  ".ok{background:var(--a);color:var(--at);width:100%%}" \
  ".ok:active{transform:scale(.98)}" \
  ".sec{background:rgba(255,255,255,.10);color:#fff}.r{display:flex;gap:8px}" \
  ".v{display:flex;flex-direction:column;align-items:center;text-align:center;margin-top:18vh}" \
  ".c{width:84px;height:84px;border-radius:50%%;background:var(--a);color:var(--at);font:700 44px system-ui;" \
  "display:flex;align-items:center;justify-content:center;margin:0 0 22px}" \
  ".v h1{margin:0}</style>"

#define CEL_MARCA "<div class=k>NUVIO LEGACY</div>"

// A cor de realce da TV como variaveis CSS: --a (cor), --at (tinta do rotulo
// sobre ela: preto ou branco pela luminancia) e --l (a luz do canto).
void ajustes_acento(float *r, float *g, float *b);
int  ajustes_tinta_foco(void);
static void estiloAcento(char *dst, size_t n) {
  float r = 0.9f, g = 0.9f, b = 0.9f;
  int R, G, B;
  ajustes_acento(&r, &g, &b);
  R = (int)(r * 255.0f + 0.5f); G = (int)(g * 255.0f + 0.5f); B = (int)(b * 255.0f + 0.5f);
  R = R < 0 ? 0 : R > 255 ? 255 : R; G = G < 0 ? 0 : G > 255 ? 255 : G; B = B < 0 ? 0 : B > 255 ? 255 : B;
  snprintf(dst, n, "<style>:root{--a:#%02x%02x%02x;--at:%s;--l:rgba(%d,%d,%d,.38);--l2:rgba(%d,%d,%d,.2)}</style>",
           R, G, B, ajustes_tinta_foco() > 128 ? "#fff" : "#111", R, G, B, R, G, B);
}

// Os textos da pagina, traduzidos na abertura (fio do app); o fio do servidor
// so monta (montarForm com o aviso do PIN errado).
static char pT[256], pH1[256], pPh[256], pColar[96], pEnviar[128], pCel[128], pCv[160], pRotPin[96],
            pErroFmt[160], pBloq[384];
static int  pLang;
static void montarForm(const char *aviso) {
  char av[256] = "", campoPin[512] = "";
  if (aviso && *aviso) snprintf(av, sizeof av, "<p class=err>%s</p>", aviso);
  if (modoPin)
    snprintf(campoPin, sizeof campoPin,
      "<label for=p>%s</label><input class=pin id=p name=p inputmode=numeric pattern='[0-9]{4}' maxlength=4 "
      "autocomplete=one-time-code required autofocus>", pRotPin);
  // FORMULARIO COMUM, sem fetch: funciona em qualquer navegador de celular, com
  // ou sem JS. O unico JS e o botao Colar, que so aparece onde a area de
  // transferencia existe (no http da LAN o Safari e o Chrome a escondem: la a
  // pessoa toca e segura no campo).
  snprintf(pagina, sizeof pagina,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main>" CEL_MARCA "<h1>%s</h1><p>%s</p>%s"
    "<form method=post action='/%s' accept-charset=utf-8>%s"
    "<textarea name=t id=t maxlength=%d autocapitalize=off autocomplete=off autocorrect=off "
    "spellcheck=false placeholder='%s'%s></textarea>"
    "<div class=r><button type=button class=sec id=c hidden>%s</button></div>"
    "<button class=ok>%s</button></form></main>"
    "<script>var c=document.getElementById('c'),t=document.getElementById('t');"
    "if(navigator.clipboard&&navigator.clipboard.readText){c.hidden=false;"
    "c.onclick=function(){navigator.clipboard.readText().then(function(x){t.value=x;}).catch(function(){t.focus();});};}"
    "</script></body></html>",
    idioma_iso(pLang), pCel, pCv, pT, pH1, av, modoPin ? "" : token, campoPin, PP_MODELO_MAX - 1, pPh,
    modoPin ? "" : " autofocus", pColar, pEnviar);
}

static void montarPaginas(const char *titulo) {
  char t[256], h1[256], ph[256], colar[96], enviar[128], fim[384], usado[384], cel[128], cv[160];
  int lang = ajustes_idioma();
  estiloAcento(cv, sizeof cv);
  escapar(t, sizeof t, i18n(titulo && *titulo ? titulo : "Digitar pelo celular"));
  escapar(cel, sizeof cel, i18n("Digitar pelo celular"));
  escapar(h1, sizeof h1, i18n("Cole ou digite o texto e envie. Ele aparece no campo da TV."));
  escapar(ph, sizeof ph, i18n("Toque e segure para colar"));
  escapar(colar, sizeof colar, i18n("Colar"));
  escapar(enviar, sizeof enviar, i18n("Enviar para a TV"));
  escapar(fim, sizeof fim, i18n("Enviado. Confira na TV."));
  escapar(usado, sizeof usado, i18n("Este endereço expirou ou já foi usado. Gere outro na TV."));
  if (modoPin) escapar(h1, sizeof h1, i18n("Digite o PIN que aparece na TV e o texto, e envie."));
  escapar(pRotPin, sizeof pRotPin, i18n("PIN da TV"));
  escapar(pErroFmt, sizeof pErroFmt, i18n("PIN errado. Tentativas restantes: %d"));
  escapar(pBloq, sizeof pBloq, i18n("Bloqueado: PINs errados demais. Abra o cartão de novo na TV."));
  snprintf(pT, sizeof pT, "%s", t); snprintf(pH1, sizeof pH1, "%s", h1); snprintf(pPh, sizeof pPh, "%s", ph);
  snprintf(pColar, sizeof pColar, "%s", colar); snprintf(pEnviar, sizeof pEnviar, "%s", enviar);
  snprintf(pCel, sizeof pCel, "%s", cel); snprintf(pCv, sizeof pCv, "%s", cv); pLang = lang;
  montarForm(NULL);
  snprintf(pagEnviado, sizeof pagEnviado,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main class=v><div class=c>&#10003;</div>" CEL_MARCA
    "<h1>%s</h1></main></body></html>",
    idioma_iso(lang), cel, cv, fim);
  snprintf(pagUsado, sizeof pagUsado,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main>" CEL_MARCA "<h1>%s</h1></main></body></html>",
    idioma_iso(lang), cel, cv, usado);
}

// --- mDNS -----------------------------------------------------------------------
static void mdnsAbrir(const char *ip) {
  struct sockaddr_in a;
  struct ip_mreq m;
  int um = 1;
  mdns = socket(AF_INET, SOCK_DGRAM, 0);
  if (mdns < 0) return;
  setsockopt(mdns, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
#ifdef SO_REUSEPORT
  setsockopt(mdns, SOL_SOCKET, SO_REUSEPORT, &um, sizeof um);
#endif
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET; a.sin_port = htons(5353); a.sin_addr.s_addr = htonl(INADDR_ANY);
  memset(&m, 0, sizeof m);
  if (bind(mdns, (struct sockaddr *)&a, sizeof a) ||
      inet_pton(AF_INET, "224.0.0.251", &m.imr_multiaddr) != 1 || inet_pton(AF_INET, ip, &m.imr_interface) != 1 ||
      setsockopt(mdns, IPPROTO_IP, IP_ADD_MEMBERSHIP, &m, sizeof m) || inet_pton(AF_INET, ip, meuIp) != 1) {
    close(mdns); mdns = -1;
    puts("[celular] nuvio.local indisponivel (mDNS)");
    return;
  }
  puts("[celular] nuvio.local no ar (mDNS)");
}
// Le um pedido; se for "nuvio.local" tipo A (ou ANY), responde com o IP.
static void mdnsAtender(void) {
  static const unsigned char NOME[] = { 5, 'n', 'u', 'v', 'i', 'o', 5, 'l', 'o', 'c', 'a', 'l', 0 };
  unsigned char b[512], r[64];
  struct sockaddr_in de, grupo;
  socklen_t t = sizeof de;
  ssize_t n = recvfrom(mdns, b, sizeof b, 0, (struct sockaddr *)&de, &t);
  size_t o = 12, k;
  int qd, pediu = 0;
  if (n < 12 || (b[2] & 0x80)) return;          // curto, ou e resposta
  qd = (b[4] << 8) | b[5];
  for (int q = 0; q < qd && o < (size_t)n; q++) {
    int igual = 1;
    unsigned tipo;
    size_t ini = o;
    while (o < (size_t)n && b[o] && !(b[o] & 0xC0)) o += 1 + b[o];
    if (o >= (size_t)n || (b[o] & 0xC0)) return;   // sem compressao em pergunta nossa
    o++;
    if (o + 4 > (size_t)n) return;
    if (o - ini != sizeof NOME) igual = 0;
    for (k = 0; igual && k < sizeof NOME; k++) {
      unsigned char c = b[ini + k];
      if (c >= 'A' && c <= 'Z') c = (unsigned char)(c + 32);
      if (c != NOME[k]) igual = 0;
    }
    tipo = (unsigned)((b[o] << 8) | b[o + 1]);
    o += 4;
    if (igual && (tipo == 1 || tipo == 255)) pediu = 1;
  }
  if (!pediu) return;
  memset(r, 0, sizeof r);
  r[2] = 0x84;                       // resposta autoritativa
  r[7] = 1;                          // 1 resposta
  memcpy(r + 12, NOME, sizeof NOME);
  k = 12 + sizeof NOME;
  r[k++] = 0; r[k++] = 1;            // tipo A
  r[k++] = 0x80; r[k++] = 1;         // classe IN, cache-flush
  r[k++] = 0; r[k++] = 0; r[k++] = 0; r[k++] = 120;   // TTL 120 s
  r[k++] = 0; r[k++] = 4;
  memcpy(r + k, meuIp, 4); k += 4;
  memset(&grupo, 0, sizeof grupo);
  grupo.sin_family = AF_INET; grupo.sin_port = htons(5353);
  inet_pton(AF_INET, "224.0.0.251", &grupo.sin_addr);
  sendto(mdns, r, k, 0, (struct sockaddr *)&grupo, sizeof grupo);
  if (ntohs(de.sin_port) != 5353) {  // pergunta "legada" (porta alta): responde direto
    r[0] = b[0]; r[1] = b[1];
    sendto(mdns, r, k, 0, (struct sockaddr *)&de, t);
  }
}

// --- HTTP -----------------------------------------------------------------------
static long agoraMs(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec * 1000L + tv.tv_usec / 1000;
}

// Espera `fd` ficar legivel ate `prazo` (ms absolutos), acordando no pipe de
// parada. 1 = legivel; 0 = prazo, parada ou erro.
static int esperar(int fd, long prazo) {
  for (;;) {
    struct pollfd p[2];
    long falta = prazo - agoraMs();
    int r;
    if (falta <= 0) return 0;
    p[0].fd = fd; p[0].events = POLLIN; p[0].revents = 0;
    p[1].fd = acorda[0]; p[1].events = POLLIN; p[1].revents = 0;
    r = poll(p, 2, (int)(falta > 500 ? 500 : falta));
    if (r < 0 && errno == EINTR) continue;
    if (r < 0 || (p[1].revents & POLLIN)) return 0;
    if (p[0].revents & (POLLIN | POLLHUP | POLLERR)) return 1;
  }
}

static void enviarTudo(int c, const char *b, size_t n) {
  while (n) {
    ssize_t w = send(c, b, n, MSG_NOSIGNAL);
    if (w <= 0) return;
    b += w; n -= (size_t)w;
  }
}

static void responder(int c, int cod, const char *corpo) {
  char cab[640];
  const char *txt = cod == 200 ? "OK" : cod == 403 ? "Forbidden" : cod == 404 ? "Not Found"
                  : cod == 405 ? "Method Not Allowed" : cod == 410 ? "Gone"
                  : cod == 413 ? "Payload Too Large" : "Bad Request";
  size_t n = corpo ? strlen(corpo) : 0;
  int k = snprintf(cab, sizeof cab,
    "HTTP/1.1 %d %s\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %zu\r\n"
    "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nReferrer-Policy: same-origin\r\n"
    "X-Frame-Options: DENY\r\n"
    "Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; "
    "script-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'\r\n"
    "%sConnection: close\r\n\r\n", cod, txt, n, cod == 405 ? "Allow: GET, POST\r\n" : "");
  enviarTudo(c, cab, (size_t)k);
  if (n) enviarTudo(c, corpo, n);
}

// Valor do cabecalho `nome` (sem diferenciar caixa) em `cab`, copiado para dst.
static int cabecalho(const char *cab, const char *nome, char *dst, size_t n) {
  size_t m = strlen(nome);
  const char *p = cab;
  while ((p = strstr(p, "\r\n")) != NULL) {
    p += 2;
    if (!strncasecmp(p, nome, m) && p[m] == ':') {
      const char *v = p + m + 1, *f;
      while (*v == ' ' || *v == '\t') v++;
      f = strstr(v, "\r\n");
      if (!f) f = v + strlen(v);
      snprintf(dst, n, "%.*s", (int)(f - v), v);
      return 1;
    }
  }
  return 0;
}

static int hex(int c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
       : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

// Campo `nome` (uma letra) de um corpo x-www-form-urlencoded, decodificado em dst.
static void campo(const char *corpo, char nome, char *dst, size_t n) {
  const char *p = corpo;
  size_t k = 0;
  dst[0] = 0;
  while (p && *p) {
    if (p[0] == nome && p[1] == '=') {
      p += 2;
      while (*p && *p != '&' && k + 1 < n) {
        if (*p == '+') { dst[k++] = ' '; p++; }
        else if (*p == '%' && hex(p[1]) >= 0 && hex(p[2]) >= 0) {
          dst[k++] = (char)(hex(p[1]) * 16 + hex(p[2])); p += 3;
        } else dst[k++] = *p++;
      }
      break;
    }
    p = strchr(p, '&');
    if (p) p++;
  }
  dst[k] = 0;
}

// Tira espaco/quebra das pontas: o celular cola "chave\n" e o teclado do
// Android completa com espaco.
static void aparar(char *s) {
  size_t i = 0, n = strlen(s);
  while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0;
  while (s[i] && isspace((unsigned char)s[i])) i++;
  if (i) memmove(s, s + i, n - i + 1);
}

// Atende UMA conexao. 1 = recebeu o texto (o servidor pode fechar).
static int atender(int c, int *erros) {
  static char cab[CEL_CAB_MAX + 1], corpo[CEL_CORPO_MAX * 3 + 1];
  char metodo[8], caminho[128], host[96], orig[128], tam[24], tipo[96];
  long prazo = agoraMs() + CEL_PRAZO_MS, cl;
  size_t n = 0, fimCab, temCorpo;
  char *sep;
  int r;
  memset(cab, 0, sizeof cab);
  for (;;) {
    ssize_t k;
    if (n >= CEL_CAB_MAX) { responder(c, 400, NULL); return 0; }
    if (!esperar(c, prazo)) return 0;
    k = recv(c, cab + n, CEL_CAB_MAX - n, 0);
    if (k <= 0) return 0;
    n += (size_t)k; cab[n] = 0;
    if ((sep = strstr(cab, "\r\n\r\n")) != NULL) break;
  }
  fimCab = (size_t)(sep - cab) + 4;
  temCorpo = n - fimCab;
  *sep = 0;   // cab agora e so a linha do pedido + cabecalhos
  if (sscanf(cab, "%7s %127s", metodo, caminho) != 2) { responder(c, 400, NULL); return 0; }

  // HOST E ORIGIN: so o endereco do QR (ou o 127.0.0.1 dos testes). Um site
  // aberto no celular que tentasse falar com a TV por outro nome (rebinding)
  // ou de outra origem para aqui.
  if (!cabecalho(cab, "Host", host, sizeof host) ||
      (strcmp(host, hostLan) && strcmp(host, hostLocal) && (!hostMdns[0] || strcasecmp(host, hostMdns)))) {
    puts("[celular] recusado: Host de fora");
    responder(c, 403, pagUsado);
    return 0;
  }
  if (cabecalho(cab, "Origin", orig, sizeof orig)) {
    char o2[96];
    char o3[96];
    snprintf(o2, sizeof o2, "http://%s", hostLocal);
    snprintf(o3, sizeof o3, "http://%s", hostMdns[0] ? hostMdns : hostLocal);
    // "Referrer-Policy: same-origin" (e nao no-referrer) e o que faz o
    // navegador mandar o Origin de verdade no POST do formulario: com
    // no-referrer o Chrome manda "Origin: null" e o envio era recusado
    // (medido no Chrome, 02/10).
    if (strcmp(orig, origem) && strcmp(orig, o2) && strcasecmp(orig, o3)) {
      puts("[celular] recusado: Origin de fora");
      responder(c, 403, pagUsado);
      return 0;
    }
  }
  { char *q = strchr(caminho, '?'); if (q) *q = 0; }
  // Codigo rapido: so "/" (o PIN e o segredo); link: so "/<token>".
  if (caminho[0] != '/' || strcmp(caminho + 1, modoPin ? "" : token)) {
    // O favicon que todo navegador pede nao e tentativa de adivinhar o token.
    if (strcmp(caminho, "/favicon.ico")) (*erros)++;
    responder(c, 404, NULL);
    return 0;
  }
  if (!strcmp(metodo, "GET") || !strcmp(metodo, "HEAD")) {
    // Sem IP de quem pediu: so que a pagina chegou ao celular. E esta linha
    // que diz, no log de uma LG/Samsung, se a rede da TV deixa entrar.
    if (metodo[0] == 'G') puts("[celular] pagina aberta");
    responder(c, 200, metodo[0] == 'G' ? pagina : NULL);
    return 0;
  }
  if (strcmp(metodo, "POST")) { responder(c, 405, NULL); return 0; }

  // POST: tamanho declarado, dentro do teto, e corpo de formulario.
  if (!cabecalho(cab, "Content-Length", tam, sizeof tam)) { responder(c, 400, pagUsado); return 0; }
  cl = strtol(tam, NULL, 10);
  // Urlencoded triplica no pior caso (%XX); o teto e do texto DECODIFICADO.
  if (cl < 0 || cl > CEL_CORPO_MAX * 3) { responder(c, 413, NULL); return 0; }
  if (cabecalho(cab, "Content-Type", tipo, sizeof tipo) &&
      strncasecmp(tipo, "application/x-www-form-urlencoded", 33)) { responder(c, 400, NULL); return 0; }
  if (temCorpo > (size_t)cl) temCorpo = (size_t)cl;
  memcpy(corpo, cab + fimCab, temCorpo);
  while ((long)temCorpo < cl) {
    ssize_t k;
    if (!esperar(c, prazo)) return 0;
    k = recv(c, corpo + temCorpo, (size_t)cl - temCorpo, 0);
    if (k <= 0) return 0;
    temCorpo += (size_t)k;
  }
  corpo[temCorpo] = 0;
  // CODIGO RAPIDO: o PIN antes de tudo. Errado conta; CEL_PIN_TENTATIVAS erros
  // fecham o servidor (o cartao da TV diz "bloqueado" e o OK gera outro PIN).
  if (modoPin) {
    char p[8];
    int ok;
    campo(corpo, 'p', p, sizeof p);
    ok = strlen(p) == 4 && ((p[0] ^ pin[0]) | (p[1] ^ pin[1]) | (p[2] ^ pin[2]) | (p[3] ^ pin[3])) == 0;
    memset(p, 0, sizeof p);
    if (!ok) {
      char av[200];
      memset(corpo, 0, temCorpo);
      if (++tentativas >= CEL_PIN_TENTATIVAS) {
        estado = CEL_FALHOU;
        puts("[celular] PIN errado demais: servidor fechado");
        snprintf(av, sizeof av, "%s", pBloq);
        montarForm(av);
        responder(c, 403, pagina);
        return 0;
      }
      printf("[celular] PIN errado (%d de %d)\n", tentativas, CEL_PIN_TENTATIVAS);
      snprintf(av, sizeof av, pErroFmt, CEL_PIN_TENTATIVAS - tentativas);
      montarForm(av);
      responder(c, 200, pagina);
      return 0;
    }
  }
  pthread_mutex_lock(&trava);
  campo(corpo, 't', recebido, sizeof recebido);
  aparar(recebido);
  r = recebido[0] != 0;
  temRecebido = r;
  if (r) estado = CEL_RECEBIDO;
  // NUNCA o texto: so o tamanho (campos de chave).
  printf("[celular] recebido %zu bytes\n", strlen(recebido));
  pthread_mutex_unlock(&trava);
  memset(corpo, 0, temCorpo);
  responder(c, 200, r ? pagEnviado : pagina);
  return r;
}

static void *servir(void *arg) {
  int erros = 0;
  (void)arg;
  while (estado == CEL_ESPERANDO) {
    struct pollfd p[3];
    int r;
    if (time(NULL) >= expira) { estado = CEL_EXPIROU; puts("[celular] expirou"); break; }
    p[0].fd = ouvir; p[0].events = POLLIN; p[0].revents = 0;
    p[1].fd = acorda[0]; p[1].events = POLLIN; p[1].revents = 0;
    p[2].fd = mdns; p[2].events = POLLIN; p[2].revents = 0;
    r = poll(p, mdns >= 0 ? 3 : 2, 500);
    if (r > 0 && mdns >= 0 && (p[2].revents & POLLIN)) mdnsAtender();
    if (r < 0 && errno == EINTR) continue;
    if (r < 0 || (p[1].revents & POLLIN)) break;
    if (p[0].revents & POLLIN) {
      int c = accept(ouvir, NULL, NULL);
      if (c < 0) continue;
#ifdef SO_NOSIGPIPE
      { int um = 1; setsockopt(c, SOL_SOCKET, SO_NOSIGPIPE, &um, sizeof um); }
#endif
      if (atender(c, &erros)) { close(c); break; }
      close(c);
      if (erros >= CEL_ERROS_MAX) {
        estado = CEL_FALHOU;
        puts("[celular] caminhos errados demais: servidor fechado");
        break;
      }
    }
  }
  return NULL;
}

void celular_fechar(void) {
  if (fioVivo) {
    if (acorda[1] >= 0) { char b = 1; ssize_t w = write(acorda[1], &b, 1); (void)w; }
    pthread_join(fio, NULL);
    fioVivo = 0;
  }
  if (ouvir >= 0) { close(ouvir); ouvir = -1; }
  if (mdns >= 0) { close(mdns); mdns = -1; }
  hostMdns[0] = enderecoNome[0] = 0;
  if (acorda[0] >= 0) { close(acorda[0]); close(acorda[1]); acorda[0] = acorda[1] = -1; }
  pthread_mutex_lock(&trava);
  memset(recebido, 0, sizeof recebido);
  temRecebido = 0;
  pthread_mutex_unlock(&trava);
  memset(token, 0, sizeof token);
  memset(pin, 0, sizeof pin);
  url[0] = endereco[0] = 0;
  porta = 0;
  estado = CEL_PARADO;
}

int celular_abrir(const char *titulo) {
  struct sockaddr_in a;
  socklen_t tam = sizeof a;
  char ip[48];
  int um = 1;
  celular_fechar();
  if (!ipLan(ip, sizeof ip)) { puts("[celular] sem IP de rede local"); return 0; }
  modoPin = ajustes_cel_modo() == 0;
  tentativas = 0;
  if (!gerarToken() || (modoPin && !gerarPin()) || pipe(acorda)) { acorda[0] = acorda[1] = -1; return 0; }
  ouvir = socket(AF_INET, SOCK_STREAM, 0);
  if (ouvir < 0) { celular_fechar(); return 0; }
  setsockopt(ouvir, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_ANY);   // a LAN e o 127.0.0.1 dos testes
  // Codigo rapido: a porta fixa (o endereco salvo no celular continua valendo);
  // ocupada por outro app, uma livre do sistema, e o cartao mostra a nova.
  a.sin_port = htons(modoPin ? (unsigned short)ajustes_cel_porta() : 0);
  if (modoPin && bind(ouvir, (struct sockaddr *)&a, sizeof a)) {
    printf("[celular] porta fixa ocupada (errno %d): outra livre\n", errno);
    a.sin_port = 0;
  } else if (modoPin) goto ligada;
  if (bind(ouvir, (struct sockaddr *)&a, sizeof a)) {
    printf("[celular] servidor nao subiu (errno %d)\n", errno);
    celular_fechar();
    return 0;
  }
ligada:
  if (listen(ouvir, 4) || getsockname(ouvir, (struct sockaddr *)&a, &tam)) {
    printf("[celular] servidor nao subiu (errno %d)\n", errno);
    celular_fechar();
    return 0;
  }
  porta = ntohs(a.sin_port);
  snprintf(hostLan, sizeof hostLan, "%s:%d", ip, porta);
  snprintf(hostLocal, sizeof hostLocal, "127.0.0.1:%d", porta);
  snprintf(origem, sizeof origem, "http://%s", hostLan);
  if (modoPin) snprintf(url, sizeof url, "http://%s/", hostLan);
  else snprintf(url, sizeof url, "http://%s/%s", hostLan, token);
  snprintf(endereco, sizeof endereco, "%s", hostLan);
  if (modoPin) {
    mdnsAbrir(ip);
    if (mdns >= 0) {
      snprintf(hostMdns, sizeof hostMdns, "nuvio.local:%d", porta);
      snprintf(enderecoNome, sizeof enderecoNome, "nuvio.local:%d", porta);
    }
  }
  montarPaginas(titulo);
  // O codigo rapido vale enquanto o cartao estiver aberto (30 min de teto);
  // o link, CEL_VALIDADE_S como sempre.
  expira = time(NULL) + (modoPin ? 1800 : CEL_VALIDADE_S);
  estado = CEL_ESPERANDO;
  if (pthread_create(&fio, NULL, servir, NULL)) { celular_fechar(); return 0; }
  fioVivo = 1;
  // Sem IP nem token no log: so que subiu.
  printf("[celular] servidor no ar (porta %d)\n", porta);
  return 1;
}
#endif
