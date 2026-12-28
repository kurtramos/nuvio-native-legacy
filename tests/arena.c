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
        "\"venue\":{\"fullName\":\"Deepdale\"},"
        "\"status\":{\"displayClock\":\"67'\",\"type\":{\"state\":\"in\",\"shortDetail\":\"67'\"}},"
        "\"notes\":[{\"headline\":\"Matchday 21\"}],"
        "\"broadcasts\":[{\"names\":[\"Sky Sports Football\",\"ESPN+\"]}],"
        "\"competitors\":["
          "{\"id\":\"394\",\"homeAway\":\"home\",\"score\":\"2\",\"form\":\"WWDLW\","
           "\"curatedRank\":{\"current\":8},"
           "\"team\":{\"id\":\"394\",\"shortDisplayName\":\"Preston North End\",\"abbreviation\":\"PNE\",\"color\":\"001D58\",\"logo\":\"https://a.espncdn.com/i/teamlogos/soccer/500/394.png\"}},"
          "{\"id\":\"369\",\"homeAway\":\"away\",\"score\":\"1\",\"form\":\"WWWDW\","
           "\"curatedRank\":{\"current\":3},"
           "\"team\":{\"id\":\"369\",\"shortDisplayName\":\"Middlesbrough\",\"abbreviation\":\"MID\",\"color\":\"E11B22\",\"logo\":\"https://a.espncdn.com/i/teamlogos/soccer/500/369.png\"}}"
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
  assert(!strcmp(v[0].estadio, "Deepdale"));
  assert(!strcmp(v[0].casa, "Preston North End"));
  assert(!strcmp(v[0].casaSigla, "PNE"));
  assert(!strcmp(v[0].casaCor, "001D58"));
  assert(strstr(v[0].casaLogo, "394.png") != NULL);
  assert(!strcmp(v[0].casaPlacar, "2"));
  assert(v[0].casaRank == 8);
  assert(!strcmp(v[0].casaForma, "W W D L W"));
  assert(!strcmp(v[0].fora, "Middlesbrough"));
  assert(!strcmp(v[0].foraSigla, "MID"));
  assert(!strcmp(v[0].foraCor, "E11B22"));
  assert(strstr(v[0].foraLogo, "369.png") != NULL);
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

  // Sem sufixo de idioma.
  ar_ord_pos(1, buf, sizeof buf); assert(!strcmp(buf, "#1"));
  ar_ord_pos(8, buf, sizeof buf); assert(!strcmp(buf, "#8"));
  ar_ord_pos(0, buf, sizeof buf); assert(!strcmp(buf, ""));

  // O destaque dourado continua entre duas leituras sem gol (ate 4,5 s).
  {
    ArJogo a2[1], n2[1];
    a2[0] = novo[0];
    n2[0] = novo[0];
    n2[0].placarMudouEm = 0; n2[0].mudouLado = 0;
    assert(ar_detectar_gol(a2, 1, n2, 1, 52000u) == 0);
    assert(n2[0].placarMudouEm == 50000u && n2[0].mudouLado == 2);
    n2[0].placarMudouEm = 0; n2[0].mudouLado = 0;
    assert(ar_detectar_gol(a2, 1, n2, 1, 56000u) == 0);
    assert(n2[0].placarMudouEm == 0);
  }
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

  // Quase-iguais NUNCA casam pela emissora: so o nome inteiro do canal.
  {
    ArJogo nfl;
    const char *canais[] = { "US: Fox News HD", "US: CNBC", "MSNBC", "ESPN 2", "ESPN Deportes", "UK: TNT Sports 1" };
    memset(&nfl, 0, sizeof nfl);
    snprintf(nfl.casa, sizeof nfl.casa, "Dallas Cowboys");
    snprintf(nfl.fora, sizeof nfl.fora, "New York Giants");
    snprintf(nfl.liga, sizeof nfl.liga, "NFL");
    snprintf(nfl.emissoras, sizeof nfl.emissoras, "FOX|NBC|ESPN|TNT|ESPN+");
    assert(ar_casar_iptv(&nfl, canais, NULL, 6, &porEpg) == -1);
  }
  // ...e o canal certo casa mesmo com prefixo de pais e selo de qualidade.
  {
    ArJogo nfl;
    const char *canais[] = { "US: Fox News HD", "US: FOX FHD", "ESPN" };
    memset(&nfl, 0, sizeof nfl);
    snprintf(nfl.casa, sizeof nfl.casa, "Dallas Cowboys");
    snprintf(nfl.fora, sizeof nfl.fora, "New York Giants");
    snprintf(nfl.emissoras, sizeof nfl.emissoras, "FOX");
    assert(ar_casar_iptv(&nfl, canais, NULL, 3, &porEpg) == 1);
    assert(porEpg == 0);
    // "ESPN+" e streaming: nao vira o canal ESPN.
    snprintf(nfl.emissoras, sizeof nfl.emissoras, "ESPN+");
    assert(ar_casar_iptv(&nfl, canais, NULL, 3, &porEpg) == -1);
    // Pais no fim, depois do selo, tambem sai.
    {
      const char *c3[] = { "Sky Sports Main Event", "Sky Sports Football UK HD" };
      snprintf(nfl.emissoras, sizeof nfl.emissoras, "Sky Sports Football");
      assert(ar_casar_iptv(&nfl, c3, NULL, 2, &porEpg) == 1);
    }
    // "ESPN2" casa "ESPN 2" (espacos nao contam), nunca "ESPN".
    {
      const char *c2[] = { "ESPN", "US: ESPN 2 HD" };
      snprintf(nfl.emissoras, sizeof nfl.emissoras, "ESPN2");
      assert(ar_casar_iptv(&nfl, c2, NULL, 2, &porEpg) == 1);
    }
  }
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

  // Todas desligadas: o arquivo nao fica vazio (a marca diz "ja escolheu").
  memset(fav, 0, sizeof fav);
  txt = ar_ligas_fav_texto(fav, ar_ligas_n());
  assert(txt != NULL && txt[0] != 0);
  assert(ar_ligas_fav_ler(txt, fav2, ar_ligas_n()) == 0);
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
  assert(l2[0].disparado == 0);
  free(txt);

  // "Ja avisou" e gravado: reiniciar o app nao avisa de novo.
  l[0].disparado = 1;
  txt = ar_lembretes_texto(l, 1);
  assert(txt != NULL);
  assert(ar_lembretes_ler(txt, l2, 4) == 1 && l2[0].disparado == 1);
  free(txt);

  // Arquivo de uma versao anterior (7 campos): le, sem "ja avisou".
  assert(ar_lembretes_ler("1\tA vs B\tNBA\tA\tB\t1797200000\t1\n", l2, 4) == 1);
  assert(l2[0].autoSintonia == 1 && l2[0].disparado == 0);

  // Linha no tamanho maximo (todos os campos cheios) ainda le inteira.
  {
    ArLembrete g;
    memset(&g, 0, sizeof g);
    memset(g.chave, 'k', sizeof g.chave - 1);
    memset(g.titulo, 't', sizeof g.titulo - 1);
    memset(g.liga, 'l', sizeof g.liga - 1);
    memset(g.casa, 'c', sizeof g.casa - 1);
    memset(g.fora, 'f', sizeof g.fora - 1);
    g.inicio = 1797200000LL; g.autoSintonia = 1; g.disparado = 1;
    txt = ar_lembretes_texto(&g, 1);
    assert(txt != NULL);
    assert(ar_lembretes_ler(txt, l2, 4) == 1);
    assert(l2[0].inicio == 1797200000LL && l2[0].autoSintonia == 1 && l2[0].disparado == 1);
    assert(strlen(l2[0].fora) == sizeof g.fora - 1);
    free(txt);
  }

  // Poda: some so o que comecou ha mais de 3 h.
  {
    ArLembrete v[3];
    memset(v, 0, sizeof v);
    snprintf(v[0].chave, sizeof v[0].chave, "velho");  v[0].inicio = 1000;
    snprintf(v[1].chave, sizeof v[1].chave, "agora");  v[1].inicio = 1000 + 3 * 3600;
    snprintf(v[2].chave, sizeof v[2].chave, "futuro"); v[2].inicio = 1000 + 9 * 3600;
    assert(ar_lembretes_podar(v, 3, 1000 + 3 * 3600 + 10) == 2);
    assert(!strcmp(v[0].chave, "agora") && !strcmp(v[1].chave, "futuro"));
  }
}

static void testar_time_hub(void) {
  char ch[48];
  static ArJogo v[60];
  time_t agora = 1797200000;
  int i, n, nP = 0, nF = 0;

  // So id numerico da ESPN vai na URL; nome de time nunca.
  assert(ar_id_numerico("13"));
  assert(!ar_id_numerico(""));
  assert(!ar_id_numerico(NULL));
  assert(!ar_id_numerico("Los Angeles Lakers"));
  assert(!ar_id_numerico("13/../x"));

  // A chave separa ligas: o 13 da NBA nao e o 13 da NFL.
  ar_chave_time(3, "13", ch, sizeof ch);
  assert(!strcmp(ch, "3:13"));
  {
    char ch2[48];
    ar_chave_time(4, "13", ch2, sizeof ch2);
    assert(strcmp(ch, ch2) != 0);
  }

  // Temporada de 60 jogos: 40 encerrados, 20 por vir (fora de ordem).
  memset(v, 0, sizeof v);
  for (i = 0; i < 60; i++) {
    int k = (i * 37) % 60;   // embaralha
    snprintf(v[i].id, sizeof v[i].id, "%d", k);
    v[i].inicio = agora + (time_t)(k - 40) * 86400 + 3600;
    v[i].estado = k < 40 ? AR_ST_FIM : AR_ST_AGENDADO;
  }
  n = ar_janela_time(v, 60, agora, 15, 25);
  assert(n == 15 + 20);
  for (i = 0; i < n; i++) {
    if (v[i].estado == AR_ST_FIM) nP++; else nF++;
    if (i) assert(v[i - 1].inicio <= v[i].inicio);
  }
  assert(nP == 15 && nF == 20);
  // Ficam os encerrados mais recentes (25..39) e o proximo jogo (40).
  assert(!strcmp(v[0].id, "25"));
  assert(!strcmp(v[15].id, "40"));

  // Teto dos proximos; agendado antigo nunca jogado (adiado) sai.
  memset(v, 0, sizeof v);
  for (i = 0; i < 30; i++) {
    snprintf(v[i].id, sizeof v[i].id, "%d", i);
    v[i].inicio = agora + (time_t)i * 86400;
    v[i].estado = AR_ST_AGENDADO;
  }
  v[0].inicio = agora - 5 * 86400;
  n = ar_janela_time(v, 30, agora, 15, 25);
  assert(n == 25);
  assert(!strcmp(v[0].id, "1"));

  // Ao vivo ou comecando em ate 30 min conta; daqui a 2 h nao.
  memset(v, 0, 2 * sizeof v[0]);
  v[0].estado = AR_ST_VIVO;
  assert(ar_jogo_iminente(&v[0], agora, 1800));
  v[1].estado = AR_ST_AGENDADO;
  v[1].inicio = agora + 1200;
  assert(ar_jogo_iminente(&v[1], agora, 1800));
  v[1].inicio = agora + 7200;
  assert(!ar_jogo_iminente(&v[1], agora, 1800));
  v[1].estado = AR_ST_FIM;
  v[1].inicio = agora;
  assert(!ar_jogo_iminente(&v[1], agora, 1800));
}

static void testar_step7_ligas_e_multi(void) {
  // 6 novas ligas ESPN + MotoGP + PFL + PH Sports
  int f1 = ar_liga_por_slug("racing", "f1");
  int ufc = ar_liga_por_slug("mma", "ufc");
  int atp = ar_liga_por_slug("tennis", "atp");
  assert(ar_liga_por_slug("basketball", "euroleague") >= 0);
  assert(ar_liga_por_slug("basketball", "fiba") >= 0);
  assert(ar_liga_por_slug("soccer", "afc.champions") >= 0);
  assert(ar_liga_por_slug("racing", "irl") >= 0);
  assert(ar_liga_por_slug("racing", "nascar-premier") >= 0);
  assert(ar_liga_por_slug("mma", "pfl") >= 0);
  assert(ar_liga_por_slug("motorsport", "motogp") >= 0);
  assert(ar_liga_por_slug("soccer", "ph.pfl") >= 0);
  assert(ar_liga_por_slug("basketball", "ph.pba") >= 0);
  assert(ar_liga_por_slug("basketball", "ph.mpbl") >= 0);
  assert(ar_liga_por_slug("volleyball", "ph.pvl") >= 0);
  assert(ar_liga_por_slug("sports", "ph.uaap") >= 0);

  // F1: multiplas sessoes (FP1, Qualifying, Race ao vivo com top 3)
  static const char f1Json[] =
    "{\"events\":[{"
      "\"id\":\"600041\","
      "\"name\":\"Abu Dhabi Grand Prix\","
      "\"date\":\"2026-12-06T13:00:00Z\","
      "\"competitions\":["
        "{\"type\":{\"text\":\"Practice 1\"},\"date\":\"2026-12-04T09:30:00Z\","
         "\"status\":{\"type\":{\"state\":\"post\",\"shortDetail\":\"Final\"}},"
         "\"competitors\":[{\"athlete\":{\"shortName\":\"Norris\"}}]},"
        "{\"type\":{\"text\":\"Qualifying\"},\"date\":\"2026-12-05T14:00:00Z\","
         "\"status\":{\"type\":{\"state\":\"post\",\"shortDetail\":\"Final\"}},"
         "\"competitors\":[{\"athlete\":{\"shortName\":\"Verstappen\"}}]},"
        "{\"type\":{\"text\":\"Race\"},\"date\":\"2026-12-06T13:00:00Z\","
         "\"venue\":{\"fullName\":\"Yas Marina Circuit\"},"
         "\"status\":{\"type\":{\"state\":\"in\",\"shortDetail\":\"Lap 34/58\"}},"
         "\"competitors\":["
           "{\"athlete\":{\"shortName\":\"Verstappen\"},\"team\":{\"color\":\"3671C6\"},\"gap\":\"Leader\"},"
           "{\"athlete\":{\"shortName\":\"Norris\"},\"team\":{\"color\":\"FF8000\"},\"gap\":\"+2.4 s\"},"
           "{\"athlete\":{\"shortName\":\"Leclerc\"},\"team\":{\"color\":\"E8002D\"},\"gap\":\"+7.9 s\"}"
         "]}"
      "]"
    "}]}";
  ArJogo v[4];
  int n = ar_parse_scoreboard(f1Json, f1, v, 4);
  assert(n == 1);
  assert(v[0].tipoEvento == AR_EV_CORRIDA);
  assert(v[0].estado == AR_ST_VIVO);
  assert(!strcmp(v[0].casa, "Abu Dhabi Grand Prix"));
  assert(!strcmp(v[0].relogio, "Lap 34/58"));
  assert(v[0].nPilotos == 3);
  assert(!strcmp(v[0].piloto[0], "Verstappen") && !strcmp(v[0].pilotoGap[1], "+2.4 s"));
  assert(v[0].nSessoes == 3);

  ArMultiEvento me;
  assert(ar_parse_multi_comp(f1Json, "600041", JG_ESP_MOTOR, &me) == 1);
  assert(me.nSessoes == 3);
  assert(!strcmp(me.sessoes[0].nome, "Practice 1") && strstr(me.sessoes[0].fora, "Norris") != NULL);
  assert(!strcmp(me.sessoes[1].nome, "Qualifying") && strstr(me.sessoes[1].fora, "Pole: Verstappen") != NULL);
  assert(me.sessoes[2].ehPrincipal == 1 && me.sessoes[2].estado == AR_ST_VIVO);

  // UFC: card invertido -> Main Event primeiro
  static const char ufcJson[] =
    "{\"events\":[{"
      "\"id\":\"600055\","
      "\"name\":\"UFC 312\","
      "\"date\":\"2026-12-18T03:00:00Z\","
      "\"competitions\":["
        "{\"type\":{\"abbreviation\":\"STRAW\"},\"status\":{\"type\":{\"state\":\"pre\"}},"
         "\"competitors\":[{\"athlete\":{\"shortName\":\"Zhang\"}},{\"athlete\":{\"shortName\":\"Suarez\"}}]},"
        "{\"type\":{\"abbreviation\":\"MIDDLEWEIGHT\"},\"status\":{\"type\":{\"state\":\"pre\"}},"
         "\"competitors\":[{\"athlete\":{\"shortName\":\"Du Plessis\"}},{\"athlete\":{\"shortName\":\"Strickland\"}}]}"
      "]"
    "}]}";
  n = ar_parse_scoreboard(ufcJson, ufc, v, 4);
  assert(n == 1 && v[0].tipoEvento == AR_EV_LUTA && v[0].nSessoes == 2);
  assert(!strcmp(v[0].casa, "Du Plessis") && !strcmp(v[0].fora, "Strickland"));
  assert(ar_parse_multi_comp(ufcJson, "600055", JG_ESP_LUTA, &me) == 1);
  assert(me.nSessoes == 2 && me.sessoes[0].ehPrincipal == 1);
  assert(!strcmp(me.sessoes[0].casa, "Du Plessis") && !strcmp(me.sessoes[1].casa, "Zhang"));

  // Tenis: groupings[].competitions[] com varias partidas
  static const char atpJson[] =
    "{\"events\":[{"
      "\"id\":\"9001\",\"name\":\"Australian Open\","
      "\"groupings\":[{\"competitions\":["
        "{\"id\":\"m1\",\"status\":{\"type\":{\"state\":\"in\",\"shortDetail\":\"Set 2\"}},"
         "\"competitors\":[{\"athlete\":{\"shortName\":\"Sinner\"},\"score\":\"6\"},"
                           "{\"athlete\":{\"shortName\":\"Alcaraz\"},\"score\":\"4\"}]},"
        "{\"id\":\"m2\",\"status\":{\"type\":{\"state\":\"pre\"}},"
         "\"competitors\":[{\"athlete\":{\"shortName\":\"Djokovic\"}},"
                           "{\"athlete\":{\"shortName\":\"Zverev\"}}]}"
      "]}]"
    "}]}";
  n = ar_parse_scoreboard(atpJson, atp, v, 4);
  assert(n == 2 && v[0].tipoEvento == AR_EV_TENIS);
  assert(!strcmp(v[0].casa, "Sinner") && !strcmp(v[1].casa, "Djokovic"));
}

static void testar_thesportsdb_e_apisports(void) {
  // TheSportsDB: MotoGP + PFL
  int mgp = ar_liga_por_slug("motorsport", "motogp");
  int pfl = ar_liga_por_slug("soccer", "ph.pfl");
  static const char mgpJson[] =
    "{\"events\":[{"
      "\"idEvent\":\"201001\",\"strEvent\":\"Valencia Grand Prix\","
      "\"strVenue\":\"Circuit Ricardo Tormo\",\"intRound\":\"20\","
      "\"dateEvent\":\"2026-11-15\",\"strTime\":\"13:00:00\",\"strStatus\":\"Not Started\""
    "}]}";
  ArJogo v[4];
  int n = ar_parse_thesportsdb(mgpJson, mgp, v, 4);
  assert(n == 1 && v[0].somenteAgenda == 1 && v[0].tipoEvento == AR_EV_CORRIDA);
  assert(!strcmp(v[0].casa, "Valencia Grand Prix") && !strcmp(v[0].rodada, "Round 20") && v[0].inicio > 0);

  static const char pflJson[] =
    "{\"events\":[{"
      "\"idEvent\":\"201002\",\"strEvent\":\"Kaya-Iloilo vs Manila Digger\","
      "\"strHomeTeam\":\"Kaya-Iloilo\",\"strAwayTeam\":\"Manila Digger\","
      "\"intHomeScore\":\"2\",\"intAwayScore\":\"1\",\"strStatus\":\"Match Finished\","
      "\"strTimestamp\":\"2026-12-18T11:00:00+00:00\""
    "}]}";
  n = ar_parse_thesportsdb(pflJson, pfl, v, 4);
  assert(n == 1 && v[0].estado == AR_ST_FIM && !strcmp(v[0].casaPlacar, "2") && !strcmp(v[0].foraPlacar, "1"));

  // API-Sports: /leagues?country=Philippines + /games basquete & volei + rate limit headers
  static const char lgJson[] =
    "{\"response\":[{\"id\":117,\"name\":\"PBA\"},{\"id\":248,\"name\":\"MPBL\"}]}";
  assert(ar_parse_apisports_liga_id(lgJson, "PBA") == 117);
  assert(ar_parse_apisports_liga_id(lgJson, "MPBL") == 248);
  assert(ar_parse_apisports_liga_id(lgJson, "NBA") == -1);

  int pba = ar_liga_por_slug("basketball", "ph.pba");
  int pvl = ar_liga_por_slug("volleyball", "ph.pvl");
  static const char bskJson[] =
    "{\"response\":[{"
      "\"id\":9911,\"timestamp\":1797600000,"
      "\"status\":{\"short\":\"Q2\",\"timer\":\"2:40\"},"
      "\"teams\":{\"home\":{\"id\":1,\"name\":\"San Miguel Beermen\"},\"away\":{\"id\":2,\"name\":\"Barangay Ginebra\"}},"
      "\"scores\":{\"home\":{\"total\":41},\"away\":{\"total\":38}}"
    "}]}";
  n = ar_parse_apisports_jogos(bskJson, pba, 0, v, 4);
  assert(n == 1 && v[0].fonteApiSports == 1 && v[0].estado == AR_ST_VIVO);
  assert(!strcmp(v[0].relogio, "Q2 2:40") && !strcmp(v[0].casaPlacar, "41") && !strcmp(v[0].foraPlacar, "38"));

  static const char volJson[] =
    "{\"response\":[{"
      "\"id\":8822,\"timestamp\":1797605000,"
      "\"status\":{\"short\":\"S3\"},"
      "\"teams\":{\"home\":{\"id\":10,\"name\":\"Creamline\"},\"away\":{\"id\":11,\"name\":\"Petro Gazz\"}},"
      "\"scores\":{\"home\":2,\"away\":1}"
    "}]}";
  n = ar_parse_apisports_jogos(volJson, pvl, 1, v, 4);
  assert(n == 1 && v[0].estado == AR_ST_VIVO && !strcmp(v[0].casaPlacar, "2") && !strcmp(v[0].foraPlacar, "1"));

  int rest = 0, lim = 0;
  assert(ar_parse_apisports_cota("HTTP/1.1 200 OK\r\nx-ratelimit-requests-limit: 100\r\nx-ratelimit-requests-remaining: 63\r\n", &rest, &lim) == 1);
  assert(rest == 63 && lim == 100);
}

static void testar_epg_ph_e_fontes(void) {
  time_t agora = 1797600000;
  ArEpgEntrada ent[3] = {
    { "One Sports HD", "PBA: San Miguel Beermen vs Barangay Ginebra", agora - 600, agora + 3000 },
    { "One Sports+",   "PVL: Creamline vs Petro Gazz",                agora + 3600, agora + 7200 },
    { "CNN News",      "Evening World News",                          agora - 600, agora + 3000 }
  };
  ArJogo v[4];
  int n = ar_extrair_epg_ph(ent, 3, agora, v, 4);
  assert(n == 2);
  assert(v[0].estado == AR_ST_VIVO && !strcmp(v[0].liga, "PBA") && strstr(v[0].emissoras, "One Sports") != NULL);
  assert(v[1].estado == AR_ST_AGENDADO && !strcmp(v[1].liga, "PVL"));

  ArPhFonte pad[6], lido[6];
  int np = ar_ph_fontes_padrao(pad, 6);
  char *txt;
  assert(np == 5);
  txt = ar_ph_fontes_texto(pad, np);
  assert(txt != NULL);
  assert(ar_ph_fontes_ler(txt, lido, 6) == 5);
  assert(!strcmp(lido[0].ligaSlug, "ph.pba") && strstr(lido[0].fbUrl, "facebook.com") != NULL);
  free(txt);
}

static void testar_step7_round2(void) {
  // PFL MMA vs PFL (PH) nomes distintos
  int pflMma = ar_liga_por_slug("mma", "pfl");
  int pflPh  = ar_liga_por_slug("soccer", "ph.pfl");
  assert(pflMma >= 0 && pflPh >= 0);
  assert(strcmp(ar_liga_info(pflMma)->nome, ar_liga_info(pflPh)->nome) != 0);

  // API-Sports deteccao de erros (nunca guardar em cache)
  assert(ar_apisports_tem_erro("{\"errors\":{\"token\":\"invalid\"}}") == 1);
  assert(ar_apisports_tem_erro("{\"errors\":[\"rate limit\"]}") == 1);
  assert(ar_apisports_tem_erro("{\"errors\":[]}") == 0);
  assert(ar_apisports_tem_erro("{\"errors\":{}}") == 0);
  assert(ar_apisports_tem_erro("{\"response\":[]}") == 0);

  // API-Sports liga lookup prefere nome exato + current:true
  static const char lg2[] =
    "{\"response\":["
      "{\"id\":901,\"name\":\"PBA D-League\",\"seasons\":[{\"year\":2022,\"current\":false}]},"
      "{\"id\":117,\"name\":\"PBA\",\"seasons\":[{\"year\":2026,\"current\":true}]}"
    "]}";
  assert(ar_parse_apisports_liga_id(lg2, "PBA") == 117);

  // API-Sports POST/CANC/SUSP nao sao FT, mostram rotulo claro, e logo media.api-sports.io e descartado
  {
    int pba = ar_liga_por_slug("basketball", "ph.pba");
    static const char postJson[] =
      "{\"response\":["
        "{\"id\":77,\"timestamp\":1797600000,\"status\":{\"short\":\"POST\"},"
         "\"teams\":{\"home\":{\"id\":1,\"name\":\"TNT\",\"logo\":\"https://media.api-sports.io/1.png\"},"
                    "\"away\":{\"id\":2,\"name\":\"Meralco\",\"logo\":\"https://media.api-sports.io/2.png\"}}},"
        "{\"id\":78,\"timestamp\":1797600000,\"status\":{\"short\":\"CANC\"},"
         "\"teams\":{\"home\":{\"id\":3,\"name\":\"Ginebra\"},\"away\":{\"id\":4,\"name\":\"Magnolia\"}}},"
        "{\"id\":79,\"timestamp\":1797600000,\"status\":{\"short\":\"SUSP\"},"
         "\"teams\":{\"home\":{\"id\":5,\"name\":\"SMB\"},\"away\":{\"id\":6,\"name\":\"ROS\"}}}"
      "]}";
    ArJogo v[4];
    int n = ar_parse_apisports_jogos(postJson, pba, 0, v, 4);
    assert(n == 3);
    assert(v[0].estado == AR_ST_AGENDADO && !strcmp(v[0].relogio, "Postponed"));
    assert(v[0].casaLogo[0] == 0 && v[0].foraLogo[0] == 0);
    assert(v[1].estado == AR_ST_AGENDADO && !strcmp(v[1].relogio, "Cancelled"));
    assert(v[2].estado == AR_ST_AGENDADO && !strcmp(v[2].relogio, "Suspended"));
  }

  // EPG PH: descarta Replay/Encore e PFL MMA sem palavras de futebol, e recalcula estado no tempo
  {
    time_t ag = 1797600000;
    ArEpgEntrada e[3] = {
      { "One Sports", "PBA Replay: Ginebra vs TNT", ag, ag + 3600 },
      { "DAZN",       "PFL World Championship Fight Night", ag, ag + 3600 },
      { "One Sports", "PFL Football: Kaya-Iloilo vs Stallion", ag, ag + 3600 }
    };
    ArJogo v[4];
    int n = ar_extrair_epg_ph(e, 3, ag - 600, v, 4);
    assert(n == 1 && v[0].ligaIdx == pflPh && strstr(v[0].casa, "kaya") != NULL);
    assert(v[0].fim == ag + 3600 && v[0].estado == AR_ST_AGENDADO);
    ar_epg_ph_recalcular_estado(&v[0], ag + 60);
    assert(v[0].estado == AR_ST_VIVO && !strcmp(v[0].relogio, "LIVE"));
    ar_epg_ph_recalcular_estado(&v[0], ag + 3600);
    assert(v[0].estado == AR_ST_FIM && !strcmp(v[0].relogio, "FT"));
  }

  // Validacao de URL do Facebook (somente https:// + facebook.com / fb.watch)
  assert(ar_fb_url_valida("https://www.facebook.com/pbaofficial") == 1);
  assert(ar_fb_url_valida("https://fb.watch/abc123") == 1);
  assert(ar_fb_url_valida("http://www.facebook.com/pbaofficial") == 0);
  assert(ar_fb_url_valida("https://facebook.com.evil.com/x") == 0);
  assert(ar_fb_url_valida("") == 0);

  // Standings grupo/conferencia
  {
    static const char stConf[] =
      "{\"children\":[{\"shortName\":\"West\",\"standings\":{\"entries\":["
        "{\"team\":{\"id\":\"25\",\"shortDisplayName\":\"Thunder\",\"abbreviation\":\"OKC\"},"
         "\"stats\":[{\"name\":\"rank\",\"value\":1},{\"name\":\"wins\",\"value\":24},{\"name\":\"losses\",\"value\":5}]}"
      "]}}]}";
    ArClassif cl[2];
    int nc = ar_parse_standings(stConf, cl, 2);
    assert(nc == 1 && !strcmp(cl[0].grupo, "West"));
  }
  // NBA como a ESPN manda: semente 15 primeiro, "points" e outra coisa, duas
  // conferencias. Cada uma em ordem de semente; PCT e GB lidos.
  {
    static const char nba[] =
      "{\"children\":[{\"name\":\"Eastern Conference\",\"standings\":{\"entries\":["
        "{\"team\":{\"id\":\"15\",\"shortDisplayName\":\"Bucks\"},\"stats\":[{\"name\":\"playoffSeed\",\"value\":15},"
          "{\"name\":\"points\",\"value\":-10.5},{\"name\":\"wins\",\"value\":5},{\"name\":\"losses\",\"value\":26},"
          "{\"name\":\"winPercent\",\"value\":0.161,\"displayValue\":\".161\"},{\"name\":\"gamesBehind\",\"value\":17,\"displayValue\":\"17\"}]},"
        "{\"team\":{\"id\":\"2\",\"shortDisplayName\":\"Celtics\"},\"stats\":[{\"name\":\"playoffSeed\",\"value\":1},"
          "{\"name\":\"winPercent\",\"value\":0.8,\"displayValue\":\".800\"},{\"name\":\"gamesBehind\",\"value\":0,\"displayValue\":\"-\"}]}"
      "]}},{\"name\":\"Western Conference\",\"standings\":{\"entries\":["
        "{\"team\":{\"id\":\"9\",\"shortDisplayName\":\"Warriors\"},\"stats\":[{\"name\":\"playoffSeed\",\"value\":3},{\"name\":\"rank\",\"value\":7}]},"
        "{\"team\":{\"id\":\"25\",\"shortDisplayName\":\"Thunder\"},\"stats\":[{\"name\":\"playoffSeed\",\"value\":1}]}"
      "]}}]}";
    ArClassif cl[8];
    int nc = ar_parse_standings(nba, cl, 8);
    assert(nc == 4);
    assert(!strcmp(cl[0].nome, "Celtics") && cl[0].pos == 1 && !strcmp(cl[0].pct, ".800"));
    assert(!strcmp(cl[1].nome, "Bucks") && cl[1].pos == 15 && cl[1].pontos == 0 && !strcmp(cl[1].gb, "17"));
    assert(!strcmp(cl[2].nome, "Thunder") && !strcmp(cl[2].grupo, "Western Conference"));
    assert(!strcmp(cl[3].nome, "Warriors") && cl[3].pos == 3);
  }
  // O proximo jogo do time na agenda: o ao vivo; senao o agendado mais cedo.
  {
    ArJogo v[3];
    memset(v, 0, sizeof v);
    v[0].estado = AR_ST_FIM; v[0].inicio = 1000;
    v[1].estado = AR_ST_AGENDADO; v[1].inicio = 900000;
    v[2].estado = AR_ST_AGENDADO; v[2].inicio = 500000;
    assert(ar_proximo_do_time(v, 3, 400000) == 2);
    v[1].estado = AR_ST_VIVO;
    assert(ar_proximo_do_time(v, 3, 400000) == 1);
    v[1].estado = AR_ST_FIM; v[2].estado = AR_ST_FIM;
    assert(ar_proximo_do_time(v, 3, 400000) == -1);
  }
}

// CENTRAL DA PARTIDA (22/12/2026): o /summary inteiro, com as armadilhas reais:
// os times do boxscore fora da ordem casa/fora, o "text" do lance depois do
// type.text, textos em array (labels/stats) e o lado pelo id do time.
static void testar_partida(void) {
  static const char json[] =
    "{\"boxscore\":{\"teams\":["
      "{\"team\":{\"id\":\"22\"},\"statistics\":[{\"label\":\"FG\",\"displayValue\":\"30-78\"},{\"label\":\"Rebounds\",\"displayValue\":\"30\"}]},"
      "{\"team\":{\"id\":\"17\"},\"statistics\":[{\"label\":\"FG\",\"displayValue\":\"29-64\"},{\"label\":\"Rebounds\",\"displayValue\":\"38\"}]}],"
     "\"players\":[{\"team\":{\"id\":\"17\"},\"statistics\":[{\"labels\":[\"MIN\",\"PTS\",\"+/-\"],"
       "\"athletes\":[{\"athlete\":{\"displayName\":\"Julius Randle\",\"shortName\":\"J. Randle\",\"jersey\":\"30\",\"position\":{\"abbreviation\":\"F\"}},"
         "\"starter\":true,\"didNotPlay\":false,\"stats\":[\"22\",\"10\",\"+9\"]}],"
       "\"totals\":[\"\",\"99\",\"\"]}]}]},"
     "\"plays\":["
       "{\"type\":{\"id\":\"110\",\"text\":\"Driving Layup Shot\"},\"text\":\"Jrue Holiday makes driving layup\",\"awayScore\":79,\"homeScore\":99,"
        "\"period\":{\"number\":4},\"clock\":{\"displayValue\":\"8:40\"},\"scoringPlay\":true,\"scoreValue\":2,\"team\":{\"id\":\"22\"}},"
       "{\"type\":{\"text\":\"Full Timeout\"},\"text\":\"Nets Full timeout\",\"awayScore\":79,\"homeScore\":99,"
        "\"period\":{\"number\":4},\"clock\":{\"displayValue\":\"8:40\"},\"scoringPlay\":false,\"scoreValue\":0,\"team\":{\"id\":\"17\"}}],"
     "\"winprobability\":[{\"homeWinPercentage\":0.5},{\"homeWinPercentage\":0.996}],"
     "\"leaders\":[{\"team\":{\"id\":\"17\"},\"leaders\":[{\"name\":\"points\",\"displayName\":\"Points\","
       "\"leaders\":[{\"displayValue\":\"19\",\"athlete\":{\"displayName\":\"Egor Demin\",\"shortName\":\"E. Demin\"}}]}]}],"
     "\"gameInfo\":{\"venue\":{\"fullName\":\"Barclays Center\",\"address\":{\"city\":\"Brooklyn\",\"state\":\"NY\"}},\"attendance\":17732,"
       "\"officials\":[{\"displayName\":\"Mark Lindsay\"},{\"displayName\":\"Nate Green\"}]},"
     "\"videos\":[{\"headline\":\"Avdija jam\",\"duration\":25,\"thumbnail\":\"https://x/t.jpg\","
       "\"links\":{\"source\":{\"href\":\"https://x/a.mp4\",\"HD\":{\"href\":\"https://x/hd.mp4\"}}}}],"
     "\"header\":{\"competitions\":[{\"status\":{\"period\":4,\"type\":{\"state\":\"in\",\"shortDetail\":\"8:40 - 4th\"}},"
       "\"broadcasts\":[{\"media\":{\"shortName\":\"NBA League Pass\"}},{\"media\":{\"shortName\":\"NBA League Pass\"}},{\"media\":{\"shortName\":\"KUNP 16\"}}],"
       "\"competitors\":["
        "{\"homeAway\":\"home\",\"score\":\"99\",\"team\":{\"id\":\"17\",\"abbreviation\":\"BKN\",\"displayName\":\"Brooklyn Nets\",\"name\":\"Nets\",\"color\":\"000000\","
          "\"logos\":[{\"href\":\"https://a.espncdn.com/i/teamlogos/nba/500/bkn.png\"}]},"
          "\"linescores\":[{\"displayValue\":\"32\"},{\"displayValue\":\"31\"}],\"record\":[{\"summary\":\"10-18\"}]},"
        "{\"homeAway\":\"away\",\"score\":\"79\",\"team\":{\"id\":\"22\",\"abbreviation\":\"POR\",\"displayName\":\"Portland Trail Blazers\",\"name\":\"Trail Blazers\"},"
          "\"linescores\":[{\"displayValue\":\"26\"},{\"displayValue\":\"23\"}]}]}]}}";
  static ArPartida o;
  assert(ar_parse_partida(json, "401910162", &o) == 1);
  assert(o.estado == AR_ST_VIVO && !strcmp(o.relogio, "8:40 - 4th") && o.periodo == 4);
  assert(!strcmp(o.tv, "NBA League Pass \xc2\xb7 KUNP 16"));
  assert(!strcmp(o.lado[0].sigla, "BKN") && !strcmp(o.lado[1].sigla, "POR") && !strcmp(o.lado[1].curto, "Trail Blazers"));
  assert(o.lado[0].nPer == 2 && !strcmp(o.lado[0].per[1], "31") && !strcmp(o.lado[0].recorde, "10-18"));
  assert(!strcmp(o.lado[0].logo, "https://a.espncdn.com/i/teamlogos/nba/500/bkn.png"));
  // Times do boxscore em ordem fora/casa: cada valor no seu lado.
  assert(o.nEst == 2 && !strcmp(o.estCasa[0], "29-64") && !strcmp(o.estFora[0], "30-78") && !strcmp(o.estFora[1], "30"));
  assert(o.nCols == 3 && !strcmp(o.col[2], "+/-"));
  assert(o.lado[0].nAtl == 1 && !strcmp(o.lado[0].atl[0].nome, "J. Randle") && !strcmp(o.lado[0].atl[0].pos, "F") &&
         o.lado[0].atl[0].titular && !o.lado[0].atl[0].naoJogou && !strcmp(o.lado[0].atl[0].est[2], "+9") &&
         !strcmp(o.lado[0].tot[1], "99"));
  // O texto do lance, nao o do type.
  assert(o.nJog == 2 && o.jogTotal == 2 && !strcmp(o.jog[0].texto, "Jrue Holiday makes driving layup"));
  assert(o.jog[0].marca == 1 && o.jog[0].pontos == 2 && o.jog[0].lado == 2 && o.jog[0].periodo == 4 &&
         o.jog[0].placarCasa == 99 && o.jog[0].placarFora == 79 && !strcmp(o.jog[0].rel, "8:40"));
  assert(o.jog[1].marca == 0 && o.jog[1].lado == 1);
  assert(o.nWp == 2 && o.wp[0] == 50 && o.wp[1] == 100 && o.wpPer[1] == 4);
  assert(o.lado[0].nLid == 1 && !strcmp(o.lado[0].lidCat[0], "Points") && !strcmp(o.lado[0].lidNome[0], "E. Demin") &&
         !strcmp(o.lado[0].lidVal[0], "19"));
  assert(!strcmp(o.local, "Barclays Center") && !strcmp(o.cidade, "Brooklyn, NY") && o.publico == 17732 &&
         !strcmp(o.juizes, "Mark Lindsay, Nate Green"));
  assert(o.nVid == 1 && !strcmp(o.vid[0].url, "https://x/hd.mp4") && !strcmp(o.vid[0].dur, "0:25"));
  // Sem os dois times: nao e um jogo.
  assert(ar_parse_partida("{\"header\":{}}", "x", &o) == 0);
}

// MINHA ARENA (22/12/2026): parciais, cestinha, ultimo lance e chance do scoreboard.
static void testar_scoreboard_extras(void) {
  static const char json[] =
    "{\"events\":[{\"id\":\"401910163\",\"date\":\"2026-12-22T00:30:00Z\",\"competitions\":[{"
      "\"status\":{\"type\":{\"state\":\"in\",\"shortDetail\":\"20.7 - 4th\"}},"
      "\"situation\":{\"lastPlay\":{\"type\":{\"text\":\"Substitution\"},\"text\":\"Matas Buzelis enters the game\","
        "\"probability\":{\"homeWinPercentage\":0.876,\"awayWinPercentage\":0.124}}},"
      "\"competitors\":["
        "{\"homeAway\":\"home\",\"score\":\"124\",\"team\":{\"id\":\"14\",\"shortDisplayName\":\"Heat\",\"abbreviation\":\"MIA\"},"
         "\"linescores\":[{\"value\":40.0},{\"value\":25.0}],\"records\":[{\"name\":\"overall\",\"summary\":\"19-9\"}],"
         "\"leaders\":[{\"name\":\"points\",\"leaders\":[{\"displayValue\":\"24\",\"athlete\":{\"shortName\":\"G. Antetokounmpo\"}}]}]},"
        "{\"homeAway\":\"away\",\"score\":\"120\",\"team\":{\"id\":\"4\",\"shortDisplayName\":\"Bulls\",\"abbreviation\":\"CHI\"},"
         "\"linescores\":[{\"value\":28.0},{\"value\":25.0}]}"
      "]}]}]}";
  static ArJogo v[2];
  int n = ar_parse_scoreboard(json, ar_liga_por_slug("basketball", "nba"), v, 2);
  assert(n == 1);
  assert(v[0].nPer == 2 && !strcmp(v[0].casaPer[0], "40") && !strcmp(v[0].foraPer[1], "25"));
  assert(!strcmp(v[0].casaLider, "G. Antetokounmpo 24") && !v[0].foraLider[0]);
  assert(!strcmp(v[0].ultimoLance, "Matas Buzelis enters the game"));   // nao o type.text
  assert(v[0].temChance && v[0].chanceCasa == 88);
  assert(!strcmp(v[0].casaRec, "19-9") && !v[0].foraRec[0]);
}

// DESTAQUES AGORA (22/12/2026): videos do /news da liga e o link do clipe.
static void testar_clipes(void) {
  static const char news[] =
    "{\"articles\":["
      "{\"type\":\"Story\",\"id\":1,\"headline\":\"Texto\",\"images\":[{\"url\":\"https://x/a.jpg\"}]},"
      "{\"type\":\"Media\",\"id\":50854432,\"headline\":\"Phoenix Suns vs. Minnesota Timberwolves: Game Highlights\","
       "\"published\":\"2026-12-22T03:44:51Z\",\"images\":[{\"url\":\"https://x/t.jpg\"}],"
       "\"categories\":[{\"type\":\"athlete\",\"description\":\"Devin Booker\"},{\"type\":\"team\",\"description\":\"Phoenix Suns\"},"
         "{\"type\":\"team\",\"description\":\"Minnesota Timberwolves\"}]}]}";
  static const char clip[] =
    "{\"videos\":[{\"headline\":\"x\",\"duration\":74,\"links\":{\"source\":{\"href\":\"https://x/sd.mp4\",\"HD\":{\"href\":\"https://x/hd.mp4\"}}}}]}";
  ArClipe c[4];
  char u[300];
  int d = 0;
  assert(ar_parse_noticias_clipes(news, 5, c, 4) == 1);
  assert(!strcmp(c[0].id, "50854432") && c[0].nTimes == 2 && !strcmp(c[0].times[1], "Minnesota Timberwolves") &&
         c[0].ligaIdx == 5 && c[0].quando > 0 && !strcmp(c[0].thumb, "https://x/t.jpg"));
  assert(ar_parse_clipe_url(clip, u, sizeof u, &d) == 1 && !strcmp(u, "https://x/hd.mp4") && d == 74);
  assert(ar_parse_clipe_url("{}", u, sizeof u, &d) == 0);
}

// Every shot of the Match centre: home on the left, visitors on the right, in tenths of a foot.
static void testar_tiros(void) {
  static const char js[] =
    "{\"header\":{\"id\":\"9\",\"competitions\":[{\"competitors\":[{\"homeAway\":\"home\",\"team\":{\"id\":\"1\",\"abbreviation\":\"HBR\"}},"
      "{\"homeAway\":\"away\",\"team\":{\"id\":\"2\",\"abbreviation\":\"CDR\"}}]}]},"
    "\"plays\":["
      "{\"id\":\"1\",\"text\":\"Marlow makes layup\",\"shootingPlay\":true,\"scoringPlay\":true,\"coordinate\":{\"x\":25,\"y\":1},\"team\":{\"id\":\"1\"},\"period\":{\"number\":1},\"clock\":{\"displayValue\":\"11:40\"}},"
      "{\"id\":\"2\",\"text\":\"Aster misses jumper\",\"shootingPlay\":true,\"scoringPlay\":false,\"coordinate\":{\"x\":40,\"y\":20},\"team\":{\"id\":\"2\"},\"period\":{\"number\":2},\"clock\":{\"displayValue\":\"3:10\"}},"
      "{\"id\":\"3\",\"text\":\"Foul\",\"team\":{\"id\":\"1\"},\"period\":{\"number\":2}}]}";
  static ArPartida p;
  assert(ar_parse_partida(js, "9", &p));
  assert(p.nTiro == 2 && !p.tiroGelo);
  assert(p.tiro[0].lado == 1 && p.tiro[0].feito && p.tiro[0].x < 0 && p.tiro[0].periodo == 1);
  assert(p.tiro[1].lado == 2 && !p.tiro[1].feito && p.tiro[1].x > 0 && !strcmp(p.tiro[1].rel, "3:10"));
}

int main(void) {
  testar_tiros();
  testar_scoreboard();
  testar_gol_e_placar();
  testar_standings_teams_summary();
  testar_iptv_match();
  testar_prefs();
  testar_time_hub();
  testar_step7_ligas_e_multi();
  testar_thesportsdb_e_apisports();
  testar_epg_ph_e_fontes();
  testar_step7_round2();
  testar_partida();
  testar_scoreboard_extras();
  testar_clipes();
  printf("arena: ok\n");
  return 0;
}
