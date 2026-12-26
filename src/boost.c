// See boost.h. Sizes are the px of the approved drawing (TV 1280x720, phone 390 wide)
// times `U`, as in lmaddontela.c, whose focus and touch rules this page follows.
#include "boost.h"
#include "ajustes.h"
#include "anim.h"
#include "boostregra.h"
#include "dados.h"
#include "escala.h"
#include "gfx.h"
#include "gpunivel.h"
#include "home.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "perfiltv.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int cel(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float laEsc(void) { return cel() ? escala_min(1.75f) : 1.0f; }
#define LW (NV_LAYOUT_REAL_W / laEsc())
#define LH (NV_LAYOUT_REAL_H / laEsc())
#define TOQUE_MIN 132.0f     // 44 dp on a phone (1080 = the short edge)
static float U = 1.5f;

enum { F_FECHADO = 0, F_INICIO, F_PODE, F_RODANDO, F_PRONTO, F_NADA, F_LIGADO, F_OFERTA };
enum { I_VOLTAR = 1, I_COMECAR, I_PODE, I_PARAR, I_FICA, I_DESFAZ, I_FECHA, I_DENOVO, I_SUGERE, I_AGORANAO, I_NUNCA, I_ITEM = 20 };

static int fase, foco;
static BoostEstado est;
static BoostMotor motor;
static int inicio[BI_N];             // applied when the run began (a second run starts from the originals)
static float rol, rolMax;
static Uint32 agoraQ;
static int semHome;                  // Start was pressed and Home had no rows yet

// --- measuring ------------------------------------------------------------------
enum { P_AQUECE = 0, P_ASSENTA, P_MEDE };
#define T_AQUECE 4000u               // one lap of Home; as many as it takes (boostr_firme)
#define T_MEDE   4000u
#define T_PASSO  250u
static int parte, tecla;
static Uint32 parteEm, assenta, parteDur, corridaEm;
static Uint64 ultQ;
static float quadro[1024];
static int voltas, pesado;           // laps of the warm-up; pictures have to load again
static double voltaFps;
static int nQuadro;
static double vivoMs; static int vivoN, vivoFps;     // the number that moves on the page
static Uint32 vivoEm;
// Home, while nobody asks: ten-second windows for the suggestion.
static double casaMs; static int casaN, casaFps, lentas;
// The start page shows Home WHILE IT MOVES: standing still it is near 60 anywhere.
static double andaMs; static int andaN, andaFps;
static SDL_atomic_t mexeuEm;
static int SDLCALL espiar(void *u, SDL_Event *e) {
  (void)u;
  if (e->type == SDL_FINGERMOTION || e->type == SDL_MOUSEWHEEL ||
      (e->type == SDL_KEYDOWN && (e->key.keysym.sym == SDLK_UP || e->key.keysym.sym == SDLK_DOWN || e->key.keysym.sym == SDLK_LEFT || e->key.keysym.sym == SDLK_RIGHT)))
    SDL_AtomicSet(&mexeuEm, (int)SDL_GetTicks());
  return 0;
}
static int homeFps(void) { return andaFps > 0 ? andaFps : est.passeio; }

static double alvoFps(void) {
  SDL_DisplayMode m;
  int hz = SDL_GetCurrentDisplayMode(0, &m) == 0 ? m.refresh_rate : 0;
  return hz >= 24 && hz < 60 ? hz : 60;
}
static void salvar(void) {
  char t[1200];
  if (!est.testando && layout_tv_ativo()) est.semFosco = !ajustes_boost_ler(BI_FOSCO);
  boostr_escrever(&est, t, sizeof t);
  dados_gravar("boost.txt", t);
}
static int ativo(int i) { return est.ligado && est.mudou[i] && ajustes_boost_ler(i) == est.depois[i]; }
static void publicar(void) {
  int i, n = 0;
  for (i = 0; i < BI_N; i++) n += ativo(i);
  ajustes_boost_estado(n > 0);
}
// Live, on this frame, without saving.
static void por(int i, int v) {
  ajustes_boost_provar(i, v);
  if (i == BI_IMAGENS) pesado = 1;
  if (i == BI_RESOLUCAO) gpun_boost_resolucao(v == ajustes_boost_res(720) ? 720 : v == ajustes_boost_res(1080) ? 1080 : 0);
}

void boost_iniciar(void) {
  char *t = dados_ler("boost.txt");
  int i;
  boostr_ler(&est, t);
  free(t);
  SDL_AddEventWatch(espiar, NULL);
  if (est.semFosco && layout_tv_ativo()) ajustes_boost_provar(BI_FOSCO, 0);
  if (est.testando) {                // closed in the middle of a run
    for (i = 0; i < BI_N; i++) if (ajustes_boost_ler(i) != est.ini[i]) ajustes_boost_gravar(i, ajustes_boost_ler(i), est.ini[i]);
    est.testando = 0;
    salvar();
    printf("[boost] the last run did not finish: settings as they were\n");
  }
  publicar();
}

static void irPara(int f, int alvo) { fase = f; foco = alvo; rol = 0.0f; }
static void parteIr(int p, Uint32 dur) { parte = p; parteEm = agoraQ; parteDur = dur; tecla = 0; nQuadro = 0; }
static void tirarHome(void) { (void)home_pediu_menu(); (void)home_pediu_social(); }

static void candidatos(void) {
  int v, h = gpun_boost_altura();
  memset(motor.nCand, 0, sizeof motor.nCand);
  v = motor.antes[BI_EFEITOS];
  if (v < 3 && !gfx_efeitos_minimos()) { if (v < 2) motor.cand[BI_EFEITOS][motor.nCand[BI_EFEITOS]++] = 2; motor.cand[BI_EFEITOS][motor.nCand[BI_EFEITOS]++] = 3; }
  if (motor.antes[BI_FOSCO] && ajustes_vidro() && ajustes_vidro_fosco() && !gfx_efeitos_minimos()) motor.nCand[BI_FOSCO] = 1;   // cand = 0: off
  if (h > 720 && layout_tv_ativo()) { motor.cand[BI_RESOLUCAO][0] = ajustes_boost_res(h > 1080 ? 1080 : 720); motor.nCand[BI_RESOLUCAO] = 1; }
  if (motor.antes[BI_IMAGENS] > 0) { motor.cand[BI_IMAGENS][0] = motor.antes[BI_IMAGENS] - 1; motor.nCand[BI_IMAGENS] = 1; }
  if (motor.antes[BI_ANIMACOES] != 1) { motor.cand[BI_ANIMACOES][0] = 1; motor.nCand[BI_ANIMACOES] = 1; }
}
static void comecar(void) {
  int i;
  semHome = !home_tem_fileiras();
  if (semHome) return;
  memset(&motor, 0, sizeof motor);
  for (i = 0; i < BI_N; i++) { inicio[i] = est.ini[i] = ajustes_boost_ler(i); motor.antes[i] = ativo(i) ? est.antes[i] : inicio[i]; }
  est.testando = 1;
  salvar();
  gpun_boost_comecar(motor.antes[BI_EFEITOS]);
  for (i = 0; i < BI_N; i++) if (motor.antes[i] != inicio[i]) por(i, motor.antes[i]);
  candidatos();
  motor.permitido = est.permitido; motor.alvo = alvoFps(); motor.por = por;
  boostr_comecar(&motor);
  voltas = pesado = 0; voltaFps = 0;
  vivoFps = homeFps(); vivoMs = 0; vivoN = 0; vivoEm = agoraQ; ultQ = 0; corridaEm = agoraQ;
  parteIr(P_AQUECE, T_AQUECE);
  irPara(F_RODANDO, I_PARAR);
  printf("[boost] start: target=%.0f effects=%d frost=%d resolution=%d(%dp) pictures=%d animations=%d\n", motor.alvo,
         motor.antes[0], motor.antes[1], motor.antes[2], gpun_boost_altura(), motor.antes[3], motor.antes[4]);
}
// Stop, a video, the app closing the page: as it was before Start.
static void abortar(void) {
  int i;
  for (i = 0; i < BI_N; i++) if (ajustes_boost_ler(i) != inicio[i]) por(i, inicio[i]);
  gpun_boost_fim();
  est.testando = 0;
  salvar(); publicar(); tirarHome();
  printf("[boost] stopped: settings as they were\n");
}
static void terminou(void) {
  int i;
  est.rodou = (long long)time(NULL);
  est.passeio = (int)(motor.fps0 + 0.5); andaFps = 0;
  if (motor.fim == BF_GANHOU) { irPara(F_PRONTO, I_FICA); }
  else {                             // nothing to keep: the originals are applied
    for (i = 0; i < BI_N; i++) {
      if (est.ligado && est.mudou[i] && inicio[i] == est.depois[i] && inicio[i] != motor.antes[i])
        ajustes_boost_gravar(i, inicio[i], motor.antes[i]);
      est.mudou[i] = 0;
    }
    est.ligado = est.testando = 0;
    gpun_boost_fim();
    salvar(); publicar();
    irPara(F_NADA, I_FECHA);
  }
  tirarHome();
  printf("[boost] end: result=%d %.1f -> %.1f fps, %u s |", motor.fim, motor.fps0, motor.fps1, (unsigned)((agoraQ - corridaEm) / 1000u));
  for (i = 0; i < BI_N; i++) printf(" %d:%d(%+.1f)", i, motor.est[i], motor.ganho[i]);
  printf("\n"); fflush(stdout);
}
static void ficar(void) {
  int i;
  for (i = 0; i < BI_N; i++) {
    est.mudou[i] = motor.est[i] == BR_GANHOU;
    est.antes[i] = motor.antes[i]; est.depois[i] = motor.atual[i];
    est.ganho[i] = (int)(motor.ganho[i] + 0.5);
    if (motor.atual[i] != inicio[i] || est.mudou[i]) ajustes_boost_gravar(i, inicio[i], motor.atual[i]);
  }
  est.fps0 = (int)(motor.fps0 + 0.5); est.fps1 = (int)(motor.fps1 + 0.5);
  est.passeio = est.fps1;
  est.ligado = 1; est.testando = 0;
  gpun_boost_fim();
  salvar(); publicar();
  fase = F_FECHADO;
  ilha_avisar("boost", ILHA_OK, NULL, i18n("O Legacy+ Boost está ligado"), 5000u, 0);
}
static void devolver(int i) {        // one setting back to what it was; a value changed by hand stays
  if (ativo(i)) {
    ajustes_boost_gravar(i, est.depois[i], est.antes[i]);
    if (i == BI_RESOLUCAO) gpun_boost_resolucao(0);
  }
}
static void desfazerTudo(void) {
  int i, disco[BI_N];
  if (est.ligado && fase != F_PRONTO) { est.passeio = est.fps0; andaFps = 0; }
  if (fase == F_PRONTO) {
    boostr_desfazer(&motor);
    memcpy(disco, inicio, sizeof disco);
    memcpy(inicio, motor.antes, sizeof inicio);
    abortar();
    for (i = 0; i < BI_N; i++) if (disco[i] != motor.antes[i]) ajustes_boost_gravar(i, disco[i], motor.antes[i]);
  }
  for (i = 0; i < BI_N; i++) { devolver(i); est.mudou[i] = 0; }
  est.ligado = 0;
  salvar(); publicar();
}

static const SDL_Keycode PASSEIO[16] = {   // Home, there and back: ends where it began
  SDLK_DOWN, SDLK_RIGHT, SDLK_RIGHT, SDLK_RIGHT, SDLK_LEFT, SDLK_LEFT, SDLK_LEFT,
  SDLK_DOWN, SDLK_RIGHT, SDLK_RIGHT, SDLK_RIGHT, SDLK_LEFT, SDLK_LEFT, SDLK_LEFT, SDLK_UP, SDLK_UP };
static void passear(Uint32 t) {
  int n = (int)(t / T_PASSO) + 1, max = (int)(parteDur / T_PASSO);
  if (n > max) n = max;
  for (; tecla < n; tecla++) {
    SDL_Event e;
    memset(&e, 0, sizeof e);
    e.key.keysym.sym = PASSEIO[tecla % 16];
    e.key.keysym.scancode = SDL_GetScancodeFromKey(e.key.keysym.sym);
    e.type = SDL_KEYDOWN; e.key.state = SDL_PRESSED; home_evento(&e);
    e.type = SDL_KEYUP; e.key.state = SDL_RELEASED; home_evento(&e);
    tirarHome();                     // Left on the first card asks for the side menu
  }
}
static Uint32 assentar(void) { int p = pesado; pesado = 0; return p ? 2200u : 1000u; }   // other pictures have to load
static void medir(double ms) {
  Uint32 t = agoraQ - parteEm;
  if (ms > 0 && ms < 1000) {
    vivoMs += ms; vivoN++;
    if (parte != P_ASSENTA && nQuadro < (int)(sizeof quadro / sizeof *quadro)) quadro[nQuadro++] = (float)ms;
  }
  if (agoraQ - vivoEm >= 500u && vivoN) { vivoFps = (int)(vivoN * 1000.0 / vivoMs + 0.5); vivoMs = 0; vivoN = 0; vivoEm = agoraQ; }
  if (parte != P_ASSENTA) passear(t);
  if (t < parteDur) return;
  if (parte == P_AQUECE) {
    double fps = boostr_fps(quadro, nQuadro);
    int firme = boostr_firme(voltaFps, fps, ++voltas);
    printf("[boost] warm-up lap %d: %.1f fps\n", voltas, fps);
    voltaFps = fps;
    if (!firme) { parteIr(P_AQUECE, T_AQUECE); return; }
    candidatos(); pesado = 0; parteIr(P_ASSENTA, 600u); return;
  }
  if (parte == P_ASSENTA) { parteIr(P_MEDE, T_MEDE); return; }
  if (nQuadro < 12 && t < 9000u) return;
  { double fps = boostr_fps(quadro, nQuadro);
    int item = motor.item, c = motor.c, prova = motor.prova;
    boostr_medida(&motor, fps);
    printf("[boost] item=%d.%d%s fps=%.1f reference=%.1f frames=%d\n", item, c, prova ? " original again" : "", fps, motor.ref, nQuadro); }
  if (motor.fim) terminou();
  else { assenta = assentar(); parteIr(P_ASSENTA, assenta); }
}

int boost_aberto(void) { return fase != F_FECHADO && fase != F_OFERTA; }
int boost_medindo(void) { return fase == F_RODANDO; }
int boost_oferta(void) { return fase == F_OFERTA; }
void boost_abrir(void) {
  int i, n = 0;
  if (boost_aberto()) return;
  for (i = 0; i < BI_N; i++) n += ativo(i);
  semHome = 0;
  irPara(n ? F_LIGADO : F_INICIO, n ? I_DENOVO : I_COMECAR);
}
static void fechar(void) {
  if (fase == F_RODANDO) abortar();
  else if (fase == F_PRONTO) { ficar(); return; }    // Back on the result keeps it; it can be undone any time
  fase = F_FECHADO;
}

void boost_atualizar(Uint32 agora, int homeOk, int homeLivre, int ocupado) {
  Uint64 q = SDL_GetPerformanceCounter();
  double ms = ultQ ? (double)(q - ultQ) * 1000.0 / (double)SDL_GetPerformanceFrequency() : 0;
  static Uint32 conferir;
  agoraQ = agora; ultQ = q;
  if (ocupado) { if (fase != F_FECHADO) fechar(); casaMs = 0; casaN = 0; return; }
  if (fase == F_RODANDO) {
    if (!homeOk) { abortar(); irPara(F_INICIO, I_COMECAR); semHome = 1; return; }
    medir(ms);
    return;
  }
  if (agora - conferir >= 2000u) {   // a boosted setting changed by hand in Settings
    conferir = agora;
    publicar();
    if (est.semFosco && !est.testando && layout_tv_ativo() && ajustes_boost_ler(BI_FOSCO)) salvar();
  }
  if (fase == F_OFERTA && !homeLivre) { fase = F_FECHADO; return; }
  if (fase != F_FECHADO || !homeLivre) { casaMs = 0; casaN = 0; return; }
  if (ms <= 0 || ms >= 1000 || agora < 60000u) return;       // the first minute is loading, not the TV
  if (SDL_GetTicks() - (Uint32)SDL_AtomicGet(&mexeuEm) < 400u) {
    andaMs += ms; andaN++;
    if (andaMs >= 3000) { andaFps = (int)(andaN * 1000.0 / andaMs + 0.5); andaMs = 0; andaN = 0; }
  }
  casaMs += ms; casaN++;
  if (casaMs < 10000) return;
  casaFps = (int)(casaN * 1000.0 / casaMs + 0.5);
  lentas = casaFps < BOOST_LENTO ? lentas + 1 : 0;
  casaMs = 0; casaN = 0;
  if (boostr_sugerir(&est, (long long)time(NULL), lentas)) {
    lentas = 0;
    est.oferta = (long long)time(NULL);
    salvar();
    irPara(F_OFERTA, I_COMECAR);
    printf("[boost] suggested: Home at %d fps\n", casaFps);
  }
}

// --- pieces -----------------------------------------------------------------------
typedef struct { int r, g, b; } Cor;
static const Cor C1 = { 245, 246, 248 }, C2 = { 211, 215, 223 }, C3 = { 190, 196, 207 }, CAV = { 255, 194, 122 };
static float ac[3];
static Cor cAcT, cTinta;
typedef struct { int id, off; GfxRect r; } Item;
static Item it[24];
static int nIt, itFase;
static float cy0, cy1;

static void cores(void) {
  float t = ajustes_acento_tinta(&ac[0], &ac[1], &ac[2]);
  int *p = &cAcT.r;
  for (int i = 0; i < 3; i++) p[i] = (int)((ac[i] * 0.52f + 0.48f) * 255.0f + 0.5f);
  cTinta = t > 0.5f ? (Cor){ 255, 255, 255 } : (Cor){ 11, 12, 16 };
}
// The same drawing in every measurement: see boost.h.
static int simples(void) {
  return fase == F_RODANDO || anim_politica_reduzida || ajustes_animacoes_reduzidas() || ptv_gpu_fraca_atual() || gfx_efeitos_minimos();
}
static TxtEstilo E(float px, int forte) {
  static const struct { int c; TxtEstilo e; } R[] = { { 16, TXT_ILHA_NUM }, { 17, TXT_ILHA_GENERO }, { 18, TXT_G18R }, { 19, TXT_ILHA_SUB },
    { 20, TXT_AJ_SUB }, { 22, TXT_AJ_TEXTO }, { 24, TXT_ILHA_CORPO }, { 25, TXT_DET_META }, { 28, TXT_G28R } };
  static const struct { int c; TxtEstilo e; } B[] = { { 16, TXT_G16B }, { 18, TXT_AJ_CHIP }, { 20, TXT_G20B }, { 21, TXT_G21B },
    { 22, TXT_ILHA_SECAO }, { 23, TXT_G23B }, { 24, TXT_ILHA_NOME }, { 25, TXT_AJ_NOME }, { 26, TXT_G26B }, { 28, TXT_G28B },
    { 30, TXT_G30B }, { 33, TXT_AJ_INSP }, { 36, TXT_ILHA_PERGUNTA }, { 40, TXT_ILHA_TITULO }, { 46, TXT_V2_A3TIT }, { 50, TXT_NOV_TITULO },
    { 57, TXT_TITULO2 }, { 64, TXT_AJ_NUM64 }, { 88, TXT_LOG_COD }, { 110, TXT_AJ_NUM110 }, { 150, TXT_V2_NUM150 } };
  float q = px * U + 0.6f;
  int n = forte ? (int)(sizeof B / sizeof *B) : (int)(sizeof R / sizeof *R), k = 0;
  for (int i = 0; i < n; i++) if ((float)(forte ? B[i].c : R[i].c) <= q) k = i;
  return forte ? B[k].e : R[k].e;
}
static float altE(TxtEstilo e) { return (float)txt_linha(e, "Ag", 255, 255, 255, 255).h; }
static float larg(TxtEstilo e, const char *s) { return (float)txt_largura(e, s); }
// The heaviest text of the approved size that still fits: other languages are longer.
static TxtEstilo cabe(float px, float min, int forte, const char *s, float lim) {
  while (px > min && larg(E(px, forte), s) > lim) px -= 1.0f;
  return E(px, forte);
}
static float T(TxtEstilo e, const char *s, float x, float y, float lim, Cor c) {
  TxtLinha l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  txt_desenhar_alpha(l, x, y, 1.0f);
  return (float)l.w;
}
static void TC(TxtEstilo e, const char *s, float cx, float y, float lim, Cor c) {
  TxtLinha l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, 1.0f);
}
static float P(TxtEstilo e, const char *s, float x, float y, float w, Cor c, int max) {
  return txt_bloco_corta(e, s, c.r, c.g, c.b, x, y, w, altE(e) * 1.17f, 1.0f, max);
}
// Centred: up to four lines, broken at the spaces.
static float PC(TxtEstilo e, const char *s, float cx, float y, float w, Cor c) {
  char l[200] = "", t[400];
  float h = 0.0f;
  while (*s) {
    size_t n = strcspn(s, " ");
    snprintf(t, sizeof t, "%s%s%.*s", l, l[0] ? " " : "", (int)n, s);
    if (l[0] && (larg(e, t) > w || strlen(t) >= sizeof l)) { TC(e, l, cx, y + h, w, c); h += altE(e) * 1.17f; snprintf(l, sizeof l, "%.*s", (int)n, s); }
    else snprintf(l, sizeof l, "%s", t);
    s += n; while (*s == ' ') s++;
  }
  if (l[0]) { TC(e, l, cx, y + h, w, c); h += altE(e) * 1.17f; }
  return h;
}
static float altP(TxtEstilo e, const char *s, float w, int max) { return txt_bloco_corta(e, s, 0, 0, 0, 0, 0, w, altE(e) * 1.17f, 0.0f, max); }
static void IC(const char *n, float x, float y, float t, Cor c) { gfx_icone((GfxRect){ x, y, t, t }, n, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1.0f); }
static float ra(GfxRect r, float px) { float m = fminf(r.w, r.h); return m > 1.0f ? fminf(0.5f, px * U / m) : 0.5f; }
static void painel(GfxRect r, float px) {
  float k = ra(r, px);
  gfx_cor(r, k, 1, 1, 1, 0.075f);
  if (!simples()) gfx_luz_canto(r, k, r.w * 0.10f, -r.h * 0.05f, fmaxf(r.w, r.h) * 0.75f, 1, 1, 1, 0.10f);
  gfx_vidro_aro(r, k, 1.5f, 1, 1, 1, 0.18f);
}
static void sub(GfxRect r, float px) { float k = ra(r, px); gfx_cor(r, k, 1, 1, 1, 0.07f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.14f); }
static int emFoco(int id) { return !cel() && foco == id; }
static void anel(GfxRect r, float px) { gfx_anel_fora(r, ra(r, px), 4.5f, 4.0f, 1, 1, 1, 0.96f); }

static void ativar(int id);
static void ptFoco(int id, int f) { if (f == fase) foco = id; }
static void ptAtiva(int id, int f) { if (f != fase) return; foco = id; ativar(id); }
static void item(int id, GfxRect r) {
  if (nIt < (int)(sizeof it / sizeof *it)) it[nIt++] = (Item){ id, 0, r };
  if (cel()) {
    float m = TOQUE_MIN / laEsc();
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  if (r.y < cy0) { r.h -= cy0 - r.y; r.y = cy0; }
  if (r.y + r.h > cy1) r.h = cy1 - r.y;
  if (r.h > 6.0f) ponteiro_alvo(r.x, r.y, r.w, r.h, ptFoco, ptAtiva, id, fase);
}
static float botao(int id, float x, float y, float w, float h, const char *s, const char *ic, int cheio) {
  float px = cel() ? 17.0f : cheio ? 20.0f : 19.0f, is = 20.0f * U, vi = ic ? is + 10.0f * U : 0.0f, tw;
  TxtEstilo e = E(px, 1);
  GfxRect r;
  Cor c = cheio ? (Cor){ 11, 12, 16 } : C1;
  if (w <= 0.0f) w = larg(e, s) + 76.0f * U + vi;
  r = (GfxRect){ x, y, w, h * U };
  e = cabe(px, 12.0f, 1, s, w - 24.0f * U - vi);
  if (cheio) gfx_cor(r, 0.5f, 0.961f, 0.965f, 0.973f, 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, emFoco(id) ? 0.18f : 0.09f); gfx_vidro_aro(r, 0.5f, 1.5f, 1, 1, 1, 0.20f); }
  tw = fminf(larg(e, s), w - 24.0f * U - vi);
  { float tx = r.x + (r.w - tw - vi) * 0.5f;
    if (ic) { IC(ic, tx, r.y + (r.h - is) * 0.5f, is, c); tx += vi; }
    T(e, s, tx, r.y + (r.h - altE(e)) * 0.5f, tw + 2.0f, c); }
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r);
  return w;
}
// The two buttons at the foot of a phone page: stacked, or side by side on its side.
static int baixo(void) { return LH < 560.0f * U; }
static float peDois(void) { return (baixo() ? 24.0f + 54.0f : 34.0f + 54.0f + 10.0f + 50.0f) * U; }
static void dois(float x, float y, float w, int a, const char *ta, int b, const char *tb, const char *ib) {
  float m = (w - 12.0f * U) * 0.5f;
  if (baixo()) { botao(a, x, y, m, 54, ta, NULL, 1); botao(b, x + m + 12.0f * U, y, m, 54, tb, ib, 0); return; }
  botao(a, x, y, w, 54, ta, NULL, 1);
  botao(b, x, y + 64.0f * U, w, 50, tb, ib, 0);
}
static void chave(float x, float yc, int on) {        // x = the right edge
  float w = (cel() ? 50.0f : 56.0f) * U, h = (cel() ? 30.0f : 32.0f) * U, k = h - 8.0f * U;
  GfxRect r = { x - w, yc - h * 0.5f, w, h };
  if (on) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.16f); gfx_anel(r, 0.5f, 1.2f, 1, 1, 1, 0.20f); }
  { int ti = on && ac[0] > 0.9f && ac[1] > 0.9f && ac[2] > 0.9f;
    float v = ti ? 0.09f : on ? 1.0f : 0.80f;
    gfx_cor((GfxRect){ on ? r.x + r.w - k - 4.0f * U : r.x + 4.0f * U, r.y + 4.0f * U, k, k }, 0.5f, v, v, v, 1.0f); }
}
// The mark: the play button of Legacy+ with three echoes. While Boost works they light
// up one after the other; with reduced animations they stay still.
static void marca(float x, float y, float h, int anda) {
  static const char *const N[3] = { "boost_eco3", "boost_eco2", "boost_eco1" };
  static const float A[3] = { 0.28f, 0.50f, 0.78f };
  GfxRect r = { x, y, h * 4.0f / 3.0f, h };
  float f = fmodf((float)agoraQ / 1500.0f, 1.0f);
  for (int i = 0; i < 3; i++) {
    float a = A[i];
    if (anda && !anim_politica_reduzida) { float d = fmodf(f + 1.0f - (2 - i) * 0.17f, 1.0f); a *= d < 0.40f ? 0.25f + 0.75f * d / 0.40f : 1.0f; }
    gfx_icone_cor_grande(r, N[i], a);
  }
  gfx_icone_cor_grande(r, "boost_corpo", 1.0f);
}
// The name is 536 px wide: as an ordinary icon it would be read at 128 and stretched.
static float nome(float x, float y, float px) {       // px = the letter size in the drawing
  float h = px * 76.0f / 60.0f * U, w = h * 536.0f / 76.0f;
  gfx_icone_cor_grande((GfxRect){ x, y, w, h }, "boost_nome", 1.0f);
  return w;
}
static const char *aparelho(const char *tv, const char *movel) { return cel() ? movel : tv; }

static void ponta(float cx, float cy, float raio, float esp, float p, float r, float g, float b, float a) {
  float t = (float)M_PI * (1.0f - p), d = esp;
  gfx_cor((GfxRect){ cx + cosf(t) * raio - d * 0.5f, cy - sinf(t) * raio - d * 0.5f, d, d }, 0.5f, r, g, b, a);
}
static void arco(float cx, float cy, float raio, float esp, float p0, float p1, const float c[3], float a) {
  float f = raio + esp * 0.5f;
  if (p1 - p0 < 0.004f) return;
  gfx_arco((GfxRect){ cx - f, cy - f, f * 2.0f, f * 2.0f }, esp, 0.75f + p0 * 0.5f, (p1 - p0) * 0.5f, c[0], c[1], c[2], a);
  if (a >= 0.99f) { ponta(cx, cy, raio, esp, p0, c[0], c[1], c[2], a); ponta(cx, cy, raio, esp, p1, c[0], c[1], c[2], a); }
}
// The meter, 0 to 60. fps <= 0 = not measured yet. `de` = where the run started. Returns the height.
static float medidor(float cx, float y, float w, int fps, int de, int lento) {
  static const float BR[3] = { 1, 1, 1 }, AM[3] = { 1.0f, 0.76f, 0.48f };
  float raio = w * 100.0f / 240.0f, esp = w * 13.0f / 240.0f, cy = y + w * 128.0f / 240.0f, p = anim_clamp(fps / 60.0f, 0.0f, 1.0f), d = anim_clamp(de / 60.0f, 0.0f, 1.0f);
  TxtEstilo n = E(w / U * 0.29f, 1), u = E(cel() ? 16.0f : 19.0f, 1), k = E(cel() ? 14.0f : 17.0f, 1);
  char t[16];
  arco(cx, cy, raio, esp, 0.0f, 1.0f, BR, 0.13f);
  if (de > 0 && p > d + 0.07f) { arco(cx, cy, raio, esp, 0.0f, d, BR, 0.42f); arco(cx, cy, raio, esp, d + 0.045f, p, ac, 1.0f); }
  else if (fps > 0) arco(cx, cy, raio, esp, 0.0f, p, lento ? AM : ac, 1.0f);
  if (fps > 0) snprintf(t, sizeof t, "%d", fps); else snprintf(t, sizeof t, "–");
  TC(u, "fps", cx, cy - altE(u) * 0.62f, w, C2);
  TC(n, t, cx, cy - altE(u) * 0.62f - altE(n) * 0.94f, w, C1);
  TC(k, "0", cx - raio, cy + esp * 0.9f, 80.0f, C3);
  TC(k, "60", cx + raio, cy + esp * 0.9f, 80.0f, C3);
  return cy + esp * 0.9f + altE(k) - y;
}
static void selo(float cx, float y, const char *s, const float c[3]) {
  TxtEstilo e = E(cel() ? 16.0f : 18.0f, 1);
  float w = larg(e, s) + 45.0f * U, h = 34.0f * U;
  GfxRect r = { cx - w * 0.5f, y, w, h };
  sub(r, 17);
  gfx_cor((GfxRect){ r.x + 14.0f * U, y + h * 0.5f - 4.5f * U, 9.0f * U, 9.0f * U }, 0.5f, c[0], c[1], c[2], 1.0f);
  T(e, s, r.x + 31.0f * U, y + (h - altE(e)) * 0.5f, w, C1);
}
static void giro(float x, float y, float t) {
  gfx_arco((GfxRect){ x, y, t, t }, fmaxf(2.0f, t * 0.12f), 0.0f, 1.0f, 1, 1, 1, 0.16f);
  gfx_arco((GfxRect){ x, y, t, t }, fmaxf(2.0f, t * 0.12f), anim_politica_reduzida ? 0.1f : fmodf((float)agoraQ / 1200.0f, 1.0f), 0.30f, cAcT.r / 255.0f, cAcT.g / 255.0f, cAcT.b / 255.0f, 1.0f);
}

// --- texts --------------------------------------------------------------------------
static const char *const NOME[BI_N] = { "Efeitos visuais", "Vidro fosco", "Resolução da interface", "Qualidade da imagem", "Animações" };
static const char *const SOBRE[BI_N] = { "Vidro, brilho e sombras", "O desfoque atrás dos painéis", "Só os menus, nunca o vídeo", "Cartazes e fundos", "Como as telas se movem" };
static void deParaTxt(char *d, size_t n, int i, int a, int b) {
  char x[80];
  snprintf(x, sizeof x, "%s", i18n(ajustes_boost_texto(i, a)));
  snprintf(d, n, "%s → %s", x, i18n(ajustes_boost_texto(i, b)));
}

// --- the page -----------------------------------------------------------------------
static void fundo(void) {
  GfxRect t = { 0, 0, LW, LH };
  float g = fmaxf(LW, LH);
  if (fase == F_RODANDO) { gfx_cor(t, 0, 0.027f, 0.031f, 0.043f, 0.86f); return; }   // Home scrolls behind it
  gfx_cor(t, 0, 0.027f, 0.031f, 0.043f, 1.0f);
  gfx_luz_canto(t, 0, LW * 0.12f, LH * 0.10f, g * 0.55f, ac[0], ac[1], ac[2], 0.24f);
  gfx_luz_canto(t, 0, LW * 0.96f, LH * 0.98f, g * 0.55f, ac[0] * 0.55f + 0.31f, ac[1] * 0.55f + 0.14f, ac[2] * 0.55f + 0.33f, 0.20f);
}
static float x0(void) { return cel() ? fmaxf(16.0f * U, (LW - 560.0f * U) * 0.5f) : 52.0f * U; }
static float cabecalho(const char *cima) {
  float x = x0();
  if (cel()) {
    float y = 20.0f * U, b = 44.0f * U;
    TxtEstilo e = E(14, 1);
    GfxRect r = { x, y, b, b };
    gfx_cor(r, 0.5f, 1, 1, 1, 0.09f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f);
    IC("aj_chevron-left", x + 11.0f * U, y + 11.0f * U, 22.0f * U, C1);
    item(I_VOLTAR, r);
    marca(x + 54.0f * U, y + 3.0f * U, 38.0f * U, 0);
    T(e, cima, x + 113.0f * U, y, LW - x * 2.0f - 113.0f * U, C3);
    nome(x + 113.0f * U, y + altE(e) + 2.0f * U, 18.0f);
    return y + b + 14.0f * U;
  }
  { TxtEstilo e = E(16, 1), h = E(19, 1);
    char hm[16];
    time_t t = time(NULL);
    struct tm *l = localtime(&t);
    marca(x, 42.0f * U, 56.0f * U, 0);
    T(e, cima, x + 93.0f * U, 45.0f * U, 700.0f * U, C3);
    nome(x + 93.0f * U, 45.0f * U + altE(e) + 5.0f * U, 27.0f);
    if (l && ajustes_relogio_ligado()) {
      if (ajustes_relogio_12h()) snprintf(hm, sizeof hm, "%d:%02d %s", l->tm_hour % 12 ? l->tm_hour % 12 : 12, l->tm_min, l->tm_hour < 12 ? "AM" : "PM");
      else snprintf(hm, sizeof hm, "%02d:%02d", l->tm_hour, l->tm_min);
      { float w = larg(h, hm) + 36.0f * U; GfxRect r = { LW - 52.0f * U - w, 22.0f * U, w, 42.0f * U };
        gfx_cor(r, 0.5f, 0.04f, 0.043f, 0.06f, 0.7f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.14f);
        T(h, hm, r.x + 18.0f * U, r.y + (r.h - altE(h)) * 0.5f, w, C1); } }
    return 142.0f * U; }
}
static const char *const NUNCA_MUDA = "O Boost nunca muda a qualidade do vídeo, as fontes, os addons nem a sua conta.";

static float porque(float x, float y, float w) {
  static const char *const IC3[3] = { "aj_sliders-horizontal", "aj_circle-check", "aj_rotate-ccw" };
  static const char *const A[3] = { "Tenta ajustes mais leves", "Fica só com o que ajuda", "Dá para desfazer sempre" };
  static const char *const B[3] = { "Um de cada vez, medindo cada um", "O que não ajuda volta ao que era", "Um botão traz os seus ajustes de volta" };
  float q = (cel() ? 38.0f : 48.0f) * U, g = (cel() ? 14.0f : 18.0f) * U;
  TxtEstilo e1 = E(cel() ? 17.0f : 20.0f, 1), e2 = E(cel() ? 15.0f : 17.0f, 0);
  for (int i = 0; i < 3; i++) {
    float h2 = altP(e2, i18n(B[i]), w - q - g, 2), h = fmaxf(q, altE(e1) + h2);
    gfx_cor((GfxRect){ x, y + (h - q) * 0.5f, q, q }, 0.30f, ac[0], ac[1], ac[2], 0.20f);
    IC(IC3[i], x + q * 0.24f, y + (h - q) * 0.5f + q * 0.24f, q * 0.52f, cAcT);
    T(e1, i18n(A[i]), x + q + g, y + (h - altE(e1) - h2) * 0.5f, w - q - g, C1);
    P(e2, i18n(B[i]), x + q + g, y + (h - altE(e1) - h2) * 0.5f + altE(e1), w - q - g, C3, 2);
    y += h + (cel() ? 13.0f : 18.0f) * U;
  }
  return y;
}
static void estadoAgora(float cx, float y) {
  static const float AM[3] = { 1.0f, 0.76f, 0.48f };
  int fps = homeFps(), bom = fps >= (int)alvoFps() - 5;
  selo(cx, y, fps <= 0 ? i18n("Ainda não medido") : bom ? i18n("Já está fluido") : fps < BOOST_LENTO ? aparelho(i18n("Lento nesta TV"), i18n("Lento neste aparelho")) : i18n("Pode ficar mais fluido"), bom ? ac : AM);
}
static void telaInicio(float y0) {
  int fps = homeFps(), lento = fps < (int)alvoFps() - 5;
  const char *grande = aparelho(i18n("Tão fluido quanto esta TV consegue"), i18n("Tão fluido quanto este aparelho consegue"));
  const char *nota = semHome ? i18n("A Home ainda não carregou. Abra a Home, espere as fileiras e tente de novo.") : NULL;
  if (cel()) {
    float x = x0(), w = LW - 2.0f * x, y = y0 - rol, h, pe = LH - peDois();
    TxtEstilo e = E(15, 0), t = E(25, 1);
    gfx_recorte(0, y0 - 6.0f, LW, pe - y0 + 6.0f); cy0 = y0; cy1 = pe;
    h = 20.0f * U + 125.0f * U + 14.0f * U + 34.0f * U + 10.0f * U + altP(e, i18n("Quadros por segundo. 60 é perfeitamente fluido."), w - 40.0f * U, 2) + 20.0f * U;
    painel((GfxRect){ x, y, w, h }, 28);
    medidor(LW * 0.5f, y + 14.0f * U, 210.0f * U, fps, 0, lento);
    estadoAgora(LW * 0.5f, y + 158.0f * U);
    P(e, i18n("Quadros por segundo. 60 é perfeitamente fluido."), x + 20.0f * U, y + 202.0f * U, w - 40.0f * U, C3, 2);
    y += h + 22.0f * U;
    y += P(t, grande, x + 4.0f * U, y, w - 8.0f * U, C1, 3) + 14.0f * U;
    if (nota) y += P(E(15, 0), nota, x + 4.0f * U, y, w - 8.0f * U, CAV, 3) + 12.0f * U;
    y = porque(x + 4.0f * U, y, w - 8.0f * U);
    rolMax = fmaxf(0.0f, y + rol - pe);
    gfx_sem_recorte(); cy0 = 0; cy1 = LH;
    dois(x, pe, w, I_COMECAR, i18n("Começar, leva um minuto"), I_PODE, i18n("O que pode mudar"), NULL);
    return;
  }
  { GfxRect r = { 52.0f * U, y0, 500.0f * U, 512.0f * U };
    float cx = r.x + r.w * 0.5f, x = 592.0f * U, w = 636.0f * U, y = y0 + 12.0f * U, bw;
    TxtEstilo t1 = cabe(22, 16, 1, i18n("Como a Home rola agora"), r.w - 60.0f * U), e = E(17, 0);
    painel(r, 32);
    TC(t1, i18n("Como a Home rola agora"), cx, y0 + 46.0f * U, r.w - 40.0f * U, C1);
    medidor(cx, y0 + 100.0f * U, 372.0f * U, fps, 0, lento);
    estadoAgora(cx, y0 + 356.0f * U);
    { const char *s = i18n("fps = quadros por segundo. 60 é perfeitamente fluido.");
      TxtEstilo q = cabe(17, 13, 0, s, r.w - 40.0f * U);
      if (larg(q, s) <= r.w - 40.0f * U) TC(q, s, cx, y0 + 410.0f * U, r.w - 40.0f * U, C3); else P(q, s, r.x + 24.0f * U, y0 + 406.0f * U, r.w - 48.0f * U, C3, 2); }
    y += P(E(38, 1), grande, x, y, w, C1, 2) + 12.0f * U;
    y += P(E(19, 0), i18n("Um clique acha os melhores ajustes para o seu aparelho. Leva um minuto."), x, y, w, C2, 2) + 24.0f * U;
    y = porque(x, y, w) + 10.0f * U;
    if (nota) y += P(e, nota, x, y - 6.0f * U, w, CAV, 2) + 4.0f * U;
    bw = botao(I_COMECAR, x, y, 0, 60, i18n("Começar o Boost"), NULL, 1);
    botao(I_PODE, x + bw + 16.0f * U, y, 0, 60, i18n("O que pode mudar"), NULL, 0);
    P(e, i18n(NUNCA_MUDA), x, fmaxf(y + 78.0f * U, 632.0f * U), w, C3, 2); }
}
static void linhaChave(int id, float x, float y, float w, float h, const char *a, const char *b, int on) {
  GfxRect r = { x, y, w, h };
  float pad = (cel() ? 16.0f : 22.0f) * U, lim = w - pad * 2.0f - 72.0f * U;
  TxtEstilo e1 = cabe(cel() ? 17.0f : 20.0f, 14, 1, a, lim), e2 = cabe(cel() ? 15.0f : 17.0f, 13, 0, b, lim);
  sub(r, 18);
  T(e1, a, x + pad, y + (h - altE(e1) - altE(e2)) * 0.5f, lim, C1);
  T(e2, b, x + pad, y + (h - altE(e1) - altE(e2)) * 0.5f + altE(e1), lim, C3);
  chave(x + w - pad, y + h * 0.5f, on);
  if (emFoco(id)) anel(r, 18);
  item(id, r);
}
static void telaPode(float y0) {
  const char *toca = i18n("Vídeo, fontes, addons, legendas, perfis e a sua conta.");
  if (cel()) {
    float x = x0(), w = LW - 2.0f * x, pe = LH - (34.0f + 54.0f) * U, y = y0 - rol;
    gfx_recorte(0, y0 - 6.0f, LW, pe - y0 - 4.0f * U); cy0 = y0; cy1 = pe - 10.0f * U;
    y += P(E(16, 0), i18n("Desligue o que o Boost não deve tocar."), x + 4.0f * U, y, w - 8.0f * U, C2, 3) + 14.0f * U;
    for (int i = 0; i < BI_N; i++) { linhaChave(I_ITEM + i, x, y, w, 70.0f * U, i18n(NOME[i]), i18n(SOBRE[i]), !!(est.permitido & (1u << i))); y += 80.0f * U; }
    y += 10.0f * U;
    T(E(18, 1), i18n("Nunca muda"), x + 4.0f * U, y, w, C1); y += altE(E(18, 1)) + 4.0f * U;
    y += P(E(15, 0), toca, x + 4.0f * U, y, w - 8.0f * U, C3, 3) + 20.0f * U;
    rolMax = fmaxf(0.0f, y + rol - pe);
    gfx_sem_recorte(); cy0 = 0; cy1 = LH;
    botao(I_COMECAR, x, pe, w, 54, i18n("Começar o Boost"), NULL, 1);
    return;
  }
  { float x = 740.0f * U, w = 488.0f * U, y = y0 + 12.0f * U;
    for (int i = 0; i < BI_N; i++) linhaChave(I_ITEM + i, 52.0f * U, y0 + (float)i * 96.0f * U, 640.0f * U, 82.0f * U, i18n(NOME[i]), i18n(SOBRE[i]), !!(est.permitido & (1u << i)));
    y += P(E(31, 1), i18n("Você escolhe o que o Boost pode tentar"), x, y, w, C1, 3) + 12.0f * U;
    y += P(E(19, 0), i18n("Desligue o que o Boost não deve tocar."), x, y, w, C2, 3) + 28.0f * U;
    T(E(22, 1), i18n("Nunca muda"), x, y, w, C1); y += altE(E(22, 1)) + 8.0f * U;
    y += P(E(18, 0), toca, x, y, w, C2, 4) + 32.0f * U;
    botao(I_COMECAR, x, y, 0, 60, i18n("Começar o Boost"), NULL, 1); }
}
static void linhaTeste(int i, float x, float y, float w, float h) {
  int s = i < 0 ? -1 : motor.est[i];
  float t = 28.0f * U, pad = (cel() ? 10.0f : 16.0f) * U, xr = x + w - pad, wd;
  char d[90] = "", n[160];
  TxtEstilo e2 = E(cel() ? 14.0f : 17.0f, s == BR_GANHOU || i < 0), e1;
  Cor c = s == BR_GANHOU ? cAcT : i < 0 ? C1 : C3;
  if (s == BR_TESTANDO) sub((GfxRect){ x, y, w, h }, 16);
  y += (h - t) * 0.5f;
  if (i < 0) IC("aj_gauge", x + pad + 2.0f * U, y + 2.0f * U, 24.0f * U, C2);
  else if (s == BR_GANHOU) { gfx_cor((GfxRect){ x + pad, y, t, t }, 0.5f, ac[0], ac[1], ac[2], 1.0f); IC("aj_check", x + pad + 5.5f * U, y + 5.5f * U, 17.0f * U, cTinta); }
  else if (s == BR_TESTANDO) giro(x + pad + 2.0f * U, y + 2.0f * U, 24.0f * U);
  else if (s == BR_VOLTOU) { gfx_cor((GfxRect){ x + pad, y, t, t }, 0.5f, 1, 1, 1, 0.09f); IC("aj_rotate-ccw", x + pad + 6.5f * U, y + 6.5f * U, 15.0f * U, C2); }
  else gfx_anel((GfxRect){ x + pad, y, t, t }, 0.5f, 2.0f * U, 1, 1, 1, 0.28f);
  if (i < 0) { if (motor.fps0 > 0) snprintf(d, sizeof d, "%d fps", (int)(motor.fps0 + 0.5)); else snprintf(d, sizeof d, "%s", i18n("Medindo")); }
  else if (s == BR_GANHOU) snprintf(d, sizeof d, "+%d fps", (int)(motor.ganho[i] + 0.5));
  else snprintf(d, sizeof d, "%s", i18n(s == BR_TESTANDO ? (motor.prova ? "Conferindo" : "Testando") : s == BR_VOLTOU ? "Sem ganho, voltou" : s == BR_JA_LEVE ? "Já está leve" : s == BR_DISPENSOU ? "Não precisou" : "Na fila"));
  if (i >= 0 && s == BR_TESTANDO && !motor.prova && !cel()) snprintf(n, sizeof n, "%s: %s", i18n(NOME[i]), i18n(ajustes_boost_texto(i, motor.cand[i][motor.c])));
  else snprintf(n, sizeof n, "%s", i < 0 ? i18n("Os seus ajustes agora") : i18n(NOME[i]));
  wd = fminf(larg(e2, d), w * 0.42f);
  T(e2, d, xr - wd, y + (t - altE(e2)) * 0.5f, wd + 2.0f, c);
  wd = w - pad * 2.0f - t - 14.0f * U - wd - 12.0f * U;
  e1 = cabe(cel() ? 16.0f : 19.0f, 13, 1, n, wd);
  T(e1, n, x + pad + t + 14.0f * U, y + (t - altE(e1)) * 0.5f, wd, s == BR_ESPERA ? C3 : C1);
}
static void telaRodando(float y0) {
  Uint32 t = agoraQ - parteEm;
  float cada = (float)(T_MEDE + 1000u), resta, feito, p;
  char s1[80], s2[80];
  int f0 = (int)(motor.fps0 + 0.5), seg;
  resta = (float)boostr_faltam(&motor) * cada - (parte == P_MEDE ? 1000.0f + (float)t : 0.0f);
  if (parte == P_AQUECE) resta += (float)T_AQUECE * (voltas ? 1.0f : 2.0f) - (float)t;
  if (resta < 1000.0f) resta = 1000.0f;
  feito = (float)(agoraQ - corridaEm);
  { static float mostra; static Uint32 dono;          // it never runs backwards when a test turns out to be needed
    if (dono != corridaEm) { dono = corridaEm; mostra = 0.0f; }
    p = feito / (feito + resta);
    if (p > mostra) mostra = p;
    p = mostra; }
  seg = ((int)(resta / 1000.0f) + 4) / 5 * 5;
  snprintf(s2, sizeof s2, i18n("Faltam uns %d s"), seg);
  if (f0 > 0) snprintf(s1, sizeof s1, i18n("Começou em %d fps"), f0); else snprintf(s1, sizeof s1, "%s", i18n("Medindo"));
#define BARRA(X, Y, W) do { GfxRect b_ = { X, Y, W, 8.0f * U }; gfx_cor(b_, 0.5f, 1, 1, 1, 0.16f); b_.w = fmaxf(b_.h, b_.w * p); gfx_cor(b_, 0.5f, ac[0], ac[1], ac[2], 1.0f); } while (0)
  if (cel()) {
    float x = x0(), w = LW - 2.0f * x, y = y0 - rol, pe = LH - (34.0f + 52.0f) * U;
    TxtEstilo e = E(15, 0);
    gfx_recorte(0, y0 - 6.0f, LW, pe - y0 - 4.0f * U); cy0 = y0; cy1 = pe;
    painel((GfxRect){ x, y, w, 226.0f * U }, 28);
    medidor(LW * 0.5f, y + 14.0f * U, 210.0f * U, vivoFps, f0, 0);
    BARRA(x + 20.0f * U, y + 170.0f * U, w - 40.0f * U);
    T(e, s1, x + 20.0f * U, y + 188.0f * U, w * 0.55f, C3);
    { float wd = fminf(larg(e, s2), w * 0.40f); T(e, s2, x + w - 20.0f * U - wd, y + 188.0f * U, wd + 2.0f, C3); }
    y += 246.0f * U;
    T(E(20, 1), i18n("Procurando o que ajuda"), x + 4.0f * U, y, w, C1); y += altE(E(20, 1)) + 8.0f * U;
    for (int i = -1; i < BI_N; i++) { linhaTeste(i, x, y, w, 48.0f * U); y += 50.0f * U; }
    rolMax = fmaxf(0.0f, y + rol - pe + 10.0f * U);
    gfx_sem_recorte(); cy0 = 0; cy1 = LH;
    botao(I_PARAR, x, pe, w, 52, i18n("Parar e deixar como estava"), NULL, 0);
    return;
  }
  { GfxRect r = { 52.0f * U, y0, 500.0f * U, 512.0f * U };
    float cx = r.x + r.w * 0.5f, x = 592.0f * U, w = 636.0f * U, y = y0 + 12.0f * U;
    TxtEstilo e = E(18, 0), q = E(17, 0), t1 = E(34, 1);
    painel(r, 32);
    marca(cx - 49.0f * U, y0 + 34.0f * U, 74.0f * U, 1);
    medidor(cx, y0 + 122.0f * U, 340.0f * U, vivoFps, f0, 0);
    TC(e, s1, cx, y0 + 366.0f * U, r.w - 40.0f * U, C2);
    BARRA(r.x + 30.0f * U, y0 + 436.0f * U, r.w - 60.0f * U);
    T(q, i18n("Medindo"), r.x + 30.0f * U, y0 + 456.0f * U, 200.0f * U, C3);
    { float wd = fminf(larg(q, s2), 240.0f * U); T(q, s2, r.x + r.w - 30.0f * U - wd, y0 + 456.0f * U, wd + 2.0f, C3); }
    T(t1, i18n("Procurando o que ajuda"), x, y, w, C1); y += altE(t1) + 14.0f * U;
    for (int i = -1; i < BI_N; i++) { linhaTeste(i, x, y, w, 54.0f * U); y += 60.0f * U; }
    botao(I_PARAR, x, y + 16.0f * U, 0, 56, i18n("Parar e deixar como estava"), NULL, 0); }
}
static float linhaGanho(int i, float x, float y, float w, float h, int a, int b, int g) {
  char d[200], q[32];
  float pad = (cel() ? 16.0f : 22.0f) * U, wd, lim;
  TxtEstilo e1 = E(cel() ? 17.0f : 20.0f, 1), e2 = E(cel() ? 15.0f : 17.0f, 0);
  GfxRect r = { x, y, w, h };
  deParaTxt(d, sizeof d, i, a, b);
  snprintf(q, sizeof q, "+%d fps", g);
  wd = larg(e1, q); lim = w - pad * 2.0f - wd - 12.0f * U;
  sub(r, 16);
  T(cabe(cel() ? 17.0f : 20.0f, 14, 1, i18n(NOME[i]), lim), i18n(NOME[i]), x + pad, y + (h - altE(e1) - altE(e2)) * 0.5f, lim, C1);
  T(cabe(cel() ? 15.0f : 17.0f, 13, 0, d, lim), d, x + pad, y + (h - altE(e1) - altE(e2)) * 0.5f + altE(e1), lim, C3);
  T(e1, q, x + w - pad - wd, y + (h - altE(e1)) * 0.5f, wd + 2.0f, cAcT);
  return y + h;
}
static float antesDepois(float x, float y, int a, int b, float px) {
  char s[16];
  TxtEstilo g = E(px, 1), p = E(px * 0.58f, 1), r1 = E(16, 1), u = E(cel() ? 18.0f : 26.0f, 1);
  float base = y + altE(r1) + altE(g), w, xx = x;
  snprintf(s, sizeof s, "%d", a);
  w = fmaxf(larg(p, s), larg(r1, i18n("Antes")));
  T(r1, i18n("Antes"), xx, base - altE(p) - altE(r1), 260.0f * U, C3);
  T(p, s, xx, base - altE(p) * 1.02f, 400.0f, C2);
  xx += w + (cel() ? 10.0f : 18.0f) * U;
  { float q = px * 0.36f * U; IC("aj_chevron-right", xx, base - altE(p) * 0.52f - q * 0.5f, q, C3); xx += q + (cel() ? 10.0f : 18.0f) * U; }
  snprintf(s, sizeof s, "%d", b);
  T(r1, i18n("Agora"), xx + 3.0f * U, y, 260.0f * U, cAcT);
  xx += T(g, s, xx, y + altE(r1), 600.0f, C1) + 12.0f * U;
  T(u, "fps", xx, base - altE(u) * 1.35f, 120.0f * U, C2);
  return base - y;
}
static void telaPronto(float y0) {
  char tit[120], volta[400] = "";
  int i, n = 0, a = (int)(motor.fps0 + 0.5), b = (int)(motor.fps1 + 0.5), d = motor.fps0 > 0 ? (int)(motor.fps1 * 10.0 / motor.fps0 + 0.5) : 0;
  if (d >= 15) snprintf(tit, sizeof tit, i18n("%d,%d vezes mais fluido"), d / 10, d % 10);
  else snprintf(tit, sizeof tit, "%s", i18n("Agora está mais fluido"));
  for (i = 0; i < BI_N; i++) if (motor.est[i] == BR_VOLTOU) { size_t k = strlen(volta); snprintf(volta + k, sizeof volta - k, "%s%s", n++ ? ", " : "", i18n(NOME[i])); }
  if (cel()) {
    float x = x0(), w = LW - 2.0f * x, y = y0 - rol, pe = LH - peDois(), h;
    TxtEstilo t = cabe(25, 18, 1, tit, w - 40.0f * U);
    gfx_recorte(0, y0 - 6.0f, LW, pe - y0 - 4.0f * U); cy0 = y0; cy1 = pe;
    h = 20.0f * U + altE(t) + 16.0f * U + altE(E(16, 1)) + altE(E(88, 1)) + 14.0f * U;
    painel((GfxRect){ x, y, w, h }, 28);
    T(t, tit, x + 20.0f * U, y + 20.0f * U, w - 40.0f * U, C1);
    antesDepois(x + 20.0f * U, y + 36.0f * U + altE(t), a, b, 88.0f);
    y += h + 20.0f * U;
    T(E(18, 1), i18n("O que mudou"), x + 4.0f * U, y, w, C1); y += altE(E(18, 1)) + 10.0f * U;
    for (i = 0; i < BI_N; i++) if (motor.est[i] == BR_GANHOU) y = linhaGanho(i, x, y, w, 62.0f * U, motor.antes[i], motor.atual[i], (int)(motor.ganho[i] + 0.5)) + 9.0f * U;
    if (n) { y += 6.0f * U; T(E(16, 1), i18n("Testado, mas voltou ao que era"), x + 4.0f * U, y, w - 8.0f * U, C2); y += altE(E(16, 1)) + 2.0f * U; y += P(E(15, 0), volta, x + 4.0f * U, y, w - 8.0f * U, C3, 3) + 10.0f * U; }
    rolMax = fmaxf(0.0f, y + rol - pe);
    gfx_sem_recorte(); cy0 = 0; cy1 = LH;
    dois(x, pe, w, I_FICA, i18n("Ficar assim"), I_DESFAZ, i18n("Desfazer tudo"), "aj_rotate-ccw");
    return;
  }
  { GfxRect r = { 52.0f * U, y0, 560.0f * U, 512.0f * U };
    float x = r.x + 40.0f * U, w = r.w - 80.0f * U, y = y0 + 38.0f * U, bw;
    TxtEstilo t = cabe(36, 24, 1, tit, w), s = E(22, 1);
    painel(r, 32);
    T(t, tit, x, y, w, C1); y += altE(t) + 10.0f * U;
    y += P(E(19, 0), aparelho(i18n("O melhor que o Boost achou para esta TV, sem tirar nenhuma função."), i18n("O melhor que o Boost achou para este aparelho, sem tirar nenhuma função.")), x, y, w, C2, 3) + 28.0f * U;
    antesDepois(x, y, a, b, 100.0f);
    bw = botao(I_FICA, x, y0 + r.h - 94.0f * U, 0, 60, i18n("Ficar assim"), NULL, 1);
    botao(I_DESFAZ, x + bw + 14.0f * U, y0 + r.h - 94.0f * U, fminf(w - bw - 14.0f * U, 250.0f * U), 60, i18n("Desfazer tudo"), "aj_rotate-ccw", 0);
    x = 652.0f * U; w = 576.0f * U; y = y0 + 12.0f * U;
    T(s, i18n("O que mudou"), x, y, w, C1); y += altE(s) + 14.0f * U;
    for (i = 0; i < BI_N; i++) if (motor.est[i] == BR_GANHOU) y = linhaGanho(i, x, y, w, (n ? 72.0f : 78.0f) * U, motor.antes[i], motor.atual[i], (int)(motor.ganho[i] + 0.5)) + 12.0f * U;
    if (n) { y += 12.0f * U; T(s, i18n("Testado, mas voltou ao que era"), x, y, w, C1); y += altE(s) + 8.0f * U; P(E(18, 0), volta, x, y, w, C2, 3); } }
}
static void telaNada(float y0) {
  int liso = motor.fim == BF_LISO, c = cel();
  const char *t = liso ? aparelho(i18n("Esta TV já está fluida"), i18n("Este aparelho já está fluido")) : i18n("Nenhum ajuste ajudou desta vez");
  const char *s = liso ? i18n("Nada foi mudado. Os seus ajustes continuam como estão.") : i18n("Nenhum ajuste mais leve deixou o app mais fluido, então tudo ficou como estava.");
  float w = c ? LW - 2.0f * x0() : 700.0f * U, x = (LW - w) * 0.5f, mw = (c ? 240.0f : 330.0f) * U, y = c ? fmaxf(y0, LH * 0.20f) : y0, tw = w - (c ? 40.0f : 120.0f) * U, h, ty;
  TxtEstilo e = cabe(c ? 25.0f : 34.0f, c ? 18.0f : 24.0f, 1, t, tw), q = E(c ? 16.0f : 19.0f, 0);
  h = c ? 20.0f * U + mw * 0.62f + 26.0f * U + altE(e) + 10.0f * U + altP(q, s, tw, 4) + 32.0f * U : 512.0f * U;
  if (c) { y -= rol; gfx_recorte(0, y0 - 6.0f, LW, LH - 92.0f * U - y0); cy0 = y0; }
  painel((GfxRect){ x, y, w, h }, c ? 28 : 32);
  medidor(LW * 0.5f, y + (c ? 18.0f : 32.0f) * U, mw, (int)(motor.fps0 + 0.5), 0, !liso);
  ty = y + (c ? 20.0f : 36.0f) * U + mw * 0.62f + 26.0f * U;
  TC(e, t, LW * 0.5f, ty, tw, C1); ty += altE(e) + 10.0f * U;
  PC(q, s, LW * 0.5f, ty, tw, C2);
  if (c) { rolMax = fmaxf(0.0f, y + rol + h + 12.0f * U - LH + 88.0f * U); gfx_sem_recorte(); cy0 = 0; cy1 = LH; }
  if (c) botao(I_FECHA, x, LH - 88.0f * U, w, 54, i18n("Fechar"), NULL, 1);
  else { float bw = larg(E(20, 1), i18n("Fechar")) + 112.0f * U; botao(I_FECHA, (LW - bw) * 0.5f, y + h - 94.0f * U, bw, 60, i18n("Fechar"), NULL, 1); }
}
static void linhaAcao(int id, float x, float y, float w, float h, const char *ic, const char *a, const char *b) {
  GfxRect r = { x, y, w, h };
  float pad = (cel() ? 16.0f : 24.0f) * U, tx = x + pad + 39.0f * U, lim = w - pad * 2.0f - 39.0f * U - 32.0f * U;
  TxtEstilo e1 = cabe(cel() ? 17.0f : 20.0f, 14, 1, a, lim), e2 = cabe(cel() ? 14.0f : 17.0f, 13, 0, b, lim);
  sub(r, 18);
  IC(ic, x + pad, y + h * 0.5f - 11.5f * U, 23.0f * U, C1);
  T(e1, a, tx, y + (h - altE(e1) - altE(e2)) * 0.5f, lim, C1);
  T(e2, b, tx, y + (h - altE(e1) - altE(e2)) * 0.5f + altE(e1), lim, C3);
  IC("aj_chevron-right", x + w - pad - 20.0f * U, y + h * 0.5f - 10.0f * U, 20.0f * U, C3);
  if (emFoco(id)) anel(r, 18);
  item(id, r);
}
static void telaLigado(float y0) {
  int i, c = cel(), n = 0;
  float x = x0(), w = c ? LW - 2.0f * x : 560.0f * U, y = c ? y0 - rol : y0 + 34.0f * U, xx = c ? x + 4.0f * U : x + 34.0f * U, ww = c ? w - 8.0f * U : w - 68.0f * U, h = (c ? 64.0f : 78.0f) * U;
  char d[200];
  TxtEstilo t = E(c ? 18.0f : 22.0f, 1), e = E(c ? 15.0f : 17.0f, 0), s = E(c ? 16.0f : 18.0f, 1);
  const char *so = aparelho(i18n("Só para esta TV. Os outros aparelhos ficam com os ajustes deles."), i18n("Só para este aparelho. Os outros ficam com os ajustes deles."));
  if (c) { gfx_recorte(0, y0 - 6.0f, LW, LH); cy0 = y0; } else painel((GfxRect){ x, y0, w, 512.0f * U }, 32);
  for (i = 0; i < BI_N; i++) n += est.mudou[i];
  if (!c && n > 3) h = 66.0f * U;
  { const char *lg = i18n("O Boost está ligado");
    float bw = larg(s, lg) + 45.0f * U;
    selo(xx + bw * 0.5f, y, lg, ac);
    snprintf(d, sizeof d, "%d → %d fps", est.fps0, est.fps1);
    T(e, d, xx + bw + 12.0f * U, y + (34.0f * U - altE(e)) * 0.5f, ww - bw - 12.0f * U, C3); }
  y += 34.0f * U + (c ? 16.0f : 18.0f) * U;
  T(t, i18n("Mudado pelo Boost"), xx, y, ww, C1); y += altE(t) + (c ? 10.0f : 12.0f) * U;
  for (i = 0; i < BI_N; i++) {
    if (!est.mudou[i]) continue;
    deParaTxt(d, sizeof d, i, est.antes[i], est.depois[i]);
    linhaChave(I_ITEM + i, c ? x : xx, y, c ? w : ww, h, i18n(NOME[i]), d, ativo(i));
    y += h + (c ? 9.0f : n > 3 ? 8.0f : 12.0f) * U;
  }
  if (c) y += P(e, i18n("Desligue um para ter só esse ajuste de volta."), xx, y + 3.0f * U, ww, C3, 2) + 18.0f * U;
  else {
    if (n < 5) P(e, i18n("Desligue um para ter só esse ajuste de volta."), xx, y0 + 512.0f * U - 30.0f * U - altP(e, i18n("Desligue um para ter só esse ajuste de volta."), ww, 2), ww, C3, 2);
    x = 652.0f * U; w = 576.0f * U; y = y0 + 12.0f * U;
  }
  h = (c ? 72.0f : 92.0f) * U;
  linhaAcao(I_DENOVO, x, y, w, h, "aj_gauge", i18n("Rodar o Boost de novo"), i18n("Por exemplo, depois de uma atualização")); y += h + (c ? 9.0f : 16.0f) * U;
  linhaAcao(I_DESFAZ, x, y, w, h, "aj_rotate-ccw", i18n("Desfazer o Boost"), i18n("Volta aos ajustes que você tinha")); y += h + (c ? 9.0f : 16.0f) * U;
  linhaChave(I_SUGERE, x, y, w, h, i18n("Sugerir quando estiver lento"), i18n("No máximo uma vez por semana"), est.sugerir); y += h + (c ? 14.0f : 28.0f) * U;
  y += P(c ? e : E(18, 0), so, x + 4.0f * U, y, w - 8.0f * U, c ? C3 : C2, 3) + 12.0f * U;
  if (!c) P(e, i18n(NUNCA_MUDA), x + 4.0f * U, y, w - 8.0f * U, C3, 3);
  else { rolMax = fmaxf(0.0f, y + rol - LH + 24.0f * U); gfx_sem_recorte(); cy0 = 0; }
}
static void cartaoOferta(void) {
  int c = cel();
  const char *t = aparelho(i18n("O app está lento nesta TV"), i18n("O app está lento neste aparelho")), *s = i18n("O Boost acha ajustes mais fluidos em um minuto. Dá para desfazer.");
  float w = c ? fminf(LW, 560.0f * U) : 474.0f * U, pad = (c ? 20.0f : 28.0f) * U, x = c ? (LW - w) * 0.5f : LW - 52.0f * U - w, tw = w - 2.0f * pad, h, y, a, b;
  TxtEstilo e = E(c ? 23.0f : 25.0f, 1), q = E(c ? 16.0f : 18.0f, 0);
  GfxRect r;
  h = pad + 46.0f * U + 16.0f * U + altP(e, t, tw, 2) + 8.0f * U + altP(q, s, tw, 4) + 20.0f * U + 56.0f * U + 18.0f * U + 52.0f * U + pad;
  y = c ? LH - h : 80.0f * U;
  r = (GfxRect){ x, y, w, c ? h + 60.0f : h };
  if (c) { gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.45f); ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0); }
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  gfx_vidro_ou_solido(r, ra(r, 30), GFX_VIDRO_DENS_MODAL, 1.0f, 0.09f, 0.10f, 0.13f, 0.98f);
  gfx_vidro_aro(r, ra(r, 30), 1.5f, 1, 1, 1, 0.20f);
  x += pad; y += pad;
  marca(x, y, 46.0f * U, 0);
  nome(x + 75.0f * U, y + 23.0f * U - 22.0f * 76.0f / 120.0f * U, c ? 20.0f : 22.0f);
  y += 62.0f * U;
  y += P(e, t, x, y, tw, C1, 2) + 8.0f * U;
  y += P(q, s, x, y, tw, C2, 4) + 20.0f * U;
  botao(I_COMECAR, x, y, tw, 56, i18n("Começar o Boost"), NULL, 1); y += 74.0f * U;
  a = (tw - 14.0f * U) * 0.42f; b = tw - 14.0f * U - a;
  botao(I_AGORANAO, x, y, a, 52, i18n("Agora não"), NULL, 0);
  botao(I_NUNCA, x + a + 14.0f * U, y, b, 52, i18n("Não perguntar mais"), NULL, 0);
}

static int rolar(const PonteiroRolagem *e) {
  if (!cel()) return 0;
  switch (e->fase) {
    case PONT_ROL_INICIO: return e->eixoY && rolMax > 0.0f;
    case PONT_ROL_MOVER: case PONT_ROL_INERCIA: {
      float antes = rol;
      rol = anim_clamp(rol - e->delta / laEsc(), 0.0f, rolMax);
      return !(e->fase == PONT_ROL_INERCIA && fabsf(rol - antes) < 0.01f); }
    default: return 0;
  }
}
void boost_desenhar(Uint32 agora) {
  float ant, y0;
  if (fase == F_FECHADO) return;
  (void)agora;
  U = cel() ? 3.0f / 1.75f : 1.5f;
  cores();
  ant = gfx_escala();
  gfx_escala_sair(laEsc());
  nIt = 0; itFase = fase; cy0 = 0; cy1 = LH; rolMax = 0;
  ponteiro_camada();
  if (fase == F_OFERTA) cartaoOferta();
  else {
    ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0);
    ponteiro_rolagem(rolar);
    fundo();
    if (fase == F_RODANDO) { char p[60]; snprintf(p, sizeof p, i18n("Passo %d de %d"), boostr_passo(&motor), BI_N); y0 = cabecalho(p); telaRodando(y0); }
    else if (fase == F_PRONTO || fase == F_NADA) { y0 = cabecalho(i18n("Pronto")); if (fase == F_PRONTO) telaPronto(y0); else telaNada(y0); }
    else if (fase == F_PODE) { y0 = cabecalho(i18n("O que pode mudar")); telaPode(y0); }
    else { y0 = cabecalho(aparelho(i18n("Ajustes › Esta TV"), i18n("Ajustes › Este aparelho"))); if (fase == F_INICIO) telaInicio(y0); else telaLigado(y0); }
  }
  if (rol > rolMax) rol = rolMax;
  gfx_escala_sair(ant);
}

// --- actions and keys ----------------------------------------------------------------
static void ativar(int id) {
  if (id >= I_ITEM && id < I_ITEM + BI_N) {
    int i = id - I_ITEM;
    if (fase == F_PODE) { est.permitido ^= 1u << i; salvar(); }
    else if (fase == F_LIGADO && est.mudou[i]) {
      if (ativo(i)) devolver(i);
      else { ajustes_boost_gravar(i, ajustes_boost_ler(i), est.depois[i]); if (i == BI_RESOLUCAO) por(i, est.depois[i]); }
      publicar();
    }
    return;
  }
  switch (id) {
    case I_VOLTAR: { SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_AC_BACK; boost_evento(&e); return; }
    case I_COMECAR:
      if (fase == F_OFERTA) irPara(F_INICIO, I_COMECAR);
      comecar();
      if (semHome) irPara(F_INICIO, I_COMECAR);
      return;
    case I_DENOVO: comecar(); return;
    case I_PODE: irPara(F_PODE, I_ITEM); return;
    case I_PARAR: abortar(); irPara(F_INICIO, I_COMECAR); return;
    case I_FICA: ficar(); return;
    case I_DESFAZ: desfazerTudo(); irPara(F_INICIO, I_COMECAR); return;
    case I_FECHA: case I_AGORANAO: fase = F_FECHADO; return;
    case I_SUGERE: est.sugerir = !est.sugerir; salvar(); return;
    case I_NUNCA: est.sugerir = 0; salvar(); fase = F_FECHADO; return;
    default: return;
  }
}
static void navegar(int dx, int dy) {
  int a = -1, m = -1;
  float mc = 0.0f;
  if (itFase != fase) return;                         // the new page has not been drawn yet
  for (int i = 0; i < nIt; i++) if (it[i].id == foco) a = i;
  if (a < 0) { if (nIt) foco = it[0].id; return; }
  for (int i = 0; i < nIt; i++) {
    GfxRect p = it[a].r, q = it[i].r;
    float cx = q.x + q.w * 0.5f - p.x - p.w * 0.5f, cy = q.y + q.h * 0.5f - p.y - p.h * 0.5f, d;
    int cruzaX = q.x < p.x + p.w && p.x < q.x + q.w, cruzaY = q.y < p.y + p.h && p.y < q.y + q.h;
    if (i == a || (!cel() && it[i].id == I_VOLTAR)) continue;
    if (dy) { if (cy * (float)dy < 6.0f || cruzaY) continue; d = fabsf(cy) + fabsf(cx) * (cruzaX ? 0.05f : 3.0f); }
    else { if (cx * (float)dx < 6.0f || cruzaX) continue; d = fabsf(cx) * 0.2f + fabsf(cy) + (cruzaY ? 0.0f : 400.0f); }
    if (m < 0 || d < mc) { m = i; mc = d; }
  }
  if (m >= 0) foco = it[m].id;
}
void boost_evento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  if (fase == F_FECHADO || e->type != SDL_KEYDOWN) return;
  if (nv_tecla_voltar(e)) {
    if (e->key.repeat) return;
    if (fase == F_PODE) irPara(F_INICIO, I_PODE);
    else if (fase == F_RODANDO) { abortar(); irPara(F_INICIO, I_COMECAR); }
    else fechar();
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (!e->key.repeat && itFase == fase) ativar(foco); return; }
  if (k == SDLK_UP) navegar(0, -1);
  else if (k == SDLK_DOWN) navegar(0, 1);
  else if (k == SDLK_LEFT) navegar(-1, 0);
  else if (k == SDLK_RIGHT) navegar(1, 0);
}
