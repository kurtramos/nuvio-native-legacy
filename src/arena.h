// LEGACY ARENA (Nuvio Legacy+ step 5): motor de dados da ESPN
// (site.web.api.espn.com), cache leve em disco, preferencias por perfil
// (times seguidos, ligas favoritas, lembretes de jogos) e casamento com a IPTV
// do usuario (guia.h). A parte pura mora em arena_texto.h.
#ifndef NV_ARENA_H
#define NV_ARENA_H
#include <stddef.h>
#include "arena_texto.h"

typedef struct {
  int  valido;
  int  porEpg;
  char id[128], nome[140], base[600];
} ArCanal;

// Ciclo de vida (app.c / jogosui.c).
void arena_abrir(void);          // entra na tela: carrega prefs + pede placares
void arena_fechar(void);         // sai da tela: para o polling ao vivo
void arena_passo(void);          // todo quadro (app.c): checa lembretes + troca de perfil
void arena_encerrar(void);       // saida do app
void arena_recarregar(void);     // LegaSync aplicou a copia da conta: rele as prefs do disco

// Placares / agenda (diaOffset: 0 = hoje/ao vivo, 1 = amanha, 2 = +2d). Uma
// lista so: Ao vivo / Minha Arena voltam a pedir o dia 0 ao sair da Agenda.
void arena_pedir_dia(int diaOffset);
int  arena_dia(void);
void arena_pedir_liga(int ligaIdx);
int  arena_jogos(ArJogo *out, int max);
int  arena_carregando(void);
int  arena_contar_ao_vivo(void);

// Classificacao da liga `ligaIdx`.
void arena_pedir_classif(int ligaIdx);
int  arena_classif(int ligaIdx, ArClassif *out, int max, int *carregando);

// Times de uma liga (para a tela/folha "Seguir times").
void arena_pedir_times(int ligaIdx);
int  arena_times(int ligaIdx, ArTime *out, int max, int *carregando);

// Central do jogo (summary: estatisticas e lances-chave).
void arena_pedir_resumo(int ligaIdx, const char *eventoId);
void arena_renovar_resumo(int ligaIdx, const char *eventoId);   // the same game again, keeping what is on the screen
int  arena_resumo(const char *eventoId, ArResumo *out, int *carregando);

// CENTRAL DA PARTIDA: o /summary inteiro (ArPartida). Chamar a cada copia da
// tela enquanto a central esta aberta: pede de novo a cada 15 s ao vivo (2 min
// fora dele); fechada a central, ninguem pede e nada e baixado.
// `arena_partida_versao` muda a cada leitura nova (0 = nada ainda);
// `arena_partida_copiar` so copia quando o id bate (1 = copiou).
void     arena_pedir_partida(int ligaIdx, const char *eventoId);
unsigned arena_partida_versao(const char *eventoId, int *carregando);
int      arena_partida_copiar(const char *eventoId, ArPartida *out);

// DESTAQUES AGORA (Minha Arena): clipes do /news das ligas pedidas (a cada
// 5 min no maximo por liga), os mais novos primeiro. O link do clipe e
// resolvido so quando escolhido: arena_clipe_url devolve 2 pronto, 1 buscando,
// -1 falhou, 0 outro clipe.
void     arena_pedir_destaques(const int *ligas, int n);
unsigned arena_destaques_versao(void);
int      arena_destaques(ArClipe *out, int max);
void     arena_pedir_clipe(const char *id);
int      arena_clipe_url(const char *id, char *url, size_t n);

// Agenda do time (jogos passados e futuros na ESPN: /teams/<id>/schedule).
// Guardada pela chave "<ligaIdx>:<id>" (ids repetem entre ligas); a temporada
// vira uma janela de AR_TJ_PASSADOS encerrados + AR_TJ_FUTUROS proximos.
// `teamId` precisa ser o id numerico da ESPN (nome nunca vai na URL).
#define AR_TJ_PASSADOS    15
#define AR_TJ_FUTUROS     25
#define AR_MAX_TIME_JOGOS (AR_TJ_PASSADOS + AR_TJ_FUTUROS)
void arena_pedir_time_jogos(int ligaIdx, const char *teamId);
// PROXIMOS DOS SEUS TIMES: o proximo jogo (ou o ao vivo) de cada time seguido
// com id da ESPN, de ate 8 times, pela agenda de cada um. Pedir e barato
// (refaz de 30 em 30 min ou quando os seguidos mudam). Ordem: ao vivo, depois
// o mais cedo.
void arena_pedir_prox_seguidos(void);
int  arena_prox_seguidos(ArJogo *out, int max);
int  arena_time_jogos(int ligaIdx, const char *teamId, ArJogo *out, int max, int *carregando);

// Casamento com a IPTV da pessoa (fio da tela, usa guia_lista_canais + EPG).
int  arena_casar_canal(const ArJogo *j, ArCanal *out);

// Liga um jogo da ESPN ao jogo correspondente nos addons (jogos.h), ou -1.
int  arena_vincular_addon(const ArJogo *j, const JgJogo *addons, int nAddons);

// --- preferencias por perfil (LegaSync leva arena-times/ligas/lembretes) ---
int  arena_seguidos(ArSeguido *out, int max);
int  arena_segue_time(const char *chaveOuNome);
int  arena_seguir_alternar(const char *chave, const char *nome, const char *sigla, int ligaIdx);
int  arena_jogo_de_seguido(const ArJogo *j);

int  arena_liga_favorita(int ligaIdx);
int  arena_liga_favorita_alternar(int ligaIdx);
int  arena_n_ligas_favoritas(void);

int  arena_lembretes(ArLembrete *out, int max);
int  arena_lembrete_ativo(const char *chave, int *autoSintonia);
int  arena_lembrete_alternar(const ArJogo *j);   // 1 ligou, 0 desligou, -1 lista cheia
int  arena_lembrete_remover(const char *chave);

// Quando um lembrete com auto-sintonia dispara, app.c consome uma vez para
// sintonizar o canal IPTV casado (ou abrir o jogo).
int  arena_pediu_auto_canal(ArCanal *out);

// --- Step 7 (Legacy Arena 2) -------------------------------------------------
// Jogos de uma liga especifica (pagina da liga: Ontem=-1, Hoje=0, Amanha=1).
void arena_pedir_liga_dia(int ligaIdx, int diaOffset);
int  arena_liga_jogos(int ligaIdx, int diaOffset, ArJogo *out, int max, int *carregando);

// Detalhe multi-competicao (Race weekend F1/IndyCar/NASCAR, Fight card UFC/PFL).
void arena_pedir_multi(int ligaIdx, const char *eventoId);
int  arena_multi(const char *eventoId, ArMultiEvento *out, int *carregando);

// Versao monotônica dos dados em memoria (sobe quando jogos/classif/times/multi mudam).
unsigned arena_versao(void);

// API-Sports (por aparelho, NUNCA sincronizado via LegaSync, NUNCA logado).
int  arena_apisports_tem_chave(void);
void arena_apisports_chave_mascarada(char *dst, size_t n);
void arena_apisports_chave_editar(char *dst, size_t n);
void arena_apisports_definir_chave(const char *chave);
int  arena_apisports_cota(int *restantes, int *limite);

// PH Sports: fontes editaveis (canais YouTube + URL Facebook) e EPG da IPTV.
int  arena_ph_fontes_obter(ArPhFonte *out, int max);
void arena_ph_fontes_salvar(const ArPhFonte *v, int n);
int  arena_ph_fonte_liga(const char *ligaSlug, ArPhFonte *out);
void arena_atualizar_epg_ph(void);

// Android intents para apps pagos (ex.: Pilipinas Live) e URLs externas (Facebook).
// Sem extracao de stream: so abre o app instalado ou o navegador.
int  arena_app_instalado(const char *pacote);
int  arena_abrir_app(const char *pacote);
int  arena_abrir_url_externa(const char *url);
#endif
