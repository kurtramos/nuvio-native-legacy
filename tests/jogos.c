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

  // Links: todos os de cada addon, na ordem dos addons e depois na do addon,
  // repetido so por URL identica, com teto por addon e no todo.
  { JgRef r[] = {
      { 2, 7, 0, "https://c/1.m3u8" },        // addon 2 chegou primeiro
      { 0, 3, 1, "https://a/hd.m3u8" },
      { 0, 3, 0, "https://a/sd.m3u8" },
      { 0, 5, 0, "https://a/outro-evento.m3u8" }, // segunda entrada do mesmo addon
      { 1, 4, 0, "https://a/hd.m3u8" },       // mesma URL em outro addon: sai
      { 1, 4, 1, "https://b/2.m3u8" },
      { 1, 4, 2, "" },                         // sem URL: sai
    };
    int k = jogos_links_ordem(r, 7, 60, 24);
    OK(k == 5, "links: todos menos o repetido e o vazio");
    OK(k == 5 && r[0].entrada == 3 && r[0].pos == 0 && r[1].pos == 1 && r[2].entrada == 5 &&
       !strcmp(r[3].url, "https://b/2.m3u8") && r[4].ordemAddon == 2,
       "links: ordem do addon, da entrada e da resposta");
  }
  { JgRef r[40];
    char u[40][24];
    memset(r, 0, sizeof r);   // rotulo/descricao NULL: so a URL decide (sem isso, lixo = segfault)
    for (int i = 0; i < 40; i++) {
      snprintf(u[i], sizeof u[i], "https://x/%d", i);
      r[i].ordemAddon = i < 30 ? 0 : 1; r[i].entrada = i < 30 ? 0 : 1; r[i].pos = i; r[i].url = u[i];
    }
    OK(jogos_links_ordem(r, 40, 60, 24) == 34 && r[23].pos == 23 && r[24].ordemAddon == 1,
       "links: teto por addon");
    for (int i = 0; i < 40; i++) {
      r[i].ordemAddon = i; r[i].entrada = i; r[i].pos = 0; r[i].url = u[i];
    }
    OK(jogos_links_ordem(r, 40, 12, 24) == 12 && r[11].ordemAddon == 11, "links: teto total");
  }
  OK(jogos_nao_e_link("\xe2\x9d\xa4\xef\xb8\x8f Support Us on Ko-fi") && jogos_nao_e_link("Donate") &&
     !jogos_nao_e_link("HD English") && !jogos_nao_e_link(NULL), "links: doacao nao e link");
  { char l1[160], l2[200];
    jogos_link_texto("Nuvio\n720p", "English feed\nServer 2", "Nuvio Live Sports", l1, sizeof l1, l2, sizeof l2);
    OK(!strcmp(l1, "Nuvio \xc2\xb7 720p \xc2\xb7 English feed") && !strcmp(l2, "Server 2"), "links: name e title do addon");
    jogos_link_texto("HighFly", "HD \xc2\xb7 Spanish\nHD \xc2\xb7 Spanish\n\nmirror 3", "HighFly", l1, sizeof l1, l2, sizeof l2);
    OK(!strcmp(l1, "HD \xc2\xb7 Spanish") && !strcmp(l2, "mirror 3"), "links: sem o nome do addon nem repetido");
    jogos_link_texto("", "", "StremVerse", l1, sizeof l1, l2, sizeof l2);
    OK(!strcmp(l1, "StremVerse") && !l2[0], "links: sem texto fica o addon");
    jogos_link_texto("Fenerbah\xc3\xa7" "e", "", "X", l1, 10, l2, sizeof l2);
    OK(!strcmp(l1, "Fenerbah"), "links: corte sem partir letra");
  }

  // Esporte pelo que o addon escreveu (catalogo, liga, titulo).
  OK(jogos_esporte("NBA Celtics vs Lakers") == JG_ESP_BASQUETE &&
     jogos_esporte("Fenerbah\xc3\xa7" "e Basketbol vs Anadolu Efes SK") == JG_ESP_BASQUETE, "esporte: basquete");
  OK(jogos_esporte("Premier League Arsenal vs Chelsea") == JG_ESP_FUTEBOL &&
     jogos_esporte("live_football Football") == JG_ESP_FUTEBOL, "esporte: futebol");
  OK(jogos_esporte("NFL Chiefs vs Bills") == JG_ESP_AMERICANO &&
     jogos_esporte("American Football: Chiefs vs Bills") == JG_ESP_AMERICANO, "esporte: americano antes de football");
  OK(jogos_esporte("UFC Fight Night: Pantoja vs Asakura") == JG_ESP_LUTA, "esporte: luta");
  OK(jogos_esporte("Formula 1 Abu Dhabi Grand Prix") == JG_ESP_MOTOR, "esporte: automobilismo");
  OK(jogos_esporte("Australia vs New Zealand (1st T20I)") == JG_ESP_CRIQUETE, "esporte: criquete");
  OK(jogos_esporte("Utah State vs BYU") == JG_ESP_OUTRO && jogos_esporte(NULL) == JG_ESP_OUTRO,
     "esporte: nada diz, outro");
  OK(jogos_esporte("Basketballer vs Footballer") == JG_ESP_OUTRO, "esporte: so palavra inteira");

  // Liga e estado da descricao (Nuvio Live Sports, TV 12/12: "English
  // Championship Category: FOOTBALL Status: L · Football" na tela).
  { char liga[64], st[64], chip[24];
    int n = jogos_liga_limpar("League: English Championship Category: FOOTBALL Status: LIVE", liga, sizeof liga, st, sizeof st);
    OK(n == 3 && !strcmp(liga, "English Championship") && !strcmp(st, "LIVE"), "liga: rotulos na mesma linha");
    jogos_liga_limpar("English Championship Category: FOOTBALL Status: L", liga, sizeof liga, st, sizeof st);
    OK(!strcmp(liga, "English Championship") && !strcmp(st, "L"), "liga: sem League:, status cortado");
    jogos_liga_limpar("NBA category: basketball status: Kickoff 19:30", liga, sizeof liga, st, sizeof st);
    OK(!strcmp(liga, "NBA") && !strcmp(st, "Kickoff 19:30"), "liga: sem caixa");
    jogos_liga_limpar("Status: LIVE 67'\nCategory: FOOTBALL\nLeague: Turkish S\xc3\xbcper Lig", liga, sizeof liga, st, sizeof st);
    OK(!strcmp(liga, "Turkish S\xc3\xbcper Lig") && !strcmp(st, "LIVE 67'"), "liga: um rotulo por linha, outra ordem");
    jogos_liga_limpar("English Championship Categ", liga, sizeof liga, st, sizeof st);
    OK(!strcmp(liga, "English Championship") && !st[0], "liga: rotulo cortado no fim sai");
    jogos_liga_limpar("Premier League", liga, sizeof liga, st, sizeof st);
    OK(!strcmp(liga, "Premier League"), "liga: texto limpo fica");
    OK(jogos_liga_limpar("Watch it live\nin HD", liga, sizeof liga, st, sizeof st) == 0 && !liga[0],
       "liga: descricao sem rotulo nao vira liga");
    jogos_liga_limpar("League: NBA \xc2\xb7 Status: Q3 4:12", liga, sizeof liga, st, sizeof st);
    OK(!strcmp(liga, "NBA") && !strcmp(st, "Q3 4:12"), "liga: separador no meio");
    jogos_liga_limpar("League: Football League One Category: Soccer", liga, sizeof liga, st, sizeof st);
    OK(!strcmp(liga, "Football League One"), "liga: League no meio do nome nao corta");

    OK(jogos_status("LIVE", chip, sizeof chip) == JG_ST_VIVO && !chip[0], "status: LIVE");
    OK(jogos_status("L", chip, sizeof chip) == JG_ST_VIVO, "status: LIVE cortado");
    OK(jogos_status("LIVE 67'", chip, sizeof chip) == JG_ST_VIVO && !strcmp(chip, "67'"), "status: LIVE com minuto");
    OK(jogos_status("Live - Q3 4:12", chip, sizeof chip) == JG_ST_VIVO && !strcmp(chip, "Q3 4:12"), "status: LIVE com quarto");
    OK(jogos_status("45+2'", chip, sizeof chip) == JG_ST_VIVO && !strcmp(chip, "45+2'"), "status: so o minuto");
    OK(jogos_status("HT", chip, sizeof chip) == JG_ST_VIVO && !strcmp(chip, "HT"), "status: intervalo");
    OK(jogos_status("Kickoff 19:30", chip, sizeof chip) == JG_ST_INICIO && !strcmp(chip, "19:30"), "status: kickoff com hora");
    OK(jogos_status("Kickoff...", chip, sizeof chip) == JG_ST_INICIO && !chip[0], "status: kickoff cortado");
    OK(jogos_status("Kick-off at 20:00 UTC", chip, sizeof chip) == JG_ST_INICIO && !strcmp(chip, "20:00 UTC"), "status: kick-off at");
    OK(jogos_status("FT", chip, sizeof chip) == JG_ST_FIM && jogos_status("Finished", chip, sizeof chip) == JG_ST_FIM,
       "status: encerrado");
    OK(jogos_status("", chip, sizeof chip) == JG_ST_NADA && jogos_status("Lorem", chip, sizeof chip) == JG_ST_NADA &&
       jogos_status(NULL, chip, sizeof chip) == JG_ST_NADA, "status: desconhecido nao vira selo");
    OK(jogos_status("Livestream", chip, sizeof chip) == JG_ST_NADA, "status: so palavra inteira");
  }
  // Escudos: iniciais e cor estavel.
  { char ini[8];
    jogos_iniciais("Preston North End", ini, sizeof ini); OK(!strcmp(ini, "PNE"), "iniciais: tres palavras");
    jogos_iniciais("Middlesbrough", ini, sizeof ini); OK(!strcmp(ini, "MID"), "iniciais: uma palavra");
    jogos_iniciais("Charlotte Hornets", ini, sizeof ini); OK(!strcmp(ini, "CHA"), "iniciais: duas palavras");
    jogos_iniciais("G\xc3\xb6ztepe", ini, sizeof ini); OK(!strcmp(ini, "GOZ"), "iniciais: sem acento");
    jogos_iniciais("FC Porto", ini, sizeof ini); OK(!strcmp(ini, "POR"), "iniciais: FC nao conta");
    jogos_iniciais("AC", ini, sizeof ini); OK(!strcmp(ini, "AC"), "iniciais: so palavra que nao conta");
    jogos_iniciais("", ini, sizeof ini); OK(!strcmp(ini, "?"), "iniciais: vazio");
    OK(jogos_hash_nome("G\xc3\xb6ztepe") == jogos_hash_nome("goztepe") &&
       jogos_hash_nome("Lakers") != jogos_hash_nome("Celtics"), "hash do escudo");
  }
  // Repetidos: mesma URL, ou mesmo addon + nome + primeira linha + qualidade.
  { JgRef r[] = {
      { 0, 3, 0, "https://p/a?t=1", "PenguPlay 4K", "EFL feed\nserver 1", 2160 },
      { 0, 5, 0, "https://p/a?t=2", "PenguPlay 4K", "EFL feed\nserver 2", 2160 },  // a mesma, outra entrada
      { 0, 5, 1, "https://p/b?t=2", "PenguPlay 4K", "EFL feed", 1080 },            // outra qualidade: fica
      { 1, 4, 0, "https://s/a", "PenguPlay 4K", "EFL feed", 2160 },                // outro addon: fica
      { 0, 3, 1, "https://p/c", "", "", 0 },
      { 0, 5, 2, "https://p/d", "", "", 0 },                                       // sem texto: so a URL decide
    };
    int k = jogos_links_ordem(r, 6, 60, 24);
    OK(k == 5, "links: mesmo nome e qualidade no mesmo addon juntam");
    OK(k == 5 && r[0].entrada == 3 && r[0].pos == 0 && !strcmp(r[1].url, "https://p/c") &&
       !strcmp(r[2].url, "https://p/b?t=2"), "links: fica o primeiro, ordem mantida");
  }

  // Link de outro jogo (TCL, 22/12/2026): "Next | Knicks vs. Cavaliers" no Hornets x 76ers.
  { const char *jg = "Charlotte Hornets vs Philadelphia 76ers";
    OK(jogos_link_outro("Leaf (Strong)\nNext | Knicks vs. Cavaliers... 1920x1080", JG_ESP_BASQUETE, jg),
       "outro jogo: nenhum lado do vs no nome do jogo");
    OK(!jogos_link_outro("Kaizu | 7:00 | Charlotte Hornets vs...", JG_ESP_BASQUETE, jg),
       "outro jogo: um lado bate, fica");
    OK(!jogos_link_outro("Leaf (Strong)\nNBA: PHILADELPHIA 76ERS HD 1920x1080", JG_ESP_BASQUETE, jg),
       "outro jogo: sem vs, fica");
    OK(!jogos_link_outro("76ers vs Hornets HD", JG_ESP_BASQUETE, jg), "outro jogo: lados trocados, fica");
    OK(!jogos_link_outro("CHA vs PHI", JG_ESP_BASQUETE, jg), "outro jogo: sigla nao julga");
    OK(!jogos_link_outro("Next vs Live", JG_ESP_BASQUETE, jg), "outro jogo: enfeite nao julga");
    OK(!jogos_link_outro("Knicks vs Cavaliers", JG_ESP_BASQUETE, "NBA TV"), "outro jogo: jogo sem vs, fica");
    OK(jogos_link_outro("Knicks vs Cavaliers \xc2\xb7 Feed 1\nHornets 76ers replay", JG_ESP_BASQUETE, jg),
       "outro jogo: so as palavras coladas no vs julgam");
  }

  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
