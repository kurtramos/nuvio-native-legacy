// MY FILES: what a video file is, from its name and its folders, and the films and shows made of
// them. No network here: p27_arquivos.inc asks for posters. tests/arquivos.c runs this alone.
#ifndef NV_ARQUIVOS_H
#define NV_ARQUIVOS_H
#include <stddef.h>
typedef struct { char titulo[140]; int ano, t, e, alt; } ArqNome;       // t 0 = not an episode; alt 2160, 1080... 0 = not said
typedef struct { ArqNome n; char *url, *arquivo; long long tam; unsigned id; int obra; } ArqVideo;
typedef struct { char tipo, chave[150], titulo[140], poster[100], fundo[100], imdb[16]; int ano, n, tmdb, estado, alt, prim; } ArqObra;   // tipo 'm' / 's'
enum { ARQ_NOVA = 0, ARQ_INDO, ARQ_ACHADA, ARQ_NADA };
typedef struct { ArqVideo *v; int nv; ArqObra *o; int no; } ArqLista;
void arq_nome(const char *arquivo, const char *pastas, ArqNome *r);      // pastas "Lost/Season 1"
int  arq_ler(const char *json, ArqLista *l);                            // the answer of ArquivosApp.varrer
void arq_soltar(ArqLista *l);
unsigned arq_hash(const char *s);
#endif
