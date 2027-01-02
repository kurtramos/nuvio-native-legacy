// VPN (drawings 5, 6 and 18): the person's own WireGuard or OpenVPN file, for Nuvio alone.
// The engine and the locked files are on the Android side (VpnApp.kt, VpnMotor.kt).
enum { VP_CASA = P27_VPN * 10, VP_POR, VP_USB, VP_UM };
enum { VL_LISTA = 0, VL_ESTADO, VL_LUGAR, VL_POR, VL_USB, VL_FEITO };          // lines of ponte.h
enum { VI_LIGA = 10, VI_MUDA, VI_MAIS, VI_AUTO, VI_TRAVA, VI_TESTE, VI_USBB, VI_ARQ, VI_USAR, VI_SENHA, VI_TIRA, VI_ITEM = 40, VI_ACHADO = 60 };
enum { VE_PARADA = 0, VE_LIGANDO, VE_LIGADA, VE_CAIU, VE_FALHOU };
#define VP_MAX 12
static struct { char id[20], nome[48], host[84]; int ovpn, falta; } vpIt[VP_MAX];
static struct { char nome[96], arq[400]; int ovpn; } vpUsb[20];
static int vpN, vpNUsb, vpAuto, vpTrava = 1, vpTemOvpn, vpLido, vpAtivo, vpSel, vpEst, vpQueria, vpTira;
static double vpRx, vpTx; static int vpSeg, vpMs;
static char vpErro[24], vpAqui[3], vpLa[3], vpLaNome[64], vpAquiNome[64];
static Uint32 vpOlhou, vpLugarEm;
static float vpLon = 121, vpLat = 14;
static char vpUser[200];
static struct { char nome[96]; char *b; size_t n; int prox, de; } vpCel;

static int vpTem(void) { return ponte_existe(); }
static const char *vpErroTxt(const char *e) {
  static const struct { const char *e, *t; } M[] = {
    { "arquivo", "Este arquivo não é de WireGuard nem de OpenVPN." }, { "cheio", "Já são 12 arquivos. Apague um para pôr outro." },
    { "permissao", "O aparelho não deixou ligar a VPN. Tente de novo e escolha Permitir." }, { "endereco", "O servidor da VPN não foi encontrado. Confira a internet." },
    { "silencio", "O servidor da VPN não respondeu. Tente outro arquivo." }, { "fechada", "Outra VPN tomou o lugar desta." },
    { "senha", "Nome ou senha errados." }, { "sem-openvpn", "Esta versão ainda não abre arquivos de OpenVPN." },
    { "sem-vpn", "Este aparelho não tem suporte a VPN." }, { "seletor", "Este aparelho não tem como escolher arquivos. Use o celular." },
    { "chave", "O arquivo não abre mais. Apague e adicione de novo." } };
  for (size_t i = 0; i < sizeof M / sizeof *M; i++) if (!strcmp(M[i].e, e)) return i18n(M[i].t);
  return i18n("Não foi possível agora. Tente novamente.");
}
static const char *vpEstado(void) {
  if (vpEst == VE_LIGADA) return vpLaNome[0] ? vpLaNome : i18n("Ligada");
  return vpEst == VE_LIGANDO ? i18n("Conectando…") : i18n("Desligada");
}
int p27_vpn_ligada(void) { return vpEst == VE_LIGADA; }
static void vpLerLista(const char *t) {
  char at[20] = "";
  vpN = 0; vpAtivo = 0;
  js_texto_raiz(t, "ativo", at, sizeof at);
  vpAuto = strstr(t, "\"auto\":true") != NULL; vpTrava = strstr(t, "\"trava\":true") != NULL; vpTemOvpn = strstr(t, "\"ovpn\":true") != NULL;
  for (const char *b = js_array(t, NULL, "itens"); b && vpN < VP_MAX; b = js_prox(js_fim(b))) {
    const char *f = js_fim(b);
    char tp[8] = "";
    js_texto(b, f, "id", vpIt[vpN].id, sizeof vpIt[0].id); js_texto(b, f, "nome", vpIt[vpN].nome, sizeof vpIt[0].nome);
    js_texto(b, f, "host", vpIt[vpN].host, sizeof vpIt[0].host); js_texto(b, f, "tipo", tp, sizeof tp);
    vpIt[vpN].ovpn = !strcmp(tp, "ovpn");
    { const char *z = strstr(b, "\"falta\":true"); vpIt[vpN].falta = z && z < f; }
    if (!strcmp(vpIt[vpN].id, at)) vpAtivo = vpN;
    vpN++;
  }
}
static void vpReler(void) { ponte_pedir(VL_LISTA, "vpn.lista", ""); }
static void vpLigar(int i) {
  if (i < 0 || i >= vpN) { irPara(VP_POR, VI_USBB); return; }
  vpAtivo = i; vpQueria = 1; vpErro[0] = 0; vpEst = VE_LIGANDO; vpOlhou = SDL_GetTicks();
  ponte_pedir(VL_ESTADO, "vpn.ligar", vpIt[i].id);
}
static void vpDesligar(void) { vpQueria = 0; vpErro[0] = 0; vpEst = VE_PARADA; vpLa[0] = 0; vpLaNome[0] = 0; vpOlhou = SDL_GetTicks(); ponte_pedir(VL_ESTADO, "vpn.desligar", ""); }
static void vpCaiu(void) {
  ilha_avisar("vpn", ILHA_ERRO, "aj_shield-off", i18n(vpTrava ? "A VPN caiu. O Nuvio espera ela voltar." : "A VPN caiu. O Nuvio segue sem ela."), 7000, 0);
  if (vpTrava) ped.que = P27P_PAUSAR;
}
static void vpLerEstado(const char *t) {
  int e, antes = vpEst;
  char er[24] = "";
  js_texto_raiz(t, "erro", er, sizeof er);
  e = js_int(t, NULL, "estado", er[0] ? VE_FALHOU : 0);
  if (e == VE_PARADA && vpQueria && !er[0]) return;            // the system's own question is still open
  vpEst = e; snprintf(vpErro, sizeof vpErro, "%s", er);
  vpRx = js_num(t, NULL, "rx", 0); vpTx = js_num(t, NULL, "tx", 0); vpSeg = js_int(t, NULL, "seg", 0);
  if (e == VE_LIGADA && antes != e) { vpLugarEm = 0; vpLa[0] = 0; }
  if ((e == VE_CAIU || e == VE_FALHOU) && antes != e) { if (antes == VE_LIGADA) vpCaiu(); else if (!fase) ilha_avisar("vpn", ILHA_ERRO, "aj_shield-off", vpErroTxt(er), 6000, 0); if (!vpTrava || e == VE_FALHOU) vpQueria = 0; }
}
// The page the phone opens: it cuts the file in pieces, and the TV says which ones arrived.
static int vpCelAbrir(void) {
  static char h[4200];
  int n = snprintf(h, sizeof h,
    "<!doctype html><html><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>VPN</title><style>"
    "body{margin:0;min-height:100vh;background:radial-gradient(circle at 70%% 0,#173a78,#080a12 60%%);color:#f5f6f8;font:17px system-ui;display:grid;place-items:center}"
    "main{width:min(92vw,420px);text-align:center}h1{font-size:30px;margin:0 0 8px}p{color:#c3c9d6;line-height:1.45}"
    "label{display:block;margin:26px 0 12px;padding:20px;border-radius:99px;background:#f5f6f8;color:#0b0c10;font-weight:700}input{display:none}#m{min-height:28px;font-weight:600}</style></head>"
    "<body><main><h1>%s</h1><p>%s</p><label for=f>%s</label><input type=file id=f><div id=m></div></main><script>"
    "var S=s=>new Promise(r=>setTimeout(r,s)),P=location.pathname,m=document.getElementById('m');"
    "document.getElementById('f').onchange=async function(){var F=this.files[0];if(!F)return;if(F.size>262144){m.textContent='%s';return}"
    "var b=new Uint8Array(await F.arrayBuffer()),q='';for(var i=0;i<b.length;i++)q+=String.fromCharCode(b[i]);q=btoa(q);"
    "var n=Math.ceil(q.length/2400),id=Date.now()%%100000;for(var k=0;k<n;k++){m.textContent=Math.round(k*100/n)+'%%';"
    "await fetch(P,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({t:[id,k,n,encodeURIComponent(F.name.slice(0,60)),q.substr(k*2400,2400)].join('|')})});"
    "for(var w=0;w<80;w++){var r=await(await fetch(P+'/s')).text();if(r.indexOf(id+':'+k+':')==0)break;await S(120)}}"
    "for(w=0;w<60;w++){r=await(await fetch(P+'/s')).text();if(r.indexOf(id+'=')==0){m.textContent=r.split('=')[1];break}await S(200)}};"
    "</script></body></html>",
    i18n("Traga a sua VPN"), i18n("Escolha o arquivo .conf ou .ovpn que o serviço de VPN deu para você."), i18n("Escolher o arquivo"), i18n("Este arquivo não é de WireGuard nem de OpenVPN."));
  free(vpCel.b); memset(&vpCel, 0, sizeof vpCel);
  return n > 0 && (size_t)n < sizeof h && celular_abrir_sessao(i18n("Traga a sua VPN"), h);
}
static int b64v(int c) { return c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 71 : c >= '0' && c <= '9' ? c + 4 : c == '+' ? 62 : c == '/' ? 63 : -1; }
static size_t vp64(const char *s, char *d) {   // base64, in place of its own reader: pieces never carry padding in the middle
  size_t n = 0; unsigned v = 0; int b = 0;
  for (; *s; s++) { int k = b64v((unsigned char)*s); if (k < 0) continue; v = v << 6 | (unsigned)k; b += 6; if (b >= 8) { b -= 8; d[n++] = (char)(v >> b); } }
  d[n] = 0;
  return n;
}
static int vpCelId;
static void vpCelular(void) {
  static char d[CEL_CORPO_MAX + 1];
  char *p[5], st[300];
  int k, n;
  if (fase != VP_POR || !celular_pegar(d, sizeof d)) return;
  p[0] = d;
  for (int i = 1; i < 5; i++) { char *q = strchr(p[i - 1], '|'); if (!q) return; *q = 0; p[i] = q + 1; }
  k = atoi(p[1]); n = atoi(p[2]); vpCelId = atoi(p[0]);
  if (n < 1 || n > 160 || k < 0 || k >= n) return;
  if (!k) { free(vpCel.b); memset(&vpCel, 0, sizeof vpCel); vpCel.de = n; vpCel.b = calloc((size_t)n, 2401); }
  if (!vpCel.b || k != vpCel.prox || n != vpCel.de) return;
  { size_t z = strlen(p[4]); if (z > 2400) return; memcpy(vpCel.b + vpCel.n, p[4], z + 1); vpCel.n += z; }
  vpCel.prox++;
  snprintf(st, sizeof st, "%d:%d:", vpCelId, k); celular_status(st);
  if (k + 1 == n) {
    char nome[96]; size_t z = 0;
    for (const char *s = p[3]; *s && z + 1 < sizeof nome; s++) { unsigned v; if (*s == '%' && sscanf(s + 1, "%2x", &v) == 1) { nome[z++] = (char)v; s += 2; } else nome[z++] = *s; }
    nome[z] = 0;
    char *tudo = malloc(vpCel.n + 120);
    if (tudo) { int c = snprintf(tudo, 110, "%s\n", nome); vp64(vpCel.b, tudo + c); ponte_pedir(VL_POR, "vpn.por", tudo); free(tudo); }
    free(vpCel.b); memset(&vpCel, 0, sizeof vpCel);
  }
}
static void vpPor(const char *r) {       // a file went in (or did not)
  char e[24] = "", id[20] = "", st[300];
  const char *m;
  if (!strcmp(r, "{}")) return;
  js_texto_raiz(r, "erro", e, sizeof e); js_texto_raiz(r, "id", id, sizeof id);
  m = id[0] ? i18n("Arquivo adicionado. Veja a TV.") : vpErroTxt(e);
  if (vpCelId) { snprintf(st, sizeof st, "%d=%s", vpCelId, m); celular_status(st); vpCelId = 0; }
  if (!id[0]) { p27_avisar(m); return; }
  snprintf(vpUser, sizeof vpUser, "novo%s", id);          // vpPasso opens it when the list arrives
  vpReler();
}
static void vpPasso(Uint32 agora) {
  char *r;
  if (!vpLido) { vpLido = 1; vpReler(); }
  if ((r = ponte_pegar(VL_LISTA))) {
    static int primeira = 1;
    if (r[0]) vpLerLista(r);
    free(r);
    if (primeira) { primeira = 0; if (vpAuto && vpN && !vpIt[vpAtivo].falta) vpLigar(vpAtivo); }
    if (!strncmp(vpUser, "novo", 4)) {
      vpUser[0] = 0;
      if (fase / 10 == P27_VPN) { vpSel = vpAtivo; celular_fechar(); if (vpN && vpIt[vpSel].falta) irPara(VP_UM, VI_SENHA); else { irPara(VP_CASA, VI_LIGA); vpLigar(vpAtivo); } }
    }
  }
  if ((r = ponte_pegar(VL_ESTADO))) { if (r[0]) vpLerEstado(r); free(r); }
  if ((r = ponte_pegar(VL_POR))) { vpPor(r); free(r); }
  if ((r = ponte_pegar(VL_FEITO))) {     // the system's windows: the picker, or "allow this VPN?"
    char e[24] = "";
    js_texto_raiz(r, "erro", e, sizeof e);
    if (e[0]) { vpEst = VE_FALHOU; vpQueria = 0; snprintf(vpErro, sizeof vpErro, "%s", e); if (fase) p27_avisar(vpErroTxt(e)); }
    else vpPor(r);
    free(r);
  }
  if ((r = ponte_pegar(VL_USB))) {
    vpNUsb = 0;
    for (const char *b = js_array(r, NULL, "itens"); b && vpNUsb < 20; b = js_prox(js_fim(b))) {
      char t[8] = ""; const char *f = js_fim(b);
      js_texto(b, f, "nome", vpUsb[vpNUsb].nome, sizeof vpUsb[0].nome); js_texto(b, f, "arq", vpUsb[vpNUsb].arq, sizeof vpUsb[0].arq); js_texto(b, f, "tipo", t, sizeof t);
      vpUsb[vpNUsb++].ovpn = !strcmp(t, "ovpn");
    }
    free(r);
  }
  if ((r = ponte_pegar(VL_LUGAR))) {
    char c[3] = "", n[64] = "";
    js_texto_raiz(r, "pais", c, sizeof c); js_texto_raiz(r, "nome", n, sizeof n);
    if (c[0] && vpEst == VE_LIGADA) { memcpy(vpLa, c, 3); memcpy(vpLaNome, n, sizeof n); vpMs = js_int(r, NULL, "ms", 0); }
    else if (c[0] && vpEst == VE_PARADA) { memcpy(vpAqui, c, 3); memcpy(vpAquiNome, n, sizeof n); }
    free(r);
  }
  vpCelular();
  { int na = fase / 10 == P27_VPN;
    if ((na || vpQueria || vpEst) && !ponte_espera(VL_ESTADO) && agora - vpOlhou > (na || vpEst == VE_LIGANDO ? 1000u : 4000u)) {
      vpOlhou = agora;
      ponte_pedir(VL_ESTADO, "vpn.estado", "");
      if (!ponte_espera(VL_FEITO)) ponte_pedir(VL_FEITO, "vpn.chegou", "");
    }
    if (na && !ponte_espera(VL_LUGAR) && (!vpLugarEm || agora - vpLugarEm > 30000u) && ((vpEst == VE_LIGADA && !vpLa[0]) || (vpEst == VE_PARADA && !vpAqui[0]) || (vpEst == VE_LIGADA && agora - vpLugarEm > 30000u))) {
      vpLugarEm = agora ? agora : 1; ponte_pedir(VL_LUGAR, "vpn.lugar", "");
    } }
}
static void vpAbrir(void) { vpLugarEm = 0; vpReler(); irPara(VP_CASA, VI_LIGA); }

// --- drawing ------------------------------------------------------------------------------
static void vpPino(GfxRect g, GloboPonto p, const char *s, Cor c, int pulsa) {
  float x, y, d = (cel() ? 8.0f : 7.0f) * U, o = pulsa && !simples() ? (float)(SDL_GetTicks() % 1800u) / 1800.0f : 0.4f;
  if (!globo_onde(g, vpLon, vpLat, p, &x, &y)) return;
  { float k = d * (1.6f + 2.2f * o); gfx_anel((GfxRect){ x - k, y - k, 2 * k, 2 * k }, 0.5f, 2.0f, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 0.55f * (1.0f - o)); }
  gfx_cor((GfxRect){ x - d, y - d, 2 * d, 2 * d }, 0.5f, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 0.9f);
  gfx_cor((GfxRect){ x - d * 0.5f, y - d * 0.5f, d, d }, 0.5f, 1, 1, 1, 1);
  T(E(cel() ? 14.0f : 17.0f, 1), s, x + 15.0f * U, y - 16.0f * U, 200.0f * U, C1);
}
static void vpGlobo(GfxRect g) {
  static const Cor VERDE = { 110, 231, 165 };
  GloboPonto a = { 121, 14 }, b = a;
  int ta = vpAqui[0] && globo_pais(vpAqui, &a), tb = vpEst == VE_LIGADA && vpLa[0] && globo_pais(vpLa, &b);
  GloboPonto m = ta && tb ? (GloboPonto){ a.lon + (fmodf(b.lon - a.lon + 540.0f, 360.0f) - 180.0f) * 0.5f, (a.lat + b.lat) * 0.5f } : tb ? b : ta ? a : (GloboPonto){ vpLon + (simples() ? 0.0f : 0.5f), 14 };
  vpLon = globo_gira(vpLon, m.lon, anim_politica_reduzida ? 1.0f : 0.07f); vpLat += (m.lat - vpLat) * (anim_politica_reduzida ? 1.0f : 0.07f);
  globo_desenhar(g, vpLon, vpLat, ac, NULL, 0, 0);
  if (ta && tb && strcmp(vpAqui, vpLa)) {                 // the way: pearls that run from here to there
    int n = 26;
    for (int i = 1; i < n; i++) {
      float f = (float)i / (float)n, x0_, y0_, x1, y1, h = sinf(f * 3.14159f) * g.w * 0.06f, l;
      if (!globo_onde(g, vpLon, vpLat, a, &x0_, &y0_) || !globo_onde(g, vpLon, vpLat, b, &x1, &y1)) break;
      l = simples() ? 0.7f : 0.35f + 0.65f * powf(0.5f + 0.5f * sinf(f * 9.0f - (float)SDL_GetTicks() * 0.004f), 3.0f);
      gfx_cor((GfxRect){ x0_ + (x1 - x0_) * f - 2.5f * U, y0_ + (y1 - y0_) * f - h - 2.5f * U, 5.0f * U, 5.0f * U }, 0.5f, 1, 1, 1, l);
    }
  }
  if (ta) vpPino(g, a, vpAquiNome, C1, !tb);
  if (tb) vpPino(g, b, vpLaNome, VERDE, 1);
}
static void vpTamanho(double v, char *d, size_t n) { if (v >= 1e9) snprintf(d, n, "%.1f GB", v / 1e9); else if (v >= 1e6) snprintf(d, n, "%.0f MB", v / 1e6); else snprintf(d, n, "%.0f KB", v / 1e3); }
static const char *vpTipoTxt(int ovpn) { return ovpn ? "OpenVPN" : "WireGuard"; }
static void vpOpcoes(GfxRect p) {
  float y = p.y + 14.0f * U, h = 52.0f * U, x = p.x + 10.0f * U, w = p.w - 20.0f * U;
  T(E(20, 1), i18n("Opções"), p.x + 22.0f * U, y, w, C1); y += 40.0f * U;
  for (int i = 0; i < vpN; i++, y += h) linha(VI_ITEM + i, x, y, w, h, "aj_key-round", vpIt[i].nome, vpIt[i].falta ? i18n("Falta o nome e a senha") : vpTipoTxt(vpIt[i].ovpn), i == vpAtivo && vpN > 1 ? i18n("Em uso") : "", -1);
  linha(VI_MAIS, x, y, w, h, "aj_plus", i18n("Adicionar arquivo de VPN"), vpTemOvpn ? ".conf, .ovpn" : ".conf", "", -1); y += h + 8.0f * U;
  linha(VI_AUTO, x, y, w, h, "aj_zap", i18n("Ligar ao abrir o Nuvio"), NULL, "", vpAuto); y += h;
  linha(VI_TRAVA, x, y, w, h, "aj_shield", i18n("Parar os vídeos se ela cair"), NULL, "", vpTrava); y += h;
}
static float vpAltura(void) { return (54.0f + 52.0f * (float)(vpN + 3) + 18.0f) * U; }
static void vpCasa(void) {
  static const Cor VERDE = { 110, 231, 165 };
  const char *tit = vpEst == VE_LIGADA ? (vpLaNome[0] ? vpLaNome : i18n("Protegido")) : vpEst == VE_LIGANDO ? i18n("Conectando…") : vpEst == VE_CAIU ? i18n("A VPN caiu") : i18n("Sem VPN");
  const char *cima = i18n(vpEst == VE_LIGADA ? "Protegido" : vpEst == VE_LIGANDO ? "Falando com o servidor" : "Desprotegido");
  const char *sub_ = vpErro[0] && vpEst != VE_LIGADA ? vpErroTxt(vpErro) : vpEst == VE_LIGADA ? i18n("Tudo do Nuvio Legacy+ passa pela sua própria VPN.") : vpN ? i18n("Só o Nuvio usa a VPN. Os outros apps continuam como estão.") : i18n("Adicione o arquivo que o seu serviço de VPN deu para você.");
  int viva = vpEst == VE_LIGADA || vpEst == VE_LIGANDO || vpEst == VE_CAIU;
  const char *bot = i18n(viva ? "Desligar" : vpN ? "Ligar" : "Adicionar um arquivo");
  char a[40], b[40], m[160];
  fundo(NULL, 0);
  idioma_maiusc(m, sizeof m, cima);
  if (cel()) {
    float y0, y = topo(i18n("Ajustes"), "VPN") - rol, x = x0(), w = lar(), g = fminf(w, LH * 0.42f);
    y0 = y + rol;
    gfx_recorte(0, y0, LW, LH - y0); cy0 = y0; cy1 = LH;
    vpGlobo((GfxRect){ (LW - g) * 0.5f, y, g, g }); y += g + 10.0f * U;
    T(E(13, 1), m, x, y, w, vpEst == VE_LIGADA ? VERDE : C3); y += 20.0f * U;
    T(cabe(40, 20, 1, tit, w), tit, x, y, w, C1); y += altE(E(40, 1)) + 2.0f * U;
    y += P(E(15, 0), sub_, x, y, w, C2, 3) + 14.0f * U;
    botao(VI_LIGA, x, y, w, 54, bot, "aj_power", 1); y += 70.0f * U;
    { GfxRect p = { x, y, w, vpAltura() }; painel(p, 24); vpOpcoes(p); y += p.h + 28.0f * U; }
    rolMax = fmaxf(0.0f, y + rol - LH); gfx_sem_recorte(); cy0 = 0; cy1 = LH;
    return;
  }
  vpGlobo((GfxRect){ Q(480), Q(-20), Q(1100), Q(1100) });
  migalhas("Ajustes", "Este aparelho", "VPN");
  { float x = Q(160), y = Q(168), w = Q(640), bw;
    gfx_cor((GfxRect){ x, y + Q(6), Q(13), Q(13) }, 0.5f, (vpEst == VE_LIGADA ? VERDE.r : 190) / 255.0f, (vpEst == VE_LIGADA ? VERDE.g : 196) / 255.0f, (vpEst == VE_LIGADA ? VERDE.b : 207) / 255.0f, 1);
    T(E(13.5f, 1), m, x + Q(24), y, w, vpEst == VE_LIGADA ? VERDE : C3); y += Q(28);
    { TxtEstilo e = cabe(72, 30, 1, tit, Q(700)); T(e, tit, x - 2, y, Q(700), C1); y += altE(e) + Q(8); }
    y += P(E(18, 0), sub_, x, y, w, C2, 3) + Q(28);
    bw = botao(VI_LIGA, x, y, 0, 48, bot, "aj_power", 1) + Q(16);
    if (vpN > 1 && !viva) botao(VI_MUDA, x + bw, y, 0, 48, i18n("Trocar arquivo"), "aj_key-round", 0);
    y += Q(112);
    if (vpEst == VE_LIGADA) {
      static const char *const R[3] = { "Ligada há", "Recebido", "Resposta" };
      for (int i = 0; i < 3 - (vpMs <= 0); i++) {
        if (!i) { if (vpSeg >= 3600) snprintf(a, sizeof a, "%d:%02d:%02d", vpSeg / 3600, vpSeg / 60 % 60, vpSeg % 60); else snprintf(a, sizeof a, "%d:%02d", vpSeg / 60, vpSeg % 60); }
        else if (i == 1) vpTamanho(vpRx, a, sizeof a); else snprintf(a, sizeof a, "%d ms", vpMs);
        snprintf(b, sizeof b, "%s", i18n(R[i]));
        T(E(30, 1), a, x + Q(195) * (float)i, y, Q(180), C1); T(E(13.5f, 0), b, x + Q(195) * (float)i, y + Q(52), Q(180), C3);
      }
    } }
  { GfxRect p = { LW - Q(540), Q(190), Q(480), fminf(vpAltura(), LH - Q(300)) };
    painel(p, 26);
    gfx_recorte(p.x - 8, p.y + 2, p.w + 16, p.h - 4); cy0 = p.y; cy1 = p.y + p.h;
    vpOpcoes((GfxRect){ p.x, p.y - rol, p.w, p.h });
    rolMax = fmaxf(0.0f, vpAltura() - p.h); gfx_sem_recorte(); cy0 = 0; cy1 = LH;
    if (foco >= VI_MAIS) seguir(p.y + 50.0f * U, p.y + p.h - 12.0f * U); }
  T(E(14, 0), i18n("O arquivo da VPN fica trancado neste aparelho. Ele nunca é sincronizado nem enviado."), Q(160), LH - Q(66), LW * 0.7f, C3);
}
static void vpPorTela(void) {
  const char *u = celular_url();
  char cod[140];
  fundo(NULL, 0);
  snprintf(cod, sizeof cod, "%s", u && !strncmp(u, "http://", 7) ? u + 7 : u ? u : "");
  if (cel()) {        // on the phone itself there is nothing to scan
    float y = topo("VPN", i18n("Traga a sua VPN")), x = x0(), w = lar();
    y += P(E(16, 0), i18n("Escolha o arquivo .conf ou .ovpn que o serviço de VPN deu para você."), x, y, w, C2, 4) + 20.0f * U;
    botao(VI_ARQ, x, y, w, 54, i18n("Escolher o arquivo"), "aj_folder-open", 1); y += 70.0f * U;
    P(E(14, 0), i18n("O Nuvio Legacy+ não inclui nem vende VPN."), x, y, w, C3, 3);
    return;
  }
  migalhas("Este aparelho", "VPN", "Adicionar um arquivo");
  { float x = Q(160), y = Q(176);
    TxtEstilo e = cabe(54, 30, 1, i18n("Traga a sua VPN"), Q(1300));
    T(e, i18n("Traga a sua VPN"), x, y, Q(1400), C1); y += altE(e) + Q(8);
    T(E(18, 0), i18n(vpTemOvpn ? "WireGuard (.conf) e OpenVPN (.ovpn). Grátis ou pago, do serviço que você escolher." : "WireGuard (.conf). Grátis ou pago, do serviço que você escolher."), x, y, Q(1500), C2); }
  { GfxRect p = { Q(160), Q(400), Q(930), Q(456) }, s = { Q(1140), Q(400), Q(620), Q(456) };
    float l = Q(360), x = p.x + Q(48), y = p.y + Q(48), tx = x + l + Q(48), tw = p.x + p.w - tx - Q(30);
    painel(p, 26); painel(s, 26);
    if (u && u[0]) celb_qr_desenhar_placa(u, x, y, l, Q(36), 1.0f);
    else { gfx_cor((GfxRect){ x, y, l, l }, 0.1f, 1, 1, 1, 0.07f); P(E(16, 0), i18n("Ligue a TV no Wi-Fi para usar o celular."), x + Q(30), y + Q(130), l - Q(60), C2, 4); }
    { char m[80]; idioma_maiusc(m, sizeof m, i18n("O mais rápido")); T(E(13, 1), m, tx, y + Q(28), tw, cAcT); }
    { TxtEstilo e = cabe(30, 16, 1, i18n("Pelo celular"), tw); T(e, i18n("Pelo celular"), tx, y + Q(56), tw, C1); }
    P(E(17, 0), i18n("Aponte a câmera, escolha o arquivo e pronto. Ele vai direto para a TV, pelo seu Wi-Fi."), tx, y + Q(118), tw, C2, 5);
    if (vpCel.de) { char a[20]; barra(tx, y + Q(300), tw, Q(8), (float)vpCel.prox / (float)vpCel.de); snprintf(a, sizeof a, "%d%%", vpCel.prox * 100 / vpCel.de); T(E(14, 1), a, tx, y + Q(316), tw, C1); }
    else if (ponte_espera(VL_POR)) T(E(15, 1), i18n("Conferindo o arquivo…"), tx, y + Q(310), tw, C1);
    else if (cod[0]) T(cabe(15, 9, 1, cod, tw), cod, tx, y + Q(310), tw, C3);
    x = s.x + Q(44); tw = s.w - Q(88);
    { TxtEstilo e = cabe(25, 14, 1, i18n("De um pendrive"), tw - Q(190)); T(e, i18n("De um pendrive"), x, y, tw - Q(180), C1); }
    P(E(15, 0), i18n("Conecte o pendrive. O Nuvio acha os arquivos."), x, y + Q(52), tw - Q(200), C3, 3);
    { char a[300]; lmcaminho_arte("c_usb", a, sizeof a); capa(a, (GfxRect){ s.x + s.w - Q(236), s.y - Q(30), Q(260), Q(194) }, 0, 1.0f); }
    linha(VI_USBB, x - Q(14), s.y + Q(200), tw + Q(28), Q(86), "aj_usb", i18n("Procurar no pendrive"), i18n("E na pasta Download deste aparelho"), "", -1);
    linha(VI_ARQ, x - Q(14), s.y + Q(296), tw + Q(28), Q(86), "aj_folder-open", i18n("Escolher o arquivo"), i18n("Com o seletor do aparelho"), "", -1);
  }
  T(E(14, 0), i18n("O Nuvio Legacy+ não inclui nem vende VPN."), Q(160), LH - Q(66), LW * 0.7f, C3);
}
static void vpUsbTela(void) {
  float y = topo("VPN", i18n("De um pendrive")), x = x0(), w = cel() ? lar() : Q(1000), h = 62.0f * U;
  fundo(NULL, 0); nIt = 0;
  y = topo("VPN", i18n("De um pendrive"));
  painel((GfxRect){ x, y, w, h * (float)(vpNUsb ? vpNUsb > 9 ? 9 : vpNUsb : 1) + 20.0f * U }, 24);
  if (!vpNUsb) { T(E(17, 0), i18n(ponte_espera(VL_USB) ? "Procurando…" : "Nenhum arquivo .conf ou .ovpn encontrado."), x + 24.0f * U, y + 28.0f * U, w - 48.0f * U, C2); pe(i18n("Voltar")); return; }
  for (int i = 0; i < vpNUsb && i < 9; i++) linha(VI_ACHADO + i, x + 10.0f * U, y + 10.0f * U + h * (float)i, w - 20.0f * U, h, "aj_key-round", vpUsb[i].nome, vpTipoTxt(vpUsb[i].ovpn), "", -1);
  pe(i18n("OK escolhe · Voltar"));
}
static void vpUmTela(void) {
  float y, x = x0(), w = cel() ? lar() : Q(900), h = 62.0f * U;
  int n = 2 + vpIt[vpSel].ovpn;
  fundo(NULL, 0);
  y = topo(vpTipoTxt(vpIt[vpSel].ovpn), vpIt[vpSel].nome);
  T(E(16, 0), vpIt[vpSel].host, x, y, w, C3); y += 36.0f * U;
  painel((GfxRect){ x, y, w, h * (float)n + 20.0f * U }, 24); y += 10.0f * U;
  linha(VI_USAR, x + 10.0f * U, y, w - 20.0f * U, h, "aj_power", i18n("Ligar com este arquivo"), NULL, "", -1); y += h;
  if (n == 3) { linha(VI_SENHA, x + 10.0f * U, y, w - 20.0f * U, h, "aj_user-round", i18n("Nome e senha"), i18n(vpIt[vpSel].falta ? "Este arquivo pede os dois" : "Guardados neste aparelho"), "", -1); y += h; }
  linha(VI_TIRA, x + 10.0f * U, y, w - 20.0f * U, h, "aj_trash-2", i18n(vpTira ? "OK de novo para apagar" : "Apagar este arquivo"), NULL, "", -1);
  pe(i18n("Voltar"));
}
static void vpDesenhar(int p) {
  if (p == VP_POR % 10) vpPorTela(); else if (p == VP_USB % 10) vpUsbTela(); else if (p == VP_UM % 10 && vpSel < vpN) vpUmTela(); else vpCasa();
}

// --- keys ------------------------------------------------------------------------------------
static void vpVaiPor(void) { if (vpN >= VP_MAX) { p27_avisar(vpErroTxt("cheio")); return; } if (!cel()) vpCelAbrir(); irPara(VP_POR, cel() ? VI_ARQ : VI_USBB); }
static void vpSenhaVeio(const char *s) {
  char a[420];
  if (vpSel >= vpN) return;
  snprintf(a, sizeof a, "%s\n%.190s\n%.190s", vpIt[vpSel].id, vpUser, s);
  vpUser[0] = 0;
  { char *r = ponte("vpn.senha", a); free(r); }
  vpIt[vpSel].falta = 0; memset(a, 0, sizeof a);
  irPara(VP_CASA, VI_LIGA); vpLigar(vpSel);
}
static void vpNomeVeio(const char *s) { if (!s[0]) return; snprintf(vpUser, sizeof vpUser, "%.190s", s); digitar(i18n("Senha"), i18n("Senha da VPN"), 120, NULL, 1, vpSenhaVeio); }
static void vpVoltar(int p) {
  vpTira = 0;
  if (p == VP_CASA % 10) { p27_fechar(); return; }
  if (p == VP_USB % 10) { vpVaiPor(); return; }
  celular_fechar();
  irPara(VP_CASA, p == VP_UM % 10 ? VI_ITEM + vpSel : vpN ? VI_MAIS : VI_LIGA);
}
static void vpOpcao(const char *k, int v) { char a[24]; snprintf(a, sizeof a, "%s=%d", k, v); free(ponte("vpn.opcao", a)); }
static void vpAtivar(int p, int id) {
  (void)p;
  if (id != VI_TIRA) vpTira = 0;
  if (id >= VI_ACHADO && id < VI_ACHADO + 20) { ponte_pedir(VL_POR, "vpn.usbpor", vpUsb[id - VI_ACHADO].arq); return; }
  if (id >= VI_ITEM && id < VI_ITEM + vpN) { vpSel = id - VI_ITEM; irPara(VP_UM, VI_USAR); return; }
  switch (id) {
    case VI_LIGA:
      if (vpEst == VE_LIGADA || vpEst == VE_LIGANDO || vpEst == VE_CAIU) vpDesligar();
      else if (!vpN) vpVaiPor();
      else if (vpIt[vpAtivo].falta) { vpSel = vpAtivo; irPara(VP_UM, VI_SENHA); }
      else vpLigar(vpAtivo);
      break;
    case VI_MUDA: { int i = (vpAtivo + 1) % vpN; if (vpIt[i].falta) { vpSel = i; irPara(VP_UM, VI_SENHA); } else vpLigar(i); } break;
    case VI_MAIS: vpVaiPor(); break;
    case VI_AUTO: vpAuto = !vpAuto; vpOpcao("auto", vpAuto); break;
    case VI_TRAVA: vpTrava = !vpTrava; vpOpcao("trava", vpTrava); break;
    case VI_USBB: vpNUsb = 0; ponte_pedir(VL_USB, "vpn.usb", ""); irPara(VP_USB, VI_ACHADO); break;
    case VI_ARQ: free(ponte("vpn.escolher", "")); break;
    case VI_USAR: if (vpIt[vpSel].falta) { foco = VI_SENHA; break; } irPara(VP_CASA, VI_LIGA); vpLigar(vpSel); break;
    case VI_SENHA: digitar(i18n("Nome"), i18n("Nome de usuário da VPN"), 120, NULL, 0, vpNomeVeio); break;
    case VI_TIRA:
      if (!vpTira) { vpTira = 1; break; }
      vpTira = 0;
      if (vpSel == vpAtivo && vpEst) vpDesligar();
      free(ponte("vpn.tirar", vpIt[vpSel].id)); vpReler(); vpN = 0; irPara(VP_CASA, VI_LIGA);
      break;
    default: break;
  }
}
