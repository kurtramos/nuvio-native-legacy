// "Meu servidor" (src/lmstudio_lib.c) com a rede e o disco dublados: a biblioteca
// inteira vem, na ordem dos albuns mais novos, com e sem a busca vazia.
#include "../src/lmstudio_lib.h"
#include "../src/lmusica.h"
#include "../src/lmaddon.h"
#include "../src/idioma.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)
static int apagouSrv;
static Uint32 relogio = 1000;
Uint32 SDL_GetTicks(void) { return relogio; }
int perfis_ativo(void) { return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
int dados_apagar_prefixo(const char *p) { return !strcmp(p, "legacymusic-server-p") && ++apagouSrv; }
int dados_gravar_bin(const char *n, const void *c, long k) { (void)n; (void)c; (void)k; return 1; }
void lmaddon_definir_casa(const LmaCasa *c) { (void)c; }
const char *i18n(const char *s) { return s; }
char *lmus_kotlin(const char *a, const char *b) { (void)a; (void)b; return NULL; }
void lmus_definir_resolvedor_externo(LmusResolvedorExt fn) { (void)fn; }
void lmus_definir_hist_externo(LmusHistExt fn) { (void)fn; }

// O servidor: `ALB` albuns de 7 faixas; al0 e o mais novo. Teto de `teto` por pagina.
enum { FX = 7 };
static int ALB = 700, comBusca = 1, comLista = 1, teto = 500, pedAlbum, ignoraPos, semBuscaNaPos = -1;
static int caiEm = -1, perdidos;        // depois de `caiEm` pedidos a rede cai (-1: nao cai)
static long num(const char *u, const char *k) { const char *p = strstr(u, k); return p ? atol(p + strlen(k)) : 0; }
static int umaFaixa(char *b, int a, int f) {   // o nome do album se repete de 350 em 350
  return sprintf(b, "{\"id\":\"s%d-%d\",\"title\":\"T%d\",\"artist\":\"A%d\",\"album\":\"Album %d\",\"albumId\":\"al%d\",\"coverArt\":\"c%d\",\"track\":%d,\"suffix\":\"flac\",\"duration\":200},",
                 a, f, f, a % 40, a % 350, a, a, f + 1);
}
char *rede_baixar(const char *u, int seg) {
  char *b, *p;
  (void)seg;
  if (!strstr(u, "/ping") && caiEm >= 0 && !caiEm) { perdidos++; return NULL; }
  if (!strstr(u, "/ping") && caiEm > 0) caiEm--;
  if (strstr(u, "search3") && semBuscaNaPos >= 0 && num(u, "songOffset=") >= semBuscaNaPos) { perdidos++; return NULL; }
  b = p = malloc(4 << 20);
  if (strstr(u, "/ping")) { strcpy(b, "{\"subsonic-response\":{\"status\":\"ok\"}}"); return b; }
  p += sprintf(p, "{\"subsonic-response\":{\"status\":\"ok\",\"x\":{\"%s\":[", strstr(u, "getAlbumList2") ? "album" : "song");
  if (strstr(u, "search3")) {
    int ini = ignoraPos ? 0 : (int)num(u, "songOffset="), q = (int)num(u, "songCount=");
    if (q > teto) q = teto;
    // Fora de ordem de proposito: a faixa 6 antes da 0, o album mais velho primeiro.
    for (int i = ini; comBusca && i < ini + q && i < ALB * FX; i++) p += umaFaixa(p, ALB - 1 - i / FX, FX - 1 - i % FX);
  } else if (strstr(u, "getAlbumList2")) {
    int ini = (int)num(u, "offset="), q = (int)num(u, "size=");
    if (q > teto) q = teto;
    for (int i = ini; comLista && i < ini + q && i < ALB; i++) p += sprintf(p, "{\"id\":\"al%d\",\"name\":\"Album %d\",\"artist\":\"A%d\"},", i, i % 350, i % 40);
  } else if (strstr(u, "getAlbum")) {
    int a = (int)num(u, "id=al");
    pedAlbum++;
    for (int f = 0; f < FX; f++) p += umaFaixa(p, a, f);
  }
  if (p[-1] == ',') p--;
  strcpy(p, "]}}}");
  return b;
}
static LmsFaixa v[LMS_SRV_MAX];
static int espera(int quero) {
  for (int i = 0; i < 4000 && lmstudio_lib_estado_servidor() == LT_CARREGANDO; i++) usleep(5000);
  CHECA(lmstudio_lib_estado_servidor() == quero);
  return lmstudio_lib_faixas(LMS_FONT_SERV, 0, v, LMS_SRV_MAX);
}
static int ler(void) { lmstudio_lib_servidor_salvar("http://192.168.1.20:4533", "u", "p", ""); return espera(LT_PRONTO); }
// A tela aberta de novo, `min` minutos depois.
static int reler(int min) { relogio += (Uint32)min * 60000u; lmstudio_lib_atualizar_servidor(0); return espera(LT_PRONTO); }
static void naOrdem(int n) {
  int ruim = 0;
  CHECA(n == ALB * FX);
  for (int i = 0; i < n; i++) { char id[24]; sprintf(id, "s%d-%d", i / FX, i % FX); if (strcmp(v[i].remotoId, id)) ruim++; }
  CHECA(!ruim);
  CHECA(n > 350 * FX && !strcmp(v[0].album, v[350 * FX].album) && v[0].albumH != v[350 * FX].albumH);
}
int main(void) {
  naOrdem(ler()); CHECA(!pedAlbum);
  teto = 100; naOrdem(ler()); teto = 500;                 // servidor que da so 100 por vez
  ignoraPos = 1; CHECA(ler() == 500); ignoraPos = 0;      // e um que ignora a posicao: sem laco sem fim
  comBusca = 0; naOrdem(ler()); CHECA(pedAlbum == ALB);   // sem a busca vazia: album a album
  { char url[640] = "", c[16]; int b, h, k; double a, z; char o[40];
    CHECA(lmstudio_lib_resolver(v[4000].id, url, sizeof url, c, sizeof c, &b, &h, &k, o, sizeof o, &a, &z) && strstr(url, "id=s571-3")); }
  // A rede cai no meio de uma nova leitura, com a biblioteca ja na tela: ela
  // fica inteira, e um minuto depois a leitura se repete.
  comBusca = 1; naOrdem(ler()); semBuscaNaPos = 1500; naOrdem(reler(11));
  semBuscaNaPos = -1; ALB = 699; CHECA(reler(0) == 700 * FX); CHECA(reler(2) == 699 * FX); ALB = 700;
  CHECA(reler(2) == 699 * FX); naOrdem(reler(9));                                                   // e, inteira, so dez minutos depois
  // Album a album, a rede cai: poucos pedidos perdidos, e nao um por album.
  comBusca = 0; perdidos = 0; caiEm = 40; naOrdem(reler(11)); CHECA(perdidos > 0 && perdidos <= 6);
  // Na primeira leitura o que veio aparece; o resto vem depois.
  perdidos = 0; caiEm = 43; { int n = ler(); CHECA(n > 30 * FX && n < 45 * FX && !strcmp(v[0].remotoId, "s0-0") && perdidos <= 6); } caiEm = -1; naOrdem(reler(2));
  // Ele responde ao ping e a mais nada: e um erro, nao uma biblioteca vazia.
  caiEm = 0; lmstudio_lib_servidor_salvar("http://192.168.1.20:4533", "u", "p", ""); CHECA(espera(LT_ERRO) == 0);
  { LmsServidorCfg g; lmstudio_lib_servidor_obter(&g); CHECA(!g.conectado && g.erro[0]); } caiEm = -1;
  // Mais musicas do que cabem: ficam as mais novas (a busca vazia da as mais velhas).
  comBusca = 1; ALB = 1000; CHECA(ler() == LMS_SRV_MAX);
  { int ruim = 0; for (int i = 0; i < LMS_SRV_MAX; i++) { char id[24]; sprintf(id, "s%d-%d", i / FX, i % FX); ruim += strcmp(v[i].remotoId, id) != 0; } CHECA(!ruim); }
  // A rede cai logo depois da lista de albuns, ou no meio dela: as da busca ficam.
  { static const int CAI[] = { 13, 14, 60, 400 };
    for (int k = 0; k < 4; k++) { caiEm = CAI[k]; CHECA(ler() == LMS_SRV_MAX); caiEm = -1; CHECA(reler(2) == LMS_SRV_MAX && !strcmp(v[0].remotoId, "s0-0")); } }
  comLista = 0; CHECA(ler() == LMS_SRV_MAX); comLista = 1; ALB = 700;                             // sem a lista de albuns, valem as da busca
  // A capa tem sempre o mesmo endereco, mesmo depois de muitas outras (e de outra leitura).
  { char a[640] = "", b[640] = "", x[640];
    ler(); CHECA(lmstudio_lib_capa_url(v[0].id, a, sizeof a) == 0 || a[0]);
    for (int i = 0; i < 300; i++) lmstudio_lib_capa_url(v[i * FX].id, x, sizeof x);
    reler(11); lmstudio_lib_capa_url(v[0].id, b, sizeof b); CHECA(a[0] && !strcmp(a, b)); }
  lmstudio_lib_servidor_desconectar();
  CHECA(lmstudio_lib_faixas(LMS_FONT_SERV, 0, v, LMS_SRV_MAX) == 0);
  // Sair da conta: some do disco e da memoria, com a senha junto.
  CHECA(ler() > 0); lmstudio_lib_servidor_esquecer();
  { LmsServidorCfg g; lmstudio_lib_servidor_obter(&g); CHECA(apagouSrv && !g.url[0] && !g.usuario[0] && !g.senha[0]); }
  CHECA(lmstudio_lib_faixas(LMS_FONT_SERV, 0, v, LMS_SRV_MAX) == 0);
  if (falhas) { printf("lmstudio_srv: %d falha(s)\n", falhas); return 1; }
  printf("lmstudio_srv: ok\n");
  return 0;
}
