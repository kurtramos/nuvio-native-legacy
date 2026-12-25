// DVR DO LEGACY+ (NOSSO, ANTES DA 2.1) — gravar canal ao vivo, agendar pelo
// guia, lista de gravacoes.
//
// DOIS GRAVADORES CONVIVEM: a 2.1 trouxe o dela em dvr.h/dvr.c (dvr_*, com
// espelho SMB, usado pelo guia v5). Este e o NOSSO, feito antes, e mora em
// arquivos proprios com funcoes dvrl_*. Os tipos e as constantes (DvrItem,
// DVR_GRAVANDO, DVR_M_*, DVR_E_*) nao colidem com os dela (DVR_AG_*, DVR_SMB_*).
// Os dois gravam em dados_dir()/dvr, com nomes e indices diferentes ("g12.ts" e
// dvr.txt aqui; "<canal>_<hora>.ts" e dvr-agenda.txt/dvr-gravacoes.txt la).
//   src/dvrlegacy.h, .c           motor: indice, fios de gravacao, agenda,
//                                 espaco, avisos (dvrl_*)
//   src/dvrnucleo.h, dvrnucleo.c  puro, sem SDL: playlist HLS, linha do
//                                 indice, formatos (dvrn_*)
//   src/dvrui.h, src/dvrui.c      a tela "Gravações" (dvrui_*)
// e em pontos marcados "DVR (nosso, pre-2.1)" em player.c (botao Gravar,
// Voltar 30 s), guia.c (opcoes do canal, tecla REC), app.c (passo, camada,
// tocar gravacao), ajustes.c (Espaco maximo, Margem, linha Gravacoes),
// jfid.h (id "dv:" privado) e NuvioActivity.kt (KEYCODE_MEDIA_RECORD -> F11).
// docs/KURT-FORK.md, secao "DVR (ours, pre-2.1)", lista o mesmo.
//
// COMO GRAVA: um fio por gravacao baixa a fonte do canal para
// dados_dir()/dvr/g<id>.ts. TS continuo (Xtream .ts, M3U) e copiado byte a
// byte; playlist HLS e lida ao vivo e os segmentos sao juntados em ordem
// (AES-128 decifrado; fMP4 vira .mp4 com o init uma vez). Os cabecalhos da
// fonte (User-Agent, Referer...) vao em todo pedido. URL e credencial nunca
// vao para o log nem para o disco: o indice guarda so o id do canal.
//
// ESPACO: nunca enche o disco. Para ao bater o "Espaço máximo do DVR"
// (Ajustes, 2/5/10/20 GB, padrao 5 GB) ou quando sobram menos de
// DVR_LIVRE_MIN bytes livres. O fio confere sozinho a cada poucos MB.
//
// AGENDA: so roda com o app aberto (inclusive em segundo plano com o
// processo vivo). Uma gravacao perdida porque o app estava fechado aparece
// como falha, com o motivo.
#ifndef NV_DVRLEGACY_H
#define NV_DVRLEGACY_H
#include <stddef.h>
#include <time.h>

enum {
  DVR_AGENDADA = 0,   // espera a hora de comecar
  DVR_GRAVANDO,       // fio ativo
  DVR_PRONTA,         // terminou inteira
  DVR_PARCIAL,        // parou antes (espaco, fonte caiu, app fechou) mas tem video
  DVR_FALHOU          // nada gravado
};
// Motivo de parada/falha (vai ao indice como numero; a tela traduz).
enum {
  DVR_M_NADA = 0, DVR_M_PESSOA, DVR_M_FIM, DVR_M_ESPACO, DVR_M_LIMITE,
  DVR_M_FONTE, DVR_M_PROTEGIDO, DVR_M_APP_FECHADO, DVR_M_SEM_URL, DVR_M_DISCO,
  DVR_M_FORMATO
};

#define DVR_MAX 96
#define DVR_SIMULTANEAS 2
#define DVR_LIVRE_MIN (512LL * 1024 * 1024)   // nunca deixar o aparelho com menos
#define DVR_MANUAL_MAX_S (4 * 3600)           // gravacao sem fim conhecido: teto

typedef struct {
  int id, estado, motivo;
  char canalId[128], canal[96], titulo[160];
  time_t ini, fim;            // janela pedida, ja com margens (fim 0 = manual)
  time_t comecou, terminou;   // o que aconteceu de verdade
  long long bytes;
  char arquivo[32];           // "g12.ts" dentro de dados_dir()/dvr
} DvrItem;

// 1 onde o DVR existe (Android). Nas outras plataformas tudo vira no-op.
int  dvrl_disponivel(void);
// Le o indice (uma vez). As funcoes abaixo chamam sozinhas.
void dvrl_iniciar(void);
// Por quadro, no fio principal (e em app_passo_fundo): agenda, fim, espaco,
// avisos e gravacao do indice. Barato: trabalha 1x por segundo.
void dvrl_passo(void);
// Fecha os fios (saida do app): o que estava gravando vira PARCIAL.
void dvrl_encerrar(void);

// GRAVAR AGORA a fonte que o player toca. `url`/`cabs` ficam so na memoria.
// `fim` 0 = ate a pessoa parar (teto DVR_MANUAL_MAX_S). Devolve o id (> 0)
// ou um DVR_E_* negativo.
enum { DVR_E_INDISPONIVEL = -1, DVR_E_CHEIO = -2, DVR_E_ESPACO = -3,
       DVR_E_SIMULTANEAS = -4, DVR_E_CANAL = -5, DVR_E_JA = -6, DVR_E_PASSADO = -7 };
int  dvrl_gravar_agora(const char *canalId, const char *canal, const char *titulo,
                      const char *url, const char *cabs, time_t fim);
// AGENDAR um programa do guia (ini/fim do EPG, sem margem: a margem dos
// Ajustes e aplicada aqui). Programa ja no ar comeca na hora. So canais cuja
// URL o app sabe montar sem o player (Xtream, lista M3U) — dvrl_canal_agendavel.
int  dvrl_agendar(const char *canalId, const char *canal, const char *titulo,
                 time_t ini, time_t fim);
int  dvrl_canal_agendavel(const char *canalId);
// Ja ha gravacao/agenda deste programa (mesmo canal e inicio)? id ou 0.
int  dvrl_achar(const char *canalId, time_t ini);
// Gravando este canal agora? id ou 0.
int  dvrl_gravando_canal(const char *canalId);
int  dvrl_parar(int id);       // gravando -> PRONTA/PARCIAL (motivo PESSOA)
int  dvrl_cancelar(int id);    // agendada -> some da lista
int  dvrl_apagar(int id);      // apaga arquivo e linha (parando antes se gravar)

// Copia da lista para a tela: gravando, depois agendadas (mais cedo primeiro),
// depois o resto (mais nova primeiro). Devolve quantas.
int  dvrl_lista(DvrItem *out, int max);
int  dvrl_item(int id, DvrItem *out);
int  dvrl_n_gravando(void);
// Caminho completo do arquivo (para tocar). 0 sem arquivo.
int  dvrl_caminho(int id, char *dst, size_t n);

// Espaco: usado pelas gravacoes, livre no disco, teto dos Ajustes (bytes).
long long dvrl_usado(void);
long long dvrl_livre(void);
long long dvrl_limite(void);

// TOCAR uma gravacao: a tela pede, o app.c consome no proximo quadro e abre
// o player com a URL file:// (com busca, como um filme).
void dvrl_pedir_tocar(int id);
int  dvrl_tocar_consumir(DvrItem *it, char *url, size_t n);

// Texto curto do motivo (portugues; quem desenha passa por i18n).
const char *dvrl_motivo_texto(int motivo);
// Texto de um erro DVR_E_* (portugues; quem desenha passa por i18n).
const char *dvrl_erro_texto(int erro);

#endif
