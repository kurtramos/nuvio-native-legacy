// AS CENAS DO LEGACY+ (auditoria das previas, 22/12; docs/settings-demos-audit.md).
//
// Cada opcao do Legacy+ que caia numa cena generica (os cartoes V1/V2 do Studio
// para tudo da LegacyMusic, as ondas do Enviar para a TV para o Digitar pelo
// celular, o mesmo placar para todas as linhas da Arena, a grade do Guia para o
// mini player e o LegaSync) ganha aqui a sua: o que a opcao muda, animado, no
// mesmo quadro de 640 x 360 do kit (ajcena.inc) e com as mesmas regras:
// - interruptor LIGADO = o efeito em laco; DESLIGADO = parado, sem o efeito;
// - lista de valores = o desenho do valor ATUAL, com o rotulo dele no selo do
//   canto de cima (textoValor, ja traduzido);
// - animacoes reduzidas: ajc_fase/ajc_onda/ajc_passo ja devolvem o estado
//   final, e o que gira usa ajc_t() (parado em 0).
// Tambem as cenas do capitulo Legacy+ do Guia de uso e do cartao de novidades
// (ajustes_cena_legacy, em ajustes.h). Incluido por ajustes_ux_cenas.inc, antes
// do despacho.

// --- apoio ---------------------------------------------------------------------------
// O valor atual (arredondado pela mola da linha) dentro de 0..n-1.
static int ajclV(int op, int n) {
  int v = (int)(ajcValor(op) + 0.5f);
  return v < 0 ? 0 : v >= n ? n - 1 : v;
}
// O rotulo do valor atual num selo no acento, no canto de cima (cortado com
// reticencias se for longo).
static void ajclRotulo(const char *s, float x, float y) {
  const float px = 13.0f, h = px * 1.9f;
  TxtEstilo e = ajEstiloPx(px * C.s, 1);
  TxtLinha l;
  float w;
  int ti = ajTinta();
  if ((int)e < 0 || !s || !s[0]) return;
  w = ajcLargura(s, px, 1) + px * 1.4f;
  if (w > 340) w = 340;
  ajc_acento_ret(x, y, w, h, h * 0.5f, 1);
  l = txt_linha_corta(e, s, ti, ti, ti, 255, (w - px * 1.4f) * C.s);
  txt_desenhar_alpha(l, ajc_x(x + px * 0.7f), ajc_y(y) + (h * C.s - l.h) * 0.5f, C.a);
}
static void ajclValorSelo(int op) { ajclRotulo(textoValor(op), 20, 12); }
// Um nivel de som "vivo" (0..1) para ponteiros e barras; parado em ~0.5.
static float ajclNivel(float semente) {
  float t = ajc_t();
  return 0.5f + 0.32f * sinf(t * 6.1f + semente) * sinf(t * 2.3f + semente * 1.7f);
}
// O fundo das cenas de musica: a luz rosa da LegacyMusic.
static void ajclFundoMusica(void) {
  float k = ajc_onda(3.0f);
  ajc_luz(0, 0, 640, 360, 0, 420, 140, 320, 0.96f, 0.25f, 0.45f, 0.10f + 0.04f * k);
}
// Um aro fino (sem preenchimento).
static void ajclAro(float cx, float cy, float d, float r, float g, float b, float a) {
  gfx_anel(ajc_r(cx - d * 0.5f, cy - d * 0.5f, d, d), 0.5f, 1.2f, r, g, b, a * C.a);
}

// --- pecas de aparelho ---------------------------------------------------------------
// Disco de vinil girando: sulcos, selo na cor do matiz e um reflexo que da a volta.
static void ajclDisco(float cx, float cy, float d, int matiz, float a) {
  float r, g, b, rot = ajc_t() * 2.2f;
  int i;
  ajc_bolinha(cx, cy, d, 0.045f, 0.045f, 0.055f, a);
  for (i = 1; i <= 4; i++) ajclAro(cx, cy, d * (0.94f - i * 0.12f), 1, 1, 1, 0.09f * a);
  ajc_matiz(matiz, &r, &g, &b);
  ajc_bolinha(cx, cy, d * 0.34f, r, g, b, a);
  ajc_bolinha(cx, cy, d * 0.05f, 0.92f, 0.92f, 0.92f, a);
  ajc_bolinha(cx + cosf(rot) * d * 0.31f, cy + sinf(rot) * d * 0.31f, d * 0.06f, 1, 1, 1, 0.30f * a);
  ajc_bolinha(cx + cosf(rot) * d * 0.10f, cy + sinf(rot) * d * 0.10f, d * 0.04f, 1, 1, 1, 0.45f * a);
}
// Braco do toca-discos: do pivo (px, py) ate a agulha (ax, ay), em contas.
static void ajclBraco(float px, float py, float ax, float ay, float a) {
  int i;
  ajc_bolinha(px, py, 34, 0.55f, 0.57f, 0.62f, a);
  ajc_bolinha(px, py, 16, 0.25f, 0.26f, 0.29f, a);
  for (i = 0; i <= 10; i++) {
    float f = i / 10.0f;
    ajc_bolinha(px + (ax - px) * f, py + (ay - py) * f, 7, 0.78f, 0.80f, 0.84f, a);
  }
  ajc_ret(ax - 9, ay - 6, 18, 14, 3, 0.70f, 0.72f, 0.76f, a);
}
// Carretel: o aro de metal, a fita enrolada (dPack, segue o progresso), o cubo
// e tres raios que giram.
static void ajclCarretel(float cx, float cy, float d, float dPack, float a) {
  float rot = ajc_t() * 3.0f;
  int k;
  ajc_bolinha(cx, cy, d, 0.62f, 0.64f, 0.68f, 0.28f * a);
  ajclAro(cx, cy, d, 1, 1, 1, 0.35f * a);
  ajc_bolinha(cx, cy, dPack, 0.26f, 0.17f, 0.11f, a);
  ajclAro(cx, cy, dPack, 0.45f, 0.30f, 0.20f, 0.6f * a);
  ajc_bolinha(cx, cy, d * 0.30f, 0.86f, 0.87f, 0.89f, a);
  for (k = 0; k < 3; k++) {
    float ang = rot + k * 2.0944f;
    ajc_bolinha(cx + cosf(ang) * d * 0.09f, cy + sinf(ang) * d * 0.09f, d * 0.07f, 0.20f, 0.20f, 0.22f, a);
  }
}
// VU: o mostrador creme, a escala (vermelha no fim) e o ponteiro que anda com o som.
static void ajclVu(float x, float y, float w, float h, float semente, float a) {
  float nv = ajclNivel(semente), nx;
  int i;
  ajc_ret(x, y, w, h, 6, 0.93f, 0.87f, 0.68f, 0.92f * a);
  for (i = 0; i < 7; i++) {
    int verm = i >= 5;
    ajc_ret(x + 10 + i * (w - 20) / 6.0f - 1, y + 7, 2, 7, 1, verm ? 0.80f : 0.18f, 0.16f, 0.14f, a);
  }
  nx = x + 10 + (w - 20) * nv;
  ajc_ret(nx - 1.5f, y + 9, 3, h - 14, 1.5f, 0.15f, 0.12f, 0.10f, a);
  ajc_ret(x + w * 0.5f - 7, y + h - 8, 14, 6, 3, 0.25f, 0.22f, 0.20f, a);
}
// As teclas do aparelho: a de tocar no acento, afundada.
static void ajclTeclas(float x, float y, int n, float a) {
  int i;
  for (i = 0; i < n; i++) {
    if (i == 1) ajc_acento_ret(x + i * 52, y + 3, 44, 26, 5, a);
    else ajc_ret(x + i * 52, y, 44, 26, 5, 0.70f, 0.72f, 0.76f, 0.85f * a);
  }
}

// As quatro maquinas do visual Hardware (Toca-fitas, Gravador de rolo,
// Toca-discos, Radio portatil), na area 0..640 x 46..346.
static void ajclMaquina(int m, float a) {
  float p = ajc_fase(9.0f);   // o progresso da musica: a fita passa de um rolo para o outro
  if (m == 0) {   // toca-fitas: a janela com a fita, dois VUs e as teclas
    ajc_ret(40, 52, 560, 284, 18, 0.20f, 0.21f, 0.23f, a);
    ajc_ret(40, 52, 560, 284, 18, 1, 1, 1, 0.05f * a);
    ajc_ret(66, 76, 300, 160, 12, 0.05f, 0.05f, 0.06f, a);
    ajc_ret(84, 92, 264, 128, 10, 0.13f, 0.13f, 0.15f, a);
    ajc_ret(100, 100, 232, 30, 5, 0.85f, 0.80f, 0.66f, 0.9f * a);
    ajclCarretel(162, 170, 62, 34 + 26 * (1 - p), a);
    ajclCarretel(270, 170, 62, 34 + 26 * p, a);
    ajclVu(392, 80, 180, 64, 0.0f, a);
    ajclVu(392, 156, 180, 64, 1.3f, a);
    ajclTeclas(84, 268, 5, a);
    ajc_ret(392, 268, 180, 26, 6, 0.05f, 0.07f, 0.06f, a);
    ajcTexto("Hi-Res", 13, 1, 404, 273, 0.9f * a);
  } else if (m == 1) {   // gravador de rolo: dois rolos grandes, a cabeca e os VUs
    ajc_ret(60, 52, 520, 284, 18, 0.62f, 0.63f, 0.66f, 0.30f * a);
    ajclCarretel(196, 140, 160, 60 + 90 * (1 - p), a);
    ajclCarretel(444, 140, 160, 60 + 90 * p, a);
    ajc_ret(196, 216, 248, 3, 1.5f, 0.30f, 0.20f, 0.13f, a);
    ajc_ret(296, 206, 48, 24, 5, 0.85f, 0.86f, 0.88f, a);
    ajclVu(150, 248, 160, 56, 0.4f, a);
    ajclVu(330, 248, 160, 56, 2.1f, a);
  } else if (m == 2) {   // toca-discos: o prato girando, o braco na faixa e a velocidade
    float ag = 0.08f * p;   // a agulha anda para o centro
    ajc_ret(60, 52, 520, 284, 18, 0.27f, 0.19f, 0.14f, a);
    ajc_ret(60, 52, 520, 284, 18, 1, 1, 1, 0.05f * a);
    ajc_bolinha(250, 194, 250, 0.55f, 0.56f, 0.60f, 0.55f * a);
    ajclDisco(250, 194, 236, 5, a);
    ajclBraco(486, 96, 352 - 60 * ag * 10.0f, 172 + 10 * ag * 10.0f, a);
    ajcSelo("33", 470, 270, 13, 1, a);
    ajcSelo("45", 520, 270, 13, 0, a);
  } else {   // radio portatil: a alca, os dois alto-falantes pulsando e a fita no meio
    float b1 = ajclNivel(0.7f), b2 = ajclNivel(2.4f);
    ajc_ret(170, 54, 300, 14, 7, 0.62f, 0.64f, 0.68f, a);
    ajc_ret(170, 54, 14, 46, 6, 0.62f, 0.64f, 0.68f, a);
    ajc_ret(456, 54, 14, 46, 6, 0.62f, 0.64f, 0.68f, a);
    ajc_ret(40, 96, 560, 236, 24, 0.17f, 0.18f, 0.21f, a);
    ajc_ret(40, 96, 560, 236, 24, 1, 1, 1, 0.05f * a);
    ajc_bolinha(142, 222, 170, 0.08f, 0.08f, 0.09f, a);
    ajc_bolinha(142, 222, 92 + 14 * b1, 0.24f, 0.25f, 0.28f, a);
    ajc_bolinha(142, 222, 30, 0.60f, 0.62f, 0.66f, a);
    ajc_bolinha(498, 222, 170, 0.08f, 0.08f, 0.09f, a);
    ajc_bolinha(498, 222, 92 + 14 * b2, 0.24f, 0.25f, 0.28f, a);
    ajc_bolinha(498, 222, 30, 0.60f, 0.62f, 0.66f, a);
    ajc_ret(246, 120, 148, 92, 10, 0.06f, 0.06f, 0.07f, a);
    ajclCarretel(290, 166, 40, 22 + 14 * (1 - p), a);
    ajclCarretel(350, 166, 40, 22 + 14 * p, a);
    ajc_ret(246, 226, 148, 26, 6, 0.05f, 0.07f, 0.06f, a);
    ajc_acento_ret(254, 236, 132 * (0.3f + 0.6f * b1), 6, 3, a);
    ajclTeclas(246, 266, 3, a * 0.9f);
  }
}

// Os cinco visuais do Tocando agora (Padrao, Vinil, Poster, Fita, Hardware).
static void ajclSkin(int s) {
  float p = ajc_fase(9.0f);
  ajclFundoMusica();
  if (s == 0) {   // Padrao: capa, titulo, progresso e os botoes
    ajc_cartaz(64, 74, 200, 200, 5, 1);
    ajc_ret(296, 104, 220, 14, 6, 1, 1, 1, 0.9f);
    ajc_barra(296, 132, 150, 0.45f);
    ajc_progresso(296, 186, 290, p, 1);
    ajc_ladrilho("aj_skip-back", 340, 246, 46, 0, 1);
    ajc_play(410, 246, 58, 1);
    ajc_ladrilho("aj_skip-forward", 480, 246, 46, 0, 1);
  } else if (s == 1) {   // Vinil: o disco gira e o braco desce na faixa
    ajc_cartaz(48, 96, 180, 180, 5, 0.85f);
    ajclDisco(270, 196, 260, 5, 1);
    ajclBraco(452, 80, 362, 178, 1);
    ajc_ret(470, 236, 130, 12, 6, 1, 1, 1, 0.85f);
    ajc_barra(470, 258, 96, 0.45f);
    ajc_progresso(470, 290, 130, p, 1);
  } else if (s == 2) {   // Poster: a capa inteira e a letra palavra por palavra
    static const float W[5] = { 96, 64, 120, 80, 104 };
    int i, k = (int)(ajc_fase(3.0f) * 6.0f);
    float x = 70;
    ajc_cartaz(0, 46, 640, 314, 5, 1);
    ajc_veu(0, 160, 640, 200, 0, 0.85f);
    for (i = 0; i < 5; i++) {
      if (i < k || ajc_reduzido()) ajc_ret(x, 250, W[i], 18, 9, 1, 1, 1, 0.95f);
      else ajc_ret(x, 250, W[i], 18, 9, 1, 1, 1, 0.28f);
      if (i == k && !ajc_reduzido()) ajc_acento_ret(x, 250, W[i], 18, 9, 0.9f);
      x += W[i] + 14;
    }
    ajc_ret(70, 286, 380, 10, 5, 1, 1, 1, 0.22f);
    ajc_progresso(70, 326, 500, p, 1);
  } else if (s == 3) {   // Fita: a fita cassete com a capa no meio; a fita passa de um rolo para o outro
    ajc_ret(84, 64, 472, 236, 20, 0.15f, 0.16f, 0.18f, 1);
    ajc_ret(84, 64, 472, 236, 20, 1, 1, 1, 0.05f);
    ajc_cartaz(250, 82, 140, 70, 5, 1);
    ajclCarretel(190, 206, 116, 58 + 50 * (1 - p), 1);
    ajclCarretel(450, 206, 116, 58 + 50 * p, 1);
    ajc_ret(190, 264, 260, 3, 1.5f, 0.30f, 0.20f, 0.13f, 1);
    ajc_ret(300, 252, 40, 20, 4, 0.85f, 0.86f, 0.88f, 1);
    ajc_ret(150, 316, 340, 14, 7, 1, 1, 1, 0.85f);
  } else {   // Hardware: a maquina escolhida
    ajclMaquina(ajclV(AJ_LM_MAQUINA, 4), 1);
  }
}

// --- LegacyMusic ---------------------------------------------------------------------
// A letra: tres linhas de palavras (barras); `estilo` 0 Classico, 1 Subir e
// brilhar, 2 Palavra que salta. A linha cantada anda de uma em uma.
static void ajclLetra(int estilo, float x0, float y0, float esc, float trad) {
  static const float W[3][4] = { { 92, 60, 110, 70 }, { 70, 120, 56, 96 }, { 104, 66, 84, 58 } };
  int lin = ajc_passo(2.6f, 3), i, j;
  float tt = ajc_passo_t(2.6f);
  for (i = 0; i < 3; i++) {
    int ativa = i == lin;
    float y = y0 + i * 70 * esc, x = x0, h = 16 * esc;
    if (ativa && estilo == 1) {   // sobe e brilha
      y -= 10 * esc * tt;
      ajc_luz(x0 - 30, y - 30, 460 * esc, 76 * esc, 20, 220 * esc, 38 * esc, 200 * esc, C.ar, C.ag, C.ab, 0.30f * tt);
    }
    for (j = 0; j < 4; j++) {
      float w = W[i][j] * esc, yy = y, al = ativa ? 0.95f : 0.30f;
      if (ativa && estilo == 2) {   // a palavra cantada salta
        int pal = (int)(ajc_fase(2.6f / 4.0f) * 4.0f) % 4;
        if (ajc_reduzido()) pal = 3;
        if (j == pal) yy -= 9 * esc;
        if (j > pal) al = 0.5f;
      }
      ajc_ret(x, yy, w, h, h * 0.5f, 1, 1, 1, al);
      if (ativa && estilo == 0) ajc_acento_ret(x, yy + h + 4 * esc, w, 3 * esc, 1.5f, 0.85f);
      if (trad > 0.01f) ajc_ret(x, y + h + 12 * esc, w * 0.85f, 9 * esc, 4.5f * esc, C.ar, C.ag, C.ab, (ativa ? 0.8f : 0.35f) * trad);
      x += w + 14 * esc;
    }
  }
}
static void ajclEstiloLetra(int op) {
  ajclFundoMusica();
  ajc_cartaz(40, 70, 150, 150, 5, 1);
  ajc_progresso(40, 244, 150, ajc_fase(9.0f), 1);
  ajclLetra(ajclV(op, 3), 230, 92, 1.0f, 0.0f);
  ajclValorSelo(op);
}
static void ajclTraduzir(int op) {
  float lig = ajcLig(op);
  ajclFundoMusica();
  ajc_cartaz(40, 70, 150, 150, 5, 1);
  ajc_ladrilho("aj_languages", 115, 270, 52, lig > 0.5f, 1);
  ajclLetra(0, 230, 76, 1.0f, lig);
}
// Trocar: com a chave ligada a traducao (no acento) fica grande e a original pequena.
static void ajclTrocar(int op) {
  float lig = ajcLig(op), hO = 22 - 12 * lig, hT = 10 + 12 * lig;
  float yO = 120 + 54 * lig, yT = 168 - 48 * lig;
  ajclFundoMusica();
  ajc_cartaz(40, 70, 150, 150, 5, 1);
  ajc_ret(230, yO, 260, hO, hO * 0.5f, 1, 1, 1, 0.95f - 0.4f * lig);
  ajc_ret(230 + 274, yO, 90, hO, hO * 0.5f, 1, 1, 1, 0.95f - 0.4f * lig);
  ajc_ret(230, yT, 230, hT, hT * 0.5f, C.ar, C.ag, C.ab, 0.55f + 0.4f * lig);
  ajc_ret(230 + 244, yT, 110, hT, hT * 0.5f, C.ar, C.ag, C.ab, 0.55f + 0.4f * lig);
  ajc_icone("aj_arrow-up-down", 200, 150, 22, 0.5f + 0.5f * lig);
}
static void ajclRomanizar(int op) {
  float lig = ajcLig(op);
  ajclFundoMusica();
  ajc_ladrilho("aj_languages", 110, 150, 64, lig > 0.5f, 1);
  ajcTexto("Люблю тебя", 30, 1, 180, 112, 1);
  ajc_ret(180, 162, 300 * lig, 2, 1, C.ar, C.ag, C.ab, 0.8f * lig);
  ajcTexto("Lyublyu tebya", 22, 0, 180, 176, 0.85f * lig);
  ajc_barra(180, 250, 260, 0.3f);
  ajc_barra(180, 270, 180, 0.2f);
}
static void ajclCoresCapa(int op) {
  float lig = ajcLig(op), r1, g1, b1, r2, g2, b2, r3, g3, b3, k = ajc_onda(4.0f);
  ajc_matiz(5, &r1, &g1, &b1); ajc_matiz(3, &r2, &g2, &b2); ajc_matiz(2, &r3, &g3, &b3);
  ajc_luz(0, 0, 640, 360, 0, 160 + 60 * k, 120, 340, r1, g1, b1, 0.55f * lig);
  ajc_luz(0, 0, 640, 360, 0, 520 - 60 * k, 300, 300, r2, g2, b2, 0.45f * lig);
  ajc_luz(0, 0, 640, 360, 0, 560, 40, 240, r3, g3, b3, 0.35f * lig);
  ajc_cartaz(70, 70, 200, 200, 5, 1);
  ajc_bolinha(300, 110, 28, r1, g1, b1, lig);
  ajc_bolinha(300, 150, 28, r2, g2, b2, lig);
  ajc_bolinha(300, 190, 28, r3, g3, b3, lig);
  ajc_ret(340, 110, 200, 14, 7, 1, 1, 1, 0.9f);
  ajc_barra(340, 138, 140, 0.45f);
  ajc_ret(340, 200, 240, 5, 2.5f, 1, 1, 1, 0.18f);
  ajc_ret(340, 200, 240 * ajc_fase(9.0f), 5, 2.5f, lig > 0.5f ? r1 + 0.3f : C.ar, lig > 0.5f ? g1 + 0.3f : C.ag,
          lig > 0.5f ? b1 + 0.3f : C.ab, 1);
}
// Familiar (o que voce ja curte) ou Descoberta (artistas novos): a fila que entra.
static void ajclAutoplay(int op) {
  int v = ajclV(op, 2), i;
  float f = ajc_fase(4.0f);
  ajclFundoMusica();
  ajc_ladrilho(v ? "aj_compass" : "aj_library", 110, 170, 96, 1, 1);
  for (i = 0; i < 4; i++) {
    float y = 70 + i * 62, ent = ajc_reduzido() ? 1.0f : anim_clamp((f - i * 0.12f) / 0.2f, 0, 1);
    float x = 220 + (1 - ent) * 60;
    ajc_neutro(x, y, 370, 52, 12, ent);
    ajc_cartaz(x + 8, y + 6, 40, 40, v ? i + 2 : 5, ent);
    ajc_barra(x + 60, y + 14, 150 - i * 12, 0.8f * ent);
    ajc_barra(x + 60, y + 30, 90, 0.35f * ent);
    ajc_icone(v ? "aj_sparkles" : "aj_heart", x + 340, y + 26, 20, 0.85f * ent);
  }
  ajclValorSelo(op);
}
// O som: velocidade, timer, radio no fim, equalizador e reforco.
static void ajclVelocidade(int op, int n, const float *vel) {
  int v = ajclV(op, n);
  float sp = vel[v], p = ajc_reduzido() ? 0.5f : fmodf(ajc_t() * 0.10f * sp, 1.0f);
  ajclFundoMusica();
  ajc_cartaz(60, 80, 170, 170, 5, 1);
  ajc_icone(sp < 0.99f ? "aj_turtle" : sp > 1.01f ? "aj_fast-forward" : "aj_play", 320, 140, 40, 0.9f);
  ajc_progresso(270, 200, 320, p, 1);
  ajc_bolinha(270 + 320 * p, 202, 16, 1, 1, 1, 1);
  ajclValorSelo(op);
}
static void ajclTimer(int op) {
  int v = ajclV(op, 6);
  float f = ajc_fase(6.0f);
  ajclFundoMusica();
  ajc_anel(320, 176, 92, v ? 1.0f - f : 0.0f, 1);
  ajc_icone("aj_moon", 320, 176, 64, v ? 0.95f : 0.35f);
  if (v && f > 0.92f) ajc_ret(0, 0, 640, 360, 0, 0, 0, 0, 0.5f);
  ajclValorSelo(op);
}
static void ajclRadioFim(int op) {
  float lig = ajcLig(op), f = ajc_fase(6.0f), fim = f > 0.6f ? 1.0f : 0.0f;
  int i;
  ajclFundoMusica();
  for (i = 0; i < 3; i++) ajc_cartaz(60 + i * 120, 90, 100, 100, i + 3, 1);
  ajc_progresso(60, 214, 340, fim > 0.5f ? 1.0f : f / 0.6f, 1);
  if (lig > 0.5f) {   // a fila acabou: o radio continua com parecidas
    ajc_vidro(430, 74, 150, 132, 16, fim);
    ajc_ladrilho("aj_radio", 505, 126, 60, 1, fim);
    ajc_barra(460, 178, 90, 0.6f * fim);
  } else if (fim > 0.5f) {
    ajc_ladrilho("aj_pause", 505, 140, 60, 0, 1);
  }
}
static void ajclEq(int op) {
  int i;
  float k = ajc_onda(4.0f);
  ajclFundoMusica();
  ajc_vidro(40, 52, 560, 270, 20, 1);
  for (i = 0; i < 10; i++) {
    float x = 82 + i * 52, g = sinf(i * 0.62f + 0.4f) * 0.55f + 0.25f * (k - 0.5f) * (i < 3 ? 1 : -0.4f);
    float ky = 186 - g * 90;
    ajc_ret(x - 3, 82, 6, 208, 3, 1, 1, 1, 0.15f);
    ajc_ret(x - 3, ky < 186 ? ky : 186, 6, fabsf(186 - ky), 3, C.ar, C.ag, C.ab, 0.7f);
    ajc_bolinha(x, ky, 20, 1, 1, 1, 1);
  }
  ajc_ret(60, 185, 520, 2, 1, 1, 1, 1, 0.2f);
  ajclValorSelo(op);
}
// Os addons de musica: a musica pergunta a cada lugar, de cima para baixo, e
// toca do primeiro que tem. Os nomes sao os da propria pessoa (sem addon
// nenhum, "Primeiro addon" e "Segundo addon"). Oito segundos por volta.
// O disco na velocidade escolhida: a marca do selo da uma volta no tempo de verdade.
static void ajclGiro(void) {
  float v = lmaddontela_giro_volta(), g = 6.2831853f * ajc_fase(v), cx = 320, cy = 158;
  int i;
  ajclFundoMusica();
  ajc_ret(cx - 120, cy - 120, 240, 240, 120, 0.045f, 0.047f, 0.055f, 1);
  for (i = 0; i < 4; i++) ajc_anel(cx, cy, 108 - i * 15.0f, 1, 0.12f);
  ajc_anel(cx, cy, 130, fminf(1.0f, 1.0f / v), 1);
  ajc_acento_ret(cx - 46, cy - 46, 92, 92, 46, 0.95f);
  ajc_ret(cx - 5 + 31 * sinf(g), cy - 5 - 31 * cosf(g), 10, 10, 5, 1, 1, 1, 0.95f);
  ajc_ret(cx - 5, cy - 5, 10, 10, 5, 0.05f, 0.05f, 0.07f, 1);
  ajclRotulo(lmaddontela_giro_nome(), 20, 12);
}
// The living cover: the still one small at the side, the big one moving the way that is chosen.
static void ajclCapaViva(void) {
  const LmVisual *v = lmvisual();
  float t = ajc_fase(8.0f) * 6.2831853f, f = v->capaViva == 0 ? 0.0f : v->capaViva == 1 ? 0.7f : 1.2f, r, g, b;
  float dx = v->capaModo == 0 ? 10.0f * f * sinf(t) : 0.0f, dy = v->capaModo == 0 ? 7.0f * f * cosf(t) : 0.0f;
  ajclFundoMusica();
  ajc_cartaz(70, 118, 100, 100, 2, 0.75f);
  ajc_icone("aj_chevron-right", 208, 168, 26, 0.6f);
  ajc_cartaz(250, 48, 230, 230, 2, 1);
  ajc_acento(&r, &g, &b);
  ajc_luz(250, 48, 230, 230, 0, 365 + dx * 6, 150 + dy * 6, 120, r, g, b, 0.45f);
  if (f > 0.0f && v->capaModo == 1) for (int i = 0; i < 6; i++) ajc_ret(268 + 10.0f * f * sinf(t * 2 + (float)i), 82 + 32.0f * (float)i, 180, 3, 1.5f, 1, 1, 1, 0.30f);
  if (f > 0.0f && v->capaModo == 2) ajc_luz(250, 48, 230, 230, 0, 365 + 115 * sinf(t), 90, 90, 1, 1, 1, 0.45f);
  if (f > 0.0f && v->capaModo == 3) for (int i = 0; i < 14; i++) { float k = ajc_fase(8.0f) + (float)i * 0.37f; k -= (float)(int)k; ajc_bolinha(262 + (float)((i * 67) % 206), 268 - 206 * k, 3.0f + (float)(i % 3), 1, 0.95f, 0.8f, 0.9f * sinf(k * 3.14159f)); }
  ajclRotulo(lmaddontela_capa_nome(), 20, 12);
}
static void ajclAddons(void) {
  LmaVista v[LMA_TODAS];
  const char *nome[3] = { "", "", "YouTube Music" }, *st;
  int n = lmaddon_lista(v, LMA_TODAS), i, k = 0;
  float f = ajc_fase(8.0f);
  for (i = 0; i < n && k < 2; i++) if (v[i].ligado) nome[k++] = v[i].nome;
  if (k < 1) nome[0] = i18n("Primeiro addon");
  if (k < 2) nome[1] = i18n("Segundo addon");
  ajclFundoMusica();
  ajc_cartaz(36, 84, 150, 150, 5, 1);
  ajc_icone("aj_music", 111, 159, 58, 0.85f);
  ajcTexto("Harbor at Dusk", 19, 1, 36, 248, 1);
  ajcTexto("Paper Coast", 16, 0, 36, 274, 0.7f);
  for (i = 0; i < 3; i++) {
    float y = 66 + i * 80, al = 1;
    int acesa = i == 1 && f >= 0.50f, pede = (i == 0 && f >= 0.09f && f < 0.24f) || (i == 1 && f >= 0.33f && f < 0.50f);
    st = "";
    if (pede) st = i18n("Perguntando…");
    else if (i == 0 && f >= 0.24f) { st = i18n("Não tem esta música"); al = 0.6f; }
    else if (acesa) st = i18n("Tem. Toca daqui");
    else if (i == 2 && f >= 0.56f) { st = i18n("Desta vez não precisou"); al = 0.6f; }
    if (acesa) ajc_acento_ret(212, y, 396, 68, 18, 0.24f);
    ajc_vidro(212, y, 396, 68, 18, al);
    if (pede || acesa) ajc_foco(212, y, 396, 68, 18, pede ? 0.45f + 0.35f * ajc_onda(1.2f) : 1);
    lmaddon_ladrilho(ajc_r(224, y + 12, 44, 44), i == 2 ? NULL : nome[i], C.a * al);
    ajcTextoCorta(nome[i], 18, 1, 284, y + (st[0] ? 11 : 23), acesa ? 250 : 308, al);
    if (st[0]) ajcTextoCorta(st, 15, 0, 284, y + 36, acesa ? 250 : 308, 0.75f * al);
    if (acesa) {
      int b;
      for (b = 0; b < 4; b++) {
        float h = 8 + 24 * ajclNivel(b * 1.9f);
        ajc_acento_ret(556 + b * 9, y + 34 - h * 0.5f, 5, h, 2.5f, 1);
      }
    }
  }
}
static void ajclReforco(int op) {
  int v = ajclV(op, 4), i;
  float t = ajc_t();
  ajclFundoMusica();
  ajc_ret(84, 112, 472, 2, 1, 1, 1, 1, 0.25f);   // o volume de antes
  for (i = 0; i < 10; i++) {
    float h = (40.0f + 70.0f * (0.5f + 0.5f * sinf(t * 7.0f + i * 0.7f))) * (0.75f + 0.15f * v);
    if (h > 210) h = 210;
    if (i >= 3 && i <= 6) ajc_acento_ret(92 + i * 46, 300 - h, 28, h, 8, 0.95f);
    else ajc_ret(92 + i * 46, 300 - h, 28, h, 8, 0.95f, 0.35f, 0.55f, 0.68f);
  }
  ajc_icone(v ? "aj_volume-2" : "aj_volume-1", 590, 300, 30, 0.9f);
  ajclValorSelo(op);
}

// --- Digitar pelo celular -------------------------------------------------------------
// QR de mentira: o azulejo branco, os tres quadrados de canto e os modulos.
static void ajclQr(float x, float y, float s, float a) {
  int i, j, n = 11;
  float m = (s - 16) / n;
  ajc_ret(x, y, s, s, 8, 1, 1, 1, a);
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++) {
      int canto = (i < 3 && j < 3) || (i < 3 && j >= n - 3) || (i >= n - 3 && j < 3);
      if (canto || ((i * 7 + j * 13 + i * j) % 3) == 0)
        ajc_ret(x + 8 + j * m, y + 8 + i * m, m - 1, m - 1, 1, 0.06f, 0.06f, 0.08f, a * (canto ? 1.0f : 0.85f));
    }
}
// O celular: moldura, tela e o campo onde o texto aparece letra a letra.
static void ajclCelular(float x, float y, float w, float h, const char *texto, float a) {
  char b[16];
  int n = ajc_reduzido() ? 99 : (int)(ajc_fase(4.0f) * 6.0f);
  ajc_ret(x, y, w, h, 18, 0.05f, 0.05f, 0.06f, a);
  gfx_anel(ajc_r(x, y, w, h), 18.0f / h, 1.5f, 1, 1, 1, 0.25f * a * C.a);
  ajc_ret(x + 8, y + 14, w - 16, h - 28, 10, 0.14f, 0.16f, 0.22f, a);
  ajc_ret(x + 16, y + 36, w - 32, 26, 8, 1, 1, 1, 0.92f * a);
  if (texto) {
    snprintf(b, sizeof b, "%.*s", n < 0 ? 0 : n, texto);
    ajTextoVivo(b, ajc_px(14), 1, ajc_x(x + 24), ajc_y(y + 41), 20, 22, 28, a * C.a);
  }
  { int i, j;   // o teclado
    for (i = 0; i < 3; i++) for (j = 0; j < 5; j++)
      ajc_ret(x + 14 + j * (w - 28) / 5.0f, y + h - 92 + i * 24, (w - 28) / 5.0f - 4, 19, 4, 1, 1, 1, 0.22f * a); }
}
static void ajclCelModo(int op) {
  int v = ajclV(op, 3), i;
  float f = ajc_fase(6.0f);
  ajc_tv(30, 50, 410, 232, 1);
  ajc_ret(36, 56, 398, 220, 9, 0.06f, 0.065f, 0.08f, 1);
  ajc_vidro(50, 70, 370, 192, 16, 1);
  if (v == 2) {   // desligado: nada de QR nem endereco, so o teclado da TV
    ajclQr(70, 96, 140, 0.15f);
    ajc_ladrilho("aj_x", 140, 166, 52, 0, 1);
    for (i = 0; i < 3; i++) ajc_ret(240, 110 + i * 34, 160, 24, 6, 1, 1, 1, 0.12f);
  } else {
    ajclQr(70, 96, 140, 1);
    if (v == 0) {   // codigo rapido: o mesmo endereco e um PIN novo de 4 digitos
      static const char *PIN[4] = { "4", "8", "2", "1" };
      ajcTexto("nuvio.local:8090", 15, 1, 232, 104, 0.95f);
      for (i = 0; i < 4; i++) {
        ajc_neutro(232 + i * 44, 140, 36, 44, 8, 1);
        ajcTexto(PIN[i], 22, 1, 243 + i * 44, 148, 1);
      }
      ajc_ladrilho("aj_lock", 300, 222, 36, 1, 1);
    } else {   // link de uso unico: endereco aleatorio e o tempo correndo
      ajcTexto("192.168.1.20:41873", 15, 1, 232, 104, 0.95f);
      ajc_barra(232, 134, 130, 0.4f);
      ajc_anel(300, 200, 40, 1.0f - f, 1);
      ajc_icone("aj_clock", 300, 200, 26, 0.9f);
    }
  }
  ajclCelular(476, 64, 132, 236, v == 2 ? NULL : "Duna", v == 2 ? 0.35f : 1);
  if (v != 2) for (i = 0; i < 3; i++) {   // o texto viajando do celular para a TV
    float pp = fmodf(f * 2.0f + i * 0.33f, 1.0f);
    ajc_acento_ret(466 - pp * 40, 170 - 10 * pp, 6, 14 + 14 * pp, 3, sinf(pp * 3.14159f));
  }
  ajclValorSelo(op);
}
static void ajclCelPareados(int op) {
  float lig = ajcLig(op), f = ajc_fase(3.0f);
  int i;
  ajclCelular(40, 64, 132, 236, lig > 0.5f ? "Duna" : NULL, 1);
  ajc_ladrilho("aj_link", 106, 40, 30, lig > 0.5f, 1);
  for (i = 0; i < 3; i++) {
    float p = fmodf(f + i * 0.33f, 1.0f);
    ajc_acento_ret(196 + p * 100, 180 - 14 * p, 8, 20 + 26 * p, 4, sinf(p * 3.14159f) * lig);
  }
  ajc_tv(320, 70, 290, 180, 1);
  ajc_ret(326, 76, 278, 168, 8, 0.06f, 0.065f, 0.08f, 1);
  ajc_ret(346, 100, 238, 36, 10, 1, 1, 1, 0.14f);
  ajc_icone("aj_search", 366, 118, 18, 0.8f);
  if (lig > 0.5f) {
    char b[8];
    int n = ajc_reduzido() ? 4 : (int)(ajc_fase(4.0f) * 6.0f);
    snprintf(b, sizeof b, "%.*s", n > 4 ? 4 : n, "Duna");
    ajcTextoVivo(b, 16, 1, 384, 109, 1);
  } else {
    ajclQr(430, 150, 80, 0.8f);
  }
  for (i = 0; i < 3; i++) ajc_cartaz(346 + i * 82, 150, 70, 84, i + 1, lig > 0.5f ? 1 : 0.2f);
}
static void ajclCelPorta(int op) {
  const char *pre = "nuvio.local:";
  float w = ajcLargura(pre, 26, 1);
  ajc_tv(60, 60, 520, 210, 1);
  ajc_ret(66, 66, 508, 198, 9, 0.06f, 0.065f, 0.08f, 1);
  ajc_ladrilho("aj_wifi", 120, 130, 56, 0, 1);
  ajcTexto(pre, 26, 1, 170, 114, 0.9f);
  ajc_acento_ret(166 + w, 108, ajcLargura(textoValor(op), 26, 1) + 12, 44, 10, 1);
  ajcTextoTinta(textoValor(op), 26, 1, 172 + w, 114, 1);
  ajc_barra(170, 180, 260, 0.35f);
  ajc_barra(170, 200, 180, 0.2f);
  ajclCelular(500, 160, 100, 180, NULL, 0.9f);
}

// --- Legacy Arena ----------------------------------------------------------------------
// Escudo: o circulo na cor do time e a inicial.
static void ajclEscudo(float cx, float cy, float d, int cor, float a) {
  static const float T[8][3] = { { 0.85f, 0.18f, 0.22f }, { 0.16f, 0.42f, 0.85f }, { 0.95f, 0.72f, 0.18f },
                                 { 0.18f, 0.68f, 0.36f }, { 0.55f, 0.25f, 0.70f }, { 0.92f, 0.45f, 0.15f },
                                 { 0.85f, 0.85f, 0.88f }, { 0.10f, 0.55f, 0.60f } };
  const float *c = T[((cor % 8) + 8) % 8];
  ajc_bolinha(cx, cy, d, c[0], c[1], c[2], 0.92f * a);
  ajclAro(cx, cy, d, 1, 1, 1, 0.35f * a);
  ajc_bolinha(cx, cy, d * 0.36f, 1, 1, 1, 0.55f * a);
}
// Uma linha de placar: dois escudos, o placar e o tempo.
static void ajclLinhaPlacar(float x, float y, float w, int c1, int c2, const char *pl, int aoVivo, float a) {
  ajc_neutro(x, y, w, 40, 10, a);
  ajclEscudo(x + 22, y + 20, 24, c1, a);
  ajclEscudo(x + w - 22, y + 20, 24, c2, a);
  ajcTexto(pl, 15, 1, x + w * 0.5f - ajcLargura(pl, 15, 1) * 0.5f, y + 10, a);
  if (aoVivo) ajc_bolinha(x + 48, y + 20, 8, 0.92f, 0.18f, 0.22f, (0.6f + 0.4f * ajc_onda(1.4f)) * a);
}
static void ajclArenaFundo(void) {
  float k = ajc_onda(2.2f);
  ajc_luz(0, 0, 640, 360, 0, 160, 120, 260, 0.95f, 0.25f, 0.25f, 0.10f + 0.04f * k);
  ajc_luz(0, 0, 640, 360, 0, 480, 120, 260, 0.18f, 0.52f, 0.98f, 0.10f + 0.04f * k);
}
// Seguir times: a grade de escudos, a estrela de quem voce segue e os proximos jogos.
static void ajclTimes(int op) {
  int i, f = ajc_passo(1.6f, 6);
  ajclArenaFundo();
  for (i = 0; i < 6; i++) {
    float cx = 110 + (i % 3) * 140, cy = 92 + (i / 3) * 104;
    int segue = i == 0 || i == 4 || (i == f && i != 2);
    ajclEscudo(cx, cy, 64, i, 1);
    ajc_barra(cx - 30, cy + 42, 60, 0.4f);
    if (segue) { ajc_bolinha(cx + 26, cy - 26, 26, C.ar, C.ag, C.ab, 1); ajc_icone_tinta("aj_star", cx + 26, cy - 26, 15, 1); }
    if (i == f) ajc_foco(cx - 38, cy - 38, 76, 76, 38, 1);
  }
  ajc_vidro(470, 52, 150, 266, 16, 1);
  for (i = 0; i < 3; i++) {
    float y = 70 + i * 80;
    ajclEscudo(500, y + 22, 30, i == 1 ? 4 : 0, 1);
    ajc_barra(524, y + 12, 60, 0.6f);
    ajc_barra(524, y + 26, 40, 0.3f);
    ajc_icone("aj_bell", 596, y + 22, 16, 0.85f);
  }
  (void)op;
}
// Ligas: os chips das ligas ligados; um desliga e os jogos dela saem do placar.
static void ajclLigas(int op) {
  static const char *L[6] = { "Premier League", "NBA", "NFL", "F1", "La Liga", "UFC" };
  int i, des = ajc_passo(2.4f, 3) == 1;
  float x = 24, y = 58;
  ajclArenaFundo();
  for (i = 0; i < 6; i++) {
    float on = i == 2 && des ? 0.0f : 1.0f;
    float w = ajcSelo(L[i], x, y, 14, on, 1);
    if (i == 2) ajc_foco(x, y, w, 14 * 1.9f, 13, 0.4f + 0.6f * ajc_onda(2.0f));
    x += w + 10;
    if (x > 520 && y < 90) { x = 24; y += 40; }
  }
  for (i = 0; i < 4; i++) {
    float a = i == 1 ? 1.0f - (des ? 1.0f : 0.0f) * 0.8f : 1.0f;
    ajclLinhaPlacar(60, 150 + i * 48, 520, i * 2, i * 2 + 1, i == 1 ? "21 - 17" : i == 0 ? "2 - 1" : "98 - 95", i < 2, a);
  }
  (void)op;
}
// Todas as ligas: as favoritas e, ligado, as outras entrando uma a uma.
static void ajclTodasLigas(int op) {
  static const char *L[8] = { "NBA", "Premier League", "NFL", "MLS", "Serie A", "Bundesliga", "Ligue 1", "NHL" };
  float lig = ajcLig(op), x = 24, y = 58;
  int i;
  ajclArenaFundo();
  for (i = 0; i < 8; i++) {
    float a = i < 3 ? 1.0f : lig * (ajc_reduzido() ? 1.0f : anim_clamp(ajc_fase(4.0f) * 8.0f - (i - 3), 0, 1));
    float w = ajcSelo(L[i], x, y, 14, i < 3 ? 1.0f : 0.0f, a);
    x += w + 10;
    if (x > 500 && y < 90) { x = 24; y += 40; }
  }
  for (i = 0; i < 4; i++)
    ajclLinhaPlacar(60, 150 + i * 46, 520, i + 2, i + 5, "1 - 0", 0, i < 2 ? 1.0f : lig);
}
// Chave da API-Sports: o campo enche e os placares de PBA, MPBL e PVL aparecem.
static void ajclApiSports(int op) {
  static const char *L[3] = { "PBA", "MPBL", "PVL" };
  int n = ajc_reduzido() ? 12 : ajc_passo(0.3f, 16), i;
  float ok = n >= 12 ? 1.0f : 0.0f;
  ajclArenaFundo();
  ajc_vidro(60, 54, 400, 50, 12, 1);
  ajc_icone("aj_key-round", 90, 79, 22, 0.9f);
  for (i = 0; i < 12 && i < n; i++) ajc_bolinha(120 + i * 22, 79, 10, 1, 1, 1, 0.85f);
  ajc_ladrilho("aj_shield-check", 520, 79, 46, ok > 0.5f, 1);
  for (i = 0; i < 3; i++) {
    float y = 132 + i * 64;
    ajcSelo(L[i], 60, y + 8, 13, 1, ok);
    ajclLinhaPlacar(150, y, 430, i + 3, i + 6, i == 2 ? "2 - 1" : "88 - 84", 1, ok * 0.95f + 0.05f);
  }
  (void)op;
}
// Sintonizar no lembrete: o aviso chega e, ligado, o canal do jogo abre sozinho.
static void ajclSintonia(int op) {
  float lig = ajcLig(op), f = ajc_fase(6.0f);
  float aviso = ajc_reduzido() ? 1.0f : anim_clamp(f / 0.15f, 0, 1), abre = lig * (ajc_reduzido() ? 1.0f : anim_clamp((f - 0.45f) / 0.15f, 0, 1));
  AjcHome o = ajcHomePadrao();
  ajcHome(&o);
  if (abre > 0.01f) {
    ajc_video(0, 0, 640, 360, 0, abre);
    ajc_ret(24, 24, 70, 24, 12, 0.92f, 0.18f, 0.22f, abre);
    ajcTexto("LIVE", 13, 1, 40, 28, abre);
  }
  ajc_vidro(380, 20 - 20 * (1 - aviso), 236, 56, 18, aviso * (1 - 0.6f * abre));
  ajc_icone("aj_bell", 406, 48 - 20 * (1 - aviso), 20, aviso * (1 - 0.6f * abre));
  ajcTexto(i18n("Começando agora"), 14, 1, 426, 38 - 20 * (1 - aviso), aviso * (1 - 0.6f * abre));
}

// --- mini player / ao sair -------------------------------------------------------------
// O video toca; no meio da volta o Voltar e apertado e o valor decide o que fica.
static void ajclSair(int op) {
  int musica = op == AJ_SAIR_LM, v = ajclV(op, musica ? 3 : 4);
  float f = ajc_fase(6.0f), s = ajc_reduzido() ? 1.0f : anim_suave(anim_clamp((f - 0.35f) / 0.2f, 0, 1));
  AjcHome o = ajcHomePadrao();
  // com musica: Continuar tocando = 0, Perguntar = 1, Parar = 2; video: Mini player, Perguntar, So audio, Parar
  int mini = !musica && v == 0, pergunta = v == 1, audio = musica ? v == 0 : v == 2;
  o.hero = 1; o.focoAnda = -1;
  if (s > 0.01f) ajcHome(&o);
  if (musica) {
    ajclFundoMusica();
    if (s < 0.99f) {   // o Tocando agora, que sai
      ajc_ret(0, 0, 640, 360, 0, 0.10f, 0.06f, 0.09f, 1 - s);
      ajc_cartaz(220, 60, 200, 200, 5, 1 - s);
      ajc_progresso(220, 290, 200, 0.4f, 1 - s);
    }
  } else {
    if (mini) {   // o video encolhe para o canto e segue tocando
      float x = 420 * s, y = 236 * s, w = 640 - (640 - 196) * s, h = 360 - (360 - 110) * s;
      ajc_video(x, y, w, h, 12 * s, 1);
      if (s > 0.3f) ajc_foco(x, y, w, h, 12, s);
    } else {
      ajc_video(0, 0, 640, 360, 0, 1 - s);
    }
  }
  if (s > 0.5f) {
    if (pergunta) {   // o cartao pequeno com as tres saidas
      int i;
      ajc_vidro(180, 110, 280, 150, 18, 1);
      ajc_barra(204, 132, 170, 0.85f);
      for (i = 0; i < (musica ? 2 : 3); i++) {
        if (i == 0) ajc_acento_ret(204 + i * 84, 196, 76, 34, 17, 1);
        else ajc_neutro(204 + i * 84, 196, 76, 34, 17, 1);
      }
    } else if (audio) {   // so o som: a barra com o titulo e o tempo
      ajc_vidro(musica ? 370 : 150, musica ? 16 : 290, musica ? 250 : 340, 52, 26, 1);
      ajc_cartaz(musica ? 380 : 160, musica ? 22 : 296, 40, 40, 5, 1);
      ajc_icone("aj_audio-lines", musica ? 440 : 220, musica ? 42 : 316, 20, 0.9f);
      ajc_barra(musica ? 460 : 240, musica ? 32 : 306, 100, 0.8f);
      ajc_progresso(musica ? 460 : 240, musica ? 50 : 324, 130, 0.45f, 1);
      ajc_icone("aj_pause", musica ? 596 : 466, musica ? 42 : 316, 18, 0.9f);
    }
  }
  ajclValorSelo(op);
}

// --- LegaSync e contas ---------------------------------------------------------------
static void ajclDuasTvs(float lig2) {
  ajc_tv(30, 130, 180, 101, 1); ajc_ret(36, 136, 168, 89, 8, 0.06f, 0.065f, 0.08f, 1);
  ajc_tv(430, 130, 180, 101, 1); ajc_ret(436, 136, 168, 89, 8, 0.06f, 0.065f, 0.08f, 1);
  { int i; for (i = 0; i < 3; i++) {
      ajc_ret(48, 146 + i * 24, 144, 18, 5, 1, 1, 1, 0.16f);
      ajc_ret(448, 146 + i * 24, 144, 18, 5, 1, 1, 1, 0.16f * lig2);
      ajc_icone(i == 0 ? "aj_tv-minimal-play" : i == 1 ? "aj_star" : "aj_bell", 60, 155 + i * 24, 12, 0.8f);
      ajc_icone(i == 0 ? "aj_tv-minimal-play" : i == 1 ? "aj_star" : "aj_bell", 460, 155 + i * 24, 12, 0.8f * lig2);
    } }
}
static void ajclLegaSync(int op) {
  float lig = op == AJ_LEGASYNC_LIVETV ? ajcLig(op) : 1.0f, f = ajc_fase(3.0f);
  int i;
  if (op == AJ_LEGASYNC_AGORA) {   // sincronizar agora: o anel enche e as duas TVs ficam iguais
    float g = ajc_fase(4.0f);
    ajclDuasTvs(g > 0.7f ? 1.0f : 0.2f);
    ajc_anel(320, 110, 46, g, 1);
    ajc_icone(g > 0.7f ? "aj_check" : "aj_refresh-cw", 320, 110, 30, 0.95f);
    return;
  }
  ajclDuasTvs(lig);
  ajc_ladrilho("aj_cloud", 320, 96, 72, 1, 1);
  if (op == AJ_LEGASYNC_DRIVE) {   // a mesma copia tambem na pasta do Google Drive
    ajc_ladrilho("aj_folder", 320, 270, 60, 0, 1);
    ajcTexto("Nuvio LegaSync", 13, 1, 320 - ajcLargura("Nuvio LegaSync", 13, 1) * 0.5f, 306, 0.8f);
    ajc_bolinha(320, 140 + 90 * f, 10, 1, 1, 1, 1 - f * 0.4f);
  }
  for (i = 0; i < 2; i++) {
    float p = fmodf(f + i * 0.5f, 1.0f);
    if (p < 0.5f) ajc_bolinha(210 + (284 - 210) * p * 2, 160 - 60 * p * 2, 10, 1, 1, 1, lig);
    else ajc_bolinha(356 + (430 - 356) * (p - 0.5f) * 2, 100 + 60 * (p - 0.5f) * 2, 10, 1, 1, 1, lig);
  }
}
// A conta do YouTube: o perfil e, do outro lado, as inscricoes no LegacyTube.
static void ajclYtConta(void) {
  float f = ajc_fase(2.4f);
  int i;
  ajc_luz(0, 0, 640, 360, 0, 520, 40, 320, 0.95f, 0.20f, 0.24f, 0.12f);
  ajc_bolinha(130, 160, 110, 0.85f, 0.20f, 0.24f, 1);
  ajc_icone("aj_user-round", 130, 160, 52, 0.95f);
  ajc_barra(90, 232, 80, 0.5f);
  ajc_ret(204, 158, 100, 4, 2, 1, 1, 1, 0.15f);
  ajc_bolinha(204 + 100 * f, 160, 10, 1, 1, 1, 1 - 0.4f * f);
  for (i = 0; i < 4; i++) ajc_bolinha(352 + i * 62, 86, 46, 0.3f + 0.12f * i, 0.3f, 0.36f, 1);
  for (i = 0; i < 2; i++) {
    ajc_painel(330 + i * 140, 138, 128, 120, 12, 1);
    ajc_ret(340 + i * 140, 148, 108, 62, 8, 0.90f, 0.22f, 0.26f, 0.35f);
    ajc_barra(340 + i * 140, 222, 90, 0.6f);
  }
}

// --- LegacyTube ----------------------------------------------------------------------
static void ajclTubeFundo(void) {
  float k = ajc_onda(3.0f);
  ajc_luz(0, 0, 640, 360, 0, 520, 40, 320, 0.95f, 0.20f, 0.24f, 0.12f + 0.04f * k);
}
static void ajclTubePlayer(float x, float y, float w, float h, float p) {
  ajc_video(x, y, w, h, 14, 1);
  ajc_veu(x, y + h * 0.55f, w, h * 0.45f, 0, 0.6f);
  ajc_progresso(x + 16, y + h - 18, w - 32, p, 1);
}
static void ajclTube(int op) {
  float f = ajc_fase(6.0f);
  int i;
  ajclTubeFundo();
  switch (op) {
    case AJ_LT_AUTOPLAY: {   // o video acaba e o proximo entra com a contagem
      float lig = ajcLig(op), fim = f > 0.5f ? 1.0f : 0.0f;
      ajclTubePlayer(40, 40, 560, 280, fim > 0.5f ? 1.0f : f * 2.0f);
      if (fim > 0.5f) {
        ajc_ret(40, 40, 560, 280, 14, 0, 0, 0, 0.5f);
        if (lig > 0.5f) {
          ajc_vidro(200, 100, 240, 150, 16, 1);
          ajc_ret(216, 116, 120, 68, 8, 0.90f, 0.22f, 0.26f, 0.45f);
          ajc_anel(388, 150, 26, (f - 0.5f) * 2.0f, 1);
          ajc_barra(216, 200, 190, 0.8f);
          ajc_barra(216, 216, 120, 0.4f);
        } else ajc_ladrilho("aj_refresh-cw", 320, 180, 64, 0, 1);
      }
      return; }
    case AJ_LT_VELOCIDADE: {
      static const float VEL[8] = { 0.25f, 0.5f, 0.75f, 1, 1.25f, 1.5f, 1.75f, 2 };
      float sp = VEL[ajclV(op, 8)], p = ajc_reduzido() ? 0.5f : fmodf(ajc_t() * 0.08f * sp, 1.0f);
      ajclTubePlayer(40, 52, 560, 270, p);
      ajc_icone(sp < 0.99f ? "aj_turtle" : sp > 1.01f ? "aj_fast-forward" : "aj_play", 320, 170, 48, 0.9f);
      ajclValorSelo(op);
      return; }
    case AJ_LT_LEGENDAS: {   // a legenda ao abrir: desligada, no idioma do app ou traduzida
      int v = ajclV(op, 4);
      ajclTubePlayer(40, 52, 560, 270, 0.4f);
      if (v != 1) ajc_legenda(320, 286, 1.0f, 0.45f, 1, 1, 1, 0, 1);
      if (v == 3) ajc_ladrilho("aj_languages", 560, 92, 44, 1, 1);
      else if (v == 2) ajc_ladrilho("aj_captions", 560, 92, 44, 1, 1);
      ajclValorSelo(op);
      return; }
    case AJ_LT_AUDIO: {   // a faixa de audio escolhida, na lista do player
      ajclTubePlayer(40, 52, 360, 270, 0.4f);
      ajc_vidro(416, 52, 190, 270, 16, 1);
      for (i = 0; i < 4; i++) {
        float y = 72 + i * 60;
        if (i == 1) ajc_acento_ret(428, y, 166, 44, 12, 1); else ajc_neutro(428, y, 166, 44, 12, 0.8f);
        ajc_icone("aj_audio-lines", 450, y + 22, 18, i == 1 ? 0.0f : 0.7f);
        if (i == 1) ajc_icone_tinta("aj_audio-lines", 450, y + 22, 18, 1);
        ajc_ret(470, y + 18, 90 - i * 10, 8, 4, i == 1 ? ajTinta() / 255.0f : 1, i == 1 ? ajTinta() / 255.0f : 1,
                i == 1 ? ajTinta() / 255.0f : 1, i == 1 ? 0.9f : 0.5f);
      }
      ajclValorSelo(op);
      return; }
    case AJ_LT_DISLIKE: {   // os votos contra voltam a aparecer
      float lig = ajcLig(op);
      ajclTubePlayer(40, 40, 560, 200, 0.4f);
      ajc_ladrilho("aj_thumbs-up", 80, 290, 46, 0, 1);
      ajc_ret(112, 284, 140, 12, 6, 0.3f, 0.85f, 0.5f, 0.85f);
      ajc_ladrilho("aj_thumbs-down", 320, 290, 46, lig > 0.5f, 1);
      ajc_ret(352, 284, 120 * lig, 12, 6, 0.95f, 0.35f, 0.35f, 0.85f * lig);
      return; }
    case AJ_LT_PALAVRAS: case AJ_LT_CANAIS: {   // o filtro: o video com a palavra (ou do canal) sai do feed
      float some = ajc_reduzido() ? 1.0f : anim_clamp((f - 0.3f) / 0.25f, 0, 1);
      for (i = 0; i < 3; i++) {
        float cx = 40 + i * 196, al = i == 1 ? 1.0f - some : 1.0f;
        ajc_painel(cx, 70, 176, 160, 14, al);
        ajc_ret(cx + 12, 84, 152, 86, 10, 0.90f, 0.22f, 0.26f, 0.35f * al);
        if (op == AJ_LT_CANAIS) ajc_bolinha(cx + 26, 198, 26, 0.4f + 0.2f * i, 0.3f, 0.36f, al);
        ajc_barra(cx + (op == AJ_LT_CANAIS ? 46 : 12), 192, 110, 0.6f * al);
        if (i == 1 && op == AJ_LT_PALAVRAS) ajc_ret(cx + 12, 188, 60, 15, 5, 0.95f, 0.35f, 0.35f, 0.6f * al);
      }
      ajc_ladrilho("aj_ban", 40 + 196 + 88, 150, 52, 1, some);
      ajc_vidro(40, 262, 560, 50, 14, 1);
      ajc_icone(op == AJ_LT_CANAIS ? "aj_user-round" : "aj_funnel", 70, 287, 22, 0.9f);
      ajc_ret(96, 280, 60, 15, 5, 0.95f, 0.35f, 0.35f, 0.6f);
      ajc_barra(166, 284, 180, 0.4f);
      return; }
    case AJ_LT_ABAS: {   // as abas do feed: liga, desliga e muda a ordem
      float s = ajc_reduzido() ? 1.0f : ajc_passo_t(3.0f);
      int troca = ajc_passo(3.0f, 2);
      float xa = 60, xb = 60 + 150;
      if (troca) { float t = xa; xa = xa + (xb - xa) * s; xb = xb + (t - xb) * s; }
      ajc_neutro(40, 60, 560, 60, 30, 1);
      ajc_acento_ret(xa, 70, 136, 40, 20, 1);
      ajc_neutro(xb, 70, 136, 40, 20, 1);
      ajc_ret(xa + 24, 86, 88, 8, 4, ajTinta() / 255.0f, ajTinta() / 255.0f, ajTinta() / 255.0f, 0.9f);
      ajc_barra(xb + 24, 86, 88, 0.7f);
      ajc_neutro(360, 70, 110, 40, 20, 0.6f);
      ajc_neutro(480, 70, 100, 40, 20, 0.35f);
      for (i = 0; i < 3; i++) {
        ajc_painel(40 + i * 196, 146, 176, 150, 14, 1);
        ajc_ret(52 + i * 196, 160, 152, 86, 10, 0.90f, 0.22f, 0.26f, 0.35f);
        ajc_barra(52 + i * 196, 262, 110, 0.6f);
      }
      return; }
    default: break;
  }
}

// --- TV ao vivo -------------------------------------------------------------------------
// Fontes dos canais: listas M3U e IPTV e os addons, no mesmo guia; o valor tira um lado.
static void ajclFontesCanais(int op) {
  int v = ajclV(op, 3), i, j;
  for (i = 0; i < 5; i++) {
    int addon = i % 2 == 1;
    float al = (v == 1 && addon) || (v == 2 && !addon) ? 0.15f : 1.0f, y = 56 + i * 58;
    ajc_neutro(30, y, 130, 48, 10, al);
    ajc_ladrilho(addon ? "aj_puzzle" : "aj_list-video", 56, y + 24, 30, !addon, al);
    ajc_barra(78, y + 20, 60, 0.5f * al);
    for (j = 0; j < 3; j++) {
      float x = 170 + j * 150 - (i % 2) * 30;
      ajc_neutro(x, y, 142, 48, 10, 0.7f * al);
      ajc_barra(x + 12, y + 20, 86 - j * 10, 0.55f * al);
    }
  }
  ajc_acento_ret(220 + 80 * ajc_fase(8.0f), 46, 3, 300, 1.5f, 1);
  ajclValorSelo(op);
}

// --- Aparencia: TV ou celular ------------------------------------------------------------
static void ajclTelaTv(float x, float y, float w, float a) {
  float h = w * 9.0f / 16.0f, s = w / 300.0f;
  int i, f = ajc_passo(1.2f, 4);
  ajc_tv(x, y, w, h, a);
  ajc_ret(x + 6, y + 6, w - 12, h - 12, 8, 0.06f, 0.065f, 0.08f, a);
  for (i = 0; i < 4; i++) {
    ajc_cartaz(x + 20 * s + i * 66 * s, y + 40 * s, 56 * s, 84 * s, i, a);
    if (i == f) ajc_foco(x + 20 * s + i * 66 * s, y + 40 * s, 56 * s, 84 * s, 6, a);
  }
}
static void ajclTelaCelular(float x, float y, float h, float a) {
  float w = h * 0.5f, k = ajc_fase(2.0f);
  int i;
  ajc_ret(x, y, w, h, 16, 0.05f, 0.05f, 0.06f, a);
  gfx_anel(ajc_r(x, y, w, h), 16.0f / h, 1.5f, 1, 1, 1, 0.25f * a * C.a);
  ajc_ret(x + 6, y + 10, w - 12, h - 20, 10, 0.06f, 0.065f, 0.08f, a);
  for (i = 0; i < 4; i++) ajc_cartaz(x + 14 + (i % 2) * (w - 28) * 0.5f, y + 24 + (i / 2) * h * 0.36f, (w - 36) * 0.5f, h * 0.32f, i + 2, a);
  // o toque: um circulo que aperta e solta
  ajc_bolinha(x + w * 0.7f, y + h * 0.42f, 26 + 10 * k, 1, 1, 1, (1 - k) * 0.5f * a);
  ajc_bolinha(x + w * 0.7f, y + h * 0.42f, 18, 1, 1, 1, 0.75f * a);
}
static void ajclInterface(int op) {
  int v = ajclV(op, 3);   // 0 TV, 1 Mobile, 2 Automatico
  if (v == 0) ajclTelaTv(120, 70, 400, 1);
  else if (v == 1) ajclTelaCelular(250, 50, 280, 1);
  else { ajclTelaTv(40, 100, 330, 1); ajclTelaCelular(430, 60, 260, 1); }
  ajclValorSelo(op);
}

// --- Idioma do app: os nomes de verdade, inclusive filipino e coreano ---------------------
static void ajclIdioma(void) {
  static const char *N[6] = { "Português", "English", "Español", "Filipino", "한국어", "日本語" };
  int i, a = ajc_passo(1.6f, 6);
  float t = ajc_passo_t(1.6f);
  ajc_tv(40, 40, 320, 280, 1);
  ajc_ret(46, 46, 308, 268, 10, 0.08f, 0.085f, 0.1f, 1);
  ajc_painel(60, 60, 120, 240, 14, 1);
  for (i = 0; i < 5; i++) {
    float w0 = 50 + ((i * 37 + a * 23) % 40), w1 = 50 + ((i * 37 + ((a + 5) % 6) * 23) % 40);
    ajc_barra(76, 84 + i * 40, w1 + (w0 - w1) * t, i == 1 ? 0.9f : 0.45f);
  }
  ajc_cartaz(196, 72, 140, 170, 2, 1);
  ajc_vidro(390, 40, 220, 280, 18, 1);
  for (i = 0; i < 6; i++) {
    float y = 54 + i * 43;
    if (i == a) { ajc_acento_ret(402, y, 196, 36, 10, t); ajcTextoTinta(N[i], 15, 1, 416, y + 8, t); }
    if (i != a || t < 0.99f) ajcTexto(N[i], 15, i == a, 416, y + 8, i == a ? 1.0f - t : 0.75f);
  }
}

// --- Legendas: a principal (e os detalhes da segunda que nao tinham cena) --------------
static void ajclLegenda(int op) {
  int segunda = op >= AJ_LEG2_FONTE && op <= AJ_LEG2_RESTAURAR;
  float k = ajc_onda(2.6f), esc = 1.0f, fundo = 0.0f, borda = 0.6f, a = 1.0f, y = segunda ? 80 : 320;
  float cr = 1, cg = 1, cb = 1;
  ajc_video(0, 0, 640, 360, 0, 1);
  ajc_veu(0, 200, 640, 160, 0, 0.4f);
  if (segunda) ajc_legenda(320, 320, 1.0f, 0.0f, 1, 1, 1, 0.6f, 0.6f);
  if (op == AJ_LEG1_TAMANHO || op == AJ_LEG2_TAMANHO) esc = 0.75f + 0.5f * k;
  else if (op == AJ_LEG1_COR || op == AJ_LEG2_COR) {
    static const float COR[4][3] = { { 1, 1, 1 }, { 1, 0.9f, 0.2f }, { 0.4f, 0.9f, 0.4f }, { 0.4f, 0.7f, 1 } };
    int c = ajc_passo(1.4f, 4);
    cr = COR[c][0]; cg = COR[c][1]; cb = COR[c][2];
  } else if (op == AJ_LEG1_OPACIDADE || op == AJ_LEG2_OPACIDADE) a = 0.3f + 0.7f * k;
  else if (op == AJ_LEG1_FUNDO || op == AJ_LEG2_FUNDO) fundo = 0.85f * k;
  else if (op == AJ_LEG1_POSICAO) y = 330 - 90 * k;
  else if (op == AJ_LEG1_BORDA || op == AJ_LEG2_BORDA || op == AJ_LEG1_COR_BORDA || op == AJ_LEG2_COR_BORDA) borda = k;
  else if (op == AJ_LEG1_NEGRITO || op == AJ_LEG2_NEGRITO) esc = 1.0f + 0.12f * ajcLig(op);
  if (op == AJ_LEG1_FONTE || op == AJ_LEG2_FONTE) {   // a letra: a mesma frase em tres pesos
    int p = ajc_passo(1.6f, 3);
    const char *s = "Aa  Nuvio";
    float w = ajcLargura(s, 30, p > 0);
    ajc_ret(320 - w * 0.5f - 14, y - 52, w + 28, 50, 8, 0, 0, 0, 0.45f);
    ajcTexto(s, p == 2 ? 34 : 30, p > 0, 320 - w * 0.5f, y - 46, 1);
  } else if (op == AJ_LEG1_ATRASO || op == AJ_LEG2_ATRASO) {   // o atraso: a fala (onda) e a legenda se alinham
    int i;
    float dx = 60 * (1 - ajc_onda(4.0f));
    for (i = 0; i < 16; i++) {
      float h = 8 + 30 * fabsf(sinf(i * 0.9f));
      ajc_ret(170 + i * 18, (segunda ? 170 : 150) - h * 0.5f, 8, h, 4, C.ar, C.ag, C.ab, i >= 4 && i <= 10 ? 0.9f : 0.35f);
    }
    ajc_ret(170 + 4 * 18 + dx, segunda ? 200 : 180, 7 * 18, 4, 2, 1, 1, 1, 0.6f);
    ajc_legenda(320 + dx, y, 1.0f, 0.0f, 1, 1, 1, 0.6f, 1);
  } else if (op == AJ_LEG1_RESTAURAR || op == AJ_LEG2_RESTAURAR) {
    ajc_legenda(320, y, 1.0f, 0.3f, 1, 1, 1, 0.6f, 1);
    ajc_ladrilho("aj_rotate-ccw-clock", 560, 60, 52, 1, 0.5f + 0.5f * k);
  } else {
    ajc_legenda(320, y, esc, fundo, cr, cg, cb, borda, a);
    if (op == AJ_LEG1_COR_BORDA || op == AJ_LEG2_COR_BORDA) ajc_foco(320 - 110 * esc, y - 36 * esc, 220 * esc, 40 * esc, 6, 0.5f + 0.5f * k);
  }
}

// --- despacho do Legacy+ -----------------------------------------------------------------
static int ajcNovaLegacy(int sec, int op) {
  static const float VEL_LM[7] = { 0.5f, 0.75f, 1, 1.25f, 1.5f, 1.75f, 2 };
  (void)sec;
  switch (op) {
    case AJ_LM_SKIN: ajclSkin(ajclV(op, 5)); ajclValorSelo(op); return 1;
    case AJ_LM_MAQUINA: ajclFundoMusica(); ajclMaquina(ajclV(op, 4), 1); ajclValorSelo(op); return 1;
    case AJ_LM_ESTILO_LETRA: ajclEstiloLetra(op); return 1;
    case AJ_LM_TRADUZIR: ajclTraduzir(op); return 1;
    case AJ_LM_TROCAR_TRAD: ajclTrocar(op); return 1;
    case AJ_LM_ROMANIZAR: ajclRomanizar(op); return 1;
    case AJ_LM_CORES_CAPA: ajclCoresCapa(op); return 1;
    case AJ_LM_AUTOPLAY_ESTILO: ajclAutoplay(op); return 1;
    case AJ_LM_VELOCIDADE: ajclVelocidade(op, 7, VEL_LM); return 1;
    case AJ_LM_TIMER: ajclTimer(op); return 1;
    case AJ_LM_RADIO_FIM: ajclRadioFim(op); return 1;
    case AJ_EQ: ajclEq(op); return 1;
    case AJ_LM_ADDONS: ajclAddons(); return 1;
    case AJ_LM_GIRO: ajclGiro(); return 1;
    case AJ_LM_CAPA_VIVA: ajclCapaViva(); return 1;
    case AJ_LT_REFORCO: ajclReforco(op); return 1;
    case AJ_CEL_MODO: ajclCelModo(op); return 1;
    case AJ_CEL_PAREADOS: ajclCelPareados(op); return 1;
    case AJ_CEL_PORTA: ajclCelPorta(op); return 1;
    case AJ_ARENA_TIMES: ajclTimes(op); return 1;
    case AJ_ARENA_LIGAS: ajclLigas(op); return 1;
    case AJ_ARENA_TODAS_LIGAS: ajclTodasLigas(op); return 1;
    case AJ_ARENA_APISPORTS: ajclApiSports(op); return 1;
    case AJ_ARENA_LEMBRETE_SINTONIA: ajclSintonia(op); return 1;
    case AJ_SAIR_CANAL: case AJ_SAIR_LT: case AJ_SAIR_LM: ajclSair(op); return 1;
    case AJ_LEGASYNC_LIVETV: case AJ_LEGASYNC_DRIVE: case AJ_LEGASYNC_AGORA: ajclLegaSync(op); return 1;
    case AJ_YT_CONTA: ajclYtConta(); return 1;
    case AJ_LT_AUTOPLAY: case AJ_LT_VELOCIDADE: case AJ_LT_LEGENDAS: case AJ_LT_AUDIO: case AJ_LT_DISLIKE:
    case AJ_LT_PALAVRAS: case AJ_LT_CANAIS: case AJ_LT_ABAS:
      ajclTube(op); return 1;
    case AJ_LIVETV_FONTES: ajclFontesCanais(op); return 1;
    case AJ_INTERFACE_MODO: ajclInterface(op); return 1;
    case AJ_IDIOMA: ajclIdioma(); return 1;
    case AJ_LEG1_TAMANHO: case AJ_LEG1_FONTE: case AJ_LEG1_COR: case AJ_LEG1_OPACIDADE: case AJ_LEG1_FUNDO:
    case AJ_LEG1_POSICAO: case AJ_LEG1_BORDA: case AJ_LEG1_COR_BORDA: case AJ_LEG1_NEGRITO: case AJ_LEG1_ATRASO:
    case AJ_LEG1_RESTAURAR:
    case AJ_LEG2_FONTE: case AJ_LEG2_OPACIDADE: case AJ_LEG2_NEGRITO: case AJ_LEG2_ATRASO: case AJ_LEG2_RESTAURAR:
    case AJ_LEG2_COR_BORDA:
      ajclLegenda(op); return 1;
    default: return 0;
  }
}

// --- as cenas proprias do Guia de uso e do cartao de novidades ----------------------------
// Minha Arena: o jogo em destaque, os placares ao vivo e os proximos dos seus times.
static void ajclMinhaArena(void) {
  int i;
  ajclArenaFundo();
  for (i = 0; i < 4; i++) {   // as abas
    if (i == 0) ajc_acento_ret(24 + i * 104, 18, 94, 28, 14, 1); else ajc_neutro(24 + i * 104, 18, 94, 28, 14, 1);
    ajc_ret(40 + i * 104, 29, 60, 6, 3, i == 0 ? ajTinta() / 255.0f : 1, i == 0 ? ajTinta() / 255.0f : 1,
            i == 0 ? ajTinta() / 255.0f : 1, i == 0 ? 0.9f : 0.5f);
  }
  ajc_bolinha(130, 32, 8, 0.92f, 0.18f, 0.22f, 0.6f + 0.4f * ajc_onda(1.4f));
  ajc_vidro(24, 60, 380, 190, 20, 1);   // o destaque
  ajc_ret(44, 76, 60, 22, 11, 0.92f, 0.18f, 0.22f, 0.7f + 0.3f * ajc_onda(1.4f));
  ajcTexto("LIVE", 12, 1, 58, 80, 1);
  ajclEscudo(100, 150, 74, 0, 1);
  ajclEscudo(328, 150, 74, 1, 1);
  ajcTexto("2 - 1", 34, 1, 214 - ajcLargura("2 - 1", 34, 1) * 0.5f, 128, 1);
  ajc_acento_ret(56, 206, 120, 30, 15, 1);
  ajc_icone_tinta("aj_play", 76, 221, 14, 1);
  ajc_neutro(186, 206, 140, 30, 15, 1);
  ajc_vidro(420, 60, 196, 190, 20, 1);   // os placares ao vivo
  for (i = 0; i < 3; i++) ajclLinhaPlacar(430, 74 + i * 56, 176, i + 2, i + 5, i == 0 ? "1 - 1" : i == 1 ? "88 - 80" : "0 - 2", 1, 1);
  for (i = 0; i < 4; i++) {   // proximos dos seus times
    ajc_painel(24 + i * 150, 266, 140, 70, 14, 1);
    ajclEscudo(52 + i * 150, 301, 30, i * 2, 1);
    ajc_barra(74 + i * 150, 292, 60, 0.6f);
    ajc_barra(74 + i * 150, 306, 40, 0.3f);
    ajc_icone("aj_bell", 144 + i * 150, 301, 16, i == 1 ? 1.0f : 0.5f);
  }
}
// A Central do jogo: o placar no topo e as abas em ciclo (links, estatisticas e
// melhores momentos).
static void ajclPartida(void) {
  int aba = ajc_passo(3.0f, 3), i;
  float t = ajc_passo_t(3.0f);
  ajclArenaFundo();
  ajc_vidro(24, 16, 592, 84, 18, 1);
  ajclEscudo(70, 58, 50, 0, 1);
  ajclEscudo(570, 58, 50, 1, 1);
  ajcTexto("3 - 2", 30, 1, 320 - ajcLargura("3 - 2", 30, 1) * 0.5f, 30, 1);
  ajc_barra(290, 76, 60, 0.4f);
  for (i = 0; i < 5; i++) {
    int on = (aba == 0 && i == 0) || (aba == 1 && i == 2) || (aba == 2 && i == 4);
    if (on) ajc_acento_ret(24 + i * 120, 112, 110, 30, 15, t);
    ajc_neutro(24 + i * 120, 112, 110, 30, 15, on ? 1 - t : 1);
    ajc_ret(44 + i * 120, 124, 70, 6, 3, 1, 1, 1, on ? 0.9f : 0.45f);
  }
  if (aba == 0) {   // os links: os que tocam primeiro, com a qualidade
    static const char *Q[3] = { "4K", "1080p", "720p" };
    for (i = 0; i < 3; i++) {
      float y = 156 + i * 64;
      ajc_neutro(24, y, 592, 54, 12, t);
      ajc_ladrilho("aj_puzzle", 54, y + 27, 32, i == 0, t);
      ajc_barra(82, y + 16, 200, 0.8f * t);
      ajc_barra(82, y + 32, 120, 0.35f * t);
      ajcSelo(Q[i], 520, y + 14, 13, i == 0 ? 1.0f : 0.0f, t);
      if (i == 0) ajc_foco(24, y, 592, 54, 12, t);
    }
  } else if (aba == 1) {   // as estatisticas: barras dos dois lados
    for (i = 0; i < 4; i++) {
      float y = 166 + i * 44, l = 60 + 30 * ((i * 37) % 4), r = 60 + 30 * ((i * 53 + 1) % 4);
      ajc_ret(316 - l * t, y, l * t, 14, 7, 0.85f, 0.18f, 0.22f, 0.9f);
      ajc_ret(324, y, r * t, 14, 7, 0.16f, 0.42f, 0.85f, 0.9f);
      ajc_barra(40, y + 4, 70, 0.4f);
      ajc_barra(530, y + 4, 70, 0.4f);
    }
  } else {   // os melhores momentos: clipes com play
    for (i = 0; i < 3; i++) {
      ajc_cartaz(24 + i * 200, 166, 188, 106, i + 3, t);
      ajc_play(118 + i * 200, 219, 36, t);
      ajc_barra(24 + i * 200, 286, 140, 0.5f * t);
    }
  }
}
// Buscar na Arena: a lupa ao lado dos ajustes; o nome digitado filtra a lista.
static void ajclBuscaArena(void) {
  static const char *Q = "Lakers";
  char b[12];
  int n = ajc_reduzido() ? 6 : (int)(ajc_fase(5.0f) * 9.0f), i;
  float filtra = n >= 6 ? 1.0f : 0.0f;
  ajclArenaFundo();
  snprintf(b, sizeof b, "%.*s", n > 6 ? 6 : n, Q);
  ajc_vidro(24, 20, 480, 48, 24, 1);
  ajc_icone("aj_search", 52, 44, 22, 0.9f);
  ajcTextoVivo(b, 17, 1, 74, 32, 1);
  if (!ajc_reduzido() && n < 6 && ajc_onda(0.8f) > 0.5f) ajc_ret(76 + ajcLarguraViva(b, 17, 1), 30, 2, 26, 1, 1, 1, 1, 0.9f);
  ajc_ladrilho("aj_search", 540, 44, 44, 1, 1);
  ajc_ladrilho("aj_settings-2", 594, 44, 44, 0, 1);
  for (i = 0; i < 5; i++) {
    int casa = i == 1 || i == 3;
    float al = casa ? 1.0f : 1.0f - 0.85f * filtra;
    float y = 88 + i * 52 - (casa && filtra > 0.5f ? (i == 1 ? 0 : 52) : 0);
    ajclLinhaPlacar(24, y, 592, casa ? 4 : i, i + 3, casa ? "104 - 99" : "1 - 0", casa, al);
    if (casa && filtra > 0.5f) ajc_foco(24, y, 592, 40, 10, 0.5f + 0.5f * ajc_onda(2.0f));
  }
}
// O Caminho do audio: Fonte, Decodificador, Processamento e Saida, a nota de
// fidelidade e os formatos Hi-Res da biblioteca local.
static void ajclPipeline(void) {
  static const char *IC[4] = { "aj_file", "aj_cpu", "aj_sliders-vertical", "aj_headphones" };
  static const char *F[4] = { "FLAC 24/96", "ALAC", "AIFF", "WAV" };
  int i;
  float f = ajc_fase(2.4f), x;
  ajclFundoMusica();
  for (i = 0; i < 4; i++) {
    float cx = 80 + i * 160;
    ajc_ladrilho(IC[i], cx, 110, 72, i == 0 || i == 3, 1);
    ajc_barra(cx - 36, 162, 72, 0.5f);
    if (i < 3) {
      ajc_ret(cx + 42, 109, 76, 3, 1.5f, 1, 1, 1, 0.2f);
      ajc_bolinha(cx + 42 + 76 * f, 110, 10, C.ar, C.ag, C.ab, 1 - 0.3f * f);
    }
  }
  ajc_anel(110, 262, 44, 0.96f, 1);
  ajcTexto("96", 22, 1, 110 - ajcLargura("96", 22, 1) * 0.5f, 249, 1);
  x = 190;
  for (i = 0; i < 4; i++) x += ajcSelo(F[i], x, 246, 14, i == 0 ? 1.0f : 0.0f, 1) + 10;
}

// A pagina do video do LegacyTube, na ordem do texto do guia: a caixa com o "A
// seguir" ao lado; OK, a tela cheia; Para baixo, a pagina de novo (os
// comentarios); Voltar, o canto por cima da grade. O mesmo video toca em tudo.
// Com animacoes reduzidas fica o primeiro passo, o que a pessoa ve ao abrir.
static void ajclTubeAba(int i, float x, float y, int ativa, float a) {
  static const char *IC[3] = { "aj_list-video", "aj_message-square", "aj_info" };
  if (ativa) { ajc_acento_ret(x, y, 54, 24, 12, a); ajc_icone_tinta(IC[i], x + 27, y + 12, 13, a); }
  else ajc_icone(IC[i], x + 27, y + 12, 13, 0.7f * a);
}
static void ajclTubePagina(void) {
  static const float R[4][4] = { { 28, 38, 384, 216 }, { 0, 0, 640, 360 }, { 28, 38, 384, 216 }, { 420, 236, 196, 110 } };
  int i, s = ajc_reduzido() ? 0 : ajc_passo(3.0f, 4), p = (s + 3) % 4, com = s >= 2;
  float k = ajc_passo_t(3.0f), sai = anim_clamp(1.0f - 2.0f * k, 0, 1), entra = anim_clamp(2.0f * k - 1.0f, 0, 1);
  float pag = s == 0 || s == 2 ? entra : sai, grade = s == 3 ? entra : s == 0 ? sai : 0.0f;
  float x = R[p][0] + (R[s][0] - R[p][0]) * k, y = R[p][1] + (R[s][1] - R[p][1]) * k;
  float w = R[p][2] + (R[s][2] - R[p][2]) * k, h = R[p][3] + (R[s][3] - R[p][3]) * k;
  float cheia = s == 1 ? k : s == 2 ? 1.0f - k : 0.0f, m = 12.0f + 14.0f * cheia;
  ajclTubeFundo();
  if (grade > 0.01f) {   // a grade do LegacyTube, atras do canto
    ajc_neutro(40, 22, 330, 30, 15, 0.8f * grade);
    ajc_neutro(48, 27, 66, 20, 10, grade);
    for (i = 0; i < 6; i++) {
      float gx = 40 + (i % 3) * 192, gy = 70 + (i / 3) * 140;
      ajc_cartaz(gx, gy, 176, 96, i + 1, 0.8f * grade);
      ajc_barra(gx, gy + 106, 130, 0.5f * grade);
    }
  }
  if (pag > 0.01f) {
    // embaixo da caixa: o titulo, o canal e os botoes
    ajc_barra(28, 268, 250, 0.85f * pag);
    ajc_barra(28, 283, 150, 0.4f * pag);
    ajc_acento_ret(28, 302, 92, 28, 14, pag);
    ajc_icone_tinta("aj_maximize-2", 46, 316, 13, pag);
    ajc_ret(60, 312.5f, 44, 7, 3.5f, C.tinta, C.tinta, C.tinta, 0.85f * pag);
    ajc_neutro(128, 302, 76, 28, 14, pag);
    ajc_barra(144, 312.5f, 44, 0.6f * pag);
    ajc_neutro(212, 302, 76, 28, 14, pag);
    ajc_barra(228, 312.5f, 44, 0.6f * pag);
    ajc_neutro(296, 302, 28, 28, 14, pag);
    // ao lado: as abas e a lista
    ajc_vidro(424, 38, 192, 292, 16, pag);
    ajc_neutro(434, 48, 172, 28, 14, 0.8f * pag);
    ajclTubeAba(0, 436, 50, !com, pag);
    ajclTubeAba(1, 493, 50, com, pag);
    ajclTubeAba(2, 550, 50, 0, pag);
    for (i = 0; i < 4; i++) {
      float ly = 90 + i * 59;
      if (!com) {
        ajc_cartaz(436, ly, 71, 40, i + 3, pag);
        ajc_barra(516, ly + 5, 88, 0.75f * pag);
        ajc_barra(516, ly + 18, 60, 0.75f * pag);
        ajc_barra(516, ly + 31, 44, 0.35f * pag);
      } else {
        float dx = i == 1 ? 22.0f : 0.0f, r, g, b;   // a segunda linha e uma resposta da primeira
        if (dx > 0) ajc_ret(446, ly - 3, 2, 46, 1, 1, 1, 1, 0.25f * pag);
        ajc_matiz(i * 2 + 1, &r, &g, &b);
        ajc_bolinha(449 + dx, ly + 13, 22, r, g, b, pag);
        ajc_ret(466 + dx, ly + 4, 56, 7, 3.5f, C.ar, C.ag, C.ab, 0.9f * pag);
        ajc_barra(466 + dx, ly + 17, 134 - dx, 0.6f * pag);
        ajc_barra(466 + dx, ly + 30, 94 - dx, 0.6f * pag);
        if (s == 2 && i == ajc_passo(0.75f, 4)) ajc_foco(434, ly - 5, 172, 50, 10, pag);   // desce pela lista
      }
    }
  }
  // o video por ultimo: cresce por cima da pagina e encolhe por cima da grade
  ajc_video(x, y, w, h, 14.0f + 8.0f * cheia, 1);
  ajc_progresso(x + m, y + h - 4 - m, w - m * 2, 0.35f + 0.2f * (ajc_reduzido() ? 0.5f : ajc_fase(12.0f)), 1);
  if (s == 0) ajc_foco(x, y, w, h, 14, pag);
  if (cheia > 0.5f) ajc_icone("aj_chevrons-down", x + w * 0.5f, y + h - 62 + 6 * ajc_onda(1.2f), 30, (cheia - 0.5f) * 1.9f);
}

// A porta publica: o cartao de novidades (outro .c) desenha as mesmas cenas.
float ajustes_cena_legacy(int qual, float x, float y, float w, float a) {
  float h = ajc_comecar(x, y, w, a);
  switch (qual) {
    case AJ_CENA_PARTIDA: ajclPartida(); break;
    case AJ_CENA_MINHA_ARENA: ajclMinhaArena(); break;
    case AJ_CENA_ARENA_BUSCA: ajclBuscaArena(); break;
    case AJ_CENA_PIPELINE: ajclPipeline(); break;
    case AJ_CENA_SKINS: ajclSkin(ajc_reduzido() ? 3 : ajc_passo(3.2f, 5)); break;
    case AJ_CENA_MAQUINAS: ajclFundoMusica(); ajclMaquina(ajc_reduzido() ? 0 : ajc_passo(3.2f, 4), 1); break;
    case AJ_CENA_CELULAR: ajclCelModo(AJ_CEL_MODO); break;
    case AJ_CENA_IDIOMAS: ajclIdioma(); break;
    case AJ_CENA_TUBE: ajclTubePagina(); break;
    default: break;
  }
  ajc_fim();
  return h;
}
