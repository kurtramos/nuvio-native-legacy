// tests/lmcol.sh: what the person keeps in LegacyMusic's third look.
#include "lmcol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int falhas, perfil = 1;
static char *arq[6];   // by profile; + 3: what was opened, which never leaves the device
#define CHECA(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); falhas++; } } while (0)
int perfis_ativo(void) { return perfil; }
static int de(const char *n) { return n[strlen(n) - 5] - '0' + (strstr(n, "recentes") ? 3 : 0); }
int dados_gravar(const char *n, const char *c) { free(arq[de(n)]); arq[de(n)] = strdup(c); return 1; }
char *dados_ler(const char *n) { return arq[de(n)] ? strdup(arq[de(n)]) : NULL; }
int dados_apagar(const char *n) { free(arq[de(n)]); arq[de(n)] = NULL; return 1; }
static LmpCartao c(const char *id, const char *t) { LmpCartao x; memset(&x, 0, sizeof x); snprintf(x.id, sizeof x.id, "%s", id); snprintf(x.tit, sizeof x.tit, "%s", t); snprintf(x.capa, sizeof x.capa, "https://p/%s?t=secret", id); x.tipo = 'd'; x.ano = 2024; return x; }
static LmpFaixa f(const char *id) { LmpFaixa x; memset(&x, 0, sizeof x); snprintf(x.it.id, sizeof x.it.id, "%s", id); snprintf(x.it.titulo, sizeof x.it.titulo, "A\tb %s", id); snprintf(x.it.capa, sizeof x.it.capa, "https://p/k?t=secret"); snprintf(x.artId, sizeof x.artId, "UC1"); x.it.duracao = 61; return x; }
int main(void) {
  int n, i;
  LmpCartao x = c("MPREb_1", "One\ntwo"), y = c("L:d:9:Mine", "Mine");
  LmpFaixa v[4] = { f("aaa"), f("adn:key"), f("sub:123"), f("aaa") };
  lmcol_abriu(&x); lmcol_abriu(&y); lmcol_abriu(&x);
  CHECA(lmcol_recentes(&n) && n == 2 && !strcmp(lmcol_recentes(&n)[0].id, "MPREb_1") && !strcmp(lmcol_recentes(&n)[0].tit, "One two"));
  CHECA(lmcol_salvar_alternar(&x) == 1 && lmcol_salvo("MPREb_1") && lmcol_salvar_alternar(&x) == 0 && !lmcol_salvo("MPREb_1"));
  lmcol_salvar_alternar(&x);
  i = lmcol_criar("Road\ttrip");
  CHECA(i == 0 && lmcol_por(i, v, 4) == 2 && lmcol_por(i, v, 4) == 0 && lmcol_lista(0)->n == 2);
  lmcol_mover(0, 0, 1);
  lmcol_passo();
  CHECA(arq[4] && strstr(arq[4], "r\tMPREb_1") && !strstr(arq[4], "l\t") && arq[1] && !strstr(arq[1], "r\t") && !strstr(arq[1], "adn:") && !strstr(arq[1], "https://p/L:"));
  { const char *q = arq[1] ? strstr(arq[1], "f\tsub:123") : NULL, *z = q ? strchr(q, '\n') : NULL; CHECA(q && z && !memchr(q, '?', (size_t)(z - q))); }
  { char *a = strdup(arq[1]); lmcol_abriu(&y); lmcol_passo(); CHECA(!strcmp(a, arq[1])); free(a); }   // opening does not touch what is synced
  perfil = 2; CHECA(lmcol_listas() == 0 && !lmcol_salvo("MPREb_1"));
  perfil = 1; CHECA(lmcol_listas() == 1 && !strcmp(lmcol_lista(0)->nome, "Road trip") && lmcol_lista(0)->n == 2 && !strcmp(lmcol_lista(0)->fx[1].it.id, "aaa"));
  CHECA(!strcmp(lmcol_lista(0)->fx[1].it.titulo, "A b aaa") && lmcol_lista(0)->fx[1].it.duracao == 61 && strstr(lmcol_lista(0)->fx[1].it.canalUrl, "/UC1"));
  { char ch[24]; LmpCartao z; snprintf(ch, sizeof ch, "C:%s", lmcol_lista(0)->chave); z = c(ch, "Road trip"); lmcol_abriu(&z); CHECA(lmcol_recentes(&n) && n == 3); lmcol_apagar(0); CHECA(lmcol_recentes(&n) && n == 2 && !lmcol_listas()); }
  for (i = 0; i < 30; i++) { char q[16]; snprintf(q, sizeof q, "x%d", i); x = c(q, q); lmcol_abriu(&x); lmcol_criar(q); }
  CHECA(lmcol_recentes(&n) && n == LMCOL_RECENTES && !strcmp(lmcol_recentes(&n)[0].id, "x29") && lmcol_listas() == LMCOL_LISTAS && lmcol_criar("no room") < 0);
  { char *t = lmcol_texto(), *u; lmcol_ler(t); u = lmcol_texto(); CHECA(t && u && !strcmp(t, u)); free(t); free(u); }
  lmcol_ler("r\t\nf\tzz\nl\t\nq\ns\tid\n\n"); CHECA(!lmcol_listas());
  printf(falhas ? "%d failure(s)\n" : "lmcol: ok\n", falhas);
  return falhas != 0;
}
