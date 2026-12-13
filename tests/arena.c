// Testes unitarios da parte pura da Legacy Arena (src/arena_texto.c).
#include "arena_texto.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void testar_scoreboard(void) {
  static const char json[] =
    "{\"events\":[{"
      "\"id\":\"704123\","
      "\"date\":\"2026-12-13T15:00:00Z\","
      "\"competitions\":[{"
        "\"status\":{\"displayClock\":\"67'\",\"type\":{\"state\":\"in\",\"shortDetail\":\"67'\"}},"
        "\"notes\":[{\"headline\":\"Matchday 21\"}],"
        "\"broadcasts\":[{\"names\":[\"Sky Sports Football\",\"ESPN+\"]}],"
        "\"competitors\":["
          "{\"id\":\"394\",\"homeAway\":\"home\",\"score\":\"2\",\"form\":\"WWDLW\","
           "\"curatedRank\":{\"current\":8},"
           "\"team\":{\"id\":\"394\",\"shortDisplayName\":\"Preston North End\",\"abbreviation\":\"PNE\"}},"
          "{\"id\":\"369\",\"homeAway\":\"away\",\"score\":\"1\",\"form\":\"WWWDW\","
           "\"curatedRank\":{\"current\":3},"
           "\"team\":{\"id\":\"369\",\"shortDisplayName\":\"Middlesbrough\",\"abbreviation\":\"MID\"}}"
        "],"
        "\"details\":[{"
          "\"type\":{\"text\":\"Goal\"},"
          "\"clock\":{\"displayValue\":\"67'\"},"
          "\"team\":{\"id\":\"369\"},"
          "\"athletesInvolved\":[{\"shortName\":\"Engel\"}]"
        "}]"
      "}]"
    "}]}";
  ArJogo v[4];
  int eng2 = ar_liga_por_slug("soccer", "eng.2");
  int n = ar_parse_scoreboard(json, eng2, v, 4);
  assert(eng2 >= 0);
  assert(n == 1);
  assert(!strcmp(v[0].id, "704123"));
  assert(v[0].estado == AR_ST_VIVO);
  assert(!strcmp(v[0].relogio, "67'"));
  assert(!strcmp(v[0].rodada, "Matchday 21"));
  assert(!strcmp(v[0].casa, "Preston North End"));
  assert(!strcmp(v[0].casaSigla, "PNE"));
  assert(!strcmp(v[0].casaPlacar, "2"));
  assert(v[0].casaRank == 8);
  assert(!strcmp(v[0].casaForma, "W W D L W"));
  assert(!strcmp(v[0].fora, "Middlesbrough"));
  assert(!strcmp(v[0].foraSigla, "MID"));
  assert(!strcmp(v[0].foraPlacar, "1"));
  assert(v[0].foraRank == 3);
  assert(strstr(v[0].emissoras, "Sky Sports Football") != NULL);
  assert(strstr(v[0].evento, "Engel") != NULL && strstr(v[0].evento, "MID") != NULL);
  assert(v[0].inicio > 0);
}

static void testar_gol_e_placar(void) {
  ArJogo ant[1], novo[1];
  char buf[16];
  memset(ant, 0, sizeof ant);
  memset(novo, 0, sizeof novo);
  snprintf(ant[0].id, sizeof ant[0].id, "704123");
  ant[0].estado = AR_ST_VIVO;
  snprintf(ant[0].casaPlacar, sizeof ant[0].casaPlacar, "2");
  snprintf(ant[0].foraPlacar, sizeof ant[0].foraPlacar, "1");
  novo[0] = ant[0];
  snprintf(novo[0].foraPlacar, sizeof novo[0].foraPlacar, "2");
  assert(ar_detectar_gol(ant, 1, novo, 1, 50000u) == 1);
  assert(novo[0].placarMudouEm == 50000u);
  assert(novo[0].mudouLado == 2);

  ar_mascarar_placar(0, "2", buf, sizeof buf);
  assert(!strcmp(buf, "2"));
  ar_mascarar_placar(1, "2", buf, sizeof buf);
  assert(!strcmp(buf, "\xe2\x80\xa2"));

  ar_ord_pos(1, buf, sizeof buf); assert(!strcmp(buf, "1st"));
  ar_ord_pos(2, buf, sizeof buf); assert(!strcmp(buf, "2nd"));
  ar_ord_pos(3, buf, sizeof buf); assert(!strcmp(buf, "3rd"));
  ar_ord_pos(8, buf, sizeof buf); assert(!strcmp(buf, "8th"));
  ar_ord_pos(11, buf, sizeof buf); assert(!strcmp(buf, "11th"));
}

static void testar_standings_teams_summary(void) {
  static const char stJson[] =
    "{\"children\":[{\"standings\":{\"entries\":["
      "{\"team\":{\"id\":\"359\",\"shortDisplayName\":\"Arsenal\",\"abbreviation\":\"ARS\"},"
       "\"stats\":[{\"name\":\"rank\",\"value\":1},{\"name\":\"gamesPlayed\",\"value\":16},"
       "{\"name\":\"wins\",\"value\":12},{\"name\":\"ties\",\"value\":3},{\"name\":\"losses\",\"value\":1},"
       "{\"name\":\"pointDifferential\",\"value\":24},{\"name\":\"points\",\"value\":39}]}"
    "]}}]}";
  ArClassif cl[4];
  int nc = ar_parse_standings(stJson, cl, 4);
  assert(nc == 1);
  assert(cl[0].pos == 1 && !strcmp(cl[0].nome, "Arsenal") && cl[0].pontos == 39 && cl[0].saldo == 24);

  static const char tmJson[] =
    "{\"sports\":[{\"leagues\":[{\"teams\":["
      "{\"team\":{\"id\":\"13\",\"shortDisplayName\":\"Lakers\",\"abbreviation\":\"LAL\"}},"
      "{\"team\":{\"id\":\"2\",\"shortDisplayName\":\"Celtics\",\"abbreviation\":\"BOS\"}}"
    "]}]}]}";
  ArTime tm[4];
  int nba = ar_liga_por_slug("basketball", "nba");
  int nt = ar_parse_teams(tmJson, nba, tm, 4);
  assert(nt == 2 && !strcmp(tm[0].sigla, "LAL") && !strcmp(tm[1].nome, "Celtics"));

  static const char sumJson[] =
    "{\"boxscore\":{\"teams\":["
      "{\"statistics\":[{\"label\":\"Possession\",\"displayValue\":\"54%\"},{\"label\":\"Shots\",\"displayValue\":\"11\"}]},"
      "{\"statistics\":[{\"label\":\"Possession\",\"displayValue\":\"46%\"},{\"label\":\"Shots\",\"displayValue\":\"9\"}]}"
    "]},\"keyEvents\":[{\"clock\":{\"displayValue\":\"67'\"},\"shortText\":\"Goal! Engel (Middlesbrough)\"}]}";
  ArResumo res;
  assert(ar_parse_summary(sumJson, "704123", &res) == 1);
  assert(res.nEstat == 2);
  assert(!strcmp(res.estatNome[0], "Possession") && !strcmp(res.estatCasa[0], "54%") && !strcmp(res.estatFora[0], "46%"));
  assert(res.nEventos == 1 && !strcmp(res.eventos[0].minuto, "67'"));
}

static void testar_iptv_match(void) {
  ArJogo j;
  int porEpg = 0;
  const char *nomes[] = { "UK: BBC One", "UK: Sky Sports Football HD", "US: NBA TV" };
  const char *epg1[]  = { "News", "Live Football", "NBA Tonight" };
  const char *epg2[]  = { "News", "Live Football", "Preston North End vs Middlesbrough" };
  memset(&j, 0, sizeof j);
  snprintf(j.casa, sizeof j.casa, "Preston North End");
  snprintf(j.fora, sizeof j.fora, "Middlesbrough");
  snprintf(j.liga, sizeof j.liga, "English Championship");
  snprintf(j.emissoras, sizeof j.emissoras, "Sky Sports Football|Paramount+");

  // Sem EPG com os times: casa pela emissora (Sky Sports Football -> indice 1)
  assert(ar_casar_iptv(&j, nomes, epg1, 3, &porEpg) == 1);
  assert(porEpg == 0);

  // Com ambos os times no EPG: EPG vence a emissora (indice 2)
  assert(ar_casar_iptv(&j, nomes, epg2, 3, &porEpg) == 2);
  assert(porEpg == 1);
}

static void testar_prefs(void) {
  ArSeguido s[2], s2[4];
  ArLembrete l[1], l2[4];
  unsigned char fav[32], fav2[32];
  char *txt;
  memset(s, 0, sizeof s);
  snprintf(s[0].chave, sizeof s[0].chave, "nba:13");
  snprintf(s[0].nome, sizeof s[0].nome, "Lakers");
  snprintf(s[0].sigla, sizeof s[0].sigla, "LAL");
  s[0].ligaIdx = ar_liga_por_slug("basketball", "nba");
  txt = ar_seguidos_texto(s, 1);
  assert(txt != NULL);
  assert(ar_seguidos_ler(txt, s2, 4) == 1);
  assert(!strcmp(s2[0].nome, "Lakers") && !strcmp(s2[0].sigla, "LAL"));
  free(txt);

  memset(fav, 0, sizeof fav);
  fav[0] = 1; fav[ar_liga_por_slug("basketball", "nba")] = 1;
  txt = ar_ligas_fav_texto(fav, ar_ligas_n());
  assert(txt != NULL);
  assert(ar_ligas_fav_ler(txt, fav2, ar_ligas_n()) == 2);
  assert(fav2[0] == 1 && fav2[ar_liga_por_slug("basketball", "nba")] == 1);
  free(txt);

  memset(l, 0, sizeof l);
  snprintf(l[0].chave, sizeof l[0].chave, "704123");
  snprintf(l[0].titulo, sizeof l[0].titulo, "Lakers vs Celtics");
  snprintf(l[0].liga, sizeof l[0].liga, "NBA");
  snprintf(l[0].casa, sizeof l[0].casa, "Lakers");
  snprintf(l[0].fora, sizeof l[0].fora, "Celtics");
  l[0].inicio = 1797200000LL;
  l[0].autoSintonia = 1;
  txt = ar_lembretes_texto(l, 1);
  assert(txt != NULL);
  assert(ar_lembretes_ler(txt, l2, 4) == 1);
  assert(!strcmp(l2[0].chave, "704123") && l2[0].autoSintonia == 1 && l2[0].inicio == 1797200000LL);
  free(txt);
}

int main(void) {
  testar_scoreboard();
  testar_gol_e_placar();
  testar_standings_teams_summary();
  testar_iptv_match();
  testar_prefs();
  printf("arena: ok\n");
  return 0;
}
