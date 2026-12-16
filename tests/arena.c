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

int main(void) {
  testar_scoreboard();
  testar_gol_e_placar();
  testar_standings_teams_summary();
  testar_iptv_match();
  testar_prefs();
  testar_time_hub();
  printf("arena: ok\n");
  return 0;
}
