// tests/linksordem.sh: o que vai para "Outros canais" no painel de links de um
// jogo (jogos_link_outro) e o que nem e link (jogos_link_aviso). Os textos sao
// os do log da TCL (Nuvio Live Sports / Sports Streams, NBA Denver x Atlanta).
#include "../src/jogos.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

int main(void) {
  const char *nba = "Denver Nuggets vs Atlanta Hawks";
  // Feeds genericos de outro esporte num jogo da NBA.
  OK(jogos_link_outro("Direct Stream\nKaizu | Soccer PPV 36 \xc2\xb7 NL \xc2\xb7 Next \xc2\xb7 Feed 1", JG_ESP_BASQUETE, nba),
     "soccer num jogo de basquete vai para Outros canais");
  OK(jogos_link_outro("Direct Stream\nKaizu | Soccer PPV 34 \xc2\xb7 CA \xc2\xb7 Ended \xc2\xb7 Feed 1", JG_ESP_BASQUETE, nba),
     "soccer encerrado vai para Outros canais");
  OK(jogos_link_outro("Futbol en vivo HD", JG_ESP_BASQUETE, nba), "futbol num jogo de basquete");
  // Os do proprio jogo ficam.
  OK(!jogos_link_outro("HD \xc2\xb7 English\nDenver Nuggets vs Atlanta Hawks", JG_ESP_BASQUETE, nba), "o link do jogo fica");
  OK(!jogos_link_outro("NBA League Pass 1080p", JG_ESP_BASQUETE, nba), "NBA num jogo da NBA fica");
  OK(!jogos_link_outro("NBA TV | Soccer channel", JG_ESP_BASQUETE, nba), "nomeia o esporte do jogo: fica");
  OK(!jogos_link_outro("Feed 2 \xc2\xb7 720p", JG_ESP_BASQUETE, nba), "sem esporte nenhum fica");
  // Basquete num jogo de futebol.
  OK(jogos_link_outro("NBA PPV 12", JG_ESP_FUTEBOL, "Arsenal vs Chelsea"), "NBA num jogo de futebol");
  OK(jogos_link_outro("Basketball Feed 3", JG_ESP_FUTEBOL, "Arsenal vs Chelsea"), "basketball num jogo de futebol");
  OK(!jogos_link_outro("Premier League \xc2\xb7 Sky Sports 1080p", JG_ESP_FUTEBOL, "Arsenal vs Chelsea"), "Premier League fica");
  // Football na NFL e o proprio esporte.
  OK(!jogos_link_outro("Sunday Night Football HD", JG_ESP_AMERICANO, "Chiefs vs Bills"), "football num jogo da NFL fica");
  OK(jogos_link_outro("Soccer PPV 2", JG_ESP_AMERICANO, "Chiefs vs Bills"), "soccer num jogo da NFL sai");
  // A palavra que esta no nome do jogo nao conta ("Racing" e time).
  OK(!jogos_link_outro("Inter Miami MLS HD", JG_ESP_FUTEBOL, "Inter Miami vs LA Galaxy"), "MLS num jogo da MLS fica");
  OK(!jogos_link_outro("Racing Club vs Boca HD", JG_ESP_FUTEBOL, "Racing Club vs Boca Juniors"), "racing nao e automobilismo");
  // Esporte desconhecido: so o Ended vale.
  OK(jogos_link_outro("Feed 1 \xc2\xb7 Ended", JG_ESP_OUTRO, "A vs B"), "ended sem esporte");
  OK(!jogos_link_outro("Soccer PPV 1", JG_ESP_OUTRO, "A vs B"), "esporte desconhecido nao separa");
  OK(!jogos_link_outro("Weekend Feed", JG_ESP_BASQUETE, nba), "'ended' so como palavra inteira");
  OK(!jogos_link_outro(NULL, JG_ESP_BASQUETE, NULL), "texto nulo");

  // Avisos do addon nao sao link.
  OK(jogos_link_aviso("Sports Streams", "Tip: Use an external player\nIf streams are not working, try VLC"), "Tip: na descricao");
  OK(jogos_link_aviso("\xf0\x9f\x92\xa1 Tip : use an external player", ""), "Tip com emoji e espaco");
  OK(jogos_link_aviso("NOTE: streams start at kickoff", NULL), "Note:");
  OK(!jogos_link_aviso("Tipico TV", "HD"), "Tipico nao e aviso");
  OK(!jogos_link_aviso("Direct Stream", "Kaizu | Soccer PPV 36"), "link comum nao e aviso");
  OK(!jogos_link_aviso(NULL, NULL), "nulos");

  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
