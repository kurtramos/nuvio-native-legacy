<<<<<<< 2a6f33c22
// DVR DO LEGACY+ (NOSSO, ANTES DA 2.1) — gravar canal ao vivo, agendar pelo
// guia, lista de gravacoes.
//
// NOTA PARA O MERGE COM O UPSTREAM: o iqui27/nuvio-native-legacy esta fazendo
// um DVR proprio para a 2.1. Este e o NOSSO, feito antes, e vai ser
// reconciliado quando o deles chegar. Tudo o que e do DVR mora em:
//   src/dvr.h, src/dvr.c          motor: indice, fios de gravacao, agenda,
//                                 espaco, avisos (dvr_*)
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
#ifndef NV_DVR_H
#define NV_DVR_H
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
int  dvr_disponivel(void);
// Le o indice (uma vez). As funcoes abaixo chamam sozinhas.
void dvr_iniciar(void);
// Por quadro, no fio principal (e em app_passo_fundo): agenda, fim, espaco,
// avisos e gravacao do indice. Barato: trabalha 1x por segundo.
void dvr_passo(void);
// Fecha os fios (saida do app): o que estava gravando vira PARCIAL.
void dvr_encerrar(void);

// GRAVAR AGORA a fonte que o player toca. `url`/`cabs` ficam so na memoria.
// `fim` 0 = ate a pessoa parar (teto DVR_MANUAL_MAX_S). Devolve o id (> 0)
// ou um DVR_E_* negativo.
enum { DVR_E_INDISPONIVEL = -1, DVR_E_CHEIO = -2, DVR_E_ESPACO = -3,
       DVR_E_SIMULTANEAS = -4, DVR_E_CANAL = -5, DVR_E_JA = -6, DVR_E_PASSADO = -7 };
int  dvr_gravar_agora(const char *canalId, const char *canal, const char *titulo,
                      const char *url, const char *cabs, time_t fim);
// AGENDAR um programa do guia (ini/fim do EPG, sem margem: a margem dos
// Ajustes e aplicada aqui). Programa ja no ar comeca na hora. So canais cuja
// URL o app sabe montar sem o player (Xtream, lista M3U) — dvr_canal_agendavel.
int  dvr_agendar(const char *canalId, const char *canal, const char *titulo,
                 time_t ini, time_t fim);
int  dvr_canal_agendavel(const char *canalId);
// Ja ha gravacao/agenda deste programa (mesmo canal e inicio)? id ou 0.
int  dvr_achar(const char *canalId, time_t ini);
// Gravando este canal agora? id ou 0.
int  dvr_gravando_canal(const char *canalId);
int  dvr_parar(int id);       // gravando -> PRONTA/PARCIAL (motivo PESSOA)
int  dvr_cancelar(int id);    // agendada -> some da lista
int  dvr_apagar(int id);      // apaga arquivo e linha (parando antes se gravar)

// Copia da lista para a tela: gravando, depois agendadas (mais cedo primeiro),
// depois o resto (mais nova primeiro). Devolve quantas.
int  dvr_lista(DvrItem *out, int max);
int  dvr_item(int id, DvrItem *out);
int  dvr_n_gravando(void);
// Caminho completo do arquivo (para tocar). 0 sem arquivo.
int  dvr_caminho(int id, char *dst, size_t n);

// Espaco: usado pelas gravacoes, livre no disco, teto dos Ajustes (bytes).
long long dvr_usado(void);
long long dvr_livre(void);
long long dvr_limite(void);

// TOCAR uma gravacao: a tela pede, o app.c consome no proximo quadro e abre
// o player com a URL file:// (com busca, como um filme).
void dvr_pedir_tocar(int id);
int  dvr_tocar_consumir(DvrItem *it, char *url, size_t n);

// Texto curto do motivo (portugues; quem desenha passa por i18n).
const char *dvr_motivo_texto(int motivo);
// Texto de um erro DVR_E_* (portugues; quem desenha passa por i18n).
const char *dvr_erro_texto(int erro);
||||||| 20df29935
=======
#ifndef NV_DVR_H
#define NV_DVR_H

#include <stddef.h>
#include <time.h>

typedef enum {
  DVR_AG_PENDENTE = 0,
  DVR_AG_GRAVANDO = 1,
  DVR_AG_CONCLUIDO = 2,
  DVR_AG_CANCELADO = 3,
  DVR_AG_ERRO = 4
} DvrAgEstado;

typedef enum {
  DVR_SMB_NAO_CONFIGURADO = 0,
  DVR_SMB_PENDENTE = 1,
  DVR_SMB_ENVIADO = 2,
  DVR_SMB_ERRO = 3,
  DVR_SMB_REMOVIDO = 4
} DvrSmbEstado;

typedef struct {
  char canalId[96];
  char canalNome[128];
  char titulo[160];
  time_t ini;
  time_t fim;
  int manterN;
  int estado;       // DvrAgEstado
  int slotId;       // slot ativo em proxyts_dvr_* (>0 quando gravando)
  char arquivo[512];
  char erroMsg[160];
} DvrAgendamento;

typedef struct {
  char id[96];
  char canalId[96];
  char canalNome[128];
  char titulo[160];
  char arquivoLocal[512];
  char caminhoSmb[512];
  time_t ini;
  time_t fim;
  unsigned long long bytes;
  int manterN;
  int smbEstado;    // DvrSmbEstado
  int smbTentativas;
  char erroSmb[160];
} DvrGravacao;

typedef struct {
  int (*testar)(const char *host, const char *share, const char *user,
                const char *pass, char *msg, size_t n);
  int (*enviar)(const char *localPath, const char *remoteName, const char *host,
                const char *share, const char *user, const char *pass,
                char *remoteOut, size_t nout, char *err, size_t nerr);
  int (*apagar)(const char *remoteName, const char *host, const char *share,
                const char *user, const char *pass, char *err, size_t nerr);
} DvrSmbOps;

// API congelada
int dvr_suportado(char *motivo, size_t n);
int dvr_agendar(const char *canalId, const char *canalNome, const char *titulo,
                time_t ini, time_t fim, int manterN);
int dvr_cancelar(const char *canalId, time_t ini);
int dvr_agendado(const char *canalId, time_t ini);
int dvr_smb_configurar(const char *host, const char *share, const char *user, const char *pass);
int dvr_smb_definir_campo(int campo, const char *val);
int dvr_smb_testar(char *msg, size_t n);
void dvr_passo(void);

// Consulta, retencao, espelhamento e ganchos
int dvr_listar_agendados(DvrAgendamento *out, int max);
int dvr_listar_gravacoes(DvrGravacao *out, int max);
int dvr_apagar_gravacao(const char *id);
int dvr_smb_info(char *host, size_t nhost, char *share, size_t nshare,
                 char *user, size_t nuser, int *temPass);
int dvr_smb_limpar(void);

void dvr_definir_pasta(const char *pasta);
const char *dvr_pasta(void);
void dvr_definir_resolvedor(int (*resolver)(const char *canalId, char *url, size_t nurl));
void dvr_definir_agora(time_t (*agoraFn)(void));
void dvr_smb_definir_ops(const DvrSmbOps *ops);
void dvr_reiniciar_estado(void);
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a

#endif
