// LAST.FM (drawing 14): the songs of LegacyMusic on the person's own page there. Off until an
// account is linked, one link for each profile, never on a kids profile. LastfmApp.kt does the talking.
enum { LF_PAG = P27_LASTFM * 10 };
enum { FL_PAG = 29, FL_TOCA };                                       // lines of ponte.h
enum { LI_LIGA = 10, LI_CHAVE };
static int lfPerfil = -1, lfLig, lfChave, lfMinha, lfConta, lfEspera, lfLido, lfErro;
static char lfNome[64], lfUrl[240], lfK[80]; static Uint32 lfVer;
static int lfTem(void) { return ponte_existe() && !perfil_infantil_ativo(); }
static void lfPedir(const char *acao, const char *mais) { char a[400]; snprintf(a, sizeof a, "%d%s%s", perfis_ativo(), mais ? "\n" : "", mais ? mais : ""); ponte_pedir(FL_PAG, acao, a); }
static const char *lfEstado(void) { return lfLig ? lfNome : i18n("Desligado"); }
static void lfAbrir(void) { irPara(LF_PAG, LI_LIGA); lfUrl[0] = 0; lfErro = 0; lfPedir("lastfm.estado", NULL); }
static void lfResposta(const char *r) {
  char e[16] = "";
  js_texto(r, NULL, "erro", e, sizeof e);
  if (e[0]) {
    if (!strcmp(e, "saiu")) { lfLig = 0; lfNome[0] = 0; }
    else if (!strcmp(e, "velho")) { lfUrl[0] = 0; }
    else if (fase == LF_PAG) { if (!lfUrl[0]) lfErro = 1; p27_avisar(i18n(!strcmp(e, "chave") ? "O Last.fm não aceitou esta chave." : "O Last.fm não respondeu. Tente de novo.")); }
    return;
  }
  if (!strstr(r, "\"chave\"")) return;
  lfChave = js_int(r, NULL, "chave", 0); lfMinha = js_int(r, NULL, "minha", 0); lfConta = js_int(r, NULL, "conta", 0); lfEspera = js_int(r, NULL, "espera", 0);
  js_texto(r, NULL, "nome", lfNome, sizeof lfNome);
  { char u[240] = ""; js_texto(r, NULL, "url", u, sizeof u); if (u[0]) { snprintf(lfUrl, sizeof lfUrl, "%s", u); lfVer = SDL_GetTicks() + 4000; } }
  if (lfNome[0] && !lfLig && lfUrl[0]) p27_avisar(i18n("Last.fm ligado."));
  lfLig = lfNome[0] != 0; if (lfLig) lfUrl[0] = 0;
  lfLido = 1;
}
// Their rule: a song counts after half of it, or four minutes, and only when longer than 30 s.
static int lfConta_(double ouviu, double dur) { return dur > 30.0 && (ouviu >= dur * 0.5 || ouviu >= 240.0); }
static void lfMusica(Uint32 agora) {
  static char id[sizeof ((LtItem *)0)->id]; static double ouviu; static Uint32 antes; static int disse, foi; static long long quando;
  static LtItem m;
  double d, dt = antes ? (agora - antes) / 1000.0 : 0.0;
  char a[120], x[600];
  antes = agora ? agora : 1;
  if (!lmus_tem() || !lmus_atual(&m)) { id[0] = 0; return; }
  if (strcmp(id, m.id) || (foi && lmus_pos() < 2.0 && ouviu > 30.0)) { snprintf(id, sizeof id, "%s", m.id); ouviu = 0; disse = foi = 0; quando = (long long)time(NULL); }        // another song, or the same once more
  if (lmus_estado() != LM_TOCANDO || radio_eh(m.id) || !m.canal[0] || !m.titulo[0]) return;
  if (dt < 2.0) ouviu += dt;
  d = lmus_dur();
  if (foi || d <= 30.0 || ponte_espera(FL_TOCA)) return;
  if (disse && !lfConta_(ouviu, d)) return;
  if (!disse && ouviu < 2.0) return;
  lma_artista_limpo(m.canal, a, sizeof a);
  for (char *p = a; *p; p++) if (*p == '\n') *p = ' ';
  for (char *p = m.titulo; *p; p++) if (*p == '\n') *p = ' ';
  if (!disse) { disse = 1; snprintf(x, sizeof x, "%d\n%s\n%s\n%d", perfis_ativo(), a, m.titulo, (int)d); ponte_pedir(FL_TOCA, "lastfm.agora", x); return; }
  foi = 1; snprintf(x, sizeof x, "%d\n%s\n%s\n%d\n%lld", perfis_ativo(), a, m.titulo, (int)d, quando); ponte_pedir(FL_TOCA, "lastfm.tocou", x);
}
static void lfPasso(Uint32 agora) {
  char *r;
  if (!ponte_existe()) return;
  if (lfPerfil != perfis_ativo()) { lfPerfil = perfis_ativo(); lfLig = lfLido = 0; lfNome[0] = lfUrl[0] = 0; if (!perfil_infantil_ativo()) lfPedir("lastfm.estado", NULL); }
  if ((r = ponte_pegar(FL_PAG))) { lfResposta(r); free(r); }
  if ((r = ponte_pegar(FL_TOCA))) { lfResposta(r); free(r); }
  if (lfLig && !perfil_infantil_ativo()) lfMusica(agora);
  if (fase != LF_PAG) return;
  if (lfUrl[0] && !ponte_espera(FL_PAG) && (Sint32)(agora - lfVer) >= 0) { lfVer = agora + 3000; lfPedir("lastfm.sessao", NULL); }
  else if (lfLido && lfChave && !lfLig && !lfUrl[0] && !lfErro && !ponte_espera(FL_PAG)) lfPedir("lastfm.ligar", NULL);
}
static void lfLadoQr(float x, float y, float w, float q) {
  if (lfLig) {
    char b[80];
    IC("aj_audio-lines", x + w * 0.5f - 30.0f * U, y, 60.0f * U, cAcT); y += 84.0f * U;
    TC(cabe(28, 16, 1, lfNome, w), lfNome, x + w * 0.5f, y, w, C1); y += 46.0f * U;
    snprintf(b, sizeof b, i18n("%d músicas enviadas"), lfConta); TC(E(16, 0), b, x + w * 0.5f, y, w, C2); y += 30.0f * U;
    if (lfEspera) { snprintf(b, sizeof b, i18n("%d esperando a internet"), lfEspera); TC(E(15, 0), b, x + w * 0.5f, y, w, C3); }
  } else if (lfUrl[0]) {
    if (!cel()) { TC(E(13.5f, 1), i18n("Aponte a câmera do celular"), x + w * 0.5f, y - 30.0f * U, w, C3); celb_qr_desenhar_placa(lfUrl, x + (w - q) * 0.5f, y + 4.0f * U, q, 16.0f * U, 1.0f); y += q + 30.0f * U; }
    PC(E(16, 0), i18n("Entre na sua conta do Last.fm e toque em Permitir. Esta tela percebe sozinha."), x + w * 0.5f, y, w, C2);
  } else PC(E(17, 0), i18n(!lfLido || ponte_espera(FL_PAG) ? "Carregando…" : !lfChave ? "Falta a chave do Last.fm. Crie uma grátis em last.fm/api e digite aqui." : "O Last.fm não respondeu. Tente de novo."), x + w * 0.5f, y + 60.0f * U, w, C2);
}
static void lfDesenhar(int p) {
  float x, y, w, h = 66.0f * U;
  (void)p;
  fundo(NULL, 0);
  if (cel()) { x = x0(); w = lar(); y = topo(NULL, "Last.fm") - rol; }
  else { x = Q(160); y = Q(150); w = Q(760); migalhas("Ajustes", "Este aparelho", "Last.fm"); }
  { int n = lfLig ? 1 : 2; float lx = x + 10.0f * U, lw = w - 20.0f * U, yy = y + 10.0f * U;
    TxtEstilo e = E(15, 0); const char *s = i18n("As músicas que você ouve no LegacyMusic aparecem na sua página do Last.fm. Nenhuma senha é digitada aqui. Rádio e vídeos não vão.");
    float ht = altP(e, s, lw - 32.0f * U, 6);
    painel((GfxRect){ x, y, w, h * (float)n + ht + 44.0f * U }, 24);
    linha(LI_LIGA, lx, yy, lw, h, "aj_audio-lines", i18n(lfLig ? "Desligar do Last.fm" : lfUrl[0] && cel() ? "Abrir a página do Last.fm" : "Ligar ao Last.fm"), lfLig ? lfNome : i18n("Enviar as músicas que eu ouço"), NULL, lfLig); yy += h;
    if (n > 1) { linha(LI_CHAVE, lx, yy, lw, h, "aj_key-round", i18n(lfMinha ? "Trocar a minha chave" : "Usar a minha chave"), i18n("Para quem tem uma chave da API"), NULL, -1); yy += h; }
    P(e, s, lx + 16.0f * U, yy + 12.0f * U, lw - 32.0f * U, C3, 6);
    y += h * (float)n + ht + 70.0f * U; }
  if (cel()) { lfLadoQr(x, y, w, 0); y += 190.0f * U; rolMax = fmaxf(0, y + rol - LH); }
  else { float xx = Q(980), ww = LW - xx - Q(116); painel((GfxRect){ xx, Q(150), ww, Q(720) }, 26); lfLadoQr(xx + Q(50), Q(150) + Q(100), ww - Q(100), Q(420)); pe(i18n("OK escolhe · Voltar")); }
}
static void lfVoltar(int p) { (void)p; p27_fechar(); }
static void lfSegredoVeio(const char *s) { char a[200]; if (!s[0]) return; snprintf(a, sizeof a, "%s\n%s", lfK, s); lfErro = 0; lfUrl[0] = 0; lfPedir("lastfm.chaves", a); }
static void lfChaveVeio(const char *s) {
  if (!s[0]) { lfUrl[0] = 0; lfErro = 0; lfPedir("lastfm.chaves", ""); return; }        // empty = back to the one of the app
  snprintf(lfK, sizeof lfK, "%s", s);
  digitar(i18n("Segredo da API (Shared secret)"), "32 · 0-9 a-f", 40, NULL, 0, lfSegredoVeio);
}
static void lfAtivar(int p, int id) {
  (void)p;
  if (id == LI_CHAVE) { digitar(i18n("Chave da API (API key)"), "32 · 0-9 a-f", 40, NULL, 0, lfChaveVeio); return; }
  if (id != LI_LIGA) return;
  if (lfLig) { lfLig = 0; lfNome[0] = 0; lfErro = 1; lfPedir("lastfm.sair", NULL); return; }
  if (lfUrl[0]) { if (cel()) SDL_OpenURL(lfUrl); return; }
  if (!lfChave) { lfAtivar(0, LI_CHAVE); return; }
  lfErro = 0;
}
