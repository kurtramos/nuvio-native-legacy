// tests/ltbib.sh: a biblioteca do LegacyTube (src/ltbib.c) — inscricoes,
// historico com retomada, Assistir depois, e o arquivo que o LegaSync leva.
#include "../src/ltbib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

static LtItem item(const char *id, const char *tit) {
  LtItem it;
  memset(&it, 0, sizeof it);
  snprintf(it.id, sizeof it.id, "%s", id);
  snprintf(it.titulo, sizeof it.titulo, "%s", tit);
  snprintf(it.canal, sizeof it.canal, "Canal\tcom tab");
  snprintf(it.canalUrl, sizeof it.canalUrl, "https://www.youtube.com/channel/UC123");
  snprintf(it.capa, sizeof it.capa, "https://i.ytimg.com/%s.jpg", id);
  it.duracao = 600;
  return it;
}

int main(void) {
  LtBib *b = malloc(sizeof *b), *c = malloc(sizeof *c);
  LtItem a = item("aaaaaaaaaaa", "Primeiro"), z = item("zzzzzzzzzzz", "Segundo\ncom quebra");
  char *txt, *urls;
  ltbib_zerar(b);
  OK(b->qualidade == 1080 && !b->nHist, "vazia: 1080p, nada no historico");

  ltbib_hist_registrar(b, LT_VIDEOS, &a, 100, 600, 1000);
  ltbib_hist_registrar(b, LT_VIDEOS, &z, 0, 0, 1001);
  ltbib_hist_registrar(b, LT_VIDEOS, &a, 250, 600, 1002);
  OK(b->nHist == 2 && !strcmp(b->hist[0].it.id, a.id) && b->hist[0].pos == 250, "historico: visto de novo sobe com o ponto novo");
  OK(b->hist[1].dur == 600, "historico: sem duracao do player usa a do item");
  { LtItem semNada = item("aaaaaaaaaaa", ""); semNada.capa[0] = 0; semNada.duracao = 0;
    ltbib_hist_registrar(b, LT_VIDEOS, &semNada, 260, 600, 1003);
    OK(!strcmp(b->hist[0].it.titulo, "Primeiro") && b->hist[0].it.capa[0] && b->hist[0].it.duracao == 600,
       "historico: item sem detalhe nao apaga titulo/capa/duracao"); }

  OK(ltbib_retomada(250, 600) == 250, "retomada no meio");
  OK(ltbib_retomada(10, 600) == 0, "nada antes de 30 s");
  OK(ltbib_retomada(580, 600) == 0, "nada nos ultimos 30 s");
  OK(ltbib_retomada(3500, 3600) == 0, "nada depois de 95%");
  OK(ltbib_retomada(100, 0) == 0, "duracao desconhecida nao retoma");

  OK(ltbib_depois_alternar(b, LT_VIDEOS, &z, 5) == 1 && ltbib_depois_tem(b, z.id), "assistir depois: entra");
  OK(ltbib_sub_alternar(b, a.canalUrl, "Canal", "") == 1 && ltbib_sub_tem(b, a.canalUrl), "inscricao: entra");
  b->qualidade = ltbib_qualidade_proxima(b->qualidade);
  OK(b->qualidade == 720 && ltbib_qualidade_proxima(480) == 1080, "qualidade: 1080 -> 720 -> 480 -> 1080");

  txt = ltbib_texto(b);
  ltbib_ler(c, txt);
  OK(c->nHist == 2 && c->nDepois == 1 && c->nSubs == 1 && c->qualidade == 720, "arquivo: ida e volta");
  OK(!strcmp(c->hist[0].it.canal, "Canal com tab") && !strcmp(c->depois[0].it.titulo, "Segundo com quebra"),
     "arquivo: TAB e quebra de linha viram espaco");
  OK(c->hist[0].pos == 260 && c->hist[0].quando == 1003 && !strcmp(c->hist[0].it.canalUrl, a.canalUrl), "arquivo: ponto, hora e canal");
  free(txt);

  ltbib_ler(c, "q\t999\nx\tlinha de versao nova\nh\t0\tcurta\ns\t\tsem url\n");
  OK(c->qualidade == 1080 && !c->nHist && !c->nSubs, "arquivo: linha estranha ou incompleta e ignorada");
  ltbib_ler(c, NULL);
  OK(!c->nHist && c->qualidade == 1080, "arquivo: NULL = vazia");

  OK(ltbib_depois_alternar(b, LT_VIDEOS, &z, 6) == 0 && !ltbib_depois_tem(b, z.id), "assistir depois: sai");
  OK(ltbib_sub_alternar(b, a.canalUrl, "Canal", "") == 0 && !b->nSubs, "inscricao: cancela");
  OK(ltbib_hist_remover(b, z.id) && b->nHist == 1 && !ltbib_hist_remover(b, "nada"), "historico: tirar");

  for (int i = 0; i < LTB_HIST + 5; i++) { char id[16]; LtItem t; snprintf(id, sizeof id, "v%09d", i); t = item(id, "x"); ltbib_hist_registrar(b, LT_MUSICA, &t, 0, 0, i); }
  OK(b->nHist == LTB_HIST && !strcmp(b->hist[0].it.id, "v000000104"), "historico: cheio, o mais velho cai");

  ltbib_sub_alternar(b, "https://www.youtube.com/channel/UC1", "", "");
  ltbib_sub_alternar(b, "https://www.youtube.com/channel/UC2", "", "");
  urls = ltbib_subs_urls(b);
  OK(!strcmp(urls, "https://www.youtube.com/channel/UC1\nhttps://www.youtube.com/channel/UC2"), "urls do feed, uma por linha");
  free(urls);

  // Preferencias da pagina do video: so vao ao arquivo quando mudam.
  ltbib_zerar(b);
  OK(b->autoplay == 1 && b->velocidade == 100 && b->legendas == 1 && ltbib_vazia(b),
     "preferencias: padrao autoplay, 1x, legendas; vazia");
  txt = ltbib_texto(b);
  OK(!strstr(txt, "\na\t") && !strstr(txt, "\nv\t") && !strstr(txt, "\nl\t"), "preferencias: padrao nao escreve linha");
  free(txt);
  b->autoplay = 0; b->velocidade = 150; b->legendas = 0;
  OK(!ltbib_vazia(b), "preferencias: mudadas, nao e vazia");
  txt = ltbib_texto(b);
  ltbib_ler(c, txt);
  OK(c->autoplay == 0 && c->velocidade == 150 && c->legendas == 0, "preferencias: ida e volta");
  free(txt);
  ltbib_ler(c, "q\t720\nv\t9999\na\t1\n");
  OK(c->velocidade == 100 && c->autoplay == 1 && c->legendas == 1 && c->qualidade == 720,
     "preferencias: velocidade fora da faixa volta a 1x");

  free(b); free(c);
  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
