// TEXTO LIVRE DO LEGACYTUBE: comentarios, respostas e descricao, numa coluna de
// qualquer largura (a pagina do video e o menu do player).
//
// O txt_bloco_corta para na primeira palavra mais larga que a coluna: um link
// comprido escondia o resto do texto. Aqui a palavra que nao cabe quebra e nada
// se perde, os paragrafos de quem escreveu ficam, e o texto nao passa pelo i18n
// (um comentario pode ser igual a uma chave). As linhas ficam guardadas: medir
// palavra por palavra a cada quadro, com o video tocando, pesa na TV fraca.
#ifndef NV_LTTEXTO_H
#define NV_LTTEXTO_H
#include "text.h"

#define LTTX_LINHAS 400   // o maximo de linhas de um texto

// Desenha ate `max` linhas (a ultima com "…" quando ha mais) e devolve a altura;
// a = 0 so mede.
float lttexto(TxtEstilo est, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int max);
// Quantas linhas o texto pede nesta largura.
int   lttexto_linhas(TxtEstilo est, const char *s, float w);
// A linha `i` dessa mesma quebra, para quem centra linha por linha (a legenda na
// caixa do video). Devolve o tamanho (0 = em branco ou nao existe).
int   lttexto_linha(TxtEstilo est, const char *s, float w, int i, char *dst, size_t n);
// So o que passa nesta faixa (y, na camada de agora) e desenhado: quem rola uma
// lista poe a dela antes de desenhar.
void  lttexto_faixa(float y0, float y1);

#endif
