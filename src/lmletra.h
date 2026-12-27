// LETRA DA LEGACYMUSIC: a letra da musica que toca, no Tocando agora
// (lmusicaui.c), do LRCLIB (https://lrclib.net: gratis, sem chave, letras
// sincronizadas no formato LRC quando existem).
//
// PRIVACIDADE: so o titulo, o artista e a duracao da faixa vao para o LRCLIB,
// e so quando a pessoa abre o painel da letra (ou a faixa troca com ele
// aberto). Nenhum id do YouTube, conta ou aparelho; o User-Agent diz so o app.
//
// O titulo do YouTube Music vem com ruido ("(Official Video)", "[Lyrics]",
// "ft. X", o canal "Artista - Topic"): lmletra_limpar tira antes da busca.
// A ordem: /api/get (titulo + artista + duracao, a resposta exata), depois
// /api/search por titulo e artista e, por ultimo, por texto livre; a duracao
// escolhe o melhor resultado da busca (lmletra_escolher).
//
// CACHE: as ultimas LML_CACHE letras na memoria, por id da faixa. Falha de
// rede tenta de novo depois de um minuto; "sem letra" vale ate o app fechar.
//
// FONTES (Legacy+ step 3, Ajustes > Fontes de letras, ajustes_lm_letras):
// LRCLIB sincronizada, LRCLIB simples e as legendas feitas por gente do
// proprio video no YouTube (LegacyTube.kt "letraYoutube", WebVTT). A ordem:
// LRCLIB sincronizada, legenda do YouTube, LRCLIB simples. Mudar as fontes
// pede de novo.
//
// Fio da tela: lmletra_pedir / lmletra_estado / lmletra_de. A rede tem fio
// proprio. O resto (puro, testado em tests/lmletra.c) nao toca em rede nem GL.
#ifndef NV_LMLETRA_H
#define NV_LMLETRA_H
#include <stddef.h>

#define LML_CACHE 6
#define LML_MAX_LINHAS 400
#define LML_MAX_PALAVRAS 4096

// Uma linha: `ms` e o instante em que ela comeca (letra sincronizada) ou -1
// (letra simples); `off` e o comeco do texto dela em LmLetra.texto (UTF-8,
// terminado em NUL; "" = pausa instrumental).
typedef struct { int ms; int off; } LmLinha;

// Tempo por palavra em LRC estendido (<mm:ss.xx>): `linhaOff` liga a LmLinha.off,
// `ini`..`fim` sao deslocamentos em bytes relativos ao inicio do texto da linha.
typedef struct { int ms; int linhaOff; int ini; int fim; } LmPalavra;

typedef struct {
  int sincronizada;   // 1 = LRC com tempos, linhas em ordem de tempo
  int n;
  LmLinha *linhas;
  char *texto;
  LmPalavra *palavras;
  int nPalavras;
} LmLetra;

enum { LML_NADA = 0, LML_BUSCANDO = 1, LML_PRONTA = 2, LML_SEM = 3, LML_ERRO = 4 };

// --- fio da tela --------------------------------------------------------------
// Pede a letra da faixa `id` (em fundo). Repetir com a mesma faixa nao refaz.
// `dur` em segundos (<= 0 desconhecida).
void lmletra_pedir(const char *id, const char *titulo, const char *canal, double dur);
// The same for a video that is not its song: only words of that very length may move with it.
// Others are shown without times (sincronizada 0).
void lmletra_pedir_desta(const char *id, const char *titulo, const char *canal, double dur);
// "Find other lyrics": the next ones LRCLIB has for it; after the last, the first again.
void lmletra_outra(const char *id);
int  lmletra_estado(const char *id);          // LML_*
// A letra pronta de `id`, ou NULL. Vale ate o proximo lmletra_pedir.
const LmLetra *lmletra_de(const char *id);

// --- puro, exposto para teste ------------------------------------------------
// Titulo e artista limpos para a busca. `canal` e o canal do YouTube
// ("Artista - Topic", "ArtistaVEVO"); "Artista - Musica" no titulo separa os dois.
void lmletra_limpar(const char *titulo, const char *canal, char *tit, size_t nTit,
                    char *art, size_t nArt);
// LRC -> linhas em ordem de tempo. [mm:ss], [mm:ss.xx], [mm:ss.xxx] e
// [mm:ss:xx]; varios tempos na mesma linha viram varias linhas; etiquetas
// ([ar:], [ti:], [offset:]...) e linhas sem tempo ficam de fora; o tempo de
// palavra (<mm:ss.xx>) sai do texto. Devolve quantas (0 = nada valido).
int  lmletra_lrc(const char *lrc, LmLinha *out, int max, char *txt, size_t nTxt);
int  lmletra_lrc_palavras(const char *lrc, LmLinha *out, int max, char *txt, size_t nTxt,
                          LmPalavra *pals, int maxPals, int *nPals);
// Letra simples -> linhas (ms -1); linhas vazias seguidas viram uma, as das
// pontas saem.
int  lmletra_simples(const char *s, LmLinha *out, int max, char *txt, size_t nTxt);
// A linha que vale em `ms` (a ultima que ja comecou), -1 antes da primeira.
int  lmletra_linha_em(const LmLinha *l, int n, int ms);
// Codificacao de URL (RFC 3986: so A-Z a-z 0-9 - _ . ~ ficam). Devolve o
// tamanho escrito; corta sem quebrar um %XX.
size_t lmletra_url_cod(const char *s, char *dst, size_t n);
// No array do /api/search, o melhor objeto para a duracao `dur` (com letra;
// sincronizada vale mais; duracao a mais de 20 s fica de fora). NULL nenhum.
// `fim` recebe o fim do objeto.
const char *lmletra_escolher(const char *json, double dur, const char **fim);
// The same, the `pula`-th best, not farther than `folga` seconds (0 = any length). `n` = how many there are.
const char *lmletra_escolher_n(const char *json, double dur, double folga, int pula, const char **fim, int *n);
void lmletra_sem_tempo(LmLetra *l);   // the same words, standing still
// Le um objeto do LRCLIB ([ini, fim)) para `out` (memoria nova; liberar com
// lmletra_liberar). 1 com letra; 0 sem (inclusive "instrumental").
int  lmletra_ler(const char *ini, const char *fim, LmLetra *out);
// O mesmo, so com as fontes permitidas (Ajustes > Fontes de letras).
int  lmletra_ler_fontes(const char *ini, const char *fim, LmLetra *out, int permSinc, int permSimples);
// Legendas WebVTT (as do YouTube) -> linhas com tempo: as tags (<c>, <i>,
// tempos de palavra) e as entidades saem, as linhas de uma fala viram uma, a
// mesma fala repetida em seguida entra uma vez. Devolve quantas.
int  lmletra_vtt(const char *vtt, LmLinha *out, int max, char *txt, size_t nTxt);
int  lmletra_de_vtt(const char *vtt, LmLetra *out);   // 1 com alguma linha
void lmletra_liberar(LmLetra *l);

// --- TRADUCAO DA LETRA (Studio 2, Ajustes > Traduzir letras) -----------------
// As linhas da letra pronta de `id` vao, uma vez por musica, para o
// translate_a/single do Google (publico, sem chave), em fundo, em blocos de ate
// LML_TRAD_BLOCO bytes juntados com "\n". So o texto da letra sai do aparelho:
// nenhum id, conta ou titulo. O registro conta linhas, nunca mostra o texto.
// O resultado fica na memoria (LML_CACHE musicas). Letra que ja esta no idioma
// `tl` fica sem traducao. `tl` = codigo do Google ("en", "pt", "zh-CN"...).
#define LML_TRAD_BLOCO 1800
void lmletra_traduzir_pedir(const char *id, const char *tl);
// A traducao da linha `i` (NULL: sem traducao, ainda chegando, linha vazia ou
// mesmo idioma). Vale ate o proximo lmletra_traduzir_pedir de outra musica.
const char *lmletra_traducao(const char *id, const char *tl, int i);
// Puro: le a resposta (dt=t) para `dst` (os trechos traduzidos juntos) e o
// idioma detectado para `idioma`. 1 com algum texto.
int  lmletra_trad_json(const char *json, char *dst, size_t n, char *idioma, size_t nIdioma);

#endif
