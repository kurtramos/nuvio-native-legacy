// What a file is, from its name (src/arquivos.c).
#include "../src/arquivos.h"
#include <stdio.h>
#include <string.h>
static int mal;
static void v(const char *a, const char *p, const char *t, int ano, int s, int e, int alt) {
  ArqNome n;
  arq_nome(a, p, &n);
  if (strcmp(n.titulo, t) || n.ano != ano || n.t != s || n.e != e || n.alt != alt) { printf("FALHA %s -> '%s' %d S%dE%d %d\n", a, n.titulo, n.ano, n.t, n.e, n.alt); mal++; }
}
int main(void) {
  v("The.Martian.2015.2160p.UHD.BluRay.x265-GROUP.mkv", "Movies", "The Martian", 2015, 0, 0, 2160);
  v("The Prestige (2006) [1080p].mp4", "", "The Prestige", 2006, 0, 0, 1080);
  v("2001 A Space Odyssey 1968 720p.mkv", "", "2001 A Space Odyssey", 1968, 0, 0, 720);
  v("1917.2019.1080p.mkv", "", "1917", 2019, 0, 0, 1080);
  v("Lost.S01E04.Walkabout.720p.HDTV.mkv", "Lost/Season 1", "Lost", 0, 1, 4, 720);
  v("WandaVision - 1x02 - Don't Touch That Dial.mkv", "", "WandaVision", 0, 1, 2, 0);
  v("04 - Walkabout.mkv", "TV/Lost/Season 1", "Lost", 0, 1, 4, 0);
  v("S02E05.mkv", "Severance (2022)/S02", "Severance", 2022, 2, 5, 0);
  v("[SubsPlease] Frieren - 05 (1080p) [ABCD].mkv", "", "Frieren", 0, 1, 5, 1080);
  v("home video.mp4", "Trips", "home video", 0, 0, 0, 0);
  v("Dune.Part.Two.WEB-DL.mkv", "", "Dune Part Two", 0, 0, 0, 0);
  v("Blade Runner 2049 2017 4K.mkv", "", "Blade Runner 2049", 2017, 0, 0, 2160);
  ArqLista l = { 0 };
  int n = arq_ler("{\"itens\":[{\"n\":\"Lost S01E02.mkv\",\"u\":\"file:///b\",\"p\":\"\",\"t\":5},{\"n\":\"Lost S01E01 1080p.mkv\",\"u\":\"file:///a\",\"p\":\"\",\"t\":5},{\"n\":\"Alien 1979.mkv\",\"u\":\"file:///c\",\"p\":\"\",\"t\":5}]}", &l);
  if (n != 2 || l.o[0].tipo != 'm' || l.o[1].n != 2 || l.o[1].alt != 1080 || l.v[l.o[1].prim].n.e != 1) { printf("FALHA obras %d\n", n); mal++; }
  arq_soltar(&l);
  printf(mal ? "arquivos: %d falha(s)\n" : "arquivos: ok\n", mal);
  return mal != 0;
}
