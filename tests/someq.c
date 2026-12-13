// tests/someq.sh: o equalizador do Legacy+, a parte pura (src/someq.c).
#include "../src/someq.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

int main(void) {
  SomEq e, l;
  float b[SEQ_BANDAS + 2];
  int v[SOMV_N], ok;
  char t[400];

  someq_padrao(&e);
  OK(e.ligado && e.preset == SEQ_PLANO && e.limitador && e.uso == SEQ_USO_TODOS && someq_plano(&e), "padrao: ligado, plano, usar em tudo");

  someq_preset(&e, SEQ_GRAVES_P);
  OK(e.banda[0] == 7 && e.banda[3] == 3 && e.banda[9] == 0 && e.graves == 7 && e.agudos == 0, "reforco de graves: a tabela do pedido");
  someq_preset(&e, SEQ_ROCK);
  OK(e.banda[0] == 5 && e.banda[4] == -2 && e.banda[9] == 5 && e.graves == 4 && e.agudos == 4, "rock");
  OK(someq_preset_igual(&e) == SEQ_ROCK, "rock reconhecido pelos valores");
  someq_definir_banda(&e, 4, 3);
  OK(e.preset == SEQ_PERSONALIZADO && e.banda[4] == 3, "mexer numa banda vira Personalizado");
  someq_definir_banda(&e, 4, -2);
  OK(e.preset == SEQ_ROCK, "voltar ao valor da predefinicao a reconhece");
  someq_definir_banda(&e, 2, 40);
  OK(e.banda[2] == SEQ_MAX_DB, "banda presa em +12 dB");

  // A curva: plano = 0 dB em todo lugar; uma banda no centro da o proprio ganho.
  memset(b, 0, sizeof b);
  ok = 1;
  for (double f = 20; f < 20000; f *= 1.5) ok &= fabs(someq_curva_db(b, f, 48000.0)) < 1e-9;
  OK(ok, "curva plana e zero");
  b[5] = 6.0f;
  OK(fabs(someq_curva_db(b, 1000.0, 48000.0) - 6.0) < 0.02, "banda de 1 kHz: +6 dB no centro");
  OK(fabs(someq_curva_db(b, 40.0, 48000.0)) < 0.3, "banda de 1 kHz: quase nada em 40 Hz");
  memset(b, 0, sizeof b);
  b[SEQ_BANDAS] = 9.0f;   // graves
  OK(fabs(someq_curva_db(b, 15.0, 48000.0) - 9.0) < 0.3 && fabs(someq_curva_db(b, 100.0, 48000.0) - 4.5) < 0.2,
     "graves: prateleira cheia embaixo, metade no canto");
  b[SEQ_BANDAS] = 0; b[SEQ_BANDAS + 1] = -6.0f;   // agudos
  OK(fabs(someq_curva_db(b, 23000.0, 48000.0) + 6.0) < 0.4 && fabs(someq_curva_db(b, 200.0, 48000.0)) < 0.1,
     "agudos: prateleira em cima");
  b[SEQ_BANDAS + 1] = 0; b[9] = 12.0f;
  OK(isfinite(someq_curva_db(b, 8000.0, 22050.0)), "16 kHz a 22 kHz de taxa: limitado abaixo de Nyquist");

  // O vetor do Kotlin.
  someq_padrao(&e); someq_preset(&e, SEQ_VOZ); e.preamp = -2;
  someq_vetor(&e, SOM_CTX_MUSICA, 0, 1, 1, v);
  OK(v[SOMV_EQ] == 1 && v[SOMV_PREAMP] == -20 && v[SOMV_BANDA0 + 5] == 40 && v[SOMV_AGUDOS] == 20 &&
     v[SOMV_LIMITADOR] == 1 && v[SOMV_NORMALIZAR] == 1 && v[SOMV_PULAR_SILENCIO] == 1, "vetor: dez avos de dB");
  e.uso = SEQ_USO_MUSICA;
  someq_vetor(&e, SOM_CTX_FILMES, 0, 0, 0, v);
  OK(v[SOMV_EQ] == 0 && v[SOMV_PREAMP] == 0 && v[SOMV_BANDA0 + 5] == 0, "usar em: filmes de fora, nada vai");
  someq_vetor(&e, SOM_CTX_TUBE, 6, 0, 0, v);
  OK(v[SOMV_EQ] == 0 && v[SOMV_REFORCO] == 60, "reforco do LegacyTube vai mesmo sem equalizador");
  e.ligado = 0;
  someq_vetor(&e, SOM_CTX_MUSICA, 0, 0, 0, v);
  OK(v[SOMV_EQ] == 0, "desligado: nada");
  someq_padrao(&e);
  someq_vetor(&e, SOM_CTX_MUSICA, 0, 0, 0, v);
  OK(v[SOMV_EQ] == 0, "plano: o Kotlin fica no atalho");

  // Arquivo: ida e volta.
  someq_padrao(&e); someq_preset(&e, SEQ_POP); e.preamp = -3; e.limitador = 0; e.uso = SEQ_USO_MUSICA | SEQ_USO_FILMES;
  someq_texto(&e, t, sizeof t);
  someq_ler(&l, t);
  OK(!memcmp(&e, &l, sizeof e), "arquivo: ida e volta");
  someq_ler(&l, "preset 3\nbandas 1 2 3\nlixo 9\n");
  OK(l.preset == SEQ_PERSONALIZADO || l.preset == SEQ_PLANO, "arquivo mexido: predefinicao que nao bate sai");
  someq_ler(&l, NULL);
  OK(l.ligado && l.preset == SEQ_PLANO, "sem arquivo: padrao");

  printf(falhas ? "\n%d falha(s)\n" : "\ntudo certo\n", falhas);
  return falhas ? 1 : 0;
}
