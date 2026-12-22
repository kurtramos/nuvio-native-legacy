// JOGOS: os jogos de hoje montados a partir dos CATALOGOS DE EVENTOS dos addons
// da pessoa (Nuvio Live Sports, HighFly, StremVerse...), com o mesmo jogo de
// addons diferentes juntado numa linha so. E a parte que o Nuvio One faz e a
// 2.1 nao faz: o hub de esportes da 2.1 casa o jogo com o CANAL do guia; aqui
// cada jogo traz as entradas de todos os addons que o transmitem.
//
// Sem placar externo de proposito: o scoreboard da ESPN recusou (403) a rede
// em que isto foi feito, e os addons ja dizem o que esta ao vivo e o que vem.
//
// Tela provisoria em jogosui.c. Este modulo nao desenha nada: rede em fios
// proprios, tudo sob uma trava, leitura por copia no fio da tela.
#ifndef NV_JOGOS_H
#define NV_JOGOS_H
#include <stddef.h>
#include <time.h>

#define JG_MAX_JOGOS    400
#define JG_MAX_ENTRADAS 3000
#define JG_MAX_ACHADOS  32

enum { JG_SEM_HORA = 0, JG_AO_VIVO = 1, JG_AGENDADO = 2 };
// O estado que o addon pos na descricao ("Status: LIVE 67'", "Status: Kickoff
// 19:30", "Status: FT"), para o selo do jogo.
enum { JG_ST_NADA = 0, JG_ST_VIVO = 1, JG_ST_INICIO = 2, JG_ST_FIM = 3 };

// O esporte do jogo, tirado do que o addon escreveu (catalogo, liga, titulo).
// JG_ESP_OUTRO quando nada diz; os filtros da tela so mostram os que existem.
enum { JG_ESP_OUTRO = 0, JG_ESP_FUTEBOL, JG_ESP_AMERICANO, JG_ESP_BASQUETE, JG_ESP_LUTA,
       JG_ESP_MOTOR, JG_ESP_HOQUEI, JG_ESP_BEISEBOL, JG_ESP_TENIS, JG_ESP_CRIQUETE, JG_ESP_N };

typedef struct {
  int  id;                 // estavel durante a sessao (indice do jogo)
  char titulo[160];        // "Utah State vs BYU" (o da primeira entrada, limpo)
  char liga[64];           // "NCAA Basketball", quando algum addon disse
  int  estado;             // JG_*
  time_t inicio;           // 0 = nao se sabe
  int  nAddons, nEntradas;
  int  esporte;            // JG_ESP_*
  int  nLinks;             // links ja lidos deste jogo; -1 = ainda nao pedidos
  int  status;             // JG_ST_*: o "Status:" que o addon escreveu
  char statusTxt[24];      // o minuto ("67'", "Q3 4:12") ou a hora de inicio; "" = nada
  int  alturaMax;          // a melhor qualidade dos links lidos; 0 = nao se sabe
} JgJogo;

typedef struct {
  int  entrada;            // para jogos_item_da_entrada
  char addon[64];
  char titulo[160];        // como o addon escreveu
  int  aoVivo;
} JgAchado;

// Abre a sessao: le os catalogos de eventos de todos os addons ligados (em
// fundo, um fio por addon). Chamar de novo refaz do zero.
void jogos_abrir(void);
// Andamento: addons lidos de quantos. Devolve 1 quando todos responderam.
int  jogos_andamento(int *lidos, int *total);
// Copia os jogos (ao vivo primeiro, depois por horario, depois o resto; os
// achados em mais addons antes dentro de cada grupo). Devolve quantos.
int  jogos_lista(JgJogo *out, int max);
// As entradas do jogo `id`. Devolve quantas.
int  jogos_achados(int id, JgAchado *out, int max);
// Monta o CatItem da entrada (como a busca monta, com a origem do addon) e o
// acrescenta ao catalogo. Devolve o indice no catalogo, ou -1. Fio da tela.
int  jogos_item_da_entrada(int entrada);

// --- links: TODAS as fontes que cada addon devolve para o jogo ---------------
// A coluna "Onde assistir" listava as ENTRADAS do jogo (uma por addon) e o OK
// abria a pagina do evento, que pedia fontes so ao addon dela: um link por
// addon na tela. Agora cada entrada do jogo vai ao /stream/ do proprio addon
// e todas as fontes que voltam viram linhas, na ordem dos addons da pessoa e,
// dentro de cada um, na ordem do addon. Repetida so quando a URL e identica.
//
// Memoria (a TV de 1 GB): uma fonte (Stream) pesa ~15 KB; so os links do jogo
// em foco ficam guardados, e trocar de jogo solta os do anterior.
#define JG_MAX_LINKS         60   // teto da lista do jogo
#define JG_LINKS_POR_ADDON   24   // um addon so nao enche a lista
#define JG_LINKS_POR_ENTRADA 30   // o que se guarda de cada resposta
#define JG_LINK_ENTRADAS     12   // entradas do jogo consultadas
#define JG_LINKS_VALIDADE_S  120  // link de ao vivo expira: pedido de novo depois
#define JG_MAX_LINHAS (JG_MAX_LINKS + JG_MAX_ACHADOS)

// JG_LINHA_LINK: uma fonte (OK toca). JG_LINHA_BUSCANDO: a resposta do addon
// ainda nao veio. JG_LINHA_ENTRADA: entrada sem link (nao respondeu, veio
// vazia ou ficou fora das consultadas): OK abre a pagina do evento, como antes.
enum { JG_LINHA_LINK = 0, JG_LINHA_BUSCANDO = 1, JG_LINHA_ENTRADA = 2 };

typedef struct {
  int  tipo;               // JG_LINHA_*
  int  entrada;            // a entrada do jogo
  int  link;               // posicao na resposta da entrada; -1 nas outras
  char addon[64];
  char rotulo[160];        // "HD · English" (name e title do addon) ou o titulo da entrada
  char detalhe[200];       // o resto do que o addon escreveu
  int  aoVivo;
  int  altura;             // 2160, 1080, 720... (o parser de fontes); 0 = nao disse
  char idioma[48];         // o primeiro idioma de audio que o addon declarou; "" = nao disse
  int  falhou;             // 1 = este link falhou ha pouco nesta TV (fontesmortas); 0 = nada se sabe
  int  velMs;              // 0 = nao medido ainda, > 0 = latencia HEAD em ms, -1 = lento/sem resposta,
                           // -2 = medindo, -3 = nunca medido (resolve/debrid, nao http)
  int  outro;              // 1 = link de outro esporte ou de evento encerrado (jogos_link_outro):
                           // vai para o fim, no grupo "Outros canais", e o pulo automatico so chega nele no fim
} JgLinha;

// Sonda leve (HEAD em fundo) da velocidade dos links do jogo aberto no painel.
// So para "Melhores primeiro"; pula links de resolver/debrid; teto de 24 por
// lista de links. jogos_links_sondar_zerar: nova abertura do painel, novo teto.
void jogos_links_sondar(int id);
// A URL do link (entrada, posicao) ja lido (para achar qual linha toca). 1 = achou.
int  jogos_link_url(int entrada, int link, char *url, size_t n);
// A linha (entrada, posicao) de uma fonte que o player recebeu de
// jogos_links_fontes (pela URL exata daquele momento). 1 = achou.
int  jogos_fonte_origem(const char *url, int *entrada, unsigned long long *assinatura);
// A assinatura (nome + descricao) do link (entrada, posicao) de agora; 0 = nao ha.
unsigned long long jogos_link_assinatura(int entrada, int link);
void jogos_links_sondar_zerar(void);

// Pede (em fundo, um fio por entrada) os links das entradas do jogo `id` que
// ainda nao foram pedidos; todos de novo passada a validade. Trocar de jogo
// solta os links do anterior. Barato quando nao ha o que pedir: pode ser
// chamado a cada copia da tela.
void jogos_links_pedir(int id);
// As linhas da coluna do jogo `id`: links (sem URL repetida, com os tetos
// acima) e as entradas sem link. Devolve quantas.
int  jogos_linhas(int id, JgLinha *out, int max);
// Para tocar: copia (malloc; o chamador libera) os links do jogo da entrada,
// na ordem da tela, e diz em `escolhida` qual e o (entrada, link). Devolve
// quantos; 0 quando o link ja nao existe (lista refeita).
struct Stream;
int  jogos_links_fontes(int entrada, int link, struct Stream **out, int *escolhida);
// O mesmo, com a ORDEM DA TELA (item 26 do dono: o pulo automatico seguia a
// ordem dos addons, nao "Melhores primeiro"): os pares (ordEnt[i], ordLnk[i])
// vem primeiro nessa ordem, o resto depois na ordem de sempre. nOrd = 0 ou a
// escolhida fora da lista: igual a jogos_links_fontes.
int  jogos_links_fontes_ordem(int entrada, int link, const int *ordEnt, const int *ordLnk, int nOrd,
                              struct Stream **out, int *escolhida);

// --- puro, exposto para teste ---------------------------------------------
// Minusculas ASCII, acento latino vira a letra, emoji e pontuacao viram
// espaco; espacos colapsados ("Fenerbahçe vs. Efes" -> "fenerbahce vs efes").
void jogos_normalizar(const char *s, char *dst, size_t n);
// 1 = titulo de CANAL ("📺 Sky Sports F1", "CA : TSN 1", "(4K) : SKY ..."),
// que fica no guia e nao vira jogo.
int  jogos_eh_canal(const char *titulo);
// Os dois lados de "A vs B" (tambem "vs.", " v ", " @ "), normalizados, sem o
// prefixo "LIVE", parenteses e o " - Day 2" do fim. 0 = nao e confronto.
int  jogos_lados(const char *titulo, char *a, char *b, size_t n);
// 1 quando os confrontos (a1,b1) e (a2,b2) sao o mesmo jogo, em qualquer
// ordem: cada lado divide uma palavra significativa com um lado do outro, e
// feminino ("W", "Women") so casa com feminino.
int  jogos_mesmo(const char *a1, const char *b1, const char *a2, const char *b2);
// "10 Dec 2026 · 02:30 UTC" (o releaseInfo do HighFly) em time_t; 0 se nao.
time_t jogos_hora_utc(const char *s);

// Uma fonte da resposta de um addon, para ordenar a lista do jogo.
typedef struct {
  int ordemAddon;          // posicao do addon na lista da pessoa
  int entrada, pos;        // entrada do jogo e posicao na resposta dela
  const char *url;
  // O que a tela mostra do link: name, title/description e a qualidade. NULL =
  // so a URL decide a repeticao.
  const char *rotulo, *descricao;
  int altura;
} JgRef;
// Ordena `r` (addon, entrada, posicao), tira o REPETIDO (fica o primeiro) e
// aplica os tetos: `maxAddon` por addon, `maxTotal` no todo. Repetido = a
// mesma URL, ou o mesmo addon com o mesmo nome, a mesma primeira linha do
// title/description e a mesma qualidade ("PenguPlay 4K" duas vezes: o addon
// lista o jogo em dois catalogos, cada um com a sua URL assinada). As que
// ficam vao para o comeco de `r`; devolve quantas.
int  jogos_links_ordem(JgRef *r, int n, int maxTotal, int maxAddon);
// O esporte (JG_ESP_*) de um texto: id e nome do catalogo, liga, titulo.
int  jogos_esporte(const char *texto);
// 1 = linha de doacao ("Support us", Ko-fi, Patreon...), que nao e o jogo.
int  jogos_nao_e_link(const char *texto);
// 1 = o link e de OUTRO esporte ou de um evento encerrado: o texto dele (name +
// title/description) diz "Ended", ou nomeia um esporte/liga diferente de
// `esporte` (JG_ESP_*) sem nomear o do jogo ("Soccer PPV 36" num jogo da NBA).
// Palavras que estao no titulo do proprio jogo (`jogo`) nao contam.
// JG_ESP_OUTRO: so o "Ended" vale.
int  jogos_link_outro(const char *texto, int esporte, const char *jogo);
// 1 = a linha e um AVISO do addon ("Tip: Use an external player..."), nao um
// link: nem conta como link, nem entra no pulo automatico.
int  jogos_link_aviso(const char *rotulo, const char *descricao);
// O texto da linha de um link: `l1` = name e a primeira linha do title/
// description do addon, `l2` = o resto. Quebras viram " · "; o nome do addon
// (que o parser poe no name vazio) e pedaco repetido saem.
void jogos_link_texto(const char *rotulo, const char *descricao, const char *addon,
                      char *l1, size_t n1, char *l2, size_t n2);

// A descricao do addon partida em liga e estado: "League: English
// Championship Category: FOOTBALL Status: LIVE" -> liga "English Championship",
// status "LIVE". Rotulos sem caixa e em qualquer ordem, um por linha ou na
// mesma; sem "League:", a liga e o texto antes do primeiro rotulo daquela
// linha; texto de uma linha sem rotulo nenhum vira a liga inteira. O valor
// cortado ("Status: L") fica como veio; um rotulo cortado no fim ("... Cat")
// sai. Devolve quantos rotulos achou.
int  jogos_liga_limpar(const char *texto, char *liga, size_t nl, char *status, size_t ns);
// O estado (JG_ST_*) de um "Status:". `chip` recebe o que vai no selo: o
// minuto ("67'", "Q3 4:12") ao vivo, a hora ("19:30") antes do inicio; ""
// quando o addon so disse "LIVE"/"Kickoff". "L" (LIVE cortado) e ao vivo.
int  jogos_status(const char *status, char *chip, size_t n);
// As iniciais do escudo: 3 palavras ou mais -> uma letra de cada ("Preston
// North End" -> "PNE"); senao as 3 primeiras letras ("Middlesbrough" -> "MID").
// Sem acento, em maiusculas; "FC", "the"... nao contam.
void jogos_iniciais(const char *time, char *out, size_t n);
// Hash do nome normalizado (a cor do escudo): "Göztepe" e "Goztepe" iguais.
unsigned jogos_hash_nome(const char *nome);

#endif
