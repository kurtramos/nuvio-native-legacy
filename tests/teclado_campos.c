// Ver teclado_campos.sh.
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ajustes.h"
#include "arena.h"
#include "buscanorm.h"
#include "cast.h"
#include "celbotao.h"
#include "celular.h"
#include "entrada_texto.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "modal21.h"
#include "lmilha.h"
#include "lmusica.h"
#include "ponteiro.h"
#include "qr.h"
#include "rolagemtoque.h"
#include "sistexto.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"

static int falhas, provas;
#define PROVA(c, ...) do { provas++; if (!(c)) { falhas++; printf("FALHOU (linha %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// --- relogio e desenho ---------------------------------------------------------
static Uint32 relogio = 5000;
Uint32 SDL_GetTicks(void) { return relogio; }
static float escTxt = 1.0f, escAtiva = 1.0f;
float gfx_opacidade_grupo = 1.0f, gfx_tex_aspect_atual;
int perftv_enabled, perftv_uploads;
float gfx_escala_ui(void) { return escTxt; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return escTxt; }
float gfx_escala(void) { return escAtiva; }
float gfx_escala_entrar(void) { float a = escAtiva; escAtiva = escTxt; return a; }
float gfx_escala_txt_entrar(void) { float a = escAtiva; escAtiva = escTxt; return a; }
float gfx_escala_tela_txt(void) { return escAtiva == escTxt ? escTxt : 1.0f; }
void gfx_escala_sair(float anterior) { escAtiva = anterior; }
void gfx_arco(GfxRect r, float esp, float ini, float frac, float cr, float cg, float cb, float ca) { (void)r; (void)esp; (void)ini; (void)frac; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_anel_fora(GfxRect r, float raio, float f, float e, float cr, float cg, float cb, float ca) { (void)f; gfx_anel(r, raio, e, cr, cg, cb, ca); }
void gfx_anel(GfxRect r, float raio, float e, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)e; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_vidro_material(GfxRect r, float raio, float dens, float a) { (void)r; (void)raio; (void)dens; (void)a; }
void gfx_vidro_folha(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float al, float cr, float cg, float cb, float a) { (void)r; (void)raio; (void)cx; (void)cy; (void)al; (void)cr; (void)cg; (void)cb; (void)a; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float px, float py, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)px; (void)py; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
// O texto digitado e o unico recortado na altura do campo (76).
static float campoW;
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; if (h > 75.0f && h < 77.0f) campoW = w; }
void gfx_sem_recorte(void) {}

// --- texto: larguras medias medidas com a Inter do app -------------------------
static int letras(const char *s) { int k = 0; for (; *s; s++) k += ((unsigned char)*s & 0xC0) != 0x80; return k; }
static float larguraDe(TxtEstilo e, const char *s) { return (float)letras(s) * (e == TXT_AJ_INSP ? 15.5f : e == TXT_ILHA_APOIO ? 7.0f : 11.0f); }
static TxtLinha linhaDe(TxtEstilo e, const char *s) { TxtLinha l; memset(&l, 0, sizeof l); l.w = (int)larguraDe(e, s); l.h = 24; return l; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)r; (void)g; (void)b; (void)a; return linhaDe(e, s); }
TxtLinha txt_linha_cru(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)r; (void)g; (void)b; (void)a; return linhaDe(e, s); }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { TxtLinha l = linhaDe(e, s); (void)r; (void)g; (void)b; (void)a; if (l.w > w) l.w = (int)w; return l; }
TxtLinha txt_linha_corta_cru(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return txt_linha_corta(e, s, r, g, b, a, w); }
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float al, float t) { (void)r; (void)g; (void)b; (void)x; (void)y; (void)al; return larguraDe(e, s) + t * (float)letras(s); }
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int max) {
  int n = 1 + (int)(larguraDe(e, s) / (w > 20.0f ? w : 20.0f)); (void)r; (void)g; (void)b; (void)x; (void)y; (void)a;
  if (max > 0 && n > max) n = max;
  return (float)n * lh; }

// --- ajustes, idioma, QR e celular ---------------------------------------------
int ajustes_vidro(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 1; }
float nv_cor_fundo_viva[3];
float ponteiro_vao_abaixo(float x, float y, float w, float max) { (void)x; (void)y; (void)w; return max; }
int ajustes_tinta_foco(void) { return 20; }
int ajustes_cel_modo(void) { return 0; }
int ajustes_cel_pareados(void) { return 1; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 1.0f; }
void ajustes_ui_cursor(float x, float cy, float h, Uint32 agora, float a) { (void)x; (void)cy; (void)h; (void)agora; (void)a; }
const char *i18n(const char *s) { return s; }
int qr_gerar(Qr *q, const char *s) { (void)q; (void)s; return 0; }
int celular_disponivel(void) { return 1; }
int celular_abrir(const char *t) { (void)t; return 1; }
void celular_fechar(void) {}
int celular_estado(void) { return CEL_PARADO; }
const char *celular_url(void) { return ""; }
int celular_pegar(char *dst, size_t n) { (void)dst; (void)n; return 0; }
int celular_modo_pin(void) { return 0; }
const char *celular_pin(void) { return ""; }
const char *celular_endereco(void) { return ""; }
const char *celular_endereco_nome(void) { return ""; }
int celular_segundos_restantes(void) { return 0; }
int cast_recebendo(void) { return 1; }
int cast_pares(CpPar *v, int max) { (void)v; (void)max; return 0; }
// O celular pareado: o campo que a TV diz ter aberto, e o que ele mandou.
static int campoTv; static char doCelular[200];
void cast_tv_campo(int campo) { campoTv = campo; }
int cast_tv_texto(char *dst, size_t n) { if (!doCelular[0]) return 0; snprintf(dst, n, "%s", doCelular); doCelular[0] = 0; return 1; }

// --- teclado do Android: entrega o valor inteiro do campo e "Concluir" ---------
static char doAndroid[600]; static int temAndroid;
int st_ime_disponivel(void) { return 1; }
int st_voz_disponivel(void) { return 1; }
int st_abre_sozinho(void) { return 0; }
int st_teclado_modo(void) { return 1; }
int st_teclado_so_sistema(void) { return 0; }
int st_ime_senha_ok(void) { return 1; }
void st_ime_tipo(int t) { (void)t; }
void st_ime_rotulo(const char *r) { (void)r; }
int st_ime_abrir(int d, const char *ini, int max) { (void)d; (void)ini; (void)max; return 1; }
int st_voz_iniciar(int d) { (void)d; return 0; }
void st_fechar(int d) { (void)d; }
int st_estado(void) { return ST_PARADO; }
int st_dono(void) { return 0; }
const char *st_aviso(void) { return ""; }
int st_cursor_chars(int d) { (void)d; return -1; }
int st_cursor_prefixo(int d, const char *t, char *dst, size_t n) { (void)d; (void)t; if (n) dst[0] = 0; return 0; }
int st_evento(const SDL_Event *e) { (void)e; return 0; }
int st_ler(int d, char *dst, size_t n) { (void)d; if (!temAndroid) return ST_NADA; temAndroid = 0; snprintf(dst, n, "%s", doAndroid); return ST_FIM; }
int st_ler_valor(int d, char *dst, size_t n, int *v) { int r = st_ler(d, dst, n); if (v) *v = r != ST_NADA; return r; }
int texto_sistema_voz_pelo_teclado(void) { return 0; }

// --- ponteiro: guarda os alvos ---------------------------------------------------
static GfxRect alvoV[256]; static int nAlvo;
int ponteiro_ativo(void) { return 1; }
void ponteiro_camada(void) { nAlvo = 0; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int pa, int pb) {
  (void)f; (void)a; (void)pa; (void)pb; if (nAlvo < 256) alvoV[nAlvo++] = (GfxRect){ x, y, w, h }; }
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn a, int pa, int pb) { (void)y0; (void)y1; ponteiro_alvo(x, y, w, h, f, a, pa, pb); }
void ponteiro_cancelar_toque(void) {}
void ponteiro_rolagem(PonteiroRolagemFn f) { (void)f; }

// --- a musica que toca fora da LegacyMusic ---------------------------------------
int lmus_tem(void) { return 1; }
int lmus_atual(LtItem *it) { memset(it, 0, sizeof *it); snprintf(it->titulo, sizeof it->titulo, "Every Breath You Take"); return 1; }
int lmus_estado(void) { return LM_TOCANDO; }
double lmus_pos(void) { return 60; }
double lmus_dur(void) { return 180; }
void lmus_alternar_pausa(void) {}
void lmus_parar(void) {}
GLuint tex_obter(const char *u) { (void)u; return 0; }
// O relogio, de 32 a 92 na ponta direita.
float ilha_limite_dir(float y0, float y1, float folga, float x) { return y0 < 92.0f && y1 > 32.0f ? fminf(x, NV_TELA_W - 164.0f - folga) : x; }

// --- 2.1: o que o teclado novo desenha, e as folhas que ele abre, ficam de fora ---
float gfx_hdr_ui = 1.0f, gfx_osd_mult = 1.0f; int gfx_vidro_sem_aro;
int gfx_efeitos_minimos(void) { return 0; }
GLuint gfx_modal_blur_obter(void) { return 0; }
int gfx_opt_a4_ativo(void) { return 0; }
int gfx_transformado(void) { return 0; }
int gfx_foco_placa(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; return 0; }
void gfx_furo_definir(const GfxRect *f) { (void)f; }
void gfx_furo_limpar(void) {}
void gfx_cor_painel(GfxRect r, float raio, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_degrade(GfxRect r, float raio, int h, int n, const float *p, const unsigned *c) { (void)r; (void)raio; (void)h; (void)n; (void)p; (void)c; }
void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float b, unsigned c) { (void)r; (void)raio; (void)dx; (void)dy; (void)b; (void)c; }
void gfx_sombra_caixa_sob(GfxRect r, float raio, float dx, float dy, float b, unsigned c, float a) { (void)a; gfx_sombra_caixa(r, raio, dx, dy, b, c); }
int txt_largura(TxtEstilo e, const char *s) { return (int)larguraDe(e, s); }
int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) { (void)f; return txt_largura(e, s); }
TxtFamilia txt_fonte_interface(void) { return (TxtFamilia)0; }
TxtEstilo txt_papel(int c, int p) { (void)c; (void)p; return TXT_AJ_INSP; }
TxtEstilo txt_papel_vod(int c, int p) { return txt_papel(c, p); }
size_t txt_token_tam(const char *s) { size_t n = 0; while (s[n] && s[n] != ' ') n++; return n; }
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return txt_linha_corta(e, s, r, g, b, a, w); }
// A folha de escolha do celular pareado: aqui nenhum celular esta pareado.
int ajustes_busca_celular(void) { return 0; }
int ajustes_foco_branco(void) { return 1; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
int gfx_piso_copiar(void) { return 0; }
unsigned gfx_piso_geracao(void) { return 0; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){ 0 }; }
void gfx_recorte_voltar(GfxRecorteAnt q) { (void)q; }
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
void menu_avatar_d21(float x, float y, float t, float a) { (void)x; (void)y; (void)t; (void)a; }
void modal21_p5_atualizar(Modal21P5 *m, float dt) { (void)m; (void)dt; }
void modal21_p5_desenhar_fundo(const Modal21P5 *m, float a) { (void)m; (void)a; }
GfxRecorteAnt modal21_p5_recorte_iniciar(const Modal21P5 *m) { (void)m; return (GfxRecorteAnt){ 0 }; }
void modal21_p5_recorte_encerrar(GfxRecorteAnt q) { (void)q; }
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) { return txt_linha_cru(e, s, r, g, b, a); }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }
float txt_bloco_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int m) { return txt_bloco(e, s, r, g, b, x, y, w, lh, a, m); }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int m) { return txt_bloco(e, s, r, g, b, x, y, w, lh, a, m); }
int ajustes_acento_entrada(int m) { (void)m; return 0; }
int ajustes_diagnostics_qr(void) { return 0; }
unsigned ajustes_tinta_preenchimento(int a, int b) { (void)a; (void)b; return 0; }
unsigned ajustes_tinta_sobre_acento(void) { return 0; }
int celular_abrir_digitar(const char *t) { (void)t; return 0; }
int celular_abrir_relatorio(const char *s) { (void)s; return 0; }
int celular_gerar_token(char *d, size_t n) { if (n) d[0] = 0; return 0; }
const char *celular_motivo(void) { return ""; }
int celular_reivindicar_regen(void) { return 0; }
void celular_relatorio_fixo(const char *t, int p) { (void)t; (void)p; }
int celular_restante_s(void) { return 0; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int logcloud_enviar(void) { return 0; }
void logcloud_esquecer(void) {}
int logcloud_estado(void) { return 0; }
void logcloud_motivo(char *d, int n) { if (n) d[0] = 0; }
void logcloud_url(char *d, int n) { if (n) d[0] = 0; }
int logexport_create(const char *s, char *p, size_t n) { (void)s; (void)p; (void)n; return 0; }
const char *registro_arquivo(void) { return ""; }
int modal21_p5_abrir(Modal21P5 *m, int f, GfxRect o, float ro, GfxRect d, float rd, int oc, int ok, int red) {
  (void)m; (void)f; (void)o; (void)ro; (void)d; (void)rd; (void)oc; (void)ok; (void)red; return 0; }
GfxRect modal21_p5_origem_padrao(void) { return (GfxRect){ 0, 0, 0, 0 }; }
int st_ime_falhou(void) { return 0; }
int st_ler_credencial(int d, char *s, size_t n, int *v) { (void)d; if (n) s[0] = 0; if (v) *v = 0; return 0; }
void st_voz_teclado_inicial(const char *t) { (void)t; }

// --- quem abre o teclado (campos.inc, tirado das fontes) -------------------------
enum { AR_ABA_VIVO = 1, AR_ABA_AGENDA = 2, AR_ZONA_LISTA = 3 };
static ArJogo arJogos[4]; static int arNJogos, arAba = AR_ABA_AGENDA, arZona, arFocoLista, arFiltroLiga = -1, arPedindoBusca;
static char arBusca[48], arBuscaN[48];
static void arTrocarAba(int i) { arAba = i; }
static int arPhEditLiga, arPhEditCampo;
static ArPhFonte fontePh;
int arena_ph_fontes_obter(ArPhFonte *v, int max) { if (v && max > 0) v[0] = fontePh; return 1; }
static char srvUrlBuf[256], srvUserBuf[96], srvPassBuf[96], srvNomeBuf[96], buscaTxt[128];
static int srvCampoEdit = -1, srvModal, buscando;
static void lmstudio_lib_servidor_salvar(const char *u, const char *n, const char *s, const char *a) { (void)u; (void)n; (void)s; (void)a; }
static void buscaComecar(int a) { (void)a; }
#define SORG_NOME_MAX 32   // salvosorg.h
static int buscaEstado; static char buscaTexto[TECLADO_MAX + 1]; static ToqueRolagem toqueBusca;
enum { POP_NADA }; static int tecladoPara, pop;
static const char *recomenda_minha_exibicao(void) { return ""; }
enum { AJ_JF_ENTRAR = 1, AJ_EM_ENTRAR }; static int stCampo;
static char jfUsuario[64], entrouComo[64], entrouSenha[160]; static int entradas;
static void entrou(const char *u, char *s) { snprintf(entrouComo, sizeof entrouComo, "%s", u); snprintf(entrouSenha, sizeof entrouSenha, "%s", s); entradas++; }
static void jellyfin_entrar_senha(const char *u, char *s) { entrou(u, s); }
static void emby_entrar_senha(const char *u, char *s) { entrou(u, s); }
static int esLigado(void) { return 0; }   // the look Stadium: off
static void esOrdenar(int *itens, int n) { (void)itens; (void)n; }
static void trocaCorpo(void) {}   // a passagem do painel do Sense, so desenho
#include "campos.inc"

static void quadro(void) { relogio += 16; nAlvo = 0; if (teclado_aberto()) teclado_atualizar(0.016f, relogio); celb_atualizar(0.016f); if (teclado_aberto()) teclado_desenhar(relogio); }
static void quadros(int k) { while (k-- > 0) quadro(); }
// A pessoa escreve no teclado do Android e aperta Concluir. O que ficou no campo.
static const char *digita(const char *s) { snprintf(doAndroid, sizeof doAndroid, "%s", s); temAndroid = 1; quadros(2); return teclado_texto(); }
static void aperta(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.type = SDL_KEYDOWN; e.key.keysym.sym = k; teclado_evento(&e);
  e.type = SDL_KEYUP; e.key.type = SDL_KEYUP; teclado_evento(&e); quadros(2);
}
static int achados(const char *s) {
  int v[4];
  arAtBusca(0, 0); digita(s); arenaLer();
  return arListaItens(v, 4);
}

int main(void) {
  // 1. O CAMPO CABE AO LADO DAS LETRAS: "the beatles" inteiro, com o texto de 85 a 130%.
  static const struct { const char *nome; int w, h, toque; float ate; } TELA[] = {
    { "TV", 1920, 1080, 0, 1.3f }, { "carro 1024x600", 1024, 600, 1, 1.3f }, { "carro 1280x720", 1280, 720, 1, 1.3f },
    { "carro 1920x720", 1920, 720, 1, 1.3f }, { "tablet 1024x768", 1024, 768, 1, 1.1f },   // 4:3 em 120-130% ainda corta palavras longas
    { "celular deitado", 844, 390, 1, 1.3f }, { "celular em pe", 390, 844, 1, 1.3f } };
  static const float TXT[] = { 0.85f, 1.0f, 1.1f, 1.2f, 1.3f };
  static const struct { const char *nome, *alfa; int max; } CAMPO[] = {
    { "busca", TECLADO_ALFA_BUSCA, 120 }, { "nome da lista", TECLADO_ALFA_NOME, 40 }, { "qualquer", TECLADO_ALFA_TUDO, 255 } };
  for (size_t t = 0; t < sizeof TELA / sizeof *TELA; t++)
    for (size_t e = 0; e < 5; e++)
      for (size_t c = 0; c < 3; c++) {
        if (TXT[e] > TELA[t].ate + 0.01f) continue;
        layout_modo_definir(TELA[t].toque); layout_tela_definir(TELA[t].w, TELA[t].h);
        escTxt = TXT[e]; campoW = 0.0f;
        teclado_abrir_com("Buscar", "Artista", CAMPO[c].max, CAMPO[c].alfa, "the beatles");
        quadros(3);
        PROVA(campoW >= larguraDe(TXT_AJ_INSP, "the beatles"), "%s, texto %.0f%%, %s: so %.0f px para o que foi digitado",
              TELA[t].nome, TXT[e] * 100, CAMPO[c].nome, campoW);
      }
  layout_modo_definir(0); layout_tela_definir(1920, 1080); escTxt = 1.0f;

  // 2. DIGITAR NA TV: com o teclado aberto o celular pareado ve o campo dele, mesmo com a
  // pagina dos Addons de musica anunciando o dela por baixo.
  teclado_abrir_com("Buscar", "", 40, TECLADO_ALFA_BUSCA, "");
  for (int k = 0; k < 5; k++) { quadro(); celb_campo(CELB_ADDON); }
  quadro();
  PROVA(campoTv == CELB_TECLADO, "o celular ve o campo %d e nao o do teclado", campoTv);
  snprintf(doCelular, sizeof doCelular, "Pink Floyd"); quadros(2);
  PROVA(!strcmp(teclado_texto(), "pink floyd"), "o texto do celular nao chegou: \"%s\"", teclado_texto());
  // Senha e e-mail so se digitam aqui.
  for (int k = 0; k < 3; k++) {
    teclado_abrir_com("Senha", "", 40, TECLADO_ALFA_TUDO, "");
    if (k == 0) teclado_tipo(TECLADO_TIPO_SENHA); else if (k == 1) teclado_tipo(TECLADO_TIPO_EMAIL); else teclado_mascarar(1);
    relogio += 1000; quadros(3);
    PROVA(campoTv == 0, "campo secreto %d anunciado ao celular (%d)", k, campoTv);
  }
  // A letra que o telefone mandou para o usuario e chega com a senha (ou o e-mail) ja aberta: nem
  // entra, nem fica para o campo que vier depois.
  { static const int ATRASO[] = { 0, 16, 50, 100, 200, 300, 380, 420, 900 };
    for (int tipo = 0; tipo < 3; tipo++) for (size_t i = 0; i < sizeof ATRASO / sizeof *ATRASO; i++) {
      doCelular[0] = 0; relogio += 5000; quadros(2);
      teclado_abrir_com("Usuário", "", 60, TECLADO_ALFA_TUDO, ""); quadros(5);
      snprintf(doCelular, sizeof doCelular, "maria"); quadros(3);
      PROVA(!strcmp(teclado_texto(), "maria"), "o usuario do telefone nao chegou: \"%s\"", teclado_texto());
      teclado_abrir_com("Senha", "", 80, TECLADO_ALFA_TUDO, "");
      if (tipo == 0) { teclado_tipo(TECLADO_TIPO_SENHA); teclado_mascarar(1); }
      else if (tipo == 1) teclado_tipo(TECLADO_TIPO_EMAIL); else teclado_mascarar(1);
      for (int k = 0; k < ATRASO[i]; k += 16) quadro();
      if (campoTv || !ATRASO[i]) snprintf(doCelular, sizeof doCelular, "maria2");   // sem campo aberto a TV recusa o texto (cast.c, rotaTexto)
      quadros(3);
      PROVA(!teclado_texto()[0], "campo secreto %d, letra %d ms depois: ficou \"%s\"", tipo, ATRASO[i], teclado_texto());
      PROVA(campoTv == 0, "campo secreto %d ainda aceita o telefone %d ms depois", tipo, ATRASO[i]);
      doCelular[0] = 0;
      teclado_abrir_com("Buscar", "", 40, TECLADO_ALFA_BUSCA, ""); quadros(3);
      PROVA(!teclado_texto()[0] && campoTv == CELB_TECLADO, "o campo seguinte: \"%s\", campo %d", teclado_texto(), campoTv);
    } }
  // O que chegou tarde para um campo nao entra no seguinte.
  teclado_abrir_com("Buscar", "", 40, TECLADO_ALFA_BUSCA, ""); quadros(3);
  snprintf(doCelular, sizeof doCelular, "do campo anterior"); celb_atualizar(0.016f);
  teclado_abrir_com("Nome da lista", "", 40, TECLADO_ALFA_NOME, "Kids"); quadros(3);
  PROVA(!strcmp(teclado_texto(), "Kids"), "o campo novo herdou \"%s\"", teclado_texto());

  // 3. BUSCA DA ARENA: o espaco que o Android poe no fim, acentos e caixa.
  arNJogos = 3;
  snprintf(arJogos[0].casa, sizeof arJogos[0].casa, "Barcelona"); snprintf(arJogos[0].fora, sizeof arJogos[0].fora, "Real Madrid");
  snprintf(arJogos[1].casa, sizeof arJogos[1].casa, "Atlético Mineiro"); snprintf(arJogos[1].fora, sizeof arJogos[1].fora, "Grêmio");
  snprintf(arJogos[2].casa, sizeof arJogos[2].casa, "São Paulo"); snprintf(arJogos[2].fora, sizeof arJogos[2].fora, "Santos");
  { static const struct { const char *q; int n; } B[] = { { "Barcelona ", 1 }, { " barcelona", 1 }, { "Atlético", 1 }, { "atletico", 1 },
      { "GRÊMIO", 1 }, { "sao paulo", 1 }, { "São Paulo ", 1 }, { "real madrid", 1 }, { "Lakers", 0 }, { "   ", 3 }, { "", 3 } };
    for (size_t k = 0; k < sizeof B / sizeof *B; k++) { int n = achados(B[k].q); PROVA(n == B[k].n, "Arena, busca \"%s\": %d jogos, eram %d", B[k].q, n, B[k].n); } }

  // 4. ENDERECOS: os sinais ficam, o espaco das pontas nao.
#define YT2 "https://www.youtube.com/@channelone|https://www.youtube.com/channel/UCAbC_dE-9"
  snprintf(fontePh.ytCanais, sizeof fontePh.ytCanais, "%s", YT2);
  arAtPhEditarFonte(0, 0);
  PROVA(!strcmp(digita(YT2 " "), YT2), "Arena, canais do YouTube: \"%s\"", teclado_texto());
  arAtPhEditarFonte(0, 1);
  PROVA(!strcmp(digita("https://www.facebook.com/onesports "), "https://www.facebook.com/onesports"), "Arena, Facebook: \"%s\"", teclado_texto());
  ptSrvCampo(0, 0); digita(" http://music.example.com:4533/rest "); servidorLer();
  PROVA(!strcmp(srvUrlBuf, "http://music.example.com:4533/rest"), "Meu servidor: \"%s\"", srvUrlBuf);
  ptSrvCampo(1, 0); digita("João da Silva"); servidorLer();
  PROVA(!strcmp(srvUserBuf, "João da Silva"), "Meu servidor, usuario: \"%s\"", srvUserBuf);
  ptSrvCampo(1, 0); digita("Maria "); servidorLer();   // o espaco que o Android poe depois da sugestao
  PROVA(!strcmp(srvUserBuf, "Maria"), "Meu servidor, usuario: \"%s\"", srvUserBuf);
  ptSrvCampo(2, 0); digita("uma senha "); servidorLer();
  PROVA(!strcmp(srvPassBuf, "uma senha "), "Meu servidor, senha: \"%s\"", srvPassBuf);   // a senha fica como foi digitada

  //    Jellyfin e Emby: usuario e senha chegam inteiros, com todos os sinais; a senha pode ser vazia.
  { static const struct { const char *u, *uFica, *s; } J[] = { { "Maria ", "Maria", "Casa(2024) " }, { "O'Brien", "O'Brien", "a,b;c:d" },
      { "Jo\xc3\xa3o Silva", "Jo\xc3\xa3o Silva", " !\"#$%&'()*+,-./0123456789:;<=>?@[\\]^_`{|}~" } };
    for (stCampo = AJ_JF_ENTRAR; stCampo <= AJ_EM_ENTRAR; stCampo++) for (size_t k = 0; k < sizeof J / sizeof *J; k++) {
      entradas = 0; teclado_abrir_com("Usuario", "", 64, JF_ALFA_SENHA, NULL); teclado_aceitar_utf8(1);
      digita(J[k].u); jfLer();
      PROVA(teclado_aberto() && !entradas, "servidor %d: a senha nao abriu depois do usuario", stCampo);
      digita(J[k].s); jfLer();
      PROVA(entradas == 1 && !strcmp(entrouComo, J[k].uFica) && !strcmp(entrouSenha, J[k].s), "servidor %d: entrou %d vez(es) como \"%s\" com \"%s\"", stCampo, entradas, entrouComo, entrouSenha);
    }
    //  Sem senha: um fim vazio do teclado do Android nao entra (e um OK que sobrou); o Concluir do cartao entra.
    stCampo = AJ_EM_ENTRAR; entradas = 0; teclado_abrir_com("Usuario", "", 64, JF_ALFA_SENHA, NULL); teclado_aceitar_utf8(1);
    digita("Maria"); jfLer(); digita(""); jfLer();
    PROVA(teclado_aberto() && !entradas, "um OK antes do teclado do Android entrou com a senha vazia");
    { Uint32 abriu = relogio;
      for (int k = 0; k < 16; k++) aperta(k < 12 ? SDLK_DOWN : SDLK_RIGHT);
      relogio = abriu + 200;   // o segundo toque de um toque duplo no Concluir do usuario
      aperta(SDLK_RETURN); jfLer();
      PROVA(teclado_aberto() && !entradas, "um toque duplo no Concluir do usuario entrou com a senha vazia");
      relogio = abriu + 2000; }
    aperta(SDLK_RETURN); jfLer();
    PROVA(entradas == 1 && !strcmp(entrouComo, "Maria") && !entrouSenha[0], "sem senha: entrou %d vez(es) como \"%s\"", entradas, entrouComo);
    if (teclado_aberto()) aperta(SDLK_ESCAPE);
    jfUsuario[0] = 0; stCampo = 0; }

  // 5. NOMES COM ACENTO.
  buscaAbrir();
  PROVA(!strcmp(digita("canção nova"), "canção nova"), "guia: \"%s\"", teclado_texto());
  tecladoNome(TK_CRIAR, "");
  PROVA(!strcmp(digita("família"), "família"), "categoria: \"%s\"", teclado_texto());
  tecladoNome(TK_CRIAR, "");
  PROVA(!strcmp(digita("áááááááááááááááá"), "áááááááááááá"), "categoria no teto de %d: \"%s\"", SP_NOME_LETRAS, teclado_texto());
  nomeSocial();
  PROVA(!strcmp(digita("joão silva"), "joão silva"), "nome para os amigos: \"%s\"", teclado_texto());

  // 6. teclado_texto_aparado corta no caractere e nunca devolve so espacos.
  { char p[6]; teclado_abrir_com("x", "", 40, TECLADO_ALFA_BUSCA, "  ação  "); teclado_texto_aparado(p, sizeof p);
    PROVA(!strcmp(p, "açã"), "aparado em 6 bytes: \"%s\"", p);
    teclado_abrir_com("x", "", 40, TECLADO_ALFA_BUSCA, "    "); teclado_texto_aparado(p, sizeof p);
    PROVA(!p[0], "so espacos virou \"%s\"", p); }

  // 7. A ILHA DA MUSICA fica abaixo da barra da tela, e dentro dela.
  for (size_t t = 0; t < sizeof TELA / sizeof *TELA; t++) {
    static const float FIM[] = { 0.0f, 92.0f, 128.0f, 252.0f };
    layout_modo_definir(TELA[t].toque); layout_tela_definir(TELA[t].w, TELA[t].h);
    for (int k = 0; k < 4; k++) {
      nAlvo = 0; lmilha_definir(1, 0, FIM[k], 0); lmilha_desenhar(); lmilha_desenhar_rodape();
      PROVA(nAlvo == (layout_rodape() > 0.0f ? 4 : 3), "%s: a ilha perdeu um botao (%d)", TELA[t].nome, nAlvo);
      for (int i = 0; i < nAlvo; i++)
        PROVA(alvoV[i].y >= FIM[k] && alvoV[i].x >= 0.0f && alvoV[i].x + alvoV[i].w <= NV_TELA_W, "%s, barra ate %.0f: botao da ilha em x %.0f y %.0f",
              TELA[t].nome, FIM[k], alvoV[i].x, alvoV[i].y);
    }
  }
  printf("teclado e campos: %d provas, %d falhas\n", provas, falhas);
  return falhas != 0;
}
