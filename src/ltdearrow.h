// DEARROW no LegacyTube (Ajustes > LegacyTube > "Títulos melhores" e "Capas
// melhores"): o titulo e a capa que a comunidade do DeArrow escolheu para cada
// video (sponsor.ajay.app/api/branding; capa em dearrow-thumb.ajay.app). So o
// id do video sai do aparelho, como no SponsorBlock.
//
// NUNCA SEGURA A TELA: a tela pede (ltda_aplicar) e recebe o que ja esta no
// cache; o que falta entra numa fila curta que UM fio esvazia em fundo, um
// pedido por vez. O cache e uma tabela de 512 por hash do id (esvazia inteira
// quando passa de 3/4; nada e pedido duas vezes antes disso). Sem resposta, com "original" ou com a capa que
// falhou ao baixar, fica o original do YouTube.
#ifndef NV_LTDEARROW_H
#define NV_LTDEARROW_H
#include "legacytube.h"

// Troca titulo/capa dos itens pelo que o DeArrow tem (no cache) e pede os
// que faltam. `titulos` / `capas`: os dois ajustes. Fio da tela.
void ltda_aplicar(LtItem *v, int n, int titulos, int capas);

#endif
