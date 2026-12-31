// A lista de canais sobre o video e as folhas dela (Recentes, opcoes, PIN, jogo, "quando sair gol"),
// com o dedo: canallista.c, ponteiro.c e layout.c DE VERDADE, e um desenho que so anota onde cada
// coisa cairia. Cobra, do celular de 320 pontos ao tablet, em pe e deitado:
//   - nenhuma folha nem texto sai da tela, e cada alvo tem tamanho de dedo;
//   - tocar abre, tocar fora e o X fecham, segurar marca, arrastar rola;
//   - a linha clara do foco e so do controle;
// e que na TV os lugares sao os de sempre.
#include "canallista_amostra.h"
#include "../src/canallista.c"
const char *guia_canal_origem_no_ar(const char *id) { (void)id; return ""; }
#include "canallista_amostra.inc"
#include <assert.h>

static int falhas, contas;
#define OK(c, ...) do { contas++; if (!(c)) { falhas++; printf("FALHOU %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

// --- o desenho que anota -----------------------------------------------------------------
enum { P_COR, P_FOLHA, P_TEXTO, P_ICONE };
typedef struct { int tipo; float x, y, w, h, alfa, tom; char s[96]; } Peca;   // na tela de verdade
static Peca pc[6000]; static int nPc;
static float escala = 1.0f, trX, trY; static int temTr;
static struct { int on; float x, y, w, h; } rc;
static const char *cena = "";
static void por(int tipo, float x, float y, float w, float h, float alfa, float tom, const char *s) {
  Peca *p;
  if (nPc >= (int)(sizeof pc / sizeof *pc) || alfa <= 0.04f) return;
  p = &pc[nPc];
  p->tipo = tipo; p->alfa = alfa; p->tom = tom;
  p->x = (x + (temTr ? trX : 0.0f)) * escala; p->y = (y + (temTr ? trY : 0.0f)) * escala; p->w = w * escala; p->h = h * escala;
  if (rc.on) {   // o que o recorte esconde nao conta
    float x0 = fmaxf(p->x, rc.x), y0 = fmaxf(p->y, rc.y), x1 = fminf(p->x + p->w, rc.x + rc.w), y1 = fminf(p->y + p->h, rc.y + rc.h);
    if (x1 <= x0 || y1 <= y0) return;
    p->y = y0; p->h = y1 - y0;   // na vertical a lista rola por baixo do recorte; na horizontal nada pode ser cortado
  }
  snprintf(p->s, sizeof p->s, "%s", s ? s : "");
  nPc++;
}
float gfx_escala(void) { return escala; }
void gfx_escala_sair(float e) { escala = e; }
float gfx_escala_entrar(void) { float a = escala; escala = 1.0f; return a; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_opacidade_grupo = 1.0f;
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; assert(s == 1.0f); temTr = 1; trX = dx; trY = dy; }
void gfx_sem_transformar(void) { temTr = 0; }
void gfx_recorte(float x, float y, float w, float h) {
  rc.on = 1; rc.x = (x + (temTr ? trX : 0.0f)) * escala; rc.y = (y + (temTr ? trY : 0.0f)) * escala; rc.w = w * escala; rc.h = h * escala;
}
void gfx_sem_recorte(void) { rc.on = 0; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) { (void)raio; (void)cg; (void)cb; por(P_COR, r.x, r.y, r.w, r.h, a, cr, NULL); }
void gfx_degrade(GfxRect r, float raio, int h, int n, const float *p, const unsigned *c) { (void)h; (void)n; (void)p; por(raio == 36.0f ? P_FOLHA : P_COR, r.x, r.y, r.w, r.h, (float)(c[0] & 255) / 255.0f, 0, NULL); }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float foco, float px, float py, float raio, float cr, float cg, float cb, float a) {
  (void)r; (void)t; (void)m; (void)foco; (void)px; (void)py; (void)raio; (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_veu_css(GfxRect r, int d, float a0, float a1, float a) { (void)r; (void)d; (void)a0; (void)a1; (void)a; }
void gfx_anel(GfxRect r, float raio, float e, float cr, float cg, float cb, float a) { (void)raio; (void)e; (void)cg; (void)cb; por(P_COR, r.x, r.y, r.w, r.h, a, cr, NULL); }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float a) { (void)cg; (void)cb; por(P_ICONE, r.x, r.y, r.w, r.h, a, cr, n); }
void gfx_logo(GfxRect r, GLuint t, float a) { (void)t; por(P_ICONE, r.x, r.y, r.w, r.h, a, 1, "logo"); }
// Texto: 0,56 do corpo por letra, que e a media da Inter nesses pesos.
static char ts[4096][96]; static int nTs;
static float corpoDe(TxtEstilo e) { return (int)e >= 5000 ? (float)((int)e - 5000) : e == TXT_VOD_200B ? 200.0f : e == TXT_VOD_44B || e == TXT_PAPEL_T44 ? 44.0f : 24.0f; }
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)peso; return (TxtEstilo)(5000 + corpo); }
static int letras(const char *s) { int n = 0; for (; s && *s; s++) n += ((unsigned char)*s & 0xC0) != 0x80; return n; }
int txt_largura(TxtEstilo e, const char *s) { return (int)((float)letras(s) * corpoDe(e) * 0.56f); }
int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) { (void)f; return txt_largura(e, s); }
TxtFamilia txt_fonte_interface(void) { return TXT_FAMILIA_INTER; }
static TxtLinha linha(TxtEstilo e, const char *s, float max) {
  TxtLinha l = { 0 };
  nTs = (nTs + 1) % 4096; snprintf(ts[nTs], sizeof ts[nTs], "%s", s ? s : "");
  l.tex = (GLuint)nTs + 1; l.w = txt_largura(e, s); if (max > 0.0f && (float)l.w > max) l.w = (int)max;
  l.h = (int)(corpoDe(e) * 1.2f);
  return l;
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)r; (void)g; (void)b; (void)a; return linha(e, s, 0); }
TxtLinha txt_linha_cru(TxtEstilo e, const char *s, int r, int g, int b, int a) { return txt_linha(e, s, r, g, b, a); }
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) { return txt_linha(e, s, r, g, b, a); }
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max) { (void)r; (void)g; (void)b; (void)a; return linha(e, s, max); }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)g; (void)b; if (l.w) por(P_TEXTO, x, y, (float)l.w, (float)l.h, a, r, ts[l.tex - 1]); }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { txt_desenhar_tom(l, x, y, 1, 1, 1, a); }
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int max) {
  int n = (txt_largura(e, s) + (int)w - 1) / (int)w; (void)r; (void)g; (void)b; if (n > max) n = max;
  por(P_TEXTO, x, y, w, lh * (float)n, a, 1, s); return lh * (float)n;
}
// --- o resto do app ----------------------------------------------------------------------
const char *i18n(const char *s) { return s; }
void i18n_pausar(int p) { (void)p; }
static Uint32 hora = 100000;
static Uint32 relogioTeste(void) { return hora; }
GLuint tex_obter_larg(const char *c, float l) { (void)c; (void)l; return 0; }
void guia_logo_placa(const char *l, const char *n, GfxRect r, float raio, float p, float f, float a) { (void)l; (void)raio; (void)p; (void)f; por(P_ICONE, r.x, r.y, r.w, r.h, a, 1, n); }
int ajustes_vidro(void) { return 1; }
int ajustes_foco_acento(void) { return 0; }
int ajustes_foco_branco(void) { return 1; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 1; }
void menu_avatar_d21(float x, float y, float l, float a) { por(P_ICONE, x, y, l, l, a, 1, "avatar"); }
int plrui_tinta(void) { return 12; }
void plrui_linha_foco(GfxRect r, float raio, float a) { (void)raio; por(P_COR, r.x, r.y, r.w, r.h, a, 1, NULL); }
float plrui_botao(float x, float y, const char *r, const char *ic, float f, float a) { float w = 84.0f + (float)txt_largura(txt_papel_vod(20, 700), r); (void)ic; (void)f; por(P_COR, x, y, w, 56, a, 1, r); return w; }
void plrilha_hora_atual(char *b, size_t n) { snprintf(b, n, "21:47"); }
void plrilha_suprimir_quadro(void) {}
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *s) { (void)n; (void)s; return 1; }
int dvrl_disponivel(void) { return 0; }
int liveturbo_limite(const char *u) { (void)u; return 0; }
int video_mv_max(void) { return 3; }
int xtream_canal_limitado(const char *id) { (void)id; return 0; }
int perfis_ativo(void) { return 1; }
void player_toast_ex(const char *t, Uint32 ms, const char *ic, int tom) { (void)t; (void)ms; (void)ic; (void)tom; }
int esportes_modalidades_n(void) { return 1; }
const EspModalidade *esportes_modalidade(int i) { static EspModalidade m; (void)i; m.id = "soccer"; return &m; }
int esportes_corresponde(const EspEvento *e, const char *t, time_t a, time_t b) { (void)e; (void)t; (void)a; (void)b; return 0; }

// --- um quadro e o dedo -------------------------------------------------------------------
static void entregar(const SDL_Event *e) { canallista_evento(e); }
static void quadro(void) {
  nPc = 0; nTs = 0; rc.on = 0; temTr = 0; escala = 1.0f; hora += 16;
  ponteiro_quadro(hora);
  canallista_passo(0.016f, SDL_GetTicks());
  if (modo) vis = 1.0f;
  if (modo == M_PIN) pinA = 1.0f;
  catT = (float)categorias;
  canallista_desenhar(SDL_GetTicks());
  assert(!temTr && !rc.on && escala == 1.0f);   // nada fica ligado para a tela seguinte
  ponteiro_desenhar();
}
static void dedo(Uint32 tipo, float x, float y) {
  SDL_Event e; SDL_zero(e);
  e.type = tipo; e.tfinger.touchId = 3; e.tfinger.fingerId = 1; e.tfinger.timestamp = hora;
  e.tfinger.x = x / nv_layout_w; e.tfinger.y = y / nv_layout_tela_h;
  ponteiro_evento(&e, entregar);
}
static void tocar(float x, float y) { hora += 400; dedo(SDL_FINGERDOWN, x, y); hora += 60; dedo(SDL_FINGERUP, x, y); quadro(); }
static void segurar(float x, float y) {
  hora += 400; dedo(SDL_FINGERDOWN, x, y);
  for (int i = 0; i < 90; i++) { hora += 16; ponteiro_quadro(hora); canallista_desenhar(SDL_GetTicks()); ponteiro_desenhar(); }
  dedo(SDL_FINGERUP, x, y); quadro();
}
static void arrastar(float x, float y, float dy) {
  hora += 400; dedo(SDL_FINGERDOWN, x, y);
  for (int i = 1; i <= 20; i++) { hora += 16; dedo(SDL_FINGERMOTION, x, y + dy * (float)i / 20.0f); quadro(); }
  hora += 300; dedo(SDL_FINGERMOTION, x, y + dy); dedo(SDL_FINGERUP, x, y + dy); quadro();   // parou antes de soltar: sem inercia
}
static void tecla(SDL_Keycode k) {
  SDL_Event e; SDL_zero(e);
  e.type = SDL_KEYDOWN; e.key.state = SDL_PRESSED; e.key.keysym.sym = k; canallista_evento(&e);
  e.type = SDL_KEYUP; e.key.state = SDL_RELEASED; canallista_evento(&e); quadro();
}
static const Peca *texto(const char *s) { for (int i = 0; i < nPc; i++) if (pc[i].tipo == P_TEXTO && !strcmp(pc[i].s, s)) return &pc[i]; return NULL; }
static const Peca *folhaDe(int qual) { for (int i = 0; i < nPc; i++) if (pc[i].tipo == P_FOLHA && !qual--) return &pc[i]; return NULL; }
static int nFolhas(void) { int n = 0; for (int i = 0; i < nPc; i++) n += pc[i].tipo == P_FOLHA; return n; }
static void tocarTexto(const char *s) { const Peca *p = texto(s); OK(p, "%s: nao achei \"%s\"", cena, s); if (p) tocar(p->x + p->w * 0.5f, p->y + p->h * 0.5f); }
static void tocarX(void) {
  const Peca *x = NULL;
  for (int i = 0; i < nPc; i++) if (pc[i].tipo == P_ICONE && !strcmp(pc[i].s, "aj_x") && (!x || pc[i].y < x->y || (pc[i].y == x->y && pc[i].x > x->x))) x = &pc[i];
  OK(x, "%s: sem X", cena); if (x) tocar(x->x + x->w * 0.5f, x->y + x->h * 0.5f);
}

// --- o que toda folha deve no celular --------------------------------------------------------
static void conferir(const char *c, int folhas) {
  const PonteiroAlvo *v; int n;
  const float W = nv_layout_w, H = nv_layout_tela_h;
  cena = c; quadro();
  OK(nFolhas() == folhas, "%s: %d folhas, esperava %d", c, nFolhas(), folhas);
  for (int i = 0; i < nPc; i++) {
    const Peca *p = &pc[i], *f = NULL;
    if (p->tipo == P_COR) continue;
    OK(p->x >= -0.5f && p->x + p->w <= W + 0.5f && p->y >= -0.5f && p->y + p->h <= H + 0.5f,
       "%s: \"%s\" fora da tela (%.0f %.0f %.0f %.0f em %.0f x %.0f)", c, p->s, p->x, p->y, p->w, p->h, W, H);
    if (p->tipo == P_FOLHA || !folhas) continue;
    for (int k = 0; k < nPc; k++) if (pc[k].tipo == P_FOLHA && p->x >= pc[k].x - 0.5f && p->x + p->w <= pc[k].x + pc[k].w + 0.5f && p->y >= pc[k].y - 0.5f && p->y + p->h <= pc[k].y + pc[k].h + 0.5f) f = &pc[k];
    OK(f, "%s: \"%s\" passa da folha (%.0f %.0f %.0f %.0f)", c, p->s, p->x, p->y, p->w, p->h);
  }
  for (int i = 0; i < folhas; i++) for (int k = i + 1; k < folhas; k++) {
    const Peca *a = folhaDe(i), *b = folhaDe(k);
    OK(!a || !b || a->x + a->w <= b->x || b->x + b->w <= a->x, "%s: uma folha em cima da outra", c);
  }
  n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) {
    if (!v[i].ativar || v[i].w >= W - 1.0f) continue;
    float y0 = fmaxf(0.0f, v[i].y), y1 = fminf(H, v[i].y + v[i].h);
    if (modo == M_LISTA && (y0 < folhaDe(0)->y + 180.0f || y1 > folhaDe(0)->y + folhaDe(0)->h - 4.0f)) continue;   // a linha que entra ou sai da rolagem
    OK(v[i].w >= 100.0f * layout_toque_fator() && y1 - y0 >= 88.0f * layout_toque_fator(), "%s: alvo %d pequeno para o dedo (%.0f x %.0f)", c, i, v[i].w, y1 - y0);
    OK(v[i].x >= -9.0f && v[i].x + v[i].w <= W + 9.0f, "%s: alvo %d fora da tela", c, i);
  }
  // A linha clara do foco e do controle: aqui so as abas do jogo, a categoria, a linha no ar e o botao principal.
}
static int claras(void) {   // linhas inteiras pintadas de claro
  int n = 0; float k = clCel() ? layout_toque_fator() : 1.0f;
  for (int i = 0; i < nPc; i++) n += pc[i].tipo == P_COR && pc[i].tom > 0.9f && pc[i].alfa > 0.9f && pc[i].w > 260.0f * k && pc[i].h > 70.0f * k;
  return n;
}
static void fora(float *x, float *y) {   // um ponto da tela sem folha
  const float W = nv_layout_w, H = nv_layout_tela_h;
  for (*y = 40.0f; *y < H; *y += 60.0f) for (*x = 40.0f; *x < W; *x += 60.0f) {
    int dentro = 0;
    for (int i = 0; i < nPc; i++) if (pc[i].tipo == P_FOLHA && *x >= pc[i].x - 20 && *x <= pc[i].x + pc[i].w + 20 && *y >= pc[i].y - 20 && *y <= pc[i].y + pc[i].h + 20) dentro = 1;
    if (!dentro) return;
  }
  OK(0, "%s: nao sobrou onde tocar fora", cena);
}
static void zerar(void) {
  canallista_fechar(); saiModo = 0; vis = 0.0f; cat = 0; memset(&pedido, 0, sizeof pedido);
  memset(amFav, 0, sizeof amFav); memset(amFixo, 0, sizeof amFixo); amLiberou = 0; amOculto = 0; jgMostra = 0;
  ponteiro_iniciar(); ponteiro_teste_toque(1); clRolLimpar();
}
static void celular(const char *nome, int w, int h) {
  CanalListaPedido p; float x, y, r0;
  layout_tela_definir(w, h); layout_modo_definir(1); ponteiro_teste_janela(w, h);
  printf("%s: %.0f x %.0f, fator %.2f\n", nome, nv_layout_w, nv_layout_tela_h, layout_toque_fator());

  // A lista: cabe, abre no canal do ar, e o dedo escolhe.
  zerar(); assert(canallista_abrir()); conferir("lista", 1);
  OK(prazo == PZ_NADA, "lista: o celular nao espia");
  OK(!texto("21:47"), "lista: hora no lugar do X");
  tocarTexto("Rede Norte"); OK(!modo && canallista_pediu(&p) && p.tipo == CL_P_FICAR && !strcmp(p.item.imdb, "m3u:f2"), "lista: tocar abre o canal");
  zerar(); canallista_abrir(); quadro(); fora(&x, &y); tocar(x, y); OK(!modo && !canallista_pediu(&p), "lista: tocar fora fecha sem trocar de canal");
  zerar(); canallista_abrir(); quadro(); tocarX(); OK(!modo, "lista: o X fecha");
  zerar(); canallista_abrir(); quadro(); { const Peca *f = folhaDe(0); tocar(f->x + 30.0f, f->y + 40.0f); } OK(modo == M_LISTA, "lista: tocar no cabecalho nao fecha");
  // Segurar marca o favorito e fica na lista.
  { const Peca *t = texto("Rede Norte"); assert(t); segurar(t->x + 20.0f, t->y + 10.0f); } OK(modo == M_LISTA && amFav[2] && !canallista_pediu(&p), "lista: segurar marca (%d)", amFav[2]);
  // Arrastar rola e nao abre; as teclas devolvem a rolagem ao foco.
  { const Peca *f = folhaDe(0); r0 = rolo; arrastar(f->x + f->w * 0.5f, f->y + f->h * 0.75f, -f->h * 0.4f); }
  OK(modo == M_LISTA && rolo > r0 + 60.0f && !canallista_pediu(&p), "lista: arrastar rola (%.0f -> %.0f)", r0, rolo);
  r0 = rolo; quadro(); quadro(); OK(fabsf(rolo - r0) < 1.0f, "lista: a rolagem fica onde o dedo deixou");
  // Categorias.
  zerar(); canallista_abrir(); quadro(); tocarTexto("Categorias"); OK(categorias, "categorias: abriu"); conferir("categorias", 1);
  tocarTexto("Esportes"); OK(!categorias && cat == 3 && nLista == 10, "categorias: tocar escolhe (%d, %d)", cat, nLista);
  zerar(); canallista_abrir(); cat = 1; montar(); categorias = 1; conferir("sem favoritos", 1);
  OK(texto("Toque e segure um canal para marcar. Ele aparece aqui e no Guia."), "favoritos: a dica fala do dedo");
  // Bloqueado: tocar pede o PIN, e o PIN certo libera.
  zerar(); canallista_abrir(); foco = amBloq; rolo = 0.0f; quadro(); tocarTexto("Esporte Total"); OK(modo == M_PIN, "bloqueado: pede o PIN");
  conferir("pin", clPinSo() ? 1 : 2);
  tocarTexto("1"); tocarTexto("2"); tocarTexto("3"); OK(!strcmp(pin, "123"), "pin: os numeros (%s)", pin);
  tocarTexto("Apagar"); OK(!strcmp(pin, "12"), "pin: apagar");
  OK(claras() <= 1, "pin: sem linha clara para o dedo (%d)", claras());
  tocarTexto("Cancelar"); OK(modo == M_LISTA && !pin[0], "pin: cancelar volta para a lista");
  zerar(); canallista_abrir(); foco = amBloq; pinAbrir(); quadro(); fora(&x, &y); tocar(x, y); OK(modo == M_LISTA, "pin: tocar fora volta para a lista");
  zerar(); canallista_abrir(); foco = amBloq; pinAbrir(); quadro(); for (const char *d = "1234"; *d; d++) { char s[2] = { *d, 0 }; tocarTexto(s); }
  for (int i = 0; i < 200 && !amLiberou; i++) { SDL_Delay(5); pinPasso(); }
  OK(amLiberou == 1 && canallista_pediu(&p) && !strcmp(p.item.imdb, "m3u:f6"), "pin: o PIN certo libera e abre");
  // Recentes e as opcoes de um deles.
  zerar(); canallista_recentes(); conferir("recentes", 1); OK(!claras(), "recentes: sem linha clara para o dedo");
  tocarTexto("Clipes"); OK(!modo && canallista_pediu(&p) && !strcmp(p.item.imdb, "m3u:f9"), "recentes: tocar abre");
  zerar(); canallista_recentes(); quadro(); { const Peca *t = texto("Clipes"); assert(t); segurar(t->x + 20.0f, t->y + 10.0f); }
  OK(modo == M_OPCOES && focoRec == 1, "recentes: segurar abre as opcoes (%d, %d)", modo, focoRec); conferir("opcoes", 1); OK(!claras(), "opcoes: sem linha clara para o dedo");
  fora(&x, &y); tocar(x, y); OK(modo == M_RECENTES, "opcoes: tocar fora volta para os recentes");
  { const Peca *t = texto("Clipes"); assert(t); segurar(t->x + 20.0f, t->y + 10.0f); } tocarTexto("Fixar no topo"); OK(amFixo[9] && modo == M_RECENTES, "opcoes: fixar");
  tecla(SDLK_DOWN); OK(claras() == 1, "recentes: com tecla a linha clara aparece (%d)", claras());
  fora(&x, &y); tocar(x, y); OK(!modo, "recentes: tocar fora fecha");
  // O jogo: quatro abas, os numeros e a tabela rolam onde nao cabem.
  static const char *const N[4] = { "jogo lances", "jogo numeros", "jogo tabela", "jogo outros" };
  zerar();
  for (int a = 0; a < 4; a++) { amJogo(a); clRolLimpar(); quadro(); quadro(); quadro(); for (int i = 0; i < 60; i++) quadro(); conferir(N[a], 1); OK(!claras(), "%s: sem linha clara para o dedo", N[a]); }
  amJogo(JA_LANCES); clRolLimpar(); quadro();
  { const Peca *f = folhaDe(0); arrastar(f->x + f->w * 0.5f, f->y + f->h * 0.7f, -f->h * 0.35f); } OK(jgTopo > 0 && modo == M_JOGO, "lances: arrastar rola (%d)", jgTopo);
  tocarTexto("Tabela"); OK(jgAba == JA_TABELA && !jgTopo, "jogo: tocar troca de aba"); quadro();
  OK(texto("Aurora") && (texto("Montanha") || clCel()), "tabela: o time aparece");
  { const Peca *f = folhaDe(0); arrastar(f->x + f->w * 0.5f, f->y + f->h * 0.8f, -f->h * 0.6f); } OK(texto("Guarani do Sul"), "tabela: o dedo chega ao ultimo time");
  tocarTexto("Números"); { const Peca *f = folhaDe(0); arrastar(f->x + f->w * 0.5f, f->y + f->h * 0.8f, -f->h * 0.6f); }
  OK(texto("21") && texto("18"), "numeros: o dedo chega ao ultimo");
  amJogo(JA_OUTROS); clRolLimpar(); quadro(); tocarTexto("Quando sair gol"); OK(modo == M_JUNTOS, "outros: quando sair gol"); conferir("quando sair gol", 1);
  tocarTexto("Trocar sozinho no gol"); OK(jtGol() == JT_TROCAR, "gol: trocar sozinho"); tocarTexto("Só avisar"); OK(jtGol() != JT_TROCAR, "gol: so avisar");
  fora(&x, &y); tocar(x, y); OK(modo == M_JOGO, "gol: tocar fora volta para o jogo");
  quadro(); tocarX(); OK(!modo, "jogo: o X fecha");
  // O aviso de gol: tocar abre o canal.
  zerar(); jgGol.ev = jgOutro[1]; jgGol.quem = 0; jgGol.canal = 15; jgGol.a = 1.0f; jgGol.desde = SDL_GetTicks() - 1000u;
  conferir("aviso de gol", 1); { const Peca *f = folhaDe(0); tocar(f->x + f->w * 0.5f, f->y + f->h * 0.5f); }
  OK(canallista_pediu(&p) && !strcmp(p.item.imdb, "m3u:f15"), "gol: tocar no aviso abre o canal"); memset(&jgGol, 0, sizeof jgGol);
  // O nome do canal, sem folha.
  zerar(); faixaOn = 1; faixaA = 1.0f; faixaDesde = SDL_GetTicks(); conferir("nome do canal", 0); OK(texto("TV Planalto"), "faixa: o nome"); faixaOn = 0; faixaA = 0.0f;
}
// Na TV nada muda de lugar: as medidas sao as das pranchas.
static int alvoEm(float x, float y, float w, float h) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (fabsf(v[i].x - x) < 0.6f && fabsf(v[i].y - y) < 0.6f && fabsf(v[i].w - w) < 0.6f && fabsf(v[i].h - h) < 0.6f) return 1;
  return 0;
}
static int folhaEm(int i, float x, float y, float w, float h) { const Peca *f = folhaDe(i); return f && fabsf(f->x - x) < 0.6f && fabsf(f->y - y) < 0.6f && fabsf(f->w - w) < 0.6f && fabsf(f->h - h) < 0.6f; }
static void televisao(void) {
  layout_tela_definir(1920, 1080); layout_modo_definir(0); ponteiro_teste_janela(1920, 1080);
  cena = "tv"; zerar(); canallista_abrir(); quadro();
  OK(!clCel() && folhaEm(0, 48, 31, 660, 1001), "tv: a folha da lista"); OK(alvoEm(68, 123, 620, 72), "tv: a primeira linha"); OK(CL_NLIN == 10 && CL_NCAT == 13, "tv: 10 linhas e 13 categorias");
  OK(claras() == 1, "tv: a linha em foco (%d)", claras());
  tecla(SDLK_DOWN); OK(prazo == PZ_ESPIAR && foco == 4, "tv: a imagem acompanha a lista");
  tecla(SDLK_LEFT); quadro(); OK(categorias && folhaEm(0, 48, 31, 940, 1001) && alvoEm(68, 123, 256, 60), "tv: as categorias");
  zerar(); canallista_abrir(); foco = amBloq; pinAbrir(); quadro(); OK(nFolhas() == 2 && folhaEm(1, 1232, 31, 640, 716) && alvoEm(1260, 297, 188, 58) && claras() == 1, "tv: o PIN ao lado da lista (%d)", claras());
  zerar(); canallista_recentes(); quadro(); OK(folhaEm(0, 1232, 31, 640, 598) && alvoEm(1260, 115, 584, 84) && claras() == 1 && texto("21:47"), "tv: os recentes, com a hora");
  zerar(); amJogo(JA_TABELA); for (int i = 0; i < 60; i++) quadro(); OK(folhaEm(0, 1232, 31, 640, 836) && texto("Montanha"), "tv: a tabela com 9 times");
  amJogo(JA_OUTROS); for (int i = 0; i < 60; i++) quadro(); OK(alvoEm(1260, 212, 584, 104) && alvoEm(1260, 212 + 4 * 112, 584, 104), "tv: 5 outros jogos");
  jtFoco = 1; modo = M_JUNTOS; quadro(); OK(folhaEm(0, 1232, 31, 640, 455) && texto("Na tela"), "tv: a vitrine dos jogos");
}
int main(void) {
  SDL_Init(SDL_INIT_TIMER);
  ponteiro_teste_relogio(relogioTeste);
  celular("em pe", 1080, 2340);
  celular("deitado", 2340, 1080);
  celular("pequeno em pe", 720, 1280);
  celular("pequeno deitado", 1280, 720);
  celular("comprido deitado", 2520, 1080);
  celular("dobravel aberto", 1812, 2176);
  celular("tablet 4:3 deitado", 2048, 1536);
  celular("tablet em pe", 1600, 2560);
  televisao();
  printf("canallista_celular: %d contas, %d falhas\n", contas, falhas);
  return falhas != 0;
}
