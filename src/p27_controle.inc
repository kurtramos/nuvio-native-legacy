// THE PHONE AS THE REMOTE (drawings 14, 15 and 19). On a TV: the switch, the code and who may use
// it; the work is done by ControleApp.kt, here goes up what is playing and comes down what was
// asked. On a phone: find the TV, type its code, and the remote itself.
#include "legacytube.h"
#include "player.h"
#include "video.h"
enum { CO_CASA = P27_CONTROLE * 10, CO_ACHA, CO_COD, CO_REM };
enum { CL_PASSO = 24, CL_SIT, CL_TECLA, CL_ACHA, CL_LER };                  // lines of ponte.h
enum { OI_LIGA = 10, OI_AQUI, OI_PAR = 20, OI_TV = 40, OI_DENOVO = 60, OI_DIGITA, OI_UP = 70, OI_DOWN, OI_LEFT, OI_RIGHT, OI_OK, OI_BACK, OI_HOME, OI_PLAY, OI_VOLM, OI_VOLP, OI_MIC, OI_TECLADO, OI_SAIR };
static int coLig = -1, coNo, coPorta, coUso, coNPar, coNTv, coAchou;
static char coIp[20], coCod[8];
static struct { char id[16], n[48]; } coPar[10];
static struct { char e[28], n[64]; int k; } coTv[12];
static Uint32 coEm, coSitEm, coLerEm;
static char coAlvo[28], coNome[64], coEst[1600]; static int coErro, coCampo; static Uint32 coSoltar;

static int coTem(void) { return ponte_existe(); }
static int coLigado(void) { if (coLig < 0) { char *t = dados_ler("controle.txt"); coLig = t && t[0] == '1'; free(t); } return coLig; }
static void jsEsc(char *d, size_t n, const char *s) {        // what may go between the quotes of a JSON
  size_t k = 0;
  for (; s && *s && k + 7 < n; s++) { unsigned char c = (unsigned char)*s; if (c == '"' || c == '\\') { d[k++] = '\\'; d[k++] = (char)c; } else if (c < 32) d[k++] = ' '; else d[k++] = (char)c; }
  d[k] = 0;
}
static void coSubir(void) {
  char a[400], e[200], tx[2600];
  jsEsc(a, sizeof a, arteDir);
  size_t u = (size_t)snprintf(tx, sizeof tx, "{\"pagina\":\"%s/p27/controle.html\",\"textos\":{", a);
  static const char *const K[][2] = { { "t", "Controle" }, { "c", "Digite o código que aparece na TV." }, { "g", "Conectar" }, { "e", "Código errado. Veja na TV." }, { "q", "Buscar ou escrever na TV" },
    { "w", "Ver na TV" }, { "v", "Ao vivo" }, { "n", "Nada tocando" }, { "h", "Ponha canais ao vivo no Início da TV e eles aparecem aqui." } };   // these four: the watch
  for (size_t i = 0; i < sizeof K / sizeof *K; i++) { jsEsc(e, sizeof e, i18n(K[i][1])); u += (size_t)snprintf(tx + u, sizeof tx - u, "%s\"%s\":\"%s\"", i ? "," : "", K[i][0], e); }
  snprintf(tx + u, sizeof tx - u, "}}");
  ponte_pedir(CL_SIT, "controle.ligar", tx);
}
static const char *coEstado(void) { static char b[40]; if (cel()) return ""; if (!coLigado()) return i18n("Desligado"); if (coNPar) { snprintf(b, sizeof b, i18n(coNPar == 1 ? "%d celular" : "%d celulares"), coNPar); return b; } return i18n("Ligado"); }
static void coAbrir(void) {
  coErro = 0;
  if (cel()) { coNTv = 0; coAchou = 0; ponte_pedir(CL_ACHA, "controle.achar", ""); irPara(CO_ACHA, OI_DENOVO); return; }
  irPara(CO_CASA, OI_LIGA);
  if (coLigado()) { coSubir(); coSitEm = 0; }
}
// What the phones show, once a second; what they asked, at once.
static void coMontar(char *d, size_t n) {
  static CatItem c;
  char a[420] = "", s[260] = "", i[620] = "", nome[120], cor[3][3], q[2200];
  float r[3];
  int p = -1, toca = 0, mus = 0, t = 0, e = 0;
  size_t u;
  LtItem m;
  if (player_aberto()) {
    double dur = video_duracao(), pos = video_pos();
    toca = !player_pausado();
    if (legacytube_tocando() && legacytube_item_atual()) { const LtItem *v = legacytube_item_atual(); jsEsc(a, sizeof a, v->titulo); jsEsc(s, sizeof s, v->canal); jsEsc(i, sizeof i, v->capa); if (v->vivo) dur = 0; }
    else if (player_eh_canal()) { jsEsc(a, sizeof a, player_titulo_canal()); jsEsc(s, sizeof s, i18n("Ao vivo")); dur = 0; }
    else if (player_ultimo_titulo(&c, &t, &e)) {
      char b[120]; int falta = dur > pos ? (int)((dur - pos) / 60.0 + 0.5) : 0;
      jsEsc(a, sizeof a, c.titulo); jsEsc(i, sizeof i, c.backdrop[0] ? c.backdrop : c.poster);
      if (e > 0) snprintf(b, sizeof b, "%s%d %s%d", i18n_sigla("T", "Sigla: temporada"), t, i18n_sigla("E", "Sigla: episódio"), e); else b[0] = 0;
      if (falta > 0) { size_t k = strlen(b); if (k) k += (size_t)snprintf(b + k, sizeof b - k, " · "); snprintf(b + k, sizeof b - k, i18n("faltam %d min"), falta); }
      jsEsc(s, sizeof s, b);
    }
    if (dur > 30) p = (int)anim_clamp((float)(pos * 100.0 / dur), 0, 100);
  } else if (lmus_tem() && lmus_atual(&m)) { mus = 1; toca = lmus_estado() == LM_TOCANDO; jsEsc(a, sizeof a, m.titulo); jsEsc(s, sizeof s, m.canal); jsEsc(i, sizeof i, m.capa); if (lmus_dur() > 1) p = (int)anim_clamp((float)(lmus_pos() * 100.0 / lmus_dur()), 0, 100); }
  ajustes_acento_tinta(&r[0], &r[1], &r[2]);
  for (int k = 0; k < 3; k++) snprintf(cor[k], sizeof cor[k], "%02x", (unsigned)anim_clamp(r[k] * 255.0f, 0, 255) & 255u);
  jsEsc(nome, sizeof nome, getenv("NUVIO_DEVICE_NAME"));
  u = (size_t)snprintf(q, sizeof q, "{\"tv\":\"%s\",\"a\":\"%s\",\"s\":\"%s\",\"i\":\"%s\",\"p\":%d,\"t\":%d,\"m\":%d,\"k\":%d,\"c\":\"#%s%s%s\",\"l\":[", nome, a, s, i, p, toca, mus, teclado_campo_id() != 0, cor[0], cor[1], cor[2]);
  for (int k = 0; k < casavivo_n() && k < 8 && u + 170 < sizeof q; k++) { char x[150]; jsEsc(x, sizeof x, casavivo(k)->nome); u += (size_t)snprintf(q + u, sizeof q - u, "%s\"%s\"", k ? "," : "", x); }
  if (u + 3 < sizeof q) snprintf(q + u, sizeof q - u, "]}"); else snprintf(q, sizeof q, "{}");
  snprintf(d, n, "%s", q);
}
static void coFazer(char *s) {
  char *v = strchr(s, '|');
  if (v) *v++ = 0; else v = s + strlen(s);
  if (!strcmp(s, "home")) { memset(&ped, 0, sizeof ped); ped.que = P27P_TELA; snprintf(ped.id, sizeof ped.id, "inicio"); }
  else if (!strcmp(s, "game")) { memset(&ped, 0, sizeof ped); ped.que = P27P_TELA; snprintf(ped.id, sizeof ped.id, "arena"); }
  else if (!strcmp(s, "text") && v[0]) { int id = teclado_campo_id(); if (id) teclado_campo_receber(id, v, 1); }
  else if (!strcmp(s, "search") && v[0]) { char q[400]; tvEscapar(q, sizeof q, v); memset(&ped, 0, sizeof ped); ped.que = P27P_LINK; snprintf(ped.url, sizeof ped.url, "nuvio-legacy://search?q=%s", q); }
  else if (!strcmp(s, "live")) { int i = atoi(v); if (i >= 0 && i < casavivo_n() && !perfil_infantil_ativo()) cvTocar(i); }
  else if (!strcmp(s, "pause")) { if (lmus_tem()) lmus_alternar_pausa(); }
  else if (!strcmp(s, "next")) { if (lmus_tem()) lmus_proxima(); }
  else if (!strcmp(s, "prev")) { if (lmus_tem()) lmus_anterior(); }
}
static void coSituacao(const char *r) {
  coNo = js_int(r, NULL, "no", 0); coPorta = js_int(r, NULL, "porta", 0);
  js_texto(r, NULL, "ip", coIp, sizeof coIp); js_texto(r, NULL, "codigo", coCod, sizeof coCod);
  coNPar = 0;
  for (const char *b = js_array(r, NULL, "pares"); b && coNPar < 10; b = js_prox(js_fim(b))) { js_texto(b, js_fim(b), "id", coPar[coNPar].id, sizeof coPar[0].id); js_texto(b, js_fim(b), "n", coPar[coNPar].n, sizeof coPar[0].n); coNPar++; }
}
static void coTecla(const char *k) { char a[700]; if (!coAlvo[0]) return; snprintf(a, sizeof a, "%s\n%s", coAlvo, k); ponte_pedir(CL_TECLA, "controle.mandar", a); }
static void coPasso(Uint32 agora) {
  static int subiu;
  char *r;
  if (coLigado() && !subiu && !cel()) { subiu = 1; coSubir(); }
  if ((r = ponte_pegar(CL_SIT))) { if (strstr(r, "\"pares\"")) coSituacao(r); else coSitEm = 0; free(r); }
  if ((r = ponte_pegar(CL_PASSO))) {
    char s[640];
    coUso = js_int(r, NULL, "uso", 0);
    for (const char *b = strstr(r, "\"p\":["); b; ) {
      b = strchr(b + (b[1] == 'p' ? 5 : 1), '"');
      if (!b || js_cadeia(b, s, sizeof s) < 0) break;
      coFazer(s);
      for (b++; *b && *b != '"'; b++) if (*b == '\\' && b[1]) b++;
      if (!*b) break;
    }
    free(r);
  }
  if (coLigado() && !cel() && agora - coEm > (coUso ? 300u : 2000u) && !ponte_espera(CL_PASSO)) { char e[2300]; coEm = agora; coMontar(e, sizeof e); ponte_pedir(CL_PASSO, "controle.passo", e); }
  if (fase == CO_CASA && coLigado() && !ponte_espera(CL_SIT) && (!coSitEm || agora - coSitEm > 2000u)) { coSitEm = agora ? agora : 1; ponte_pedir(CL_SIT, coCod[0] && coNo ? "controle.situacao" : "controle.codigo", "1"); }
  if (fase != CO_CASA && coCod[0]) { coCod[0] = 0; ponte_pedir(CL_SIT, "controle.codigo", "0"); }        // the code lives only on the screen
  // the phone
  if ((r = ponte_pegar(CL_ACHA))) {
    if (fase == CO_COD) {
      if (strstr(r, "\"ok\"")) { coErro = 0; coEst[0] = 0; coLerEm = 0; irPara(CO_REM, OI_OK); }
      else { coErro = 1; p27_avisar(i18n(strstr(r, "rede") ? "A TV não respondeu." : "Código errado. Veja na TV.")); }
    } else {
      coNTv = 0; coAchou = 1;
      for (const char *b = js_raiz_array(r); b && coNTv < 12; b = js_prox(js_fim(b))) { const char *f = js_fim(b); js_texto(b, f, "e", coTv[coNTv].e, sizeof coTv[0].e); js_texto(b, f, "n", coTv[coNTv].n, sizeof coTv[0].n); coTv[coNTv].k = js_int(b, f, "k", 0); if (coTv[coNTv].e[0]) coNTv++; }
      if (fase == CO_ACHA && coNTv) foco = OI_TV;
    }
    free(r);
  }
  if ((r = ponte_pegar(CL_LER))) {
    if (strstr(r, "\"erro\"")) { if (strstr(r, "par")) { if (fase == CO_REM) { p27_avisar(i18n("Esta TV esqueceu este celular. Digite o código de novo.")); irPara(CO_COD, OI_DIGITA); } } else if (++coErro == 4 && fase == CO_REM) p27_avisar(i18n("A TV não respondeu.")); }
    else { coErro = 0; snprintf(coEst, sizeof coEst, "%s", r); coCampo = js_int(r, NULL, "k", 0); }
    free(r);
  }
  if (fase == CO_REM && !ponte_espera(CL_LER) && (!coLerEm || agora - coLerEm > 1000u)) { coLerEm = agora ? agora : 1; ponte_pedir(CL_LER, "controle.ler", coAlvo); }
  if (coSoltar && (Sint32)(agora - coSoltar) >= 0) { coSoltar = 0; coTecla("ok|u"); }
}

// --- the TV's page --------------------------------------------------------------------------
static void coDesenharCasa(void) {
  float x = Q(160), y = Q(150), w = Q(760), h = 62.0f * U, xx = Q(980), ww = LW - xx - Q(116), q = Q(380);
  fundo(NULL, 0);
  migalhas("Ajustes", "Este aparelho", "Controle pelo celular");
  painel((GfxRect){ x, y, w, h * (float)(2 + (coNPar ? coNPar : 1)) + 72.0f * U }, 24);
  { float yy = y + 10.0f * U, lx = x + 10.0f * U, lw = w - 20.0f * U;
    linha(OI_LIGA, lx, yy, lw, h, "aj_smartphone", i18n("Controle pelo celular"), i18n("Só na mesma rede Wi-Fi"), NULL, coLigado()); yy += h;
    linha(OI_AQUI, lx, yy, lw, h, "aj_cast", i18n("Usar este aparelho como controle"), i18n("De outra TV com Nuvio Legacy+"), NULL, -1); yy += h + 14.0f * U;
    yy += rotulo(lx + 16.0f * U, yy, lw, i18n("Pareados")) + 8.0f * U;
    if (!coNPar) T(E(15, 0), i18n("Nenhum ainda."), lx + 16.0f * U, yy + 8.0f * U, lw, C3);
    for (int i = 0; i < coNPar; i++, yy += h) linha(OI_PAR + i, lx, yy, lw, h, "aj_smartphone", coPar[i].n, i18n("OK para esquecer"), NULL, -1); }
  painel((GfxRect){ xx, y, ww, Q(720) }, 26);
  if (coLigado() && coNo && coIp[0] && coCod[0]) {
    char u[80], c[16], e[60];
    snprintf(u, sizeof u, "http://%s:%d/#%s", coIp, coPorta, coCod);
    TC(E(13.5f, 1), i18n("Aponte a câmera do celular"), xx + ww * 0.5f, y + Q(36), ww, C3);
    celb_qr_desenhar_placa(u, xx + (ww - q) * 0.5f, y + Q(78), q, Q(30), 1.0f);
    snprintf(c, sizeof c, "%.3s %.3s", coCod, coCod + 3); snprintf(e, sizeof e, "%s:%d", coIp, coPorta);
    TC(E(38, 1), c, xx + ww * 0.5f, y + Q(484), ww, C1);
    PC(E(15, 0), i18n("Abre no navegador, sem instalar nada. No app Nuvio Legacy+ do celular, abra Controle pelo celular e digite este código. Serve também no relógio (Wear OS)."), xx + ww * 0.5f, y + Q(560), ww - Q(80), C2);
    TC(E(14, 1), e, xx + ww * 0.5f, y + Q(674), ww, C3);
  } else PC(E(18, 0), i18n(!coLigado() ? "O celular vira o controle, o teclado e a busca desta TV. Ligue para ver o código." : "Ligue a TV no Wi-Fi para usar o celular."), xx + ww * 0.5f, y + Q(300), ww - Q(120), C2);
  pe(i18n("OK escolhe · Voltar"));
}
// --- the phone's pages ------------------------------------------------------------------------
static float coCol(float *w) { *w = cel() ? lar() : Q(700); return cel() ? x0() : (LW - *w) * 0.5f; }
static void coDesenharAcha(void) {
  float w, x = coCol(&w), y, h = 66.0f * U;
  fundo(NULL, 0);
  y = topo(NULL, i18n("Controle")) - rol;
  y += P(E(16, 0), i18n("Escolha a TV. Na TV, ligue em Ajustes › Controle pelo celular."), x, y, w, C2, 4) + 16.0f * U;
  if (ponte_espera(CL_ACHA)) { T(E(16, 1), i18n("Procurando TVs…"), x, y + 6.0f * U, w, C1); y += 44.0f * U; }
  else if (coAchou && !coNTv) { y += P(E(16, 0), i18n("Nenhuma TV encontrada nesta rede Wi-Fi."), x, y, w, C2, 3) + 16.0f * U; }
  if (coNTv) { painel((GfxRect){ x, y, w, h * (float)coNTv + 16.0f * U }, 24); for (int i = 0; i < coNTv; i++) linha(OI_TV + i, x + 8.0f * U, y + 8.0f * U + h * (float)i, w - 16.0f * U, h, "aj_tv", coTv[i].n, i18n(coTv[i].k == 2 ? "Não respondeu agora" : coTv[i].k ? "Pareada" : "Pede o código"), NULL, -1); y += h * (float)coNTv + 32.0f * U; }
  botao(OI_DENOVO, x, y, w, 52, i18n("Procurar de novo"), "aj_search", !coNTv); y += 70.0f * U;
  rolMax = fmaxf(0, y + rol - LH);
}
static void coDesenharCod(void) {
  float w, x = coCol(&w), y;
  fundo(NULL, 0);
  y = topo(i18n("Controle"), coNome);
  y += P(E(17, 0), i18n("Digite o código que aparece na TV."), x, y, w, C2, 3) + 20.0f * U;
  botao(OI_DIGITA, x, y, w, 54, i18n("Digitar o código"), "aj_keyboard", 1);
}
static void coDesenharRem(void) {
  char a[300] = "", s[200] = "", im[600] = "", tv[100] = "";
  float w, x = coCol(&w), y = 18.0f * U, d = 48.0f * U, by, dp, cx, cy;
  int toca = 0, p = -1, deitado = LW > LH * 1.15f;
  if (coEst[0]) { js_texto(coEst, NULL, "a", a, sizeof a); js_texto(coEst, NULL, "s", s, sizeof s); js_texto(coEst, NULL, "i", im, sizeof im); js_texto(coEst, NULL, "tv", tv, sizeof tv); toca = js_int(coEst, NULL, "t", 0); p = js_int(coEst, NULL, "p", -1); }
  fundo(NULL, 0);
  aoSegurar = NULL;
  if (deitado) { w = fminf(LW * 0.46f, 440.0f * U); x = fmaxf(20.0f * U, LW * 0.5f - w - 16.0f * U); }
  { float k = setaVoltar(x, y);
    T(E(13.5f, 0), tv[0] ? tv : coNome, x + k, y, w - k - 2 * d, C3); T(cabe(24, 16, 1, i18n("Controle"), w - k - d - 12.0f * U), i18n("Controle"), x + k, y + 17.0f * U, w, C1);
    redondo(OI_TECLADO, x + w - d, y, d, "aj_keyboard", coCampo); y += 66.0f * U; }
  { float ch = fminf(w * 9.0f / 16.0f, LH * (deitado ? 0.46f : 0.25f)); GfxRect r = { x, y, w, ch };      // what is playing
    capa(im, r, 22, 1.0f); degrade((GfxRect){ r.x, r.y + r.h * 0.4f, r.w, r.h * 0.6f }, 0, 0.9f); gfx_vidro_aro(r, ra(r, 22), 1.4f, 1, 1, 1, 0.20f);
    { float yy = r.y + r.h - 18.0f * U; TxtEstilo e = cabe(19, 13, 1, a[0] ? a : "Nuvio Legacy+", w - 36.0f * U);
      if (p >= 0) { barra(x + 18.0f * U, yy, w - 36.0f * U, 5.0f * U, (float)p / 100.0f); yy -= 8.0f * U; }
      if (s[0]) { yy -= altE(E(14, 0)); T(E(14, 0), s, x + 18.0f * U, yy, w - 36.0f * U, C2); }
      T(e, a[0] ? a : "Nuvio Legacy+", x + 18.0f * U, yy - altE(e) - 2.0f * U, w - 36.0f * U, C1); }
    y += ch + 20.0f * U; }
  by = LH - (deitado ? 24.0f : 34.0f) * U - 56.0f * U;
  { const int id[6] = { OI_BACK, OI_HOME, OI_PLAY, OI_VOLM, OI_VOLP, OI_MIC }; const char *ic[6] = { "aj_arrow-left", "aj_house", toca ? "aj_pause" : "aj_play", "aj_volume-1", "aj_volume-2", "aj_mic" };
    float b = fminf(56.0f * U, (w - 5 * 8.0f * U) / 6.0f), g = (w - 6 * b) / 5.0f;
    for (int i = 0; i < 6; i++) redondo(id[i], x + (float)i * (b + g), by + (56.0f * U - b) * 0.5f, b, ic[i], 0); }
  if (deitado) { dp = fminf(LH - 40.0f * U, LW - x - w - 60.0f * U); cx = (x + w + LW) * 0.5f; cy = LH * 0.5f; }
  else { dp = fminf(fminf(w * 0.86f, by - y - 16.0f * U), 340.0f * U); cx = x + w * 0.5f; cy = (y + by) * 0.5f; }
  { GfxRect c = { cx - dp * 0.5f, cy - dp * 0.5f, dp, dp }, o = { cx - dp * 0.215f, cy - dp * 0.215f, dp * 0.43f, dp * 0.43f }; float t = dp * 0.285f, i = 26.0f * U;
    gfx_cor(c, 0.5f, 1, 1, 1, 0.08f); gfx_vidro_aro(c, 0.5f, 1.5f, 1, 1, 1, 0.24f);
    if (!simples()) gfx_luz_canto(c, 0.5f, cx, cy, dp * 0.42f, ac[0], ac[1], ac[2], 0.34f);
    gfx_cor(o, 0.5f, 1, 1, 1, 1); TC(E(24, 1), "OK", cx, cy - altE(E(24, 1)) * 0.5f, o.w, TINTA);
    IC("aj_chevron-up", cx - i * 0.5f, c.y + t * 0.42f - i * 0.5f, i, C1); IC("aj_chevron-down", cx - i * 0.5f, c.y + dp - t * 0.42f - i * 0.5f, i, C1);
    IC("aj_chevron-left", c.x + t * 0.42f - i * 0.5f, cy - i * 0.5f, i, C1); IC("aj_chevron-right", c.x + dp - t * 0.42f - i * 0.5f, cy - i * 0.5f, i, C1);
    item(OI_UP, (GfxRect){ cx - dp * 0.3f, c.y, dp * 0.6f, t }); item(OI_DOWN, (GfxRect){ cx - dp * 0.3f, c.y + dp - t, dp * 0.6f, t });
    item(OI_LEFT, (GfxRect){ c.x, cy - dp * 0.215f, t, dp * 0.43f }); item(OI_RIGHT, (GfxRect){ c.x + dp - t, cy - dp * 0.215f, t, dp * 0.43f }); item(OI_OK, o); }
}
static void coDesenhar(int p) { if (p == 0) coDesenharCasa(); else if (p == 1) coDesenharAcha(); else if (p == 2) coDesenharCod(); else coDesenharRem(); }
static void coVoltar(int p) { if (p == 0 || (p == 1 && cel())) p27_fechar(); else if (p == 1) irPara(CO_CASA, OI_AQUI); else { coNTv = 0; coAchou = 0; ponte_pedir(CL_ACHA, "controle.achar", ""); irPara(CO_ACHA, OI_DENOVO); } }
static void coCodigoVeio(const char *s) { char a[60]; size_t k = 0; char c[8]; for (; *s && k < 6; s++) if (isdigit((unsigned char)*s)) c[k++] = *s; c[k] = 0; snprintf(a, sizeof a, "%s\n%s", coAlvo, c); ponte_pedir(CL_ACHA, "controle.parear", a); }
static void coTextoVeio(const char *s) { char a[500]; snprintf(a, sizeof a, "%s|%s", coCampo ? "text" : "search", s); coTecla(a); }
static void coAtivar(int p, int id) {
  static const struct { int id; const char *k; } T_[] = { { OI_UP, "up" }, { OI_DOWN, "down" }, { OI_LEFT, "left" }, { OI_RIGHT, "right" }, { OI_OK, "ok" }, { OI_BACK, "back" }, { OI_HOME, "home" }, { OI_PLAY, "play" }, { OI_VOLM, "vol|-1" }, { OI_VOLP, "vol|1" } };
  if (p == 0) {
    if (id == OI_LIGA) { coLig = !coLigado(); dados_gravar_leve("controle.txt", coLig ? "1" : "0"); coCod[0] = 0; if (coLig) { coSubir(); coSitEm = 0; } else { coNo = 0; ponte_pedir(CL_SIT, "controle.desligar", ""); } }
    else if (id == OI_AQUI) coVoltar(3);
    else if (id >= OI_PAR && id < OI_PAR + coNPar) { ponte_pedir(CL_SIT, "controle.esquecer", coPar[id - OI_PAR].id); foco = OI_LIGA; }
    return;
  }
  if (p == 1) {
    if (id == OI_DENOVO) coVoltar(3);
    else if (id >= OI_TV && id < OI_TV + coNTv) { int i = id - OI_TV; snprintf(coAlvo, sizeof coAlvo, "%s", coTv[i].e); snprintf(coNome, sizeof coNome, "%s", coTv[i].n); coErro = 0; coEst[0] = 0; coLerEm = 0; if (coTv[i].k) irPara(CO_REM, OI_OK); else irPara(CO_COD, OI_DIGITA); }
    return;
  }
  if (p == 2) { if (id == OI_DIGITA) digitar(i18n("Digite o código que aparece na TV."), coNome, 7, NULL, 0, coCodigoVeio); return; }
  if (id == OI_TECLADO || id == OI_MIC) { digitar(i18n(coCampo ? "Escrever na TV" : "Buscar na TV"), coNome, 120, NULL, 0, coTextoVeio); if (id == OI_MIC && teclado_voz_disponivel()) teclado_voz_abrir(); return; }
  for (size_t i = 0; i < sizeof T_ / sizeof *T_; i++) if (T_[i].id == id) coTecla(T_[i].k);
}
static int coArrasta(const PonteiroRolagem *e) {       // a finger sliding anywhere: one step each time it goes far enough
  static int vale, y; static float soma;
  if (e->fase == PONT_ROL_INICIO) { soma = 0; y = e->eixoY; return vale = 1; }
  if (!vale) return 0;
  if (e->fase != PONT_ROL_MOVER) return vale = 0;
  soma += e->delta / laEsc();
  while (fabsf(soma) > 46.0f * U) { coTecla(y ? (soma > 0 ? "down" : "up") : (soma > 0 ? "right" : "left")); soma += soma > 0 ? -46.0f * U : 46.0f * U; }
  return 1;
}
static int coTeclaFisica(int p, SDL_Keycode k, int desce) {          // a TV used as the remote of another: its own arrows go there
  (void)desce;
  if (p != 3 || cel()) return 0;
  if (k == SDLK_UP) coTecla("up"); else if (k == SDLK_DOWN) coTecla("down"); else if (k == SDLK_LEFT) coTecla("left"); else if (k == SDLK_RIGHT) coTecla("right"); else return 0;
  return 1;
}
