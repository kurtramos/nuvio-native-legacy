// QUALITY BADGES, THE RULES (Legacy+): which badges a title page shows, which of
// them are faded, and what the "best source" line says. Pure: nothing here draws,
// reads a list or talks to the network (tests/qualsel.c). qualidade.c feeds it.
//
// Nothing is guessed. A badge comes from what the add-on says about the source
// Play would open; a TV fact counts only when it is PROVEN (0 = cannot, -1 = not
// known, and not known never fades a badge).
#ifndef NV_QUALSEL_H
#define NV_QUALSEL_H

enum { QS_8K, QS_4K, QS_1080, QS_720, QS_SD,
       QS_DV, QS_HDR10P, QS_HDR10, QS_HLG, QS_HDR,
       QS_ATMOS, QS_TRUEHD, QS_DTSX, QS_DTSHD, QS_DTS, QS_DDP, QS_DD,
       QS_71, QS_51, QS_N };
#define QS_BIT(x) (1u << (x))
#define QS_RES (QS_BIT(QS_8K) | QS_BIT(QS_4K) | QS_BIT(QS_1080) | QS_BIT(QS_720) | QS_BIT(QS_SD))
#define QS_COR (QS_BIT(QS_DV) | QS_BIT(QS_HDR10P) | QS_BIT(QS_HDR10) | QS_BIT(QS_HLG) | QS_BIT(QS_HDR))
#define QS_SOM (QS_BIT(QS_ATMOS) | QS_BIT(QS_TRUEHD) | QS_BIT(QS_DTSX) | QS_BIT(QS_DTSHD) | QS_BIT(QS_DTS) | QS_BIT(QS_DDP) | QS_BIT(QS_DD))
#define QS_CANAIS (QS_BIT(QS_71) | QS_BIT(QS_51))

typedef struct { int hdr, dv, truehd, dts, dtshd, eac3, ac3;   // 1 yes, 0 proven no, -1 not known
                 int altura; } QsTv;                           // screen lines, 0 not known

// The badges worth a row: one resolution, up to two picture kinds, up to two
// sounds, one channel count.
unsigned qs_enxuto(unsigned m);
// What this TV cannot show of `m`.
unsigned qs_barrados(unsigned m, const QsTv *tv);
// `fonte` is the source Play opens; `foraTv` the badges of the sources left out
// because this TV cannot decode them; `todas` those of every source.
void qs_separar(unsigned fonte, unsigned foraTv, unsigned todas, const QsTv *tv, unsigned *acesos, unsigned *apagados);
// The badges in the order they are drawn. Returns how many.
int qs_lista(unsigned m, int *saida, int max);

enum { QE_NADA, QE_BUSCANDO, QE_ACHOU, QE_ULTIMA, QE_SEM_INFO, QE_ESCOLHA, QE_VAZIO };
typedef struct { int atendido, buscando, faltam, candidata, lembrada, total, temDado; unsigned ms; } QeFatos;
// atendido: the list on hand is this title's; ms: since the page asked for it.
#define QE_ESPERA_MS 6000u     // with a source in hand, a slow add-on holds the line no longer than this
#define QE_DESISTE_MS 20000u
int qe_estado(const QeFatos *f);

// WHAT EACH TITLE SHOWED LAST, for the Home screen (sources are only searched on
// the title page). One line each: id, lit, faded, day. The oldest leaves first.
#define QM_MAX 400
#define QM_DIAS 45
typedef struct { char id[24]; unsigned acesos, apagados; int dia; } QmItem;
typedef struct { QmItem v[QM_MAX]; int n; } QmLista;
void qm_ler(QmLista *l, const char *texto, int hoje);
int  qm_escrever(const QmLista *l, char *dst, int cap);         // bytes, without the final zero
int  qm_guardar(QmLista *l, const char *id, unsigned acesos, unsigned apagados, int hoje);   // 1 = changed
const QmItem *qm_achar(const QmLista *l, const char *id);
#endif
