// LEGACYTUBE: PULAR E LIMPAR, FEED E ABAS (Nuvio Legacy+, passo 3). A parte
// PURA (sem rede, sem tela), testada em tests/ltfiltro.c:
//
//  - SPONSORBLOCK: as categorias que a pessoa escolhe pular (Ajustes >
//    LegacyTube > "Pulos do SponsorBlock"), a cor de cada uma na barra e o
//    pedido ao /api/skipSegments. O valor gravado e a DIFERENCA para o padrao
//    (0 = Patrocinio, Autopromocao, Pedido de inscricao, Musica fora do tema e
//    o Destaque), entao quem nunca mexeu fica com o de sempre.
//  - FEED: esconder Shorts, videos ja vistos, titulos com palavras escondidas
//    e canais bloqueados. Barato: a tela filtra a cada copia (300 ms) no
//    maximo umas 150 entradas, com o titulo em minusculas uma vez por item.
//  - ABAS: a ordem e quais aparecem, num texto curto ("isvmgnehb"; letra
//    MAIUSCULA = escondida). O Inicio nunca some.
//  - DEARROW: titulos e capas da comunidade (sponsor.ajay.app/api/branding).
#ifndef NV_LTFILTRO_H
#define NV_LTFILTRO_H
#include <stddef.h>
#include "legacytube.h"
#include "ltbib.h"

// --- SponsorBlock -----------------------------------------------------------
enum { LTF_SB_SPONSOR = 0, LTF_SB_SELFPROMO, LTF_SB_INTERACTION, LTF_SB_INTRO, LTF_SB_OUTRO,
       LTF_SB_PREVIEW, LTF_SB_MUSIC_OFFTOPIC, LTF_SB_FILLER, LTF_SB_HIGHLIGHT, LTF_SB_N };
#define LTF_SB_PADRAO ((1 << LTF_SB_SPONSOR) | (1 << LTF_SB_SELFPROMO) | (1 << LTF_SB_INTERACTION) | \
                       (1 << LTF_SB_MUSIC_OFFTOPIC) | (1 << LTF_SB_HIGHLIGHT))
#define LTF_SB_TODAS ((1 << LTF_SB_N) - 1)
// O nome da categoria na API ("sponsor", "poi_highlight"...).
const char *ltf_sb_api(int i);
// O nome na tela, em portugues (quem desenha passa por i18n).
const char *ltf_sb_nome(int i);
// "Patrocínio pulado" etc., em portugues (i18n de quem chama).
const char *ltf_sb_pulado(int i);
// A cor oficial do SponsorBlock, 0xRRGGBB.
unsigned ltf_sb_cor(int i);
// O indice de "sponsor"/"poi_highlight"/..., ou -1.
int ltf_sb_indice(const char *api);
// O valor gravado (diferenca para o padrao) -> mascara das categorias ligadas.
int ltf_sb_mascara(int gravado);
// A mascara -> o valor a gravar.
int ltf_sb_gravado(int mascara);
// A URL do /api/skipSegments com as categorias ligadas (e "poi" quando o
// Destaque esta ligado). 0 quando nenhuma esta ligada (nada a pedir).
int ltf_sb_url(int mascara, const char *id, char *dst, size_t n);

// --- feed ---------------------------------------------------------------------
typedef struct {
  int semShorts, semVistos;
  const LtBib *bib;   // palavras, canais bloqueados e o historico (vistos)
} LtfFiltro;
// Short: veio marcado do Kotlin (url /shorts/) ou tem ate 60 s.
int ltf_eh_short(const LtItem *it);
// Ja visto: passou de 90% ou faltam menos de 30 s (o fim e "assistido").
int ltf_visto(double pos, double dur);
// Minusculas "de tela" (ASCII e Latin-1 em UTF-8; o resto fica como esta).
void ltf_minusculas(const char *s, char *d, size_t n);
// `tituloMin` (ja em minusculas) tem a palavra (comparada em minusculas)?
int ltf_palavra_casa(const char *tituloMin, const char *palavra);
// O item passa nos filtros? (1 = mostrar)
int ltf_passa(const LtfFiltro *f, const LtItem *it);
// Compacta `v` com os que passam. Devolve quantos ficaram.
int ltf_filtrar(const LtfFiltro *f, LtItem *v, int n);
// Igual, mas leva junto um vetor paralelo de floats (o progresso de cada cartao).
int ltf_filtrar_par(const LtfFiltro *f, LtItem *v, float *par, int n);

// --- abas -----------------------------------------------------------------------
// Letras: i Inicio, s Inscricoes, v Ao vivo, m Musica, g Jogos, n Noticias,
// e Esportes, h Shorts, b Biblioteca. Maiuscula = escondida.
#define LTF_ABAS_PADRAO "isvmgnehb"
#define LTF_ABAS_N 9
// Normaliza (`in` NULL/"" = padrao): cada aba uma vez, letras desconhecidas
// fora, as que faltam (aba nova numa versao nova) no fim, visiveis; o Inicio
// sempre visivel. `out` com pelo menos LTF_ABAS_N + 1.
void ltf_abas_normalizar(const char *in, char *out, size_t n);
// As letras visiveis, na ordem (minusculas). Devolve quantas.
int  ltf_abas_visiveis(const char *cfg, char *letras, int max);
// Move a aba da posicao `de` para `para` (cfg normalizada).
void ltf_abas_mover(char *cfg, int de, int para);
// Mostra/esconde a aba da posicao `i` (o Inicio nao esconde). 1 se mudou.
int  ltf_abas_alternar(char *cfg, int i);
// Quantas estao visiveis.
int  ltf_abas_n_visiveis(const char *cfg);
// O nome (portugues; i18n de quem desenha) e o icone de uma letra de aba.
const char *ltf_aba_nome(char letra);
const char *ltf_aba_icone(char letra);

// --- DeArrow ----------------------------------------------------------------------
// Resposta do /api/branding: o titulo da comunidade (sem as marcas '>' de "nao
// formatar") e o instante da capa. 0 = nada a trocar (o original vale). Bits:
// 1 = titulo em `titulo`, 2 = capa em `*tempo`.
int ltf_dearrow_ler(const char *json, char *titulo, size_t n, double *tempo);
// A URL da capa do DeArrow para o instante.
void ltf_dearrow_capa_url(const char *id, double tempo, char *dst, size_t n);

#endif
