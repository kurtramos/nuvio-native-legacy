// The rules of the quality badges (src/qualsel.c).
#include "../src/qualsel.h"
#include <stdio.h>
#include <string.h>
static int erros;
#define OK(c) do { if (!(c)) { printf("FALHOU %d: %s\n", __LINE__, #c); erros++; } } while (0)
#define B(x) QS_BIT(QS_##x)
static const QsTv SABE = { 1, 1, 1, 1, 1, 1, 1, 2160 }, NADA = { -1, -1, -1, -1, -1, -1, -1, 0 };
int main(void) {
  unsigned a, f;
  int v[QS_N];
  OK(qs_enxuto(B(4K) | B(1080) | B(DV) | B(HDR10) | B(HDR) | B(ATMOS) | B(TRUEHD) | B(DDP) | B(71) | B(51)) ==
     (B(4K) | B(DV) | B(HDR10) | B(ATMOS) | B(TRUEHD) | B(71)));
  OK(qs_enxuto(B(HDR10P) | B(HDR10) | B(HDR)) == B(HDR10P));
  OK(qs_enxuto(B(HDR)) == B(HDR));
  OK(qs_enxuto(B(DTSX) | B(DTSHD) | B(DTS) | B(DD)) == B(DTSX));
  OK(qs_enxuto(B(ATMOS) | B(DDP)) == B(ATMOS));
  OK(qs_enxuto(0) == 0);
  // A TV that does it all: nothing faded.
  qs_separar(B(4K) | B(DV) | B(ATMOS) | B(71), 0, B(4K) | B(DV) | B(HDR10P), &SABE, &a, &f);
  OK(a == (B(4K) | B(DV) | B(ATMOS) | B(71)) && f == 0);
  // Nothing known about the TV: nothing faded either.
  qs_separar(B(4K) | B(DV) | B(TRUEHD), 0, B(4K) | B(DTSHD), &NADA, &a, &f);
  OK(a == (B(4K) | B(DV) | B(TRUEHD)) && f == 0);
  { // The simple box: 1080p plays; 4K, Dolby Vision and Atmos exist but not here.
    QsTv caixa = { 0, 0, 0, 0, 0, 1, 1, 1080 };
    qs_separar(B(1080) | B(DDP) | B(51), B(4K) | B(DV) | B(TRUEHD), B(4K) | B(DV) | B(ATMOS) | B(TRUEHD) | B(1080) | B(DDP) | B(51), &caixa, &a, &f);
    OK(a == (B(1080) | B(DDP) | B(51)));
    OK(f == (B(4K) | B(DV) | B(TRUEHD)));   // Atmos still travels in Dolby Digital+
    caixa.eac3 = 0;
    qs_separar(B(1080), B(4K) | B(ATMOS), B(4K) | B(ATMOS), &caixa, &a, &f);
    OK(a == B(1080) && f == (B(4K) | B(ATMOS)));
  }
  { // The chosen source has Dolby Vision and the TV has not: lit HDR10, faded Vision.
    QsTv semDv = SABE; semDv.dv = 0;
    qs_separar(B(4K) | B(DV) | B(HDR10), 0, B(4K) | B(DV) | B(HDR10), &semDv, &a, &f);
    OK(a == (B(4K) | B(HDR10)) && f == B(DV));
  }
  // 8K: lit only on an 8K screen; elsewhere it plays at 4K and the 8K fades.
  qs_separar(B(8K) | B(HDR10P), 0, B(8K), &SABE, &a, &f);
  OK(a == (B(4K) | B(HDR10P)) && f == B(8K));
  { QsTv oito = SABE; oito.altura = 4320;
    qs_separar(B(8K), 0, B(8K), &oito, &a, &f); OK(a == B(8K) && f == 0); }
  // A lower resolution the TV cannot decode is no news.
  qs_separar(B(4K), B(1080), B(4K) | B(1080), &SABE, &a, &f);
  OK(a == B(4K) && f == 0);
  // No picture information at all: nothing lit, and nothing invented.
  qs_separar(0, 0, 0, &SABE, &a, &f); OK(!a && !f);
  OK(qs_lista(B(71) | B(4K) | B(DV), v, QS_N) == 3 && v[0] == QS_4K && v[1] == QS_DV && v[2] == QS_71);
  OK(qs_lista(B(71) | B(4K) | B(DV), v, 2) == 2);

  { QeFatos q = { 0, 0, 0, 0, 0, 0, 0, 100 };
    OK(qe_estado(&q) == QE_BUSCANDO);                         // just opened
    q.ms = 30000; OK(qe_estado(&q) == QE_NADA);
    q.buscando = 1; OK(qe_estado(&q) == QE_BUSCANDO);
    q = (QeFatos){ 1, 1, 3, 1, 0, 9, 1, 1000 };
    OK(qe_estado(&q) == QE_BUSCANDO);                         // others may still win
    q.ms = QE_ESPERA_MS; OK(qe_estado(&q) == QE_ACHOU);
    q.ms = 1000; q.faltam = 0; OK(qe_estado(&q) == QE_ACHOU);
    q.temDado = 0; OK(qe_estado(&q) == QE_SEM_INFO);
    q.lembrada = 1; OK(qe_estado(&q) == QE_ULTIMA);
    q = (QeFatos){ 1, 0, 0, 0, 0, 5, 0, 9000 }; OK(qe_estado(&q) == QE_ESCOLHA);
    q.total = 0; OK(qe_estado(&q) == QE_VAZIO); }

  { static QmLista l, m;
    static char t[QM_MAX * 48];
    char id[24];
    OK(qm_guardar(&l, "tt1", B(4K), 0, 100) && l.n == 1);
    OK(!qm_guardar(&l, "tt1", B(4K), 0, 101));                // the same: no write
    OK(qm_guardar(&l, "tt1", B(4K), 0, 108));                 // renewed after a week
    OK(!qm_guardar(&l, "tt9", 0, 0, 108) && l.n == 1);
    OK(!qm_guardar(&l, "a b", 1, 0, 108) && !qm_guardar(&l, "", 1, 0, 108));
    OK(!qm_guardar(&l, "123456789012345678901234567890", 1, 0, 108));
    OK(qm_guardar(&l, "tt2", B(1080), B(4K), 108) && !strcmp(l.v[0].id, "tt2"));
    OK(qm_escrever(&l, t, (int)sizeof t) > 0);
    qm_ler(&m, t, 109); OK(m.n == 2 && qm_achar(&m, "tt2") && qm_achar(&m, "tt2")->apagados == B(4K));
    qm_ler(&m, t, 108 + QM_DIAS + 1); OK(m.n == 0);           // too old to trust
    qm_ler(&m, "x\ntt3 ffffffff 0 100\ntt4 1 0 100\r\ntt4 2 0 100", 100); OK(m.n == 1 && m.v[0].acesos == 1);
    OK(qm_guardar(&l, "tt2", 0, 0, 110) && !qm_achar(&l, "tt2") && l.n == 1);
    for (int i = 0; i < QM_MAX + 5; i++) { snprintf(id, sizeof id, "tt%d", 1000 + i); qm_guardar(&l, id, 1, 0, 110); }
    OK(l.n == QM_MAX && !qm_achar(&l, "tt1") && qm_achar(&l, "tt1404"));
    OK(qm_escrever(&l, t, 20) < 20 && (!t[0] || t[strlen(t) - 1] == '\n')); }
  printf(erros ? "qualsel: %d erros\n" : "qualsel ok\n", erros);
  return erros != 0;
}
