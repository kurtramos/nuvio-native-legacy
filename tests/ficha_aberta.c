// The open title keeps its details when the rows are rebuilt under it (cat_ficha_herdar, catalogo.h).
#include "catalogo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "progresso.h"
// catalogo.c alone: nothing here reads the network, the disk or the account.
const char *addons_base_por_id(const char *id) { (void)id; return NULL; }
int ajustes_fonte_biblioteca(void) { return 0; }
int ajustes_idioma(void) { return 0; }
const char *ajustes_tmdb_idioma(void) { return "en-US"; }
const char *dados_dir(void) { return "/nuvio-no-such-folder"; }
const char *desc_genero_pt(const char *g) { return g; }
const char *i18n(const char *s) { return s; }
void marco(const char *n) { (void)n; }
int prog_ler(ProgRegistro *s, int max) { (void)s; (void)max; return 0; }
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou, const char *v) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; (void)v; return 0; }
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
const char *sessao_usuario(void) { return ""; }
int perfis_ativo(void) { return 0; }
static void por(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s); }
#define P(c, s) por(c, sizeof c, s)
int main(void) {
  CatItem *l = calloc(3, sizeof *l), *copia = calloc(1, sizeof *copia);
  assert(l && copia);
  P(copia->imdb, "tt3733774"); P(copia->tipo, "movie"); P(copia->titulo, "The Trust");
  P(copia->sinopse, "Two cops find a vault."); P(copia->genero, "Movie \xc2\xb7 Crime"); P(copia->meta, "2016 \xc2\xb7 93 min");
  P(copia->direcao, "Alex Brewer"); P(copia->poster, "p.jpg"); P(copia->backdrop, "wide.jpg");
  copia->nElenco = 1; P(copia->elenco[0].nome, "Nicolas Cage"); copia->nota = 52;
  P(l[0].imdb, "tt1"); P(l[0].tipo, "movie"); P(l[0].titulo, "Other");
  P(l[1].imdb, "tt3733774"); P(l[1].tipo, "movie"); P(l[1].titulo, "The Trust");
  P(l[1].genero, "Movie"); P(l[1].meta, "2016"); P(l[1].poster, "p.jpg"); P(l[1].backdrop, "p.jpg");
  P(l[2].imdb, "tt3733774"); P(l[2].tipo, "series");
  cat_definir_tudo(l, 3, NULL, 0);
  assert(!cat_item(1)->sinopse[0]);                       // the fresh item: what the page showed after the rebuild
  assert(!cat_ficha_herdar(0, copia));                    // another title: nothing
  assert(!cat_item(0)->sinopse[0]);
  assert(!cat_ficha_herdar(2, copia));                    // same id, a series: nothing
  assert(!cat_ficha_herdar(-1, copia) && !cat_ficha_herdar(9, copia) && !cat_ficha_herdar(1, NULL));
  assert(cat_ficha_herdar(1, copia) == 1);
  { const CatItem *c = cat_item(1);
    assert(!strcmp(c->sinopse, copia->sinopse) && !strcmp(c->genero, copia->genero) && !strcmp(c->meta, copia->meta));
    assert(!strcmp(c->direcao, "Alex Brewer") && c->nElenco == 1 && c->nota == 52 && !strcmp(c->backdrop, "wide.jpg")); }
  assert(!cat_ficha_herdar(1, copia));                    // a second time changes nothing: no loop on the page
  // A newer text is never replaced by the kept one, and the kept copy takes the newer one.
  { CatItem *novo = calloc(1, sizeof *novo);
    *novo = *cat_item(1); P(novo->sinopse, "Newer."); novo->nota = 60;
    assert(cat_ficha_copiar(novo, copia, 1) == 0 && !strcmp(novo->sinopse, "Newer.") && novo->nota == 60);
    assert(cat_ficha_copiar(copia, novo, 0) == 1 && !strcmp(copia->sinopse, "Newer.") && copia->nota == 60);
    novo->sinopse[0] = 0;
    cat_ficha_copiar(copia, novo, 0);
    assert(!strcmp(copia->sinopse, "Newer."));            // an empty one never erases
    P(novo->backdrop, "q.jpg"); P(novo->poster, "q.jpg");
    cat_ficha_copiar(copia, novo, 0);
    assert(!strcmp(copia->backdrop, "wide.jpg"));         // a poster is not a wide picture
    // A service travels as a pair, only into an empty one.
    P(copia->provNome, "Netflix"); P(copia->provLogo, "n.png"); novo->provNome[0] = novo->provLogo[0] = 0;
    assert(cat_ficha_copiar(novo, copia, 1) && !strcmp(novo->provNome, "Netflix") && !strcmp(novo->provLogo, "n.png"));
    P(novo->provNome, "Max"); novo->provLogo[0] = 0;
    cat_ficha_copiar(novo, copia, 1);
    assert(!strcmp(novo->provNome, "Max") && !novo->provLogo[0]);
    // A friends' row keeps its own words.
    { CatItem *soc = calloc(1, sizeof *soc);
      P(soc->socialNome, "Friend");
      cat_ficha_copiar(soc, copia, 1);
      assert(!soc->direcao[0] && !soc->provNome[0] && soc->sinopse[0]);
      free(soc); }
    // A cast without TMDB people is a gap for one that has them, never the other way round.
    novo->nElenco = 1; memset(novo->elenco, 0, sizeof novo->elenco); P(novo->elenco[0].nome, "Plain");
    copia->nElenco = 1; P(copia->elenco[0].nome, "Known"); copia->elenco[0].tmdb = 7;
    cat_ficha_copiar(copia, novo, 0); assert(copia->elenco[0].tmdb == 7);
    novo->backdropTmdb[0] = 0; P(copia->backdropTmdb, "old.jpg");
    cat_ficha_copiar(novo, copia, 1); assert(novo->elenco[0].tmdb == 7);
    // TMDB left the picture empty: the old one does not come back, and leaves the copy too.
    novo->backdropTmdb[0] = 0;
    cat_ficha_copiar(novo, copia, 1); assert(!novo->backdropTmdb[0]);
    cat_ficha_copiar(copia, novo, 0); assert(!copia->backdropTmdb[0]);
    free(novo); }
  puts("ok ficha_aberta: the open title keeps its details");
  return 0;
}
