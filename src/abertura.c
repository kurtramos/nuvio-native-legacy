#define NV_TELA_INTEIRA   // fala com a tela fisica, nao com a altura das paginas (layout.h)
// Abertura do app (#213). Ver abertura.h.
#include "abertura.h"
#include "gfx.h"
#include "anim.h"
#include "layout.h"
#include "ajustes.h"
#include "logoapp.h"
#include "tex_cache.h"
#include "legacyplus_atlas.h"
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// O fundo do splash.png (#0E0F12, lido do arquivo) e o lugar da marca nele:
// 780x247 a partir de (570,416), o centro em (960,540).
#define AB_FUNDO_R (14.0f / 255.0f)
#define AB_FUNDO_G (15.0f / 255.0f)
#define AB_FUNDO_B (18.0f / 255.0f)
#define AB_MARCA_W 780.0f
// A marca do logo Novo (play + nome empilhados, 1200x895) em 1920x1080.
#define AB_NOVO_W 720.0f
#define AB_CENTRO_Y 540.0f
// Nunca segura a home alem disto, com arte chegando ou nao.
#define ABERTURA_TETO_MS 1500u

// OS TRES ESTILOS (Ajustes > Aparencia > "Abertura do app", 2.0 N1). Cada um e so
// um conjunto de numeros para a MESMA conta de saida, usada pela abertura de
// verdade e pela previa dos Ajustes (abertura_previa):
//   Padrao       parada minima de 350 ms ("le como abriu, nao como piscada"),
//                saida de 560 ms, a marca cresce 1,018 -> 1,09 e esmaece;
//   So esmaece   a mesma parada e a mesma saida, sem crescer (e o caminho das
//                animacoes reduzidas);
//   Direto       sem parada minima e saida curta de 220 ms, sem crescer: assim
//                que a home tem as artes do primeiro quadro, ela aparece.
typedef struct { Uint32 minMs; float saidaMs; int zoom; } AbEstilo;
static AbEstilo abEstilo(int e, int reduzida) {
  AbEstilo r = { 350u, 560.0f, 1 };
  if (e == 2) { r.minMs = 0u; r.saidaMs = 220.0f; r.zoom = 0; }
  else if (e == 1 || reduzida) r.zoom = 0;
  return r;
}
// A saida em `p` (0..1): o veu sai com cubica de saida; a marca, mais depressa.
static void abSaida(float p, float *veu, float *alfaMarca) {
  float q = 1.0f - p, pm = p * 1.6f;
  if (pm > 1.0f) pm = 1.0f;
  *veu = q * q * q;
  *alfaMarca = (1.0f - pm) * (1.0f - pm);
}

static GLuint marca;
static float marcaAsp;
// ARTE CHEIA (splash 1.7.2): a mesma imagem do splash.png da LG e do fundo da
// janela no Android, em 1280x720 (decodifica em ~1/2 do tempo da 1920 e some em
// menos de 1,5 s, entao a ampliacao nao chega a ser vista). Com ela, a marca e
// o fundo liso ficam de fora: a arte ja tem os dois.
static int arteCheia;
static int fundoFica;

void abertura_fundo_fica(int sim) { fundoFica = sim; }
static int estado;          // 0 nao iniciou, 1 parada, 2 saindo, 3 acabou
static Uint32 inicio, saidaEm;
static float escala = 1.0f, escalaVel;
static int estiloAb;        // ajustes_abertura() lido no arranque
static float marcaW = AB_MARCA_W;   // largura da marca no 1080p

// --- NUVIO LEGACY+ (animacao de abertura, Aparencia > "Animação de abertura") ---
// O atlas art/marcas/legacyplus-abertura.png (tools/legacyplus_art.py) cortado em
// uma textura por peca (LP_PECAS de legacyplus_atlas.h). lpOk = carregou: a
// abertura e a do Legacy+; senao (Desligada ou sem o arquivo) a classica acima.
static GLuint lpTex[LP_N_PECAS];
static int lpOk;
static int lpCarregar(const char *dirArte);
static void lpLiberar(void);
static int lpDesenhar(Uint32 agora);

void abertura_iniciar(const char *dirArte) {
  char cam[600];
  SDL_Surface *s, *c;
  estado = 0;
  arteCheia = 0;
  estiloAb = ajustes_abertura();
  marcaW = AB_MARCA_W;
  s = NULL;
  logoapp_iniciar(dirArte);
  // Legacy+: com o atlas carregado a marca classica nem e lida (um PNG a menos
  // no arranque). Sem ele, cai na classica como sempre.
  lpLiberar();
  lpOk = 0;
  if (ajustes_abertura_animacao_ligada() && lpCarregar(dirArte)) return;
  if (logoapp_atual() == LOGO_NOVO) {
    // O logo Novo: sem arte cheia, o fundo liso e a marca (PNG com alfa) nitidos
    // em qualquer resolucao. Sem o arquivo, cai no Classico.
    s = IMG_Load(logoapp_caminho(LOGO_NOVO, LOGO_F_MARCA));
    if (s) marcaW = AB_NOVO_W;
  }
  if (!s) {
  snprintf(cam, sizeof cam, "%s/marcas/abertura.jpg", dirArte ? dirArte : ".");
  s = IMG_Load(cam);
  if (s) arteCheia = 1;
  else {
    snprintf(cam, sizeof cam, "%s/marcas/nuvio_wordmark.png", dirArte ? dirArte : ".");
    s = IMG_Load(cam);
  }
  }
  if (!s) { printf("[abertura] sem a marca (%s)\n", cam); return; }
  c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);   // RGBA em bytes
  SDL_FreeSurface(s);
  if (!c) return;
  glGenTextures(1, &marca);
  glBindTexture(GL_TEXTURE_2D, marca);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, c->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);   // o gfx guarda a ultima textura ligada
  marcaAsp = c->h > 0 ? (float)c->w / (float)c->h : 3.15f;
  SDL_FreeSurface(c);
}

void abertura_tecla(void) {
  if (estado == 1) { estado = 2; saidaEm = SDL_GetTicks(); }
}

int abertura_ativa(void) { return estado < 3; }

static void acabar(void) {
  estado = 3;
  if (marca) { gfx_tex_esquecer(marca); glDeleteTextures(1, &marca); marca = 0; }
  lpLiberar();
  printf("[abertura] fim em %u ms\n", (unsigned)(SDL_GetTicks() - inicio));
  fflush(stdout);
}

int abertura_desenhar(Uint32 agora, float dt, int pendentes) {
  float veu = 1.0f, alfaMarca = 1.0f;
  const AbEstilo es = abEstilo(estiloAb, anim_politica_reduzida);
  float alvo = es.zoom ? 1.018f : 1.0f;
  if (estado == 3) return 0;
  if (lpOk) { (void)dt; (void)pendentes; return lpDesenhar(agora); }
  if (estado == 0) { estado = 1; inicio = agora; escala = 1.0f; escalaVel = 0.0f; }
  if (estado == 1) {
    Uint32 passou = agora - inicio;
    // NUVIO_ABERTURA_MS segura a parada (captura de tela no Mac/TV).
    static long segura = -1;
    if (segura < 0) { const char *v = getenv("NUVIO_ABERTURA_MS"); segura = v ? atol(v) : 0; }
    if (segura > 0 && passou < (Uint32)segura) pendentes = 1, passou = 0;
    // Sai quando as artes do primeiro quadro chegaram (nada em voo) ou no teto.
    if ((passou >= es.minMs && pendentes <= 0) || passou >= ABERTURA_TETO_MS) {
      estado = 2; saidaEm = agora;
    }
  }
  if (estado == 2) {
    float p = (float)(agora - saidaEm) / es.saidaMs;
    if (p >= 1.0f) { acabar(); return 0; }
    // A marca cresce um pouco por mola (a mesma de segunda ordem do resto do
    // app) — abre para a home.
    abSaida(p, &veu, &alfaMarca);
    if (es.zoom) alvo = 1.09f;
  }
  // Sem zoom (So esmaece, Direto, animacoes reduzidas): so o esvanecimento.
  escala = !es.zoom ? 1.0f : anim_mola2(&escalaVel, escala, alvo, dt, 9.0f);
  if (marca && arteCheia) {
    // A arte inteira cresce a partir do centro e sai junto com o veu. Sobre o
    // login ela fica parada: o fundo de baixo continua as listras, e quem
    // some e o logo.
    float k = fundoFica ? 1.0f : escala;
    float w = NV_TELA_W * k, h = NV_TELA_H * k;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h },
             marca, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, veu);
    return 1;
  }
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f,
          AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, veu);
  if (marca && alfaMarca > 0.004f) {
    float w = marcaW * escala, h = w / marcaAsp;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ NV_TELA_W * 0.5f - w * 0.5f, AB_CENTRO_Y - h * 0.5f, w, h },
             marca, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, alfaMarca);
  }
  return 1;
}

// PREVIA DOS AJUSTES (Aparencia > "Abertura do app"): uma volta da abertura em
// laco dentro de `r`, com a MESMA conta de saida (abEstilo/abSaida) e o logo
// pedido. Quem chama desenha antes o que fica por baixo (a "home") e recorta;
// aqui so entram o veu e a marca. Linha do tempo: entra (200 ms), para (a do
// estilo, esticada a 900 ms para dar para ver), sai (a do estilo) e descansa
// 900 ms com a home a mostra.
void abertura_previa(GfxRect r, float raio, int estilo, int logo, Uint32 agora, float alfa) {
  const AbEstilo es = abEstilo(estilo, 0);
  const float entra = 200.0f, para = es.minMs ? 900.0f : 120.0f, descansa = 900.0f;
  const float ciclo = entra + para + es.saidaMs + descansa;
  float t = (float)(agora % (Uint32)ciclo), veu = 1.0f, am = 1.0f, k = 1.0f, a;
  GLuint tx;
  if (alfa <= 0.004f || r.w < 8.0f) return;
  if (t < entra) { am = veu = t / entra; }
  else if (t < entra + para) {
    float u = (t - entra) / (es.minMs ? es.minMs : 1.0f);
    if (u > 1.0f) u = 1.0f;
    u = 1.0f - (1.0f - u) * (1.0f - u);
    k = es.zoom ? 1.0f + 0.018f * u : 1.0f;
  } else if (t < entra + para + es.saidaMs) {
    float p = (t - entra - para) / es.saidaMs, e = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);
    abSaida(p, &veu, &am);
    k = es.zoom ? 1.018f + (1.09f - 1.018f) * e : 1.0f;
  } else { veu = 0.0f; am = 0.0f; }
  a = veu * alfa;
  if (logo == LOGO_CLASSICO) {
    // Arte cheia: o fundo e a marca ja estao na imagem.
    const char *c = logoapp_caminho(LOGO_CLASSICO, LOGO_F_MARCA);
    tx = a > 0.004f ? tex_obter_larg(c, r.w) : 0;
    if (tx) {
      float w = r.w * k, h = r.h * k;
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f, w, h },
               tx, GFX_TEXTO, 0, 0, 0, raio, 1, 1, 1, a);
    } else if (a > 0.004f) gfx_cor(r, raio, AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, a);
    return;
  }
  gfx_cor(r, raio, AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, a);
  if (am * alfa > 0.004f) {
    const char *c = logoapp_caminho(LOGO_NOVO, LOGO_F_MARCA);
    float asp = tex_aspecto(c), w, h;
    tx = tex_obter_larg(c, r.w * (AB_NOVO_W / NV_TELA_W));
    if (!tx) return;
    if (asp <= 0.0f) asp = 1.34f;
    w = r.w * (AB_NOVO_W / NV_TELA_W) * k; h = w / asp;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + r.h * 0.5f - h * 0.5f, w, h },
             tx, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, am * alfa);
  }
}

// =============================================================================
// NUVIO LEGACY+ — A ANIMACAO DE ABERTURA (mockup LaunchFinal / FinalC, aprovado)
//
//   Eco  (padrao do modo TV)     o triangulo salta (.75 -> 1.04 -> 1), o eco sai
//        de baixo dele para o lugar a esquerda, um anel pulsa, "NUVIO LEGACY+"
//        sobe (+14 px, espaco largo -> normal) e o "+" gira por ultimo; embaixo,
//        a linha de carregamento.
//   Zoom                         o logo inteiro (com o eco no lugar) se aproxima
//        (.6 e -8 graus -> 1.06 -> 1), depois o nome e a linha.
//   Pop  (padrao do modo Mobile) o mesmo salto do logo e a pilula branca
//        "LEGACY+" sobe; sem linha.
//
// TEMPO. `lpT` e o relogio da animacao. Ele anda no ritmo normal enquanto o app
// carrega; quando o carregamento termina (abertura_progresso: as 4 etapas) ele
// acelera para a animacao acabar ate LP_TETO_MS. Se a animacao acaba antes, o
// ultimo quadro fica com a linha andando ate o carregamento terminar (teto
// LP_ESPERA_MAX_MS). A SAIDA e a da "Abertura do app" (abEstilo): o veu e o logo
// esmaecem e, no Padrao, o logo cresce um pouco. Tecla = sai na hora.
//
// TAMANHOS pelo lado CURTO da tela virtual (NV_TELA_W/H; no modo Mobile o lado
// curto e 1080 em retrato e paisagem): do celular de 320x568 a TV 4K o desenho
// e o mesmo, so a escala muda, e o nome encolhe se nao couber na largura.
//
// MENOS MOVIMENTO (animacoes reduzidas, automatico na GPU fraca como a
// Mali-450): o quadro final aparece num esmaecer de 300 ms; Eco e Zoom mantem a
// linha de carregamento.
// =============================================================================
#define LP_FUNDO_R (9.0f / 255.0f)
#define LP_FUNDO_G (12.0f / 255.0f)
#define LP_FUNDO_B (22.0f / 255.0f)
#define LP_TETO_MS 1600.0f        // com o app pronto, a animacao acaba ate aqui
#define LP_ESPERA_MAX_MS 8000u    // nunca segura a tela alem disto
#define LP_REDUZIDA_MS 300.0f     // o esmaecer das animacoes reduzidas
#define LP_SAIDA_MAX_MS 450.0f    // a saida do Padrao/So esmaece (Direto: 220)

static int lpEstilo;              // AJ_ABERTURA_ANIM_ECO/ZOOM/POP
static float lpT, lpBarra;
static Uint32 lpUlt, lpEtapaEm;
static int lpFeitas, lpTotal = 4, lpEtapaMudou;

static int lpPeca(const char *nome) {
  int i;
  for (i = 0; i < LP_N_PECAS; i++) if (!strcmp(LP_PECAS[i].nome, nome)) return i;
  return -1;
}

static int lpCarregar(const char *dirArte) {
  char cam[600];
  SDL_Surface *s, *c;
  unsigned char *buf;
  int i, ok = 1;
  snprintf(cam, sizeof cam, "%s/marcas/legacyplus-abertura.png", dirArte ? dirArte : ".");
  s = IMG_Load(cam);
  if (!s) { printf("[abertura] legacy+: sem o atlas (%s), abertura classica\n", cam); return 0; }
  c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);   // RGBA em bytes
  SDL_FreeSurface(s);
  if (!c) return 0;
  buf = malloc((size_t)LP_MARCA_PX * (size_t)LP_MARCA_PX * 4u);
  if (!buf) { SDL_FreeSurface(c); return 0; }
  SDL_LockSurface(c);
  for (i = 0; i < LP_N_PECAS && ok; i++) {
    const LpPeca *p = &LP_PECAS[i];
    int y;
    if (p->x + p->w > c->w || p->y + p->h > c->h || (float)p->w * (float)p->h > LP_MARCA_PX * LP_MARCA_PX) { ok = 0; break; }
    for (y = 0; y < p->h; y++)
      memcpy(buf + (size_t)y * (size_t)p->w * 4u,
             (const unsigned char *)c->pixels + (size_t)(p->y + y) * (size_t)c->pitch + (size_t)p->x * 4u,
             (size_t)p->w * 4u);
    glGenTextures(1, &lpTex[i]);
    glBindTexture(GL_TEXTURE_2D, lpTex[i]);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, p->w, p->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, buf);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  }
  SDL_UnlockSurface(c);
  SDL_FreeSurface(c);
  free(buf);
  gfx_tex_esquecer(0);
  if (!ok) { printf("[abertura] legacy+: atlas fora do formato, abertura classica\n"); lpLiberar(); return 0; }
  lpOk = 1;
  lpFeitas = 0; lpTotal = 4; lpEtapaMudou = 0; lpBarra = 0.0f; lpT = 0.0f;
  return 1;
}

static void lpLiberar(void) {
  int i;
  for (i = 0; i < LP_N_PECAS; i++)
    if (lpTex[i]) { gfx_tex_esquecer(lpTex[i]); glDeleteTextures(1, &lpTex[i]); lpTex[i] = 0; }
}

void abertura_progresso(int feitas, int total) {
  if (total < 1) total = 1;
  if (feitas > total) feitas = total;
  // A hora da mudanca e marcada no proximo quadro, no relogio de quem desenha.
  if (feitas != lpFeitas || total != lpTotal) { lpFeitas = feitas; lpTotal = total; lpEtapaMudou = 1; }
}

// cubic-bezier(x1, y1, x2, y2) do CSS em x (0..1): t por bisseccao, devolve y.
static float lpBez(const float b[4], float x) {
  float lo = 0.0f, hi = 1.0f, t = x, u;
  int i;
  if (x <= 0.0f) return 0.0f;
  if (x >= 1.0f) return 1.0f;
  for (i = 0; i < 18; i++) {
    u = 1.0f - t;
    if (3.0f * u * u * t * b[0] + 3.0f * u * t * t * b[2] + t * t * t < x) lo = t; else hi = t;
    t = (lo + hi) * 0.5f;
  }
  u = 1.0f - t;
  return 3.0f * u * u * t * b[1] + 3.0f * u * t * t * b[3] + t * t * t;
}
static const float LP_OUT[4]   = { 0.0f, 0.0f, 0.58f, 1.0f };   // ease-out
static const float LP_CORE[4]  = { 0.2f, 0.9f, 0.2f, 1.0f };
static const float LP_SUAVE[4] = { 0.2f, 0.8f, 0.2f, 1.0f };
static const float LP_MOLA[4]  = { 0.3f, 1.6f, 0.4f, 1.0f };    // o "+" passa do ponto

typedef struct { float o, v; } LpKf;
// Valor de keyframes do CSS: a curva vale em cada trecho; antes/depois, as pontas
// (animation-fill-mode: both). `t` em ms, a animacao de `dur` comeca em `atraso`.
static float lpKf(const LpKf *k, int n, float t, float atraso, float dur, const float bz[4]) {
  float p = dur > 0.0f ? (t - atraso) / dur : 1.0f;
  int i;
  if (p <= k[0].o) return k[0].v;
  for (i = 0; i + 1 < n; i++)
    if (p <= k[i + 1].o) {
      float f = lpBez(bz, (p - k[i].o) / (k[i + 1].o - k[i].o));
      return k[i].v + (k[i + 1].v - k[i].v) * f;
    }
  return k[n - 1].v;
}
#define LP_KF(t, atraso, dur, bz, ...) \
  lpKf((const LpKf[]){ __VA_ARGS__ }, (int)(sizeof((LpKf[]){ __VA_ARGS__ }) / sizeof(LpKf)), t, atraso, dur, bz)

static float lpFim(int estilo) {
  return estilo == AJ_ABERTURA_ANIM_ZOOM ? 1650.0f : estilo == AJ_ABERTURA_ANIM_POP ? 1700.0f : 1950.0f;
}

static void lpImg(int i, GfxRect r, float a) {
  if (i < 0 || !lpTex[i] || a <= 0.004f || r.w <= 0.5f || r.h <= 0.5f) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, lpTex[i], GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}
// Glifo (branco no atlas) tingido pela cor pedida; caneta na linha de base.
static float lpGlifo(int i, float x, float base, float s, const float cor[3], float a) {
  const LpPeca *p;
  if (i < 0) return 0.0f;
  p = &LP_PECAS[i];
  if (lpTex[i] && a > 0.004f) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ x + p->ox * s, base + p->oy * s, (float)p->w * s, (float)p->h * s },
             lpTex[i], GFX_MARCA, 0, 0, 0, 0.0f, cor[0], cor[1], cor[2], a);
  }
  return p->adv * s;
}
// O "+" que gira: escala `k` e `graus` em volta do centro da caixa dele.
static void lpMais(float x, float base, float s, float k, float graus, const float cor[3], float a) {
  int i = lpPeca("B_MAIS");
  const LpPeca *p;
  float cx, cy, w, h;
  if (i < 0 || !lpTex[i] || a <= 0.004f || k <= 0.01f) return;
  p = &LP_PECAS[i];
  cx = x + (p->ox + (float)p->w * 0.5f) * s;
  cy = base + (p->oy + (float)p->h * 0.5f) * s;
  w = (float)p->w * s * k; h = (float)p->h * s * k;
  if (graus != 0.0f) gfx_girar(graus * 0.0174533f, cx, cy);
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ cx - w * 0.5f, cy - h * 0.5f, w, h }, lpTex[i], GFX_MARCA, 0, 0, 0, 0.0f,
           cor[0], cor[1], cor[2], a);
  if (graus != 0.0f) gfx_sem_girar();
}

static const char *const LP_NUVIO[]  = { "B_N", "B_U", "B_V", "B_I", "B_O" };
static const char *const LP_LEGACY[] = { "R_L", "R_E", "R_G", "R_A", "R_C", "R_Y" };
static const char *const LP_LEGACYB[] = { "B_L", "B_E", "B_G", "B_A", "B_C", "B_Y" };
static const float LP_BRANCO[3] = { 244.0f / 255.0f, 247.0f / 255.0f, 251.0f / 255.0f };
static const float LP_LILAS[3]  = { 140.0f / 255.0f, 155.0f / 255.0f, 1.0f };
static const float LP_ESCURO[3] = { 15.0f / 255.0f, 18.0f / 255.0f, 32.0f / 255.0f };
static const float LP_AZUL[3]   = { 79.0f / 255.0f, 123.0f / 255.0f, 1.0f };

// Largura de "NUVIO LEGACY+" numa fonte de F px com `esp` px depois de cada letra
// (letter-spacing do CSS); o "+" e 15% maior (46/40 no mockup).
static float lpPalavraLarg(float F, float esp) {
  float s = F / LP_GLIFO_PX, w = 0.0f;
  int i, m = lpPeca("B_MAIS");
  for (i = 0; i < 5; i++) { int g = lpPeca(LP_NUVIO[i]); if (g >= 0) w += LP_PECAS[g].adv * s + esp; }
  w += LP_ESPACO_ADV * s + esp;
  for (i = 0; i < 6; i++) { int g = lpPeca(LP_LEGACY[i]); if (g >= 0) w += LP_PECAS[g].adv * s + esp; }
  if (m >= 0) w += LP_PECAS[m].adv * s * 1.15f;
  return w;
}
static void lpPalavra(float cx, float base, float F, float esp, float a,
                      float maisK, float maisGraus, float maisA) {
  float s = F / LP_GLIFO_PX, x = cx - lpPalavraLarg(F, esp) * 0.5f;
  int i;
  for (i = 0; i < 5; i++) x += lpGlifo(lpPeca(LP_NUVIO[i]), x, base, s, LP_BRANCO, a) + esp;
  x += LP_ESPACO_ADV * s + esp;
  for (i = 0; i < 6; i++) x += lpGlifo(lpPeca(LP_LEGACY[i]), x, base, s, LP_BRANCO, a) + esp;
  lpMais(x, base, s * 1.15f, maisK, maisGraus, LP_LILAS, a * maisA);
}

// A pilula "LEGACY+" (Pop): branca, texto #0F1220 800 com .088em, "+" #4F7BFF.
static float lpPilulaLarg(float F) {
  float s = F / LP_GLIFO_PX, w = 0.0f;
  int i, m = lpPeca("B_MAIS");
  for (i = 0; i < 6; i++) { int g = lpPeca(LP_LEGACYB[i]); if (g >= 0) w += LP_PECAS[g].adv * s + 0.088f * F; }
  w += 0.2f * F + (m >= 0 ? LP_PECAS[m].adv * s : 0.0f);
  return w + 2.12f * F;
}
// `topo` e o alto da pilula sem escala; `k` escala em volta do centro dela.
static void lpPilula(float cx, float topo, float F, float k, float a,
                     float maisK, float maisGraus, float maisA) {
  const float cy = topo + 1.92f * F * 0.5f;
  float Fk = F * k, s = Fk / LP_GLIFO_PX, W = lpPilulaLarg(F) * k, H = 1.92f * Fk, x, base, cap;
  int i, l = lpPeca("B_L");
  if (a <= 0.004f || k <= 0.01f) return;
  gfx_cor((GfxRect){ cx - W * 0.5f, cy - H * 0.5f, W, H }, 0.5f, LP_BRANCO[0], LP_BRANCO[1], LP_BRANCO[2], a);
  cap = l >= 0 ? (-LP_PECAS[l].oy - 3.0f) * s : 0.70f * Fk;   // altura das maiusculas
  x = cx - W * 0.5f + 1.06f * Fk;
  base = cy + cap * 0.5f;
  for (i = 0; i < 6; i++) x += lpGlifo(lpPeca(LP_LEGACYB[i]), x, base, s, LP_ESCURO, a) + 0.088f * Fk;
  x += 0.2f * Fk - 0.088f * Fk;
  lpMais(x, base, s, maisK, maisGraus, LP_AZUL, a * maisA);
}

// UM QUADRO da animacao em `t` ms, com o conteudo a `a` (o fundo e de quem chama)
// e o grupo inteiro escalado por `zoom` em volta do centro da tela (a saida).
static void lpQuadro(float t, int estilo, float barra, int comLinha, float a, float zoom) {
  const float W = NV_TELA_W, H = NV_TELA_H, S = W < H ? W : H;
  const int pop = estilo == AJ_ABERTURA_ANIM_POP, eco = estilo == AJ_ABERTURA_ANIM_ECO;
  // k = px do mockup -> px da tela. TV: o quadro de 495 de altura; Pop: o
  // celular de 270 de largura, um pouco menor (85%) para caber deitado.
  float k = pop ? S / 270.0f * 0.85f : S / 495.0f;
  float marcaL = (pop ? 130.0f : 170.0f) * k, gap = (pop ? 22.0f : 26.0f) * k;
  float F = (pop ? 17.0f : 40.0f) * k;
  float barraW = 220.0f * k, barraH = 3.0f * k < 2.0f ? 2.0f : 3.0f * k;
  float total, topo, cx = W * 0.5f, my, wTxt;
  float g, gs, mk = 1.0f, mrot = 0.0f, mA = 1.0f;
  int iTri = lpPeca("TRI"), iEco = lpPeca("ECO"), iBrilho = lpPeca("BRILHO"), iLinha = lpPeca("LINHA");
  // O nome tem de caber na largura (celular em retrato): encolhe a fonte.
  wTxt = pop ? lpPilulaLarg(F) : lpPalavraLarg(F, 0.05f * F);
  if (wTxt > W * 0.88f) F *= W * 0.88f / wTxt;
  if (barraW > W * 0.6f) barraW = W * 0.6f;
  total = pop ? marcaL + gap + 1.92f * F : marcaL + gap + 1.22f * F + gap + barraH;
  if (total > H * 0.92f) {   // tela muito baixa: tudo junto encolhe
    float f = H * 0.92f / total;
    marcaL *= f; gap *= f; F *= f; barraW *= f; total *= f;
  }
  topo = H * 0.48f - total * 0.5f;
  if (topo < H * 0.04f) topo = H * 0.04f;
  if (zoom != 1.0f) gfx_transformar(cx, H * 0.48f, zoom, 0.0f, 0.0f);
  my = topo + marcaL * 0.5f;

  // O BRILHO de fundo: azul/violeta, entra e cresce (.6 -> 1.12).
  g = LP_KF(t, 0.0f, pop ? 1400.0f : 1600.0f, LP_OUT, {0.0f, 0.0f}, {0.5f, 0.95f}, {1.0f, 0.6f});
  gs = LP_KF(t, 0.0f, pop ? 1400.0f : 1600.0f, LP_OUT, {0.0f, 0.6f}, {1.0f, 1.12f});
  { float d = S * (pop ? 1.3f : 1.25f) * gs;
    lpImg(iBrilho, (GfxRect){ cx - d * 0.5f, my - d * 0.5f, d, d }, g * a); }

  if (eco) {
    // O anel que pulsa a partir da marca.
    float ra = LP_KF(t, 600.0f, 1200.0f, LP_OUT, {0.0f, 0.7f}, {1.0f, 0.0f});
    float rs = LP_KF(t, 600.0f, 1200.0f, LP_OUT, {0.0f, 0.8f}, {1.0f, 2.0f});
    if (t >= 600.0f && ra * a > 0.004f) {
      float d = 180.0f * k * rs * (marcaL / (170.0f * k));
      gfx_anel((GfxRect){ cx - d * 0.5f, my - d * 0.5f, d, d }, 0.5f, 2.0f * k > 1.5f ? 2.0f * k : 1.5f,
               140.0f / 255.0f, 155.0f / 255.0f, 1.0f, 0.55f * ra * a);
    }
    // O eco sai de baixo do triangulo (18 unidades a direita) para o lugar dele.
    { float ea = LP_KF(t, 400.0f, 1100.0f, LP_SUAVE, {0.0f, 0.0f}, {0.35f, 0.9f}, {1.0f, 1.0f});
      float ex = LP_KF(t, 400.0f, 1100.0f, LP_SUAVE, {0.0f, 18.0f}, {0.35f, 18.0f}, {1.0f, 0.0f});
      lpImg(iEco, (GfxRect){ cx - marcaL * 0.5f + ex * marcaL / 100.0f, topo, marcaL, marcaL }, 0.55f * ea * a); }
    // O triangulo salta: .75 -> 1.04 -> 1.
    { float ca = LP_KF(t, 0.0f, 800.0f, LP_CORE, {0.0f, 0.0f}, {0.55f, 1.0f}, {1.0f, 1.0f});
      float cs = LP_KF(t, 0.0f, 800.0f, LP_CORE, {0.0f, 0.75f}, {0.55f, 1.04f}, {1.0f, 1.0f});
      float l = marcaL * cs;
      lpImg(iTri, (GfxRect){ cx - l * 0.5f, my - l * 0.5f, l, l }, ca * a); }
  } else {
    // Zoom e Pop: o logo inteiro, com o eco no lugar, chega de -8 graus.
    mA = LP_KF(t, 0.0f, 1000.0f, LP_CORE, {0.0f, 0.0f}, {0.6f, 1.0f}, {1.0f, 1.0f});
    mk = LP_KF(t, 0.0f, 1000.0f, LP_CORE, {0.0f, 0.6f}, {0.6f, 1.06f}, {1.0f, 1.0f});
    mrot = LP_KF(t, 0.0f, 1000.0f, LP_CORE, {0.0f, -8.0f}, {0.6f, 0.0f}, {1.0f, 0.0f});
    { float l = marcaL * mk;
      GfxRect r = { cx - l * 0.5f, my - l * 0.5f, l, l };
      if (mrot != 0.0f) gfx_girar(mrot * 0.0174533f, cx, my);
      lpImg(iEco, r, 0.55f * mA * a);
      lpImg(iTri, r, mA * a);
      if (mrot != 0.0f) gfx_sem_girar(); }
  }

  if (pop) {
    // A pilula sobe (+14 px) e cresce de .9; o "+" gira por ultimo.
    float pa = LP_KF(t, 750.0f, 500.0f, LP_SUAVE, {0.0f, 0.0f}, {1.0f, 1.0f});
    float py = LP_KF(t, 750.0f, 500.0f, LP_SUAVE, {0.0f, 14.0f * k}, {1.0f, 0.0f});
    float pk = LP_KF(t, 750.0f, 500.0f, LP_SUAVE, {0.0f, 0.9f}, {1.0f, 1.0f});
    float qa = LP_KF(t, 1150.0f, 550.0f, LP_MOLA, {0.0f, 0.0f}, {0.7f, 1.0f}, {1.0f, 1.0f});
    float qk = LP_KF(t, 1150.0f, 550.0f, LP_MOLA, {0.0f, 0.0f}, {0.7f, 1.4f}, {1.0f, 1.0f});
    float qr = LP_KF(t, 1150.0f, 550.0f, LP_MOLA, {0.0f, -90.0f}, {0.7f, 8.0f}, {1.0f, 0.0f});
    lpPilula(cx, topo + marcaL + gap + py, F, pk, pa * a, qk, qr, qa);
  } else {
    // O nome: sobe 14 px e o espaco entre letras fecha (.175em -> .05em).
    float d0 = eco ? 700.0f : 500.0f, dd = eco ? 900.0f : 800.0f, p0 = eco ? 1350.0f : 1100.0f;
    float wa = LP_KF(t, d0, dd, LP_SUAVE, {0.0f, 0.0f}, {1.0f, 1.0f});
    float wy = LP_KF(t, d0, dd, LP_SUAVE, {0.0f, 14.0f * k}, {1.0f, 0.0f});
    float we = LP_KF(t, d0, dd, LP_SUAVE, {0.0f, 0.175f}, {1.0f, 0.05f});
    float qa = LP_KF(t, p0, 600.0f, LP_MOLA, {0.0f, 0.0f}, {0.7f, 1.0f}, {1.0f, 1.0f});
    float qk = LP_KF(t, p0, 600.0f, LP_MOLA, {0.0f, 0.0f}, {0.7f, 1.4f}, {1.0f, 1.0f});
    float qr = LP_KF(t, p0, 600.0f, LP_MOLA, {0.0f, -90.0f}, {0.7f, 8.0f}, {1.0f, 0.0f});
    float txtTopo = topo + marcaL + gap;
    float Fe = F;
    // Com o espaco largo o nome pode passar da largura: encolhe so enquanto isso.
    { float wl = lpPalavraLarg(F, we * F); if (wl > W * 0.94f) Fe = F * W * 0.94f / wl; }
    lpPalavra(cx, txtTopo + 0.97f * F + wy, Fe, we * Fe, wa * a, qk, qr, qa);
    if (comLinha) {
      // A LINHA DE CARREGAMENTO: trilho fraco e o degrade ate o progresso real.
      float la = LP_KF(t, eco ? 1000.0f : 900.0f, 250.0f, LP_OUT, {0.0f, 0.0f}, {1.0f, 1.0f});
      float by = txtTopo + 1.22f * F + gap;
      if (la * a > 0.004f) {
        GfxRect tr = { cx - barraW * 0.5f, by, barraW, barraH };
        gfx_cor(tr, 0.5f, 1, 1, 1, 0.12f * la * a);
        if (barra > 0.002f) lpImg(iLinha, (GfxRect){ tr.x, tr.y, barraW * (barra > 1.0f ? 1.0f : barra), barraH }, la * a);
      }
    }
  }
  if (zoom != 1.0f) gfx_sem_transformar();
}

static int lpDesenhar(Uint32 agora) {
  const int reduz = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  float dms, fim, alvo, veu = 1.0f, am = 1.0f, zoom = 1.0f, entra = 1.0f;
  Uint32 passou;
  int carregou, comLinha;
  static long segura = -1;
  if (estado == 0) {
    estado = 1; inicio = lpUlt = lpEtapaEm = agora; lpT = 0.0f; lpBarra = 0.0f;
    // Resolvida no primeiro quadro: o modo TV/Mobile ja esta definido.
    lpEstilo = ajustes_abertura_animacao();
    if (lpEstilo == AJ_ABERTURA_ANIM_DESLIGADA) lpEstilo = AJ_ABERTURA_ANIM_ECO;
    printf("[abertura] legacy+ estilo=%d reduzida=%d\n", lpEstilo, reduz); fflush(stdout);
  }
  if (segura < 0) { const char *v = getenv("NUVIO_ABERTURA_MS"); segura = v ? atol(v) : 0; }
  if (lpEtapaMudou) { lpEtapaEm = agora; lpEtapaMudou = 0; }
  passou = agora - inicio;
  dms = (float)(agora - lpUlt);
  if (dms < 0.0f) dms = 0.0f;
  if (dms > 100.0f) dms = 100.0f;   // um quadro travado nao pula a animacao toda
  lpUlt = agora;
  fim = reduz ? LP_REDUZIDA_MS : lpFim(lpEstilo);
  carregou = lpFeitas >= lpTotal && !(segura > 0 && passou < (Uint32)segura);
  comLinha = lpEstilo != AJ_ABERTURA_ANIM_POP;

  { // O relogio da animacao: normal; com o app pronto, acaba ate LP_TETO_MS.
    float vel = 1.0f;
    if (carregou || estado == 2) {
      float resta = LP_TETO_MS - (float)passou;
      vel = resta > 16.0f ? (fim - lpT) / resta : 1000.0f;
      if (vel < 1.0f) vel = 1.0f;
      if (estado == 2) vel = vel < 3.0f ? 3.0f : vel;
    }
    lpT += dms * vel;
    if (lpT > fim) lpT = fim;
  }
  // A linha: a etapa feita, mais um avanco lento dentro da proxima (nunca para).
  if (carregou) alvo = 1.0f;
  else {
    float dentro = 1.0f - expf(-(float)(agora - lpEtapaEm) / 1500.0f);
    alvo = ((float)lpFeitas + 0.85f * dentro) / (float)lpTotal;
  }
  { float r = dms / 1000.0f * (carregou ? 10.0f : 4.0f);
    if (alvo > lpBarra) lpBarra += (alvo - lpBarra) * (r > 1.0f ? 1.0f : r); }

  if (estado == 1) {
    int linhaCheia = !comLinha || lpBarra >= 0.985f;
    if ((lpT >= fim && carregou && linhaCheia) || passou >= LP_ESPERA_MAX_MS) { estado = 2; saidaEm = agora; }
  }
  if (estado == 2) {
    const AbEstilo es = abEstilo(estiloAb, reduz);
    float saidaMs = es.saidaMs > LP_SAIDA_MAX_MS ? LP_SAIDA_MAX_MS : es.saidaMs;
    float p = (float)(agora - saidaEm) / saidaMs;
    if (p >= 1.0f) { acabar(); return 0; }
    abSaida(p, &veu, &am);
    // Padrao: o logo cresce um pouco ao sair (nao sobre o login, que so dissolve).
    if (es.zoom && !fundoFica && lpT >= fim) zoom = 1.0f + 0.09f * (1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p));
  }
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, LP_FUNDO_R, LP_FUNDO_G, LP_FUNDO_B, veu);
  if (reduz) {
    // Menos movimento: o quadro final num esmaecer, com a linha (Eco/Zoom).
    entra = lpT / LP_REDUZIDA_MS;
    if (entra > 1.0f) entra = 1.0f;
    lpQuadro(100000.0f, lpEstilo, lpBarra, comLinha, entra * am, 1.0f);
  } else {
    lpQuadro(lpT, lpEstilo, lpBarra, comLinha, am, zoom);
  }
  return 1;
}

// QUADRO ZERO DO ARRANQUE (main.c, antes das fontes, da conta e do app_iniciar):
// desenha o que a abertura mostra no instante 0, SEM mexer no estado nem nos
// relogios. A linha do tempo (inicio, lpUlt, o estilo do Legacy+ com o perfil e
// o modo ja lidos) so comeca no primeiro quadro do laco principal: numa TV de
// 1 GB o arranque lento nao come a animacao nem estoura os tetos.
void abertura_desenhar_previo(void) {
  if (estado != 0) return;
  if (lpOk) {
    const int reduz = anim_politica_reduzida || ajustes_animacoes_reduzidas();
    int e = ajustes_abertura_animacao();
    if (e == AJ_ABERTURA_ANIM_DESLIGADA) e = AJ_ABERTURA_ANIM_ECO;
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, LP_FUNDO_R, LP_FUNDO_G, LP_FUNDO_B, 1.0f);
    // Menos movimento: o quadro final entra por esmaecer a partir do 0 (nada).
    if (!reduz) lpQuadro(0.0f, e, 0.0f, e != AJ_ABERTURA_ANIM_POP, 1.0f, 1.0f);
    return;
  }
  if (marca && arteCheia) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, marca, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, 1.0f);
    return;
  }
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, AB_FUNDO_R, AB_FUNDO_G, AB_FUNDO_B, 1.0f);
  if (marca) {
    float w = marcaW, h = w / marcaAsp;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ NV_TELA_W * 0.5f - w * 0.5f, AB_CENTRO_Y - h * 0.5f, w, h },
             marca, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, 1.0f);
  }
}
