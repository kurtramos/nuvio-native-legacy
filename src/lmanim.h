// O MOVIMENTO PROPRIO DA LEGACYMUSIC (lmusicaui.c), so o que e de musica (as
// curvas de entrada sao as do app, revela.h): contas puras, sem GL e sem
// estado, para a tela pedir a cada quadro e os testes (tests/lmanim.c)
// conferirem sozinhas. Nada aqui aloca.
//
//   lmanim_onda      0..1..0 suave, para as derivas lentas (luz, bolhas);
//   lmanim_respira   o "respirar" da capa no Tocando agora (2,4 s por ciclo);
//   lmanim_eq        a altura de cada barra do equalizador animado;
//   lmanim_cores     as tres cores dominantes da capa (a partir dos 16x16
//                    de tex_cores), uma vez por faixa — as bolhas do fundo.
//
// A cor propria da LegacyMusic e o rosa LM_ROSA (#FF4F7B): o resto (fundo
// azul-marinho, vidro, pilulas, anel branco do foco) e o desenho do app.
#ifndef NV_LMANIM_H
#define NV_LMANIM_H

#define LM_ROSA_R 1.000f
#define LM_ROSA_G 0.310f
#define LM_ROSA_B 0.482f

typedef struct { float r, g, b; } LmCor;

// Ida e volta suave de `periodo` segundos: 0 em t = 0, 1 na metade.
float lmanim_onda(double t, float periodo);
// 0..1: o quanto a capa esta "cheia" no ciclo de 2,4 s.
float lmanim_respira(double t);
// Altura (fracao 0,3..1) da barra `i` do equalizador no instante `t` (s).
// `energia` 0..1: 0 = barras paradas no minimo (pausa), 1 = tocando.
float lmanim_eq(double t, int i, float energia);
// As tres cores da capa para as bolhas, a partir de 16x16 RGBA (tex_cores):
// a mais forte primeiro, as outras de matiz distinto quando a capa tem; numa
// capa cinza, o rosa da LegacyMusic e o azul-marinho completam. Ja saem
// claras e saturadas o bastante para a luz (o veu escuro vem por cima).
void lmanim_cores(const unsigned char *px16, LmCor out[3]);

#endif
