// O TOCADOR DA LEGACYMUSIC: fila, aleatorio, repetir e radio, com o audio
// M4A tocando direto no backend de video (video_tocar), SEM a tela do player.
// E isso que deixa a musica seguir enquanto a pessoa navega pela LegacyMusic
// (a mini barra embaixo e a tela Tocando agora, lmusicaui.c).
//
// A extracao e a mesma do LegacyTube (LegacyTube.kt, NewPipeExtractor): o
// "resolverMusica" devolve a URL do audio e o "radioMusica" a mistura do
// YouTube Music a partir de uma musica. So no Android; nos outros alvos nada
// toca e a tela explica (legacytube_disponivel).
//
// PRIVACIDADE: nada daqui passa pelo player nem pelo catalogo, entao o id do
// YouTube nunca chega ao progresso da conta Nuvio, ao Trakt nem ao Discord. O
// historico e as Salvas sao os da biblioteca do LegacyTube (ltbib.h), por
// perfil, modo LT_MUSICA.
//
// FIM DA FILA (Reproducao automatica ligada, com ou sem "Repetir tudo"): a
// musica nao para. Quando a ultima comeca,
// o radio dela e pedido em fundo e as musicas parecidas entram no fim da fila
// (sem repetir as que ja tocaram nesta sessao, enquanto houver outras), com o
// aviso "Continuando com musicas parecidas". Sem radio, para como antes.
//
// PAIS: as listas daqui vao com o pais da LegacyMusic (Ajustes,
// legacytube_acao_pais).
//
// Fio da tela: tudo, menos a rede (resolver, radio e listas tem fio proprio).
#ifndef NV_LMUSICA_H
#define NV_LMUSICA_H
#include "legacytube.h"

#define LM_FILA_MAX 50

enum { LM_REP_NAO = 0, LM_REP_TUDO = 1, LM_REP_UMA = 2 };
enum { LM_PARADO = 0, LM_RESOLVENDO = 1, LM_TOCANDO = 2, LM_PAUSADO = 3 };

// --- listas proprias (fio proprio, estado LT_PARADO/CARREGANDO/PRONTO/ERRO) ---
// LM_L_PICKS: o radio da ultima musica tocada (Selecao rapida).
// LM_L_HUMOR: a busca do humor escolhido.
// LM_L_PARAVOCE: a fileira "Para voce" (lmparavoce.h, acao "paraVoce").
enum { LM_L_PICKS = 0, LM_L_HUMOR = 1, LM_L_PARAVOCE = 2, LM_LISTAS = 3 };
// `acao` do LegacyTube.kt ("radioMusica", "buscarMusica"); `arg` vai junto.
// O mesmo pedido de novo, ainda valido, nao sai outra vez.
void lmus_lista_pedir(int lista, const char *acao, const char *arg);
int  lmus_lista_estado(int lista);
int  lmus_lista_itens(int lista, LtItem *out, int max);
const char *lmus_lista_arg(int lista);   // o arg do ultimo pedido ("" nenhum)
void lmus_listas_esquecer(void);         // outra pessoa entrou nesta TV: as listas eram do gosto da anterior

// --- reproducao -------------------------------------------------------------
// A fila passa a ser `v` (ate LM_FILA_MAX) e toca o item `k`.
void lmus_tocar_lista(const LtItem *v, int n, int k);
// Poe `it` logo depois da atual (ou toca, com a fila vazia).
void lmus_tocar_a_seguir(const LtItem *it);
// RADIO: toca `semente` agora e, quando a mistura chegar, a fila vira ela.
void lmus_radio(const LtItem *semente);
int  lmus_radio_carregando(void);
void lmus_alternar_pausa(void);
void lmus_proxima(void);
void lmus_anterior(void);   // depois de 3 s volta ao comeco da mesma
void lmus_ir(int k);        // k-esima da lista "A seguir" (0 = a proxima)
void lmus_buscar(double seg);
void lmus_aleatorio_alternar(void);
void lmus_repetir_ciclar(void);
void lmus_parar(void);      // para o som e esquece a fila

int  lmus_estado(void);
int  lmus_tem(void);                     // ha musica atual (tocando, pausada, abrindo)
int  lmus_atual(LtItem *out);            // 0 sem atual
int  lmus_abrindo_id(const char *id);    // 1 se `id` e a atual ainda resolvendo
double lmus_pos(void);
double lmus_dur(void);
int  lmus_aleatorio(void);
int  lmus_repeticao(void);
// "A seguir", na ordem em que vai tocar (com aleatorio, a ordem sorteada).
int  lmus_a_seguir(LtItem *out, int max);

// Fio da tela, todo quadro. `naTela` = a LegacyMusic esta aberta: fora dela a
// musica para (a pagina do titulo e a home tocam trailer no mesmo backend).
void lmus_passo(int naTela);
// A fila acabou e as musicas parecidas ainda estao chegando (vao tocar).
int lmus_esperando_continuacao(void);

// --- Legacy+ step 3 -----------------------------------------------------------
// O que toca de verdade ("AAC 128 kbps", "Opus 160 kbps"); 0 sem musica.
int  lmus_audio_info(char *dst, size_t n);
// Minutos que faltam no timer para dormir (0 = desligado ou fim da musica).
int  lmus_timer_restante_min(void);
// A ponte com o LegacyTube.kt (NuvioActivity.legacyTube), de qualquer fio.
// Resposta em memoria nova (free) ou NULL (fora do Android, sem resposta).
char *lmus_kotlin(const char *acao, const char *arg);

// --- Legacy+ step 6 (Studio: local Hi-Res / Subsonic + reordenar fila) --------
typedef int (*LmusResolvedorExt)(const char *id, char *url, size_t nUrl,
                                 char *codec, size_t nCodec, int *bits, int *hz, int *kbps,
                                 char *origem, size_t nOrigem, double *iniSeg, double *fimSeg);
typedef void (*LmusHistExt)(const LtItem *it);
void lmus_definir_resolvedor_externo(LmusResolvedorExt fn);
void lmus_definir_hist_externo(LmusHistExt fn);
int  lmus_audio_detalhe(char *codec, size_t nc, int *bits, int *hz, int *kbps,
                        char *origem, size_t no);
int  lmus_fila_mover(int kAseguir, int dir);
// Poe no fim da fila (antes das parecidas que a continuacao trouxer). 0 = cheia.
int  lmus_fila_adicionar(const LtItem *it);
int  lmus_fila_tirar(int kAseguir);      // k-esima de "A seguir"
// PARAR DEPOIS DESTA MUSICA: a marcada (a atual ou outra da fila) toca ate o fim e nada
// comeca depois; Tocar segue com a proxima. A mesma de novo desmarca. Vale mais que
// repetir; uma fila nova, ou sair dela antes do fim, tambem desmarca.
void lmus_parar_depois(const char *id);
const char *lmus_para_depois(void);      // o id marcado, "" nenhum

// --- addons de musica (lmaddon.h) ---------------------------------------------
int  lmus_id_local(const char *id);      // "loc:" (aparelho/USB) ou "sub:" (Meu servidor)
// Como lmus_tocar_lista, com a musica `k` vinda de `fonte` ("yt" ou a chave de um
// addon) so desta vez: o grupo da busca em que a pessoa a escolheu.
void lmus_tocar_lista_de(const LtItem *v, int n, int k, const char *fonte);
int  lmus_so_desta_vez(void);            // a atual toca do grupo da busca, nao do "Tocar de" nem da ordem
// A linha enquanto a musica nao comeca: "Perguntando a X…" (addon) ou "Abrindo…".
const char *lmus_texto_abrindo(char *dst, size_t n);
const char *lmus_fonte(void);            // "yt", a chave do addon ou "" (local, parada)
// Salvar a musica de um addon: o que se guarda e a do YouTube Music (a capa e o
// id do addon podem levar o link da pessoa, e as salvas vao para a LegaSync).
// 1 = `out` pronto, 0 = procurando (chame de novo), -1 = nao esta la.
int  lmus_salvavel(const LtItem *it, LtItem *out);
// O coracao: salva ou tira, como a tela o mostra (lmus_salva). A de um addon ainda sem
// par espera por ele em fundo, numa fila, e entao so salva; `_passo` (todo quadro)
// acaba as que ja o tem. 1 = as salvas mudaram agora.
int  lmus_salvar_alternar(const LtItem *it);
int  lmus_salvar_passo(void);
int  lmus_salva(const char *id);        // esta nas salvas (tambem a de um addon)
void lmus_fonte_mudou(void);             // "Tocar de" mudou: a atual segue pela nova fonte

#endif
