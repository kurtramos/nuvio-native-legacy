// LEGASYNC: o que o Nuvio nao sincroniza, guardado na conta Nuvio pelo mesmo
// blob de ajustes do perfil (sync_pull/push_profile_settings_blob), na chave
// "legasync_v1" (e no Google Drive, legadrive.h). Leva a Live TV inteira do
// perfil — contas M3U, Xtream e Stalker, listas por URL, grupos escolhidos,
// categorias ocultas, favoritos, add-ons escondidos e grades escolhidas do
// guia — e, como EXTRAS (vao enquanto cabem; os que nao cabem seguem na lista
// "fora" e a outra TV nao apaga os dela): a biblioteca do LegacyTube e do
// LegacyMusic, as fileiras da home (sem o limite de memoria da TV), a fonte e
// a arte escolhidas por titulo, as categorias dos Salvos e os lembretes.
//
// Opt-in (Ajustes > Live TV > "LegaSync: Live TV e LegacyTube"), porque endereco
// de lista e conta de IPTV levam usuario e senha, e o blob guarda tudo como
// esta. Numa TV sem nenhuma Live TV configurada, a copia da conta e restaurada
// sozinha e o LegaSync fica ligado nela tambem.
//
// Ligado por padrao numa instalacao nova (12/12/2026): o dono guardava as
// listas no celular e a TV nova nao recebia nada.
//
// POR ARQUIVO (copia v3, 12/12/2026). Cada arquivo leva a propria marca
// (hash do conteudo + instante da ultima mudanca; hash 0 = apagado), e vence
// o arquivo mais novo, nao a copia inteira. Antes, a TV que so assistia a um
// canal (favorito, fonte escolhida) virava "a copia mais nova" e o celular que
// recebia apagava as quatro listas M3U que ela nao tinha (log SEI-120G).
// Regras:
//   - Nada sobe antes de a TV LER a copia da conta (ou do Drive) uma vez
//     ("recebido"): ligar numa TV nova nunca passa por cima da conta.
//   - Marca de antes de ler a conta vale 0 (a da conta vence); a de quem
//     migrou da copia v2 vale 1 e a copia v2 recebida tambem: entre elas so se
//     preenche o que falta, nada e trocado. Mudanca depois disso leva o
//     instante (ms) e vence.
//   - O que sobe e a copia daqui MESCLADA com a da conta: um arquivo mais novo
//     que esta TV ainda nao aplicou nunca se perde no envio.
//   - O mesmo conteudo nos dois lados: fica a marca mais nova. Uma TV que perdeu as
//     dela (outra pessoa passou por ali) marca tudo com 0, e esse 0 na conta deixava
//     uma copia velha de outro aparelho vencer.
//   - A mesma marca com outro conteudo: fica o da conta, e nada sobe. Duas TVs com
//     versoes diferentes do app tem textos de ajustes diferentes (uma nao conhece as
//     chaves da outra) e respondiam uma a outra para sempre.
//   - SO E MUDANCA O QUE A PESSOA MUDOU. Abrir um perfil, atualizar o app ou aplicar uma
//     copia nao da marca nova a nada (varrer): o que e um so na TV (posteres.txt, e os
//     ajustes que valem para todos os perfis) chega ao perfil como o outro o deixou.
//   - Desligado nao e apagado. Enquanto a pessoa deixa o ajuste desligado, nada sobe nem
//     chega, e o que ela tirar daqui e so daqui. Ao ligar de novo, o que mudou ou sumiu
//     nesse tempo perde para a conta, como numa TV nova.
#ifndef NV_LEGASYNC_H
#define NV_LEGASYNC_H

#include <stddef.h>

// Uma vez, quando o app abre (app_iniciar): a sessao guardada ja foi lida e nenhuma
// copia chegou ainda. Nas versoes ate a 2.0.9.104 as marcas nao diziam de quem eram,
// e sair da conta tirava as listas do disco sem tirar as marcas: a conferencia
// seguinte lia "apagado nesta TV agora" e as listas sumiam da conta e de todos os
// aparelhos. Em todos os perfis: ninguem na conta, ou marca de um arquivo que ja nao
// esta aqui = sobra de quem saiu, e as marcas do perfil nao valem (a conta e lida de
// novo); senao sao de quem esta na conta, e passam a dizer isso. Nao da para esperar
// legasync_passo: na tela de login ele nao roda (app_atualizar).
void legasync_iniciar(void);
// Fio da tela, todo quadro (barato: confere os arquivos a cada 10 s). Parado enquanto
// a pessoa edita os ajustes de OUTRO perfil: os valores na memoria sao os dele.
void legasync_passo(void);
// O perfil ativo vai sair (perfilEncerrarSessao, com ele ainda ativo): a ultima
// conferencia dele, com a hora certa, e como ele deixa o que e um so na TV.
void legasync_perfil_saindo(void);
// 1 quando quem manda neste arquivo (nome local, do perfil ativo) e a copia da conta: a
// LegaSync esta ligada, ja leu a conta e tem marca dele. A copia de seguranca que o blob
// guarda de CADA aparelho (ajustes_device.inc) e mais velha e nao passa por cima: ela
// devolvia a lista antiga desta TV, e a volta ia para a conta como mudanca de agora.
int  legasync_manda(const char *nomeLocal);
// O objeto JSON a costurar no blob (chave "legasync_v1"), ou NULL quando
// desligado / nada a enviar / esta TV ainda nao leu a conta. `base` e o blob
// da conta que recebe a costura: a copia dele entra na mescla. Fio do sync.
// Quem chama libera.
char *legasync_exportar(const char *base);
// O blob da conta acabou de chegar (fio da tela): aplica, arquivo a arquivo, o
// que for mais novo, e marca que esta TV ja leu a conta. 1 quando trocou algo.
int  legasync_aplicar_blob(const char *blob);
// O mesmo, com o objeto da copia na mao (aponta para o '{'): o do Google Drive.
int  legasync_aplicar_objeto(const char *obj);
// Saiu da conta: tira as marcas do que sai do disco, em todos os perfis, e as
// copias que ainda iam ser aplicadas, e desliga o Google Drive desta TV
// (legadrive_esquecer; o que esta no Drive fica). Chamar ANTES de apagar os
// arquivos da pessoa: com a marca no disco e o arquivo fora, a conferencia seguinte le
// "apagado nesta TV agora", que vence a copia da conta e apaga as listas em
// todos os aparelhos. O que fica no aparelho (a biblioteca, os favoritos do guia)
// fica tambem com a marca: se a mesma pessoa voltar, o que ela mudou e ainda nao
// tinha subido vale. Para outra pessoa, nenhuma marca vale.
void legasync_esquecer(void);
// Outra pessoa entrou nesta TV (contadona.h): tira do disco tudo o que a LegaSync leva da
// anterior, em todos os perfis, e as marcas dela, e os modulos releem. O que esta na conta
// e no Drive dela fica. Depois de legasync_esquecer e do que "Sair da conta" apaga.
void legasync_apagar_arquivos(void);
// O ajuste foi ligado/desligado (ajustes.c), no perfil ativo ou no que esta em edicao.
void legasync_ajuste_mudou(void);
// "Sincronizar agora" (Ajustes > Live TV): confere os arquivos desta TV no
// proximo quadro e pede uma rodada do Google Drive (se ligado) sem esperar os
// 5 minutos. O ciclo da conta quem pede e o chamador (sync_iniciar).
void legasync_sincronizar_agora(void);
// SDL_GetTicks da ultima rodada do Google Drive que conversou com o Drive (0
// nunca). O "Sincronizar agora" dos Ajustes mostra "ha N min".
unsigned legasync_drive_ultimo_ok(void);

// --- puro, exposto para teste ---------------------------------------------
// FNV-1a de 64 bits, continuavel (h = 0 comeca).
unsigned long long legasync_hash(unsigned long long h, const char *s);
// "xtream-p3-s7.txt" com perfil 3 -> "xtream-p{P}-s7.txt" (e o inverso).
void legasync_nome_generico(const char *nome, int perfil, char *dst, unsigned n);
void legasync_nome_local(const char *generico, int perfil, char *dst, unsigned n);

// Copia por arquivo. `g` e o nome generico ("m3u-p{P}-s7.txt"); `h` o hash do
// conteudo (0 = apagado); `t` a marca (0 antes de ler a conta, 1 migrado ou
// copia v2, ms depois); `c` o conteudo (NULL na marca sem conteudo).
#define LS_MAX_ENT 96
typedef struct { char g[64]; unsigned long long h; long long t; char *c; } LsArq;
// O resto so existe no estado local. `conta`: de quem sao as marcas (hash do usuario do
// Nuvio; 0 = nao se sabe, ou so o Google Drive). `desligado`: a pessoa desligou a LegaSync
// nesta TV. `ajChaves` e `ajPerfil`: as impressoes dos ajustes na ultima conferencia
// (ajustes_legasync_impressoes).
typedef struct { LsArq a[LS_MAX_ENT]; int n, desligado; unsigned long long conta, ajChaves, ajPerfil; } LsCopia;
void   ls_copia_limpar(LsCopia *c);                       // libera os conteudos; n = 0
LsArq *ls_achar(LsCopia *c, const char *g);
LsArq *ls_por(LsCopia *c, const char *g);                 // acha ou cria (zerada); NULL cheia
// O mesmo para um arquivo que existe aqui: com a tabela cheia, a marca de
// apagado mais velha da o lugar. NULL so quando todas sao de arquivos vivos.
LsArq *ls_por_vivo(LsCopia *c, const char *g);
int    ls_nome_extra(const char *g);                      // biblioteca, fileiras, lembretes...
int    ls_nome_permitido(const char *nomeLocal);          // o que uma copia pode escrever aqui
// 1 quando `remoto` deve substituir `local` (NULL = nao existe aqui).
int    ls_vence(const LsArq *local, const LsArq *remoto);
// Traz para `base` o que vence em `outra`. Devolve quantos trocou.
int    ls_mesclar(LsCopia *base, const LsCopia *outra);
// Impressao da copia (independe da ordem): copias iguais, impressoes iguais.
unsigned long long ls_impressao(const LsCopia *c);
// Le o objeto legasync_v1 (v1/v2/v3). 1 quando leu inteiro.
int    ls_copia_ler(const char *obj, LsCopia *c);
// O objeto v3; NULL quando a Live TV passa de maxBytes. Quem chama libera.
char  *ls_copia_texto(const LsCopia *c, const char *de, size_t maxBytes);
// Estado local da TV (marcas + "recebido"); le tambem o formato antigo.
int    ls_estado_ler(const char *s, LsCopia *marcas, int *recebido, long long *tLegado);
char  *ls_estado_texto(const LsCopia *marcas, int recebido);

#endif
