// O SOM DO LEGACY+ (step 3): o equalizador do perfil, o reforco de volume do
// LegacyTube e o que a LegacyMusic pede (normalizar, pular silencio), levados
// ao player do Android (NvPlayer.som -> GanhoAudioProcessor). A matematica e
// o arquivo estao em someq.h; aqui fica o estado vivo.
//
// CONTEXTO: quando o backend abre uma URL (video_android.c chama
// som_abrindo), som.c decide de quem ela e: a LegacyMusic avisou a URL dela
// (som_musica_url) -> SOM_CTX_MUSICA; URL do YouTube (o .mpd local do
// LegacyTube ou googlevideo.com) -> SOM_CTX_TUBE; o resto -> SOM_CTX_FILMES.
// O vetor efetivo daquele contexto vai junto com a abertura, e de novo a cada
// mudanca (som_passo, todo quadro, compara e so manda o que mudou).
//
// ARQUIVO: legacymusic-eq-p<N>.txt, por perfil, nesta TV (fora do LegaSync).
// Nos outros alvos (sem player Android) tudo aqui e inofensivo: a tela do
// equalizador funciona e salva, nada toca diferente.
#ifndef NV_SOM_H
#define NV_SOM_H
#include "someq.h"

// O equalizador do perfil ativo (lido na primeira vez e quando o perfil troca).
SomEq *som_eq(void);
// A tela mexeu no equalizador: grava (com folga de 1 s) e manda na hora.
void som_eq_mudou(void);
// A LegacyMusic vai abrir esta URL (antes de video_tocar).
void som_musica_url(const char *url);
// Qual musica e (o id dela, que nao muda de um dia para o outro como a URL).
void som_musica_id(const char *id);
// O backend esta abrindo `url` (video_android.c). Decide o contexto e manda.
void som_abrindo(const char *url);
int  som_contexto(void);   // SOM_CTX_* da reproducao aberta
// Todo quadro (barato): manda de novo se algo mudou; grava o pendente.
void som_passo(void);

#endif
