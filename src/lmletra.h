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
// Fio da tela: lmletra_pedir / lmletra_estado / lmletra_de. A rede tem fio
// proprio. O resto (puro, testado em tests/lmletra.c) nao toca em rede nem GL.
#ifndef NV_LMLETRA_H
#define NV_LMLETRA_H
#include <stddef.h>

#define LML_CACHE 6
#define LML_MAX_LINHAS 400

// Uma linha: `ms` e o instante em que ela comeca (letra sincronizada) ou -1
// (letra simples); `off` e o comeco do texto dela em LmLetra.texto (UTF-8,
// terminado em NUL; "" = pausa instrumental).
typedef struct { int ms; int off; } LmLinha;

typedef struct {
  int sincronizada;   // 1 = LRC com tempos, linhas em ordem de tempo
  int n;
  LmLinha *linhas;
  char *texto;
} LmLetra;

enum { LML_NADA = 0, LML_BUSCANDO = 1, LML_PRONTA = 2, LML_SEM = 3, LML_ERRO = 4 };

// --- fio da tela --------------------------------------------------------------
// Pede a letra da faixa `id` (em fundo). Repetir com a mesma faixa nao refaz.
// `dur` em segundos (<= 0 desconhecida).
void lmletra_pedir(const char *id, const char *titulo, const char *canal, double dur);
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
// Le um objeto do LRCLIB ([ini, fim)) para `out` (memoria nova; liberar com
// lmletra_liberar). 1 com letra; 0 sem (inclusive "instrumental").
int  lmletra_ler(const char *ini, const char *fim, LmLetra *out);
void lmletra_liberar(LmLetra *l);

#endif
