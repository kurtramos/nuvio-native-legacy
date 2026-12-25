// Ver celbotao.h para o porque.
#include "celbotao.h"
#include "celular.h"
#include "text.h"
#include "anim.h"
#include "fusao.h"
#include "layout.h"
#include "ajustes.h"
#include "idioma.h"
#include "qr.h"
<<<<<<< 2a6f33c22
#ifdef NV_ANDROID
#include "cast.h"
#endif
||||||| 20df29935
=======
#include "logexport.h"
#include "logcloud.h"
#include "registro.h"
#include "dados.h"
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
<<<<<<< 2a6f33c22
||||||| 20df29935
=======
#include <unistd.h>
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a

// O CARTAO: 380 de largura cabe o QR de 248 com folga para o endereco numa
// linha em TXT_CAPTION ("192.168.100.200:65535/abcdefgh" mede ~330).
#define CB_W      400.0f
#define CB_PAD     30.0f
#define CB_QR     248.0f
#define CB_MOLDURA 12.0f
#define CB_VAO     14.0f   // entre o botao e o cartao

static int     dono, aberto;
// HOSPEDADO (celbotao.h): o dono desenha o QR dentro da propria superficie
// (celb_desenhar_em) e o cartao flutuante nao existe.
static int     embutido;
static float   animCartao;            // 0..1 (mola), entrando e saindo
static int     saindo, saiEst;        // o cartao flutuante apaga com o que mostrava ao fechar
static char    saiUrl[256];
static GfxRect ancora[CELB_N];        // ultimo botao desenhado de cada dono
static float   animBotao[CELB_N];
static int     focoBotao[CELB_N];     // o que o ultimo desenho pediu
static char    titulo[96];
static GfxRect cartao;
<<<<<<< 2a6f33c22
// DIGITAR NA TV pelo celular pareado: o campo aberto e o campo cujo botao foi
// desenhado agora ha pouco (vistoEm); o texto que chega vai para ele.
static Uint32  vistoEm[CELB_N];
static char    parTexto[2048];
static int     parDono;
||||||| 20df29935
=======
static char logSnapshot[128];
// SEND TO THE CLOUD (logcloud.h): the Download log card switches to it when
// the local address cannot be opened (OK) or on RIGHT; it shows the link.
static int  nuvem;
static char motivoLog[160];
static GLuint texQr;
// Cache key: any URL the QR can carry (local address or cloud link) fits whole,
// so a long link is generated and uploaded once, not every frame.
static char texQrDe[QR_MAX_BYTES + 1];
// ENDERECO FIXO DO DIAGNOSTICO (dono, 06/11/2026): o registro e aberto no
// navegador do COMPUTADOR, entao o endereco tem de ser o mesmo a cada abertura
// (favorito), em vez de um QR novo a cada vez. O token fica salvo na pasta de
// dados; a porta e CEL_RELATORIO_PORTA. O servidor so existe com o cartao
// aberto, como antes.
#define CB_TOKEN_DIAG "diag_lan_token.txt"
#define CB_TOKEN_DIGITAR "celular_lan_token.txt"
static void tokenDigitar(void) {
  char t[16] = "", *salvo = dados_ler(CB_TOKEN_DIGITAR);
  if (salvo) { snprintf(t, sizeof t, "%.8s", salvo); free(salvo); }
  if (strlen(t) != 8 && celular_gerar_token(t, sizeof t)) dados_gravar(CB_TOKEN_DIGITAR, t);
  celular_relatorio_fixo(t, CEL_DIGITAR_PORTA);
  memset(t, 0, sizeof t);
}
static void tokenDiagnostico(void) {
  char t[16] = "", *salvo = dados_ler(CB_TOKEN_DIAG);
  if (salvo) { snprintf(t, sizeof t, "%.8s", salvo); free(salvo); }
  if (strlen(t) != 8 && celular_gerar_token(t, sizeof t)) dados_gravar(CB_TOKEN_DIAG, t);
  celular_relatorio_fixo(t, CEL_RELATORIO_PORTA);
  memset(t, 0, sizeof t);
}
static void abrirServidor(void) {
  celular_fechar();
  if (logSnapshot[0]) { unlink(logSnapshot); logSnapshot[0] = 0; }
  if (dono == CELB_LOG) {
    tokenDiagnostico();
    motivoLog[0] = 0;
    if (logexport_create(registro_arquivo(), logSnapshot, sizeof logSnapshot)) {
      if (!celular_abrir_relatorio(logSnapshot)) snprintf(motivoLog, sizeof motivoLog, "%s", celular_motivo());
    } else { puts("[log-export] snapshot failed"); snprintf(motivoLog, sizeof motivoLog, "log snapshot failed"); }
  } else {
    tokenDigitar();
    celular_abrir_digitar(titulo);
  }
}
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a

<<<<<<< 2a6f33c22
// "Desligado" em Como o celular se conecta: sem botao nem cartao (os
// celulares pareados continuam podendo digitar, se ligado).
int celb_disponivel(void) { return celular_disponivel() && ajustes_cel_modo() != 2; }
||||||| 20df29935
int celb_disponivel(void) { return celular_disponivel(); }
=======
int celb_disponivel(void) { return celular_disponivel(); }
int celb_digitar_disponivel(void) {
#ifdef NV_DESKTOP_UI
  return 0;
#else
  return celb_disponivel();
#endif
}
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
int celb_aberto(void) { return aberto; }
int celb_dono(void) { return aberto ? dono : CELB_NENHUM; }
GfxRect celb_cartao_rect(void) { return aberto ? cartao : (GfxRect){ 0, 0, 0, 0 }; }

static void soltarQr(void) {
  if (texQr) glDeleteTextures(1, &texQr);
  texQr = 0; texQrDe[0] = 0;
}

void celb_atualizar(float dt) {
  int d;
  for (d = 1; d < CELB_N; d++) {
    float alvo = (focoBotao[d] || (aberto && dono == d)) ? 1.0f : 0.0f;
    animBotao[d] = ajustes_animacoes_reduzidas() ? alvo : anim_mola(animBotao[d], alvo, dt, NV_MOLA_FOCO);
    focoBotao[d] = 0;   // o proximo desenho repoe; botao que sumiu apaga
  }
<<<<<<< 2a6f33c22
#ifdef NV_ANDROID
  { Uint32 agora = SDL_GetTicks();
    int campo = 0;
    for (d = 1; d < CELB_N; d++)
      if (vistoEm[d] && agora - vistoEm[d] < 400u && (!campo || vistoEm[d] > vistoEm[campo])) campo = d;
    // O teclado em cartao fica por cima de tudo: com ele aberto o campo e o dele, mesmo que a
    // tela de baixo (Addons de musica, a busca) continue anunciando o dela.
    if (vistoEm[CELB_TECLADO] && agora - vistoEm[CELB_TECLADO] < 400u) campo = CELB_TECLADO;
    if (!ajustes_cel_pareados()) campo = 0;
    cast_tv_campo(campo);
    if (campo && cast_tv_texto(parTexto, sizeof parTexto)) parDono = campo;
    if (!campo && parDono) { memset(parTexto, 0, sizeof parTexto); parDono = 0; } }
#endif
  // A pagina do addon saiu da tela sem fechar: o endereco nao fica no ar.
  if (aberto && dono == CELB_ADDON && SDL_GetTicks() - vistoEm[CELB_ADDON] > 1500u) celb_fechar();
  if (!aberto) { animCartao = 0.0f; return; }
  animCartao = ajustes_animacoes_reduzidas() ? 1.0f : anim_mola(animCartao, 1.0f, dt, NV_MOLA_TELA);
||||||| 20df29935
  if (!aberto) { animCartao = 0.0f; return; }
  animCartao = ajustes_animacoes_reduzidas() ? 1.0f : anim_mola(animCartao, 1.0f, dt, NV_MOLA_TELA);
=======
  if (aberto && dono == CELB_LOG && !ajustes_diagnostics_qr()) celb_fechar();
  if (!aberto) {
    animCartao = saindo ? fusao_rampa(animCartao, 0.0f, dt, 160.0f) : 0.0f;
    if (saindo && animCartao <= 0.0f) { saindo = 0; soltarQr(); }
    return;
  }
  animCartao = fusao_mola(animCartao, 1.0f, dt, NV_MOLA_TELA);
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
}

void celb_botao(int d, GfxRect r, int focado, PonteiroFn focar, int a, int b, float alpha) {
  float ar, ag, ab, k, esc;
  GfxRect c;
  int t;
  if (d <= CELB_NENHUM || d >= CELB_N || !celb_disponivel()) return;
  // Guardado na tela REAL: o botao pode estar numa camada ampliada (Spotlight)
  // ou nao (Busca, teclado); o cartao converte para a dele (escala.h).
  { float e = gfx_escala(); ancora[d] = (GfxRect){ r.x * e, r.y * e, r.w * e, r.h * e }; }
  // A mola anda em celb_atualizar; com o cartao aberto o botao fica aceso.
  focoBotao[d] = focado;
  vistoEm[d] = SDL_GetTicks();
  k = animBotao[d];
  if (ponteiro_ativo()) ponteiro_alvo(r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f, focar, NULL, a, b);
  ajustes_acento(&ar, &ag, &ab);
  esc = 1.0f + 0.06f * k;
  c = (GfxRect){ r.x - r.w * (esc - 1.0f) * 0.5f, r.y - r.h * (esc - 1.0f) * 0.5f, r.w * esc, r.h * esc };
  // A MESMA FAMILIA DO FALAR (spotlight.c, busca.c, teclado.c): disco de
  // 0,2 de cinza em repouso, cheio na cor do realce no foco, com a mancha
  // difusa curta. Sem aro (ilha 2.0): o disco claro sobre a arte ja diz "botao".
  if (k > 0.01f)
    gfx_rect((GfxRect){ c.x - 12, c.y - 12, c.w + 24, c.h + 24 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
             ar, ag, ab, 0.30f * k * alpha);
  gfx_cor(c, 0.5f, anim_mistura(0.18f, ar, k), anim_mistura(0.185f, ag, k),
          anim_mistura(0.205f, ab, k), alpha);
  t = k > 0.5f ? ajustes_tinta_foco() : 224;
  gfx_icone((GfxRect){ c.x + c.w * 0.26f, c.y + c.h * 0.26f, c.w * 0.48f, c.h * 0.48f }, "aj_smartphone",
            t / 255.0f, t / 255.0f, t / 255.0f, alpha);
}

void celb_campo(int d) { if (d > CELB_NENHUM && d < CELB_N) vistoEm[d] = SDL_GetTicks(); }
void celb_campo_largar(int d) { if (d > CELB_NENHUM && d < CELB_N) vistoEm[d] = 0; }

int celb_abrir(int d, const char *t) {
<<<<<<< 2a6f33c22
  if (d <= CELB_NENHUM || d >= CELB_N || !celb_disponivel()) return 0;
||||||| 20df29935
  if (d <= CELB_NENHUM || d >= CELB_N || !celular_disponivel()) return 0;
=======
  if (d == CELB_LOG && !ajustes_diagnostics_qr()) return 0;
  if (d <= CELB_NENHUM || d >= CELB_N || !celular_disponivel()) return 0;
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
  snprintf(titulo, sizeof titulo, "%s", t ? t : "");
  dono = d;
  aberto = 1;
  embutido = saindo = 0;
  nuvem = 0; logcloud_esquecer();
  animCartao = 0.0f;
  // Sem rede o cartao abre assim mesmo e diz por que nao ha codigo: um OK que
  // nao faz nada pareceria botao quebrado.
  abrirServidor();
  printf("[celular] cartao aberto (dono %d)\n", d);
  return 1;
}

int celb_abrir_embutido(int d, const char *t) {
  if (!celb_abrir(d, t)) return 0;
  embutido = 1;
  return 1;
}
int celb_embutido(int d) { return aberto && embutido && dono == d; }

void celb_fechar(void) {
  if (!aberto) return;
  saindo = !embutido && dono != CELB_LOG && animCartao > 0.0f;
  saiEst = celular_estado();
  snprintf(saiUrl, sizeof saiUrl, "%s", celular_url());
  aberto = 0;
  embutido = 0;
  nuvem = 0; logcloud_esquecer();
  celular_fechar();
  if (!saindo) soltarQr();
  if (logSnapshot[0]) { unlink(logSnapshot); logSnapshot[0] = 0; }
}
void celb_fechar_dono(int d) { if (aberto && dono == d) celb_fechar(); }

int celb_pegar(int d, char *dst, size_t n) {
  // O celular pareado digitou: o texto vai para o campo aberto, com ou sem
  // cartao (o cartao do mesmo campo fecha: o texto ja chegou por outro caminho).
  if (parDono && parDono == d) {
    if (dst && n) snprintf(dst, n, "%s", parTexto);
    memset(parTexto, 0, sizeof parTexto);
    parDono = 0;
    if (aberto && dono == d) celb_fechar();
    return 1;
  }
  if (!aberto || dono != d) return 0;
  if (!celular_pegar(dst, n)) return 0;
  celb_fechar();
  return 1;
}

static void regerar(void) {
  if (aberto) abrirServidor();
}
// Fora do diagnostico, so troca um endereco perdido: o RECEBIDO (texto ja
// confirmado, a espera do dono pegar) nunca vira um QR novo.
static int regerarPerdido(void) {
  if (!aberto || !celular_reivindicar_regen()) return 0;
  abrirServidor();
  return 1;
}
static void fecharPonteiro(int a, int b) { (void)a; (void)b; celb_fechar(); }
static void regerarPonteiro(int a, int b) {
  (void)a; (void)b;
  if (dono == CELB_LOG) regerar(); else regerarPerdido();
}

int celb_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto) return 0;
  // Addons de musica: a pagina toda e do dono, Voltar sai dela (lmaddontela.c).
  if (embutido && dono == CELB_ADDON) return 0;
  if (embutido) {
    // HOSPEDADO: o QR e um pedaco da tela do dono, nao uma camada por cima —
    // so o Voltar e dele (fecha o QR, nao a tela); o resto segue para o dono,
    // que continua navegavel com o codigo a vista.
    if (e->type != SDL_KEYDOWN) return 0;
    k = e->key.keysym.sym;
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
        e->key.keysym.scancode == NV_SCANCODE_BACK) {
      celb_fechar();
      return 1;
    }
    return 0;
  }
  if (e->type == SDL_TEXTINPUT || e->type == SDL_TEXTEDITING) return 1;
  if (e->type == SDL_KEYUP) return 1;
  if (e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    celb_fechar();
    return 1;
  }
  if (dono == CELB_LOG && k == SDLK_RIGHT && !nuvem && !e->key.repeat) {
    nuvem = 1; logcloud_enviar();
    return 1;
  }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
    // OK com o codigo na tela nao faz nada: quem aperta OK ali esta
    // "confirmando", e fechar levaria o codigo embora antes do envio.
<<<<<<< 2a6f33c22
    // Codigo rapido: OK da um PIN novo (o endereco nao muda).
    if (celular_estado() != CEL_ESPERANDO || celular_modo_pin()) regerar();
||||||| 20df29935
    if (celular_estado() != CEL_ESPERANDO) regerar();
=======
    // DIAGNOSTICO: OK tira um registro novo no MESMO endereco (o navegador do
    // computador so recarrega a pagina).
    // Cloud: OK where the local address failed sends the log; OK after a
    // failed upload tries again; with the link on screen it does nothing.
    if (dono == CELB_LOG && nuvem) {
      if (logcloud_estado() == LOGCLOUD_FALHOU) logcloud_enviar();
      return 1;
    }
    if (dono == CELB_LOG && celular_estado() != CEL_ESPERANDO) { nuvem = 1; logcloud_enviar(); return 1; }
    if (dono == CELB_LOG) regerar(); else regerarPerdido();
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
    return 1;
  }
  return 1;
}

// --- desenho ------------------------------------------------------------------
// QR como TEXTURA (como login.c): a versao 3-4 tem ~1000 modulos, e um
// retangulo por modulo por quadro custaria mais que o cartao inteiro. NEAREST:
// modulo borrado e o jeito mais rapido de a camera nao ler.
// Textura do QR fora do ar: o proximo desenho refaz pelo endereco.
void celb_qr_soltar(void) {
  if (texQr) glDeleteTextures(1, &texQr);
  texQr = 0; texQrDe[0] = 0;
}
static int qrTextura(const char *u) {
  Qr q;
  int lado, x, y;
  unsigned char *px;
  if (!u || !u[0]) return 0;
  if (texQr && !strcmp(texQrDe, u)) return 1;
  if (!qr_gerar(&q, u)) return 0;
  lado = q.lado + 8; // Four white modules on every edge (ISO quiet zone).
  px = (unsigned char *)malloc((size_t)lado * lado * 3);
  if (!px) return 0;
  memset(px, 255, (size_t)lado * lado * 3);
  for (y = 0; y < q.lado; y++)
    for (x = 0; x < q.lado; x++)
      if (qr_modulo(&q, x, y)) {
        size_t i = ((size_t)(y + 4) * lado + (x + 4)) * 3;
        px[i] = px[i + 1] = px[i + 2] = 0;
      }
  if (!texQr) glGenTextures(1, &texQr);
  glBindTexture(GL_TEXTURE_2D, texQr);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lado, lado, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  free(px);
  snprintf(texQrDe, sizeof texQrDe, "%s", u);
  return 1;
}

// A moldura branca e o QR, com o canto de cima em (x, y): o MESMO desenho no
// cartao e hospedado na tela do dono.
static void qrDesenhar(const char *u, float x, float y, float a) {
  if (!qrTextura(u)) return;
  gfx_cor((GfxRect){ x, y, CB_QR + 2 * CB_MOLDURA, CB_QR + 2 * CB_MOLDURA }, 0.06f, 1.0f, 1.0f, 1.0f, a);
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x + CB_MOLDURA, y + CB_MOLDURA, CB_QR, CB_QR }, texQr, GFX_SNAP, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0, a);
}
// Para quem so quer mostrar um QR de endereco publico (biblioteca.c: link da
// lista), sem servidor nem token.
float celb_qr_lado(void) { return CB_QR + 2 * CB_MOLDURA; }
void  celb_qr_desenhar(const char *url, float x, float y, float a) { qrDesenhar(url, x, y, a); }
void celb_qr_desenhar_textura(const char *url, float x, float y, float lado, float a) {
  if (a <= 0 || !qrTextura(url)) return;
  gfx_tex_aspect_atual = 0;
  gfx_rect((GfxRect){ x, y, lado, lado }, texQr, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, a);
}
void celb_qr_desenhar_lado(const char *url, float x, float y, float lado, float a) {
  float m = lado * CB_MOLDURA / celb_qr_lado();
  if (!qrTextura(url)) return;
  gfx_cor((GfxRect){ x, y, lado, lado }, 0.06f, 1.0f, 1.0f, 1.0f, a);
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x + m, y + m, lado - 2 * m, lado - 2 * m }, texQr, GFX_SNAP, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0, a);
}
// A placa e o proprio simbolo: a textura ja traz a zona de silencio de 4
// modulos (qrTextura), sem a moldura extra de celb_qr_desenhar_lado.
void celb_qr_desenhar_placa(const char *url, float x, float y, float lado, float raio, float a) {
  if (!qrTextura(url)) return;
  // GFX_SNAP nao recorta cantos: a placa arredondada e o gfx_cor e a textura
  // (zona de silencio branca ja dentro dela) recua ate o canto caber no arco.
  float d = ceilf(raio * 0.3f);
  gfx_cor((GfxRect){ x, y, lado, lado }, raio / lado, 1.0f, 1.0f, 1.0f, a);
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x + d, y + d, lado - 2.0f * d, lado - 2.0f * d }, texQr, GFX_SNAP, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0, a);
}
void celb_desenhar_qr_em(int d, GfxRect r, float alpha) {
  if (!celb_embutido(d)) return;
  const char *u = celular_url();
  if (!u[0]) {
    txt_bloco(TXT_CAPTION2, i18n("Sem rede local. Conecte a TV ao Wi-Fi e aperte OK."),
              190, 190, 200, r.x, r.y, r.w, 26, alpha, 4);
    return;
  }
  if (!qrTextura(u)) return;
  gfx_tex_aspect_atual = 0;
  gfx_rect(r, texQr, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, alpha);
}
static const char *FRASE_QR = "Aponte a câmera do celular. Mesma rede Wi-Fi, vale por 5 minutos.";
static const char *msgSemQr(int est) {
  return est == CEL_RECEBIDO ? "Recebido"
       : est == CEL_FALHOU ? "Endereço bloqueado por tentativas erradas. Aperte OK para gerar outro."
       : est == CEL_EXPIROU ? "O endereço expirou. Aperte OK para gerar outro."
       : "Sem rede local. Conecte a TV ao Wi-Fi e aperte OK.";
}

// Altura do miolo, pela mesma conta que o desenho usa.
#define CB_TITULO_H   40.0f
#define CB_LINHA_H    26.0f
<<<<<<< 2a6f33c22

// O CARTAO 2.0 (dono, 22/12/2026, mockup "Type from phone upgrades" v3):
// VIDRO LIQUIDO na cor viva do app (ajustes_acento segue a arte da tela), QR
// maior (300) num ladrilho branco com margem larga e brilho na cor de realce,
// e a coluna da direita conforme o modo: CODIGO RAPIDO (endereco fixo + PIN
// em quatro ladrilhos) ou LINK DE USO UNICO (endereco + o tempo que resta).
#define CB2_W      780.0f
#define CB2_PAD     34.0f
#define CB2_QR     300.0f
#define CB2_MOLD    24.0f
#define CB2_LADO   (CB2_QR + 2 * CB2_MOLD)
#define CB2_CAB     54.0f
#define CB2_VAO     22.0f
static const char *FRASE_PIN = "Aponte a câmera para o código ou digite o endereço. Mesma rede Wi-Fi da TV. PIN novo a cada abertura; 5 PINs errados bloqueiam.";
static const char *FRASE_LINK = "Um endereço aleatório novo a cada vez. O mais privado: depois de um envio ele para de responder.";

// Quem esta pareado e pode digitar daqui (vazio: nenhum): um celular aceito
// no "Enviar para a TV" (papel 'c'), com "Digitar pelos celulares pareados"
// ligado e o servidor da transmissao no ar. So no Android.
#ifdef NV_ANDROID
static const char *celb_celular_pareado(void) {
  static char nome[CP_NOME_N];
  CpPar p[CP_PARES_MAX];
  int n;
  if (!ajustes_cel_pareados() || !cast_recebendo()) return "";
  n = cast_pares(p, CP_PARES_MAX);
  for (int i = 0; i < n; i++)
    if (p[i].papel == 'c' && p[i].nome[0]) { snprintf(nome, sizeof nome, "%s", p[i].nome); return nome; }
  return "";
}
#else
static const char *celb_celular_pareado(void) { return ""; }
#endif

||||||| 20df29935
=======
// DIAGNOSTICO (Baixar registro): the SAME QR card as "Digitar pelo celular"
// (and the fork's log card). The readable address under the QR stays the
// computer path: it does not change, so it can be a browser favorite.
static const char *FRASE_LOG = "Abra este endereço no navegador do computador, na mesma rede. Ele não muda: salve nos favoritos. OK atualiza o registro.";
static const char *FRASE_LOG_NUVEM = "Direita: enviar o registro para a nuvem.";
// The URL the log card shows as QR (local page, or the cloud link once ready);
// NULL when it shows a message instead.
static const char *urlLog(int temQr, char *nurl, int n) {
  if (!nuvem) return temQr ? celular_url() : NULL;
  if (logcloud_estado() != LOGCLOUD_PRONTO) return NULL;
  logcloud_url(nurl, n);
  return nurl[0] ? nurl : NULL;
}
static void textoLog(char *t, size_t n) {
  char m[128] = "";
  if (nuvem && logcloud_estado() == LOGCLOUD_FALHOU) {
    logcloud_motivo(m, sizeof m);
    snprintf(t, n, i18n("Não deu para enviar o registro (%s). OK tenta de novo."), m[0] ? m : "?");
  } else if (nuvem) snprintf(t, n, "%s", i18n("Enviando o registro para a nuvem…"));
  else snprintf(t, n, i18n("Não foi possível abrir o endereço local (%s). OK envia o registro para a nuvem."),
                motivoLog[0] ? motivoLog : "?");
}
// Lines under the QR; a = 0 only measures (the card height uses the same call).
static float frasesLog(float x, float y, float w, float a) {
  float h;
  if (nuvem)
    return txt_bloco(TXT_CAPTION2, i18n("Mande este link para quem pediu o registro. Ele expira em 72 horas."),
                     170, 174, 184, x, y, w, CB_LINHA_H, a * 0.9f, 3);
  h = txt_bloco(TXT_CAPTION2, i18n(FRASE_LOG), 170, 174, 184, x, y, w, CB_LINHA_H, a * 0.9f, 5);
  return h + txt_bloco(TXT_CAPTION2, i18n(FRASE_LOG_NUVEM), 170, 174, 184, x, y + h, w, CB_LINHA_H, a * 0.9f, 2);
}
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
static float alturaCartao(int temQr) {
<<<<<<< 2a6f33c22
  float h;
  if (!temQr) return CB2_PAD + CB2_CAB + 18.0f + 3 * CB_LINHA_H + CB2_PAD;
  h = CB2_PAD + CB2_CAB + CB2_VAO + CB2_LADO + CB2_VAO;
  h += txt_bloco(TXT_G18M, i18n(celular_modo_pin() ? FRASE_PIN : "Aponte a câmera do celular. Mesma rede Wi-Fi, vale por 5 minutos."),
                 0, 0, 0, 0, 0, CB2_W - 2 * CB2_PAD, 27.0f, 0.0f, 3);
  if (celb_celular_pareado()[0]) h += CB2_VAO + 84.0f;
  h += CB2_VAO + 30.0f + CB2_PAD;
  return h;
||||||| 20df29935
  if (!temQr) return CB_PAD + CB_TITULO_H + 16.0f + 3 * CB_LINHA_H + CB_PAD;
  return CB_PAD + CB_TITULO_H + 18.0f + CB_QR + 2 * CB_MOLDURA + 18.0f + 30.0f + 10.0f +
         3 * CB_LINHA_H + CB_PAD - 6.0f;
=======
  if (dono == CELB_LOG) {
    char nurl[256], t[512];
    if (urlLog(temQr, nurl, sizeof nurl))
      return CB_PAD + CB_TITULO_H + 18.0f + CB_QR + 2 * CB_MOLDURA + 18.0f + 30.0f + 10.0f +
             frasesLog(0, 0, CB_W - 2 * CB_PAD, 0.0f) + CB_PAD - 6.0f;
    textoLog(t, sizeof t);
    return CB_PAD + CB_TITULO_H + 16.0f +
           txt_bloco(TXT_BODY, t, 0, 0, 0, 0, 0, CB_W - 2 * CB_PAD, CB_LINHA_H + 6.0f, 0.0f, 6) + CB_PAD;
  }
  if (!temQr) return CB_PAD + CB_TITULO_H + 16.0f + 3 * CB_LINHA_H + CB_PAD;
  return CB_PAD + CB_TITULO_H + 18.0f + CB_QR + 2 * CB_MOLDURA + 18.0f + 30.0f + 10.0f +
         3 * CB_LINHA_H + CB_PAD - 6.0f;
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
}

static void celb_desenharCorpo_(void);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void celb_desenhar(void) {
  ESCALA_INI();
  celb_desenharCorpo_();
  ESCALA_FIM();
}

// Um rotulo-chave do controle ("OK", "Voltar") em vidro + o que ele faz.
static float dicaTecla(float x, float y, const char *tecla, const char *acao, float a) {
  TxtLinha tk = txt_linha(TXT_G16B, tecla, 245, 246, 248, 255), ta = txt_linha(TXT_G16B, acao, 185, 190, 201, 255);
  GfxRect r = { x, y, tk.w + 20.0f, 30.0f };
  gfx_cor(r, 0.3f, 1, 1, 1, 0.12f * a);
  txt_desenhar_alpha(tk, x + 10.0f, y + (30.0f - tk.h) * 0.5f, a);
  txt_desenhar_alpha(ta, x + r.w + 10.0f, y + (30.0f - ta.h) * 0.5f, a);
  return r.w + 10.0f + ta.w + 26.0f;
}

static void celb_desenharCorpo_(void) {
  float a, x, y, w, h, ar, ag, ab;
  GfxRect r;
<<<<<<< 2a6f33c22
  int est, temQr, pinModo;
  const char *u, *par;
  if (!aberto || embutido) return;   // hospedado: quem desenha e o dono
||||||| 20df29935
  int est, temQr;
  const char *u, *curta;
  if (!aberto || embutido) return;   // hospedado: quem desenha e o dono
=======
  int est, temQr;
  const char *u, *curta;
  if ((!aberto && !saindo) || embutido) return;   // hospedado: quem desenha e o dono
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
  a = anim_suave(animCartao);
  est = aberto ? celular_estado() : saiEst;
  u = aberto ? celular_url() : saiUrl;
  temQr = est == CEL_ESPERANDO && u[0];
  pinModo = celular_modo_pin();
  par = celb_celular_pareado();
  r = ancora[dono];
  { float e = gfx_escala_ui(); r.x /= e; r.y /= e; r.w /= e; r.h /= e; }
  w = CB2_W; h = alturaCartao(temQr);
  // ANCORADO NO BOTAO: abaixo dele, com a borda direita alinhada a dele; sem
  // espaco embaixo, em cima; nunca fora da tela.
  x = r.x + r.w - w;
  y = r.y + r.h + CB_VAO;
  if (y + h > NV_TELA_H - 24.0f) y = r.y - CB_VAO - h;
  if (y < 24.0f) y = 24.0f;
  if (x < 32.0f) x = 32.0f;
  if (x + w > NV_TELA_W - 32.0f) x = NV_TELA_W - 32.0f - w;
  // Sem botao desenhado (o convite de amigos da Home, o registro): no centro.
  if (dono == CELB_LOG || r.w <= 0.0f) { x = (NV_TELA_W - w) * 0.5f; y = fmaxf(24.0f, (NV_TELA_H - h) * 0.5f); }
  if (!anim_politica_reduzida) y += (1.0f - a) * -10.0f;
  cartao = (GfxRect){ x, y, w, h };

  // CAMADA: clique fora fecha, clique no cartao vencido gera outro codigo.
  if (aberto) ponteiro_camada();
  if (aberto && ponteiro_ativo()) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, fecharPonteiro, 0, 0);
    ponteiro_alvo(x, y, w, h, NULL, temQr && !pinModo ? NULL : regerarPonteiro, 0, 0);
  }
  ajustes_acento(&ar, &ag, &ab);
  // VIDRO LIQUIDO: sombra funda e macia, o material de vidro do app (cai para
  // o solido em GPU fraca, gfx_vidro_material decide), a luz da cor viva no
  // canto, o fio de luz no alto e o brilho interno da borda de cima.
  { const float raio = 34.0f / h;
    gfx_rect((GfxRect){ x - 24.0f, y - 6.0f, w + 48.0f, h + 52.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.5f * a);
    gfx_vidro_material(cartao, raio, GFX_VIDRO_DENS, a);
    gfx_luz_canto(cartao, raio, w * 0.2f, -h * 0.2f, w * 0.95f, ar, ag, ab, 0.16f * a);
    gfx_luz_canto(cartao, raio, w * 0.9f, h * 1.1f, w * 0.7f, ar, ag, ab, 0.07f * a);
    gfx_cor((GfxRect){ x + w * 0.08f, y, w * 0.84f, 1.5f }, 0.5f, 1, 1, 1, 0.45f * a);
    gfx_cor((GfxRect){ x + 1, y + 1, w - 2, 2.0f }, 0.5f, 1, 1, 1, 0.10f * a); }

<<<<<<< 2a6f33c22
  // Cabecalho: o icone num ladrilho na cor viva, o titulo, o selo do modo.
  { float cy = y + CB2_PAD;
    GfxRect ic = { x + CB2_PAD, cy, CB2_CAB, CB2_CAB };
    const char *selo = pinModo ? i18n("CÓDIGO RÁPIDO") : i18n("LINK DE USO ÚNICO");
    TxtLinha ts = txt_linha(TXT_G14B, selo, pinModo ? (int)(ar * 255) : 255, pinModo ? (int)(ag * 255) : 212,
                            pinModo ? (int)(ab * 255) : 138, 255);
    float sw = ts.w + 28.0f;
    TxtLinha t = txt_linha_corta(TXT_G30B, i18n("Digitar pelo celular"), 245, 248, 255, 255, w - 2 * CB2_PAD - CB2_CAB - 20.0f - sw - 16.0f);
    gfx_cor(ic, 0.3f, ar, ag, ab, 0.18f * a);
    gfx_cor((GfxRect){ ic.x + 8, ic.y, ic.w - 16, 1.0f }, 0.5f, 1, 1, 1, 0.3f * a);
    gfx_icone((GfxRect){ ic.x + 14, ic.y + 14, 26, 26 }, "aj_smartphone", ar, ag, ab, a);
    txt_desenhar_alpha(t, ic.x + ic.w + 18.0f, cy + (CB2_CAB - t.h) * 0.5f, a);
    if (temQr || est == CEL_EXPIROU) {
      GfxRect sr = { x + w - CB2_PAD - sw, cy + (CB2_CAB - 34.0f) * 0.5f, sw, 34.0f };
      gfx_cor(sr, 0.5f, pinModo ? 1.0f : 1.0f, pinModo ? 1.0f : 0.75f, pinModo ? 1.0f : 0.31f, (pinModo ? 0.08f : 0.12f) * a);
      txt_desenhar_alpha(ts, sr.x + 14.0f, sr.y + (34.0f - ts.h) * 0.5f, a);
    } }
  y += CB2_PAD + CB2_CAB;
||||||| 20df29935
  { TxtLinha t = txt_linha_corta(TXT_CALLOUT, i18n("Digitar pelo celular"), 245, 248, 255, 255,
                                 w - 2 * CB_PAD - 40.0f);
    float ty = y + CB_PAD + (CB_TITULO_H - t.h) * 0.5f;
    gfx_icone((GfxRect){ x + CB_PAD, y + CB_PAD + (CB_TITULO_H - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_smartphone",
              ar, ag, ab, a);
    txt_desenhar_alpha(t, x + CB_PAD + 40.0f, ty, a); }
  y += CB_PAD + CB_TITULO_H;
=======
  { TxtLinha t = txt_linha_corta(TXT_CALLOUT, i18n(dono == CELB_LOG ? "Baixar registro" : "Digitar pelo celular"), 245, 248, 255, 255,
                                 w - 2 * CB_PAD - 40.0f);
    float ty = y + CB_PAD + (CB_TITULO_H - t.h) * 0.5f;
    gfx_icone((GfxRect){ x + CB_PAD, y + CB_PAD + (CB_TITULO_H - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_smartphone",
              ar, ag, ab, a);
    txt_desenhar_alpha(t, x + CB_PAD + 40.0f, ty, a); }
  y += CB_PAD + CB_TITULO_H;
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a

<<<<<<< 2a6f33c22
  if (!temQr) {
    const char *m = (est == CEL_FALHOU && pinModo) ? "Bloqueado: PINs errados demais. Aperte OK para um PIN novo." : msgSemQr(est);
    txt_bloco(TXT_BODY, i18n(m), 200, 204, 212, x + CB2_PAD, y + 18.0f, w - 2 * CB2_PAD, CB_LINHA_H + 6.0f, a, 3);
||||||| 20df29935
  if (!temQr) {
    txt_bloco(TXT_BODY, i18n(msgSemQr(est)), 200, 204, 212, x + CB_PAD, y + 16.0f, w - 2 * CB_PAD, CB_LINHA_H + 6.0f, a, 3);
=======
  if (dono == CELB_LOG) {
    char nurl[256], t[512];
    const char *q = urlLog(temQr, nurl, sizeof nurl);
    if (!q) {
      textoLog(t, sizeof t);
      txt_bloco(TXT_BODY, t, 200, 204, 212, x + CB_PAD, y + 16.0f, w - 2 * CB_PAD, CB_LINHA_H + 6.0f, a, 6);
      return;
    }
    u = q;
  } else if (!temQr) {
    txt_bloco(TXT_BODY, i18n(msgSemQr(est)), 200, 204, 212, x + CB_PAD, y + 16.0f, w - 2 * CB_PAD, CB_LINHA_H + 6.0f, a, 3);
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
    return;
  }
<<<<<<< 2a6f33c22
  y += CB2_VAO;
  // O QR num ladrilho branco com margem larga e o brilho da cor viva embaixo.
  { float qx = x + CB2_PAD;
    gfx_rect((GfxRect){ qx - 18.0f, y + 6.0f, CB2_LADO + 36.0f, CB2_LADO + 30.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
             ar, ag, ab, 0.42f * a);
    gfx_cor((GfxRect){ qx - 6.0f, y - 6.0f, CB2_LADO + 12.0f, CB2_LADO + 12.0f }, 30.0f / (CB2_LADO + 12.0f), 1, 1, 1, 0.08f * a);
    qrTextura(u);
    gfx_cor((GfxRect){ qx, y, CB2_LADO, CB2_LADO }, 24.0f / CB2_LADO, 1, 1, 1, a);
    if (texQr) {
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ qx + CB2_MOLD, y + CB2_MOLD, CB2_QR, CB2_QR }, texQr, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, a);
    } }
  // A coluna da direita.
  { float cx = x + CB2_PAD + CB2_LADO + 30.0f, cw = x + w - CB2_PAD - cx, cy;
    const char *end = celular_endereco();
    if (pinModo) {
      const char *pin = celular_pin();
      const char *nome = celular_endereco_nome();
      float blocoH = 16.0f + 6.0f + 34.0f + 6.0f + 22.0f + 24.0f + 16.0f + 10.0f + 82.0f + (nome[0] ? 30.0f : 0.0f);
      cy = y + (CB2_LADO - blocoH) * 0.5f;
      { TxtLinha t = txt_linha_corta(TXT_G14B, i18n("ABRA NO CELULAR"), 185, 190, 201, 255, cw); txt_desenhar_alpha(t, cx, cy, a); cy += 22.0f; }
      { TxtLinha t = txt_linha_corta(TXT_G28B, end, 245, 246, 248, 255, cw); txt_desenhar_alpha(t, cx, cy, a); cy += 40.0f; }
      if (nome[0]) { TxtLinha t = txt_linha_cru(TXT_G20B, nome, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255); txt_desenhar_alpha(t, cx, cy, a); cy += 30.0f; }
      { TxtLinha t = txt_linha_corta(TXT_G18M, i18n("o mesmo endereço sempre"), 185, 190, 201, 255, cw); txt_desenhar_alpha(t, cx, cy, a); cy += 46.0f; }
      { TxtLinha t = txt_linha_corta(TXT_G14B, i18n("DEPOIS DIGITE ESTE PIN"), 185, 190, 201, 255, cw); txt_desenhar_alpha(t, cx, cy, a); cy += 26.0f; }
      for (int i = 0; i < 4 && pin[i]; i++) {
        char d[2] = { pin[i], 0 };
        GfxRect q = { cx + i * 76.0f, cy, 66.0f, 82.0f };
        TxtLinha td = txt_linha(TXT_G52B, d, 255, 255, 255, 255);
        gfx_cor(q, 18.0f / q.h, 1, 1, 1, 0.10f * a);
        gfx_cor((GfxRect){ q.x + 8, q.y, q.w - 16, 1.0f }, 0.5f, 1, 1, 1, 0.35f * a);
        gfx_cor((GfxRect){ q.x + 10, q.y + q.h - 4.0f, q.w - 20, 3.0f }, 0.5f, ar, ag, ab, a);
        txt_desenhar_alpha(td, q.x + (q.w - td.w) * 0.5f, q.y + (q.h - td.h) * 0.5f, a);
      }
    } else {
      int seg = celular_segundos_restantes();
      char resta[64];
      float bh;
      snprintf(resta, sizeof resta, i18n("%d:%02d restantes · vale uma vez"), seg / 60, seg % 60);
      bh = 22.0f + txt_bloco(TXT_G22M, u + (strncmp(u, "http://", 7) ? 0 : 7), 0, 0, 0, 0, 0, cw, 30.0f, 0.0f, 3) + 18.0f + 44.0f + 18.0f +
           txt_bloco(TXT_G18M, i18n(FRASE_LINK), 0, 0, 0, 0, 0, cw, 26.0f, 0.0f, 4);
      cy = y + (CB2_LADO - bh) * 0.5f;
      { TxtLinha t = txt_linha_corta(TXT_G14B, i18n("OU DIGITE ESTE ENDEREÇO"), 185, 190, 201, 255, cw); txt_desenhar_alpha(t, cx, cy, a); cy += 22.0f; }
      cy += txt_bloco(TXT_G22M, u + (strncmp(u, "http://", 7) ? 0 : 7), 245, 246, 248, cx, cy, cw, 30.0f, a, 3) + 18.0f;
      { TxtLinha t = txt_linha_corta(TXT_G18M, resta, 255, 230, 190, 255, cw - 28.0f);
        gfx_cor((GfxRect){ cx, cy, t.w + 28.0f, 44.0f }, 0.35f, 1, 1, 1, 0.08f * a);
        txt_desenhar_alpha(t, cx + 14.0f, cy + (44.0f - t.h) * 0.5f, a); cy += 44.0f + 18.0f; }
      txt_bloco(TXT_G18M, i18n(FRASE_LINK), 185, 190, 201, cx, cy, cw, 26.0f, a * 0.95f, 4);
    } }
  y += CB2_LADO + CB2_VAO;
  y += txt_bloco(TXT_G18M, i18n(pinModo ? FRASE_PIN : "Aponte a câmera do celular. Mesma rede Wi-Fi, vale por 5 minutos."),
                 195, 200, 210, x + CB2_PAD, y, w - 2 * CB2_PAD, 27.0f, a, 3);
  // O celular pareado: o caminho mais curto (o ponto vivo respira na cor viva).
  if (par[0]) {
    GfxRect pr = { x + CB2_PAD, y + CB2_VAO, w - 2 * CB2_PAD, 84.0f };
    char nome[160];
    float pulso = ajustes_animacoes_reduzidas() ? 1.0f : 0.6f + 0.4f * (0.5f + 0.5f * sinf((float)SDL_GetTicks() / 420.0f));
    snprintf(nome, sizeof nome, i18n("%s está pareado"), par);
    gfx_cor(pr, 22.0f / pr.h, 1, 1, 1, 0.07f * a);
    gfx_cor((GfxRect){ pr.x + 12, pr.y, pr.w - 24, 1.0f }, 0.5f, 1, 1, 1, 0.22f * a);
    gfx_rect((GfxRect){ pr.x + 10.0f, pr.y + 26.0f, 32.0f, 32.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab, 0.6f * pulso * a);
    gfx_cor((GfxRect){ pr.x + 20.0f, pr.y + 36.0f, 12.0f, 12.0f }, 0.5f, ar, ag, ab, pulso * a);
    { TxtLinha t1 = txt_linha_corta(TXT_G20B, nome, 245, 246, 248, 255, pr.w - 110.0f);
      TxtLinha t2 = txt_linha_corta(TXT_G16B, i18n("Abra o Nuvio Legacy+ nele e toque no teclado: o que você digitar aparece aqui."), 185, 190, 201, 255, pr.w - 110.0f);
      txt_desenhar_alpha(t1, pr.x + 50.0f, pr.y + 14.0f, a);
      txt_desenhar_alpha(t2, pr.x + 50.0f, pr.y + 48.0f, a); }
    gfx_icone((GfxRect){ pr.x + pr.w - 48.0f, pr.y + 26.0f, 32.0f, 32.0f }, "aj_keyboard", ar, ag, ab, a);
    y += CB2_VAO + 84.0f;
  }
  y += CB2_VAO;
  { float dx = x + CB2_PAD;
    if (pinModo) dx += dicaTecla(dx, y, "OK", i18n("Novo PIN"), a);
    dicaTecla(dx, y, i18n("Voltar"), i18n("Fechar"), a); }
||||||| 20df29935
  y += 18.0f;
  qrDesenhar(u, x + (w - CB_QR) * 0.5f - CB_MOLDURA, y, a);
  y += CB_QR + 2 * CB_MOLDURA + 18.0f;
  // ENDERECO CURTO, para quem nao tem camera: sem "http://" (o navegador do
  // celular completa sozinho), centrado.
  curta = !strncmp(u, "http://", 7) ? u + 7 : u;
  { TxtLinha t = txt_linha_corta(TXT_CAPTION, curta, 232, 236, 244, 255, w - 2 * CB_PAD);
    txt_desenhar_alpha(t, x + (w - t.w) * 0.5f, y, a); }
  y += 30.0f + 10.0f;
  txt_bloco(TXT_CAPTION2, i18n(FRASE_QR), 170, 174, 184, x + CB_PAD, y, w - 2 * CB_PAD, CB_LINHA_H, a * 0.9f, 3);
=======
  y += 18.0f;
  qrDesenhar(u, x + (w - CB_QR) * 0.5f - CB_MOLDURA, y, a);
  y += CB_QR + 2 * CB_MOLDURA + 18.0f;
  // ENDERECO CURTO, para quem nao tem camera: sem "http://" (o navegador do
  // celular completa sozinho), centrado.
  curta = !strncmp(u, "http://", 7) ? u + 7 : !strncmp(u, "https://", 8) ? u + 8 : u;
  { TxtLinha t = txt_linha_corta(TXT_CAPTION, curta, 232, 236, 244, 255, w - 2 * CB_PAD);
    txt_desenhar_alpha(t, x + (w - t.w) * 0.5f, y, a); }
  y += 30.0f + 10.0f;
  if (dono == CELB_LOG) { frasesLog(x + CB_PAD, y, w - 2 * CB_PAD, a); return; }
  txt_bloco(TXT_CAPTION2, i18n(FRASE_QR), 170, 174, 184, x + CB_PAD, y, w - 2 * CB_PAD, CB_LINHA_H, a * 0.9f, 3);
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
}

static const char *fraseEmb(void) { return celular_modo_pin() ? FRASE_PIN : FRASE_QR; }

// --- hospedado: o mesmo QR, dentro da superficie do dono ----------------------
// TRES ARRANJOS, do mais largo ao mais apertado. O QR nunca encolhe: 248 px e
// o tamanho medido para a camera a 3 m, e e o que o cartao usa.
//   LADO    QR a esquerda, a frase a direita, o endereco embaixo (coluna larga)
//   PILHA   QR, endereco, frase
//   CURTO   QR e endereco (quando nem a pilha cabe na altura que o dono tem)
// O endereco fica sempre numa linha propria, da largura toda: e a saida de
// quem nao tem camera, e cortado nao serve para nada.
#define CB_E_QR     (CB_QR + 2 * CB_MOLDURA)
#define CB_E_VAO    22.0f
#define CB_E_LADO_MIN 230.0f   // largura minima da frase ao lado do QR
#define CB_E_URL_H  (14.0f + 30.0f)
enum { CB_E_MSG = 0, CB_E_LADO, CB_E_PILHA, CB_E_CURTO };
static int embArranjo(float w, float hMax, float *h) {
  int est = celular_estado();
  float frase;
  if (!(est == CEL_ESPERANDO && celular_url()[0])) {
    *h = txt_bloco(TXT_BODY, i18n(msgSemQr(est)), 0, 0, 0, 0, 0, w, CB_LINHA_H + 6.0f, 0.0f, 3);
    return CB_E_MSG;
  }
  if (w >= CB_E_QR + CB_E_VAO + CB_E_LADO_MIN) { *h = CB_E_QR + CB_E_URL_H; return CB_E_LADO; }
  frase = txt_bloco(TXT_CAPTION2, i18n(fraseEmb()), 0, 0, 0, 0, 0, w, CB_LINHA_H, 0.0f, 3);
  *h = CB_E_QR + CB_E_URL_H + 8.0f + frase;
  if (*h <= hMax) return CB_E_PILHA;
  *h = CB_E_QR + CB_E_URL_H;
  return CB_E_CURTO;
}
float celb_embutido_altura(int d, float w, float hMax) {
  float h = 0.0f;
  if (!celb_embutido(d)) return 0.0f;
  embArranjo(w, hMax, &h);
  return h;
}
void celb_desenhar_em(int d, GfxRect r, float alpha) { celb_desenhar_em_aviso(d, r, alpha, NULL); }
int celb_sem_qr(int d) {
  int e = celular_estado();
  return celb_embutido(d) && (e == CEL_EXPIROU || e == CEL_FALHOU || e == CEL_PARADO);
}
// O mesmo estado sem a instrucao de OK: para quando o OK do foco atual faz
// outra coisa (o rodape, outro cartao).
const char *celb_aviso_curto(int d) {
  int e = celular_estado();
  if (!celb_embutido(d) || e == CEL_ESPERANDO) return NULL;
  return e == CEL_RECEBIDO ? "Recebido" : e == CEL_FALHOU ? "Endereço bloqueado por tentativas erradas."
       : e == CEL_EXPIROU ? "O endereço expirou." : "Sem rede local.";
}
int celb_regerar(int d) {
  if (!celb_embutido(d) || !regerarPerdido()) return 0;
  return celular_estado() == CEL_ESPERANDO;
}
void celb_desenhar_em_aviso(int d, GfxRect r, float alpha, const char *aviso) {
  float a, h, y = r.y;
  int arr;
  const char *u, *curta;
  if (!celb_embutido(d)) return;
  a = anim_suave(animCartao) * alpha;
  arr = embArranjo(r.w, r.h, &h);
  cartao = (GfxRect){ r.x, r.y, r.w, h };
  if (arr == CB_E_MSG) {
    // Vencido, bloqueado ou sem rede: o clique na frase gera outro, como o OK.
    if (ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, h, NULL, regerarPonteiro, 0, 0);
    txt_bloco(TXT_BODY, i18n(aviso ? aviso : msgSemQr(celular_estado())), 200, 204, 212, r.x, y, r.w, CB_LINHA_H + 6.0f, a, 3);
    return;
  }
  u = celular_url();
  qrDesenhar(u, r.x, y, a);
  if (arr == CB_E_LADO) {
    float tx = r.x + CB_E_QR + CB_E_VAO, tw = r.w - CB_E_QR - CB_E_VAO;
    float fh = txt_bloco(TXT_CAPTION2, i18n(fraseEmb()), 0, 0, 0, 0, 0, tw, CB_LINHA_H, 0.0f, 5);
    txt_bloco(TXT_CAPTION2, i18n(fraseEmb()), 170, 174, 184, tx, y + (CB_E_QR - fh) * 0.5f, tw, CB_LINHA_H, a * 0.9f, 5);
  }
  y += CB_E_QR + 14.0f;
  curta = !strncmp(u, "http://", 7) ? u + 7 : u;
  // Codigo rapido: o endereco e o PIN na mesma linha ("192.168.5.249:8090 · PIN 4827").
  { char lin[128];
    if (celular_modo_pin()) snprintf(lin, sizeof lin, "%s  \xc2\xb7  PIN %s", celular_endereco(), celular_pin());
    else snprintf(lin, sizeof lin, "%s", curta);
    TxtLinha t = txt_linha_corta(TXT_CAPTION, lin, 232, 236, 244, 255, r.w);
    txt_desenhar_alpha(t, r.x, y, a); }
  y += 30.0f + 8.0f;
  if (arr == CB_E_PILHA)
    txt_bloco(TXT_CAPTION2, i18n(fraseEmb()), 170, 174, 184, r.x, y, r.w, CB_LINHA_H, a * 0.9f, 3);
}
