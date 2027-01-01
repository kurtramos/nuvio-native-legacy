// Ver castui.h. A rede, o pareamento e o protocolo moram em cast.c.
//
// DESEMPENHO (caixa de 1 GB com Mali-450): nada de vidro desfocado, so
// retangulos de cor, aneis e texto; o estado da TV e montado 4x por segundo e
// as listas 1x, so enquanto ha um celular no controle.
#include "castui.h"
#include "cast.h"
#include "addons.h"
#include "ajustes.h"
#include "anim.h"
#include "catalogo.h"
#include "debrid.h"
#include "escala.h"
#include "faixas.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "legacytube.h"
#include "player.h"
#include "plrui.h"
#include "ponteiro.h"
#include "premium_anim.h"
#include "streams.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "text.h"
#include "video.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TX 243, 242, 239
#define TINTA 18, 19, 22
#define AC_R 0.306f        // #4EA3E0, o azul da transmissao
#define AC_G 0.639f
#define AC_B 0.878f
#define TOQUE_MIN 132.0f   // 44 dp no telefone (1080 = lado curto)

static int celular(void) { return layout_modo_mobile(); }
static float esc(void) { return celular() ? escala_min(1.25f) : gfx_escala_ui(); }
#define VW (NV_LAYOUT_REAL_W / esc())
#define VH (NV_LAYOUT_REAL_H / esc())

static int parado(void) { return pa_nivel() == PA_PARADO; }
static float aproximar(float v, float alvo, float dt, float vel) {
  if (parado()) return alvo;
  v += (alvo - v) * fminf(1.0f, dt * vel);
  if (fabsf(alvo - v) < 0.002f) v = alvo;
  return v;
}
static void tempo(char *b, size_t n, double s) { plrui_tempo(b, n, s > 0 ? s : 0); }

// --- pecas -------------------------------------------------------------------------
static void texto(TxtEstilo e, const char *s, float x, float y, float a) {
  txt_desenhar_alpha(txt_linha(e, s, TX, 255), x, y, a);
}
// As duas recebem o texto pronto (i18n no chamador): titulo e nome de TV vao crus.
static float textoCorta(TxtEstilo e, const char *s, float x, float y, float maxW, float a) {
  TxtLinha l = txt_linha_corta_cru(e, s, TX, 255, maxW);
  txt_desenhar_alpha(l, x, y, a);
  return (float)l.w;
}
static void textoCentro(TxtEstilo e, const char *s, float cx, float y, float maxW, float a) {
  TxtLinha l = txt_linha_corta_cru(e, s, TX, 255, maxW);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, a);
}
// Pilula: primaria (azul), em foco (branca, texto escuro, anel) ou neutra.
static void pilula(GfxRect r, int foco, int primaria, const char *icone, const char *rot, float a, int apagada) {
  float raio = 0.5f, ic = r.h * 0.42f, tw;
  TxtLinha l;
  int escuro = foco;
  if (foco) gfx_cor(r, raio, 0.953f, 0.949f, 0.937f, a);
  else if (primaria && !apagada) gfx_cor(r, raio, AC_R, AC_G, AC_B, a);
  else gfx_cor(r, raio, 1, 1, 1, (apagada ? 0.05f : 0.10f) * a);
  l = escuro ? txt_linha_corta(TXT_G21B, rot, TINTA, 255, r.w - (icone ? ic + 52.0f : 40.0f))
             : txt_linha_corta(TXT_G21B, rot, TX, 255, r.w - (icone ? ic + 52.0f : 40.0f));
  tw = (float)l.w + (icone ? ic + 12.0f : 0.0f);
  if (icone) {
    float ix = r.x + (r.w - tw) * 0.5f;
    if (escuro) gfx_icone((GfxRect){ ix, r.y + (r.h - ic) * 0.5f, ic, ic }, icone, 0.07f, 0.075f, 0.086f, a);
    else gfx_icone((GfxRect){ ix, r.y + (r.h - ic) * 0.5f, ic, ic }, icone, 1, 1, 1, (apagada ? 0.4f : 1.0f) * a);
  }
  txt_desenhar_alpha(l, r.x + (r.w - tw) * 0.5f + (icone ? ic + 12.0f : 0.0f), r.y + (r.h - (float)l.h) * 0.5f, (apagada ? 0.45f : 1.0f) * a);
  if (foco && !parado()) gfx_anel_fora(r, raio, 4.0f, 3.0f, 1, 1, 1, 0.9f * a);
}
static void girador(float cx, float cy, float d, Uint32 agora, float a) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  gfx_arco(r, 4.0f, 0.0f, 1.0f, 1, 1, 1, 0.12f * a);
  if (parado()) gfx_arco(r, 4.0f, 0.0f, 0.25f, AC_R, AC_G, AC_B, a);
  else gfx_arco(r, 4.0f, (float)(agora % 1100u) / 1100.0f, 0.28f, AC_R, AC_G, AC_B, a);
}
static void chave(GfxRect r, int ligado, int foco, float a) {
  float d = r.h - 8.0f, kx = ligado ? r.x + r.w - d - 4.0f : r.x + 4.0f;
  if (ligado) gfx_cor(r, 0.5f, AC_R, AC_G, AC_B, a); else gfx_cor(r, 0.5f, 1, 1, 1, 0.18f * a);
  gfx_cor((GfxRect){ kx, r.y + 4.0f, d, d }, 0.5f, 1, 1, 1, a);
  if (foco) gfx_anel_fora(r, 0.5f, 4.0f, 3.0f, 1, 1, 1, a);
}
// Alvo de toque com o minimo de 44 dp no celular.
static void alvo(GfxRect r, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (celular()) {
    float m = TOQUE_MIN / esc();
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  ponteiro_alvo(r.x, r.y, r.w, r.h, focar, ativar, a, b);
}

static int okTecla(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE; }

// ===================================================================================
// TV: o cartao "quer transmitir"
// ===================================================================================
static struct { int ativo, foco, n, botoes[3]; float entra; CastPergunta p; } tvc;
// A transmissao que esta TV recebe agora (o fio da tela acompanha o player).
static struct {
  int ativa, viuPlayer, avisouFonte;
  double pos;
  char de[CP_NOME_N];
  Uint32 desde, ultEstado, ultFaixas;
} tvs;

static const char *tvcRotulo(int b) {
  return b == CAST_SEMPRE ? "Sempre permitir este celular" : b == CAST_SO_AGORA ? (tvc.p.comCodigo ? "Só desta vez" : "Permitir")
       : "Recusar";
}
static void tvcResponder(int b) {
  cast_tv_responder(b);
  tvc.ativo = 0;
}
static void ptrTvcFoco(int i, int b) { (void)b; tvc.foco = i; }
static void ptrTvcOk(int i, int b) { (void)b; if (i >= 0 && i < tvc.n) tvcResponder(tvc.botoes[i]); }

static void tvcDesenhar(Uint32 agora) {
  float W = VW, H = VH, cw, pad, x, y, a, cx, alto, s;
  GfxRect card;
  char sub[400], pos[24], tit[200];
  int largo, i;
  a = pa_saida(tvc.entra);
  if (parado()) a = 1.0f;
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, NULL, 0, 0);   // anteparo: nada por tras recebe o toque
  gfx_cor((GfxRect){ 0, 0, W, H }, 0, 0.0f, 0.0f, 0.0f, 0.66f * a);
  cw = fminf(W - (celular() ? 32.0f : 96.0f), 1060.0f);
  pad = celular() ? 32.0f : 52.0f;
  largo = cw >= 940.0f;
  // Altura: icone, titulo (2 linhas), sub, codigo, botoes.
  alto = pad + 80 + 20 + 30 + 92 + 40 + (tvc.p.comCodigo ? 220.0f : 0.0f) +
         (largo ? 76.0f : (float)tvc.n * 84.0f) + pad + 10.0f;
  if (alto > H - 32.0f) alto = H - 32.0f;
  s = parado() ? 1.0f : 0.96f + 0.04f * a;
  card = (GfxRect){ (W - cw) * 0.5f, (H - alto) * 0.5f, cw, alto };
  card = pa_rect_escala(card, s, 0.0f);
  gfx_cor(card, 40.0f / card.h, 0.075f, 0.082f, 0.10f, 0.97f * a);
  gfx_anel(card, 40.0f / card.h, 1.0f, 1, 1, 1, 0.10f * a);
  if (pa_nivel() == PA_RICO) gfx_luz_canto(card, 40.0f / card.h, card.w * 0.85f, 0.0f, 560.0f, AC_R, AC_G, AC_B, 0.22f * a);
  x = card.x + pad; y = card.y + pad; cx = card.x + card.w * 0.5f;
  // Icone e cabecalho.
  { GfxRect c = { cx - 40.0f, y, 80.0f, 80.0f };
    gfx_cor(c, 0.5f, AC_R, AC_G, AC_B, a);
    gfx_icone((GfxRect){ c.x + 20, c.y + 20, 40, 40 }, "aj_cast", 0.07f, 0.075f, 0.086f, a); }
  y += 100.0f;
  { char k[64];
    idioma_maiusc_em(ajustes_idioma(), k, sizeof k, i18n("Transmissão para a TV"));
    { TxtLinha l = txt_linha(TXT_ILHA_SECAO, k, 120, 190, 240, 255); txt_desenhar_alpha(l, cx - l.w * 0.5f, y, a); } }
  y += 34.0f;
  snprintf(tit, sizeof tit, i18n("%s quer transmitir"), tvc.p.deNome);
  textoCentro(TXT_ILHA_PERGUNTA, tit, cx, y, card.w - 2 * pad, a);
  y += 54.0f;
  sub[0] = 0;
  { size_t k = 0;
    k += (size_t)snprintf(sub, sizeof sub, "%s", tvc.p.titulo);
    if (tvc.p.sub[0] && k < sizeof sub) k += (size_t)snprintf(sub + k, sizeof sub - k, " \xc2\xb7 %s", tvc.p.sub);
    if (tvc.p.pos > 30.0 && k < sizeof sub) {
      char de[48];
      tempo(pos, sizeof pos, tvc.p.pos);
      snprintf(de, sizeof de, i18n("de %s"), pos);
      snprintf(sub + k, sizeof sub - k, " \xc2\xb7 %s", de);
    } }
  textoCentro(TXT_G23B, sub, cx, y, card.w - 2 * pad, 0.72f * a);
  y += 56.0f;
  if (tvc.p.comCodigo) {
    GfxRect cb;
    textoCentro(TXT_G21B, i18n("Confira se o celular mostra o mesmo código"), cx, y, card.w - 2 * pad, 0.8f * a);
    y += 44.0f;
    cb = (GfxRect){ cx - 260.0f, y, 520.0f, 140.0f };
    if (cb.w > card.w - 2 * pad) { cb.w = card.w - 2 * pad; cb.x = cx - cb.w * 0.5f; }
    gfx_cor(cb, 28.0f / cb.h, 1, 1, 1, 0.06f * a);
    gfx_anel(cb, 28.0f / cb.h, 1.5f, AC_R, AC_G, AC_B, 0.55f * a);
    { TxtLinha l = txt_linha(TXT_LOG_COD, tvc.p.codigo, TX, 255);
      float k = l.w > cb.w - 32.0f ? (cb.w - 32.0f) / (float)l.w : 1.0f;
      if (k < 1.0f) txt_desenhar_alpha(txt_linha(TXT_LOG_T34, tvc.p.codigo, TX, 255), cx - txt_largura(TXT_LOG_T34, tvc.p.codigo) * 0.5f, cb.y + 48.0f, a);
      else txt_desenhar_alpha(l, cx - l.w * 0.5f, cb.y + (cb.h - l.h) * 0.5f, a); }
    y += cb.h + 36.0f;
  }
  // Botoes: numa fileira (cartao largo) ou empilhados.
  if (largo) {
    float gap = 16.0f, bw = (card.w - 2 * pad - gap * (float)(tvc.n - 1)) / (float)tvc.n;
    for (i = 0; i < tvc.n; i++) {
      GfxRect r = { x + (bw + gap) * (float)i, y, bw, 68.0f };
      pilula(r, i == tvc.foco, 0, NULL, i18n(tvcRotulo(tvc.botoes[i])), a, 0);
      alvo(r, ptrTvcFoco, ptrTvcOk, i, 0);
    }
    y += 76.0f;
  } else {
    for (i = 0; i < tvc.n; i++) {
      GfxRect r = { x, y, card.w - 2 * pad, 68.0f };
      pilula(r, i == tvc.foco, 0, NULL, i18n(tvcRotulo(tvc.botoes[i])), a, 0);
      alvo(r, ptrTvcFoco, ptrTvcOk, i, 0);
      y += 84.0f;
    }
  }
  // O prazo da pergunta: uma linha fina que encolhe.
  { float f = 1.0f - (float)(agora - tvc.p.desde) / 60000.0f;
    if (f < 0) f = 0;
    gfx_cor((GfxRect){ card.x + 40.0f, card.y + card.h - 14.0f, (card.w - 80.0f) * f, 4.0f }, 0.5f, AC_R, AC_G, AC_B, 0.7f * a); }
}

static int tvcEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN) return e->type == SDL_KEYUP;
  k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) { tvcResponder(CAST_RECUSAR); return 1; }
  if (e->key.repeat && okTecla(k)) return 1;
  if ((k == SDLK_LEFT || k == SDLK_UP) && tvc.foco > 0) tvc.foco--;
  else if ((k == SDLK_RIGHT || k == SDLK_DOWN) && tvc.foco + 1 < tvc.n) tvc.foco++;
  else if (okTecla(k)) tvcResponder(tvc.botoes[tvc.foco]);
  return 1;
}

// O selo da fonte que toca: "4K · Real-Debrid" / "1080p · Torrentio".
static void infoFonte(char *d, size_t n) {
  const Stream *s = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
  const char *q = "", *srv = "";
  d[0] = 0;
  if (!s) return;
  q = s->altura >= 2000 ? "4K" : s->altura >= 1400 ? "1440p" : s->altura >= 1000 ? "1080p" : s->altura >= 700 ? "720p"
    : s->altura > 0 ? "SD" : "";
  if (s->debridServico > 0) srv = debrid_servico_nome(s->debridServico - 1);
  if (!srv[0]) srv = s->provedor;
  snprintf(d, n, "%s%s%s", q, q[0] && srv[0] ? " \xc2\xb7 " : "", srv);
}

static void tvPublicar(void) {
  CastEstado e;
  const CatItem *ci = player_aberto() ? cat_item(player_indice()) : NULL;
  int carregando = app_cast_executando() || legacytube_resolvendo() || (player_aberto() && player_carregando());
  unsigned h = 2166136261u;
  memset(&e, 0, sizeof e);
  e.vel = 100;
  if (player_aberto()) {
    e.fase = carregando ? CE_CARREGANDO : player_pausado() ? CE_PAUSADO : CE_TOCANDO;
    e.pos = player_posicao_seg();
    e.dur = player_duracao_seg();
    e.vel = video_velocidade_atual() > 0 ? video_velocidade_atual() : 100;
    if (player_id_canal()[0]) {
      snprintf(e.titulo, sizeof e.titulo, "%s", player_titulo_canal());
      snprintf(e.sub, sizeof e.sub, "%s", i18n("Ao vivo"));
    } else if (ci) {
      int t = 0, ep = 0;
      snprintf(e.titulo, sizeof e.titulo, "%s", ci->titulo);
      player_episodio_atual(&t, &ep);
      if (!strncmp(ci->imdb, "yt:", 3)) snprintf(e.sub, sizeof e.sub, "%s", ci->sinopse);
      else if (ep > 0) snprintf(e.sub, sizeof e.sub, i18n("T%d:E%d"), t, ep);
    }
    infoFonte(e.info, sizeof e.info);
  } else e.fase = CE_CARREGANDO;
  // As listas mudaram? (faixas, legendas, fontes e as escolhidas)
  { int v[7] = { video_n_audio(), video_n_legenda(), addons_n_legendas(), stream_n(),
                 video_audio_atual(), video_legenda_atual(), stream_atual() };
    for (int i = 0; i < 7; i++) { h ^= (unsigned)v[i]; h *= 16777619u; } }
  e.gerFaixas = h;
  cast_tv_publicar(&e);
}
static void nomeCurto(char *dst, size_t n, const char *a, const char *b) {
  char t[200];
  const char *f;
  snprintf(t, sizeof t, "%s%s%s", a ? a : "", b && b[0] ? " \xc2\xb7 " : "", b ? b : "");
  f = strchr(t, '\n');
  if (f) t[f - t] = 0;
  cp_nome_limpo(t, dst, n);
}
static void tvPublicarFaixas(void) {
  static CastFaixas f;
  int i, emb, ext;
  memset(&f, 0, sizeof f);
  for (i = 0; i < video_n_audio() && f.nAud < CAST_LISTA_MAX; i++) {
    const VideoFaixa *vf = video_audio(i);
    nomeCurto(f.audN[f.nAud++], sizeof f.audN[0], vf ? vf->rotulo : "?", NULL);
  }
  f.aud = video_audio_atual();
  emb = video_n_legenda();
  ext = player_id_canal()[0] ? 0 : addons_n_legendas();
  for (i = 0; i < emb && f.nLeg < CAST_LISTA_MAX; i++) {
    const VideoFaixa *vf = video_legenda(i);
    nomeCurto(f.legN[f.nLeg++], sizeof f.legN[0], vf ? vf->rotulo : "?", NULL);
  }
  for (i = 0; i < ext && f.nLeg < CAST_LISTA_MAX; i++) {
    const Legenda *l = addons_legenda(i);
    nomeCurto(f.legN[f.nLeg++], sizeof f.legN[0], l ? l->rotulo : "?", l ? l->provedor : NULL);
  }
  f.leg = video_legenda_atual();
  for (i = 0; i < stream_n() && f.nFon < CAST_LISTA_MAX; i++) {
    const Stream *s = stream_item(i);
    nomeCurto(f.fonN[f.nFon++], sizeof f.fonN[0], s ? s->rotulo : "?", s ? s->provedor : NULL);
  }
  f.fon = stream_atual();
  f.vel = video_velocidade_atual() > 0 ? video_velocidade_atual() : 100;
  cast_tv_publicar_faixas(&f);
}

static void tvComandos(void) {
  CastCmd k;
  while (cast_tv_comando(&k)) {
    switch (k.cmd) {
      case CC_ALTERNAR: player_remoto_tocar(player_pausado()); break;
      case CC_TOCAR: player_remoto_tocar(1); break;
      case CC_PAUSAR: player_remoto_tocar(0); break;
      case CC_IR: player_remoto_ir(k.s); break;
      case CC_PULAR: player_remoto_ir(player_posicao_seg() + k.s); break;
      case CC_AUDIO: faixas_escolher_audio_remoto(k.i); break;
      case CC_LEG: {
        int emb = video_n_legenda();
        if (k.i < 0 || k.i < emb) faixas_escolher_embutida(k.i < 0 ? -1 : k.i);
        else { const Legenda *l = addons_legenda(k.i - emb); if (l) faixas_escolher_externa(l); }
        break; }
      case CC_VEL: faixas_velocidade_remota(k.i); break;
      case CC_FONTE: stream_escolher_remoto(k.i); break;
      case CC_PARAR: case CC_TRAZER:
        if (player_aberto()) player_pedir_saida();
        cast_tv_sessao_fim();
        tvs.ativa = 0;
        ilha_avisar("cast", ILHA_INFO, "aj_cast",
                    i18n(k.cmd == CC_TRAZER ? "A transmissão voltou para o celular." : "O celular encerrou a transmissão."), 4000u, 0);
        break;
      default: break;
    }
  }
}

static void tvPasso(Uint32 agora) {
  CastPedido p;
  // O cartao.
  { int antes = tvc.ativo;
    tvc.ativo = cast_tv_pergunta(&tvc.p);
    if (tvc.ativo && !antes) {
      tvc.entra = 0.0f;
      if (tvc.p.comCodigo) { tvc.n = 3; tvc.botoes[0] = CAST_SEMPRE; tvc.botoes[1] = CAST_SO_AGORA; tvc.botoes[2] = CAST_RECUSAR; tvc.foco = 1; }
      else { tvc.n = 2; tvc.botoes[0] = CAST_SO_AGORA; tvc.botoes[1] = CAST_RECUSAR; tvc.foco = 0; }
    } }
  // Um pedido aceito: abre pelo caminho de sempre.
  if (cast_tv_pedido(&p)) {
    char m[200];
    app_cast_executar(&p);
    tvs.ativa = 1; tvs.viuPlayer = 0; tvs.avisouFonte = 0; tvs.pos = p.pos; tvs.desde = agora;
    snprintf(tvs.de, sizeof tvs.de, "%s", p.deNome);
    snprintf(m, sizeof m, i18n("Transmitindo de %s · o celular é o seu controle"), p.deNome);
    ilha_avisar("cast", ILHA_ACENTO, "aj_cast", m, 6000u, 0);
    cc_zerar(p.url, sizeof p.url); cc_zerar(p.cabs, sizeof p.cabs);
  }
  if (!tvs.ativa) return;
  if (!cast_tv_sessao(NULL, 0)) { tvs.ativa = 0; return; }
  if (player_aberto()) tvs.viuPlayer = 1;
  // O video abriu: de onde e com que fonte.
  if (!tvs.avisouFonte && player_aberto() && video_pronto()) {
    char m[240], f[96], t[24];
    tvs.avisouFonte = 1;
    infoFonte(f, sizeof f);
    tempo(t, sizeof t, player_posicao_seg());
    if (tvs.pos > 30.0) snprintf(m, sizeof m, i18n("Continuando de %s"), t);
    else snprintf(m, sizeof m, "%s", i18n("Do começo"));
    if (f[0]) { size_t k = strlen(m); snprintf(m + k, sizeof m - k, " \xc2\xb7 %s %s", i18n("Fonte:"), f); }
    player_toast_ex(m, 4500u, "aj_cast", PLR_TOM_INFO);
  }
  tvComandos();
  // Fim: o player fechou aqui (Voltar no controle da TV), ou nunca abriu.
  if ((tvs.viuPlayer && !player_aberto() && !app_cast_executando()) ||
      (!tvs.viuPlayer && !app_cast_executando() && !legacytube_resolvendo() && agora - tvs.desde > 90000u)) {
    cast_tv_sessao_fim();
    tvs.ativa = 0;
    return;
  }
  if (agora - tvs.ultEstado >= 250u) { tvs.ultEstado = agora; tvPublicar(); }
  if (agora - tvs.ultFaixas >= 1000u) { tvs.ultFaixas = agora; tvPublicarFaixas(); }
}

// ===================================================================================
// CELULAR: a folha "Enviar para a TV"
// ===================================================================================
enum { FI_TV = 0, FI_IP, FI_CONTINUAR, FI_MODO_TV, FI_MODO_EXATO, FI_TOCAR, FI_DIGITAR };
typedef struct { int tipo, i; GfxRect r; } FItem;
#define F_MAX (CAST_TV_MAX + 6)
static struct {
  int aberto, foco, continuar, exato, temPed, nTv, nIt, rolando, fechando, pedindoIp;
  int digitando, digAvisou;   // DIGITAR NA TV: o teclado aberto manda o texto ao vivo
  char digUlt[2048];
  float entra, rol, rolAlvo, conteudoH, areaY, areaH, capOpcoes;
  char selId[CP_ID_N], ultimoIp[48];
  CastPedido ped;
  CastTv tvs[CAST_TV_MAX];
  FItem it[F_MAX];
  Uint32 abertoEm;
} fo;

int castui_pode_enviar(void) { return cast_disponivel(); }

static void remAbrir(void);
void castui_abrir_envio(void) {
  if (!cast_disponivel()) return;
  if (cast_remoto_ativo()) { remAbrir(); return; }
  memset(&fo.ped, 0, sizeof fo.ped);
  fo.temPed = app_cast_agora(&fo.ped);
  fo.aberto = 1; fo.fechando = 0; fo.entra = 0.0f; fo.foco = 0; fo.rol = fo.rolAlvo = 0.0f; fo.rolando = 0;
  fo.continuar = fo.ped.pos > 30.0;
  fo.exato = 0;
  fo.abertoEm = SDL_GetTicks();
  cast_envio_cancelar();
  cast_descobrir(1);
}
static void foFechar(void) {
  fo.aberto = 0;
  cast_descobrir(0);
  { CastEnvio e; int f = cast_envio(&e);
    if (f == CEV_CONECTANDO || f == CEV_CODIGO || (f == CEV_ESPERANDO && !cast_remoto_ativo())) cast_envio_cancelar(); }
  cc_zerar(fo.ped.url, sizeof fo.ped.url); cc_zerar(fo.ped.cabs, sizeof fo.ped.cabs);
}
static int foSelIdx(void) {
  int i;
  for (i = 0; i < fo.nTv; i++) if (!strcmp(fo.tvs[i].id, fo.selId)) return i;
  return -1;
}
static void foEnviar(void) {
  int s = foSelIdx();
  CastPedido p;
  if (s < 0 || !fo.tvs[s].acessivel || !fo.temPed) return;
  p = fo.ped;
  if (!fo.continuar) p.pos = 0.0;
  p.exato = fo.exato && p.url[0];
  if (!p.exato) { p.url[0] = 0; p.cabs[0] = 0; }
  cast_enviar(fo.tvs[s].id, &p);
  cc_zerar(&p, sizeof p);
}
static void foAtivar(int k) {
  FItem *it;
  if (k < 0 || k >= fo.nIt) return;
  it = &fo.it[k];
  fo.foco = k;
  switch (it->tipo) {
    case FI_TV:
      if (!fo.tvs[it->i].acessivel) return;
      snprintf(fo.selId, sizeof fo.selId, "%s", fo.tvs[it->i].id);
      // Escolheu a TV: o foco desce para o botao de tocar.
      for (int j = 0; j < fo.nIt; j++) if (fo.it[j].tipo == FI_TOCAR) fo.foco = j;
      break;
    case FI_IP:
      fo.pedindoIp = 1;
      teclado_abrir_com("Conectar por IP", "Ex.: 192.168.1.50", 32, "0123456789.:", fo.ultimoIp);
      break;
    case FI_CONTINUAR: fo.continuar = !fo.continuar; break;
    case FI_MODO_TV: fo.exato = 0; break;
    case FI_MODO_EXATO: if (fo.ped.url[0]) fo.exato = 1; break;
    case FI_TOCAR: foEnviar(); break;
    case FI_DIGITAR:
      // DIGITAR NA TV (Type from phone): o teclado do app; cada letra vai para
      // o campo aberto na TV pareada.
      if (cast_digitar_abrir(fo.selId)) {
        fo.digitando = 1; fo.digAvisou = 0; fo.digUlt[0] = 0;
        teclado_abrir_com(i18n("Digitar na TV"), i18n("A TV tem um campo de texto aberto. As letras aparecem na TV enquanto você digita."), 511,
                          TECLADO_ALFA_TUDO, NULL);
        teclado_aceitar_utf8(1);
      }
      break;
    default: break;
  }
}
static void ptrFoFoco(int k, int b) { (void)b; if (k >= 0 && k < fo.nIt) fo.foco = k; }
static void ptrFoOk(int k, int b) { (void)b; foAtivar(k); }
static void ptrFoFechar(int a, int b) { (void)a; (void)b; foFechar(); }
static void ptrFoNada(int a, int b) { (void)a; (void)b; }
static void ptrEnvioCancelar(int a, int b) { (void)a; (void)b; cast_envio_cancelar(); }

static int foRolar(const PonteiroRolagem *e) {
  float max = fo.conteudoH - fo.areaH;
  switch (e->fase) {
    case PONT_ROL_INICIO: return e->eixoY && max > 0.0f;
    case PONT_ROL_MOVER: case PONT_ROL_INERCIA: {
      float n = anim_clamp(fo.rol - e->delta, 0.0f, max), antes = fo.rol;
      fo.rol = fo.rolAlvo = n; fo.rolando = 1;
      return !(e->fase == PONT_ROL_INERCIA && fabsf(n - antes) < 0.01f); }
    default: return 0;
  }
}

static int foEvento(const SDL_Event *e) {
  SDL_Keycode k;
  CastEnvio env;
  int f;
  if (e->type != SDL_KEYDOWN) return e->type == SDL_KEYUP;
  k = e->key.keysym.sym;
  f = cast_envio(&env);
  if (f == CEV_CONECTANDO || f == CEV_CODIGO || f == CEV_ESPERANDO || f == CEV_RECUSADO || f == CEV_ERRO) {
    // O estado do envio ocupa a folha: OK/Voltar cancelam ou voltam a lista.
    if (nv_tecla_voltar(e) || (okTecla(k) && !e->key.repeat)) cast_envio_cancelar();
    return 1;
  }
  if (nv_tecla_voltar(e)) { foFechar(); return 1; }
  if (e->key.repeat && okTecla(k)) return 1;
  fo.rolando = 0;
  if (k == SDLK_UP && fo.foco > 0) {
    // Os dois cartoes de fonte lado a lado: CIMA sai dos dois para o de cima.
    int alvo2 = fo.foco - 1;
    if (fo.it[fo.foco].tipo == FI_MODO_EXATO && fo.it[alvo2].tipo == FI_MODO_TV &&
        fabsf(fo.it[alvo2].r.y - fo.it[fo.foco].r.y) < 1.0f && alvo2 > 0) alvo2--;
    fo.foco = alvo2;
  } else if (k == SDLK_DOWN && fo.foco + 1 < fo.nIt) {
    int alvo2 = fo.foco + 1;
    if (fo.it[fo.foco].tipo == FI_MODO_TV && fo.it[alvo2].tipo == FI_MODO_EXATO &&
        fabsf(fo.it[alvo2].r.y - fo.it[fo.foco].r.y) < 1.0f && alvo2 + 1 < fo.nIt) alvo2++;
    fo.foco = alvo2;
  } else if (k == SDLK_LEFT && fo.foco > 0 && fo.it[fo.foco].tipo == FI_MODO_EXATO) fo.foco--;
  else if (k == SDLK_RIGHT && fo.foco + 1 < fo.nIt && fo.it[fo.foco].tipo == FI_MODO_TV &&
           fo.it[fo.foco + 1].tipo == FI_MODO_EXATO) fo.foco++;
  else if (okTecla(k)) foAtivar(fo.foco);
  return 1;
}

// O que vai: "The Northern Line · T1:E4 · de 32:14".
static void foResumo(char *d, size_t n) {
  size_t k = 0;
  d[0] = 0;
  if (!fo.temPed) { snprintf(d, n, "%s", i18n("Nada tocando agora.")); return; }
  k += (size_t)snprintf(d, n, "%s", fo.ped.titulo);
  if (fo.ped.sub[0] && k < n) k += (size_t)snprintf(d + k, n - k, " \xc2\xb7 %s", fo.ped.sub);
}

static void foEstadoEnvio(const CastEnvio *env, float x, float y, float w, float yFim, Uint32 agora, float a) {
  float cx = x + w * 0.5f, cy = y + (yFim - y) * 0.42f;
  char m[240];
  switch (env->fase) {
    case CEV_CONECTANDO: case CEV_ESPERANDO:
      girador(cx, cy - 60.0f, 72.0f, agora, a);
      if (env->fase == CEV_CONECTANDO) snprintf(m, sizeof m, i18n("Conectando a %s…"), env->tv);
      else snprintf(m, sizeof m, "%s", i18n("Aceite na TV para começar."));
      textoCentro(TXT_G28B, m, cx, cy + 10.0f, w, a);
      break;
    case CEV_CODIGO: {
      GfxRect cb = { cx - 250.0f, cy - 120.0f, 500.0f, 140.0f };
      if (cb.w > w) { cb.w = w; cb.x = x; }
      textoCentro(TXT_G28B, i18n("Confira o código na TV"), cx, cb.y - 70.0f, w, a);
      gfx_cor(cb, 28.0f / cb.h, 1, 1, 1, 0.06f * a);
      gfx_anel(cb, 28.0f / cb.h, 1.5f, AC_R, AC_G, AC_B, 0.6f * a);
      { TxtLinha l = txt_linha(TXT_LOG_COD, env->codigo, TX, 255);
        if ((float)l.w > cb.w - 24.0f) l = txt_linha(TXT_LOG_T34, env->codigo, TX, 255);
        txt_desenhar_alpha(l, cx - l.w * 0.5f, cb.y + (cb.h - l.h) * 0.5f, a); }
      txt_bloco_corta(TXT_G20M, i18n("Se for o mesmo, escolha na TV: Sempre permitir ou Só desta vez."), TX,
                      x + 12.0f, cb.y + cb.h + 28.0f, w - 24.0f, 30.0f, 0.7f * a, 3);
      break; }
    case CEV_RECUSADO:
      gfx_icone((GfxRect){ cx - 32.0f, cy - 96.0f, 64.0f, 64.0f }, "aj_circle-x", 1, 1, 1, 0.8f * a);
      textoCentro(TXT_G28B, i18n("A TV recusou."), cx, cy, w, a);
      break;
    case CEV_ERRO:
      gfx_icone((GfxRect){ cx - 32.0f, cy - 96.0f, 64.0f, 64.0f }, "aj_wifi-off", 1, 1, 1, 0.8f * a);
      txt_bloco_corta(TXT_G23B, i18n(env->erro), TX, x + 12.0f, cy - 4.0f, w - 24.0f, 34.0f, a, 3);
      break;
    default: break;
  }
}

static void foDesenhar(Uint32 agora) {
  float W = VW, H = VH, sw, sh, sx, sy, pad, a, x, w, y0, y1, yBotao, xd;
  int mobile = celular(), i, sel, f;
  CastEnvio env;
  char t[300];
  a = parado() ? (fo.aberto ? 1.0f : 0.0f) : pa_saida(fo.entra);
  if (a <= 0.004f) return;
  f = cast_envio(&env);
  fo.nTv = cast_tvs(fo.tvs, CAST_TV_MAX);
  sel = foSelIdx();
  // Sem escolha: a primeira TV que respondeu.
  if (sel < 0) for (i = 0; i < fo.nTv; i++) if (fo.tvs[i].acessivel) { snprintf(fo.selId, sizeof fo.selId, "%s", fo.tvs[i].id); sel = i; break; }
  sw = mobile ? W : fminf(W - 160.0f, 1180.0f);
  sx = (W - sw) * 0.5f;
  sh = fminf(H * (H > W ? 0.88f : 0.88f), 1000.0f);
  if (sh < 420.0f) sh = fminf(H, 420.0f);
  sy = H - sh * (parado() ? 1.0f : pa_saida(fo.entra));
  pad = mobile ? 32.0f : 48.0f;
  x = sx + pad; w = sw - 2.0f * pad;
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, ptrFoFechar, 0, 0);       // fora da folha: fecha
  ponteiro_alvo(sx, sy, sw, sh, NULL, ptrFoNada, 0, 0);      // a folha: anteparo
  gfx_cor((GfxRect){ 0, 0, W, H }, 0, 0, 0, 0, 0.45f * a);
  gfx_cor((GfxRect){ sx, sy, sw, sh + 40.0f }, 36.0f / (sh + 40.0f), 0.055f, 0.06f, 0.075f, 0.97f * a);
  gfx_anel((GfxRect){ sx, sy, sw, sh + 40.0f }, 36.0f / (sh + 40.0f), 1.0f, 1, 1, 1, 0.08f * a);
  if (pa_nivel() == PA_RICO) gfx_luz_canto((GfxRect){ sx, sy, sw, sh }, 36.0f / sh, sw * 0.9f, 0.0f, 520.0f, AC_R, AC_G, AC_B, 0.16f * a);
  if (mobile) gfx_cor((GfxRect){ sx + sw * 0.5f - 28.0f, sy + 12.0f, 56.0f, 6.0f }, 0.5f, 1, 1, 1, 0.25f * a);
  // Cabecalho: titulo, o estado da procura e o X.
  y0 = sy + pad * 0.8f;
  gfx_icone((GfxRect){ x, y0 + 2.0f, 40.0f, 40.0f }, "aj_cast", AC_R, AC_G, AC_B, a);
  textoCorta(TXT_G28B, i18n("Enviar para a TV"), x + 56.0f, y0, w - 140.0f, a);
  { GfxRect xr = { sx + sw - pad - 44.0f, y0, 44.0f, 44.0f };
    gfx_icone((GfxRect){ xr.x + 8.0f, xr.y + 8.0f, 28.0f, 28.0f }, "pl_x", 1, 1, 1, 0.8f * a);
    alvo(xr, NULL, ptrFoFechar, 0, 0); }
  { int nAc = 0;
    for (i = 0; i < fo.nTv; i++) nAc += fo.tvs[i].acessivel;
    if (!nAc || cast_procurando()) {
      int pts = parado() ? 3 : (int)((agora / 400u) % 4u);
      char p2[8] = "";
      for (i = 0; i < pts && i < 3; i++) strcat(p2, ".");
      snprintf(t, sizeof t, "%s%s", i18n("Procurando na sua rede Wi-Fi"), p2);
    } else t[0] = 0;
    if (nAc) {
      char q[64];
      size_t k = strlen(t);
      if (nAc == 1) snprintf(q, sizeof q, "%s", i18n("1 TV encontrada"));
      else snprintf(q, sizeof q, i18n("%d TVs encontradas"), nAc);
      snprintf(t + k, sizeof t - k, "%s%s", k ? " \xc2\xb7 " : "", q);
    }
    textoCorta(TXT_G20M, t, x + 56.0f, y0 + 44.0f, w - 56.0f, 0.62f * a); }
  { char r[300]; foResumo(r, sizeof r);
    gfx_icone((GfxRect){ x + 4.0f, y0 + 94.0f, 24.0f, 24.0f }, fo.ped.tipo == CAST_LIVE ? "aj_tv" : "aj_film", 1, 1, 1, 0.6f * a);
    textoCorta(TXT_G21B, r, x + 40.0f, y0 + 92.0f, w - 40.0f, 0.9f * a); }
  y0 += 140.0f;
  yBotao = sy + sh - pad - 72.0f;
  y1 = yBotao - 20.0f;
  // O envio em andamento ocupa o lugar da lista.
  if (f == CEV_CONECTANDO || f == CEV_CODIGO || f == CEV_ESPERANDO || f == CEV_RECUSADO || f == CEV_ERRO) {
    GfxRect b = { x, yBotao, w, 72.0f };
    foEstadoEnvio(&env, x, y0, w, y1, agora, a);
    pilula(b, 1, 0, NULL, i18n(f == CEV_RECUSADO || f == CEV_ERRO ? "Voltar" : "Cancelar"), a, 0);
    alvo(b, NULL, ptrEnvioCancelar, 0, 0);
    fo.nIt = 0;
    return;
  }
  // Os itens: TVs, Continuar, as duas fontes, Tocar.
  {
    // Em coordenadas do conteudo (0 = topo da area que rola): o rotulo das
    // TVs, as TVs, o rotulo das opcoes, Continuar e as duas fontes.
    float yy = 34.0f, lh = mobile ? 104.0f : 92.0f, gap = 10.0f;
    int n = 0, largo = w >= 860.0f;
    fo.areaY = y0; fo.areaH = y1 - y0;
    for (i = 0; i < fo.nTv && n < F_MAX - 5; i++) {
      fo.it[n].tipo = FI_TV; fo.it[n].i = i;
      fo.it[n].r = (GfxRect){ x, yy, w, lh };
      yy += lh + gap; n++;
    }
    if (!fo.nTv) yy += 126.0f;   // o vazio
    fo.it[n].tipo = FI_IP; fo.it[n].i = 0;
    fo.it[n].r = (GfxRect){ x, yy, w, 76.0f };
    yy += 76.0f + gap; n++;
    yy += 12.0f;
    fo.capOpcoes = yy;
    yy += 34.0f;
    if (fo.temPed && fo.ped.pos > 30.0 && fo.ped.tipo != CAST_LIVE) {
      fo.it[n].tipo = FI_CONTINUAR; fo.it[n].i = 0;
      fo.it[n].r = (GfxRect){ x, yy, w, 76.0f };
      yy += 76.0f + gap; n++;
    }
    { float ch = mobile ? 150.0f : 130.0f, cw2 = largo ? (w - 16.0f) * 0.5f : w;
      fo.it[n].tipo = FI_MODO_TV; fo.it[n].r = (GfxRect){ x, yy, cw2, ch }; n++;
      fo.it[n].tipo = FI_MODO_EXATO;
      fo.it[n].r = largo ? (GfxRect){ x + cw2 + 16.0f, yy, cw2, ch } : (GfxRect){ x, yy + ch + gap, w, ch };
      n++;
      yy += (largo ? ch : ch * 2.0f + gap) + 16.0f; }
    // Digitar na TV: so para a TV escolhida, pareada e no ar.
    for (int k = 0; k < fo.nTv; k++)
      if (!strcmp(fo.tvs[k].id, fo.selId) && fo.tvs[k].pareada && fo.tvs[k].acessivel) {
        fo.it[n].tipo = FI_DIGITAR; fo.it[n].i = 0;
        fo.it[n].r = (GfxRect){ x, yy, w, 76.0f };
        yy += 76.0f + gap; n++;
        break;
      }
    fo.conteudoH = yy;
    fo.it[n].tipo = FI_TOCAR; fo.it[n].r = (GfxRect){ x, yBotao, w, 72.0f }; n++;
    fo.nIt = n;
    if (fo.foco >= n) fo.foco = n - 1;
  }
  // A rolagem segue o foco (ou o dedo).
  { float max = fo.conteudoH - fo.areaH;
    if (max < 0.0f) max = 0.0f;
    if (!fo.rolando && fo.foco >= 0 && fo.foco < fo.nIt && fo.it[fo.foco].tipo != FI_TOCAR) {
      GfxRect r = fo.it[fo.foco].r;
      if (r.y + r.h - fo.rolAlvo > fo.areaH - 8.0f) fo.rolAlvo = r.y + r.h - fo.areaH + 8.0f;
      if (r.y - 40.0f - fo.rolAlvo < 0.0f) fo.rolAlvo = r.y - 40.0f;
    }
    fo.rolAlvo = anim_clamp(fo.rolAlvo, 0.0f, max);
    if (!fo.rolando) fo.rol = parado() ? fo.rolAlvo : fo.rol + (fo.rolAlvo - fo.rol) * 0.25f;
    fo.rol = anim_clamp(fo.rol, 0.0f, max); }
  ponteiro_rolagem(foRolar);
  gfx_recorte(sx, y0, sw, y1 - y0);
  { char cap[80];
    idioma_maiusc_em(ajustes_idioma(), cap, sizeof cap, i18n("TVs na sua rede"));
    texto(TXT_ILHA_SECAO, cap, x, y0 - fo.rol, 0.5f * a); }
  if (!fo.nTv) {
    float yv = y0 + 34.0f - fo.rol;
    if (agora - fo.abertoEm < 8000u) {
      girador(x + 30.0f, yv + 44.0f, 44.0f, agora, a);
      textoCorta(TXT_G21B, i18n("Procurando TVs com o Nuvio Legacy+ aberto…"), x + 72.0f, yv + 30.0f, w - 72.0f, 0.8f * a);
    } else
      txt_bloco_corta(TXT_G20M, i18n("Nenhuma TV encontrada. Abra o Nuvio Legacy+ na TV, na mesma rede Wi-Fi, com Receber transmissões ligado (Ajustes › Esta TV)."),
                      TX, x, yv + 8.0f, w, 30.0f, 0.75f * a, 4);
  }
  for (i = 0; i < fo.nIt; i++) {
    FItem *it = &fo.it[i];
    GfxRect r = it->r;
    int foco = i == fo.foco;
    float ae;
    if (it->tipo == FI_TOCAR) continue;
    r.y += y0 - fo.rol;
    if (r.y + r.h < y0 || r.y > y1) continue;
    ae = a;
    if (it->tipo == FI_TV) {
      const CastTv *tv = &fo.tvs[it->i];
      int escolhida = it->i == sel, ok = tv->acessivel;
      float e = tv->visto ? pa_entrada(tv->visto, 0.0f, 360.0f, agora) : 1.0f;
      char sub[200];
      ae = a * e;
      r.y += (1.0f - e) * 24.0f;
      if (foco) gfx_cor(r, 22.0f / r.h, 0.953f, 0.949f, 0.937f, ae);
      else gfx_cor(r, 22.0f / r.h, 1, 1, 1, (escolhida ? 0.10f : 0.05f) * ae);
      if (escolhida && !foco) gfx_anel(r, 22.0f / r.h, 2.0f, AC_R, AC_G, AC_B, 0.9f * ae);
      { GfxRect ic = { r.x + 18.0f, r.y + (r.h - 56.0f) * 0.5f, 56.0f, 56.0f };
        gfx_cor(ic, 16.0f / 56.0f, foco ? 0.0f : 1.0f, foco ? 0.0f : 1.0f, foco ? 0.0f : 1.0f, (foco ? 0.08f : 0.08f) * ae);
        if (foco) gfx_icone((GfxRect){ ic.x + 14, ic.y + 14, 28, 28 }, "aj_tv", 0.07f, 0.075f, 0.086f, ae * (ok ? 1.0f : 0.5f));
        else gfx_icone((GfxRect){ ic.x + 14, ic.y + 14, 28, 28 }, "aj_tv", 1, 1, 1, ae * (ok ? 0.9f : 0.4f)); }
      snprintf(sub, sizeof sub, "%s%s%s", tv->modelo, tv->modelo[0] ? " \xc2\xb7 " : "",
               ok ? i18n("Nuvio Legacy+ aberto") : i18n("Pareada · fora do alcance"));
      xd = r.x + r.w - 20.0f;
      if (escolhida && ok) {
        GfxRect c = { xd - 36.0f, r.y + (r.h - 36.0f) * 0.5f, 36.0f, 36.0f };
        gfx_cor(c, 0.5f, AC_R, AC_G, AC_B, ae);
        gfx_icone((GfxRect){ c.x + 8, c.y + 8, 20, 20 }, "aj_check", 1, 1, 1, ae);
        xd -= 52.0f;
      }
      { TxtLinha l1, l2;
        float tw = xd - (r.x + 92.0f);
        if (foco) { l1 = txt_linha_corta_cru(TXT_G23B, tv->nome, TINTA, 255, tw); l2 = txt_linha_corta(TXT_G20M, sub, TINTA, 200, tw); }
        else { l1 = txt_linha_corta_cru(TXT_G23B, tv->nome, TX, 255, tw); l2 = txt_linha_corta(TXT_G20M, sub, TX, 160, tw); }
        txt_desenhar_alpha(l1, r.x + 92.0f, r.y + r.h * 0.5f - l1.h - 1.0f, ae * (ok ? 1.0f : 0.55f));
        txt_desenhar_alpha(l2, r.x + 92.0f, r.y + r.h * 0.5f + 3.0f, ae); }
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, ptrFoFoco, ptrFoOk, i, 0);
    } else if (it->tipo == FI_DIGITAR) {
      if (foco) gfx_cor(r, 20.0f / r.h, 0.953f, 0.949f, 0.937f, ae);
      else gfx_cor(r, 20.0f / r.h, 1, 1, 1, 0.06f * ae);
      if (!foco) gfx_anel(r, 20.0f / r.h, 1.0f, AC_R, AC_G, AC_B, 0.35f * ae);
      gfx_icone((GfxRect){ r.x + 22.0f, r.y + (r.h - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_keyboard",
                foco ? 0.07f : AC_R, foco ? 0.075f : AC_G, foco ? 0.086f : AC_B, ae);
      { TxtLinha l1 = foco ? txt_linha_corta(TXT_G21B, i18n("Digitar na TV"), TINTA, 255, r.w - 86.0f)
                           : txt_linha_corta(TXT_G21B, i18n("Digitar na TV"), TX, 255, r.w - 86.0f);
        txt_desenhar_alpha(l1, r.x + 64.0f, r.y + (r.h - l1.h) * 0.5f, ae); }
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, ptrFoFoco, ptrFoOk, i, 0);
    } else if (it->tipo == FI_IP) {
      if (foco) gfx_cor(r, 20.0f / r.h, 0.953f, 0.949f, 0.937f, ae);
      else gfx_cor(r, 20.0f / r.h, 1, 1, 1, 0.06f * ae);
      if (!foco) gfx_anel(r, 20.0f / r.h, 1.0f, AC_R, AC_G, AC_B, 0.35f * ae);
      if (foco) gfx_icone((GfxRect){ r.x + 22.0f, r.y + (r.h - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_plus", 0.07f, 0.075f, 0.086f, ae);
      else gfx_icone((GfxRect){ r.x + 22.0f, r.y + (r.h - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_plus", AC_R, AC_G, AC_B, ae);
      { TxtLinha l1 = foco ? txt_linha_corta(TXT_G21B, i18n("Conectar por IP"), TINTA, 255, r.w - 86.0f)
                           : txt_linha_corta(TXT_G21B, i18n("Conectar por IP"), TX, 255, r.w - 86.0f);
        txt_desenhar_alpha(l1, r.x + 64.0f, r.y + (r.h - l1.h) * 0.5f, ae); }
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, ptrFoFoco, ptrFoOk, i, 0);
    } else if (it->tipo == FI_CONTINUAR) {
      char tt[24], m[80];
      tempo(tt, sizeof tt, fo.ped.pos);
      snprintf(m, sizeof m, i18n("Continuar de %s"), tt);
      if (foco) gfx_cor(r, 22.0f / r.h, 0.953f, 0.949f, 0.937f, ae);
      else gfx_cor(r, 22.0f / r.h, 1, 1, 1, 0.05f * ae);
      { TxtLinha l = foco ? txt_linha_corta(TXT_G23B, m, TINTA, 255, r.w - 160.0f) : txt_linha_corta(TXT_G23B, m, TX, 255, r.w - 160.0f);
        txt_desenhar_alpha(l, r.x + 24.0f, r.y + (r.h - l.h) * 0.5f, ae); }
      chave((GfxRect){ r.x + r.w - 24.0f - 76.0f, r.y + (r.h - 40.0f) * 0.5f, 76.0f, 40.0f }, fo.continuar, 0, ae);
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, ptrFoFoco, ptrFoOk, i, 0);
    } else {
      int exato = it->tipo == FI_MODO_EXATO, ativo = exato ? fo.exato : !fo.exato;
      int apagado = exato && !fo.ped.url[0];
      const char *tit = exato ? "Enviar esta fonte exata" : "A TV acha a própria fonte";
      const char *sub = exato ? (fo.ped.url[0] ? "O link que toca aqui. Só para TV pareada; ele pode levar o token do seu debrid."
                                                : "Esta fonte não pode ir para outro aparelho.")
                              : "Usa os add-ons e o debrid da TV. Melhor qualidade.";
      if (foco) gfx_cor(r, 22.0f / r.h, 0.953f, 0.949f, 0.937f, ae);
      else gfx_cor(r, 22.0f / r.h, 1, 1, 1, (ativo ? 0.09f : 0.04f) * ae);
      if (ativo && !foco) gfx_anel(r, 22.0f / r.h, 2.0f, AC_R, AC_G, AC_B, 0.9f * ae);
      // O radio.
      { GfxRect c = { r.x + 20.0f, r.y + 22.0f, 28.0f, 28.0f };
        gfx_anel(c, 0.5f, 2.5f, foco ? 0.07f : 1.0f, foco ? 0.075f : 1.0f, foco ? 0.086f : 1.0f, ae * (apagado ? 0.3f : 0.8f));
        if (ativo) gfx_cor((GfxRect){ c.x + 7, c.y + 7, 14, 14 }, 0.5f, AC_R, AC_G, AC_B, ae); }
      { float tx = r.x + 64.0f, tw = r.w - 84.0f, yy = r.y + 18.0f;
        TxtLinha l = foco ? txt_linha_corta(TXT_G21B, i18n(tit), TINTA, 255, tw) : txt_linha_corta(TXT_G21B, i18n(tit), TX, 255, tw);
        txt_desenhar_alpha(l, tx, yy, ae * (apagado ? 0.45f : 1.0f));
        if (!exato) {   // "Recomendado"
          TxtLinha rc = txt_linha(TXT_G16B, i18n("Recomendado"), foco ? 30 : 160, foco ? 110 : 210, foco ? 170 : 250, 255);
          if (tx + l.w + 16.0f + rc.w + 20.0f < r.x + r.w - 12.0f) {
            GfxRect p = { tx + l.w + 14.0f, yy + 2.0f, rc.w + 20.0f, rc.h + 6.0f };
            gfx_cor(p, 0.5f, AC_R, AC_G, AC_B, (foco ? 0.25f : 0.22f) * ae);
            txt_desenhar_alpha(rc, p.x + 10.0f, p.y + 3.0f, ae);
          } }
        if (foco) txt_bloco_corta(TXT_G18R, i18n(sub), 50, 52, 60, tx, yy + 38.0f, tw, 26.0f, ae, celular() ? 3 : 2);
        else txt_bloco_corta(TXT_G18R, i18n(sub), TX, tx, yy + 38.0f, tw, 26.0f, 0.62f * ae, celular() ? 3 : 2); }
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, ptrFoFoco, ptrFoOk, i, 0);
    }
  }
  { char cap[80];
    float ySec = fo.capOpcoes + y0 - fo.rol;
    idioma_maiusc_em(ajustes_idioma(), cap, sizeof cap, i18n("Opções"));
    if (ySec > y0 - 10.0f && ySec < y1) texto(TXT_ILHA_SECAO, cap, x, ySec, 0.5f * a); }
  gfx_sem_recorte();
  // O botao de tocar.
  { GfxRect b = fo.it[fo.nIt - 1].r;
    int ok = sel >= 0 && fo.tvs[sel].acessivel && fo.temPed;
    if (ok) snprintf(t, sizeof t, i18n("Tocar em %s"), fo.tvs[sel].nome);
    else snprintf(t, sizeof t, "%s", i18n(fo.temPed ? "Escolha uma TV" : "Nada tocando agora."));
    pilula(b, fo.foco == fo.nIt - 1 && ok, 1, "pl_play-f", t, a, !ok);
    alvo(b, ptrFoFoco, ptrFoOk, fo.nIt - 1, 0); }
}

// ===================================================================================
// CELULAR: o controle
// ===================================================================================
enum { RZ_BARRA = 0, RZ_TRANSP, RZ_LISTAS, RZ_FIM, RZ_N };
enum { RL_NADA = 0, RL_LEG, RL_AUD, RL_FON, RL_VEL };
static const int VELS[] = { 50, 75, 100, 125, 150, 175, 200 };
#define N_VELS 7
static struct {
  int aberto, zona, foco[RZ_N], lista, listaFoco, irPend, terminou;
  float entra, listaEntra, listaRol;
  double irAlvo;
  Uint32 irEm, fimEm;
  GfxRect barra;
  char tv[CP_NOME_N];
} rem;

static int passoSeg(void) {
  static const int P[] = { 10, 1, 5, 10, 15, 30, 60, 300, 1800 };
  int i = ajustes_seek_passo();
  return i >= 0 && i < 9 ? P[i] : 10;
}
static void remAbrir(void) {
  rem.aberto = 1; rem.entra = 0.0f; rem.zona = RZ_TRANSP; rem.foco[RZ_TRANSP] = 1; rem.lista = RL_NADA; rem.terminou = 0;
}
void castui_abrir_controle(void) { if (cast_remoto_ativo()) remAbrir(); }
static void remLista(int l) {
  rem.lista = l; rem.listaEntra = 0.0f; rem.listaRol = 0.0f; rem.listaFoco = 0;
  if (l != RL_VEL) cast_remoto_pedir_faixas();
}
static int remListaN(const CastFaixas *f, int *atual) {
  switch (rem.lista) {
    case RL_LEG: *atual = f->leg + 1; return f->nLeg + 1;   // 0 = Desligadas
    case RL_AUD: *atual = f->aud; return f->nAud;
    case RL_FON: *atual = f->fon; return f->nFon;
    case RL_VEL: { CastEstado e; cast_remoto_estado(&e, NULL, 0); *atual = 2;
                   for (int i = 0; i < N_VELS; i++) if (VELS[i] == e.vel) *atual = i;
                   return N_VELS; }
    default: *atual = -1; return 0;
  }
}
static void remListaNome(const CastFaixas *f, int i, char *d, size_t n) {
  switch (rem.lista) {
    case RL_LEG: snprintf(d, n, "%s", i == 0 ? i18n("Desligadas") : f->legN[i - 1]); break;
    case RL_AUD: snprintf(d, n, "%s", f->audN[i]); break;
    case RL_FON: snprintf(d, n, "%s", f->fonN[i]); break;
    case RL_VEL: snprintf(d, n, VELS[i] % 100 ? "%.2gx" : "%.0fx", VELS[i] / 100.0); break;
    default: d[0] = 0;
  }
}
static void remListaEscolher(int i) {
  switch (rem.lista) {
    case RL_LEG: cast_remoto_cmd(CC_LEG, i - 1, 0); break;
    case RL_AUD: cast_remoto_cmd(CC_AUDIO, i, 0); break;
    case RL_FON: cast_remoto_cmd(CC_FONTE, i, 0); break;
    case RL_VEL: if (i >= 0 && i < N_VELS) cast_remoto_cmd(CC_VEL, VELS[i], 0); break;
    default: break;
  }
  rem.lista = RL_NADA;
  // A lista da TV muda: pede de novo na proxima abertura.
}
static void remAcao(int zona, int i) {
  switch (zona) {
    case RZ_TRANSP:
      if (i == 0) cast_remoto_cmd(CC_PULAR, 0, -passoSeg());
      else if (i == 1) cast_remoto_cmd(CC_ALTERNAR, 0, 0);
      else cast_remoto_cmd(CC_PULAR, 0, passoSeg());
      break;
    case RZ_LISTAS: remLista(i == 0 ? RL_LEG : i == 1 ? RL_AUD : i == 2 ? RL_FON : RL_VEL); break;
    case RZ_FIM:
      if (i == 0) cast_remoto_cmd(CC_TRAZER, 0, 0);
      else { cast_remoto_encerrar(); rem.aberto = 0; }
      break;
    default: break;
  }
}
static void ptrRemFoco(int z, int i) { rem.zona = z; rem.foco[z] = i; }
static void ptrRemOk(int z, int i) { rem.zona = z; rem.foco[z] = i; remAcao(z, i); }
static void ptrRemMin(int a, int b) { (void)a; (void)b; rem.aberto = 0; }
static void ptrRemBarra(int a, int b) {
  CastEstado e;
  float x = ponteiro_x() / esc();
  (void)a; (void)b;
  rem.zona = RZ_BARRA;
  cast_remoto_estado(&e, NULL, 0);
  if (e.dur <= 1.0 || rem.barra.w <= 0) return;
  rem.irAlvo = anim_clamp((x - rem.barra.x) / rem.barra.w, 0.0f, 1.0f) * e.dur;
  rem.irPend = 1; rem.irEm = SDL_GetTicks();
}
static void ptrListaFoco(int i, int b) { (void)b; rem.listaFoco = i; }
static void ptrListaOk(int i, int b) { (void)b; remListaEscolher(i); }
static void ptrListaFechar(int a, int b) { (void)a; (void)b; rem.lista = RL_NADA; }

static int remEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN) return e->type == SDL_KEYUP;
  k = e->key.keysym.sym;
  if (rem.lista) {
    CastFaixas f;
    int atual, n;
    memset(&f, 0, sizeof f);
    cast_remoto_faixas(&f);
    n = remListaN(&f, &atual);
    if (nv_tecla_voltar(e)) { rem.lista = RL_NADA; return 1; }
    if (k == SDLK_UP && rem.listaFoco > 0) rem.listaFoco--;
    else if (k == SDLK_DOWN && rem.listaFoco + 1 < n) rem.listaFoco++;
    else if (okTecla(k) && !e->key.repeat && n > 0) remListaEscolher(rem.listaFoco);
    return 1;
  }
  if (nv_tecla_voltar(e)) { rem.aberto = 0; return 1; }
  {
    static const int N[RZ_N] = { 1, 3, 4, 2 };
    int z = rem.zona;
    if (k == SDLK_UP && z > 0) rem.zona--;
    else if (k == SDLK_DOWN && z + 1 < RZ_N) rem.zona++;
    else if (k == SDLK_LEFT) {
      if (z == RZ_BARRA) cast_remoto_cmd(CC_PULAR, 0, -passoSeg());
      else if (rem.foco[z] > 0) rem.foco[z]--;
    } else if (k == SDLK_RIGHT) {
      if (z == RZ_BARRA) cast_remoto_cmd(CC_PULAR, 0, passoSeg());
      else if (rem.foco[z] + 1 < N[z]) rem.foco[z]++;
    } else if (okTecla(k) && !e->key.repeat) {
      if (z == RZ_BARRA) cast_remoto_cmd(CC_ALTERNAR, 0, 0);
      else remAcao(z, rem.foco[z]);
    } else if (k == SDLK_AUDIOPLAY || k == SDLK_AUDIOSTOP) cast_remoto_cmd(CC_ALTERNAR, 0, 0);
    else if (k == SDLK_AUDIONEXT || k == SDLK_AUDIOFASTFORWARD) cast_remoto_cmd(CC_PULAR, 0, passoSeg());
    else if (k == SDLK_AUDIOPREV || k == SDLK_AUDIOREWIND) cast_remoto_cmd(CC_PULAR, 0, -passoSeg());
  }
  return 1;
}

// Um botao redondo do transporte.
static void redondo(GfxRect r, const char *icone, const char *rot, int foco, float a) {
  if (foco) gfx_cor(r, 0.5f, 0.953f, 0.949f, 0.937f, a);
  else gfx_cor(r, 0.5f, 1, 1, 1, 0.10f * a);
  if (foco) gfx_icone((GfxRect){ r.x + r.w * 0.3f, r.y + r.h * 0.3f, r.w * 0.4f, r.h * 0.4f }, icone, 0.07f, 0.075f, 0.086f, a);
  else gfx_icone((GfxRect){ r.x + r.w * 0.3f, r.y + r.h * 0.3f, r.w * 0.4f, r.h * 0.4f }, icone, 1, 1, 1, a);
  if (rot) textoCentro(TXT_G18M, rot, r.x + r.w * 0.5f, r.y + r.h + 10.0f, r.w + 60.0f, 0.7f * a);
  if (foco && !parado()) gfx_anel_fora(r, 0.5f, 4.0f, 3.0f, 1, 1, 1, 0.9f * a);
}

static void remDesenharLista(float W, float H, Uint32 agora, float aBase) {
  CastFaixas f;
  int temF, n, atual, i;
  float a = aBase * (parado() ? 1.0f : pa_saida(rem.listaEntra)), sw, sh, sx, sy, pad, lh = celular() ? 96.0f : 76.0f, y0, y1, alvoR;
  const char *tit = rem.lista == RL_LEG ? "Legendas" : rem.lista == RL_AUD ? "Áudio" : rem.lista == RL_FON ? "Fontes" : "Velocidade";
  memset(&f, 0, sizeof f);
  temF = cast_remoto_faixas(&f) || rem.lista == RL_VEL;
  n = temF ? remListaN(&f, &atual) : 0;
  sw = celular() ? W : fminf(W - 160.0f, 1000.0f);
  sx = (W - sw) * 0.5f;
  sh = fminf(H * 0.72f, 120.0f + lh * (float)(n > 0 ? n : 3) + 60.0f);
  if (sh < 360.0f) sh = fminf(H, 360.0f);
  sy = H - sh * (parado() ? 1.0f : pa_saida(rem.listaEntra));
  pad = celular() ? 32.0f : 44.0f;
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, ptrListaFechar, 0, 0);
  ponteiro_alvo(sx, sy, sw, sh, NULL, ptrFoNada, 0, 0);
  gfx_cor((GfxRect){ 0, 0, W, H }, 0, 0, 0, 0, 0.4f * a);
  gfx_cor((GfxRect){ sx, sy, sw, sh + 40.0f }, 32.0f / (sh + 40.0f), 0.06f, 0.065f, 0.08f, 0.98f * a);
  textoCorta(TXT_G28B, i18n(tit), sx + pad, sy + pad * 0.7f, sw - 2 * pad, a);
  y0 = sy + pad * 0.7f + 64.0f; y1 = sy + sh - pad * 0.5f;
  if (!temF) { girador(sx + sw * 0.5f, y0 + 80.0f, 56.0f, agora, a); return; }
  if (!n) { textoCorta(TXT_G21B, i18n("Nada para escolher agora."), sx + pad, y0 + 20.0f, sw - 2 * pad, 0.7f * a); return; }
  alvoR = rem.listaFoco * lh - (y1 - y0 - lh) * 0.5f;
  alvoR = anim_clamp(alvoR, 0.0f, fmaxf(0.0f, n * lh - (y1 - y0)));
  rem.listaRol = parado() ? alvoR : rem.listaRol + (alvoR - rem.listaRol) * 0.3f;
  gfx_recorte(sx, y0, sw, y1 - y0);
  for (i = 0; i < n; i++) {
    GfxRect r = { sx + pad * 0.5f, y0 + i * lh - rem.listaRol, sw - pad, lh - 6.0f };
    int foco = i == rem.listaFoco, cur = i == atual;
    char nm[120];
    if (r.y + r.h < y0 || r.y > y1) continue;
    remListaNome(&f, i, nm, sizeof nm);
    if (foco) gfx_cor(r, 18.0f / r.h, 0.953f, 0.949f, 0.937f, a);
    else if (cur) gfx_cor(r, 18.0f / r.h, AC_R, AC_G, AC_B, 0.18f * a);
    { TxtLinha l = foco ? txt_linha_corta_cru(TXT_G21B, nm, TINTA, 255, r.w - 100.0f) : txt_linha_corta_cru(TXT_G21B, nm, TX, 255, r.w - 100.0f);
      txt_desenhar_alpha(l, r.x + 24.0f, r.y + (r.h - l.h) * 0.5f, a); }
    if (cur) gfx_icone((GfxRect){ r.x + r.w - 52.0f, r.y + (r.h - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_check",
                       foco ? 0.07f : AC_R, foco ? 0.075f : AC_G, foco ? 0.086f : AC_B, a);
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, ptrListaFoco, ptrListaOk, i, 0);
  }
  gfx_sem_recorte();
}

static void remDesenhar(Uint32 agora) {
  float W = VW, H = VH, a, pad, cw, x, y, colX2 = 0, colW2 = 0;
  CastEstado e;
  int duas, mobile = celular(), carregando;
  char t1[24], t2[24], sub[300];
  a = parado() ? 1.0f : pa_saida(rem.entra);
  cast_remoto_estado(&e, rem.tv, sizeof rem.tv);
  if (rem.irPend) e.pos = rem.irAlvo;
  carregando = e.fase == CE_CARREGANDO || e.fase == CE_PERGUNTANDO;
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, NULL, 0, 0);
  // Fundo opaco: escuro com uma luz azul num canto.
  gfx_cor((GfxRect){ 0, 0, W, H }, 0, 0.035f, 0.04f, 0.055f, a);
  if (pa_nivel() != PA_PARADO)
    gfx_luz_canto((GfxRect){ 0, 0, W, H }, 0, W * 0.9f, 0.0f, fmaxf(W, H) * 0.7f, AC_R, AC_G, AC_B, 0.20f * a);
  pad = mobile ? 32.0f : 64.0f;
  duas = W > H * 1.25f && W >= 1100.0f;
  cw = duas ? fminf((W - 3.0f * pad) * 0.56f, 900.0f) : fminf(W - 2.0f * pad, 860.0f);
  x = duas ? pad : (W - cw) * 0.5f;
  if (duas) { colX2 = x + cw + pad; colW2 = fminf(W - colX2 - pad, 760.0f); }
  y = pad * 0.7f;
  // Topo: recolher, "TOCANDO EM" e a TV.
  { GfxRect m = { x, y, 56.0f, 56.0f };
    gfx_cor(m, 0.5f, 1, 1, 1, 0.08f * a);
    gfx_icone((GfxRect){ m.x + 14, m.y + 14, 28, 28 }, "aj_chevrons-down", 1, 1, 1, 0.9f * a);
    alvo(m, NULL, ptrRemMin, 0, 0); }
  { char k[64];
    idioma_maiusc_em(ajustes_idioma(), k, sizeof k, i18n("Tocando em"));
    { TxtLinha l = txt_linha(TXT_ILHA_SECAO, k, 120, 190, 240, 255); txt_desenhar_alpha(l, x + 76.0f, y + 2.0f, a); }
    textoCorta(TXT_G23B, rem.tv, x + 76.0f, y + 26.0f, cw - 90.0f, a); }
  y += 56.0f + (mobile && !duas ? 60.0f : 44.0f);
  // Titulo e linha de info.
  { float h = txt_bloco_corta_cru(TXT_ILHA_PERGUNTA, e.titulo, TX, x, y, cw, 46.0f, a, 2);
    y += h + 8.0f; }
  { size_t k = 0; char up[300];
    sub[0] = 0;
    if (e.sub[0]) k += (size_t)snprintf(sub + k, sizeof sub - k, "%s", e.sub);
    if (e.info[0] && k < sizeof sub) snprintf(sub + k, sizeof sub - k, "%s%s", k ? " \xc2\xb7 " : "", e.info);
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, sub);
    textoCorta(TXT_G20B, up, x, y, cw, 0.62f * a); }
  y += 40.0f;
  // Estado (carregando / perguntando).
  if (carregando) {
    girador(x + 14.0f, y + 16.0f, 28.0f, agora, a);
    textoCorta(TXT_G20M, i18n(e.fase == CE_PERGUNTANDO ? "Esperando o OK na TV…" : "A TV está abrindo…"), x + 40.0f, y + 2.0f, cw - 40.0f, 0.75f * a);
  }
  y += 44.0f;
  // A barra de tempo.
  { GfxRect b = { x, y + 14.0f, cw, 8.0f };
    float f = e.dur > 1.0 ? anim_clamp((float)(e.pos / e.dur), 0.0f, 1.0f) : 0.0f;
    int fb = rem.zona == RZ_BARRA && !rem.lista;
    rem.barra = b;
    gfx_cor(b, 0.5f, 1, 1, 1, 0.16f * a);
    gfx_cor((GfxRect){ b.x, b.y, b.w * f, b.h }, 0.5f, AC_R, AC_G, AC_B, a);
    { float d = fb ? 26.0f : 18.0f;
      gfx_cor((GfxRect){ b.x + b.w * f - d * 0.5f, b.y + b.h * 0.5f - d * 0.5f, d, d }, 0.5f, 1, 1, 1, a);
      if (fb && !parado()) gfx_anel_fora((GfxRect){ b.x + b.w * f - d * 0.5f, b.y + b.h * 0.5f - d * 0.5f, d, d }, 0.5f, 4.0f, 2.5f, 1, 1, 1, a); }
    tempo(t1, sizeof t1, e.pos);
    if (e.dur > 1.0) tempo(t2, sizeof t2, e.dur); else snprintf(t2, sizeof t2, "%s", "--:--");
    texto(TXT_G20M, t1, x, y + 34.0f, 0.8f * a);
    { TxtLinha l = txt_linha(TXT_G20M, t2, TX, 255); txt_desenhar_alpha(l, x + cw - l.w, y + 34.0f, 0.8f * a); }
    ponteiro_alvo(b.x - 10.0f, b.y - 30.0f, b.w + 20.0f, b.h + 60.0f, NULL, ptrRemBarra, 0, 0);
    ponteiro_alvo_arrastavel(); }
  y += 92.0f;
  // Transporte: -N, play/pausa, +N.
  { float d = mobile ? 132.0f : 120.0f, ds = d * 0.72f, cx = x + cw * 0.5f, gap = mobile ? 56.0f : 64.0f;
    char menos[24], mais[24];
    int pausado = e.fase == CE_PAUSADO, f1 = rem.zona == RZ_TRANSP && !rem.lista;
    GfxRect rm = { cx - d * 0.5f - gap - ds, y + (d - ds) * 0.5f, ds, ds };
    GfxRect rp = { cx - d * 0.5f, y, d, d };
    GfxRect rM = { cx + d * 0.5f + gap, y + (d - ds) * 0.5f, ds, ds };
    snprintf(menos, sizeof menos, "\xe2\x88\x92%d s", passoSeg());
    snprintf(mais, sizeof mais, "+%d s", passoSeg());
    if (passoSeg() >= 60) { snprintf(menos, sizeof menos, "\xe2\x88\x92%d min", passoSeg() / 60); snprintf(mais, sizeof mais, "+%d min", passoSeg() / 60); }
    redondo(rm, "pl_rotate-ccw", menos, f1 && rem.foco[RZ_TRANSP] == 0, a);
    redondo(rp, pausado ? "pl_play-f" : "pl_pause-f", NULL, f1 && rem.foco[RZ_TRANSP] == 1, a);
    redondo(rM, "aj_rotate-cw", mais, f1 && rem.foco[RZ_TRANSP] == 2, a);
    alvo(rm, ptrRemFoco, ptrRemOk, RZ_TRANSP, 0);
    alvo(rp, ptrRemFoco, ptrRemOk, RZ_TRANSP, 1);
    alvo(rM, ptrRemFoco, ptrRemOk, RZ_TRANSP, 2);
    y += d + 56.0f; }
  // Duas colunas: as listas e os botoes de baixo vao para a direita.
  { float lx = duas ? colX2 : x, lw = duas ? colW2 : cw, ly = duas ? pad * 0.7f + 140.0f : y;
    static const char *ROT[4] = { "Legendas", "Áudio", "Fontes", "Velocidade" };
    static const char *IC[4] = { "pl_captions", "pl_audio-lines", "pl_layers", "aj_gauge" };
    int porLinha = lw >= 760.0f ? 4 : 2, i;
    float gap = 14.0f, bw = (lw - gap * (float)(porLinha - 1)) / (float)porLinha, bh = mobile ? 80.0f : 68.0f;
    for (i = 0; i < 4; i++) {
      GfxRect r = { lx + (bw + gap) * (float)(i % porLinha), ly + (bh + gap) * (float)(i / porLinha), bw, bh };
      pilula(r, rem.zona == RZ_LISTAS && rem.foco[RZ_LISTAS] == i && !rem.lista, 0, IC[i], i18n(ROT[i]), a, carregando);
      alvo(r, ptrRemFoco, ptrRemOk, RZ_LISTAS, i);
    }
    ly += (bh + gap) * (float)(4 / porLinha) + 26.0f;
    // Trazer de volta / Parar.
    { int lado = lw >= 760.0f;
      GfxRect b1 = lado ? (GfxRect){ lx, ly, (lw - gap) * 0.5f, bh } : (GfxRect){ lx, ly, lw, bh };
      GfxRect b2 = lado ? (GfxRect){ lx + (lw + gap) * 0.5f, ly, (lw - gap) * 0.5f, bh } : (GfxRect){ lx, ly + bh + gap, lw, bh };
      pilula(b1, rem.zona == RZ_FIM && rem.foco[RZ_FIM] == 0 && !rem.lista, 1, "aj_smartphone", i18n("Trazer de volta para o celular"), a, 0);
      pilula(b2, rem.zona == RZ_FIM && rem.foco[RZ_FIM] == 1 && !rem.lista, 0, "aj_x", i18n("Parar transmissão"), a, 0);
      alvo(b1, ptrRemFoco, ptrRemOk, RZ_FIM, 0);
      alvo(b2, ptrRemFoco, ptrRemOk, RZ_FIM, 1); } }
  if (rem.lista) remDesenharLista(W, H, agora, a);
}

// A pilula "Transmitindo para ..." (controle recolhido).
static void ptrChip(int a, int b) { (void)a; (void)b; remAbrir(); }
static void chipDesenhar(Uint32 agora) {
  float W = VW, H = VH, h = 64.0f, w, x, y;
  CastEstado e;
  char tv[CP_NOME_N], m[160];
  TxtLinha l;
  (void)agora;
  cast_remoto_estado(&e, tv, sizeof tv);
  snprintf(m, sizeof m, i18n("Transmitindo para %s"), tv);
  l = txt_linha_corta(TXT_G20B, m, TX, 255, fminf(W - 200.0f, 560.0f));
  w = (float)l.w + 40.0f + 36.0f + 24.0f;
  x = W - w - (celular() ? 20.0f : 48.0f);
  y = H - h - (celular() ? 28.0f : 40.0f);
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 0.07f, 0.08f, 0.10f, 0.95f);
  gfx_anel((GfxRect){ x, y, w, h }, 0.5f, 1.5f, AC_R, AC_G, AC_B, 0.8f);
  gfx_icone((GfxRect){ x + 20.0f, y + (h - 30.0f) * 0.5f, 30.0f, 30.0f }, "aj_cast", AC_R, AC_G, AC_B, 1.0f);
  txt_desenhar_alpha(l, x + 62.0f, y + (h - l.h) * 0.5f, 1.0f);
  alvo((GfxRect){ x, y, w, h }, NULL, ptrChip, 0, 0);
}

// ===================================================================================
// o roteador
// ===================================================================================
int castui_aberto(void) { return tvc.ativo || rem.aberto || fo.aberto; }

// O teclado que a FOLHA abriu (Digitar na TV, Conectar por IP) e dela: nem a
// ficha nem o player tem teclado, e sem isto ele ficava aberto e invisivel, com
// as teclas indo para a tela de tras.
int castui_teclado(void) { return (fo.digitando || fo.pedindoIp) && teclado_aberto(); }

int castui_evento(const SDL_Event *e) {
  if (!cast_disponivel()) return 0;
  if (castui_teclado()) { teclado_evento(e); return 1; }
  if (teclado_aberto()) return 0;
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  if (tvc.ativo) return tvcEvento(e);
  if (rem.aberto) return remEvento(e);
  if (fo.aberto) return foEvento(e);
  return 0;
}

void castui_atualizar(float dt, Uint32 agora) {
  CastEnvio env;
  double pos;
  CastPedido p;
  if (!cast_disponivel()) return;
  if (castui_teclado()) teclado_atualizar(dt, agora);
  tvPasso(agora);
  tvc.entra = aproximar(tvc.entra, tvc.ativo ? 1.0f : 0.0f, dt, 10.0f);
  // A folha: aceito pela TV = o celular para e vira o controle.
  // DIGITAR NA TV: o texto vai a cada mudanca; OK manda o final e fecha.
  if (fo.digitando) {
    if (teclado_aberto()) {
      const char *t = teclado_texto();
      if (strcmp(t, fo.digUlt)) { snprintf(fo.digUlt, sizeof fo.digUlt, "%s", t); cast_digitar_texto(t); }
      if (!fo.digAvisou && cast_digitar_campo() == 0) {
        fo.digAvisou = 1;
        ilha_avisar("cast", ILHA_INFO, "aj_keyboard", i18n("Nenhum campo de texto aberto na TV agora."), 3000u, 0);
      }
    } else {
      if (teclado_resultado() == TECLADO_PRONTO) cast_digitar_texto(teclado_texto());
      cast_digitar_fechar();
      fo.digitando = 0;
      memset(fo.digUlt, 0, sizeof fo.digUlt);
    }
  }
  if (fo.pedindoIp && !teclado_aberto()) {
    int r = teclado_resultado();
    fo.pedindoIp = 0;
    if (r == TECLADO_PRONTO) {
      snprintf(fo.ultimoIp, sizeof fo.ultimoIp, "%s", teclado_texto());
      if (cast_sondar_ip(fo.ultimoIp))
        ilha_avisar("cast", ILHA_INFO, "aj_cast", i18n("Procurando TV nesse IP…"), 2500u, 0);
      else
        ilha_avisar("cast", ILHA_ERRO, "aj_wifi-off", i18n("Endereço IP inválido."), 3000u, 0);
    }
  }
  if (fo.aberto && cast_envio(&env) == CEV_ENVIADO) {
    fo.aberto = 0;
    cast_descobrir(0);
    if (player_aberto()) player_pedir_saida();
    remAbrir();
  }
  fo.entra = aproximar(fo.entra, fo.aberto ? 1.0f : 0.0f, dt, 9.0f);
  // O controle: arrasto na barra (manda quando o dedo para), volta da TV.
  if (rem.irPend && agora - rem.irEm > 350u) { rem.irPend = 0; cast_remoto_cmd(CC_IR, 0, rem.irAlvo); }
  if (cast_remoto_trouxe(&pos, &p)) {
    p.pos = pos; p.exato = 0;
    rem.aberto = 0;
    app_cast_executar(&p);
    ilha_avisar("cast", ILHA_INFO, "aj_smartphone", i18n("De volta no celular."), 3500u, 0);
  } else if (rem.aberto && !cast_remoto_ativo()) {
    // A TV encerrou (Voltar la, app fechado, recusou).
    CastEstado e;
    cast_remoto_estado(&e, NULL, 0);
    rem.aberto = 0;
    ilha_avisar("cast", e.fase == CE_RECUSOU ? ILHA_ERRO : ILHA_INFO, "aj_cast",
                i18n(e.fase == CE_RECUSOU ? "A TV recusou." : "A transmissão terminou."), 4000u, 0);
  }
  rem.entra = aproximar(rem.entra, rem.aberto ? 1.0f : 0.0f, dt, 9.0f);
  rem.listaEntra = aproximar(rem.listaEntra, rem.lista ? 1.0f : 0.0f, dt, 12.0f);
}

void castui_desenhar(Uint32 agora) {
  float escAnt;
  if (!cast_disponivel()) return;
  if (!tvc.ativo && !rem.aberto && fo.entra <= 0.004f && !cast_remoto_ativo()) return;
  escAnt = gfx_escala();
  gfx_escala_sair(esc());
  if (rem.aberto) remDesenhar(agora);
  else {
    if (fo.aberto || fo.entra > 0.004f) foDesenhar(agora);
    else if (cast_remoto_ativo()) chipDesenhar(agora);
  }
  if (tvc.ativo) tvcDesenhar(agora);
  gfx_escala_sair(escAnt);
  if (castui_teclado()) teclado_desenhar(agora);
}
