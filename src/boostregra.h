// LEGACY+ BOOST, the part without a screen: what may change, when a lighter
// setting stays, what is written to boost.txt and when the app may suggest it.
// Tested by tests/boost.c. The page and the measuring live in boost.c.
//
// ONE SETTING AT A TIME, on top of the ones already kept. A setting stays only
// with a real gain (>= 10% AND >= 3 fps, the same rule as the automatic effects
// ladder in gpunivel.h) over the value it replaces measured BEFORE AND AFTER it:
// Home gets faster by itself while it warms up, and on the Globe box that alone
// once looked like +4 fps (2026-12-26). At the end everything kept is measured
// together, then the originals once more; without a real gain, everything goes back.
#ifndef NV_BOOSTREGRA_H
#define NV_BOOSTREGRA_H
#include <stddef.h>

// Positional in boost.txt: append only.
enum { BI_EFEITOS = 0, BI_FOSCO, BI_RESOLUCAO, BI_IMAGENS, BI_ANIMACOES, BI_N };
#define BOOST_TODOS ((1u << BI_N) - 1u)
#define BOOST_CAND 2

enum { BR_ESPERA = 0, BR_TESTANDO, BR_GANHOU, BR_VOLTOU, BR_JA_LEVE, BR_DISPENSOU };
enum { BF_NAO = 0, BF_LISO, BF_NADA, BF_GANHOU };

typedef struct {
  // Filled in by the caller.
  int antes[BI_N];                    // value at the start of the run
  int cand[BI_N][BOOST_CAND];         // lighter values, in the order to try
  int nCand[BI_N];                    // 0 = already as light as it gets
  unsigned permitido;                 // bit per item: the person allows it
  double alvo;                        // fps of a smooth screen (60, or less on a 50 Hz TV)
  void (*por)(int item, int valor);   // applies a value right now, without saving
  // Result.
  int atual[BI_N], est[BI_N];
  double ganho[BI_N], ref, fps0, fps1;
  int item, c, fim;                   // item -1 = the start, BI_N = the final check
  int prova;                          // 1 = the value being replaced is measured again
  double topo;                        // what the lighter value had given just before
} BoostMotor;

int  boostr_ganhou(double antes, double depois);
int  boostr_liso(double fps, double alvo);
void boostr_comecar(BoostMotor *m);
// One finished measurement of what is applied now. Decides, applies the next
// value and returns `fim` (BF_NAO = measure again).
int  boostr_medida(BoostMotor *m, double fps);
void boostr_desfazer(BoostMotor *m);  // everything back to `antes`
int  boostr_faltam(const BoostMotor *m);   // measurements still to come, at most
int  boostr_passo(const BoostMotor *m);    // 1..BI_N for "Step x of 5"

// The fps of a window of frame times (ms): the slowest 8% are left out, so one
// stall while a poster loads does not decide for or against a setting.
double boostr_fps(float *ms, int n);

// Warming up: laps of Home until one is no faster than the one before it.
#define BOOST_VOLTAS 6
int boostr_firme(double anterior, double fps, int voltas);

typedef struct {
  int ligado, testando;               // testando: the app closed in the middle of a run
  int mudou[BI_N], antes[BI_N], depois[BI_N], ganho[BI_N];
  int ini[BI_N];                      // values to put back when `testando`
  int fps0, fps1;
  unsigned permitido;
  int sugerir, semFosco;              // semFosco: frosted glass off on the TV layout (it has no row)
  long long oferta, rodou;            // seconds since 1970; 0 = never
  int passeio;                        // fps of Home scrolling, from the last run; 0 = never
} BoostEstado;

void boostr_estado_padrao(BoostEstado *e);
void boostr_ler(BoostEstado *e, const char *texto);      // NULL = never used
void boostr_escrever(const BoostEstado *e, char *d, size_t n);

#define BOOST_SEMANA (7LL * 86400)
#define BOOST_LENTO 38.0              // below this on Home, three windows in a row
// `lentas` = slow windows in a row. At most once a week, and not in the month
// after a run: whatever that run found is what this device can do.
int  boostr_sugerir(const BoostEstado *e, long long agora, int lentas);
#endif
