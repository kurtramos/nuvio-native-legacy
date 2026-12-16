// Ver arena_texto.h.
#include "arena_texto.h"
#include "js.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const ArLigaInfo LIGAS[] = {
  { "soccer",     "eng.1",          "Premier League",       JG_ESP_FUTEBOL,   1 },
  { "soccer",     "eng.2",          "English Championship", JG_ESP_FUTEBOL,   1 },
  { "soccer",     "uefa.champions", "Champions League",     JG_ESP_FUTEBOL,   1 },
  { "soccer",     "esp.1",          "La Liga",              JG_ESP_FUTEBOL,   1 },
  { "soccer",     "ita.1",          "Serie A",              JG_ESP_FUTEBOL,   0 },
  { "soccer",     "ger.1",          "Bundesliga",           JG_ESP_FUTEBOL,   0 },
  { "soccer",     "fra.1",          "Ligue 1",              JG_ESP_FUTEBOL,   0 },
  { "soccer",     "bra.1",          "Brasileirão",          JG_ESP_FUTEBOL,   0 },
  { "soccer",     "tur.1",          "Süper Lig",            JG_ESP_FUTEBOL,   0 },
  { "soccer",     "usa.1",          "MLS",                  JG_ESP_FUTEBOL,   0 },
  { "basketball", "nba",            "NBA",                  JG_ESP_BASQUETE,  1 },
  { "basketball", "wnba",           "WNBA",                 JG_ESP_BASQUETE,  0 },
  { "football",   "nfl",            "NFL",                  JG_ESP_AMERICANO, 1 },
  { "hockey",     "nhl",            "NHL",                  JG_ESP_HOQUEI,    0 },
  { "baseball",   "mlb",            "MLB",                  JG_ESP_BEISEBOL,  0 },
  { "tennis",     "atp",            "ATP Tour",             JG_ESP_TENIS,     1 },
  { "tennis",     "wta",            "WTA Tour",             JG_ESP_TENIS,     0 },
  { "mma",        "ufc",            "UFC",                  JG_ESP_LUTA,      1 },
  { "racing",     "f1",             "Formula 1",            JG_ESP_MOTOR,     0 },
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

int ar_parse_scoreboard(const char *json, int ligaIdx, ArJogo *out, int max) {
  const ArLigaInfo *li = ar_liga_info(ligaIdx);
  const char *ev;
  int n = 0;
  if (!json || !out || max <= 0) return 0;
  ev = js_array(json, NULL, "events");
  while (ev && n < max) {
    const char *ef = js_fim(ev);
    const char *comp, *cf, *stIni, *stFim, *tpIni, *tpFim, *ct;
    ArJogo j;
    char dataIso[48] = "", stStr[24] = "", detail[28] = "";
    int sideIdx = 0;
    if (!ef) break;
    memset(&j, 0, sizeof j);
    j.ligaIdx = ligaIdx;
    j.esporte = li ? li->esp : JG_ESP_OUTRO;
    snprintf(j.liga, sizeof j.liga, "%s", li ? li->nome : "");
    js_texto(ev, ef, "id", j.id, sizeof j.id);
    if (js_texto(ev, ef, "date", dataIso, sizeof dataIso)) {
      long long ms = js_ms_iso(dataIso);
      if (ms > 0) j.inicio = (time_t)(ms / 1000LL);
    }
    comp = js_array(ev, ef, "competitions");
    if (comp && comp < ef && (cf = js_fim(comp)) != NULL && cf <= ef) {
      if (jsObj(comp, cf, "status", &stIni, &stFim)) {
        if (jsObj(stIni, stFim, "type", &tpIni, &tpFim)) {
          js_texto(tpIni, tpFim, "state", stStr, sizeof stStr);
          if (!js_texto(tpIni, tpFim, "shortDetail", detail, sizeof detail))
            js_texto(tpIni, tpFim, "detail", detail, sizeof detail);
        }
        if (!detail[0]) js_texto(stIni, stFim, "displayClock", detail, sizeof detail);
      }
      if (!strcmp(stStr, "in")) j.estado = AR_ST_VIVO;
      else if (!strcmp(stStr, "post")) j.estado = AR_ST_FIM;
      else j.estado = AR_ST_AGENDADO;
      snprintf(j.relogio, sizeof j.relogio, "%s", detail);

      {
        const char *nt = js_array(comp, cf, "notes");
        if (nt && nt < cf) {
          const char *nf = js_fim(nt);
          if (nf && nf <= cf) js_texto(nt, nf, "headline", j.rodada, sizeof j.rodada);
        }
      }
      {
        const char *vnIni, *vnFim;
        if (jsObj(comp, cf, "venue", &vnIni, &vnFim))
          js_texto(vnIni, vnFim, "fullName", j.estadio, sizeof j.estadio);
      }
      lerEmissoras(comp, cf, j.emissoras, sizeof j.emissoras);

      ct = js_array(comp, cf, "competitors");
      while (ct && ct < cf) {
        const char *ctf = js_fim(ct);
        const char *tmIni = NULL, *tmFim = NULL, *rkIni = NULL, *rkFim = NULL;
        char ha[16] = "", nome[80] = "", sigla[12] = "", tid[24] = "", placar[20] = "", forma[24] = "";
        char logo[160] = "", cor[10] = "";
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
        } else if (jsObj(ct, ctf, "athlete", &tmIni, &tmFim)) {
          if (!js_texto(tmIni, tmFim, "shortName", nome, sizeof nome))
            js_texto(tmIni, tmFim, "displayName", nome, sizeof nome);
          lerLogoTime(tmIni, tmFim, logo, sizeof logo);
        }
        if (!sigla[0] && nome[0]) jogos_iniciais(nome, sigla, sizeof sigla);
        ehCasa = !strcmp(ha, "home") || (!ha[0] && sideIdx == 0);
        if (ehCasa && !j.casa[0]) {
          snprintf(j.casa, sizeof j.casa, "%s", nome);
          snprintf(j.casaSigla, sizeof j.casaSigla, "%s", sigla);
          snprintf(j.casaId, sizeof j.casaId, "%s", tid);
          snprintf(j.casaPlacar, sizeof j.casaPlacar, "%s", placar);
          snprintf(j.casaLogo, sizeof j.casaLogo, "%s", logo);
          snprintf(j.casaCor, sizeof j.casaCor, "%s", cor);
          lerFormaEspacos(forma, j.casaForma, sizeof j.casaForma);
          j.casaRank = rank;
        } else if (!j.fora[0]) {
          snprintf(j.fora, sizeof j.fora, "%s", nome);
          snprintf(j.foraSigla, sizeof j.foraSigla, "%s", sigla);
          snprintf(j.foraId, sizeof j.foraId, "%s", tid);
          snprintf(j.foraPlacar, sizeof j.foraPlacar, "%s", placar);
          snprintf(j.foraLogo, sizeof j.foraLogo, "%s", logo);
          snprintf(j.foraCor, sizeof j.foraCor, "%s", cor);
          lerFormaEspacos(forma, j.foraForma, sizeof j.foraForma);
          j.foraRank = rank;
        }
        sideIdx++;
        ct = js_prox(ctf);
      }
      lerUltimoEvento(comp, cf, &j, j.evento, sizeof j.evento);
    }
    if (j.casa[0] && j.fora[0]) out[n++] = j;
    ev = js_prox(ef);
  }
  return n;
}

static void lerEntriesStandings(const char *ini, const char *fim, ArClassif *out, int *n, int max) {
  const char *en = js_array(ini, fim, "entries");
  while (en && en < fim && *n < max) {
    const char *ef = js_fim(en);
    const char *tmIni, *tmFim, *st;
    ArClassif c;
    if (!ef || ef > fim) break;
    memset(&c, 0, sizeof c);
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
      if (!strcmp(nm, "rank") || !strcmp(nm, "playoffSeed")) c.pos = (int)val;
      else if (!strcmp(nm, "gamesPlayed")) c.jogos = (int)val;
      else if (!strcmp(nm, "wins")) c.v = (int)val;
      else if (!strcmp(nm, "ties")) c.e = (int)val;
      else if (!strcmp(nm, "losses")) c.d = (int)val;
      else if (!strcmp(nm, "pointDifferential")) c.saldo = (int)val;
      else if (!strcmp(nm, "points")) c.pontos = (int)val;
      st = js_prox(sf);
    }
    if (!c.pos) c.pos = *n + 1;
    if (!c.jogos && (c.v || c.e || c.d)) c.jogos = c.v + c.e + c.d;
    if (!c.sigla[0] && c.nome[0]) jogos_iniciais(c.nome, c.sigla, sizeof c.sigla);
    if (c.nome[0]) out[(*n)++] = c;
    en = js_prox(ef);
  }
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
      if (!cf || cf > fim) break;
      if (jsObj(ch, cf, "standings", &sIni, &sFim))
        lerEntriesStandings(sIni, sFim, out, &n, max);
      ch = js_prox(cf);
    }
  } else {
    const char *sIni, *sFim;
    if (jsObj(json, fim, "standings", &sIni, &sFim))
      lerEntriesStandings(sIni, sFim, out, &n, max);
    else
      lerEntriesStandings(json, fim, out, &n, max);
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
