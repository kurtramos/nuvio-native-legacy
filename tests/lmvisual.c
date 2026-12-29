// The looks of the LegacyMusic V3 player: what is kept, read back and mapped to V1 and V2.
#include "lmvisual.h"
#include <stdio.h>
#include <string.h>
#define CHECA(c) do { if (!(c)) { printf("lmvisual.c:%d: %s\n", __LINE__, #c); return 1; } } while (0)
static int perfil = 1, skin, vinil, trad, rom; static char arq[3][512];
int perfis_ativo(void) { return perfil; }
char *dados_ler(const char *n) { int p = n[strlen(n) - 5] - '0'; return arq[p][0] ? strdup(arq[p]) : NULL; }
int dados_gravar(const char *n, const char *t) { snprintf(arq[n[strlen(n) - 5] - '0'], 512, "%s", t); return 1; }
int ajustes_lm_skin(void) { return skin; }
void ajustes_lm_definir_skin(int v) { skin = v; }
int ajustes_lm_vinil(void) { return vinil; }
void ajustes_lm_definir_vinil(int v) { vinil = v; }
int ajustes_lm_traduzir(void) { return trad; }
void ajustes_lm_definir_traduzir(int v) { trad = v; }
int ajustes_lm_romanizar(void) { return rom; }
void ajustes_lm_definir_romanizar(int v) { rom = v; }
int main(void) {
  LmVisual v, w;
  char t[512];
  lmvisual_padrao(&v);
  CHECA(v.letra == 3 && v.numeros && v.etiqueta && v.extra == -1);
  v.letra = 1; v.numeros = 0; v.tv = LMV_GIRO_ESQ; v.extra = LMV_FOTO; v.cel = LMV_CEL_PE;
  CHECA(lmvisual_escrever(&v, t, sizeof t)); lmvisual_ler(t, &w); CHECA(!memcmp(&v, &w, sizeof v));
  CHECA(!lmvisual_escrever(&v, t, 20));
  lmvisual_ler("tv 9\nletra 2\nextra 1\nlixo\nnumeros x\nvolume 0", &w);   // out of range: the usual value
  CHECA(w.tv == 0 && w.letra == 3 && w.extra == -1 && w.numeros == 1 && w.volume == 0);
  lmvisual_ler(NULL, &w); CHECA(w.letra == 3);
  for (int e = 0; e < LMV_ESTILOS; e++) { lmvisual_estilo_por(e); CHECA(lmvisual_estilo() == e); CHECA(skin == lmvisual_base(e)); }
  lmvisual_estilo_por(LMV_FOTO); skin = 3; CHECA(lmvisual_estilo() == LMV_FITA);   // changed in V2: the extra does not hold it
  CHECA(lmvisual_disco() == 0); vinil = 5; CHECA(lmvisual_disco() == 6);
  lmvisual_disco_por(0); CHECA(lmvisual_disco() == 0 && vinil == 5);
  lmvisual_disco_por(1); CHECA(lmvisual_disco() == 1 && vinil == 0);
  for (int s = 0; s < 3; s++) { lmvisual_segunda_por(s); CHECA(lmvisual_segunda() == s); }
  CHECA(!(trad && rom));
  lmvisual_disco_por(0); perfil = 2; CHECA(lmvisual()->corDaCapa == -1); perfil = 1; CHECA(lmvisual()->corDaCapa == 1);
  lmvisual_padrao(&v); CHECA(v.vel == LMV_VEL_NORMAL);
  v.vel = LMV_VEL_LP; CHECA(lmvisual_escrever(&v, t, sizeof t)); lmvisual_ler(t, &w); CHECA(w.vel == LMV_VEL_LP);
  lmvisual_ler("vel 9", &w); CHECA(w.vel == LMV_VEL_NORMAL);
  CHECA(lmvisual_vel_de(LMV_VEL_NORMAL, 1.7f) == 1.7f);
  for (int i = 0; i < 3; i++) if (i != LMV_VEL_NORMAL) { float rpm = lmvisual_vel_de(LMV_VEL_LP, 1.7f) * 60.0f / 6.2831853f; CHECA(rpm > 33.2f && rpm < 33.5f); }
  // The moving cover: gentle as it comes, no internet video and no beat until asked for; nonsense is the usual value.
  lmvisual_padrao(&v); CHECA(v.capaViva == 1 && v.capaModo == 0 && v.capaFilme == 1 && v.capaPeca == 0 && v.capaBatida == 0 && v.capaAnimada == 1);
  v.capaViva = 2; v.capaModo = 3; v.capaFilme = 0; v.capaPeca = 1; v.capaBatida = 1; v.capaAnimada = 0;
  CHECA(lmvisual_escrever(&v, t, sizeof t)); lmvisual_ler(t, &w); CHECA(!memcmp(&v, &w, sizeof v));
  lmvisual_ler("capaviva 7\ncapamodo -1\ncapapeca x", &w); CHECA(w.capaViva == 1 && w.capaModo == 0 && w.capaPeca == 0);
  lmvisual_ler("letra 1", &w); CHECA(w.capaViva == 1 && w.letra == 1 && w.capaAnimada == 1);   // a file from before
  puts("lmvisual: ok");
  return 0;
}
