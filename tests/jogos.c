// tests/jogos.sh: a parte pura dos Jogos (src/jogos_texto.c) — titulo de canal,
// lados do confronto, o mesmo jogo em addons diferentes, hora do HighFly.
// Os titulos sao reais (Nuvio Live Sports, HighFly, StremVerse, 10/12/2026).
#include "../src/jogos.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

static int mesmo(const char *t1, const char *t2) {
  char a1[96], b1[96], a2[96], b2[96];
  if (!jogos_lados(t1, a1, b1, sizeof a1) || !jogos_lados(t2, a2, b2, sizeof a2)) return -1;
  return jogos_mesmo(a1, b1, a2, b2);
}

int main(void) {
  char n[200], a[96], b[96];
  jogos_normalizar("\xf0\x9f\x94\xb4 LIVE: Fenerbah\xc3\xa7" "e vs. BC \xc5\xbd" "algiris", n, sizeof n);
  OK(!strcmp(n, "live fenerbahce vs bc zalgiris"), "normalizar: emoji, acento, pontuacao");

  OK(jogos_eh_canal("\xf0\x9f\x93\xba Sky Sports F1"), "canal: TV emoji");
  OK(jogos_eh_canal("CA : TSN 1") && jogos_eh_canal("(4K) : SKY SPORTS MAIN EVENT"), "canal: prefixo de pais e de qualidade");
  OK(!jogos_eh_canal("BYU vs Utah State") && !jogos_eh_canal("UFC 310: Pantoja vs Asakura"), "jogo nao e canal");

  OK(jogos_lados("\xf0\x9f\x94\xb4 LIVE: Utah State vs BYU", a, b, sizeof a) && !strcmp(a, "utah state") && !strcmp(b, "byu"),
     "lados: prefixo LIVE");
  OK(jogos_lados("Australia Cricket vs New Zealand Cricket - Day 2", a, b, sizeof a) && !strcmp(b, "new zealand cricket"),
     "lados: sem o ' - Day 2'");
  OK(jogos_lados("Celtics @ Lakers", a, b, sizeof a) && !strcmp(a, "celtics") && !strcmp(b, "lakers"), "lados: arroba");
  OK(!jogos_lados("\xf0\x9f\x94\xb4 LIVE: New Zealand vs s (1st T20I)", a, b, sizeof a), "lados: lado vazio recusa");
  OK(!jogos_lados("\xf0\x9f\x94\xb4 LIVE: NFL Network", a, b, sizeof a), "lados: sem vs nao e confronto");

  OK(mesmo("BYU vs Utah State", "\xf0\x9f\x94\xb4 LIVE: Utah State vs BYU") == 1, "mesmo jogo, ordem trocada");
  OK(mesmo("Fenerbah\xc3\xa7" "e Basketbol vs Anadolu Efes SK", "\xe2\x8f\xb1\xef\xb8\x8f Fenerbahce vs Anadolu Efes") == 1,
     "mesmo jogo, nome longo e curto");
  OK(mesmo("Charlotte Hornets vs New York Knicks", "New York Knicks vs. Charlotte Hornets") == 1, "NBA de dois addons");
  OK(mesmo("Los Angeles Lakers vs New York Knicks", "Los Angeles Kings vs New York Rangers") == 0,
     "cidades iguais nao juntam times diferentes");
  OK(mesmo("South Africa W vs India W", "South Africa vs India") == 0, "feminino nao casa com masculino");
  OK(mesmo("South Africa Women vs India Women", "South Africa W vs India W") == 1, "W e Women sao o mesmo");
  OK(mesmo("New York City FC vs Orlando City", "Orlando City vs New York City FC") == 1, "lado so com palavras comuns");

  OK(jogos_hora_utc("10 Dec 2026 \xc2\xb7 02:30 UTC") == 1796869800, "hora do HighFly em UTC");
  OK(jogos_hora_utc("LIVE") == 0 && jogos_hora_utc(NULL) == 0, "hora ausente");

  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
