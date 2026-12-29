// See lmvisual.h.
#include "lmvisual.h"
#include "dados.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// From ajustes.h and perfis.h, without the SDL those bring (tests/lmvisual.sh).
int  perfis_ativo(void);
int  ajustes_lm_skin(void);
void ajustes_lm_definir_skin(int v);
int  ajustes_lm_vinil(void);
void ajustes_lm_definir_vinil(int v);
int  ajustes_lm_traduzir(void);
void ajustes_lm_definir_traduzir(int v);
int  ajustes_lm_romanizar(void);
void ajustes_lm_definir_romanizar(int v);

static LmVisual vis;
static int dono = -1000;
static int prova = -1;   // the side to go back to while a turned TV is only being tried

static const struct { const char *k; size_t em; int min, max; } CAMPO[] = {
  { "extra", offsetof(LmVisual, extra), -1, LMV_ESTILOS - 1 }, { "cordacapa", offsetof(LmVisual, corDaCapa), -1, 1 },
  { "letra", offsetof(LmVisual, letra), 0, 3 }, { "numeros", offsetof(LmVisual, numeros), 0, 1 },
  { "etiqueta", offsetof(LmVisual, etiqueta), 0, 1 }, { "marcas", offsetof(LmVisual, marcas), 0, 1 },
  { "volume", offsetof(LmVisual, volume), 0, 1 }, { "girar", offsetof(LmVisual, botaoGirar), 0, 1 },
  { "tv", offsetof(LmVisual, tv), 0, LMV_GIRO_ESQ }, { "cel", offsetof(LmVisual, cel), 0, LMV_CEL_DEITADO },
  { "vel", offsetof(LmVisual, vel), 0, LMV_VELS - 1 },
  { "capaviva", offsetof(LmVisual, capaViva), 0, 2 }, { "capamodo", offsetof(LmVisual, capaModo), 0, 3 },
  { "capafilme", offsetof(LmVisual, capaFilme), 0, 1 }, { "capapeca", offsetof(LmVisual, capaPeca), 0, 1 },
  { "capabatida", offsetof(LmVisual, capaBatida), 0, 1 }, { "capaanimada", offsetof(LmVisual, capaAnimada), 0, 1 },
};
#define N_CAMPO (sizeof CAMPO / sizeof *CAMPO)
static int *campo(LmVisual *v, size_t i) { return (int *)((char *)v + CAMPO[i].em); }

void lmvisual_padrao(LmVisual *v) {
  *v = (LmVisual){ .extra = -1, .corDaCapa = -1, .letra = 3, .numeros = 1, .etiqueta = 1, .marcas = 1, .volume = 1, .botaoGirar = 1, .vel = LMV_VEL_NORMAL, .capaViva = 1, .capaFilme = 1, .capaAnimada = 1 };
}
static int soV3(int e) { return e == LMV_FIGURA || e == LMV_FOTO || e == LMV_CAIXA || e == LMV_TELE; }   // styles V1 and V2 do not have
void lmvisual_ler(const char *t, LmVisual *v) {
  lmvisual_padrao(v);
  while (t && *t) {
    char k[24];
    int n;
    if (sscanf(t, "%23s %d", k, &n) == 2)
      for (size_t i = 0; i < N_CAMPO; i++) if (!strcmp(k, CAMPO[i].k) && n >= CAMPO[i].min && n <= CAMPO[i].max) *campo(v, i) = n;
    if (!(t = strchr(t, '\n'))) break;
    t++;
  }
  if (v->letra == 2) v->letra = 3;
  if (!soV3(v->extra)) v->extra = -1;
}
int lmvisual_escrever(const LmVisual *v, char *t, unsigned n) {
  LmVisual q = *v;
  int k = 0;
  for (size_t i = 0; i < N_CAMPO && k >= 0 && (unsigned)k < n; i++) k += snprintf(t + k, n - (unsigned)k, "%s %d\n", CAMPO[i].k, *campo(&q, i));
  return k > 0 && (unsigned)k < n;
}
int lmvisual_base(int e) {
  static const int B[LMV_ESTILOS] = { 0, 1, 1, 2, 2, 3, 0, 4, 0 };
  return e < 0 || e >= LMV_ESTILOS ? 0 : B[e];
}
int lmvisual_resolver(int extra, int skin) {
  static const int S[5] = { LMV_CAPA, LMV_VINIL, LMV_POSTER, LMV_FITA, LMV_MAQUINA };
  if (extra > 0 && lmvisual_base(extra) == skin) return extra;
  return S[skin < 0 || skin > 4 ? 0 : skin];
}

static void nome(int p, char *d, size_t n) { snprintf(d, n, "legacymusic-visual-p%d.txt", p); }
const LmVisual *lmvisual(void) {
  int p = perfis_ativo();
  if (p != dono) {
    char a[48], *t;
    nome(p, a, sizeof a);
    t = dados_ler(a);
    lmvisual_ler(t, &vis);
    free(t);
    dono = p; prova = -1;
  }
  return &vis;
}
static void gravar(void) {
  char a[48], t[512];
  LmVisual q = vis;
  if (prova >= 0) q.tv = prova;
  nome(dono, a, sizeof a);
  if (lmvisual_escrever(&q, t, sizeof t)) dados_gravar(a, t);
}
void lmvisual_por(const LmVisual *v) {
  LmVisual n = *v;
  if (!memcmp(lmvisual(), &n, sizeof n)) return;
  vis = n;
  gravar();
}
void lmvisual_provar(int tv, int volta) { (void)lmvisual(); prova = volta; vis.tv = tv; }
void lmvisual_provado(int fica) {
  (void)lmvisual();
  if (prova < 0) return;
  if (!fica) vis.tv = prova;
  prova = -1;
  gravar();
}
int lmvisual_estilo(void) { return lmvisual_resolver(lmvisual()->extra, ajustes_lm_skin()); }
void lmvisual_estilo_por(int e) {
  LmVisual v = *lmvisual();
  int b = lmvisual_base(e);
  v.extra = soV3(e) ? e : -1;
  lmvisual_por(&v);
  if (ajustes_lm_skin() != b) ajustes_lm_definir_skin(b);
}
float lmvisual_vel_de(int vel, float normal) {
  // 4.5, 33 1/3 and 45 turns a minute
  return vel == LMV_VEL_CALMA ? 0.4712389f : vel == LMV_VEL_LP ? 3.4906585f : vel == LMV_VEL_SINGLE ? 4.712389f : normal;
}
float lmvisual_vel(float normal) { return lmvisual_vel_de(lmvisual()->vel, normal); }
int lmvisual_disco(void) {
  int k = ajustes_lm_vinil(), c = lmvisual()->corDaCapa;
  if (c == 1 || (c < 0 && k == 0)) return 0;
  return k + 1;
}
void lmvisual_disco_por(int d) {
  LmVisual v = *lmvisual();
  v.corDaCapa = d <= 0;
  lmvisual_por(&v);
  if (d > 0 && ajustes_lm_vinil() != d - 1) ajustes_lm_definir_vinil(d - 1);
}
int lmvisual_segunda(void) { return ajustes_lm_traduzir() ? LMV_2A_SENTIDO : ajustes_lm_romanizar() ? LMV_2A_LEITURA : LMV_2A_NADA; }
void lmvisual_segunda_por(int s) {
  if (ajustes_lm_traduzir() != (s == LMV_2A_SENTIDO)) ajustes_lm_definir_traduzir(s == LMV_2A_SENTIDO);
  if (ajustes_lm_romanizar() != (s == LMV_2A_LEITURA)) ajustes_lm_definir_romanizar(s == LMV_2A_LEITURA);
}
