// O DESENHO DO CARTAO DAS OUTRAS VERSOES (ajustes_ux_outraver.inc): a mesma ilha
// das outras folhas dos Ajustes. No alto qual app e, a versao nova e a que esta
// neste aparelho; no meio o que mudou, que rola; embaixo a situacao, a barra do
// download e os botoes, que empilham na largura toda quando nao cabem lado a
// lado (celular em pe, texto grande).
#ifdef NV_ANDROID
#define OV_LEADING     34.0f
#define OV_VERSAO_H    74.0f             // o nome e, embaixo, a data
#define OV_L_PAGINA    9                 // a ultima linha: o endereco da pagina
#define OV_QUEBRAR_MS  3.0               // o quanto de um quadro a quebra do texto pode tomar

static float ovRecuo(int tipo) { return tipo == OV_L_ITEM ? 26.0f : tipo == OV_L_SUBITEM ? 54.0f : 0.0f; }

static int ovPorLinha(int ini, int n, int tipo, int comeco, float h) {
  if (ovT.n == ovT.cap) {
    int cap = ovT.cap ? ovT.cap * 2 : 256;
    OvLinha *l = realloc(ovT.l, (size_t)cap * sizeof *l);
    if (!l) return 0;
    ovT.l = l; ovT.cap = cap;
  }
  ovT.l[ovT.n++] = (OvLinha){ ini, (short)n, (char)tipo, (char)comeco, ovT.alt };
  ovT.alt += h;
  return 1;
}

// Quantos bytes de s[0..n) cabem em `w`: palavras inteiras; a palavra que
// sozinha nao cabe (um endereco) e cortada entre letras.
static int ovCabe(TxtEstilo e, const char *s, int n, float w) {
  char t[600];
  int k = 0;
  while (k < n) {
    int z = k;
    while (z < n && s[z] == ' ') z++;
    z += (int)txt_token_tam(s + z);
    if (z > n) z = n;
    if (z == k || z >= (int)sizeof t) break;
    memcpy(t, s, (size_t)z); t[z] = 0;
    if ((float)txt_largura(e, t) > w) break;
    k = z;
  }
  if (k) return k;
  while (k < n) {
    int z = k + 1;
    while (z < n && ((unsigned char)s[z] & 0xC0) == 0x80) z++;
    if (z >= (int)sizeof t) break;
    memcpy(t, s, (size_t)z); t[z] = 0;
    if (k && (float)txt_largura(e, t) > w) break;
    k = z;
  }
  return k;
}

// Uma linha do log (sem o \n) vira uma ou mais linhas na tela. 0 = sem memoria.
static int ovQuebrarUma(const char *p, const char *fim, float w) {
  int tipo = *p, comeco = 1;
  if (tipo == OV_L_VERSAO) {
    if (ovT.n) ovT.alt += 26.0f;
    return ovPorLinha((int)(p - ovT.txt), (int)(fim - p), tipo, 1, OV_VERSAO_H);
  }
  p++;
  if (tipo == OV_L_SECAO) {
    ovT.alt += 12.0f;
    return ovPorLinha((int)(p - ovT.txt), (int)(fim - p), tipo, 1, 38.0f);
  }
  while (p < fim) {
    int n;
    while (p < fim && *p == ' ') p++;
    if (p >= fim) break;
    n = ovCabe(TXT_V2_24, p, (int)(fim - p), w - ovRecuo(tipo));
    if (!ovPorLinha((int)(p - ovT.txt), n, tipo, comeco, OV_LEADING)) return 0;
    comeco = 0;
    p += n;
  }
  ovT.alt += 5.0f;
  return 1;
}

// O TEXTO DO CARTAO, quebrado aos poucos: sao ate 64 KB, mais de mil linhas, e
// medir tudo de uma vez pararia o quadro. O alto fica pronto no primeiro.
static void ovQuebrar(const OvInfo *o, float w) {
  float escala = gfx_escala();
  int lingua = ajustes_idioma();
  Uint64 ini = SDL_GetPerformanceCounter(), limite;
  if (ovT.fonte != ovFolha || ovT.ger != o->logGer) {
    free(ovT.txt);
    ovT.txt = outraver_log(ovFolha - 1);
    ovT.fonte = ovFolha; ovT.ger = o->logGer;
    ovT.larg = 0.0f;
  }
  if (ovT.larg != w || ovT.escala != escala || ovT.idioma != lingua) {
    ovT.larg = w; ovT.escala = escala; ovT.idioma = lingua;
    ovT.n = 0; ovT.alt = 0.0f;
    ovT.p = ovT.txt && ovT.txt[0] ? ovT.txt : NULL;
  }
  limite = (Uint64)((double)SDL_GetPerformanceFrequency() * OV_QUEBRAR_MS / 1000.0);
  while (ovT.p) {
    const char *fim = strchr(ovT.p, '\n');
    if (!fim) fim = ovT.p + strlen(ovT.p);
    if (fim > ovT.p && !ovQuebrarUma(ovT.p, fim, w)) { ovT.p = NULL; break; }
    ovT.p = *fim ? fim + 1 : fim;
    if (!*ovT.p) {
      ovT.p = NULL;
      ovT.alt += 22.0f;
      ovPorLinha(-1, 0, OV_L_PAGINA, 1, OV_LEADING);
    }
    if (SDL_GetPerformanceCounter() - ini > limite) break;
  }
}

static void ovDesenharLinha(const OvLinha *l, float x, float y, float w, float a) {
  char t[600];
  float tx = x + ovRecuo(l->tipo);
  int n = l->n < (int)sizeof t ? l->n : (int)sizeof t - 1;
  if (l->tipo == OV_L_PAGINA) {
    TxtLinha p = txt_linha_corta(TXT_AJ_SUB, ov_fonte(ovFolha - 1)->pagina, AJ_TX, w);
    txt_desenhar_alpha(p, x, y, 0.5f * a);
    return;
  }
  memcpy(t, ovT.txt + l->ini, (size_t)n);
  t[n] = 0;
  if (l->tipo == OV_L_VERSAO) {          // \x01, '1' ou '0', o instante, \t, o nome (outraverrel.h)
    const char *nome = strchr(t, '\t');
    char data[40], meta[160];
    TxtLinha c;
    ovData(atoll(t + 2), data, sizeof data);
    snprintf(meta, sizeof meta, "%s%s%s", data, data[0] && t[1] == '0' ? " · " : "",
             t[1] == '0' ? i18n("sem arquivo para Android") : "");
    c = txt_linha_corta(TXT_AJ_TIT28, nome ? nome + 1 : "", AJ_TX, w);
    txt_desenhar_alpha(c, x, y + 2.0f, a);
    c = txt_linha_corta(TXT_AJ_SUB, meta, AJ_TX, w);
    txt_desenhar_alpha(c, x, y + 40.0f, 0.5f * a);
    return;
  }
  if (l->tipo == OV_L_SECAO) {
    TxtLinha c = ajTxtC(TXT_ILHA_SECAO, t, w);
    txt_desenhar_alpha(c, x, y + 4.0f, 0.95f * a);
    return;
  }
  if (l->comeco && l->tipo != OV_L_TEXTO) {
    TxtLinha c = ajTxt(TXT_V2_24, "\xe2\x80\xa2");
    txt_desenhar_alpha(c, tx - 20.0f, y, 0.55f * a);
  }
  txt_desenhar_alpha(txt_linha_cru(TXT_V2_24, t, AJ_TX), tx, y, (l->tipo == OV_L_TEXTO ? 0.72f : 0.86f) * a);
}

// O que mudou, na janela [topo,base): so as linhas a vista, com as bordas que
// ainda escondem texto esmaecidas.
static void ovDesenharLog(const OvInfo *o, float x, float w, float topo, float base) {
  float vista = base - topo;
  int i;
  if (vista < 1.0f) return;
  ovQuebrar(o, w);
  ovMax = ovT.alt > vista ? ovT.alt - vista : 0.0f;
  // Com o texto ainda a quebrar (o celular girou, a lista trouxe outro), a altura e so a do que
  // ja quebrou: cortar por ela jogaria para cima quem lia mais abaixo. Ha sempre lugar para mais
  // uma seta; o fim de verdade vale quando a quebra acaba.
  if (ovT.p) ovMax = fmaxf(ovMax, fmaxf(ovRolar, ovAlvo) + OV_PASSO_ROLAR);
  if (ovAlvo > ovMax) ovAlvo = ovMax;
  if (ovRolar > ovMax) ovRolar = ovMax;
#ifdef NV_TOUCH_UI
  if (ajTelaCheia()) {
    float r;
    ajToqueCamada();
    r = ajToqueRegistrar(AJT_FONTES, (GfxRect){ x - 44.0f, topo, w + 88.0f, vista },
                         &ajToqueOffset[AJT_FONTES], ovMax, ovRolar, 760 + ovFolha);
    // So o dedo poe o texto num lugar. Sem ele quem anda e a mola, ate onde a seta ou a roda do
    // mouse mandou; e o toque num botao, que solta a rolagem livre (ajToqueLimpar), nao o move.
    if (ajToqueLivre[AJT_FONTES]) { ovRolar = ovAlvo = r; ovVel = 0.0f; }
  }
#endif
  gfx_recorte(x - 4.0f, topo, w + 8.0f, vista);
  for (i = 0; i < ovT.n; i++) {
    const OvLinha *l = &ovT.l[i];
    float y = topo + l->y - ovRolar, h = l->tipo == OV_L_VERSAO ? OV_VERSAO_H : OV_LEADING, a = 1.0f, m = y + h * 0.5f;
    if (y + h < topo) continue;
    if (y > base) break;
    if (ovRolar > 1.0f && m < topo + 40.0f) a = anim_clamp((m - topo) / 40.0f, 0.0f, 1.0f);
    if (ovRolar < ovMax - 1.0f && m > base - 70.0f) a *= anim_clamp((base - m) / 70.0f, 0.0f, 1.0f);
    ovDesenharLinha(l, x, y, w, a);
  }
  gfx_sem_recorte();
}

static const char *ovRotulo(int b) {
  switch (b) {
    case OVB_INSTALAR:  return "Instalar";
    case OVB_ATUALIZAR: return "Atualizar";
    case OVB_ABRIR:     return "Abrir";
    case OVB_CANCELAR:  return "Cancelar";
    case OVB_REMOVER:   return "Remover a antiga";
    case OVB_REPETIR:   return "Tentar de novo";
    default:            return "Fechar";
  }
}
static void ovPont(int b, int x) { (void)x; if (ovFolha && ovFoco != b) { ovFoco = b; ovMexeu = 1; } }

// A frase de baixo; "" = nada a dizer. *alerta = 1 leva o triangulo.
static const char *ovSituacao(const OvInfo *o, int *alerta) {
  static char b[400];
  *alerta = 1;
  switch (o->estado) {
    case OVE_PERMISSAO:   return i18n("Permita instalar apps do Nuvio e tente de novo");
    case OVE_REMOVER:     return i18n("Baixado e conferido. Remova a versão antiga para instalar a nova. O login e os ajustes da antiga saem com ela.");
    case OVE_SEM_ESPACO:  snprintf(b, sizeof b, i18n("Falta espaço neste aparelho: a instalação precisa de cerca de %d MB livres."), o->faltaMb); return b;
    case OVE_NAO_CONFERE: return i18n("O arquivo baixado não passou na conferência e foi apagado.");
    case OVE_FALHOU:      return i18n("Não foi possível agora. Tente novamente.");
    default: break;
  }
  if (o->estado == OVE_PARADO && o->acao == OVA_TROCAR) {
    snprintf(b, sizeof b, i18n("A versão instalada (%s) é um beta antigo do Nuvio Legacy+, que usava o mesmo ID de app. Ela sai primeiro, com o login e os ajustes dela. Este app não muda."), o->instalada);
    return b;
  }
  if (o->estado == OVE_PARADO && o->tiraAntes)
    return i18n("O Android não instala esta versão por cima da que você tem: a assinatura é outra. A antiga sai primeiro, com o login e os ajustes dela. Este app não muda.");
  *alerta = 0;
  switch (o->estado) {
    case OVE_BAIXANDO:   snprintf(b, sizeof b, "%s · %d%%", i18n("Baixando"), o->pct); return b;
    case OVE_CONFERINDO: return i18n("Conferindo o arquivo...");
    case OVE_PRONTO:     return i18n("Baixado e conferido. Confirme a instalação na tela do Android.");
    default: break;
  }
  if (!o->nova[0] || o->acao == OVA_ABRIR) {
    if (o->lista == OVC_SEM_RESPOSTA) return i18n("Não deu para consultar agora");
    if (o->lista == OVC_OK) return o->nova[0] ? "" : i18n("Nenhum arquivo para Android por enquanto.");
    return i18n("Procurando…");
  }
  return i18n(o->acao == OVA_ATUALIZAR ? "A atualização entra por cima: o login e os ajustes desse app ficam."
                                       : "É outro app: fica ao lado deste, com login e ajustes próprios.");
}

#define OV_FRASE_LINHAS 8               // celular em pe com texto grande: 6 em russo, grego, bulgaro e hungaro
static void desenhaOutraVersao(void) {
  GfxRect m = { 300.0f, 70.0f, 1320.0f, 940.0f };
  int b[OV_BOTOES + 1], n, i, alerta, empilha, barra;
  float x, w, topo, y, tx, hTxt, soma = 0.0f;
  char tit[80], sub[260], s[160], data[40] = "";
  const char *frase;
  OvInfo o;
  outraver_info(ovFolha - 1, &o);
  n = ovBotoes(&o, b);
  ponteiro_camada(); ajVeuModal(); ajCentraModal(&m); ajIlha(m, 36.0f, 1.0f, 1.0f);
  x = m.x + 44.0f; w = m.w - 88.0f;

  // Nome do produto: nao traduz.
  snprintf(tit, sizeof tit, "Nuvio Legacy%s%s", o.nova[0] ? " " : "", o.nova);
  if (o.instalada[0]) { ovInstalada(&o, s, sizeof s); snprintf(sub, sizeof sub, "%s · %s", i18n("Instalado"), s); }
  else snprintf(sub, sizeof sub, "%s", i18n("Não instalado"));
  if (o.nova[0] && o.acao != OVA_ABRIR) {
    size_t k = strlen(sub);
    if (!o.outraBuild) ovData(o.novaMs, data, sizeof data);
    if (data[0]) { snprintf(sub + k, sizeof sub - k, " · %s", data); k = strlen(sub); }
    if (o.mb > 0) snprintf(sub + k, sizeof sub - k, " · %d MB", o.mb);
  }
  topo = ajCabecalhoFolha(m, OPCOES[AJ_OV_ESTAVEL + ovFolha - 1].rotulo, tit, sub, 0, 1);

  // De baixo para cima: dicas, botoes, frase, barra; o que sobra e do texto.
  y = m.y + m.h - 40.0f;
  if (!ajTelaCheia()) {
    AjDica d[3] = { { "↑ ↓", "Mais notas" }, { "← →", "Escolher" }, { "Voltar", "Fechar" } };
    y -= 30.0f;
    ajDicasLinha(d, 3, x, y, 1.0f);
    y -= 24.0f;
  }
  for (i = 0; i < n; i++) soma += ajBotaoLargura(ovRotulo(b[i])) + (i ? 12.0f : 0.0f);
  empilha = soma > w;
  y -= empilha ? (float)n * 72.0f - 12.0f : 60.0f;
  { float bx = x, by = y;
    for (i = 0; i < n; i++) {
      int foco = b[i] == ovFoco;
      float bw = w;
      if (empilha) ajBotaoLargo(ovRotulo(b[i]), x, by, w, foco);
      else bw = ajBotao(ovRotulo(b[i]), NULL, bx, by, foco, 1.0f);
      ponteiro_alvo(bx, by - 6.0f, bw, 72.0f, ovPont, NULL, b[i], 0);
      if (empilha) by += 72.0f; else bx += bw + 12.0f;
    } }
  frase = ovSituacao(&o, &alerta);
  tx = x + (alerta ? 38.0f : 0.0f);
  hTxt = frase[0] ? txt_bloco(TXT_AJ_TEXTO, frase, 0, 0, 0, 0, -4000, w - (tx - x), 30.0f, 0, OV_FRASE_LINHAS) : 0.0f;
  if (hTxt > 0.0f) {
    y -= 22.0f + hTxt;
    if (alerta) gfx_icone((GfxRect){ x, y + 2.0f, 24.0f, 24.0f }, "aj_triangle-alert", 0.961f, 0.784f, 0.298f, 1);
    ajBloco(TXT_AJ_TEXTO, frase, tx, y, w - (tx - x), 30.0f, 0.72f, OV_FRASE_LINHAS);
  }
  barra = o.estado == OVE_BAIXANDO || o.estado == OVE_CONFERINDO;
  if (barra) {
    float ar, ag, ab, cheio = o.estado == OVE_CONFERINDO ? 1.0f : (float)o.pct / 100.0f;
    y -= 22.0f;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor((GfxRect){ x, y, w, 10.0f }, 0.5f, 1, 1, 1, 0.12f);
    if (cheio > 0.0f) gfx_cor((GfxRect){ x, y, 10.0f + (w - 10.0f) * cheio, 10.0f }, 0.5f, ar, ag, ab, 1.0f);
  }
  y -= 22.0f;
  gfx_cor((GfxRect){ x, y, w, 1.0f }, 0, 1, 1, 1, 0.09f);
  ovDesenharLog(&o, x, w, topo + 4.0f, y - 6.0f);
}
#endif
