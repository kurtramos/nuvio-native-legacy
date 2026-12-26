// See qualsel.h.
#include "qualsel.h"
#include <stdio.h>
#include <string.h>

static unsigned primeiro(unsigned m, unsigned grupo) {
  m &= grupo;
  return m & (~m + 1u);   // the enum goes from best to plainest
}
unsigned qs_enxuto(unsigned m) {
  unsigned r = primeiro(m, QS_RES) | primeiro(m, QS_CANAIS), cor = m & QS_COR, som = m & QS_SOM, p;
  if (cor & QS_BIT(QS_HDR10P)) cor &= ~(QS_BIT(QS_HDR10) | QS_BIT(QS_HDR));
  if (cor & ~QS_BIT(QS_HDR)) cor &= ~QS_BIT(QS_HDR);   // the plain word says less than its own kinds
  p = primeiro(cor, QS_COR);
  r |= p | primeiro(cor & ~p, QS_COR);
  if (som & QS_BIT(QS_ATMOS)) r |= som & (QS_BIT(QS_ATMOS) | QS_BIT(QS_TRUEHD));
  else r |= primeiro(som, QS_SOM);
  return r;
}
unsigned qs_barrados(unsigned m, const QsTv *t) {
  unsigned b = 0;
  if (t->altura < 4320) b |= QS_BIT(QS_8K);   // 8K only when the screen is known to do it
  if (t->dv == 0) b |= QS_BIT(QS_DV);
  if (t->hdr == 0) b |= QS_COR & ~QS_BIT(QS_DV);
  if (t->truehd == 0) b |= QS_BIT(QS_TRUEHD);
  if (t->dtshd == 0) b |= QS_BIT(QS_DTSHD) | QS_BIT(QS_DTSX);
  if (t->dts == 0) b |= QS_BIT(QS_DTS);
  if (t->eac3 == 0) b |= QS_BIT(QS_DDP);
  if (t->ac3 == 0) b |= QS_BIT(QS_DD);
  if (t->eac3 == 0 && t->truehd == 0) b |= QS_BIT(QS_ATMOS);   // the two codecs that carry it
  return m & b;
}
void qs_separar(unsigned fonte, unsigned foraTv, unsigned todas, const QsTv *tv, unsigned *acesos, unsigned *apagados) {
  unsigned ruim = qs_barrados(fonte, tv), bom = fonte & ~ruim, res, a, k;
  if (ruim & QS_BIT(QS_8K)) bom |= QS_BIT(QS_4K);   // an 8K file on a smaller screen plays at 4K at best
  bom = qs_enxuto(bom);
  res = bom & QS_RES;
  a = ruim | qs_barrados(todas | foraTv, tv);
  // A sharper picture that exists, in a format this TV cannot decode.
  k = primeiro(foraTv, QS_RES);
  if (k && (!res || k < res)) a |= k;
  a &= ~(bom | QS_CANAIS);
  k = primeiro(a, QS_RES);
  if (res && k >= res) k = 0;
  *acesos = bom;
  *apagados = k | primeiro(a, QS_COR) | primeiro(a, QS_SOM);
}
int qs_lista(unsigned m, int *s, int max) {
  int n = 0;
  for (int i = 0; i < QS_N && n < max; i++) if (m & QS_BIT(i)) s[n++] = i;
  return n;
}
int qe_estado(const QeFatos *f) {
  int pronta = f->atendido && f->candidata;
  if (pronta && (!f->buscando || !f->faltam || f->ms >= QE_ESPERA_MS))
    return f->lembrada ? QE_ULTIMA : f->temDado ? QE_ACHOU : QE_SEM_INFO;
  if (f->buscando) return QE_BUSCANDO;
  if (f->atendido) return f->total > 0 ? QE_ESCOLHA : QE_VAZIO;
  return f->ms < QE_DESISTE_MS ? QE_BUSCANDO : QE_NADA;
}

static int achar(const QmLista *l, const char *id) {
  for (int i = 0; i < l->n; i++) if (!strcmp(l->v[i].id, id)) return i;
  return -1;
}
const QmItem *qm_achar(const QmLista *l, const char *id) {
  int i = id && id[0] ? achar(l, id) : -1;
  return i >= 0 ? &l->v[i] : NULL;
}
void qm_ler(QmLista *l, const char *s, int hoje) {
  l->n = 0;
  while (s && *s && l->n < QM_MAX) {
    QmItem q;
    memset(&q, 0, sizeof q);
    if (sscanf(s, "%23s %x %x %d", q.id, &q.acesos, &q.apagados, &q.dia) == 4 &&
        hoje - q.dia <= QM_DIAS && !((q.acesos | q.apagados) >> QS_N) && achar(l, q.id) < 0) l->v[l->n++] = q;
    s += strcspn(s, "\n");
    if (*s) s++;
  }
}
int qm_escrever(const QmLista *l, char *d, int cap) {
  int k = 0;
  if (cap < 1) return 0;
  d[0] = 0;
  for (int i = 0; i < l->n; i++) {
    int q = snprintf(d + k, (size_t)(cap - k), "%s %x %x %d\n", l->v[i].id, l->v[i].acesos, l->v[i].apagados, l->v[i].dia);
    if (q < 0 || q >= cap - k) { d[k] = 0; break; }   // never half a line
    k += q;
  }
  return k;
}
int qm_guardar(QmLista *l, const char *id, unsigned ac, unsigned ap, int hoje) {
  QmItem q;
  int i;
  if (!id || !id[0] || strlen(id) >= sizeof q.id || strpbrk(id, " \t\r\n")) return 0;
  i = achar(l, id);
  if (i >= 0 && l->v[i].acesos == ac && l->v[i].apagados == ap && hoje - l->v[i].dia < 7) return 0;
  if (i < 0 && !(ac | ap)) return 0;   // nothing to remember
  memset(&q, 0, sizeof q);
  memcpy(q.id, id, strlen(id) + 1);
  q.acesos = ac; q.apagados = ap; q.dia = hoje;
  if (i < 0) { if (l->n == QM_MAX) i = QM_MAX - 1; else i = l->n++; }
  memmove(&l->v[1], &l->v[0], sizeof l->v[0] * (size_t)i);
  if (ac | ap) l->v[0] = q;
  else { memmove(&l->v[0], &l->v[1], sizeof l->v[0] * (size_t)(l->n - 1)); l->n--; }
  return 1;
}
