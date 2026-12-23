// "Meu servidor" (src/lmstudio_lib.c) com a rede e o disco dublados: a biblioteca
// inteira vem, na ordem dos albuns mais novos, com e sem a busca vazia.
#include "../src/lmstudio_lib.h"
#include "../src/lmusica.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)
static int apagouSrv;
Uint32 SDL_GetTicks(void) { return 1000; }
int perfis_ativo(void) { return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
int dados_apagar_prefixo(const char *p) { return !strcmp(p, "legacymusic-server-p") && ++apagouSrv; }
int dados_gravar_bin(const char *n, const void *c, long k) { (void)n; (void)c; (void)k; return 1; }
char *lmus_kotlin(const char *a, const char *b) { (void)a; (void)b; return NULL; }
void lmus_definir_resolvedor_externo(LmusResolvedorExt fn) { (void)fn; }
void lmus_definir_hist_externo(LmusHistExt fn) { (void)fn; }

// O servidor: 700 albuns de 7 faixas; al0 e o mais novo. Teto de `teto` por pagina.
enum { ALB = 700, FX = 7 };
static int comBusca = 1, teto = 500, pedAlbum, ignoraPos;
static long num(const char *u, const char *k) { const char *p = strstr(u, k); return p ? atol(p + strlen(k)) : 0; }
static int umaFaixa(char *b, int a, int f) {   // o nome do album se repete de 350 em 350
  return sprintf(b, "{\"id\":\"s%d-%d\",\"title\":\"T%d\",\"artist\":\"A%d\",\"album\":\"Album %d\",\"albumId\":\"al%d\",\"track\":%d,\"suffix\":\"flac\",\"duration\":200},",
                 a, f, f, a % 40, a % 350, a, f + 1);
}
char *rede_baixar(const char *u, int seg) {
  char *b = malloc(4 << 20), *p = b;
  (void)seg;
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
    for (int i = ini; i < ini + q && i < ALB; i++) p += sprintf(p, "{\"id\":\"al%d\",\"name\":\"Album %d\",\"artist\":\"A%d\"},", i, i % 350, i % 40);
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
static int ler(void) {
  lmstudio_lib_servidor_salvar("http://192.168.1.20:4533", "u", "p", "");
  for (int i = 0; i < 4000 && lmstudio_lib_estado_servidor() != LT_PRONTO; i++) usleep(5000);
  CHECA(lmstudio_lib_estado_servidor() == LT_PRONTO);
  return lmstudio_lib_faixas(LMS_FONT_SERV, 0, v, LMS_SRV_MAX);
}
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
