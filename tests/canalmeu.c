// My channels: the grid, and what a change of the list does to what is on.
#include "canalmeu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int ruim;
#define OK(c) do { if (!(c)) { printf("FALHA %s:%d %s\n", __FILE__, __LINE__, #c); ruim++; } } while (0)
static McItem filme(const char *id, int min) { McItem m; memset(&m, 0, sizeof m); m.tipo = 'm'; snprintf(m.imdb, sizeof m.imdb, "%s", id); snprintf(m.titulo, sizeof m.titulo, "F %s", id); m.min = min; return m; }
static McItem serie(const char *id, int min, int a, int b) { McItem m = filme(id, min); m.tipo = 's'; m.nT = 2; m.eps[0] = (unsigned short)a; m.eps[1] = (unsigned short)b; return m; }
int main(void) {
  static McCanal c, d[2];
  McProg p, q, v[20];
  McItem a = filme("tt1", 100), s = serie("tt2", 30, 2, 1), b = filme("tt3", 50);
  long long T = 1800000000LL;
  OK(!mc_prog(&c, T, &p));
  OK(mc_por(&c, -1, &a, T)); OK(mc_por(&c, -1, &s, T)); OK(mc_por(&c, -1, &b, T));
  OK(mc_prog(&c, T, &p) && p.idx == 0 && p.ini == T && p.fim == T + 6000);
  OK(mc_prog(&c, T + 6000, &p) && p.idx == 1 && p.t == 1 && p.e == 1);
  OK(mc_prog(&c, T + 10800 + 6000, &p) && p.t == 1 && p.e == 2);
  OK(mc_prog(&c, T + 2 * 10800 + 6000, &p) && p.t == 2 && p.e == 1);
  OK(mc_prog(&c, T + 3 * 10800 + 6000, &p) && p.t == 1 && p.e == 1);
  OK(mc_prog(&c, T - 1, &p) && p.idx == 2 && p.fim == T);                 // before the beginning too
  OK(mc_janela(&c, T, T + 10800, v, 20) == 3 && v[2].fim == T + 10800);
  // A change never touches what is on.
  { long long t = T + 2 * 10800 + 6000 + 60;
    OK(mc_prog(&c, t, &p));
    mc_tirar(&c, 0, t); OK(mc_prog(&c, t, &q) && q.ini == p.ini && q.t == 2 && q.e == 1 && !strcmp(c.v[q.idx].imdb, "tt2"));
    OK(mc_por(&c, 0, &a, t)); OK(mc_prog(&c, t, &q) && q.ini == p.ini && !strcmp(c.v[q.idx].imdb, "tt2"));
    mc_mover(&c, q.idx, 1, t); OK(mc_prog(&c, t, &q) && q.ini == p.ini && q.t == 2 && !strcmp(c.v[q.idx].imdb, "tt2"));
    mc_misturar(&c, 7, t); OK(c.n == 3 && mc_prog(&c, t, &q) && q.ini == p.ini && !strcmp(c.v[q.idx].imdb, "tt2"));
    mc_tirar(&c, q.idx, t); OK(mc_prog(&c, t, &q) && q.ini == t && c.n == 2);
    mc_tirar(&c, 0, t); mc_tirar(&c, 0, t); OK(!c.n && !mc_prog(&c, t, &q)); }
  // The same show twice: one episode after the other.
  OK(mc_por(&c, -1, &s, T) && mc_por(&c, -1, &s, T) && mc_janela(&c, T, T + 7200, v, 20) == 4);
  OK(v[0].e == 1 && v[1].e == 2 && v[2].t == 2 && v[3].t == 1 && v[3].e == 1);
  snprintf(c.nome, sizeof c.nome, "Domingo"); c.id = 0xabc; c.creditos = 1;
  { char *t = mc_texto(&c, 1); OK(t && mc_ler(t, d, 2) == 1 && d[0].n == 2 && !memcmp(&d[0].v[1], &c.v[1], sizeof c.v[1]) && d[0].id == 0xabc && !strcmp(d[0].nome, "Domingo") && d[0].ini == c.ini); free(t); }
  OK(mc_ler("I\tm\nlixo\nC\t1\nC\t2\t5\t1\tX\nI\tm\t1\txx\t9\t0\t\tT\t\t\n", d, 2) == 1 && d[0].n == 0 && mc_ler(NULL, d, 2) == 0);
  { McItem m;
    const char *J = "{\"backdrop_path\":\"/b.jpg\",\"episode_run_time\":[],\"id\":85271,\"last_episode_to_air\":{\"id\":1,\"name\":\"Fim\",\"episode_number\":4,\"season_number\":2,\"runtime\":38},\"name\":\"Wanda\",\"seasons\":[{\"episode_count\":3,\"season_number\":0},{\"episode_count\":9,\"season_number\":1,\"name\":\"T1\"},{\"episode_count\":8,\"season_number\":2},{\"episode_count\":8,\"season_number\":3}],\"external_ids\":{\"imdb_id\":\"tt9140560\"},\"images\":{\"backdrops\":[],\"logos\":[{\"file_path\":\"/x.svg\"},{\"file_path\":\"/x.png\"}]}}";
    OK(mc_detalhe(J, 's', &m) && !strcmp(m.titulo, "Wanda") && m.min == 38 && m.nT == 2 && m.eps[0] == 9 && m.eps[1] == 4 && !strcmp(m.imdb, "tt9140560") && !strcmp(m.logo, "/x.png") && !strcmp(m.fundo, "/b.jpg") && m.tmdb == 85271);
    OK(mc_detalhe("{\"id\":5,\"title\":\"A\",\"imdb_id\":\"tt5\",\"runtime\":0}", 'm', &m) && m.min == 100);
    OK(!mc_detalhe("{\"id\":5,\"title\":\"A\",\"imdb_id\":null}", 'm', &m) && !mc_detalhe("", 'm', &m) && !mc_detalhe("{\"id\":5,\"name\":\"A\",\"last_episode_to_air\":null}", 's', &m)); }
  if (!ruim) puts("canalmeu: ok");
  return ruim ? 1 : 0;
}
