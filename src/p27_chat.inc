// See ltchat.h.
#include "ltchat.h"
#include "legacytube.h"
#define CT_MAX 40
enum { CT_LINHA = 19 };                     // of ponte.h
static struct { char a[44], t[304]; Uint32 em; } ctV[CT_MAX]; static int ctN;
static char ctId[24], ctProx[2000]; static int ctLig = -1, ctEst; static Uint32 ctDepois;   // ctEst: 0 reading, 1 there is, -1 there is none
static int ctLigado(void) { if (ctLig < 0) { char *t = dados_ler("ltchat.txt"); ctLig = t && t[0] == '1'; free(t); } return ctLig; }
int ltchat_pode(void) { const LtItem *v = legacytube_tocando() ? legacytube_item_atual() : NULL; return v && v->vivo && ponte_existe(); }
int ltchat_ligado(void) { return ctLigado() && ltchat_pode(); }
void ltchat_alternar(void) { ctLig = !ctLigado(); dados_gravar_leve("ltchat.txt", ctLig ? "1" : "0"); ctDepois = 0; }
void ltchat_passo(Uint32 agora) {
  char *r, a[2040];
  const LtItem *v;
  if (!ltchat_ligado()) { if (ctId[0]) { ctId[0] = 0; ctN = 0; ponte_pedir(CT_LINHA, "", ""); } return; }
  v = legacytube_item_atual();
  if (strcmp(ctId, v->id)) { snprintf(ctId, sizeof ctId, "%s", v->id); ctN = ctEst = 0; ctProx[0] = 0; ctDepois = agora; ponte_pedir(CT_LINHA, "chat.ler", v->id); return; }
  if ((r = ponte_pegar(CT_LINHA))) {
    int ms = (int)js_num(r, r + strlen(r), "ms", 0), cru = 0;
    char p[2000] = "";
    if (r[0] == '{') js_texto_raiz(r, "prox", p, sizeof p);
    for (const char *b = js_array(r, NULL, "itens"); b; b = js_prox(js_fim(b))) {
      if (ctN == CT_MAX) memmove(&ctV[0], &ctV[1], sizeof *ctV * (size_t)--ctN);
      js_texto(b, js_fim(b), "a", ctV[ctN].a, sizeof ctV[0].a); js_texto(b, js_fim(b), "t", ctV[ctN].t, sizeof ctV[0].t);
      ctV[ctN++].em = agora + (Uint32)(cru++ * 120);                     // they come in one after the other, not all at once
    }
    if (p[0]) { ctEst = 1; snprintf(ctProx, sizeof ctProx, "%s", p); ctDepois = agora + (Uint32)(ms > 0 ? ms : 3000); }
    else { if (!ctN) ctEst = -1; ctProx[0] = 0; ctDepois = agora + 30000u; }   // none, or the net failed: ask from the start, without hurry
    free(r);
    return;
  }
  if (ctDepois && (Sint32)(agora - ctDepois) >= 0 && !ponte_espera(CT_LINHA)) { snprintf(a, sizeof a, "%s\n%s", ctId, ctProx); ctDepois = agora; ponte_pedir(CT_LINHA, "chat.ler", a); }
}
static Cor ctCor(const char *s) {                                        // always the same for the same person
  static const Cor P[] = { { 118, 200, 190 }, { 222, 160, 130 }, { 150, 170, 236 }, { 218, 190, 120 }, { 228, 140, 190 }, { 156, 210, 120 }, { 190, 160, 240 }, { 140, 212, 246 } };
  unsigned h = 5381; for (; *s; s++) h = h * 33u + (unsigned char)*s;
  return P[h % 8];
}
void ltchat_desenhar(Uint32 agora) {
  float ant = gfx_escala(), x, y, w, h, pad, yb;
  GfxRect r;
  int emPe;
  TxtEstilo en, et;
  if (!ltchat_ligado()) return;
  U = cel() ? 3.0f / 1.75f : 1.5f; cores();
  gfx_escala_sair(laEsc());
  emPe = cel() && LH > LW;
  w = emPe ? LW - 24.0f * U : fminf(Q(460), LW * 0.40f); h = emPe ? LH * 0.36f : cel() ? LH * 0.72f : Q(740);
  x = emPe ? 12.0f * U : LW - w - (cel() ? 14.0f * U : Q(70)); y = emPe ? LH * 0.60f : cel() ? LH * 0.08f : Q(150);
  r = (GfxRect){ x, y, w, h }; pad = (cel() ? 16.0f : 21.0f) * U;
  gfx_cor(r, ra(r, 26), 0.055f, 0.06f, 0.085f, 0.72f);
  if (!simples()) gfx_luz_canto(r, ra(r, 26), x, y, w * 0.9f, ac[0], ac[1], ac[2], 0.20f);
  gfx_vidro_aro(r, ra(r, 26), 1.4f, 1, 1, 1, 0.16f);
  { TxtEstilo t = E(cel() ? 17 : 19, 1), s = E(13, 1); const char *so = i18n("Só leitura"); float sw = larg(s, so);
    T(t, i18n("Chat ao vivo"), x + pad, y + pad, w - 2 * pad - sw - 10.0f * U, C1); T(s, so, x + w - pad - sw, y + pad + (altE(t) - altE(s)) * 0.5f, sw + 2.0f, C3);
    y += pad + altE(t) + 12.0f * U; }
  yb = r.y + r.h - pad;
  if (!ctN) { P(E(15, 0), i18n(ctEst < 0 ? "Este vídeo não tem chat." : "Lendo o chat…"), x + pad, y, w - 2 * pad, C2, 2); gfx_escala_sair(ant); return; }
  en = E(12.5f, 1); et = E(cel() ? 14.5f : 14.5f, 0);
  gfx_recorte(r.x, y, r.w, yb - y);
  for (int i = ctN - 1; i >= 0; i--) {                                  // the newest at the foot
    float av = 28.0f * U, tx = x + pad + av + 11.0f * U, lw = x + w - pad - tx, a = anim_clamp((float)(Sint32)(agora - ctV[i].em) / 220.0f, 0, 1), hb = altE(en) + altP(et, ctV[i].t, lw, 3) + 13.0f * U, f;
    char m[8] = "";
    Cor c = ctCor(ctV[i].a);
    if (a <= 0.0f) continue;
    if (simples()) a = 1.0f;
    yb -= hb * a;
    if (yb + hb < y) break;
    f = 0.45f + 0.55f * anim_clamp((yb - y) / (r.h * 0.45f), 0, 1);
    c = (Cor){ (int)((float)c.r * f), (int)((float)c.g * f), (int)((float)c.b * f) };
    { int k = 1; while (((unsigned char)ctV[i].a[k] & 0xC0) == 0x80 && k < 4) k++; snprintf(m, sizeof m, "%.*s", k, ctV[i].a); idioma_maiusc(m, sizeof m, m); }
    gfx_cor((GfxRect){ x + pad, yb, av, av }, 0.5f, (float)c.r / 255.0f, (float)c.g / 255.0f, (float)c.b / 255.0f, 1);
    PC(E(13, 1), m, x + pad + av * 0.5f, yb + (av - altE(E(13, 1))) * 0.5f, av, TINTA);
    T(en, ctV[i].a, tx, yb - 1.0f * U, lw, c);
    P(et, ctV[i].t, tx, yb + altE(en), lw, (Cor){ (int)(245 * f), (int)(246 * f), (int)(248 * f) }, 3);
  }
  gfx_sem_recorte();
  gfx_escala_sair(ant);
}
