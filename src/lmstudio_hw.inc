// LEGACYMUSIC STUDIO 2: o visual HARDWARE (skin 4) e o painel CAMINHO DO AUDIO.
// Incluido por lmstudio_ui.c depois das pecas da Fita (carretel, caminho da
// fita, cabeca, LED) e do disco de vinil: usa os estaticos de la (palAtual,
// zona, focoIdx, fitaAng, vinilAng, bracoT, alvo(), dTxt*...).
//
// HARDWARE: quatro maquinas desenhadas como no mockup (Toca-fitas, Gravador de
// rolo, Toca-discos, Radio portatil). Corpo de metal escovado (retangulos em
// camadas com luz no topo e veu na base), a marca LEGACY+, dois VUs ambar, um
// visor escuro com titulo, artista, qualidade e progresso, e teclas de metal que
// FUNCIONAM (D-pad e toque, >= 44 dp no telefone pelo alvo()). As coordenadas de
// cada maquina estao numa grade de 1000 de largura (u = largura / 1000).
// Caixa fraca: sem os riscos do escovado nem sombras; animacoes reduzidas: nada
// gira, os ponteiros ficam parados.
//
// EXTRAS: sons mecanicos opcionais (clique da tecla, tranco da fita, agulha;
// sintetizados em lmstudio_core.c e tocados por um SoundPool no Kotlin), a
// GAVETA DE METAL das teclas Fila e Letras (sai de baixo da maquina na TV, sobe
// da borda de baixo no telefone), VUs tambem no radio, e as 8 teclas numa grade
// de 2 linhas no D-pad (lms_hw_nav).

// --- Nivel dos VUs -------------------------------------------------------------
// No Android o nivel e o do proprio som (lmnivel.h), e hwGrave e o empurrao do grave: 0 numa musica
// sem grave. Onde o player nao o entrega, os ponteiros seguem uma pseudo-musica suave guiada por um
// relogio que so anda tocando (pausou: caem e param), e nao ha grave nenhum.
static float hwVu[2] = { 0.0f, 0.0f };
static float hwTempo = 0.0f, hwGrave = 0.0f;

static void hwPasso(float dt, int tocando) {
  int red = animRed(), ha = lmnivel_ha();
  LmNivel n;
  if (!tocando || !lmnivel_ler(SDL_GetTicks(), &n)) memset(&n, 0, sizeof n);
  hwGrave = red ? 0.0f : hwGrave + (n.grave - hwGrave) * fminf(1.0f, dt * (n.grave > hwGrave ? 42.0f : 15.0f));
  for (int c = 0; c < 2; c++) {
    float meta = ha ? (c ? n.dir : n.esq) : 0.0f;
    if (tocando && !ha) {
      float t = hwTempo, k = (float)c;
      meta = 0.50f + 0.20f * sinf(t * 2.3f + k * 1.1f) + 0.14f * sinf(t * 5.9f + k * 2.3f) +
             0.09f * sinf(t * 13.7f + k * 0.7f);
      if (meta < 0.0f) meta = 0.0f;
      if (meta > 1.0f) meta = 1.0f;
    }
    if (red) { hwVu[c] = tocando ? 0.55f : 0.0f; continue; }
    float vel = meta > hwVu[c] ? 14.0f : ha ? 6.5f : 3.2f;   // sobe rapido, cai devagar (balistica de VU)
    hwVu[c] += (meta - hwVu[c]) * fminf(1.0f, dt * vel);
  }
  if (tocando && !red) { hwTempo += dt; if (hwTempo > 1000.0f) hwTempo -= 1000.0f; }
  // A gaveta desliza (sai rapido e assenta); animacoes reduzidas: na hora.
  { float alvoG = hwGaveta ? 1.0f : 0.0f;
    if (red) hwGavetaT = alvoG;
    else {
      hwGavetaT += (alvoG - hwGavetaT) * fminf(1.0f, dt * 11.0f);
      if (fabsf(alvoG - hwGavetaT) < 0.004f) hwGavetaT = alvoG;
    } }
}

// --- Sons mecanicos -----------------------------------------------------------------
// Na primeira vez no Hardware com a opcao ligada: sintetiza os 4 sons, grava
// como WAV na pasta de dados e o Kotlin (SomMecanico.kt) carrega num SoundPool
// de sonificacao, que nao pede o foco de audio: a musica segue tocando.
static volatile int hwSomEstado = 0;   // 0 nao preparado, 1 pronto, -1 sem como tocar
static void hwSomFazer(void) {
#ifdef NV_ANDROID
  const char *d = dados_dir();
  if (!d || !d[0]) return;
  short *buf = (short *)malloc(sizeof *buf * LMS_SOM_MAX);
  if (!buf) return;
  int ok = 1;
  for (int id = 0; id < LMS_SOM_N && ok; id++) {
    char cam[600];
    unsigned char cab[44];
    int n = lms_som_mec(id, buf, LMS_SOM_MAX);
    snprintf(cam, sizeof cam, "%s/sommec%d.wav", d, id);
    FILE *f = fopen(cam, "wb");
    lms_wav_cabecalho(cab, n);
    ok = f && fwrite(cab, 1, sizeof cab, f) == sizeof cab && fwrite(buf, sizeof *buf, (size_t)n, f) == (size_t)n;
    if (f && fclose(f) != 0) ok = 0;
  }
  free(buf);
  if (!ok) return;
  char *r = lmus_kotlin("somMecCarregar", d);
  if (r && strstr(r, "\"ok\":true")) hwSomEstado = 1;
  free(r);
#endif
}
static void hwSomTalvezPreparar(void) {
  if (hwSomEstado || !ajustes_lm_som_mec()) return;
  hwSomEstado = -1;
  hwSomFazer();
}
static int hwSomFio(void *u) { (void)u; hwSomFazer(); return 0; }
void lmstudio_ui_som_preparar(void) {   // V3: files and Kotlin away from the frame
  SDL_Thread *t;
  if (hwSomEstado || !ajustes_lm_som_mec()) return;
  hwSomEstado = -1;
  t = SDL_CreateThread(hwSomFio, "lmsom", NULL);
  if (t) SDL_DetachThread(t);
}
static void hwSom(int id) {
  if (!ajustes_lm_som_mec()) return;
  // Nunca durante um video (o player aberto com outra coisa que nao musica).
  if (video_tocando() && som_contexto() != SOM_CTX_MUSICA) return;
  hwSomTalvezPreparar();
  if (hwSomEstado != 1) return;
  char a[32];
  snprintf(a, sizeof a, "%d %d", id, ajustes_lm_som_mec_vol());
  free(lmus_kotlin("somMec", a));
}
// O som de cada tecla: clique sempre (menos no toque na janela/disco, `clique`
// 0); tocar/pausar e parar dao o tranco da fita (toca-fitas, rolo, radio) e,
// no toca-discos, a agulha pousa quando a musica parte.
static void hwSomTecla(int i, int clique) {
  int maq = ajustes_lm_maquina(), toc = lmus_estado() == LM_TOCANDO;
  if (clique) hwSom(LMS_SOM_CLIQUE);
  if (i == 1) {
    if (maq == 2) { if (!toc) hwSom(LMS_SOM_AGULHA); }
    else hwSom(toc ? LMS_SOM_PARA : LMS_SOM_PARTE);
  } else if (i == 3 && toc && maq != 2) {
    hwSom(LMS_SOM_PARA);
  }
}

// --- Gaveta (estado) ---------------------------------------------------------------
static int hwGavetaTipo = 1;     // o que a gaveta mostra (fica durante o fechamento)
static int hwGavFoco = 0;        // -1 = tecla Fechar; 0.. = linha da fila
static int hwGavFocoMudou = 0;
static int hwGavN = 0;           // linhas da fila no ultimo quadro
static int hwBarraVis = 0;       // a barra do visor foi desenhada no ultimo quadro
static void hwGavetaAbrir(int tipo) {
  if (hwGaveta == tipo) { hwGaveta = 0; return; }
  hwGaveta = tipo; hwGavetaTipo = tipo;
  hwGavFoco = tipo == 1 ? 0 : -1; hwGavFocoMudou = 1;
  hwGavScroll = 0.0f; letraManualAte = 0; lyricsSheet = 0;
}
static void ptHwFecharGaveta(int a, int b) { (void)a; (void)b; hwGaveta = 0; }
static void ptHwGavetaIr(int i, int b) { (void)b; lmus_ir(i); hwGavFoco = 0; hwGavScroll = 0.0f; }

// --- Pecas -----------------------------------------------------------------------
// Raio de gfx_cor em fracao da ALTURA de r para `px` pixels de canto.
static float hwR(GfxRect r, float px) { return r.h > 1.0f ? px / r.h : 0.0f; }
// Retangulo da grade da maquina (B = corpo, u = escala).
static GfxRect hwRet(GfxRect B, float u, float x, float y, float w, float h) {
  return (GfxRect){ B.x + x * u, B.y + y * u, w * u, h * u };
}

// Chassi de metal escovado.
static void hwChassi(GfxRect B, float u) {
  float rr = hwR(B, 30.0f * u);
  int fr = fraco();
  if (!fr)
    gfx_rect((GfxRect){B.x - 12.0f * u, B.y + 8.0f * u, B.w + 24.0f * u, B.h + 34.0f * u}, 0, GFX_SOMBRA, 1.0f, 0, 0,
             0.08f, 0, 0, 0, 0.60f);
  gfx_cor(B, rr, 0.205f, 0.205f, 0.215f, 1.0f);
  gfx_brilho_topo(B, rr, 0.55f, 1, 1, 1, 0.10f);
  if (!fr) {   // riscos finos do escovado (claro/escuro alternados)
    const int N = 30;
    for (int i = 0; i < N; i++) {
      float x = B.x + B.w * (i + 0.5f) / N + (float)((i * 7) % 5) * u;
      int claro = i & 1;
      gfx_cor((GfxRect){x, B.y + 4.0f * u, 1.5f, B.h - 8.0f * u}, 0.0f, claro ? 1.0f : 0.0f, claro ? 1.0f : 0.0f,
              claro ? 1.0f : 0.0f, claro ? 0.025f : 0.06f);
    }
    gfx_veu_base(B, rr, 0.35f, 0.22f);
  }
  gfx_anel(B, rr, 2.0f, 1, 1, 1, 0.11f);
}

// A marca gravada no metal.
static void hwMarca(float x, float y) {
  txt_tracking(TXT_G16B, "LEGACY+", 206, 206, 200, x, y, 0.92f, 3.0f);
}

// Tecla de metal: saia escura embaixo (a profundidade), face clara com luz no
// topo; `ativa` = afundada (play tocando, letras abertas). `cor` tinge o icone.
// `b` = 1: o toque veio da janela do cassete / do disco (sem o clique da tecla).
static void ptHw(int i, int b) {
  static const int M[8] = { 0, 1, 2, 17, 3, 6, 7, 15 };
  if (i < 0 || i >= 8) return;
  hwSomTecla(i, !b);
  if (i == 5) { hwGavetaAbrir(2); return; }   // Letras e Fila: a gaveta de metal
  if (i == 6) { hwGavetaAbrir(1); return; }
  ptCtrl(M[i], 0);
}
static void hwTeclaDesenhar(GfxRect r, const char *icone, const char *rotulo, int foc, int ativa, const float *cor) {
  float rr = hwR(r, fminf(12.0f, r.h * 0.20f));
  float prof = fmaxf(4.0f, r.h * 0.09f), afunda = ativa ? prof * 0.45f : 0.0f;
  gfx_cor((GfxRect){r.x, r.y + prof, r.w, r.h}, rr, 0.06f, 0.06f, 0.07f, 0.95f);
  GfxRect f = { r.x, r.y + afunda, r.w, r.h };
  float base = ativa ? 0.76f : 0.87f;
  gfx_cor(f, rr, base, base - 0.01f, base - 0.03f, 1.0f);
  gfx_brilho_topo(f, rr, 0.50f, 1, 1, 1, 0.55f);
  if (!fraco()) gfx_veu_base(f, rr, 0.30f, 0.14f);
  gfx_anel(f, rr, 1.2f, 0, 0, 0, 0.28f);
  if (foc) gfx_anel_fora(f, rr, 3.0f, 3.5f, 1, 1, 1, 0.98f);
  if (icone) {
    float is = fminf(r.h * 0.40f, r.w * 0.50f);
    gfx_icone((GfxRect){f.x + (f.w - is) * 0.5f, f.y + (f.h - is) * 0.5f, is, is}, icone,
              cor ? cor[0] : 0.16f, cor ? cor[1] : 0.16f, cor ? cor[2] : 0.17f, 1.0f);
  } else if (rotulo) {
    // A maquina encolhe com a gaveta aberta: a fonte desce antes das reticencias.
    TxtEstilo fo = TXT_G21B;
    if (txt_largura_cru(fo, rotulo) > f.w - 10.0f) fo = TXT_G16B;
    if (txt_largura_cru(fo, rotulo) > f.w - 10.0f) fo = TXT_CAPTION;
    dTxtC(fo, rotulo, f.x + f.w * 0.5f, f.y + f.h * 0.5f, f.w - 10.0f, 40, 40, 44, 255);
  }
}
static void hwTecla(GfxRect r, const char *icone, const char *rotulo, int idx, int ativa, const float *cor) {
  hwTeclaDesenhar(r, icone, rotulo, zona == ST_Z_CONTROLES && focoIdx == idx && !hwGaveta, ativa, cor);
  alvo(r, NULL, ptHw, idx, 0);
}

// As 8 teclas, de `ini` a ini+qtd-1, numa grade de `cols` colunas em K:
// 0 anterior, 1 tocar/pausar, 2 proxima, 3 parar, 4 favorito, 5 letras, 6 fila, 7 mais.
static void hwTeclas(GfxRect K, int ini, int qtd, int cols, float gap, const StNP *n) {
  static const float VERM[3] = { 0.86f, 0.20f, 0.32f };
  int lin = (qtd + cols - 1) / cols;
  float kw = (K.w - gap * (cols - 1)) / cols, kh = (K.h - gap * (lin - 1)) / lin;
  for (int j = 0; j < qtd; j++) {
    int i = ini + j;
    GfxRect r = { K.x + (j % cols) * (kw + gap), K.y + (j / cols) * (kh + gap), kw, kh };
    switch (i) {
      case 0: hwTecla(r, "lms_rewind", NULL, i, 0, NULL); break;
      case 1: hwTecla(r, n->tocando ? "pl_pause-f" : "pl_play-f", NULL, i, n->tocando, NULL); break;
      case 2: hwTecla(r, "lms_forward", NULL, i, 0, NULL); break;
      case 3: hwTecla(r, "aj_square", NULL, i, 0, NULL); break;
      case 4: hwTecla(r, n->salvo ? "lms_heart" : "aj_heart", NULL, i, n->salvo, n->salvo ? VERM : NULL); break;
      case 5: hwTecla(r, NULL, i18n("Letras"), i, hwGaveta == 2, NULL); break;
      case 6: hwTecla(r, NULL, i18n("Fila"), i, hwGaveta == 1, NULL); break;
      default: hwTecla(r, "aj_ellipsis", NULL, i, 0, NULL); break;
    }
  }
}

// VU ambar iluminado por tras: escala de 9 tracos (os 2 ultimos vermelhos),
// ponteiro preto girando no pivo da base e o vidro por cima.
static void hwVU(GfxRect r, float v) {
  float rr = hwR(r, fminf(10.0f, r.h * 0.12f));
  GfxRect mold = { r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f };
  gfx_cor(mold, hwR(mold, fminf(13.0f, r.h * 0.15f)), 0.05f, 0.05f, 0.06f, 1.0f);
  gfx_cor(r, rr, 0.90f, 0.60f, 0.19f, 1.0f);
  gfx_luz_canto(r, rr, r.w * 0.5f, r.h * 1.05f, r.w * 0.80f, 1.0f, 0.93f, 0.62f, 0.75f);
  float px = r.x + r.w * 0.5f, py = r.y + r.h * 0.96f, L = r.h * 0.86f;
  for (int k = 0; k < 9; k++) {
    float a = -0.80f + 1.60f * k / 8.0f, th = L * ((k & 1) ? 0.07f : 0.12f);
    int verm = k >= 7;
    gfx_girar(a, px, py);
    gfx_cor((GfxRect){px - 1.2f, py - L * 0.97f, 2.4f, th}, 0.0f, verm ? 0.70f : 0.22f, verm ? 0.12f : 0.14f,
            verm ? 0.08f : 0.06f, 0.85f);
    gfx_sem_girar();
  }
  if (v < 0.0f) v = 0.0f;
  if (v > 1.0f) v = 1.0f;
  gfx_girar(-0.80f + 1.60f * v, px, py);
  gfx_cor((GfxRect){px - 1.5f, py - L * 0.92f, 3.0f, L * 0.92f}, 0.0f, 0.07f, 0.06f, 0.05f, 1.0f);
  gfx_sem_girar();
  { float cw = r.h * 0.26f, ch = r.h * 0.13f;
    gfx_cor((GfxRect){px - cw * 0.5f, r.y + r.h - ch, cw, ch}, 0.45f, 0.10f, 0.09f, 0.08f, 1.0f); }
  gfx_brilho_topo(r, rr, 0.40f, 1, 1, 1, 0.22f);
}
static void hwVUs(GfxRect V, float u) {
  float gap = 20.0f * u, w = (V.w - gap) * 0.5f;
  hwVU((GfxRect){V.x, V.y, w, V.h}, hwVu[0]);
  hwVU((GfxRect){V.x + w + gap, V.y, w, V.h}, hwVu[1]);
}

// Visor escuro: (capa), titulo, artista, qualidade em verde e progresso ambar
// (toque busca; foco na barra = Esquerda/Direita andam 10 s). Some o que nao cabe.
static void hwDisplay(GfxRect D, const StNP *n, int comArte) {
  float rr = hwR(D, 12.0f);
  gfx_cor(D, rr, 0.035f, 0.045f, 0.055f, 1.0f);
  gfx_brilho_topo(D, rr, 0.30f, 1, 1, 1, 0.04f);
  gfx_anel(D, rr, 1.5f, 1, 1, 1, 0.09f);
  float p = fminf(22.0f, fmaxf(12.0f, D.h * 0.13f)), x = D.x + p, w = D.w - 2.0f * p, alt = D.h - 2.0f * p;
  if (comArte && alt > 24.0f) {
    desenharCapa((GfxRect){x, D.y + p, alt, alt}, 0.12f, n->curl, 0);
    x += alt + p; w -= alt + p;
  }
  if (w < 40.0f) return;
  float hT = altTxt(TXT_G30B), hA = altTxt(TXT_BODY), hQ = altTxt(TXT_CAPTION), hB = 16.0f;
  int comArt = alt >= hT + hA + hQ + 8.0f;
  int comBarra = alt >= hT + (comArt ? hA : 0.0f) + hQ + hB + 12.0f;
  float tot = hT + (comArt ? hA : 0.0f) + hQ + 6.0f + (comBarra ? hB : 0.0f);
  float y = D.y + (D.h - tot) * 0.5f;
  dTxtLim(TXT_G30B, n->tem ? n->cur.titulo : i18n("Nada tocando"), x, y, w, 245, 246, 244, 255);
  y += hT;
  if (comArt) { dTxtLim(TXT_BODY, n->tem ? n->cur.canal : "", x, y, w, 190, 194, 192, 240); y += hA; }
  y += 6.0f;
  { char q[200];
    const char *b = n->badgeLongo[0] ? n->badgeLongo : n->badge;
    if (b[0] && n->hiRes) snprintf(q, sizeof q, "Hi-Res \xc2\xb7 %s", b);
    else snprintf(q, sizeof q, "%s", b);
    if (n->dur > 0.5) {
      size_t l = strlen(q);
      snprintf(q + l, sizeof q - l, "%s%s / %s", l ? " \xc2\xb7 " : "", n->tPos, n->tDur);
    }
    dTxtLim(TXT_CAPTION, q, x, y, w, 120, 224, 150, 255); }
  y += hQ;
  if (!comBarra) return;
  hwBarraVis = 1;
  GfxRect bar = { x, y + hB - 6.0f, w, 6.0f };
  float frac = fitaFrac(n);
  gfx_cor(bar, 0.5f, 1, 1, 1, 0.12f);
  if (frac > 0.0f) gfx_cor((GfxRect){bar.x, bar.y, fmaxf(bar.h, bar.w * frac), bar.h}, 0.5f, 0.96f, 0.72f, 0.28f, 1.0f);
  if (zona == ST_Z_BARRA) gfx_anel_fora((GfxRect){bar.x - 6, bar.y - 8, bar.w + 12, bar.h + 16}, 0.5f, 2.0f, 2.5f, 1, 1, 1, 0.96f);
  if (n->dur > 1.0) {
    float segW = bar.w / 20.0f, hitH = fmaxf(bar.h + 28.0f, toqueMin());
    for (int s = 0; s < 20; s++)
      ponteiro_alvo(bar.x + s * segW, bar.y + bar.h * 0.5f - hitH * 0.5f, segW, hitH, NULL, ptBuscarBarra, s * 50 + 25, 0);
  }
}

// --- As maquinas (o miolo de cada uma num retangulo C) -------------------------
// Cubo do cassete: anel claro com 6 dentes (3 barras giradas) e o furo escuro.
static void hwCubo(float cx, float cy, float r, float ang) {
  gfx_cor((GfxRect){cx - r, cy - r, r * 2.0f, r * 2.0f}, 0.5f, 0.86f, 0.86f, 0.84f, 1.0f);
  float ri = r * 0.72f;
  gfx_cor((GfxRect){cx - ri, cy - ri, ri * 2.0f, ri * 2.0f}, 0.5f, 0.20f, 0.16f, 0.15f, 1.0f);
  for (int k = 0; k < 3; k++) {
    gfx_girar(ang + (float)k * 1.0471976f, cx, cy);
    gfx_cor((GfxRect){cx - ri, cy - r * 0.09f, ri * 2.0f, r * 0.18f}, 0.0f, 0.82f, 0.82f, 0.80f, 1.0f);
    gfx_sem_girar();
  }
  float rc = r * 0.30f;
  gfx_cor((GfxRect){cx - rc, cy - rc, rc * 2.0f, rc * 2.0f}, 0.5f, 0.12f, 0.10f, 0.10f, 1.0f);
}

// Janela do toca-fitas: o cassete com a capa no rotulo, a janela da fita com os
// rolos (o da esquerda esvazia com o progresso) e os dois cubos girando.
static void hwCassete(GfxRect C, float u, const StNP *n) {
  float rr = hwR(C, 16.0f * u);
  int red = animRed();
  gfx_cor(C, rr, 0.12f, 0.12f, 0.13f, 1.0f);
  gfx_anel(C, rr, 2.0f, 1, 1, 1, 0.14f);
  GfxRect K = { C.x + 16.0f * u, C.y + 16.0f * u, C.w - 32.0f * u, C.h - 32.0f * u };
  float rk = hwR(K, 12.0f * u);
  desenharCapa(K, rk, n->curl, 0);
  gfx_cor(K, rk, palAtual.fundo[0] * 0.5f, palAtual.fundo[1] * 0.5f, palAtual.fundo[2] * 0.5f, 0.20f);
  float jw = K.w * 0.74f, jh = K.h * 0.30f;
  GfxRect J = { K.x + (K.w - jw) * 0.5f, K.y + K.h * 0.30f, jw, jh };
  gfx_cor(J, 0.5f, 0.15f, 0.09f, 0.09f, 0.94f);
  float frac = fitaFrac(n), hr = jh * 0.34f, rMin = hr * 1.08f, rMax = jh * 0.48f;
  float cx1 = J.x + jh * 0.58f, cx2 = J.x + J.w - jh * 0.58f, cy = J.y + jh * 0.5f;
  float rE = rMin + (rMax - rMin) * (1.0f - frac), rD = rMin + (rMax - rMin) * frac;
  gfx_cor((GfxRect){cx1 - rE, cy - rE, rE * 2.0f, rE * 2.0f}, 0.5f, 0.33f, 0.21f, 0.12f, 1.0f);
  gfx_cor((GfxRect){cx2 - rD, cy - rD, rD * 2.0f, rD * 2.0f}, 0.5f, 0.33f, 0.21f, 0.12f, 1.0f);
  hwCubo(cx1, cy, hr, red ? 0.0f : fitaAng * 1.18f);
  hwCubo(cx2, cy, hr, red ? 0.0f : fitaAng * 0.92f);
  gfx_anel(J, 0.5f, 1.5f, 0, 0, 0, 0.50f);
  dTxtC(TXT_G21B, n->tem ? n->cur.titulo : "", K.x + K.w * 0.5f, K.y + K.h * 0.84f, K.w * 0.80f, 255, 248, 240, 255);
  gfx_brilho_topo(C, rr, 0.45f, 1, 1, 1, 0.07f);
  alvo(C, NULL, ptHw, 1, 1);
}

// Gravador de rolo: os carreteis da Fita lado a lado (capa nos dois cubos), o
// caminho da fita por baixo (guias, cabeca e LED). Toque num carretel = 10 s.
static void hwRolo(GfxRect C, float u, const StNP *n) {
  float d = fminf(C.h * 0.70f, C.w * 0.46f);
  float cx1 = C.x + C.w * 0.25f, cx2 = C.x + C.w * 0.75f, cy = C.y + d * 0.5f + 6.0f * u;
  float frac = fitaFrac(n), cE = 1.0f - frac, cD = frac;
  int red = animRed();
  float aE = red ? 0.0f : fitaAng * 1.18f, aD = red ? 0.0f : fitaAng * 0.92f;
  float baseR = cy + d * 0.5f, yG = baseR + (C.y + C.h - baseR) * 0.55f;
  float gx[2] = { cx1 - d * 0.30f, cx2 + d * 0.30f }, gy[2] = { yG, yG };
  desenharCaminhoFita(cx1, cy, fitaRaioRolo(d, cE), -1, cx2, cy, fitaRaioRolo(d, cD), -1, gx, gy, 2, d, 1.0f);
  desenharCabecaFita((cx1 + cx2) * 0.5f, yG + d * 0.025f, d, 0.0f, 1.0f);
  desenharLedFita(cx1 + d * 0.36f, yG - d * 0.06f, d, n->tocando, 1.0f);
  desenharCarretel(cx1, cy, d, cE, aE, 1, n->curl, 1.0f);
  desenharCarretel(cx2, cy, d, cD, aD, 1, n->curl, 1.0f);
  fitaFocoEToque(cx1, cy, d, cx2, cy, d, n);
}

// Toca-discos: prato de metal e o disco do visual Vinil (rotulo com a capa
// girando e o braco cromado que desce tocando).
static void hwToca(GfxRect C, float u, const StNP *n) {
  (void)u;
  float d = fminf(C.h * 0.90f, C.w / 1.16f);
  float cx = C.x + (C.w - d * 1.12f) * 0.5f + d * 0.5f, cy = C.y + C.h * 0.5f, dp = d * 1.06f;
  GfxRect pr = { cx - dp * 0.5f, cy - dp * 0.5f, dp, dp };
  gfx_cor(pr, 0.5f, 0.55f, 0.54f, 0.52f, 1.0f);
  gfx_luz_canto(pr, 0.5f, dp * 0.30f, dp * 0.20f, dp * 0.90f, 1, 1, 1, 0.18f);
  gfx_anel(pr, 0.5f, 2.0f, 0, 0, 0, 0.35f);
  desenharVinil(n, cx, cy, d, animRed());
  alvo(pr, NULL, ptHw, 1, 1);
}

// Alto-falante do radio: aro de metal, tela preta, cone em aneis concentricos
// que pulsam um pouco com o nivel, e a calota.
static void hwFalante(float cx, float cy, float d, float pulso) {
  GfxRect o = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  gfx_cor(o, 0.5f, 0.16f, 0.16f, 0.17f, 1.0f);
  gfx_anel(o, 0.5f, fmaxf(3.0f, d * 0.02f), 0.55f, 0.55f, 0.56f, 0.90f);
  float dg = d * 0.86f;
  gfx_cor((GfxRect){cx - dg * 0.5f, cy - dg * 0.5f, dg, dg}, 0.5f, 0.03f, 0.03f, 0.035f, 1.0f);
  float dc = dg * pulso;
  for (int k = 0; k < 4; k++) {
    float rk = dc * (0.88f - k * 0.17f);
    gfx_anel((GfxRect){cx - rk * 0.5f, cy - rk * 0.5f, rk, rk}, 0.5f, fmaxf(1.5f, d * 0.008f), 1, 1, 1, 0.08f);
  }
  float dd = d * 0.14f * pulso;
  GfxRect cap = { cx - dd * 0.5f, cy - dd * 0.5f, dd, dd };
  gfx_cor(cap, 0.5f, 0.13f, 0.13f, 0.14f, 1.0f);
  gfx_luz_canto(cap, 0.5f, dd * 0.35f, dd * 0.30f, dd * 0.9f, 1, 1, 1, 0.25f);
}
// Porta do cassete do radio, com os dois cubos. Toque = tocar/pausar.
static void hwPorta(GfxRect P, float u, const StNP *n) {
  float rr = hwR(P, 12.0f * u);
  int red = animRed();
  gfx_cor(P, rr, 0.38f, 0.38f, 0.39f, 1.0f);
  gfx_brilho_topo(P, rr, 0.50f, 1, 1, 1, 0.15f);
  gfx_anel(P, rr, 1.5f, 0, 0, 0, 0.35f);
  GfxRect J = { P.x + 14.0f * u, P.y + 14.0f * u, P.w - 28.0f * u, P.h - 28.0f * u };
  gfx_cor(J, hwR(J, 8.0f * u), 0.20f, 0.20f, 0.21f, 0.95f);
  float r = fminf(J.h * 0.28f, J.w * 0.09f);
  hwCubo(J.x + J.w * 0.38f, J.y + J.h * 0.5f, r, red ? 0.0f : fitaAng * 1.18f);
  hwCubo(J.x + J.w * 0.62f, J.y + J.h * 0.5f, r, red ? 0.0f : fitaAng * 0.92f);
  alvo(P, NULL, ptHw, 1, 1);
  (void)n;
}
static void hwFalantes(GfxRect C, float pulso) {
  float d = fminf(C.h * 0.94f, C.w * 0.25f);
  hwFalante(C.x + d * 0.55f, C.y + C.h * 0.5f, d, pulso);
  hwFalante(C.x + C.w - d * 0.55f, C.y + C.h * 0.5f, d, pulso);
}
// Alca do radio (so a parte de cima aparece: o corpo cobre o resto).
static void hwAlca(GfxRect A, float u) {
  gfx_anel(A, hwR(A, 22.0f * u), fmaxf(6.0f, 12.0f * u), 0.42f, 0.42f, 0.43f, 1.0f);
  gfx_anel(A, hwR(A, 22.0f * u), 1.5f, 1, 1, 1, 0.18f);
}

// Fundo: escuro, tingido pelas cores da capa, com a luz quente no alto.
static void hwFundo(float W, float H) {
  const float *f = palAtual.fundo, *br = palAtual.brilho;
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0.045f + f[0] * 0.45f, 0.040f + f[1] * 0.45f, 0.040f + f[2] * 0.45f, 1.0f);
  if (!gfx_efeitos_minimos())
    gfx_rect((GfxRect){W * 0.05f, -H * 0.55f, W * 0.90f, H * 1.05f}, 0, GFX_SOMBRA, 0.75f, 0, 0, 0.5f,
             br[0], br[1], br[2], fraco() ? 0.22f : 0.30f);
}

static const char *hwNomeMaquina(int m) {
  static const char *const N[4] = { "Toca-fitas", "Gravador de rolo", "Toca-discos", "Rádio portátil" };
  return i18n(N[m >= 0 && m < 4 ? m : 0]);
}
static void ptHwMaquina(int a, int b) { (void)a; (void)b; ajustes_lm_definir_maquina((ajustes_lm_maquina() + 1) % 4); }

// A maquina inteira na TV / paisagem, como no mockup (grade de 1000 de largura).
static void hwMaquinaTV(int maq, GfxRect B, float u, const StNP *n) {
  float gap = 10.0f * u;
  if (maq == 3) {   // Radio portatil
    hwAlca(hwRet(B, u, 158, 0, 684, 90), u);
    GfxRect corpo = hwRet(B, u, 0, 40, 1000, 520);
    hwChassi(corpo, u);
    float pulso = animRed() ? 1.0f : 1.0f + 0.07f * hwGrave;
    hwFalantes(hwRet(B, u, 14, 70, 972, 460), pulso);
    hwDisplay(hwRet(B, u, 285, 96, 430, 96), n, 1);
    // Os dois VUs ambar ladeando o visor, acima dos alto-falantes.
    hwVU(hwRet(B, u, 115, 98, 150, 74), hwVu[0]);
    hwVU(hwRet(B, u, 735, 98, 150, 74), hwVu[1]);
    hwPorta(hwRet(B, u, 285, 206, 430, 104), u, n);
    hwTeclas(hwRet(B, u, 305, 328, 390, 58), 0, 4, 4, gap, n);
    hwTeclas(hwRet(B, u, 305, 398, 390, 58), 4, 4, 4, gap, n);
    { float lw = txt_tracking(TXT_G16B, "LEGACY+", 0, 0, 0, -1.0f, 0, 1.0f, 3.0f);
      hwMarca(B.x + 500.0f * u - lw * 0.5f, B.y + 484.0f * u); }
    return;
  }
  hwChassi(B, u);
  if (maq == 0) {
    hwMarca(B.x + 32.0f * u, B.y + 30.0f * u);
    hwCassete(hwRet(B, u, 32, 64, 432, 286), u, n);
    hwTeclas(hwRet(B, u, 32, 372, 432, 62), 0, 4, 4, gap, n);
    hwVUs(hwRet(B, u, 492, 32, 470, 100), u);
    hwDisplay(hwRet(B, u, 492, 148, 470, 146), n, 0);
    hwTeclas(hwRet(B, u, 492, 312, 470, 62), 4, 4, 4, gap, n);
  } else if (maq == 1) {
    hwMarca(B.x + 32.0f * u, B.y + 30.0f * u);
    hwRolo(hwRet(B, u, 32, 60, 520, 380), u, n);
    hwTeclas(hwRet(B, u, 48, 440, 488, 62), 0, 4, 4, gap, n);
    hwVUs(hwRet(B, u, 578, 32, 384, 100), u);
    hwDisplay(hwRet(B, u, 578, 148, 384, 140), n, 0);
    hwTeclas(hwRet(B, u, 578, 306, 384, 62), 4, 4, 4, gap, n);
  } else {
    hwToca(hwRet(B, u, 16, 16, 488, 488), u, n);
    hwMarca(B.x + 518.0f * u, B.y + 30.0f * u);
    hwVUs(hwRet(B, u, 518, 62, 444, 100), u);
    hwDisplay(hwRet(B, u, 518, 178, 444, 110), n, 0);
    hwTeclas(hwRet(B, u, 518, 306, 444, 62), 0, 4, 4, gap, n);
    hwTeclas(hwRet(B, u, 518, 384, 444, 62), 4, 4, 4, gap, n);
  }
}

// Telefone em pe: so a maquina no corpo (VUs embaixo dela); visor e teclas saem.
static void hwMaquinaRetrato(int maq, GfxRect B, float u, const StNP *n) {
  if (maq == 3) {
    hwAlca(hwRet(B, u, 160, 0, 680, 90), u);
    GfxRect corpo = hwRet(B, u, 0, 40, 1000, 430);
    hwChassi(corpo, u);
    float pulso = animRed() ? 1.0f : 1.0f + 0.07f * hwGrave;
    { GfxRect C = hwRet(B, u, 20, 80, 960, 350);
      float d = fminf(C.h * 0.94f, C.w * 0.30f);
      hwFalante(C.x + d * 0.55f, C.y + C.h * 0.5f, d, pulso);
      hwFalante(C.x + C.w - d * 0.55f, C.y + C.h * 0.5f, d, pulso); }
    hwPorta(hwRet(B, u, 340, 130, 320, 190), u, n);
    hwVUs(hwRet(B, u, 350, 334, 300, 64), u);   // os VUs embaixo da porta, entre os falantes
    { float lw = txt_tracking(TXT_G16B, "LEGACY+", 0, 0, 0, -1.0f, 0, 1.0f, 3.0f);
      hwMarca(B.x + 500.0f * u - lw * 0.5f, B.y + 416.0f * u); }
    return;
  }
  hwChassi(B, u);
  hwMarca(B.x + 40.0f * u, B.y + 22.0f * u);
  if (maq == 0) {
    hwCassete(hwRet(B, u, 40, 64, 920, 560), u, n);
    hwVUs(hwRet(B, u, 40, 652, 920, 190), u);
  } else if (maq == 1) {
    hwRolo(hwRet(B, u, 20, 60, 960, 620), u, n);
    hwVUs(hwRet(B, u, 40, 700, 920, 160), u);
  } else {
    hwToca(hwRet(B, u, 30, 60, 940, 600), u, n);
    hwVUs(hwRet(B, u, 40, 690, 920, 160), u);
  }
}

// --- A GAVETA DE METAL (Fila / Letras) -------------------------------------------
// Alvo de toque recortado na faixa visivel (o resto da gaveta ainda esta dentro
// da maquina), >= 44 dp no telefone.
static void hwAlvoFaixa(GfxRect r, float y0, float y1, PonteiroFn fn, int a, int b) {
  float m = toqueMin();
  if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
  if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y1, NULL, fn, a, b);
}

// O miolo em A (posicao final, presa a frente da gaveta), visivel entre y0 e y1:
// a musica atual no alto (capa, titulo, artista, o nome gravado e a tecla
// Fechar) e, no visor escuro embaixo, a fila (A seguir) ou a letra.
static void hwGavetaMiolo(GfxRect A, float y0, float y1, const StNP *n) {
  if (y1 - y0 < 4.0f) return;
  int tipo = hwGavetaTipo;
  float hT = altTxt(TXT_G26B), hA = altTxt(TXT_CAPTION);
  float kd = fmaxf(56.0f, toqueMin());
  float hh = fmaxf(hT + hA + 20.0f, kd);
  gfx_recorte(A.x - 12.0f, y0, A.w + 24.0f, y1 - y0);
  // Tecla Fechar (metal, como as da maquina).
  GfxRect kf = { A.x + A.w - kd, A.y + (hh - kd) * 0.5f, kd, kd };
  hwTeclaDesenhar(kf, "aj_x", NULL, hwGaveta && hwGavFoco < 0, 0, NULL);
  hwAlvoFaixa(kf, y0, y1, ptHwFecharGaveta, 0, 0);
  float x = A.x, w = A.w - kd - 16.0f;
  // O nome gravado no metal (FILA / LETRAS), se sobra lugar.
  { const char *rot = tipo == 2 ? i18n("Letras") : i18n("Fila");
    char up[64]; size_t i;
    for (i = 0; i < sizeof up - 1 && rot[i]; i++) up[i] = (char)toupper((unsigned char)rot[i]);
    up[i] = 0;
    float lw = txt_tracking(TXT_G16B, up, 0, 0, 0, -1.0f, 0, 1.0f, 3.0f);
    if (w > lw + 320.0f) {
      txt_tracking(TXT_G16B, up, 206, 206, 200, x + w - lw, A.y + (hh - altTxt(TXT_G16B)) * 0.5f, 0.92f, 3.0f);
      w -= lw + 24.0f;
    } }
  // A musica atual.
  if (n->tem) {
    float ad = hh - 8.0f;
    desenharCapa((GfxRect){x, A.y + 4.0f, ad, ad}, 0.12f, n->curl, 0);
    x += ad + 16.0f; w -= ad + 16.0f;
  }
  { float ty = A.y + (hh - hT - hA) * 0.5f;
    dTxtLim(TXT_G26B, n->tem ? n->cur.titulo : i18n("Nada tocando"), x, ty, w, 244, 244, 240, 255);
    if (n->tem) dTxtLim(TXT_CAPTION, n->cur.canal, x, ty + hT, w, 190, 192, 190, 240); }
  // O sulco gravado embaixo do cabecalho.
  gfx_cor((GfxRect){A.x, A.y + hh + 6.0f, A.w, 1.5f}, 0.0f, 0, 0, 0, 0.35f);
  gfx_cor((GfxRect){A.x, A.y + hh + 7.5f, A.w, 1.0f}, 0.0f, 1, 1, 1, 0.18f);
  GfxRect L = { A.x, A.y + hh + 16.0f, A.w, A.h - hh - 16.0f };
  if (L.h > 20.0f) {
    float rr = hwR(L, 14.0f);
    gfx_cor(L, rr, 0.035f, 0.045f, 0.055f, 0.96f);
    gfx_anel(L, rr, 1.5f, 1, 1, 1, 0.09f);
  }
  gfx_sem_recorte();
  if (L.h <= 20.0f) return;
  float ly = L.y + 8.0f, lh = L.h - 16.0f;
  float cy0 = fmaxf(ly, y0), cy1 = fminf(ly + lh, y1);
  if (tipo == 2) {   // Letras: a mesma lista da folha Letras
    if (cy1 - cy0 > 24.0f) letraLista(L.x, L.w, cy0, cy1 - cy0);
    return;
  }
  LtItem seg[LM_FILA_MAX];
  int nSeg = lmus_a_seguir(seg, LM_FILA_MAX);
  char cbuf[640];
  hwGavN = nSeg;
  if (hwGavFoco >= nSeg) hwGavFoco = nSeg - 1;
  float rowH = fmaxf(fmaxf(76.0f, altTxt(TXT_G21B) + hA + 24.0f), toqueMin() + 8.0f);
  hwGavMaxScroll = nSeg * rowH > lh ? nSeg * rowH - lh : 0.0f;
  if (hwGavFocoMudou && hwGavFoco >= 0) {
    float ay = hwGavFoco * rowH;
    if (ay < hwGavScroll) hwGavScroll = ay;
    if (ay + rowH > hwGavScroll + lh) hwGavScroll = ay + rowH - lh;
  }
  hwGavFocoMudou = 0;
  if (hwGavScroll > hwGavMaxScroll) hwGavScroll = hwGavMaxScroll;
  if (hwGavScroll < 0.0f) hwGavScroll = 0.0f;
  if (cy1 - cy0 < 2.0f) return;
  gfx_recorte(L.x + 4.0f, cy0, L.w - 8.0f, cy1 - cy0);
  if (nSeg == 0) {
    dTxtC(TXT_BODY, i18n("Nada na fila."), L.x + L.w * 0.5f, ly + fminf(lh * 0.5f, 60.0f), L.w - 40.0f, 170, 186, 182, 230);
  }
  float hN = altTxt(TXT_G21B);
  for (int i = 0; i < nSeg; i++) {
    float ry = ly + i * rowH - hwGavScroll;
    if (ry + rowH < cy0 || ry > cy1) continue;
    GfxRect rr = { L.x + 10.0f, ry, L.w - 20.0f, rowH - 6.0f };
    int foc = hwGaveta == 1 && hwGavFoco == i;
    if (foc) {
      gfx_cor(rr, hwR(rr, 10.0f), 0.96f, 0.72f, 0.28f, 0.16f);
      gfx_anel_fora(rr, hwR(rr, 10.0f), 3.0f, 3.0f, 1, 1, 1, 0.98f);
    }
    // O numero em ambar, como no visor.
    char nb[12]; snprintf(nb, sizeof nb, "%d", i + 1);
    float nw = largTxt(TXT_G21B, "00") + 12.0f;
    dTxtC(TXT_G21B, nb, rr.x + nw * 0.5f + 4.0f, rr.y + rr.h * 0.5f, 0, 245, 184, 72, 255);
    float ad = rr.h - 16.0f;
    desenharCapa((GfxRect){rr.x + nw + 8.0f, rr.y + 8.0f, ad, ad}, 0.12f, capaDeItem(&seg[i], cbuf, sizeof cbuf), 0);
    float tx = rr.x + nw + ad + 26.0f, tw = rr.x + rr.w - 12.0f - tx;
    float ty = rr.y + (rr.h - hN - hA) * 0.5f;
    dTxtLim(TXT_G21B, seg[i].titulo, tx, ty, tw, 245, 246, 244, 255);
    dTxtLim(TXT_CAPTION, seg[i].canal, tx, ty + hN, tw, 170, 186, 182, 230);
    ponteiro_alvo_faixa(rr.x, rr.y, rr.w, rr.h, cy0, cy1, NULL, ptHwGavetaIr, i, 0);
  }
  gfx_sem_recorte();
}

// TV / paisagem: a gaveta sai de BAIXO da maquina (desenhada antes dela; a
// maquina encolhe e sobe para abrir o espaco). O miolo anda preso a frente.
static void hwGavetaTV(GfxRect B, float u, float gavH, float W, const StNP *n) {
  float dw = fmaxf(B.w * 0.90f, fminf(W - 96.0f, 760.0f));
  if (dw > W - 32.0f) dw = W - 32.0f;
  float gx = B.x + (B.w - dw) * 0.5f, base = B.y + B.h, frente = base + gavH * hwGavetaT;
  float lip = 24.0f, fh = 34.0f;
  GfxRect G = { gx, base - lip, dw, frente - base + lip };
  if (G.h < lip + 2.0f) return;
  hwChassi(G, u);
  if (frente - fh > base) {   // a frente: faixa mais escura com o puxador
    GfxRect F = { gx + 10.0f, frente - fh, dw - 20.0f, fh - 8.0f };
    gfx_cor(F, hwR(F, 8.0f), 0.13f, 0.13f, 0.14f, 1.0f);
    gfx_anel(F, hwR(F, 8.0f), 1.0f, 1, 1, 1, 0.10f);
    float pw = fminf(220.0f, dw * 0.30f);
    GfxRect P = { gx + (dw - pw) * 0.5f, F.y + (F.h - 10.0f) * 0.5f, pw, 10.0f };
    gfx_cor(P, 0.5f, 0.70f, 0.70f, 0.71f, 1.0f);
    gfx_brilho_topo(P, 0.5f, 0.6f, 1, 1, 1, 0.45f);
  }
  float pad = 24.0f;
  GfxRect A = { gx + pad, frente - gavH + 14.0f, dw - 2.0f * pad, gavH - 14.0f - fh - 12.0f };
  hwGavetaMiolo(A, base, frente - fh, n);
}

// Telefone em pe: a gaveta sobe da borda de baixo, por cima de tudo (camada
// propria; toque fora fecha).
static void hwGavetaFolha(float W, float H, float u, const StNP *n) {
  float t = hwGavetaT, gavH = fminf(H * 0.70f, H - 150.0f);
  ponteiro_camada();
  ponteiro_rolagem(stRolar);
  ponteiro_alvo(0, 0, W, H, NULL, ptHwFecharGaveta, 0, 0);
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0, 0, 0, 0.50f * t);
  float y = H - gavH * t;
  GfxRect G = { 8.0f, y, W - 16.0f, gavH + 40.0f };
  ponteiro_alvo(G.x, G.y, G.w, G.h, NULL, NULL, 0, 0);
  hwChassi(G, u);
  { float pw = fminf(120.0f, G.w * 0.30f);
    GfxRect P = { (W - pw) * 0.5f, y + 12.0f, pw, 8.0f };
    gfx_cor(P, 0.5f, 0.62f, 0.62f, 0.63f, 1.0f); }
  GfxRect A = { G.x + 16.0f, y + 32.0f, G.w - 32.0f, gavH - 32.0f - 20.0f };
  hwGavetaMiolo(A, y, H, n);
}

// --- D-pad ---------------------------------------------------------------------------
// Duas linhas empilhadas no toca-discos, no radio e no telefone; lado a lado no
// toca-fitas e no gravador de rolo na TV.
static int hwEmLinhas(void) { return retrato() || ajustes_lm_maquina() >= 2; }

// O foco nas teclas: setas andam pela grade (nunca buscam); Cima da linha de
// cima sobe ao seletor de estilo; Baixo da de baixo desce a barra do visor, so
// se ela esta na tela. Na barra, Esquerda/Direita andam 10 s.
static void hwNavTeclas(SDL_Keycode k) {
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (zona == ST_Z_BARRA && hwBarraVis) {
    if (k == SDLK_LEFT) ptFita(-1, 0);
    else if (k == SDLK_RIGHT) ptFita(1, 0);
    else if (k == SDLK_UP) zona = ST_Z_CONTROLES;
    else if (ok) ptHw(1, 0);
    return;
  }
  zona = ST_Z_CONTROLES;
  if (focoIdx < 0 || focoIdx > 7) focoIdx = 1;
  int dir = k == SDLK_UP ? LMS_HW_CIMA : k == SDLK_DOWN ? LMS_HW_BAIXO
          : k == SDLK_LEFT ? LMS_HW_ESQ : k == SDLK_RIGHT ? LMS_HW_DIR : -1;
  if (dir < 0) { if (ok) ptHw(focoIdx, 0); return; }
  int nv = focoIdx, r = lms_hw_nav(focoIdx, dir, hwEmLinhas(), hwBarraVis, &nv);
  focoIdx = nv;
  if (r == LMS_HW_TOPO) { zona = ST_Z_TOPO; cursorTopo = 4; }
  else if (r == LMS_HW_BARRA) zona = ST_Z_BARRA;
}

// Gaveta aberta: Fila = Cima/Baixo andam (Cima da primeira vai a Fechar), OK
// toca; Letras = Cima/Baixo rolam, OK fecha. Voltar fecha (lmstudio_ui_evento).
static void hwNavGaveta(SDL_Keycode k) {
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (hwGaveta == 2) {
    if (k == SDLK_UP || k == SDLK_DOWN) {
      letraScroll += k == SDLK_UP ? -72.0f : 72.0f;
      if (letraScroll < 0.0f) letraScroll = 0.0f;
      letraManualAte = SDL_GetTicks() + 5000u;
    } else if (ok) hwGaveta = 0;
    return;
  }
  if (k == SDLK_UP) { if (hwGavFoco >= 0) hwGavFoco--; hwGavFocoMudou = 1; }
  else if (k == SDLK_DOWN) { if (hwGavFoco < hwGavN - 1) hwGavFoco++; hwGavFocoMudou = 1; }
  else if (ok) { if (hwGavFoco < 0) hwGaveta = 0; else ptHwGavetaIr(hwGavFoco, 0); }
}

static void desenharHardware(const StNP *n, float W, float H) {
  int maq = ajustes_lm_maquina();
  int pt = retrato();
  hwBarraVis = 0;
  hwFundo(W, H);
  if (!pt) {
    static const float HB[4] = { 520.0f, 520.0f, 520.0f, 560.0f };
    float top = modoCelular() ? 96.0f : 130.0f, rodape = 64.0f;
    // Gaveta aberta: a maquina encolhe e sobe, a gaveta ocupa o espaco embaixo.
    float gavH = fminf(H * 0.44f, 520.0f), res = hwGavetaT * (gavH + 10.0f);
    float livre = H - top - rodape - res;
    float bw = fminf(W - 128.0f, livre * 1000.0f / HB[maq]);
    if (bw > 1600.0f) bw = 1600.0f;
    if (bw < 200.0f) bw = 200.0f;
    float u = bw / 1000.0f, bh = HB[maq] * u;
    GfxRect B = { (W - bw) * 0.5f, top + fmaxf(0.0f, (livre - bh) * 0.5f), bw, bh };
    if (hwGavetaT > 0.002f) hwGavetaTV((GfxRect){B.x, B.y, bw, bh}, u, gavH, W, n);
    hwMaquinaTV(maq, B, u, n);
    // O nome da maquina embaixo (toque troca de maquina); some com a gaveta.
    if (hwGavetaT <= 0.002f) {
      TxtLinha l = txt_linha(TXT_G21B, hwNomeMaquina(maq), 214, 210, 204, 235);
      float ly = B.y + bh + 18.0f;
      if (ly + l.h < H - 4.0f) {
        txt_desenhar(l, B.x + 8.0f, ly);
        alvo((GfxRect){B.x, ly - 8.0f, l.w + 16.0f, l.h + 16.0f}, NULL, ptHwMaquina, 0, 0);
      } }
    desenharSkinSeletor(W);
    botaoVoltar(x0(), modoCelular() ? 44.0f : 76.0f, abaAnterior);
    return;
  }
  // Telefone em pe (quadro 5 dos telefones): a maquina no alto na largura da
  // tela, o visor e uma grade de 4 colunas de teclas embaixo.
  static const float HBP[4] = { 880.0f, 900.0f, 880.0f, 470.0f };
  float top = 104.0f, gap = 14.0f;
  float kh = fmaxf(toqueMin(), 84.0f);
  float dh = altTxt(TXT_G30B) + altTxt(TXT_BODY) + altTxt(TXT_CAPTION) + 28.0f + 48.0f;
  float resto = 18.0f + dh + 18.0f + kh * 2.0f + gap + 28.0f;
  float bw = W - 32.0f;
  float u = fminf(bw / 1000.0f, (H - top - resto) / HBP[maq]);
  if (u < 0.2f) u = 0.2f;
  bw = 1000.0f * u;
  float bh = HBP[maq] * u;
  GfxRect B = { (W - bw) * 0.5f, top, bw, bh };
  hwMaquinaRetrato(maq, B, u, n);
  float lx = 16.0f, lw = W - 32.0f, y = B.y + bh + 18.0f;
  hwDisplay((GfxRect){lx, y, lw, dh}, n, maq == 3);
  y += dh + 18.0f;
  hwTeclas((GfxRect){lx, y, lw, kh * 2.0f + gap}, 0, 8, 4, gap, n);
  y += kh * 2.0f + gap + 14.0f;
  { TxtLinha l = txt_linha(TXT_G21B, hwNomeMaquina(maq), 214, 210, 204, 235);
    if (y + l.h < H - 4.0f) {
      txt_desenhar(l, (W - l.w) * 0.5f, y);
      alvo((GfxRect){(W - l.w) * 0.5f - 12.0f, y - 8.0f, l.w + 24.0f, l.h + 16.0f}, NULL, ptHwMaquina, 0, 0);
    } }
  desenharSkinSeletor(W);
  botaoVoltar(16.0f, 44.0f, abaAnterior);
  if (hwGavetaT > 0.002f) hwGavetaFolha(W, H, u, n);
}
