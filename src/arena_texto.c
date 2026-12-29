// Ver arena_texto.h.
#include "arena_texto.h"
#include "js.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const ArLigaInfo LIGAS[] = {
  // 19 ligas originais da ESPN (indices 0..18 preservados para compatibilidade)
  { "soccer",     "eng.1",          "Premier League",       JG_ESP_FUTEBOL,   1, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "eng.2",          "English Championship", JG_ESP_FUTEBOL,   1, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "uefa.champions", "Champions League",     JG_ESP_FUTEBOL,   1, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "esp.1",          "La Liga",              JG_ESP_FUTEBOL,   1, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "ita.1",          "Serie A",              JG_ESP_FUTEBOL,   0, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "ger.1",          "Bundesliga",           JG_ESP_FUTEBOL,   0, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "fra.1",          "Ligue 1",              JG_ESP_FUTEBOL,   0, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "bra.1",          "Brasileirão",          JG_ESP_FUTEBOL,   0, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "tur.1",          "Süper Lig",            JG_ESP_FUTEBOL,   0, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "usa.1",          "MLS",                  JG_ESP_FUTEBOL,   0, AR_FONTE_ESPN,      0, ""     },
  { "basketball", "nba",            "NBA",                  JG_ESP_BASQUETE,  1, AR_FONTE_ESPN,      0, ""     },
  { "basketball", "wnba",           "WNBA",                 JG_ESP_BASQUETE,  0, AR_FONTE_ESPN,      0, ""     },
  { "football",   "nfl",            "NFL",                  JG_ESP_AMERICANO, 1, AR_FONTE_ESPN,      0, ""     },
  { "hockey",     "nhl",            "NHL",                  JG_ESP_HOQUEI,    0, AR_FONTE_ESPN,      0, ""     },
  { "baseball",   "mlb",            "MLB",                  JG_ESP_BEISEBOL,  0, AR_FONTE_ESPN,      0, ""     },
  { "tennis",     "atp",            "ATP Tour",             JG_ESP_TENIS,     1, AR_FONTE_ESPN,      0, ""     },
  { "tennis",     "wta",            "WTA Tour",             JG_ESP_TENIS,     0, AR_FONTE_ESPN,      0, ""     },
  { "mma",        "ufc",            "UFC",                  JG_ESP_LUTA,      1, AR_FONTE_ESPN,      0, ""     },
  { "racing",     "f1",             "Formula 1",            JG_ESP_MOTOR,     0, AR_FONTE_ESPN,      0, ""     },
  // 6 novas ligas ESPN (step 7: site.web.api.espn.com)
  { "basketball", "euroleague",     "EuroLeague",           JG_ESP_BASQUETE,  0, AR_FONTE_ESPN,      0, ""     },
  { "basketball", "fiba",           "FIBA",                 JG_ESP_BASQUETE,  0, AR_FONTE_ESPN,      0, ""     },
  { "soccer",     "afc.champions",  "AFC Champions League", JG_ESP_FUTEBOL,   0, AR_FONTE_ESPN,      0, ""     },
  { "racing",     "irl",            "IndyCar",              JG_ESP_MOTOR,     0, AR_FONTE_ESPN,      0, ""     },
  { "racing",     "nascar-premier", "NASCAR Cup",           JG_ESP_MOTOR,     0, AR_FONTE_ESPN,      0, ""     },
  { "mma",        "pfl",            "PFL MMA",              JG_ESP_LUTA,      0, AR_FONTE_ESPN,      0, ""     },
  // TheSportsDB (agenda e resultados, cache longo)
  { "motorsport", "motogp",         "MotoGP",               JG_ESP_MOTOR,     0, AR_FONTE_TSDB,      0, "4407" },
  { "soccer",     "ph.pfl",         "PFL (PH)",             JG_ESP_FUTEBOL,   0, AR_FONTE_TSDB,      1, "5708" },
  // PH Sports (IPTV EPG + API-Sports opcional + YouTube live + Facebook)
  { "basketball", "ph.pba",         "PBA",                  JG_ESP_BASQUETE,  1, AR_FONTE_PH_BASKET, 1, "PBA"  },
  { "basketball", "ph.mpbl",        "MPBL",                 JG_ESP_BASQUETE,  0, AR_FONTE_PH_BASKET, 1, "MPBL" },
  { "volleyball", "ph.pvl",         "PVL",                  JG_ESP_OUTRO,     0, AR_FONTE_PH_VOLLEY, 1, "PVL"  },
  { "sports",     "ph.uaap",        "UAAP",                 JG_ESP_OUTRO,     0, AR_FONTE_PH_EPG,    1, "UAAP" },
};

int ar_ligas_n(void) { return (int)(sizeof LIGAS / sizeof *LIGAS); }
const ArLigaInfo *ar_liga_info(int idx) {
  return idx >= 0 && idx < ar_ligas_n() ? &LIGAS[idx] : NULL;
}
int ar_liga_por_slug(const char *esporte, const char *liga) {
  int i;
  if (!esporte || !liga) return -1;
  for (i = 0; i < ar_ligas_n(); i++)
    if (!strcmp(LIGAS[i].esporte, esporte) && !strcmp(LIGAS[i].liga, liga)) return i;
  return -1;
}

// `pat` (np bytes) dentro de [p,fim) ou NULL. Nunca passa de `fim`: uma chave
// ausente nao varre o resto do documento (scoreboards de 200-500 KB a cada 50 s).
static const char *acharEm(const char *p, const char *fim, const char *pat, size_t np) {
  while (p && p + np <= fim) {
    const char *q = memchr(p, pat[0], (size_t)(fim - p));
    if (!q || q + np > fim) return NULL;
    if (!memcmp(q, pat, np)) return q;
    p = q + 1;
  }
  return NULL;
}

// Localiza um objeto filho `"chave":{...}` em [ini,fim), devolvendo inicio e fim.
static int jsObj(const char *ini, const char *fim, const char *chave,
                 const char **oIni, const char **oFim) {
  char pat[96];
  size_t np;
  const char *p = ini, *f;
  if (!ini || !chave) return 0;
  if (!fim) fim = ini + strlen(ini);
  np = (size_t)snprintf(pat, sizeof pat, "\"%s\"", chave);
  if (np >= sizeof pat) return 0;
  while (p < fim) {
    const char *q = acharEm(p, fim, pat, np);
    if (!q) return 0;
    p = q + np;
    while (p < fim && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    if (p >= fim || *p != ':') continue;
    p++;
    while (p < fim && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    if (p >= fim || *p != '{') continue;
    f = js_fim(p);
    if (!f || f > fim) return 0;
    *oIni = p; *oFim = f;
    return 1;
  }
  return 0;
}

static void lerFormaEspacos(const char *raw, char *dst, size_t n) {
  size_t k = 0;
  const char *p = raw;
  if (!dst || !n) return;
  dst[0] = 0;
  if (!raw) return;
  for (; *p && k + 2 < n; p++) {
    char c = (char)toupper((unsigned char)*p);
    if (c == 'W' || c == 'D' || c == 'L' || c == 'T') {
      if (k > 0 && k + 2 < n) dst[k++] = ' ';
      dst[k++] = c;
    }
  }
  dst[k] = 0;
}

static void appendEmissora(char *dst, size_t n, const char *em) {
  size_t cur;
  if (!dst || !n || !em || !em[0]) return;
  if (strstr(dst, em)) return;
  cur = strlen(dst);
  if (cur + strlen(em) + 2 >= n) return;
  if (cur > 0) dst[cur++] = '|';
  snprintf(dst + cur, n - cur, "%s", em);
}

static void lerEmissoras(const char *cIni, const char *cFim, char *dst, size_t n) {
  const char *b;
  dst[0] = 0;
  b = js_array(cIni, cFim, "broadcasts");
  while (b && b < cFim) {
    const char *bf = js_fim(b);
    const char *nm;
    if (!bf || bf > cFim) break;
    nm = js_array(b, bf, "names");
    while (nm && nm < bf) {
      const char *nf = js_fim(nm);
      char buf[64] = "";
      if (!nf || nf > bf) break;
      if (*nm == '"' && js_cadeia(nm, buf, sizeof buf) && buf[0]) appendEmissora(dst, n, buf);
      nm = js_prox(nf);
    }
    b = js_prox(bf);
  }
  b = js_array(cIni, cFim, "geoBroadcasts");
  while (b && b < cFim) {
    const char *bf = js_fim(b);
    const char *mIni, *mFim;
    char buf[64] = "";
    if (!bf || bf > cFim) break;
    if (jsObj(b, bf, "media", &mIni, &mFim) && js_texto(mIni, mFim, "shortName", buf, sizeof buf) && buf[0])
      appendEmissora(dst, n, buf);
    b = js_prox(bf);
  }
}

static void lerUltimoEvento(const char *cIni, const char *cFim, const ArJogo *j, char *dst, size_t n) {
  const char *d = js_array(cIni, cFim, "details");
  char ult[128] = "";
  dst[0] = 0;
  while (d && d < cFim) {
    const char *df = js_fim(d);
    const char *tIni, *tFim, *clkIni, *clkFim, *tmIni, *tmFim;
    char tipo[48] = "", clk[20] = "", atleta[64] = "", tid[24] = "";
    if (!df || df > cFim) break;
    if (jsObj(d, df, "type", &tIni, &tFim)) js_texto(tIni, tFim, "text", tipo, sizeof tipo);
    if (jsObj(d, df, "clock", &clkIni, &clkFim)) js_texto(clkIni, clkFim, "displayValue", clk, sizeof clk);
    if (jsObj(d, df, "team", &tmIni, &tmFim)) js_texto(tmIni, tmFim, "id", tid, sizeof tid);
    {
      const char *ai = js_array(d, df, "athletesInvolved");
      if (ai && ai < df) {
        const char *af = js_fim(ai);
        if (af && af <= df) {
          if (!js_texto(ai, af, "shortName", atleta, sizeof atleta))
            js_texto(ai, af, "displayName", atleta, sizeof atleta);
        }
      }
    }
    if (tipo[0] || atleta[0]) {
      const char *sigla = "";
      if (tid[0]) {
        if (!strcmp(tid, j->casaId)) sigla = j->casaSigla;
        else if (!strcmp(tid, j->foraId)) sigla = j->foraSigla;
      }
      if (clk[0] && atleta[0] && sigla[0])
        snprintf(ult, sizeof ult, "%.32s %.16s \xc2\xb7 %.48s (%.10s)", tipo[0] ? tipo : "Event", clk, atleta, sigla);
      else if (clk[0] && atleta[0])
        snprintf(ult, sizeof ult, "%.32s %.16s \xc2\xb7 %.48s", tipo[0] ? tipo : "Event", clk, atleta);
      else if (atleta[0])
        snprintf(ult, sizeof ult, "%.32s \xc2\xb7 %.48s", tipo[0] ? tipo : "Event", atleta);
      else
        snprintf(ult, sizeof ult, "%.40s %.16s", tipo, clk);
    }
    d = js_prox(df);
  }
  snprintf(dst, n, "%s", ult);
}

static void lerLogoTime(const char *ini, const char *fim, char *dst, size_t n) {
  const char *lg, *lgf;
  if (!dst || !n) return;
  dst[0] = 0;
  if (!ini || !fim || ini >= fim) return;
  if (js_texto(ini, fim, "logo", dst, n) && !strncmp(dst, "http", 4)) return;
  dst[0] = 0;
  lg = js_array(ini, fim, "logos");
  if (lg && lg < fim && (lgf = js_fim(lg)) != NULL && lgf <= fim) {
    if (js_texto(lg, lgf, "href", dst, n) && !strncmp(dst, "http", 4)) return;
    dst[0] = 0;
  }
  {
    const char *fi, *ff;
    if (jsObj(ini, fim, "flag", &fi, &ff)) {
      if (js_texto(fi, ff, "href", dst, n) && !strncmp(dst, "http", 4)) return;
      dst[0] = 0;
    }
  }
}

// Parciais (linescores) e o primeiro lider do competidor (pontos/gols) no lado `lado`.
static void lerParciaisLider(const char *ct, const char *ctf, ArJogo *j, int lado) {
  const char *ls = js_array(ct, ctf, "linescores"), *ld;
  char (*per)[6] = lado ? j->foraPer : j->casaPer;
  int k = 0;
  while (ls && ls < ctf && k < 8) {
    const char *lf = js_fim(ls);
    char dv[8] = "";
    double v;
    if (!lf || lf > ctf) break;
    v = js_num(ls, lf, "value", -1.0);
    if (!js_texto(ls, lf, "displayValue", dv, sizeof dv) && v >= 0.0) snprintf(dv, sizeof dv, "%d", (int)v);
    memcpy(per[k], dv, 5); per[k][5] = 0;
    k++;
    ls = js_prox(lf);
  }
  if (k > j->nPer) j->nPer = k;
  { const char *rc = js_array(ct, ctf, "records");
    if (rc && rc < ctf) {
      const char *rcf = js_fim(rc);
      if (rcf && rcf <= ctf) js_texto(rc, rcf, "summary", lado ? j->foraRec : j->casaRec, sizeof j->casaRec);
    } }
  ld = js_array(ct, ctf, "leaders");
  if (ld && ld < ctf) {
    const char *ldf = js_fim(ld), *l1;
    if (ldf && ldf <= ctf && (l1 = js_array(ld, ldf, "leaders")) != NULL && l1 < ldf) {
      const char *l1f = js_fim(l1), *aIni, *aFim;
      char nm[40] = "", dv[12] = "";
      if (l1f && l1f <= ldf) {
        js_texto(l1, l1f, "displayValue", dv, sizeof dv);
        if (jsObj(l1, l1f, "athlete", &aIni, &aFim) && !js_texto(aIni, aFim, "shortName", nm, sizeof nm))
          js_texto(aIni, aFim, "displayName", nm, sizeof nm);
        if (nm[0]) snprintf(lado ? j->foraLider : j->casaLider, sizeof j->casaLider, "%.34s %.10s", nm, dv);
      }
    }
  }
}

// Le uma competicao de dois lados (futebol, basquete, tenis, luta, etc.) para `j`.
static void lerCompDoisLados(const char *comp, const char *cf, ArJogo *j) {
  const char *stIni, *stFim, *tpIni, *tpFim, *ct;
  char stStr[24] = "", detail[28] = "", cData[48] = "";
  int sideIdx = 0;
  if (js_texto(comp, cf, "date", cData, sizeof cData)) {
    long long ms = js_ms_iso(cData);
    if (ms > 0) j->inicio = (time_t)(ms / 1000LL);
  }
  if (jsObj(comp, cf, "status", &stIni, &stFim)) {
    if (jsObj(stIni, stFim, "type", &tpIni, &tpFim)) {
      js_texto(tpIni, tpFim, "state", stStr, sizeof stStr);
      if (!js_texto(tpIni, tpFim, "shortDetail", detail, sizeof detail))
        js_texto(tpIni, tpFim, "detail", detail, sizeof detail);
    }
    if (!detail[0]) js_texto(stIni, stFim, "displayClock", detail, sizeof detail);
  }
  if (!strcmp(stStr, "in")) j->estado = AR_ST_VIVO;
  else if (!strcmp(stStr, "post")) j->estado = AR_ST_FIM;
  else j->estado = AR_ST_AGENDADO;
  snprintf(j->relogio, sizeof j->relogio, "%s", detail);

  {
    const char *nt = js_array(comp, cf, "notes");
    if (nt && nt < cf) {
      const char *nf = js_fim(nt);
      if (nf && nf <= cf && !j->rodada[0]) js_texto(nt, nf, "headline", j->rodada, sizeof j->rodada);
    }
  }
  {
    const char *vnIni, *vnFim;
    if (jsObj(comp, cf, "venue", &vnIni, &vnFim))
      js_texto(vnIni, vnFim, "fullName", j->estadio, sizeof j->estadio);
  }
  lerEmissoras(comp, cf, j->emissoras, sizeof j->emissoras);

  ct = js_array(comp, cf, "competitors");
  while (ct && ct < cf) {
    const char *ctf = js_fim(ct);
    const char *tmIni = NULL, *tmFim = NULL, *rkIni = NULL, *rkFim = NULL;
    char ha[16] = "", nome[80] = "", sigla[12] = "", tid[24] = "", placar[20] = "", forma[24] = "";
    char logo[160] = "", cor[10] = "", cor2[10] = "";
    int rank = 0, ehCasa;
    if (!ctf || ctf > cf) break;
    js_texto(ct, ctf, "homeAway", ha, sizeof ha);
    if (!js_texto(ct, ctf, "score", placar, sizeof placar)) {
      const char *scIni, *scFim;
      if (jsObj(ct, ctf, "score", &scIni, &scFim))
        js_texto(scIni, scFim, "displayValue", placar, sizeof placar);
    }
    js_texto(ct, ctf, "form", forma, sizeof forma);
    js_texto(ct, ctf, "id", tid, sizeof tid);
    if (jsObj(ct, ctf, "curatedRank", &rkIni, &rkFim)) {
      int r = (int)js_num(rkIni, rkFim, "current", 0);
      if (r > 0 && r < 99) rank = r;
    }
    if (jsObj(ct, ctf, "team", &tmIni, &tmFim)) {
      if (!js_texto(tmIni, tmFim, "shortDisplayName", nome, sizeof nome))
        js_texto(tmIni, tmFim, "displayName", nome, sizeof nome);
      js_texto(tmIni, tmFim, "abbreviation", sigla, sizeof sigla);
      if (!tid[0]) js_texto(tmIni, tmFim, "id", tid, sizeof tid);
      lerLogoTime(tmIni, tmFim, logo, sizeof logo);
      js_texto(tmIni, tmFim, "color", cor, sizeof cor);
      js_texto(tmIni, tmFim, "alternateColor", cor2, sizeof cor2);
    } else if (jsObj(ct, ctf, "athlete", &tmIni, &tmFim)) {
      if (!js_texto(tmIni, tmFim, "shortName", nome, sizeof nome))
        js_texto(tmIni, tmFim, "displayName", nome, sizeof nome);
      lerLogoTime(tmIni, tmFim, logo, sizeof logo);
    }
    if (!sigla[0] && nome[0]) jogos_iniciais(nome, sigla, sizeof sigla);
    ehCasa = !strcmp(ha, "home") || (!ha[0] && sideIdx == 0);
    // Parciais e cestinha do lado que este competidor ocupar (o mesmo teste de baixo).
    { int lado = (ehCasa && !j->casa[0]) ? 0 : (!j->fora[0] ? 1 : -1);
      if (lado >= 0) lerParciaisLider(ct, ctf, j, lado); }
    if (ehCasa && !j->casa[0]) {
      snprintf(j->casa, sizeof j->casa, "%s", nome);
      snprintf(j->casaSigla, sizeof j->casaSigla, "%s", sigla);
      snprintf(j->casaId, sizeof j->casaId, "%s", tid);
      snprintf(j->casaPlacar, sizeof j->casaPlacar, "%s", placar);
      snprintf(j->casaLogo, sizeof j->casaLogo, "%s", logo);
      snprintf(j->casaCor, sizeof j->casaCor, "%s", cor); snprintf(j->casaCor2, sizeof j->casaCor2, "%s", cor2);
      lerFormaEspacos(forma, j->casaForma, sizeof j->casaForma);
      j->casaRank = rank;
    } else if (!j->fora[0]) {
      snprintf(j->fora, sizeof j->fora, "%s", nome);
      snprintf(j->foraSigla, sizeof j->foraSigla, "%s", sigla);
      snprintf(j->foraId, sizeof j->foraId, "%s", tid);
      snprintf(j->foraPlacar, sizeof j->foraPlacar, "%s", placar);
      snprintf(j->foraLogo, sizeof j->foraLogo, "%s", logo);
      snprintf(j->foraCor, sizeof j->foraCor, "%s", cor); snprintf(j->foraCor2, sizeof j->foraCor2, "%s", cor2);
      lerFormaEspacos(forma, j->foraForma, sizeof j->foraForma);
      j->foraRank = rank;
    }
    sideIdx++;
    ct = js_prox(ctf);
  }
  lerUltimoEvento(comp, cf, j, j->evento, sizeof j->evento);
  // Ultimo lance e chance de vitoria (NBA, NFL, NHL, MLB...): situation.lastPlay.
  {
    const char *si, *sf, *lp, *lpf, *pb, *pbf;
    if (jsObj(comp, cf, "situation", &si, &sf) && jsObj(si, sf, "lastPlay", &lp, &lpf)) {
      js_texto_raiz_em(lp, lpf, "text", j->ultimoLance, sizeof j->ultimoLance);   // nao o type.text
      if (jsObj(lp, lpf, "probability", &pb, &pbf)) {
        double v = js_num(pb, pbf, "homeWinPercentage", -1.0);
        if (v >= 0.0 && v <= 1.0) { j->temChance = 1; j->chanceCasa = (int)(v * 100.0 + 0.5); }
      }
    }
  }
}

// Le top 3 pilotos de uma competicao de corrida (F1, IndyCar, NASCAR).
static void lerTopPilotos(const char *comp, const char *cf, ArJogo *j) {
  const char *ct = js_array(comp, cf, "competitors");
  j->nPilotos = 0;
  while (ct && ct < cf && j->nPilotos < 3) {
    const char *ctf = js_fim(ct);
    const char *aIni = NULL, *aFim = NULL, *tIni = NULL, *tFim = NULL;
    char nm[40] = "", gap[20] = "", cor[10] = "";
    if (!ctf || ctf > cf) break;
    if (jsObj(ct, ctf, "athlete", &aIni, &aFim)) {
      if (!js_texto(aIni, aFim, "shortName", nm, sizeof nm))
        js_texto(aIni, aFim, "displayName", nm, sizeof nm);
    }
    if (jsObj(ct, ctf, "team", &tIni, &tFim))
      js_texto(tIni, tFim, "color", cor, sizeof cor);
    if (!js_texto(ct, ctf, "gap", gap, sizeof gap)) {
      if (j->nPilotos == 0) snprintf(gap, sizeof gap, "Leader");
      else snprintf(gap, sizeof gap, "P%d", j->nPilotos + 1);
    }
    if (nm[0]) {
      snprintf(j->piloto[j->nPilotos], sizeof j->piloto[0], "%s", nm);
      snprintf(j->pilotoGap[j->nPilotos], sizeof j->pilotoGap[0], "%s", gap);
      snprintf(j->pilotoCor[j->nPilotos], sizeof j->pilotoCor[0], "%s", cor);
      j->nPilotos++;
    }
    ct = js_prox(ctf);
  }
}

int ar_parse_scoreboard(const char *json, int ligaIdx, ArJogo *out, int max) {
  const ArLigaInfo *li = ar_liga_info(ligaIdx);
  const char *ev;
  int n = 0, esp = li ? li->esp : JG_ESP_OUTRO;
  if (!json || !out || max <= 0) return 0;
  ev = js_array(json, NULL, "events");
  while (ev && n < max) {
    const char *ef = js_fim(ev);
    const char *comp;
    const char *compIni, *evCabFim;
    char evId[32] = "", dataIso[48] = "", evNome[80] = "";
    time_t evInicio = 0;
    if (!ef) break;
    compIni = acharEm(ev, ef, "\"competitions\"", 14);
    evCabFim = compIni ? compIni : ef;
    js_texto(ev, evCabFim, "id", evId, sizeof evId);
    if (!js_texto(ev, evCabFim, "name", evNome, sizeof evNome))
      js_texto(ev, evCabFim, "shortName", evNome, sizeof evNome);
    if (js_texto(ev, evCabFim, "date", dataIso, sizeof dataIso)) {
      long long ms = js_ms_iso(dataIso);
      if (ms > 0) evInicio = (time_t)(ms / 1000LL);
    }

    if (esp == JG_ESP_MOTOR) {
      // Corrida (F1/IndyCar/NASCAR): escolhe a sessao ao vivo ou a corrida principal
      const char *melhorC = NULL, *melhorF = NULL, *c = js_array(ev, ef, "competitions");
      int nSes = 0, achouVivo = 0;
      ArJogo j;
      memset(&j, 0, sizeof j);
      j.ligaIdx = ligaIdx; j.esporte = esp; j.tipoEvento = AR_EV_CORRIDA;
      snprintf(j.id, sizeof j.id, "%s", evId);
      snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
      j.inicio = evInicio;
      while (c && c < ef) {
        const char *cf = js_fim(c);
        const char *stIni, *stFim, *tpIni, *tpFim;
        char stStr[24] = "";
        if (!cf || cf > ef) break;
        nSes++;
        if (jsObj(c, cf, "status", &stIni, &stFim) && jsObj(stIni, stFim, "type", &tpIni, &tpFim))
          js_texto(tpIni, tpFim, "state", stStr, sizeof stStr);
        if (!strcmp(stStr, "in")) { melhorC = c; melhorF = cf; achouVivo = 1; }
        else if (!achouVivo) { melhorC = c; melhorF = cf; }   // a ultima sessao costuma ser a Race
        c = js_prox(cf);
      }
      j.nSessoes = nSes;
      if (melhorC && melhorF) {
        const char *stIni, *stFim, *tpIni, *tpFim, *vnIni, *vnFim;
        char stStr[24] = "", detail[28] = "", cData[48] = "";
        if (js_texto(melhorC, melhorF, "date", cData, sizeof cData)) {
          long long ms = js_ms_iso(cData);
          if (ms > 0) j.inicio = (time_t)(ms / 1000LL);
        }
        if (jsObj(melhorC, melhorF, "status", &stIni, &stFim)) {
          if (jsObj(stIni, stFim, "type", &tpIni, &tpFim)) {
            js_texto(tpIni, tpFim, "state", stStr, sizeof stStr);
            if (!js_texto(tpIni, tpFim, "shortDetail", detail, sizeof detail))
              js_texto(tpIni, tpFim, "detail", detail, sizeof detail);
          }
          if (!detail[0]) js_texto(stIni, stFim, "displayClock", detail, sizeof detail);
        }
        j.estado = !strcmp(stStr, "in") ? AR_ST_VIVO : (!strcmp(stStr, "post") ? AR_ST_FIM : AR_ST_AGENDADO);
        snprintf(j.relogio, sizeof j.relogio, "%s", detail);
        if (jsObj(melhorC, melhorF, "venue", &vnIni, &vnFim))
          js_texto(vnIni, vnFim, "fullName", j.estadio, sizeof j.estadio);
        lerEmissoras(melhorC, melhorF, j.emissoras, sizeof j.emissoras);
        lerTopPilotos(melhorC, melhorF, &j);
      }
      snprintf(j.casa, sizeof j.casa, "%s", evNome[0] ? evNome : (li ? li->nome : "Race"));
      snprintf(j.casaSigla, sizeof j.casaSigla, "%s", li && !strcmp(li->liga, "f1") ? "F1" : "GP");
      snprintf(j.fora, sizeof j.fora, "%s", j.estadio[0] ? j.estadio : (li ? li->nome : ""));
      snprintf(j.rodada, sizeof j.rodada, "%.47s", j.estadio);
      if (j.casa[0]) out[n++] = j;
    } else if (esp == JG_ESP_LUTA) {
      // Card de lutas (UFC/PFL): a luta principal (ao vivo ou ultima do array) vira o cartao
      const char *melhorC = NULL, *melhorF = NULL, *c = js_array(ev, ef, "competitions");
      int nLutas = 0, achouVivo = 0;
      ArJogo j;
      memset(&j, 0, sizeof j);
      j.ligaIdx = ligaIdx; j.esporte = esp; j.tipoEvento = AR_EV_LUTA;
      snprintf(j.id, sizeof j.id, "%s", evId);
      snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
      snprintf(j.rodada, sizeof j.rodada, "%.47s", evNome);
      j.inicio = evInicio;
      while (c && c < ef) {
        const char *cf = js_fim(c);
        const char *stIni, *stFim, *tpIni, *tpFim;
        char stStr[24] = "";
        if (!cf || cf > ef) break;
        nLutas++;
        if (jsObj(c, cf, "status", &stIni, &stFim) && jsObj(stIni, stFim, "type", &tpIni, &tpFim))
          js_texto(tpIni, tpFim, "state", stStr, sizeof stStr);
        if (!strcmp(stStr, "in")) { melhorC = c; melhorF = cf; achouVivo = 1; }
        else if (!achouVivo) { melhorC = c; melhorF = cf; }
        c = js_prox(cf);
      }
      j.nSessoes = nLutas;
      if (melhorC && melhorF) lerCompDoisLados(melhorC, melhorF, &j);
      if (j.casa[0] && j.fora[0]) out[n++] = j;
    } else if (esp == JG_ESP_TENIS) {
      // Tenis (ATP/WTA): varias partidas em groupings[].competitions[] ou ev.competitions[]
      const char *grp = js_array(ev, ef, "groupings");
      int achouGrp = 0;
      while (grp && grp < ef && n < max) {
        const char *gf = js_fim(grp);
        const char *c;
        if (!gf || gf > ef) break;
        achouGrp = 1;
        c = js_array(grp, gf, "competitions");
        while (c && c < gf && n < max) {
          const char *cf = js_fim(c);
          ArJogo j;
          if (!cf || cf > gf) break;
          memset(&j, 0, sizeof j);
          j.ligaIdx = ligaIdx; j.esporte = esp; j.tipoEvento = AR_EV_TENIS;
          snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
          snprintf(j.rodada, sizeof j.rodada, "%.47s", evNome);
          j.inicio = evInicio;
          if (!js_texto(c, cf, "id", j.id, sizeof j.id)) snprintf(j.id, sizeof j.id, "%s", evId);
          lerCompDoisLados(c, cf, &j);
          if (j.casa[0] && j.fora[0]) out[n++] = j;
          c = js_prox(cf);
        }
        grp = js_prox(gf);
      }
      if (!achouGrp) {
        comp = js_array(ev, ef, "competitions");
        while (comp && comp < ef && n < max) {
          const char *cf = js_fim(comp);
          ArJogo j;
          if (!cf || cf > ef) break;
          memset(&j, 0, sizeof j);
          j.ligaIdx = ligaIdx; j.esporte = esp; j.tipoEvento = AR_EV_TENIS;
          snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
          snprintf(j.rodada, sizeof j.rodada, "%.47s", evNome);
          j.inicio = evInicio;
          if (!js_texto(comp, cf, "id", j.id, sizeof j.id)) snprintf(j.id, sizeof j.id, "%s", evId);
          lerCompDoisLados(comp, cf, &j);
          if (j.casa[0] && j.fora[0]) out[n++] = j;
          comp = js_prox(cf);
        }
      }
    } else {
      // Esportes de 2 times (futebol, basquete, NFL, NHL, MLB...)
      ArJogo j;
      memset(&j, 0, sizeof j);
      j.ligaIdx = ligaIdx;
      j.esporte = esp;
      snprintf(j.id, sizeof j.id, "%s", evId);
      snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
      j.inicio = evInicio;
      comp = js_array(ev, ef, "competitions");
      if (comp && comp < ef) {
        const char *cf = js_fim(comp);
        if (cf && cf <= ef) lerCompDoisLados(comp, cf, &j);
      }
      if (j.casa[0] && j.fora[0]) out[n++] = j;
    }
    ev = js_prox(ef);
  }
  return n;
}

// A ESPN manda a NBA de baixo para cima (semente 15 primeiro): cada grupo
// fica na ordem da posicao, estavel (insercao: sao no maximo ~30).
static void ordenarGrupo(ArClassif *v, int n) {
  for (int i = 1; i < n; i++) {
    ArClassif t = v[i];
    int j = i - 1;
    while (j >= 0 && (v[j].pos <= 0 ? 9999 : v[j].pos) > (t.pos <= 0 ? 9999 : t.pos)) { v[j + 1] = v[j]; j--; }
    v[j + 1] = t;
  }
}
static void lerEntriesStandings(const char *ini, const char *fim, const char *grupo, ArClassif *out, int *n, int max) {
  const char *en = js_array(ini, fim, "entries");
  int n0 = *n;
  while (en && en < fim && *n < max) {
    const char *ef = js_fim(en);
    const char *tmIni, *tmFim, *st;
    ArClassif c;
    int semente = 0;
    if (!ef || ef > fim) break;
    memset(&c, 0, sizeof c);
    if (grupo && grupo[0]) snprintf(c.grupo, sizeof c.grupo, "%.39s", grupo);
    if (jsObj(en, ef, "team", &tmIni, &tmFim)) {
      js_texto(tmIni, tmFim, "id", c.id, sizeof c.id);
      if (!js_texto(tmIni, tmFim, "shortDisplayName", c.nome, sizeof c.nome))
        js_texto(tmIni, tmFim, "displayName", c.nome, sizeof c.nome);
      js_texto(tmIni, tmFim, "abbreviation", c.sigla, sizeof c.sigla);
      lerLogoTime(tmIni, tmFim, c.logo, sizeof c.logo);
    }
    st = js_array(en, ef, "stats");
    while (st && st < ef) {
      const char *sf = js_fim(st);
      char nm[40] = "";
      double val;
      if (!sf || sf > ef) break;
      js_texto(st, sf, "name", nm, sizeof nm);
      val = js_num(st, sf, "value", 0);
      // A semente (NBA, NFL) vale mais que o rank; o rank so quando nao ha semente.
      if (!strcmp(nm, "playoffSeed")) { c.pos = (int)val; semente = 1; }
      else if (!strcmp(nm, "rank")) { if (!semente) c.pos = (int)val; }
      else if (!strcmp(nm, "winPercent")) js_texto(st, sf, "displayValue", c.pct, sizeof c.pct);
      else if (!strcmp(nm, "gamesBehind")) js_texto(st, sf, "displayValue", c.gb, sizeof c.gb);
      else if (!strcmp(nm, "gamesPlayed")) c.jogos = (int)val;
      else if (!strcmp(nm, "wins")) c.v = (int)val;
      else if (!strcmp(nm, "ties")) c.e = (int)val;
      else if (!strcmp(nm, "losses")) c.d = (int)val;
      else if (!strcmp(nm, "pointDifferential")) c.saldo = (int)val;
      else if (!strcmp(nm, "points")) c.pontos = (int)val;
      st = js_prox(sf);
    }
    if (!c.pos) c.pos = *n - n0 + 1;
    if (c.pct[0]) c.pontos = 0;   // na NBA "points" e outra coisa (-10.5)
    if (!c.jogos && (c.v || c.e || c.d)) c.jogos = c.v + c.e + c.d;
    if (!c.sigla[0] && c.nome[0]) jogos_iniciais(c.nome, c.sigla, sizeof c.sigla);
    if (c.nome[0]) out[(*n)++] = c;
    en = js_prox(ef);
  }
  ordenarGrupo(out + n0, *n - n0);
}

int ar_parse_standings(const char *json, ArClassif *out, int max) {
  const char *ch, *fim;
  int n = 0;
  if (!json || !out || max <= 0) return 0;
  fim = json + strlen(json);
  ch = js_array(json, fim, "children");
  if (ch) {
    while (ch && ch < fim && n < max) {
      const char *cf = js_fim(ch);
      const char *sIni, *sFim;
      char grp[40] = "";
      if (!cf || cf > fim) break;
      if (jsObj(ch, cf, "standings", &sIni, &sFim)) {
        const char *cabFim = sIni > ch ? sIni : cf;
        if (!js_texto(ch, cabFim, "shortName", grp, sizeof grp))
          js_texto(ch, cabFim, "name", grp, sizeof grp);
        lerEntriesStandings(sIni, sFim, grp, out, &n, max);
      }
      ch = js_prox(cf);
    }
  } else {
    const char *sIni, *sFim;
    if (jsObj(json, fim, "standings", &sIni, &sFim))
      lerEntriesStandings(sIni, sFim, "", out, &n, max);
    else
      lerEntriesStandings(json, fim, "", out, &n, max);
  }
  return n;
}

int ar_parse_teams(const char *json, int ligaIdx, ArTime *out, int max) {
  const char *t, *fim;
  int n = 0;
  if (!json || !out || max <= 0) return 0;
  fim = json + strlen(json);
  t = js_array(json, fim, "teams");
  while (t && t < fim && n < max) {
    const char *tf = js_fim(t);
    const char *oIni = t, *oFim = tf;
    ArTime tm;
    if (!tf || tf > fim) break;
    memset(&tm, 0, sizeof tm);
    tm.ligaIdx = ligaIdx;
    jsObj(t, tf, "team", &oIni, &oFim);
    js_texto(oIni, oFim, "id", tm.id, sizeof tm.id);
    if (!js_texto(oIni, oFim, "shortDisplayName", tm.nome, sizeof tm.nome))
      js_texto(oIni, oFim, "displayName", tm.nome, sizeof tm.nome);
    js_texto(oIni, oFim, "abbreviation", tm.sigla, sizeof tm.sigla);
    lerLogoTime(oIni, oFim, tm.logo, sizeof tm.logo);
    js_texto(oIni, oFim, "color", tm.cor, sizeof tm.cor);
    if (!tm.sigla[0] && tm.nome[0]) jogos_iniciais(tm.nome, tm.sigla, sizeof tm.sigla);
    if (tm.nome[0]) out[n++] = tm;
    t = js_prox(tf);
  }
  return n;
}

int ar_parse_summary(const char *json, const char *eventoId, ArResumo *out) {
  const char *fim, *bxIni, *bxFim, *ke;
  if (!json || !out) return 0;
  memset(out, 0, sizeof *out);
  if (eventoId) snprintf(out->eventoId, sizeof out->eventoId, "%s", eventoId);
  fim = json + strlen(json);

  // Estatisticas de boxscore.teams[0..1].statistics
  if (jsObj(json, fim, "boxscore", &bxIni, &bxFim)) {
    const char *tm = js_array(bxIni, bxFim, "teams");
    int lado = 0;
    while (tm && tm < bxFim && lado < 2) {
      const char *tf = js_fim(tm);
      const char *st;
      int k = 0;
      if (!tf || tf > bxFim) break;
      st = js_array(tm, tf, "statistics");
      while (st && st < tf && k < AR_MAX_ESTAT) {
        const char *sf = js_fim(st);
        char lbl[40] = "", val[20] = "";
        if (!sf || sf > tf) break;
        if (!js_texto(st, sf, "label", lbl, sizeof lbl))
          js_texto(st, sf, "name", lbl, sizeof lbl);
        js_texto(st, sf, "displayValue", val, sizeof val);
        if (lbl[0] && val[0]) {
          if (lado == 0) {
            snprintf(out->estatNome[k], sizeof out->estatNome[k], "%s", lbl);
            snprintf(out->estatCasa[k], sizeof out->estatCasa[k], "%s", val);
            if (k + 1 > out->nEstat) out->nEstat = k + 1;
          } else {
            snprintf(out->estatFora[k], sizeof out->estatFora[k], "%s", val);
          }
          k++;
        }
        st = js_prox(sf);
      }
      lado++;
      tm = js_prox(tf);
    }
  }

  // Lances-chave (keyEvents ou scoringPlays)
  ke = js_array(json, fim, "keyEvents");
  if (!ke) ke = js_array(json, fim, "scoringPlays");
  while (ke && ke < fim && out->nEventos < AR_MAX_EVENTOS) {
    const char *kf = js_fim(ke);
    const char *cIni, *cFim;
    ArEvento ev;
    if (!kf || kf > fim) break;
    memset(&ev, 0, sizeof ev);
    if (jsObj(ke, kf, "clock", &cIni, &cFim))
      js_texto(cIni, cFim, "displayValue", ev.minuto, sizeof ev.minuto);
    if (!js_texto(ke, kf, "shortText", ev.texto, sizeof ev.texto))
      js_texto(ke, kf, "text", ev.texto, sizeof ev.texto);
    if (ev.texto[0]) out->eventos[out->nEventos++] = ev;
    ke = js_prox(kf);
  }
  return out->nEstat > 0 || out->nEventos > 0;
}

// --- CENTRAL DA PARTIDA: o /summary inteiro (ver ArPartida) ------------------
// Tudo por chave da RAIZ de cada objeto (js_valor_raiz_em): o js_texto acha a
// primeira ocorrencia em qualquer profundidade, e num lance "text" existe em
// type{} ANTES do "text" do proprio lance.
static const char *pObj(const char *ini, const char *fim, const char *chave, const char **f) {
  const char *v = ini ? js_valor_raiz_em(ini, fim, chave) : NULL;
  *f = NULL;   // sempre definido: quem chama passa o fim adiante mesmo sem objeto
  if (!v || (*v != '{' && *v != '[')) return NULL;
  *f = js_fim(v);
  return (*f && *f <= fim) ? v : NULL;
}
// Primeiro elemento de um array (v aponta para '['), objeto ou texto.
static const char *pPrim(const char *v, const char *fim) {
  const char *p;
  if (!v || *v != '[') return NULL;
  for (p = v + 1; p < fim && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'); p++) {}
  return p < fim && (*p == '{' || *p == '"') ? p : NULL;
}
// Fim de um elemento: objeto (js_fim) ou texto (depois da aspa de fechamento).
static const char *pFimEl(const char *e) {
  if (*e == '{' || *e == '[') return js_fim(e);
  if (*e != '"') return e;
  for (e++; *e && *e != '"'; e++) if (*e == '\\' && e[1]) e++;
  return *e ? e + 1 : e;
}
static int pTxt(const char *ini, const char *fim, const char *chave, char *dst, size_t n) {
  return ini && js_texto_raiz_em(ini, fim, chave, dst, n);
}
static double pNum(const char *ini, const char *fim, const char *chave, double padrao) {
  const char *v = ini ? js_valor_raiz_em(ini, fim, chave) : NULL;
  if (!v) return padrao;
  if (*v == '"') v++;   // "score":"99" e "score":99
  if ((*v >= '0' && *v <= '9') || *v == '-' || *v == '.') return strtod(v, NULL);
  return padrao;
}
static int pBool(const char *ini, const char *fim, const char *chave) {
  const char *v = ini ? js_valor_raiz_em(ini, fim, chave) : NULL;
  return v && !strncmp(v, "true", 4);
}
// Texto de um filho objeto: obj.chave2 ("team" -> "id").
static int pTxt2(const char *ini, const char *fim, const char *obj, const char *chave, char *dst, size_t n) {
  const char *f, *o = pObj(ini, fim, obj, &f);
  return o && *o == '{' && pTxt(o, f, chave, dst, n);
}
// Lado do time de id `id` (0 casa, 1 fora; -1 = nenhum).
static int pLado(const ArPartida *o, const char *id) {
  if (!id || !id[0]) return -1;
  if (!strcmp(o->lado[0].id, id)) return 0;
  if (!strcmp(o->lado[1].id, id)) return 1;
  return -1;
}
// Junta `s` em `dst` com " · " (sem repetir o que ja esta la).
static void pJuntar(char *dst, size_t n, const char *s) {
  size_t k = strlen(dst);
  if (!s || !s[0] || strstr(dst, s)) return;
  snprintf(dst + k, n - k, "%s%s", k ? " \xc2\xb7 " : "", s);
}
// Copia ate `max` textos de um array de textos em `dst[i]`; devolve quantos.
static int pTextos(const char *v, const char *fim, char *dst, size_t passo, size_t tam, int max) {
  int n = 0;
  const char *e = pPrim(v, fim);
  while (e && e < fim && n < max) {
    const char *f = pFimEl(e);
    if (*e == '"') js_cadeia(e, dst + (size_t)n * passo, tam);
    n++;
    e = js_prox(f);
  }
  return n;
}

static void pCabecalho(const char *json, const char *fim, ArPartida *o) {
  const char *hf, *h = pObj(json, fim, "header", &hf), *cf, *cs, *c, *cEnd, *sf, *s, *tf, *t;
  if (!h || !(cs = pObj(h, hf, "competitions", &cf)) || !(c = pPrim(cs, cf))) return;
  cEnd = js_fim(c);
  if ((s = pObj(c, cEnd, "status", &sf)) != NULL) {
    char st[12] = "";
    o->periodo = (int)pNum(s, sf, "period", 0);
    if ((t = pObj(s, sf, "type", &tf)) != NULL) {
      pTxt(t, tf, "state", st, sizeof st);
      pTxt(t, tf, "shortDetail", o->relogio, sizeof o->relogio);
    }
    o->estado = !strcmp(st, "in") ? AR_ST_VIVO : !strcmp(st, "post") ? AR_ST_FIM : AR_ST_AGENDADO;
  }
  { const char *bf, *b = pObj(c, cEnd, "broadcasts", &bf), *e = pPrim(b, bf);
    while (e && e < bf) {
      const char *ef = pFimEl(e);
      char nm[48] = "";
      if (pTxt2(e, ef, "media", "shortName", nm, sizeof nm)) pJuntar(o->tv, sizeof o->tv, nm);
      e = js_prox(ef);
    } }
  { const char *af, *a = pObj(c, cEnd, "competitors", &af), *e = pPrim(a, af);
    while (e && e < af) {
      const char *ef = pFimEl(e), *tmf, *tm, *lf, *l;
      char ha[8] = "";
      ArPartLado *L;
      pTxt(e, ef, "homeAway", ha, sizeof ha);
      L = &o->lado[!strcmp(ha, "away") ? 1 : 0];
      if ((tm = pObj(e, ef, "team", &tmf)) != NULL) {
        const char *gf, *g;
        pTxt(tm, tmf, "id", L->id, sizeof L->id);
        pTxt(tm, tmf, "abbreviation", L->sigla, sizeof L->sigla);
        pTxt(tm, tmf, "displayName", L->nome, sizeof L->nome);
        if (!pTxt(tm, tmf, "name", L->curto, sizeof L->curto)) memcpy(L->curto, L->sigla, sizeof L->sigla);   // sigla[8] cabe e ja termina em NUL
        pTxt(tm, tmf, "color", L->cor, sizeof L->cor);
        g = pObj(tm, tmf, "logos", &gf);   // em dois passos: a ordem dos argumentos nao e garantida
        if ((g = pPrim(g, gf)) != NULL) pTxt(g, js_fim(g), "href", L->logo, sizeof L->logo);
      }
      pTxt(e, ef, "score", L->placar, sizeof L->placar);
      if ((l = pObj(e, ef, "linescores", &lf)) != NULL) {
        const char *x = pPrim(l, lf);
        while (x && x < lf && L->nPer < AR_P_PERIODOS) {
          const char *xf = pFimEl(x);
          if (!pTxt(x, xf, "displayValue", L->per[L->nPer], sizeof L->per[0])) {
            double v = pNum(x, xf, "value", -1);
            if (v >= 0) snprintf(L->per[L->nPer], sizeof L->per[0], "%d", (int)v);
          }
          L->nPer++;
          x = js_prox(xf);
        }
      }
      if ((l = pObj(e, ef, "record", &lf)) != NULL) {
        const char *x = pPrim(l, lf);
        if (x) pTxt(x, pFimEl(x), "summary", L->recorde, sizeof L->recorde);
      }
      e = js_prox(ef);
    } }
}

static void pBox(const char *json, const char *fim, ArPartida *o) {
  const char *bf, *b = pObj(json, fim, "boxscore", &bf), *af, *a, *e;
  if (!b) return;
  // Estatisticas dos times (a ordem dos times aqui nao e casa/fora: vai pelo id).
  if ((a = pObj(b, bf, "teams", &af)) != NULL)
    for (e = pPrim(a, af); e && e < af; ) {
      const char *ef = pFimEl(e), *sf, *s, *x;
      char id[16] = "";
      int lado, k = 0;
      pTxt2(e, ef, "team", "id", id, sizeof id);
      lado = pLado(o, id);
      if (lado >= 0 && (s = pObj(e, ef, "statistics", &sf)) != NULL)
        for (x = pPrim(s, sf); x && x < sf && k < AR_P_ESTAT; ) {
          const char *xf = pFimEl(x);
          char lbl[32] = "", val[16] = "";
          if (!pTxt(x, xf, "label", lbl, sizeof lbl)) pTxt(x, xf, "name", lbl, sizeof lbl);
          pTxt(x, xf, "displayValue", val, sizeof val);
          if (lbl[0]) {
            if (k >= o->nEst) { snprintf(o->estNome[k], sizeof o->estNome[k], "%s", lbl); o->nEst = k + 1; }
            snprintf(lado ? o->estFora[k] : o->estCasa[k], sizeof o->estCasa[k], "%s", val);
            k++;
          }
          x = js_prox(xf);
        }
      e = js_prox(ef);
    }
  // Atletas: o primeiro grupo de estatisticas de cada time.
  if ((a = pObj(b, bf, "players", &af)) != NULL)
    for (e = pPrim(a, af); e && e < af; ) {
      const char *ef = pFimEl(e), *sf, *s, *g, *gf;
      char id[16] = "";
      int lado;
      pTxt2(e, ef, "team", "id", id, sizeof id);
      lado = pLado(o, id);
      if (lado >= 0 && (s = pObj(e, ef, "statistics", &sf)) != NULL && (g = pPrim(s, sf)) != NULL) {
        ArPartLado *L = &o->lado[lado];
        const char *xf, *x, *at;
        gf = pFimEl(g);
        if (!o->nCols && (x = pObj(g, gf, "labels", &xf)) != NULL)
          o->nCols = pTextos(x, xf, &o->col[0][0], sizeof o->col[0], sizeof o->col[0], AR_P_COLS);
        if ((x = pObj(g, gf, "totals", &xf)) != NULL)
          pTextos(x, xf, &L->tot[0][0], sizeof L->tot[0], sizeof L->tot[0], AR_P_COLS);
        if ((x = pObj(g, gf, "athletes", &xf)) != NULL)
          for (at = pPrim(x, xf); at && at < xf && L->nAtl < AR_P_ATLETAS; ) {
            const char *atf = pFimEl(at), *pf, *p, *stf, *stv;
            ArAtleta *A = &L->atl[L->nAtl];
            if ((p = pObj(at, atf, "athlete", &pf)) != NULL) {
              if (!pTxt(p, pf, "shortName", A->nome, sizeof A->nome)) pTxt(p, pf, "displayName", A->nome, sizeof A->nome);
              pTxt(p, pf, "jersey", A->camisa, sizeof A->camisa);
              pTxt2(p, pf, "position", "abbreviation", A->pos, sizeof A->pos);
            }
            A->titular = pBool(at, atf, "starter");
            A->naoJogou = pBool(at, atf, "didNotPlay");
            if ((stv = pObj(at, atf, "stats", &stf)) != NULL)
              pTextos(stv, stf, &A->est[0][0], sizeof A->est[0], sizeof A->est[0], AR_P_COLS);
            if (A->nome[0]) L->nAtl++;
            at = js_prox(atf);
          }
      }
      e = js_prox(ef);
    }
}

static void pJogadas(const char *json, const char *fim, ArPartida *o, unsigned char *perTodos, int maxTodos, int *nTodos) {
  const char *af, *a = pObj(json, fim, "plays", &af), *e;
  int total = 0, i = 0, pula;
  *nTodos = 0;
  if (a) {
    for (e = pPrim(a, af); e && e < af; e = js_prox(pFimEl(e))) total++;
    pula = total > AR_P_JOGADAS ? total - AR_P_JOGADAS : 0;
    for (e = pPrim(a, af); e && e < af; i++) {
      const char *ef = pFimEl(e);
      int per = 0;
      { const char *pf, *p = pObj(e, ef, "period", &pf); if (p) per = (int)pNum(p, pf, "number", 0); }
      if (i < maxTodos) perTodos[i] = (unsigned char)(per > 0 && per < 255 ? per : 0);
      if (i >= pula) {
        ArJogada *J = &o->jog[o->nJog];
        char id[16] = "";
        memset(J, 0, sizeof *J);
        pTxt(e, ef, "text", J->texto, sizeof J->texto);
        pTxt2(e, ef, "clock", "displayValue", J->rel, sizeof J->rel);
        J->periodo = per;
        J->marca = pBool(e, ef, "scoringPlay");
        J->pontos = (int)pNum(e, ef, "scoreValue", 0);
        J->placarCasa = (int)pNum(e, ef, "homeScore", -1);
        J->placarFora = (int)pNum(e, ef, "awayScore", -1);
        pTxt2(e, ef, "team", "id", id, sizeof id);
        J->lado = pLado(o, id) + 1;
        if (J->texto[0]) o->nJog++;
      }
      e = js_prox(ef);
    }
    o->jogTotal = total;
    *nTodos = total < maxTodos ? total : maxTodos;
    return;
  }
  // Futebol: commentary (o minuto e o texto), "Goal!" marca.
  if ((a = pObj(json, fim, "commentary", &af)) != NULL) {
    for (e = pPrim(a, af); e && e < af; e = js_prox(pFimEl(e))) total++;
    pula = total > AR_P_JOGADAS ? total - AR_P_JOGADAS : 0;
    for (e = pPrim(a, af); e && e < af; i++) {
      const char *ef = pFimEl(e);
      if (i >= pula) {
        ArJogada *J = &o->jog[o->nJog];
        memset(J, 0, sizeof *J);
        J->placarCasa = J->placarFora = -1;
        pTxt(e, ef, "text", J->texto, sizeof J->texto);
        pTxt2(e, ef, "time", "displayValue", J->rel, sizeof J->rel);
        J->marca = !strncmp(J->texto, "Goal!", 5);
        if (J->texto[0]) o->nJog++;
      }
      e = js_prox(ef);
    }
    o->jogTotal = total;
  }
}

// ARREMESSOS COM O LUGAR (visual Estadio, 29/12/2026). Conferido em jogos reais:
// NBA e universitario: `coordinate` e relativa a cesta ATACADA: x 0..50 de lado a
// lado (25 = meio), y em pes da cesta para fora; sem lugar vem um numero enorme.
// NHL: o rinque inteiro, x -99..99 e y -42..42, e os times trocam de lado a cada
// periodo: o lado que cada um ataca sai da soma dos chutes dele naquele periodo.
static void pTiros(const char *json, const char *fim, ArPartida *o) {
  const char *af, *a = pObj(json, fim, "plays", &af), *e;
  int total = 0, i = 0, n = 0, soma[2][8] = { { 0 } }, gelo = -1;
  if (!a) return;
  for (e = pPrim(a, af); e && e < af; e = js_prox(pFimEl(e))) total++;
  for (e = pPrim(a, af); e && e < af; i++) {
    const char *ef = pFimEl(e), *cf, *c;
    char id[16] = "", tipo[32] = "";
    ArTiro T;
    double cx, cy, X, Z;
    int per = 0, pts, val, lado;
    if (!pBool(e, ef, "shootingPlay") || !(c = pObj(e, ef, "coordinate", &cf))) { e = js_prox(ef); continue; }
    cx = pNum(c, cf, "x", -9999); cy = pNum(c, cf, "y", -9999);
    pTxt2(e, ef, "team", "id", id, sizeof id);
    pTxt2(e, ef, "type", "text", tipo, sizeof tipo);
    lado = pLado(o, id);
    { const char *pf, *p = pObj(e, ef, "period", &pf); if (p) per = (int)pNum(p, pf, "number", 0); }
    memset(&T, 0, sizeof T);
    pTxt(e, ef, "text", T.texto, sizeof T.texto);
    pTxt2(e, ef, "clock", "displayValue", T.rel, sizeof T.rel);
    val = (int)pNum(e, ef, "scoreValue", 0);
    pts = (int)pNum(e, ef, "pointsAttempted", 0);
    T.feito = (unsigned char)pBool(e, ef, "scoringPlay");
    e = js_prox(ef);
    if (lado < 0 || cx < -120 || cx > 120 || cy < -120 || cy > 120) continue;
    { int g = !strcmp(tipo, "Shot") || !strcmp(tipo, "Goal") || !strcmp(tipo, "Missed");
      // Hockey marks every play as a shot (hits, face-offs): only the real ones.
      if (gelo < 0) gelo = cx < 0 || !strcmp(tipo, "Face Off") || !strcmp(tipo, "Hit") || !strcmp(tipo, "Blocked") || g;
      if (gelo && !g) continue; }
    if (!gelo && (pts == 1 || (T.feito && val == 1) || strstr(T.texto, "ree throw") || strstr(T.texto, "ree Throw"))) continue;
    if (gelo) { X = cx * 0.47; Z = cy * 50.0 / 85.0; if (per >= 0 && per < 8) soma[lado][per] += cx > 0 ? 1 : -1; }
    else {
      if (cy < -6 || cy > 90) continue;
      X = -41.8 + cy; Z = cx - 25.0;
      if (lado == 1) { X = -X; Z = -Z; }
      if (pts < 2) pts = strstr(T.texto, "three point") || val == 3 ? 3 : 2;
    }
    if (X < -47) X = -47;
    if (X > 47) X = 47;
    if (Z < -25) Z = -25;
    if (Z > 25) Z = 25;
    T.x = (short)(X * 10); T.z = (short)(Z * 10);
    T.lado = (unsigned char)(lado + 1); T.pontos = (unsigned char)(gelo ? 1 : pts); T.periodo = (unsigned char)(per > 0 && per < 100 ? per : 0);
    T.ordem = (short)(total > 1 ? (long)i * 1000 / (total - 1) : 0);
    T.placarCasa = T.placarFora = -1;
    if (n == AR_P_TIROS) { memmove(o->tiro, o->tiro + 1, sizeof o->tiro - sizeof *o->tiro); n--; }
    o->tiro[n++] = T;
  }
  if (gelo == 1)   // each team to its own side of the screen
    for (int k = 0; k < n; k++) {
      ArTiro *T = &o->tiro[k];
      int s = T->periodo < 8 ? soma[T->lado - 1][T->periodo] : 0, r = soma[2 - T->lado][T->periodo < 8 ? T->periodo : 0];
      int dir = s - r;   // > 0: this team attacks the right side in this period
      if ((T->lado == 1 && dir > 0) || (T->lado == 2 && dir < 0)) { T->x = (short)-T->x; T->z = (short)-T->z; }
    }
  o->nTiro = n; o->tiroGelo = gelo == 1;
}

static void pChance(const char *json, const char *fim, ArPartida *o, const unsigned char *perTodos, int nTodos) {
  const char *af, *a = pObj(json, fim, "winprobability", &af), *e;
  int n = 0, i = 0, k = 0;
  if (!a) return;
  for (e = pPrim(a, af); e && e < af; e = js_prox(pFimEl(e))) n++;
  if (n <= 0) return;
  for (e = pPrim(a, af); e && e < af && k < AR_P_WP; i++) {
    const char *ef = pFimEl(e);
    // A amostra k e o lance floor(k*n/AR_P_WP); com menos lances que amostras, todos.
    if (n <= AR_P_WP || i == (int)((long long)k * n / AR_P_WP)) {
      double v = pNum(e, ef, "homeWinPercentage", -1);
      if (v >= 0) {
        int pc = (int)(v * 100.0 + 0.5);
        o->wp[k] = (unsigned char)(pc < 0 ? 0 : pc > 100 ? 100 : pc);
        o->wpPer[k] = (n == nTodos && i < nTodos) ? perTodos[i] : 0;
        k++;
      }
    }
    e = js_prox(ef);
  }
  o->nWp = k;
}

static void pLideres(const char *json, const char *fim, ArPartida *o) {
  const char *af, *a = pObj(json, fim, "leaders", &af), *e;
  for (e = pPrim(a, af); e && e < af; ) {
    const char *ef = pFimEl(e), *cf, *c, *x;
    char id[16] = "";
    int lado;
    pTxt2(e, ef, "team", "id", id, sizeof id);
    lado = pLado(o, id);
    if (lado >= 0 && (c = pObj(e, ef, "leaders", &cf)) != NULL) {
      ArPartLado *L = &o->lado[lado];
      for (x = pPrim(c, cf); x && x < cf && L->nLid < AR_P_LIDERES; ) {
        const char *xf = pFimEl(x), *lf, *l, *p;
        if ((l = pObj(x, xf, "leaders", &lf)) != NULL && (p = pPrim(l, lf)) != NULL) {
          const char *pf = pFimEl(p), *af2, *at;
          int k = L->nLid;
          if (!pTxt(x, xf, "displayName", L->lidCat[k], sizeof L->lidCat[k])) pTxt(x, xf, "name", L->lidCat[k], sizeof L->lidCat[k]);
          pTxt(p, pf, "displayValue", L->lidVal[k], sizeof L->lidVal[k]);
          if ((at = pObj(p, pf, "athlete", &af2)) != NULL &&
              !pTxt(at, af2, "shortName", L->lidNome[k], sizeof L->lidNome[k]))
            pTxt(at, af2, "displayName", L->lidNome[k], sizeof L->lidNome[k]);
          if (L->lidCat[k][0] && L->lidNome[k][0]) L->nLid++;
        }
        x = js_prox(xf);
      }
    }
    e = js_prox(ef);
  }
}

static void pInfo(const char *json, const char *fim, ArPartida *o) {
  const char *gf, *g = pObj(json, fim, "gameInfo", &gf), *vf, *v, *af, *a, *e;
  if (!g) return;
  if ((v = pObj(g, gf, "venue", &vf)) != NULL) {
    char cid[40] = "", uf[16] = "";
    pTxt(v, vf, "fullName", o->local, sizeof o->local);
    pTxt2(v, vf, "address", "city", cid, sizeof cid);
    pTxt2(v, vf, "address", "state", uf, sizeof uf);
    if (!uf[0]) pTxt2(v, vf, "address", "country", uf, sizeof uf);
    snprintf(o->cidade, sizeof o->cidade, "%s%s%s", cid, cid[0] && uf[0] ? ", " : "", uf);
  }
  o->publico = (int)pNum(g, gf, "attendance", 0);
  if ((a = pObj(g, gf, "officials", &af)) != NULL)
    for (e = pPrim(a, af); e && e < af; ) {
      const char *ef = pFimEl(e);
      char nm[48] = "";
      size_t k = strlen(o->juizes);
      if (pTxt(e, ef, "displayName", nm, sizeof nm) && nm[0])
        snprintf(o->juizes + k, sizeof o->juizes - k, "%s%s", k ? ", " : "", nm);
      e = js_prox(ef);
    }
}

static void pSerie(const char *json, const char *fim, ArPartida *o) {
  const char *af, *a = pObj(json, fim, "seasonseries", &af), *s, *sf, *ev, *evf, *e;
  if (!a || !(s = pPrim(a, af))) return;
  sf = pFimEl(s);
  pTxt(s, sf, "summary", o->serie, sizeof o->serie);
  if (!(ev = pObj(s, sf, "events", &evf))) return;
  for (e = pPrim(ev, evf); e && e < evf && o->nSerie < AR_P_SERIE; ) {
    const char *ef = pFimEl(e), *cf, *c, *x;
    ArSerieJogo *J = &o->serieJogos[o->nSerie];
    char dt[32] = "", sg[2][8] = { "", "" }, pl[2][8] = { "", "" };
    int n = 0;
    if (pTxt(e, ef, "date", dt, sizeof dt)) J->quando = (time_t)(js_ms_iso(dt) / 1000);
    { const char *tf, *t = pObj(e, ef, "statusType", &tf); J->feito = t && pBool(t, tf, "completed"); }
    if ((c = pObj(e, ef, "competitors", &cf)) != NULL)
      for (x = pPrim(c, cf); x && x < cf && n < 2; n++) {
        const char *xf = pFimEl(x);
        pTxt2(x, xf, "team", "abbreviation", sg[n], sizeof sg[n]);
        pTxt(x, xf, "score", pl[n], sizeof pl[n]);
        x = js_prox(xf);
      }
    if (sg[0][0] && sg[1][0]) {
      if (J->feito) snprintf(J->titulo, sizeof J->titulo, "%s %s-%s %s", sg[0], pl[0], pl[1], sg[1]);
      else snprintf(J->titulo, sizeof J->titulo, "%s vs %s", sg[0], sg[1]);
      o->nSerie++;
    }
    e = js_prox(ef);
  }
}

static void pLesoes(const char *json, const char *fim, ArPartida *o) {
  const char *af, *a = pObj(json, fim, "injuries", &af), *e;
  for (e = pPrim(a, af); e && e < af; ) {
    const char *ef = pFimEl(e), *lf, *l, *x;
    char id[16] = "";
    int lado;
    pTxt2(e, ef, "team", "id", id, sizeof id);
    lado = pLado(o, id);
    if (lado >= 0 && (l = pObj(e, ef, "injuries", &lf)) != NULL) {
      ArPartLado *L = &o->lado[lado];
      for (x = pPrim(l, lf); x && x < lf && L->nLes < AR_P_LESOES; ) {
        const char *xf = pFimEl(x);
        ArLesao *I = &L->les[L->nLes];
        pTxt2(x, xf, "athlete", "displayName", I->nome, sizeof I->nome);
        pTxt(x, xf, "status", I->status, sizeof I->status);
        pTxt2(x, xf, "details", "type", I->tipo, sizeof I->tipo);
        if (I->nome[0]) L->nLes++;
        x = js_prox(xf);
      }
    }
    e = js_prox(ef);
  }
  // Ultimos 5 (antes do jogo; ao vivo a ESPN nao manda).
  if ((a = pObj(json, fim, "lastFiveGames", &af)) != NULL)
    for (e = pPrim(a, af); e && e < af; ) {
      const char *ef = pFimEl(e), *gf, *g, *x;
      char id[16] = "";
      int lado;
      pTxt2(e, ef, "team", "id", id, sizeof id);
      lado = pLado(o, id);
      if (lado >= 0 && (g = pObj(e, ef, "events", &gf)) != NULL) {
        size_t k = 0;
        for (x = pPrim(g, gf); x && x < gf && k < 5; ) {
          const char *xf = pFimEl(x);
          char r[4] = "";
          if (pTxt(x, xf, "gameResult", r, sizeof r) && r[0]) o->lado[lado].forma[k++] = r[0];
          x = js_prox(xf);
        }
        o->lado[lado].forma[k] = 0;
      }
      e = js_prox(ef);
    }
}

static void pClassif(const char *json, const char *fim, ArPartida *o) {
  const char *sf, *s = pObj(json, fim, "standings", &sf), *gf, *g, *e;
  int grupos = 0;
  if (!s || !(g = pObj(s, sf, "groups", &gf))) return;
  for (e = pPrim(g, gf); e && e < gf && grupos < 2 && o->nClass < AR_P_CLASSIF; grupos++) {
    const char *ef = pFimEl(e), *tf, *t, *nf, *n, *x;
    char cab[56] = "";
    pTxt(e, ef, "header", cab, sizeof cab);
    if (!o->classifTit[0]) snprintf(o->classifTit, sizeof o->classifTit, "%s", cab);
    if (grupos > 0 && cab[0]) {
      ArClassLinha *C = &o->classif[o->nClass++];
      memset(C, 0, sizeof *C);
      C->cab = 1;
      snprintf(C->time, sizeof C->time, "%s", cab);
    }
    if ((t = pObj(e, ef, "standings", &tf)) != NULL && (n = pObj(t, tf, "entries", &nf)) != NULL)
      for (x = pPrim(n, nf); x && x < nf && o->nClass < AR_P_CLASSIF; ) {
        const char *xf = pFimEl(x), *stf, *st, *y;
        ArClassLinha *C = &o->classif[o->nClass];
        char v[8] = "", d[8] = "", em[8] = "";
        memset(C, 0, sizeof *C);
        pTxt(x, xf, "team", C->time, sizeof C->time);
        if ((st = pObj(x, xf, "stats", &stf)) != NULL)
          for (y = pPrim(st, stf); y && y < stf; ) {
            const char *yf = pFimEl(y);
            char nm[24] = "", dv[8] = "";
            pTxt(y, yf, "name", nm, sizeof nm);
            pTxt(y, yf, "displayValue", dv, sizeof dv);
            if (!strcmp(nm, "wins")) snprintf(v, sizeof v, "%s", dv);
            else if (!strcmp(nm, "losses")) snprintf(d, sizeof d, "%s", dv);
            else if (!strcmp(nm, "ties")) snprintf(em, sizeof em, "%s", dv);
            else if (!strcmp(nm, "gamesBehind")) snprintf(C->atras, sizeof C->atras, "%s", dv);
            y = js_prox(yf);
          }
        // Futebol: vitorias-empates-derrotas (o "ties" so vem onde existe empate).
        if (em[0]) snprintf(C->vd, sizeof C->vd, "%s-%s-%s", v, em, d);
        else if (v[0] || d[0]) snprintf(C->vd, sizeof C->vd, "%s-%s", v, d);
        // "Brooklyn" em "Brooklyn Nets"; "LA Lakers" com o curto "Lakers".
        for (int k = 0; k < 2; k++)
          if (C->time[0] && ((o->lado[k].nome[0] && strstr(o->lado[k].nome, C->time)) ||
                             (o->lado[k].curto[0] && strstr(C->time, o->lado[k].curto)))) C->destaque = 1;
        if (C->time[0]) o->nClass++;
        x = js_prox(xf);
      }
    e = js_prox(ef);
  }
}

static void pVideos(const char *json, const char *fim, ArPartida *o) {
  const char *af, *a = pObj(json, fim, "videos", &af), *e;
  for (e = pPrim(a, af); e && e < af && o->nVid < AR_P_VIDEOS; ) {
    const char *ef = pFimEl(e), *lf, *l, *sf, *s;
    ArVideo *V = &o->vid[o->nVid];
    int d = (int)pNum(e, ef, "duration", 0);
    memset(V, 0, sizeof *V);
    pTxt(e, ef, "headline", V->titulo, sizeof V->titulo);
    pTxt(e, ef, "thumbnail", V->thumb, sizeof V->thumb);
    if (d > 0) snprintf(V->dur, sizeof V->dur, "%d:%02d", d / 60, d % 60);
    if ((l = pObj(e, ef, "links", &lf)) != NULL && (s = pObj(l, lf, "source", &sf)) != NULL) {
      if (!pTxt2(s, sf, "HD", "href", V->url, sizeof V->url)) pTxt(s, sf, "href", V->url, sizeof V->url);
    }
    if (V->titulo[0] && !strncmp(V->url, "https://", 8)) o->nVid++;
    e = js_prox(ef);
  }
}

int ar_parse_noticias_clipes(const char *json, int ligaIdx, ArClipe *out, int max) {
  const char *fim, *af, *a, *e;
  int n = 0;
  if (!json || !out || max <= 0) return 0;
  fim = json + strlen(json);
  a = pObj(json, fim, "articles", &af);
  for (e = pPrim(a, af); e && e < af && n < max; ) {
    const char *ef = pFimEl(e), *cf, *c, *x;
    char tipo[16] = "", dt[32] = "";
    ArClipe *C = &out[n];
    memset(C, 0, sizeof *C);
    pTxt(e, ef, "type", tipo, sizeof tipo);
    if (!strcmp(tipo, "Media")) {
      double id = pNum(e, ef, "id", 0);
      if (id > 0) snprintf(C->id, sizeof C->id, "%.0f", id);
      pTxt(e, ef, "headline", C->titulo, sizeof C->titulo);
      { const char *imf, *im = pObj(e, ef, "images", &imf), *i1 = pPrim(im, imf);
        if (i1) pTxt(i1, pFimEl(i1), "url", C->thumb, sizeof C->thumb); }
      if (pTxt(e, ef, "published", dt, sizeof dt)) C->quando = (time_t)(js_ms_iso(dt) / 1000);
      if ((c = pObj(e, ef, "categories", &cf)) != NULL)
        for (x = pPrim(c, cf); x && x < cf && C->nTimes < 2; ) {
          const char *xf = pFimEl(x);
          char t[16] = "";
          if (pTxt(x, xf, "type", t, sizeof t) && !strcmp(t, "team") &&
              pTxt(x, xf, "description", C->times[C->nTimes], sizeof C->times[0]) && C->times[C->nTimes][0]) C->nTimes++;
          x = js_prox(xf);
        }
      C->ligaIdx = ligaIdx;
      if (C->id[0] && C->titulo[0] && !strncmp(C->thumb, "https://", 8)) n++;
    }
    e = js_prox(ef);
  }
  return n;
}

int ar_parse_clipe_url(const char *json, char *url, size_t n, int *duracao) {
  const char *fim, *vf, *v, *v1, *v1f, *lf, *l, *sf, *s;
  if (!json || !url || !n) return 0;
  url[0] = 0;
  if (duracao) *duracao = 0;
  fim = json + strlen(json);
  v = pObj(json, fim, "videos", &vf);
  v1 = v ? pPrim(v, vf) : json;   // /clips/<id> responde {"videos":[{...}]}
  if (!v1) return 0;
  v1f = v ? pFimEl(v1) : fim;
  if (duracao) *duracao = (int)pNum(v1, v1f, "duration", 0);
  if ((l = pObj(v1, v1f, "links", &lf)) != NULL && (s = pObj(l, lf, "source", &sf)) != NULL)
    if (!pTxt2(s, sf, "HD", "href", url, n)) pTxt(s, sf, "href", url, n);
  return !strncmp(url, "https://", 8);
}

int ar_parse_partida(const char *json, const char *eventoId, ArPartida *o) {
  const char *fim;
  unsigned char perTodos[1500];
  int nTodos = 0;
  if (!json || !o) return 0;
  memset(o, 0, sizeof *o);
  if (eventoId) snprintf(o->eventoId, sizeof o->eventoId, "%s", eventoId);
  fim = json + strlen(json);
  pCabecalho(json, fim, o);
  if (!o->lado[0].id[0] || !o->lado[1].id[0]) return 0;
  pBox(json, fim, o);
  pJogadas(json, fim, o, perTodos, (int)sizeof perTodos, &nTodos);
  pChance(json, fim, o, perTodos, nTodos);
  pTiros(json, fim, o);
  pLideres(json, fim, o);
  pInfo(json, fim, o);
  pSerie(json, fim, o);
  pLesoes(json, fim, o);
  pClassif(json, fim, o);
  pVideos(json, fim, o);
  return 1;
}

int ar_detectar_gol(const ArJogo *ant, int nAnt, ArJogo *novo, int nNovo, unsigned agoraMs) {
  int i, k, mudados = 0;
  if (!ant || !novo || nAnt <= 0 || nNovo <= 0) return 0;
  for (i = 0; i < nNovo; i++) {
    if (novo[i].estado != AR_ST_VIVO || !novo[i].id[0]) continue;
    for (k = 0; k < nAnt; k++) {
      if (strcmp(ant[k].id, novo[i].id)) continue;
      int mc = strcmp(ant[k].casaPlacar, novo[i].casaPlacar) != 0 && novo[i].casaPlacar[0];
      int mf = strcmp(ant[k].foraPlacar, novo[i].foraPlacar) != 0 && novo[i].foraPlacar[0];
      if (mc || mf) {
        novo[i].placarMudouEm = agoraMs;
        novo[i].mudouLado = (mc ? 1 : 0) | (mf ? 2 : 0);
        mudados++;
      } else if (ant[k].placarMudouEm && agoraMs - ant[k].placarMudouEm < 4500u) {
        novo[i].placarMudouEm = ant[k].placarMudouEm;
        novo[i].mudouLado = ant[k].mudouLado;
      }
      break;
    }
  }
  return mudados;
}

static int contemPalavra(const char *texto, const char *palavra) {
  size_t np = strlen(palavra);
  const char *p = texto;
  if (np < 3) return 0;
  while ((p = strstr(p, palavra)) != NULL) {
    int antesOk = (p == texto) || p[-1] == ' ';
    int depoisOk = !p[np] || p[np] == ' ';
    if (antesOk && depoisOk) return 1;
    p += np;
  }
  return 0;
}

static int timeCasaEm(const char *textoNorm, const char *timeNorm) {
  char copia[96], *p, *tok;
  int achou = 0;
  if (!textoNorm || !textoNorm[0] || !timeNorm || !timeNorm[0]) return 0;
  if (strlen(timeNorm) >= 4 && strstr(textoNorm, timeNorm)) return 1;
  snprintf(copia, sizeof copia, "%s", timeNorm);
  p = copia;
  while (*p) {
    while (*p == ' ') p++;
    if (!*p) break;
    tok = p;
    while (*p && *p != ' ') p++;
    if (*p) *p++ = 0;
    if (strlen(tok) < 4) continue;
    if (!strcmp(tok, "club") || !strcmp(tok, "city") || !strcmp(tok, "united") ||
        !strcmp(tok, "sport") || !strcmp(tok, "sports") || !strcmp(tok, "real") ||
        !strcmp(tok, "athletic") || !strcmp(tok, "atletico")) continue;
    if (contemPalavra(textoNorm, tok)) { achou = 1; break; }
  }
  return achou;
}

// O "nucleo" do nome de um canal ou emissora ja normalizado (jogos_normalizar):
// sem selos de qualidade em lugar nenhum, sem codigo de pais no comeco ou no
// fim, e sem espacos ("espn 2" e "espn2" ficam iguais). So o nucleo inteiro
// casa a emissora: um pedaco ("fox" em "fox news", "nbc" em "cnbc") nunca.
static int ehSelo(const char *t) {
  static const char *const S[] = { "hd", "fhd", "uhd", "sd", "4k", "8k", "hevc", "h265", "h264", "1080p",
                                   "1080", "720p", "720", "50fps", "60fps", "backup", "vip", "raw", NULL };
  int i;
  for (i = 0; S[i]; i++) if (!strcmp(t, S[i])) return 1;
  return 0;
}
static int ehPais(const char *t) {
  static const char *const P[] = { "us", "usa", "uk", "gb", "ca", "au", "nz", "ie", "es", "esp", "pt", "br", "mx",
                                   "ar", "fr", "fra", "de", "ger", "it", "ita", "nl", "be", "tr", "in", "pk", "ph",
                                   "za", "ng", "ke", "ae", "sa", "qa", "my", "sg", "id", "eng", "latam", NULL };
  int i;
  for (i = 0; P[i]; i++) if (!strcmp(t, P[i])) return 1;
  return 0;
}
static void nucleoNome(const char *norm, char *dst, size_t n) {
  char copia[160], *tok[24];
  int nt = 0, i, ini = 0, fim;
  size_t k = 0;
  char *p;
  if (!dst || !n) return;
  dst[0] = 0;
  snprintf(copia, sizeof copia, "%s", norm ? norm : "");
  p = copia;
  while (*p && nt < 24) {
    char *t;
    while (*p == ' ') p++;
    if (!*p) break;
    t = p;
    while (*p && *p != ' ') p++;
    if (*p) *p++ = 0;
    if (!ehSelo(t)) tok[nt++] = t;   // selos primeiro: "... uk hd" ainda perde o "uk"
  }
  fim = nt;
  if (fim - ini > 1 && ehPais(tok[ini])) ini++;
  if (fim - ini > 1 && ehPais(tok[fim - 1])) fim--;
  for (i = ini; i < fim; i++) {
    const char *t = tok[i];
    for (; *t && k + 1 < n; t++) dst[k++] = *t;
  }
  dst[k] = 0;
}

int ar_casar_iptv(const ArJogo *j, const char *const *canaisNome,
                  const char *const *canaisEpg, int nCanais, int *porEpg) {
  char casaN[96], foraN[96], ligaN[64];
  char ems[6][48];
  int nEm = 0, i, melhor = -1, melhorPts = 0, melhorEpg = 0;
  if (porEpg) *porEpg = 0;
  if (!j || !canaisNome || nCanais <= 0) return -1;
  jogos_normalizar(j->casa, casaN, sizeof casaN);
  jogos_normalizar(j->fora, foraN, sizeof foraN);
  jogos_normalizar(j->liga, ligaN, sizeof ligaN);

  // Quebra lista de emissoras separadas por '|'
  if (j->emissoras[0]) {
    char buf[160], *p = buf, *tok;
    snprintf(buf, sizeof buf, "%s", j->emissoras);
    while (*p && nEm < 6) {
      tok = p;
      while (*p && *p != '|') p++;
      if (*p) *p++ = 0;
      // "ESPN+", "Paramount+": servicos de streaming, nao canais. Sem o "+" o
      // nome viraria o do canal de TV ("espn"), que e outro.
      if (strchr(tok, '+')) continue;
      {
        char norm[64];
        jogos_normalizar(tok, norm, sizeof norm);
        nucleoNome(norm, ems[nEm], sizeof ems[nEm]);
      }
      if (strlen(ems[nEm]) >= 3) nEm++;
    }
  }

  for (i = 0; i < nCanais; i++) {
    char cn[140] = "", ep[180] = "", nuc[140] = "";
    int pts = 0, ehEpg = 0, k;
    if (canaisNome[i] && canaisNome[i][0]) jogos_normalizar(canaisNome[i], cn, sizeof cn);
    if (cn[0] && nEm > 0) nucleoNome(cn, nuc, sizeof nuc);
    if (canaisEpg && canaisEpg[i] && canaisEpg[i][0]) jogos_normalizar(canaisEpg[i], ep, sizeof ep);
    if (!cn[0] && !ep[0]) continue;

    // 1. Ambos os times no EPG ou no nome do canal
    if (ep[0] && timeCasaEm(ep, casaN) && timeCasaEm(ep, foraN)) {
      pts = 120; ehEpg = 1;
    } else if (cn[0] && timeCasaEm(cn, casaN) && timeCasaEm(cn, foraN)) {
      pts = 110; ehEpg = 1;
    } else if (ep[0] && ligaN[0] && strstr(ep, ligaN) &&
               (timeCasaEm(ep, casaN) || timeCasaEm(ep, foraN))) {
      pts = 85; ehEpg = 1;
    }
    // 2. Emissora da ESPN = o nome inteiro do canal (nucleo contra nucleo)
    for (k = 0; k < nEm && pts < 100; k++) {
      if (nuc[0] && !strcmp(nuc, ems[k])) {
        int bpts = 65 + (int)(strlen(ems[k]) > 10 ? 10 : strlen(ems[k]));
        if (bpts > pts) { pts = bpts; ehEpg = 0; }
      }
    }
    if (pts > melhorPts) {
      melhorPts = pts;
      melhor = i;
      melhorEpg = ehEpg;
    }
  }
  if (porEpg) *porEpg = melhorEpg;
  return melhor;
}

void ar_mascarar_placar(int esconder, const char *placar, char *dst, size_t n) {
  if (!dst || !n) return;
  if (esconder) snprintf(dst, n, "\xe2\x80\xa2");
  else snprintf(dst, n, "%s", placar ? placar : "");
}

void ar_ord_pos(int pos, char *dst, size_t n) {
  if (!dst || !n) return;
  if (pos <= 0) { dst[0] = 0; return; }
  snprintf(dst, n, "#%d", pos);   // sem sufixo de idioma ("8th" so existe em ingles)
}

static void limparTab(const char *s, char *dst, size_t n) {
  size_t k = 0;
  for (; s && *s && k + 1 < n; s++) {
    char c = *s;
    dst[k++] = (c == '\t' || c == '\n' || c == '\r') ? ' ' : c;
  }
  dst[k] = 0;
}

char *ar_seguidos_texto(const ArSeguido *v, int n) {
  size_t cap = (size_t)(n > 0 ? n : 1) * 180 + 32, u = 0;
  char *out = malloc(cap);
  int i;
  if (!out) return NULL;
  out[0] = 0;
  for (i = 0; i < n; i++) {
    char c1[48], c2[80], c3[12];
    limparTab(v[i].chave, c1, sizeof c1);
    limparTab(v[i].nome, c2, sizeof c2);
    limparTab(v[i].sigla, c3, sizeof c3);
    u += (size_t)snprintf(out + u, cap - u, "%s\t%s\t%s\t%d\n", c1, c2, c3, v[i].ligaIdx);
    if (u + 2 >= cap) break;
  }
  return out;
}

int ar_seguidos_ler(const char *txt, ArSeguido *out, int max) {
  const char *p = txt;
  int n = 0;
  if (!txt || !out || max <= 0) return 0;
  while (*p && n < max) {
    const char *eol = strchr(p, '\n');
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    char linha[256], *f[4];
    int nf = 0;
    if (len >= sizeof linha) len = sizeof linha - 1;
    memcpy(linha, p, len); linha[len] = 0;
    if (len > 0 && linha[len - 1] == '\r') linha[--len] = 0;
    p = eol ? eol + 1 : p + len;
    if (!linha[0]) continue;
    {
      char *q = linha;
      f[nf++] = q;
      while (*q && nf < 4) {
        if (*q == '\t') { *q++ = 0; f[nf++] = q; }
        else q++;
      }
    }
    if (nf >= 2 && f[0][0] && f[1][0]) {
      memset(&out[n], 0, sizeof out[n]);
      snprintf(out[n].chave, sizeof out[n].chave, "%s", f[0]);
      snprintf(out[n].nome, sizeof out[n].nome, "%s", f[1]);
      if (nf >= 3) snprintf(out[n].sigla, sizeof out[n].sigla, "%s", f[2]);
      if (!out[n].sigla[0]) jogos_iniciais(out[n].nome, out[n].sigla, sizeof out[n].sigla);
      out[n].ligaIdx = nf >= 4 ? atoi(f[3]) : -1;
      n++;
    }
  }
  return n;
}

char *ar_ligas_fav_texto(const unsigned char *fav, int nLigas) {
  size_t cap = (size_t)(nLigas > 0 ? nLigas : 1) * 48 + 32, u = 0;
  char *out = malloc(cap);
  int i;
  if (!out) return NULL;
  // Primeira linha fixa: o arquivo nunca fica vazio, e "nenhuma liga" (a
  // pessoa desligou todas) nao volta a ser "ainda nao escolheu" (o padrao).
  u = (size_t)snprintf(out, cap, "#ligas\n");
  for (i = 0; i < nLigas && i < ar_ligas_n(); i++) {
    if (!fav[i]) continue;
    u += (size_t)snprintf(out + u, cap - u, "%s/%s\n", LIGAS[i].esporte, LIGAS[i].liga);
    if (u + 2 >= cap) break;
  }
  return out;
}

int ar_ligas_fav_ler(const char *txt, unsigned char *fav, int nLigas) {
  const char *p = txt;
  int n = 0;
  if (!fav || nLigas <= 0) return 0;
  memset(fav, 0, (size_t)nLigas);
  if (!txt) return 0;
  while (*p) {
    const char *eol = strchr(p, '\n');
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    char linha[96], *bar;
    if (len >= sizeof linha) len = sizeof linha - 1;
    memcpy(linha, p, len); linha[len] = 0;
    if (len > 0 && linha[len - 1] == '\r') linha[--len] = 0;
    p = eol ? eol + 1 : p + len;
    bar = strchr(linha, '/');
    if (bar) {
      int idx;
      *bar = 0;
      idx = ar_liga_por_slug(linha, bar + 1);
      if (idx >= 0 && idx < nLigas) { fav[idx] = 1; n++; }
    }
  }
  return n;
}

char *ar_lembretes_texto(const ArLembrete *v, int n) {
  // Uma linha cabe em ~480 bytes (chave 48 + titulo 160 + liga 64 + times 2x80 + numeros).
  size_t cap = (size_t)(n > 0 ? n : 1) * 512 + 32, u = 0;
  char *out = malloc(cap);
  int i;
  if (!out) return NULL;
  out[0] = 0;
  for (i = 0; i < n; i++) {
    char c1[48], c2[160], c3[64], c4[80], c5[80];
    limparTab(v[i].chave, c1, sizeof c1);
    limparTab(v[i].titulo, c2, sizeof c2);
    limparTab(v[i].liga, c3, sizeof c3);
    limparTab(v[i].casa, c4, sizeof c4);
    limparTab(v[i].fora, c5, sizeof c5);
    u += (size_t)snprintf(out + u, cap - u, "%s\t%s\t%s\t%s\t%s\t%lld\t%d\t%d\n",
                          c1, c2, c3, c4, c5, (long long)v[i].inicio, v[i].autoSintonia ? 1 : 0,
                          v[i].disparado ? 1 : 0);
    if (u + 2 >= cap) break;
  }
  return out;
}

int ar_lembretes_ler(const char *txt, ArLembrete *out, int max) {
  const char *p = txt;
  int n = 0;
  if (!txt || !out || max <= 0) return 0;
  while (*p && n < max) {
    const char *eol = strchr(p, '\n');
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    char linha[640], *f[8];
    int nf = 0;
    if (len >= sizeof linha) len = sizeof linha - 1;
    memcpy(linha, p, len); linha[len] = 0;
    if (len > 0 && linha[len - 1] == '\r') linha[--len] = 0;
    p = eol ? eol + 1 : p + len;
    if (!linha[0]) continue;
    {
      char *q = linha;
      f[nf++] = q;
      while (*q && nf < 8) {
        if (*q == '\t') { *q++ = 0; f[nf++] = q; }
        else q++;
      }
    }
    if (nf >= 6 && f[0][0]) {
      memset(&out[n], 0, sizeof out[n]);
      snprintf(out[n].chave, sizeof out[n].chave, "%s", f[0]);
      snprintf(out[n].titulo, sizeof out[n].titulo, "%s", f[1]);
      snprintf(out[n].liga, sizeof out[n].liga, "%s", f[2]);
      snprintf(out[n].casa, sizeof out[n].casa, "%s", f[3]);
      snprintf(out[n].fora, sizeof out[n].fora, "%s", f[4]);
      out[n].inicio = (time_t)strtoll(f[5], NULL, 10);
      out[n].autoSintonia = nf >= 7 ? (atoi(f[6]) != 0) : 0;
      out[n].disparado = nf >= 8 ? (atoi(f[7]) != 0) : 0;
      n++;
    }
  }
  return n;
}

int ar_lembretes_podar(ArLembrete *v, int n, time_t agora) {
  int i, k = 0;
  if (!v || n <= 0) return 0;
  for (i = 0; i < n; i++) {
    if (v[i].inicio > 0 && agora > v[i].inicio + AR_LEMBRETE_VALIDADE_S) continue;
    if (k != i) v[k] = v[i];
    k++;
  }
  return k;
}

// --- Team Hub e alertas ---------------------------------------------------------
int ar_id_numerico(const char *s) {
  int n = 0;
  if (!s) return 0;
  for (; *s; s++, n++)
    if (*s < '0' || *s > '9') return 0;
  return n > 0 && n < 20;
}

void ar_chave_time(int ligaIdx, const char *teamId, char *dst, size_t n) {
  if (!dst || !n) return;
  snprintf(dst, n, "%d:%s", ligaIdx, teamId ? teamId : "");
}

static int cmpInicioJogo(const void *a, const void *b) {
  const ArJogo *x = (const ArJogo *)a, *y = (const ArJogo *)b;
  if (x->inicio != y->inicio) return x->inicio < y->inicio ? -1 : 1;
  return strcmp(x->id, y->id);
}

int ar_proximo_do_time(const ArJogo *v, int n, time_t agora) {
  int best = -1;
  for (int i = 0; v && i < n; i++) {
    if (v[i].estado == AR_ST_VIVO) return i;
    if (v[i].estado != AR_ST_AGENDADO || v[i].inicio <= 0 || v[i].inicio < agora - 12 * 3600) continue;
    if (best < 0 || v[i].inicio < v[best].inicio) best = i;
  }
  return best;
}
int ar_janela_time(ArJogo *v, int n, time_t agora, int maxPassados, int maxFuturos) {
  int i, nP = 0, iniP, k = 0, nF = 0;
  if (!v || n <= 0) return 0;
  if (maxPassados < 0) maxPassados = 0;
  if (maxFuturos < 0) maxFuturos = 0;
  qsort(v, (size_t)n, sizeof *v, cmpInicioJogo);
  for (i = 0; i < n; i++) if (v[i].estado == AR_ST_FIM) nP++;
  iniP = nP > maxPassados ? nP - maxPassados : 0;   // ficam os mais recentes
  nP = 0;
  for (i = 0; i < n; i++) {
    int manter = 0;
    if (v[i].estado == AR_ST_FIM) {
      manter = nP >= iniP;
      nP++;
    } else if (v[i].estado == AR_ST_AGENDADO && v[i].inicio > 0 && v[i].inicio < agora - 2 * 86400) {
      manter = 0;   // agendado ha mais de 2 dias e nunca jogado (adiado): fora
    } else if (nF < maxFuturos) {
      manter = 1;
      nF++;
    }
    if (manter) {
      if (k != i) v[k] = v[i];
      k++;
    }
  }
  return k;
}

int ar_jogo_iminente(const ArJogo *g, time_t agora, int janelaSeg) {
  if (!g) return 0;
  if (g->estado == AR_ST_VIVO) return 1;
  if (g->estado != AR_ST_AGENDADO || g->inicio <= 0) return 0;
  return g->inicio <= agora + janelaSeg && g->inicio >= agora - 3 * 3600;
}

// --- Step 7 (Legacy Arena 2): multi-competicao, TheSportsDB, API-Sports, PH EPG ---

static int contemIcase(const char *hay, const char *needle) {
  size_t nl;
  if (!hay || !needle || !needle[0]) return 0;
  nl = strlen(needle);
  for (; *hay; hay++) {
    size_t i = 0;
    while (i < nl && hay[i] &&
           tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) i++;
    if (i == nl) return 1;
  }
  return 0;
}

int ar_parse_multi_comp(const char *json, const char *eventoId, int esp, ArMultiEvento *out) {
  const char *ev, *ef = NULL, *c;
  if (!json || !out) return 0;
  memset(out, 0, sizeof *out);
  if (eventoId) snprintf(out->eventoId, sizeof out->eventoId, "%s", eventoId);
  out->tipoEvento = (esp == JG_ESP_MOTOR) ? AR_EV_CORRIDA : AR_EV_LUTA;

  // Encontra o evento alvo em events[] (ou usa o objeto raiz se for summary).
  ev = js_array(json, NULL, "events");
  if (ev) {
    const char *alvo = NULL, *alvoF = NULL;
    while (ev) {
      const char *f = js_fim(ev);
      char id[32] = "";
      if (!f) break;
      js_texto(ev, f, "id", id, sizeof id);
      if (!eventoId || !eventoId[0] || !strcmp(id, eventoId)) { alvo = ev; alvoF = f; break; }
      ev = js_prox(f);
    }
    if (!alvo) return 0;
    ev = alvo; ef = alvoF;
  } else {
    const char *hIni, *hFim;
    if (jsObj(json, NULL, "header", &hIni, &hFim)) { ev = hIni; ef = hFim; }
    else { ev = json; ef = json + strlen(json); }
  }

  {
    const char *compIni = acharEm(ev, ef, "\"competitions\"", 14);
    const char *evCabFim = compIni ? compIni : ef;
    if (!js_texto(ev, evCabFim, "name", out->titulo, sizeof out->titulo))
      js_texto(ev, evCabFim, "shortName", out->titulo, sizeof out->titulo);
  }
  {
    const char *vnIni, *vnFim;
    if (jsObj(ev, ef, "venue", &vnIni, &vnFim))
      js_texto(vnIni, vnFim, "fullName", out->subtitulo, sizeof out->subtitulo);
  }

  c = js_array(ev, ef, "competitions");
  if (esp == JG_ESP_MOTOR) {
    while (c && c < ef && out->nSessoes < AR_MAX_SESSOES) {
      const char *cf = js_fim(c);
      const char *tpIni, *tpFim, *stIni, *stFim, *stTpIni, *stTpFim, *ct;
      ArSessao s;
      char cData[48] = "", stStr[24] = "", detail[28] = "";
      if (!cf || cf > ef) break;
      memset(&s, 0, sizeof s);
      if (jsObj(c, cf, "type", &tpIni, &tpFim)) {
        if (!js_texto(tpIni, tpFim, "text", s.nome, sizeof s.nome))
          js_texto(tpIni, tpFim, "abbreviation", s.nome, sizeof s.nome);
      }
      if (!s.nome[0]) snprintf(s.nome, sizeof s.nome, "Session %d", out->nSessoes + 1);
      if (contemIcase(s.nome, "race")) s.ehPrincipal = 1;
      if (js_texto(c, cf, "date", cData, sizeof cData)) {
        long long ms = js_ms_iso(cData);
        if (ms > 0) s.inicio = (time_t)(ms / 1000LL);
      }
      if (jsObj(c, cf, "status", &stIni, &stFim)) {
        if (jsObj(stIni, stFim, "type", &stTpIni, &stTpFim)) {
          js_texto(stTpIni, stTpFim, "state", stStr, sizeof stStr);
          if (!js_texto(stTpIni, stTpFim, "shortDetail", detail, sizeof detail))
            js_texto(stTpIni, stTpFim, "detail", detail, sizeof detail);
        }
        if (!detail[0]) js_texto(stIni, stFim, "displayClock", detail, sizeof detail);
      }
      s.estado = !strcmp(stStr, "in") ? AR_ST_VIVO : (!strcmp(stStr, "post") ? AR_ST_FIM : AR_ST_AGENDADO);
      snprintf(s.relogio, sizeof s.relogio, "%s", detail);
      if (!out->subtitulo[0]) {
        const char *vnIni, *vnFim;
        if (jsObj(c, cf, "venue", &vnIni, &vnFim))
          js_texto(vnIni, vnFim, "fullName", out->subtitulo, sizeof out->subtitulo);
      }
      // Lider / vencedor (primeiro competitor)
      ct = js_array(c, cf, "competitors");
      if (ct && ct < cf) {
        const char *ctf = js_fim(ct);
        const char *aIni, *aFim;
        if (ctf && ctf <= cf && jsObj(ct, ctf, "athlete", &aIni, &aFim)) {
          if (!js_texto(aIni, aFim, "shortName", s.casa, sizeof s.casa))
            js_texto(aIni, aFim, "displayName", s.casa, sizeof s.casa);
        }
      }
      if (s.casa[0]) {
        if (contemIcase(s.nome, "qualif")) snprintf(s.fora, sizeof s.fora, "Pole: %.52s", s.casa);
        else snprintf(s.fora, sizeof s.fora, "%.56s P1", s.casa);
      }
      out->sessoes[out->nSessoes++] = s;
      c = js_prox(cf);
    }
  } else {
    // Card de lutas (UFC / PFL): ESPN lista do primeiro prelim ate o Main Event no fim.
    // Mantemos uma janela deslizante das ULTIMAS AR_MAX_SESSOES lutas para nunca cortar
    // o Main Event em cards com mais de 16 lutas, e invertemos para o Main Event ficar em 0.
    ArSessao tmp[AR_MAX_SESSOES];
    int nt = 0, totalLutas = 0, i;
    while (c && c < ef) {
      const char *cf = js_fim(c);
      const char *tpIni, *tpFim, *stIni, *stFim, *stTpIni, *stTpFim, *ct;
      ArSessao s;
      char cData[48] = "", stStr[24] = "", detail[28] = "";
      int lado = 0;
      if (!cf || cf > ef) break;
      memset(&s, 0, sizeof s);
      if (jsObj(c, cf, "type", &tpIni, &tpFim)) {
        if (!js_texto(tpIni, tpFim, "abbreviation", s.peso, sizeof s.peso))
          js_texto(tpIni, tpFim, "text", s.peso, sizeof s.peso);
      }
      if (js_texto(c, cf, "date", cData, sizeof cData)) {
        long long ms = js_ms_iso(cData);
        if (ms > 0) s.inicio = (time_t)(ms / 1000LL);
      }
      if (jsObj(c, cf, "status", &stIni, &stFim)) {
        if (jsObj(stIni, stFim, "type", &stTpIni, &stTpFim)) {
          js_texto(stTpIni, stTpFim, "state", stStr, sizeof stStr);
          if (!js_texto(stTpIni, stTpFim, "shortDetail", detail, sizeof detail))
            js_texto(stTpIni, stTpFim, "detail", detail, sizeof detail);
        }
      }
      s.estado = !strcmp(stStr, "in") ? AR_ST_VIVO : (!strcmp(stStr, "post") ? AR_ST_FIM : AR_ST_AGENDADO);
      snprintf(s.relogio, sizeof s.relogio, "%s", detail);
      ct = js_array(c, cf, "competitors");
      while (ct && ct < cf && lado < 2) {
        const char *ctf = js_fim(ct);
        const char *aIni, *aFim;
        char nm[64] = "";
        if (!ctf || ctf > cf) break;
        if (jsObj(ct, ctf, "athlete", &aIni, &aFim)) {
          if (!js_texto(aIni, aFim, "shortName", nm, sizeof nm))
            js_texto(aIni, aFim, "displayName", nm, sizeof nm);
        }
        if (nm[0]) {
          if (lado == 0) snprintf(s.casa, sizeof s.casa, "%s", nm);
          else snprintf(s.fora, sizeof s.fora, "%s", nm);
          lado++;
        }
        ct = js_prox(ctf);
      }
      if (s.casa[0] && s.fora[0]) {
        totalLutas++;
        if (nt < AR_MAX_SESSOES) tmp[nt++] = s;
        else {
          memmove(tmp, tmp + 1, (size_t)(AR_MAX_SESSOES - 1) * sizeof *tmp);
          tmp[AR_MAX_SESSOES - 1] = s;
        }
      }
      c = js_prox(cf);
    }
    out->nPrelimsExtra = totalLutas > nt ? totalLutas - nt : 0;
    for (i = 0; i < nt; i++) {
      ArSessao s = tmp[nt - 1 - i];
      s.ehPrincipal = (i == 0);
      s.ehPrelim = (i >= 5);
      snprintf(s.nome, sizeof s.nome, "%s", i == 0 ? "Main Event" : (i < 5 ? "Main Card" : "Prelims"));
      out->sessoes[out->nSessoes++] = s;
    }
  }
  return out->nSessoes > 0;
}

int ar_parse_thesportsdb(const char *json, int ligaIdx, ArJogo *out, int max) {
  const ArLigaInfo *li = ar_liga_info(ligaIdx);
  const char *ev;
  int n = 0;
  if (!json || !out || max <= 0) return 0;
  ev = js_array(json, NULL, "events");
  while (ev && n < max) {
    const char *ef = js_fim(ev);
    ArJogo j;
    char ts[48] = "", dt[24] = "", tm[24] = "", st[40] = "", rd[16] = "", evNome[80] = "";
    if (!ef) break;
    memset(&j, 0, sizeof j);
    j.ligaIdx = ligaIdx;
    j.esporte = li ? li->esp : JG_ESP_OUTRO;
    j.somenteAgenda = 1;
    snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
    js_texto(ev, ef, "idEvent", j.id, sizeof j.id);
    js_texto(ev, ef, "strEvent", evNome, sizeof evNome);
    js_texto(ev, ef, "strHomeTeam", j.casa, sizeof j.casa);
    js_texto(ev, ef, "strAwayTeam", j.fora, sizeof j.fora);
    js_texto(ev, ef, "intHomeScore", j.casaPlacar, sizeof j.casaPlacar);
    js_texto(ev, ef, "intAwayScore", j.foraPlacar, sizeof j.foraPlacar);
    js_texto(ev, ef, "strVenue", j.estadio, sizeof j.estadio);
    js_texto(ev, ef, "strStatus", st, sizeof st);
    if (js_texto(ev, ef, "intRound", rd, sizeof rd) && rd[0] && strcmp(rd, "0"))
      snprintf(j.rodada, sizeof j.rodada, "Round %s", rd);

    if (js_texto(ev, ef, "strTimestamp", ts, sizeof ts) && ts[0]) {
      long long ms = js_ms_iso(ts);
      if (ms > 0) j.inicio = (time_t)(ms / 1000LL);
    }
    if (!j.inicio && js_texto(ev, ef, "dateEvent", dt, sizeof dt) && dt[0]) {
      char iso[48];
      js_texto(ev, ef, "strTime", tm, sizeof tm);
      snprintf(iso, sizeof iso, "%.10sT%.8sZ", dt, tm[0] ? tm : "00:00:00");
      {
        long long ms = js_ms_iso(iso);
        if (ms > 0) j.inicio = (time_t)(ms / 1000LL);
      }
    }

    if (contemIcase(st, "finished") || !strcmp(st, "FT") || !strcmp(st, "AOT") ||
        (j.casaPlacar[0] && j.foraPlacar[0])) {
      j.estado = AR_ST_FIM;
      snprintf(j.relogio, sizeof j.relogio, "FT");
    } else {
      j.estado = AR_ST_AGENDADO;
    }

    if (j.esporte == JG_ESP_MOTOR && (!j.casa[0] || !j.fora[0])) {
      j.tipoEvento = AR_EV_CORRIDA;
      snprintf(j.casa, sizeof j.casa, "%s", evNome[0] ? evNome : (li ? li->nome : "MotoGP"));
      snprintf(j.casaSigla, sizeof j.casaSigla, "GP");
      snprintf(j.fora, sizeof j.fora, "%s", j.estadio[0] ? j.estadio : (li ? li->nome : ""));
      if (j.casa[0]) out[n++] = j;
    } else if (j.casa[0] && j.fora[0]) {
      jogos_iniciais(j.casa, j.casaSigla, sizeof j.casaSigla);
      jogos_iniciais(j.fora, j.foraSigla, sizeof j.foraSigla);
      out[n++] = j;
    }
    ev = js_prox(ef);
  }
  return n;
}

int ar_apisports_tem_erro(const char *json) {
  const char *p, *fim;
  if (!json || !json[0]) return 1;
  fim = json + strlen(json);
  p = acharEm(json, fim, "\"errors\"", 8);
  if (!p) return 0;
  p += 8;
  while (p < fim && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
  if (p >= fim || *p != ':') return 0;
  p++;
  while (p < fim && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
  if (p >= fim) return 0;
  if (*p == '[' || *p == '{') {
    char fecha = (*p == '[') ? ']' : '}';
    p++;
    while (p < fim && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    return (p < fim && *p != fecha) ? 1 : 0;
  }
  return (*p == 'n' || *p == 'f') ? 0 : 1;   // null / false = sem erro
}

static int igualIcase(const char *a, const char *b) {
  if (!a || !b) return 0;
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    a++; b++;
  }
  return *a == 0 && *b == 0;
}

int ar_parse_apisports_liga_id(const char *json, const char *siglaLiga) {
  const char *r;
  int melhorId = -1, melhorPts = 0;
  if (!json || !siglaLiga || !siglaLiga[0]) return -1;
  r = js_array(json, NULL, "response");
  while (r) {
    const char *rf = js_fim(r);
    const char *sesIni;
    char nome[96] = "";
    int id, pts = 0, temAtual = 0;
    if (!rf) break;
    // Le id e name no topo do objeto da liga (antes de seasons[])
    sesIni = acharEm(r, rf, "\"seasons\"", 9);
    {
      const char *cabFim = sesIni ? sesIni : rf;
      js_texto(r, cabFim, "name", nome, sizeof nome);
      id = (int)js_num(r, cabFim, "id", 0);
    }
    if (sesIni && acharEm(sesIni, rf, "\"current\":true", 14)) temAtual = 1;
    else if (sesIni && acharEm(sesIni, rf, "\"current\": true", 15)) temAtual = 1;
    if (id > 0 && nome[0]) {
      if (igualIcase(nome, siglaLiga)) pts = 100;
      else if (contemIcase(nome, siglaLiga)) pts = 40;
      if (pts > 0) {
        if (temAtual) pts += 50;
        if (pts > melhorPts) { melhorPts = pts; melhorId = id; }
      }
    }
    r = js_prox(rf);
  }
  return melhorId;
}

int ar_parse_apisports_jogos(const char *json, int ligaIdx, int ehVolei, ArJogo *out, int max) {
  const ArLigaInfo *li = ar_liga_info(ligaIdx);
  const char *r;
  int n = 0;
  if (!json || !out || max <= 0) return 0;
  r = js_array(json, NULL, "response");
  while (r && n < max) {
    const char *rf = js_fim(r);
    const char *stIni, *stFim, *tmIni, *tmFim, *hIni, *hFim, *aIni, *aFim, *scIni, *scFim;
    ArJogo j;
    char stShort[20] = "", dt[48] = "";
    int id;
    if (!rf) break;
    memset(&j, 0, sizeof j);
    j.ligaIdx = ligaIdx;
    j.esporte = li ? li->esp : JG_ESP_BASQUETE;
    j.fonteApiSports = 1;
    snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");

    id = (int)js_num(r, rf, "id", 0);
    if (id > 0) snprintf(j.id, sizeof j.id, "as%d", id);
    j.inicio = (time_t)js_num(r, rf, "timestamp", 0);
    if (!j.inicio && js_texto(r, rf, "date", dt, sizeof dt)) {
      long long ms = js_ms_iso(dt);
      if (ms > 0) j.inicio = (time_t)(ms / 1000LL);
    }

    if (jsObj(r, rf, "status", &stIni, &stFim)) {
      js_texto(stIni, stFim, "short", stShort, sizeof stShort);
      {
        char timer[16] = "";
        js_texto(stIni, stFim, "timer", timer, sizeof timer);
        if (timer[0] && stShort[0]) snprintf(j.relogio, sizeof j.relogio, "%.12s %.12s", stShort, timer);
        else snprintf(j.relogio, sizeof j.relogio, "%s", stShort);
      }
    }
    if (!strcmp(stShort, "Q1") || !strcmp(stShort, "Q2") || !strcmp(stShort, "Q3") ||
        !strcmp(stShort, "Q4") || !strcmp(stShort, "OT") || !strcmp(stShort, "HT") ||
        !strcmp(stShort, "BT") || !strcmp(stShort, "S1") || !strcmp(stShort, "S2") ||
        !strcmp(stShort, "S3") || !strcmp(stShort, "S4") || !strcmp(stShort, "S5") ||
        !strcmp(stShort, "LIVE")) {
      j.estado = AR_ST_VIVO;
    } else if (!strcmp(stShort, "FT") || !strcmp(stShort, "AOT") || !strcmp(stShort, "AET") ||
               !strcmp(stShort, "FIN") || !strcmp(stShort, "AWD") || !strcmp(stShort, "WO")) {
      j.estado = AR_ST_FIM;
    } else {
      // NS, POST/PST (adiado), CANC/ABD (cancelado), SUSP (suspenso) ficam como agendado/nao encerrado.
      j.estado = AR_ST_AGENDADO;
      if (!strcmp(stShort, "CANC") || !strcmp(stShort, "ABD"))
        snprintf(j.relogio, sizeof j.relogio, "Cancelled");
      else if (!strcmp(stShort, "SUSP"))
        snprintf(j.relogio, sizeof j.relogio, "Suspended");
      else if (!strcmp(stShort, "POST") || !strcmp(stShort, "PST"))
        snprintf(j.relogio, sizeof j.relogio, "Postponed");
    }

    if (jsObj(r, rf, "teams", &tmIni, &tmFim)) {
      if (jsObj(tmIni, tmFim, "home", &hIni, &hFim)) {
        js_texto(hIni, hFim, "name", j.casa, sizeof j.casa);
        // Nao copiamos logo (media.api-sports.io nao esta na lista de hosts permitidos).
        {
          int hid = (int)js_num(hIni, hFim, "id", 0);
          if (hid > 0) snprintf(j.casaId, sizeof j.casaId, "%d", hid);
        }
      }
      if (jsObj(tmIni, tmFim, "away", &aIni, &aFim)) {
        js_texto(aIni, aFim, "name", j.fora, sizeof j.fora);
        {
          int aid = (int)js_num(aIni, aFim, "id", 0);
          if (aid > 0) snprintf(j.foraId, sizeof j.foraId, "%d", aid);
        }
      }
    }
    if (jsObj(r, rf, "scores", &scIni, &scFim)) {
      if (ehVolei) {
        double hs = js_num(scIni, scFim, "home", -1.0);
        double as = js_num(scIni, scFim, "away", -1.0);
        if (hs >= 0.0) snprintf(j.casaPlacar, sizeof j.casaPlacar, "%d", (int)hs);
        if (as >= 0.0) snprintf(j.foraPlacar, sizeof j.foraPlacar, "%d", (int)as);
      } else {
        if (jsObj(scIni, scFim, "home", &hIni, &hFim)) {
          double hs = js_num(hIni, hFim, "total", -1.0);
          if (hs >= 0.0) snprintf(j.casaPlacar, sizeof j.casaPlacar, "%d", (int)hs);
        }
        if (jsObj(scIni, scFim, "away", &aIni, &aFim)) {
          double as = js_num(aIni, aFim, "total", -1.0);
          if (as >= 0.0) snprintf(j.foraPlacar, sizeof j.foraPlacar, "%d", (int)as);
        }
      }
    }
    if (j.casa[0] && j.fora[0]) {
      jogos_iniciais(j.casa, j.casaSigla, sizeof j.casaSigla);
      jogos_iniciais(j.fora, j.foraSigla, sizeof j.foraSigla);
      out[n++] = j;
    }
    r = js_prox(rf);
  }
  return n;
}

int ar_parse_apisports_cota(const char *cabecalhos, int *restantes, int *limite) {
  const char *p = cabecalhos;
  int achouRest = 0;
  if (limite && *limite <= 0) *limite = 100;
  if (!cabecalhos) return 0;
  while (*p) {
    const char *eol = strchr(p, '\n');
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    char linha[160];
    if (len >= sizeof linha) len = sizeof linha - 1;
    memcpy(linha, p, len); linha[len] = 0;
    p = eol ? eol + 1 : p + len;
    if (contemIcase(linha, "x-ratelimit-requests-remaining:")) {
      const char *v = strchr(linha, ':');
      if (v) {
        if (restantes) *restantes = atoi(v + 1);
        achouRest = 1;
      }
    } else if (contemIcase(linha, "x-ratelimit-requests-limit:")) {
      const char *v = strchr(linha, ':');
      if (v && limite) {
        int lim = atoi(v + 1);
        if (lim > 0) *limite = lim;
      }
    }
  }
  return achouRest;
}

static int detectarLigaPhTexto(const char *titulo, const char *canal) {
  // Descarta reprises, melhores momentos e programas gravados.
  if (contemIcase(titulo, "replay") || contemIcase(titulo, "encore") ||
      contemIcase(titulo, "rerun") || contemIcase(titulo, "highlights") ||
      contemIcase(titulo, "rewind"))
    return -1;
  if (contemIcase(titulo, "pba") || contemIcase(titulo, "philippine cup") ||
      contemIcase(titulo, "governors cup") || contemIcase(titulo, "commissioner") ||
      contemIcase(canal, "pba rush"))
    return ar_liga_por_slug("basketball", "ph.pba");
  if (contemIcase(titulo, "mpbl") || contemIcase(titulo, "maharlika"))
    return ar_liga_por_slug("basketball", "ph.mpbl");
  if (contemIcase(titulo, "pvl") || contemIcase(titulo, "premier volleyball"))
    return ar_liga_por_slug("volleyball", "ph.pvl");
  if (contemIcase(titulo, "uaap") || contemIcase(canal, "uaap varsity"))
    return ar_liga_por_slug("sports", "ph.uaap");
  // PFL futebol PH so casa com contexto de futebol (nunca PFL MMA).
  if (contemIcase(titulo, "philippines football") ||
      (contemIcase(titulo, "pfl") &&
       (contemIcase(titulo, "football") || contemIcase(titulo, "soccer") ||
        contemIcase(titulo, "kaya") || contemIcase(titulo, "digger") ||
        contemIcase(titulo, "stallion") || contemIcase(titulo, "united city") ||
        contemIcase(titulo, "mendiola") || contemIcase(titulo, "taguig"))))
    return ar_liga_por_slug("soccer", "ph.pfl");
  return -1;
}

int ar_extrair_epg_ph(const ArEpgEntrada *entradas, int nEntradas, time_t agora, ArJogo *out, int max) {
  int i, n = 0;
  if (!entradas || nEntradas <= 0 || !out || max <= 0) return 0;
  for (i = 0; i < nEntradas && n < max; i++) {
    const char *tit = entradas[i].epgTitulo;
    const char *can = entradas[i].canalNome;
    int ligaIdx;
    char a[80] = "", b[80] = "";
    const ArLigaInfo *li;
    ArJogo j;
    if (!tit || !tit[0]) continue;
    ligaIdx = detectarLigaPhTexto(tit, can ? can : "");
    if (ligaIdx < 0) continue;
    li = ar_liga_info(ligaIdx);
    memset(&j, 0, sizeof j);
    j.ligaIdx = ligaIdx;
    j.esporte = li ? li->esp : JG_ESP_OUTRO;
    snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
    snprintf(j.id, sizeof j.id, "epg%d_%lld", ligaIdx, (long long)entradas[i].inicio);
    j.inicio = entradas[i].inicio;
    j.fim = entradas[i].fim;
    if (can && can[0]) snprintf(j.emissoras, sizeof j.emissoras, "%s", can);

    // Tira prefixo "PBA: " / "PVL - " antes de separar os times
    {
      const char *sub = tit;
      const char *col = strchr(tit, ':');
      if (col && (col - tit) < 24) {
        sub = col + 1;
        while (*sub == ' ') sub++;
      }
      if (jogos_lados(sub, a, b, sizeof a) && a[0] && b[0]) {
        snprintf(j.casa, sizeof j.casa, "%s", a);
        snprintf(j.fora, sizeof j.fora, "%s", b);
      } else {
        snprintf(j.casa, sizeof j.casa, "%s", sub);
        snprintf(j.fora, sizeof j.fora, "%s", can ? can : (li ? li->nome : "PH Sports"));
      }
    }
    jogos_iniciais(j.casa, j.casaSigla, sizeof j.casaSigla);
    jogos_iniciais(j.fora, j.foraSigla, sizeof j.foraSigla);

    ar_epg_ph_recalcular_estado(&j, agora);
    out[n++] = j;
  }
  return n;
}

void ar_epg_ph_recalcular_estado(ArJogo *j, time_t agora) {
  if (!j || strncmp(j->id, "epg", 3) != 0) return;
  if (j->inicio > 0 && j->fim > j->inicio && agora >= j->inicio && agora < j->fim) {
    j->estado = AR_ST_VIVO;
    snprintf(j->relogio, sizeof j->relogio, "LIVE");
  } else if (j->fim > 0 && agora >= j->fim) {
    j->estado = AR_ST_FIM;
    snprintf(j->relogio, sizeof j->relogio, "FT");
  } else {
    j->estado = AR_ST_AGENDADO;
    j->relogio[0] = 0;
  }
}

int ar_ph_fontes_padrao(ArPhFonte *out, int max) {
  static const ArPhFonte PAD[5] = {
    { "ph.pba",
      "https://www.youtube.com/@OneSportsPHL|https://www.youtube.com/@PBAOfficial",
      "https://www.facebook.com/pbaofficial" },
    { "ph.mpbl",
      "https://www.youtube.com/@MPBLOfficial",
      "https://www.facebook.com/officialmpbl" },
    { "ph.pvl",
      "https://www.youtube.com/@OneSportsPHL|https://www.youtube.com/@PVLOfficial",
      "https://www.facebook.com/PVLph" },
    { "ph.uaap",
      "https://www.youtube.com/@OneSportsPHL|https://www.youtube.com/@UAAPVarsityChannel",
      "https://www.facebook.com/OneSportsPHL" },
    { "ph.pfl",
      "https://www.youtube.com/@PFLOfficial",
      "https://www.facebook.com/PhilippinesFootballLeague" },
  };
  int n = 5;
  if (!out || max <= 0) return 0;
  if (n > max) n = max;
  memcpy(out, PAD, (size_t)n * sizeof *out);
  return n;
}

char *ar_ph_fontes_texto(const ArPhFonte *v, int n) {
  size_t cap = (size_t)(n > 0 ? n : 1) * 480 + 32, u = 0;
  char *out = malloc(cap);
  int i;
  if (!out) return NULL;
  out[0] = 0;
  for (i = 0; i < n; i++) {
    char c1[24], c2[256], c3[160];
    limparTab(v[i].ligaSlug, c1, sizeof c1);
    limparTab(v[i].ytCanais, c2, sizeof c2);
    limparTab(v[i].fbUrl, c3, sizeof c3);
    u += (size_t)snprintf(out + u, cap - u, "%s\t%s\t%s\n", c1, c2, c3);
    if (u + 2 >= cap) break;
  }
  return out;
}

int ar_ph_fontes_ler(const char *txt, ArPhFonte *out, int max) {
  const char *p = txt;
  int n = 0;
  if (!txt || !out || max <= 0) return 0;
  while (*p && n < max) {
    const char *eol = strchr(p, '\n');
    size_t rawLen = eol ? (size_t)(eol - p) : strlen(p);
    char linha[512], *f[3];
    size_t len = rawLen < sizeof linha ? rawLen : sizeof linha - 1;
    int nf = 0;
    memcpy(linha, p, len); linha[len] = 0;
    if (len > 0 && linha[len - 1] == '\r') linha[--len] = 0;
    p = eol ? eol + 1 : p + rawLen;
    if (!linha[0]) continue;
    {
      char *q = linha;
      f[nf++] = q;
      while (*q && nf < 3) {
        if (*q == '\t') { *q++ = 0; f[nf++] = q; }
        else q++;
      }
    }
    if (nf >= 1 && f[0][0]) {
      memset(&out[n], 0, sizeof out[n]);
      snprintf(out[n].ligaSlug, sizeof out[n].ligaSlug, "%s", f[0]);
      if (nf >= 2) snprintf(out[n].ytCanais, sizeof out[n].ytCanais, "%s", f[1]);
      if (nf >= 3) snprintf(out[n].fbUrl, sizeof out[n].fbUrl, "%s", f[2]);
      n++;
    }
  }
  return n;
}

int ar_filtrar_dia(ArJogo *v, int n, time_t agora, int diaOffset) {
  time_t alvo = agora + (time_t)diaOffset * 86400;
  struct tm alvoTm;
  int i, k = 0;
  if (!v || n <= 0) return 0;
#ifdef _WIN32
  localtime_s(&alvoTm, &alvo);
#else
  localtime_r(&alvo, &alvoTm);
#endif
  for (i = 0; i < n; i++) {
    struct tm jt;
    if (v[i].inicio <= 0) continue;
#ifdef _WIN32
    localtime_s(&jt, &v[i].inicio);
#else
    localtime_r(&v[i].inicio, &jt);
#endif
    if (jt.tm_year == alvoTm.tm_year && jt.tm_yday == alvoTm.tm_yday) {
      if (k != i) v[k] = v[i];
      k++;
    }
  }
  return k;
}

int ar_fb_url_valida(const char *url) {
  const char *h, *fim;
  size_t len;
  char host[128];
  if (!url || strncmp(url, "https://", 8) != 0) return 0;
  h = url + 8;
  fim = h;
  while (*fim && *fim != '/' && *fim != '?' && *fim != '#' && *fim != ':') fim++;
  len = (size_t)(fim - h);
  if (len == 0 || len >= sizeof host) return 0;
  memcpy(host, h, len);
  host[len] = 0;
  {
    size_t i;
    for (i = 0; i < len; i++) host[i] = (char)tolower((unsigned char)host[i]);
  }
  if (!strcmp(host, "facebook.com") || !strcmp(host, "fb.watch")) return 1;
  if (len > 13 && !strcmp(host + len - 13, ".facebook.com")) return 1;
  return 0;
}
