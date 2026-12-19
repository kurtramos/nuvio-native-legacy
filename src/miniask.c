// "CONTINUAR ASSISTINDO?" — ver miniask.h.
//
// Um cartao pequeno, nao a pagina cheia do pipintro: a pessoa ja conhece o
// mini player (escolheu "Perguntar" nos Ajustes) e so quer decidir rapido. O
// video continua no canto atras dele enquanto ela decide.
#include "miniask.h"
#include "sairmodo.h"
#include "ajustes.h"
#include "idioma.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "plrui.h"
#include "player.h"
#include "premium_anim.h"
#include "ponteiro.h"
#include "telefoneui.h"
#include <stdio.h>
#include <string.h>

#define MA_W        760.0f
#define MA_LINHA_H   84.0f
#define MA_LEMBRAR_H 64.0f
#define MA_TOPO     128.0f
#define MA_PAD       32.0f

typedef struct { int modo; const char *icone, *rotulo, *texto; } MaOpcao;

static const MaOpcao OP_VIDEO[3] = {
  { SAIR_MINI, "aj_picture-in-picture-2", "Mini player", "Mantém o vídeo no canto enquanto você navega" },
  { SAIR_AUDIO, "aj_headphones", "Só áudio", "Mantém o som, mesmo fora do app" },
  { SAIR_PARAR, "aj_square", "Parar", "Fecha o vídeo" },
};
static const MaOpcao OP_MUSICA[2] = {
  { SAIRM_CONTINUAR, "aj_headphones", "Continuar tocando", "A música segue com o app fechado" },
  { SAIRM_PARAR, "aj_square", "Parar", "Pausa a música ao sair do app (o de sempre)" },
};

static int aberto, secao, foco, lembrar, resposta = -1, respostaSecao;
static float entrada;

static int nOpcoes(void) { return secao == MINIASK_LM ? 2 : 3; }
static const MaOpcao *opcao(int i) { return secao == MINIASK_LM ? &OP_MUSICA[i] : &OP_VIDEO[i]; }

void miniask_abrir(int s) {
  aberto = 1; secao = s; foco = 0; lembrar = 0; resposta = -1;
  if (pa_nivel() == PA_PARADO) entrada = 1.0f;
}
int miniask_aberto(void) { return aberto; }

int miniask_tomar(int *s) {
  int r = resposta;
  if (r < 0) return -1;
  if (s) *s = respostaSecao;
  resposta = -1;
  return r;
}

static void responder(int modo, int gravar) {
  if (gravar) {
    if (secao == MINIASK_CANAL) ajustes_sair_canal_definir(modo);
    else if (secao == MINIASK_LT) ajustes_sair_lt_definir(modo);
    else ajustes_sair_lm_definir(modo);
  }
  resposta = modo; respostaSecao = secao;
  aberto = 0;
  printf("[miniask] secao %d: escolha %d%s\n", secao, modo, gravar ? " (lembrar)" : "");
  fflush(stdout);
}

static void ativar(int i) {
  int n = nOpcoes();
  if (!aberto) return;
  if (i == n) { lembrar = !lembrar; return; }
  if (i >= 0 && i < n) responder(opcao(i)->modo, lembrar);
}

void miniask_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int n = nOpcoes();
  if (!aberto || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_UP) { if (foco > 0) foco--; return; }
  if (k == SDLK_DOWN) { if (foco < n) foco++; return; }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat) { ativar(foco); return; }
  // Voltar = o de sempre: fecha o cartao e para (sem gravar nada).
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK)
    responder(secao == MINIASK_LM ? SAIRM_PARAR : SAIR_PARAR, 0);
}

void miniask_atualizar(float dt) {
  if (pa_nivel() == PA_PARADO) { entrada = aberto ? 1.0f : 0.0f; return; }
  if (!aberto && entrada < 0.002f) { entrada = 0.0f; return; }
  entrada = anim_rampa(entrada, aberto ? 1.0f : 0.0f, dt, aberto ? 220.0f : 140.0f);
}

// PONTEIRO/TOQUE: passar por cima foca; tocar faz.
static void ptFocar(int i, int b) { (void)b; if (aberto) foco = i; }
static void ptAtivar(int i, int b) { (void)b; if (aberto) { foco = i; ativar(i); } }

static const char *tituloSecao(void) {
  return secao == MINIASK_LM ? "Continuar tocando?" : "Continuar assistindo?";
}
static const char *lembrarSecao(void) {
  if (secao == MINIASK_LM) return "Lembrar minha escolha para a LegacyMusic";
  if (secao == MINIASK_LT) return "Lembrar minha escolha para o LegacyTube";
  return "Lembrar minha escolha para a TV ao vivo";
}

void miniask_desenhar(void) {
  float a, w, h, x, y, dy, ly;
  int i, n = nOpcoes(), tinta = plrui_tinta();
  TxtLinha t;
  if (entrada < 0.002f) return;
  a = anim_suave(entrada);
  w = MA_W;
  if (w > NV_TELA_W - 48.0f) w = NV_TELA_W - 48.0f;
  h = MA_TOPO + (float)n * MA_LINHA_H + MA_LEMBRAR_H + MA_PAD;
  x = (NV_TELA_W - w) * 0.5f;
  y = (NV_TELA_H - h) * 0.5f;
  dy = (1.0f - a) * 24.0f;
  y += dy;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.45f * a);
  plrui_material_s((GfxRect){ x, y, w, h }, 30.0f, 1, a, pa_nivel() != PA_RICO);
  t = txt_linha_corta(TXT_TITULO2, i18n(tituloSecao()), 246, 247, 252, 255, w - 2.0f * MA_PAD);
  txt_desenhar_alpha(t, x + MA_PAD, y + 34.0f, a);
  // LegacyMusic: a pergunta e sobre sair do app (a resposta vale da proxima vez).
  if (secao == MINIASK_LM) {
    t = txt_linha_corta(TXT_CALLOUT, i18n("Ao sair do app"), 160, 164, 175, 255, w - 2.0f * MA_PAD);
    txt_desenhar_alpha(t, x + MA_PAD, y + 34.0f + 52.0f, a);
  }
  ly = y + MA_TOPO;
  for (i = 0; i <= n; i++) {
    int ehLembrar = i == n, focado = foco == i;
    float lh = ehLembrar ? MA_LEMBRAR_H : MA_LINHA_H;
    GfxRect r = { x + 16.0f, ly, w - 32.0f, lh - 8.0f };
    float tx = r.x + 20.0f + 32.0f + 18.0f, k = focado ? (float)tinta / 255.0f : 1.0f;
    int c = focado ? tinta : 243;
    if (aberto && entrada > 0.95f) ponteiro_alvo(r.x, r.y, r.w, r.h, ptFocar, ptAtivar, i, 0);
    if (focado) plrui_pilula_foco(r, a);
    if (!ehLembrar) {
      const MaOpcao *o = opcao(i);
      gfx_icone((GfxRect){ r.x + 20.0f, r.y + (r.h - 32.0f) * 0.5f, 32.0f, 32.0f }, o->icone, k, k, k, a);
      t = txt_linha_corta(TXT_CALLOUT, i18n(o->rotulo), c, c, c, 255, r.x + r.w - 20.0f - tx);
      txt_desenhar_alpha(t, tx, r.y + 12.0f, a);
      t = txt_linha_corta(TXT_CAPTION2, i18n(o->texto), c, c, c, 255, r.x + r.w - 20.0f - tx);
      txt_desenhar_alpha(t, tx, r.y + r.h - 12.0f - (float)t.h, a * 0.75f);
    } else {
      gfx_icone((GfxRect){ r.x + 24.0f, r.y + (r.h - 24.0f) * 0.5f, 24.0f, 24.0f },
                lembrar ? "aj_square-check" : "aj_square", k, k, k, a);
      t = txt_linha_corta(TXT_CAPTION2, i18n(lembrarSecao()), c, c, c, 255, r.x + r.w - 20.0f - tx);
      txt_desenhar_alpha(t, tx, r.y + (r.h - (float)t.h) * 0.5f, a);
    }
    ly += lh;
  }
}
