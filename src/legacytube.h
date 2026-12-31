// LEGACYTUBE e LEGACYMUSIC: YouTube e YouTube Music dentro do app, com o
// SponsorBlock pulando patrocinio. A extracao e do NewPipeExtractor, no lado
// Kotlin (LegacyTube.kt) — por isso so existe no Android por enquanto; nos
// outros alvos legacytube_disponivel() da 0 e a tela explica.
//
// Fluxo: a tela pede busca/inicio/inscricoes/canal (fio proprio, resposta em
// JSON), a pessoa escolhe, o fio resolve a URL (DASH local ate a qualidade
// escolhida, com as legendas; audio M4A na musica; HLS ao vivo) e pede os
// trechos ao SponsorBlock; legacytube_passo, no fio da tela, abre o player,
// retoma do ponto salvo, pula os trechos e grava o historico.
//
// BIBLIOTECA (ltbib.h): inscricoes, historico com o ponto de retomada e
// "Assistir depois", por perfil, em legacytube-pN.txt. O LegaSync leva esse
// arquivo junto com a Live TV. Nada do LegacyTube vai para o progresso da
// conta Nuvio, Trakt ou Discord (jfid.h, id_privado): o id "yt:" nao e titulo.
#ifndef NV_LEGACYTUBE_H
#define NV_LEGACYTUBE_H
#include <string.h>
#include <stddef.h>
#include "ltplayer.h"

enum { LT_VIDEOS = 0, LT_MUSICA = 1 };
enum { LT_PARADO = 0, LT_CARREGANDO = 1, LT_PRONTO = 2, LT_ERRO = -1 };
// As listas que vem da rede, cada uma com o seu estado (trocar de aba nao
// joga fora a outra).
// Os kiosks do YouTube (prateleiras do Inicio) ocupam LT_SLOT_K0 em diante,
// na ordem de LT_KIOSK_IDS.
// LT_SLOT_RELAC: os videos relacionados ("A seguir") da pagina do video.
// LT_SLOT_KMUSICA: a "Musica em alta" da LegacyMusic, com o pais da
// LegacyMusic (a prateleira do LegacyTube usa o pais do LegacyTube).
// LT_SLOT_T0..: as abas de assunto (Noticias, Esportes, Shorts), que o NewPipe
// 0.27.1 nao tem como kiosk: uma busca com o pais do feed (LegacyTube.kt "topico").
enum { LT_SLOT_INICIO = 0, LT_SLOT_FEED = 1, LT_SLOT_CANAL = 2, LT_SLOT_K0 = 3, LT_KIOSKS = 5,
       LT_SLOT_RELAC = LT_SLOT_K0 + LT_KIOSKS, LT_SLOT_KMUSICA = LT_SLOT_RELAC + 1,
       LT_SLOT_T0 = LT_SLOT_KMUSICA + 1, LT_TOPICOS = 3,
       LT_SLOTS = LT_SLOT_T0 + LT_TOPICOS };
enum { LT_T_NOTICIAS = 0, LT_T_ESPORTES = 1, LT_T_SHORTS = 2 };
#define LT_TOPICO_IDS { "noticias", "esportes", "shorts" }
#define LT_KIOSK_IDS { "live", "trending_music", "trending_gaming", "trending_podcasts_episodes", \
                       "trending_movies_and_shows" }
enum { LT_K_AO_VIVO = 0, LT_K_MUSICA = 1, LT_K_GAMES = 2, LT_K_PODCASTS = 3, LT_K_FILMES = 4 };

#define LT_MAX_ITENS 40
#define LT_MAX_TRECHOS 32

typedef struct {
  char id[24];
  char titulo[200], canal[100], capa[600];
  char canalUrl[160];      // "https://www.youtube.com/channel/UC..." (inscricao e pagina do canal)
  char avatar[300];        // foto do canal, quando a lista traz
  long duracao;            // segundos; <= 0 desconhecida
  int  vivo;               // 1 ao vivo agora
  long long quando;        // publicacao, segundos Unix; 0 desconhecida
  long long views;         // visualizacoes; <= 0 desconhecida
  int  curto;              // 1 = Short (o Kotlin marca: url /shorts/)
} LtItem;

typedef struct { double ini, fim; char categoria[24]; } LtTrecho;

int  legacytube_disponivel(void);
// Busca (consulta "" = o inicio: em alta). Em fundo, no slot LT_SLOT_INICIO.
void legacytube_buscar(int modo, const char *consulta);
// Videos novos dos canais inscritos (slot LT_SLOT_FEED). `urls` = canalUrl
// separadas por '\n'. Sem canais o slot fica pronto e vazio.
void legacytube_feed(const char *urls);
// Os videos de um canal (slot LT_SLOT_CANAL).
void legacytube_canal(const char *canalUrl);
// Streams ao vivo de um ou mais canais separados por '|' (slot LT_SLOT_CANAL).
void legacytube_canal_vivo(const char *canaisUrls);
// Uma prateleira do Inicio (k = LT_K_*), no slot LT_SLOT_K0 + k.
void legacytube_kiosk(int k);
// A "Musica em alta" da LegacyMusic (slot LT_SLOT_KMUSICA).
void legacytube_kiosk_musica(void);
// Uma aba de assunto (t = LT_T_*), no slot LT_SLOT_T0 + t, com o pais do feed.
void legacytube_topico(int t);
// SUGESTOES DA BUSCA enquanto a pessoa digita: o ultimo pedido vale (os
// atrasados sao jogados fora). A tela le as do texto `q` (0 = ainda nao).
void legacytube_sugestoes_pedir(int modo, const char *q);
int  legacytube_sugestoes(const char *q, char out[][96], int max);
// PAIS DO FEED (Ajustes > LegacyTube e LegacyMusic): as prateleiras, a busca e
// o radio vem do pais escolhido. A acao do LegacyTube.kt leva o pais depois de
// '@': "kiosk@PH" (escolhido) ou "kiosk@~BR" (Automatico: o Kotlin usa a regiao
// da TV e, sem ela, o BR, o pais que o app ja descobriu — ondever_pais).
// Trocar o pais esvazia as prateleiras daquele modo (pedidas de novo ao voltar).
void legacytube_acao_pais(const char *acao, int modo, char *dst, size_t n);
// Os relacionados do video `id` ("A seguir" da pagina do video), no slot
// LT_SLOT_RELAC. O Kotlin guarda o ultimo StreamInfo: pedir junto com o
// legacytube_tocar do mesmo video nao baixa a pagina duas vezes.
void legacytube_relacionados(const char *id);
// O mesmo, mas so pede quando o slot nao tem a lista de `id` (vazio, com erro
// ou de outro video): o menu do player nao joga fora o que a pagina ja tem.
void legacytube_relacionados_garantir(const char *id);
int  legacytube_estado_slot(int slot);
int  legacytube_itens_slot(int slot, LtItem *out, int max);
const char *legacytube_erro_slot(int slot);
// YouTube refused to answer because it takes the app for a robot. It is not this video: every one
// fails until YouTube lets go. `e` is the "erro" of an answer.
#define LT_MSG_BLOQUEIO "O YouTube está bloqueando a reprodução agora"
static inline int legacytube_bloqueio(const char *e) {
  return e && (strstr(e, "NotBot") || strstr(e, "not a bot") || strstr(e, "temporarily blocked") || strstr(e, "ReCaptcha"));
}
// Once: 1 = the video somebody opened was refused like that, and which one it was.
int  legacytube_recusado(LtItem *it);
// The video in the YouTube app of this device (its page in the store when there is none). 0 = nothing opened.
int  legacytube_abrir_fora(const LtItem *it);
// The same in SmartTube. NULL only asks: 1 = it is installed.
int  legacytube_abrir_smarttube(const LtItem *it);
// A fileira de parada (kiosk de musica/filmes) veio de OUTRO pais, porque o
// YouTube Charts nao tem parada do pais pedido (PH, SG, MY, TH, VN...): 1 e o
// codigo dele em `dst` ("US"); a tela mostra "Em alta · US". 0 = pais pedido.
int  legacytube_pais_reserva_slot(int slot, char *dst, size_t n);
// Atalhos do slot do inicio (o que a tela usava antes das abas).
int  legacytube_estado(void);
int  legacytube_itens(LtItem *out, int max);
const char *legacytube_erro(void);

// Resolve e toca o item (em fundo). 1 enquanto resolve. `doInicio` ignora o
// ponto salvo no historico.
void legacytube_tocar(int modo, const LtItem *it);
void legacytube_tocar_de(int modo, const LtItem *it, int doInicio);
// Enviar para a TV (castui.c): o video no ponto `pos` (segundos; 0 = do
// comeco), mesmo fora da tela do LegacyTube.
void legacytube_tocar_em(const LtItem *it, double pos);
// Os canais do LegacyTube (ltcanais.h): o mesmo, mas so com a tela aberta, e pode ser cancelado.
void legacytube_tocar_ponto(const LtItem *it, double pos);
int  legacytube_resolvendo(void);
// 1 = um video escolhido ainda vai abrir: o link esta sendo pedido, ou ja chegou e espera o
// catalogo do perfil (ate 45 s). A outra fonte do video que ja toca nao conta.
int  legacytube_abrindo(void);
// Desiste do que esta abrindo (VOLTAR no "Abrindo…", ou outro video escolhido
// antes de ele chegar): o que o YouTube responder nao toma mais o player. 0 = e
// um video enviado do celular, que fica.
int  legacytube_abertura_cancelar(void);
// Fio da tela, todo quadro: abre o player quando a URL chega, retoma, pula os
// trechos do SponsorBlock e grava o historico. Barato quando nada esta pendente.
void legacytube_passo(int naTela);   // naTela: a tela do LegacyTube esta aberta
// Os trechos do SponsorBlock do ultimo video aberto, se ele for `id` (a barra
// da pagina do video). Devolve quantos (0 = nenhum ou outro video).
int  legacytube_trechos_de(const char *id, LtTrecho *out, int max);
// Para a barra do PLAYER: os trechos do video do LegacyTube que toca agora,
// em fracoes da duracao. 0 quando o player nao toca um video do LegacyTube.
int  legacytube_barra_trechos(float *ini, float *fim, int max);
// Os mesmos, com a cor de cada um (0xRRGGBB, a cor da categoria do
// SponsorBlock). O Destaque vem como uma marca estreita.
int  legacytube_barra_trechos_cor(float *ini, float *fim, unsigned *cor, int max);
// O PILULA DO SPONSORBLOCK NO PLAYER (com o player do LegacyTube na tela):
// "Pular patrocínio" (Perguntar antes de pular ligado), "Patrocínio pulado ·
// Desfazer" (logo depois de um pulo sozinho) e "Ir para o destaque". O OK com
// os controles escondidos e dela enquanto ela esta no ar: 1 = consumiu.
int  legacytube_player_ok(void);
// O texto dela (a caixa da pagina do video desenha a sua). 1 = no ar.
int  legacytube_pilula(char *rot, size_t n, const char **ic, const char **dica);
// Desenha a pilula na tela virtual do OSD: `k` 0 = controles escondidos
// (embaixo a esquerda, cheia), 1 = controles na tela (acima da barra, em
// `yAlto`, a direita). `alvos`: registra o toque/ponteiro.
void legacytube_player_desenhar(float k, float yAlto, float a, int alvos);
// Uma vez por fim: 1 quando a ultima sessao de video acabou no fim (para a
// reproducao automatica do "A seguir"), com o id em `id`.
int  legacytube_terminou(char *id, size_t n);

// --- o player do LegacyTube (Nuvio Legacy+ step 3, ltmenu.h) ---------------
// 1 enquanto o player toca um VIDEO do LegacyTube (nao musica).
int  legacytube_tocando(void);
// Mini player: 1 quando o player que acabou de sair tocava um video do
// LegacyTube (app.c decide se ele vai para o canto).
int  legacytube_video_saindo(void);
// O id que o "A seguir" (contagem da pagina) mandou tocar; "" = nenhum.
void legacytube_autoplay_marcar(const char *id);
const char *legacytube_autoplay_id(void);
// Os extras do video que toca (escada de qualidade, faixas de audio,
// capitulos, curtidas, descricao, storyboard: ltplayer.h). Nunca NULL.
const LtpInfo *legacytube_info(void);
// O item do video que toca (titulo, canal, canalUrl, avatar).
const LtItem *legacytube_item_atual(void);
// Troca a qualidade (itag da escada; 0 = Automatica; -1 = mantem) e/ou a faixa
// de audio (id; "" = pelo ajuste; NULL = mantem) do video que toca: resolve de
// novo em fundo e o player troca a fonte no mesmo ponto. 0 = nao deu agora.
int  legacytube_trocar(int itag, const char *audioId);
int  legacytube_trocando(void);
int  legacytube_escolha_itag(void);   // a escolhida no menu (0 = Automatica)
// O proximo trecho do SponsorBlock ainda nao pulado que comeca ate `janela`
// segundos depois de `pos` ("Patrocinio a frente"). 1 = achou (em *t).
int  legacytube_trecho_proximo(double pos, double janela, LtTrecho *t);
// Chamada ao LegacyTube.kt que BLOQUEIA (so de fio de trabalho): o JSON, que
// quem chama libera; NULL fora do Android.
char *legacytube_chamar(const char *acao, const char *arg);

// --- biblioteca do perfil ativo (fio da tela) -------------------------------
struct LtBib;
// A biblioteca do perfil ativo, lida do disco na primeira vez (e de novo
// quando o perfil troca). Nunca NULL.
struct LtBib *legacytube_bib(void);
// Grava no disco o que mudou (o LegaSync percebe pela impressao do arquivo).
void legacytube_bib_gravar(void);
// O arquivo mudou por fora (LegaSync aplicou a copia de outra TV).
void legacytube_bib_recarregar(void);
// O perfil ou a conta que assistia esta saindo (app.c): o ponto do video que tocava vai para
// o historico dele agora. No passo seguinte a biblioteca ja seria a de quem entrou.
void legacytube_sessao_fim(void);
// O app saiu da tela (Home): o ponto vai para o historico ja, porque la fora o sistema pode
// fechar o app e o video recomecaria do ultimo ponto gravado.
void legacytube_guardar_ponto(void);
// Outra pessoa entrou nesta TV: os videos na memoria vinham dos canais e das buscas da anterior.
void legacytube_slots_esquecer(void);
// Nome do arquivo do perfil `p` ("legacytube-p3.txt").
void legacytube_bib_nome(int p, char *dst, size_t n);

// --- puro, exposto para teste ---------------------------------------------
// {"itens":[{"id","titulo","canal","duracao","capa","canalUrl","avatar",
// "vivo","quando"}]} ou {"erro":"..."}. Devolve quantos itens leu, -1 com
// erro (copiado em `erro`).
int  legacytube_ler_itens(const char *json, LtItem *out, int max, char *erro, size_t nErro);
// Resposta do /api/skipSegments: os de actionType "skip" das categorias
// pedidas e o Destaque ("poi", inicio = fim). Devolve quantos.
int  legacytube_ler_trechos(const char *json, LtTrecho *out, int max);
// O indice do trecho (nao pulado ainda, nao o Destaque) em que `pos` esta, ou -1.
int  legacytube_trecho_indice(const LtTrecho *t, int n, double pos, unsigned pulado);
// O fim do trecho em que `pos` caiu (com folga de 0,4 s no fim), ou -1.
// `pulado` marca cada trecho ja pulado (uma vez por trecho).
double legacytube_trecho_em(const LtTrecho *t, int n, double pos, unsigned *pulado, int *qual);
// Os trechos em fracoes de `dur` (cortados em 0..1, os vazios fora). Devolve quantos.
int  legacytube_trechos_fracoes(const LtTrecho *t, int n, double dur, float *ini, float *fim, int max);
// A sessao parou no fim do video? (ultimos 20 s ou 95%): a reproducao automatica.
int  legacytube_regra_fim(double pos, double dur);
// O VIDEO PAROU: o que fazer agora. `cod` = o erro do player (Media3; 0 = nenhum), `falhou` = o
// player desistiu, `semAbrirMs` = ha quanto tempo a fonte foi entregue sem ficar pronta (0 = ja
// abriu), `vez` = renovacoes ja feitas, `desdeVezMs` = desde a ultima.
enum { LT_SEGUE = 0, LT_RENOVA, LT_DESISTE };
#define LT_RENOVA_MAX 2
#define LT_NAO_ABRE_MS 45000u
int legacytube_regra_parou(int cod, int falhou, unsigned semAbrirMs, int vez, unsigned desdeVezMs, int vivo);

#endif
