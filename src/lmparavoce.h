// "PARA VOCE" DA LEGACYMUSIC (Legacy+ step 3): uma fileira montada SO com os
// sinais da propria pessoa, neste perfil:
//   - musicas curtidas: as Salvas da LegacyMusic e, com a Conta do YouTube
//     ligada, as curtidas da conta (ytconta.h, YouTube Data API: categoria
//     Musica);
//   - radios que ela comecou (lmus_radio);
//   - artistas que ela segue (Segurar OK numa musica > Seguir artista).
// A mistura (LegacyTube.kt, acao "paraVoce"): parecidas com as curtidas e os
// radios recentes (a mistura do YouTube Music de cada um) e os envios novos
// dos artistas seguidos, intercalados, sem repetir. Nada de "InnerTube" nem
// historico de outra pessoa: sem sinais, a fileira so explica como nasce.
//
// ARQUIVO: legacymusic-sinais-p<N>.txt (radios e artistas; as curtidas ja
// moram na biblioteca e na conta). Por perfil, nesta TV.
#ifndef NV_LMPARAVOCE_H
#define NV_LMPARAVOCE_H
#include "legacytube.h"

#define LMPV_RADIOS 30
#define LMPV_ARTISTAS 50

void lmpv_radio_iniciado(const LtItem *semente);
// Seguir / deixar de seguir o artista (canal) da musica. 1 = agora segue.
int  lmpv_seguir_alternar(const LtItem *it);
int  lmpv_segue(const LtItem *it);
int  lmpv_pode_seguir(const LtItem *it);   // a musica traz o canal do artista
int  lmpv_n_artistas(void);
int  lmpv_artista(int i, LtItem *out);     // the i-th followed: canal, canalUrl, avatar
// Pede a fileira (em fundo, LM_L_PARAVOCE). Sem sinais nao pede e devolve 0.
int  lmpv_pedir(void);
void lmpv_recarregar(void);   // o arquivo mudou por fora: rele

// --- puro ---------------------------------------------------------------------
// Monta o argumento da acao "paraVoce" ("l <id>\n", "r <id>\n", "a <url>\n").
// `curtidas`: ids, mais recente primeiro; `radios`: idem; `artistas`: URLs.
// `giro` escolhe quais artistas entram (muda por dia). Devolve o tamanho.
size_t lmpv_argumento(const char *const *curtidas, int nc, const char *const *radios, int nr,
                      const char *const *artistas, int na, unsigned giro, char *dst, size_t n);

#endif
