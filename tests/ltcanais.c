// A grade dos canais do LegacyTube (src/ltcanais.c): igual a cada pergunta, sem buracos, e so com
// o que pode passar num canal.
#include "ltcanais.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static LtItem item(const char *id, long dur, int vivo, int curto) {
  LtItem i;
  memset(&i, 0, sizeof i);
  snprintf(i.id, sizeof i.id, "%s", id);
  snprintf(i.titulo, sizeof i.titulo, "video %s", id);
  i.duracao = dur; i.vivo = vivo; i.curto = curto;
  return i;
}

int main(void) {
  long long dia = 1798502400LL;   // uma meia-noite qualquer
  long dur[40];
  LtcnProg a, b, v[512];

  // Fora: ao vivo, Short, sem duracao, curto demais, longo demais, sem id, repetido.
  { LtItem l[] = { item("a", 600, 0, 0), item("b", 600, 1, 0), item("c", 45, 0, 1), item("d", 0, 0, 0), item("e", -1, 0, 0),
                   item("f", 5, 0, 0), item("g", 9 * 3600, 0, 0), item("", 600, 0, 0), item("a", 600, 0, 0),
                   item("h", 1200, 0, 0), item("i", 300, 0, 0) };
    assert(ltcanais_limpar(l, 11, 40, dur) == 3);
    assert(!strcmp(l[0].id, "a") && !strcmp(l[1].id, "h") && !strcmp(l[2].id, "i"));
    assert(dur[0] == 600 && dur[1] == 1200 && dur[2] == 300);
    assert(ltcanais_limpar(l, 3, 2, dur) == 2); }   // o teto

  // The feed of the subscriptions tells no lengths: the videos come in, live and Shorts stay out.
  { LtItem l[] = { item("a", 0, 0, 0), item("b", 0, 1, 0), item("c", 0, 0, 1), item("d", -1, 0, 0), item("a", 0, 0, 0), item("e", 300, 0, 0) };
    assert(ltcanais_limpar_feed(l, 6, 40, dur) == 3);
    assert(dur[0] == LTCN_SEM_DUR && dur[1] == LTCN_SEM_DUR && dur[2] == 300 && l[0].duracao == 0);
    assert(ltcanais_em(dur, 3, dia, 7, dia + 5000, &a)); }
  // With enough videos of known length, the others stay out as before.
  { LtItem l[] = { item("a", 60, 0, 0), item("b", 70, 0, 0), item("c", 80, 0, 0), item("d", 90, 0, 0), item("e", 0, 0, 0) };
    assert(ltcanais_limpar_feed(l, 5, 40, dur) == 4); }

  // Lista vazia ou estragada: nada, sem laco sem fim.
  assert(!ltcanais_em(dur, 0, dia, 1, dia, &a));
  { long z[2] = { 600, 0 }; assert(!ltcanais_em(z, 2, dia, 1, dia, &a)); assert(!ltcanais_janela(z, 2, dia, 1, dia, dia + 100, v, 8)); }

  // Cada segundo cai num programa que o contem; dentro dele a resposta nao muda.
  { long d[5] = { 754, 1999, 63, 3600, 421 };
    unsigned s = ltcanais_semente("https://www.youtube.com/channel/UCx");
    assert(s == ltcanais_semente("https://www.youtube.com/channel/UCx") && s != ltcanais_semente("feed"));
    for (long long t = dia; t < dia + 2 * LTCN_DIA; t += 37) {
      assert(ltcanais_em(d, 5, dia, s, t, &a));
      assert(a.ini <= t && t < a.fim && a.idx >= 0 && a.idx < 5 && a.fim - a.ini <= d[a.idx]);
      assert(ltcanais_em(d, 5, dia, s, a.fim - 1, &b) && b.idx == a.idx && b.ini == a.ini && b.fim == a.fim);
    }
    // O dia inteiro sem buraco nem sobreposicao, na ordem da lista.
    { int n = ltcanais_janela(d, 5, dia, s, dia, dia + LTCN_DIA, v, 512);
      assert(n > 50 && n < 512 && v[0].ini <= dia && v[n - 1].fim == dia + LTCN_DIA);
      for (int i = 1; i < n; i++) assert(v[i].ini == v[i - 1].fim && v[i].idx == (v[i - 1].idx + 1) % 5); }
    // Passando da meia-noite: segue sem buraco, e o dia novo e o mesmo que o visto dele.
    { int n = ltcanais_janela(d, 5, dia, s, dia + LTCN_DIA - 1800, dia + LTCN_DIA + 7200, v, 64), viu = 0;
      for (int i = 1; i < n; i++) { assert(v[i].ini <= v[i - 1].fim && v[i].fim > v[i - 1].fim); viu |= v[i - 1].fim == dia + LTCN_DIA; }
      assert(viu);
      for (int i = 0; i < n; i++) if (v[i].fim > dia + LTCN_DIA) {
        long long t = v[i].ini > dia + LTCN_DIA ? v[i].ini : dia + LTCN_DIA;
        assert(ltcanais_em(d, 5, dia + LTCN_DIA, s, t, &b) && b.idx == v[i].idx && b.fim == v[i].fim);
      } }
    // Outro dia, outra hora.
    { int muda = 0;
      for (int k = 1; k <= 5; k++) { ltcanais_em(d, 5, dia, s, dia, &a); ltcanais_em(d, 5, dia, s, dia + k * LTCN_DIA, &b);
        muda |= a.idx != b.idx || a.ini + k * LTCN_DIA != b.ini; }
      assert(muda); }
    // Quem voltou ao comeco: ele e os seguintes, a partir de agora.
    { int n = ltcanais_segue(d, 5, 3, dia + 100, 3500, dia + 6000, v, 8);
      assert(n >= 3 && v[0].idx == 3 && v[0].ini == dia + 100 && v[0].fim == dia + 3600);
      assert(v[1].idx == 4 && v[1].ini == v[0].fim && v[1].fim == v[1].ini + 421 && v[2].idx == 0);
      assert(!ltcanais_segue(d, 5, 7, dia, 0, dia + 10, v, 8)); } }

  // Um video so: passa em volta.
  { long d[1] = { 600 }; int n = ltcanais_janela(d, 1, dia, 9, dia + 60, dia + 3660, v, 32);
    assert(n >= 6 && v[0].idx == 0 && v[1].ini == v[0].fim); }
  puts("ltcanais: ok");
  return 0;
}
