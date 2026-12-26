// tests/legasync.sh: a parte pura do LegaSync (src/legasync_texto.c) — nomes
// dos arquivos da Live TV entre perfis e a impressao digital.
#include "../src/legasync.h"
#include "../src/js.h"
#include "../src/jsw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

// Uma copia de teste: nome, conteudo (NULL = apagado), marca.
static void poe(LsCopia *c, const char *g, const char *conteudo, long long t) {
  LsArq *e = ls_por(c, g);
  free(e->c);
  e->c = conteudo ? strdup(conteudo) : NULL;
  e->h = conteudo ? legasync_hash(0, conteudo) : 0;
  e->t = t;
}
static const char *de(LsCopia *c, const char *g) { LsArq *e = ls_achar(c, g); return e && e->h ? e->c : NULL; }

static void testesPorArquivo(void) {
  static LsCopia celular, caixa, lida, base, v2;
  char *txt;
  // ls_vence: a regra por arquivo.
  { LsArq lo = { "a", 5, 100, NULL }, re = { "a", 6, 200, "x" };
    OK(ls_vence(&lo, &re), "vence: mais nova la");
    re.t = 100; OK(!ls_vence(&lo, &re), "vence: empate fica a daqui");
    re.t = 50;  OK(!ls_vence(&lo, &re), "vence: mais velha la");
    re.t = 0;   OK(ls_vence(NULL, &re), "vence: o que nao existe aqui chega, mesmo com marca 0");
    re.t = 900; re.c = NULL; OK(!ls_vence(&lo, &re), "vence: marca sem conteudo (fora) nao aplica");
    re.h = 0;   OK(ls_vence(&lo, &re), "vence: apagado mais novo la apaga aqui");
    re.h = 5;   re.c = "x"; OK(!ls_vence(&lo, &re), "vence: mesmo conteudo nao troca"); }

  // O CASO DO LOG (SEI-120G, 12/12): o celular tem as 4 listas; a caixa nao
  // tem nenhuma, mas mexeu depois nos favoritos do guia. Por arquivo, as
  // listas chegam na caixa e os favoritos dela ficam.
  poe(&celular, "livetv-contas-p{P}.txt", "next\t5\naccount\t1\t0\t1\tGlobe\n", 1000);
  poe(&celular, "m3u-p{P}-s1.txt", "url\thttp://a/1.m3u\n", 1000);
  poe(&celular, "m3u-p{P}-s2.txt", "url\thttp://a/2.m3u\n", 1000);
  poe(&celular, "guia-ltv-fav-p{P}.txt", "fav velho\n", 1000);
  poe(&caixa, "guia-ltv-fav-p{P}.txt", "fav novo\n", 2000);
  poe(&caixa, "guia-addons-p{P}.txt", "escondido\n", 2000);
  OK(ls_mesclar(&caixa, &celular) == 3, "caixa: recebe as 3 que nao tinha");
  OK(de(&caixa, "m3u-p{P}-s2.txt") && !strcmp(de(&caixa, "m3u-p{P}-s2.txt"), "url\thttp://a/2.m3u\n"), "caixa: lista M3U chegou igual");
  OK(!strcmp(de(&caixa, "guia-ltv-fav-p{P}.txt"), "fav novo\n"), "caixa: o favorito mais novo dela fica");
  // E o caminho de volta: o celular recebe os favoritos novos e mantem as listas.
  OK(ls_mesclar(&celular, &caixa) == 2, "celular: recebe favorito e add-ons escondidos");
  OK(de(&celular, "m3u-p{P}-s1.txt") != NULL, "celular: as listas continuam");
  OK(ls_impressao(&celular) == ls_impressao(&caixa), "depois das duas mesclas as copias sao iguais");

  // O mesmo conteudo nos dois lados: fica a marca mais nova. Com a marca 0 (a TV perdeu
  // as dela: outra pessoa passou por ali), uma copia velha de outro aparelho venceria.
  { static LsCopia aqui, la; LsArq *e;
    poe(&aqui, "legacytube-p{P}.txt", "bib nova\n", 0);    poe(&la, "legacytube-p{P}.txt", "bib nova\n", 5000);
    poe(&aqui, "guia-ltv-fav-p{P}.txt", "fav\n", 9000);    poe(&la, "guia-ltv-fav-p{P}.txt", "fav\n", 4000);
    poe(&aqui, "m3u-p{P}-s4.txt", NULL, 10);                poe(&la, "m3u-p{P}-s4.txt", NULL, 6000);
    OK(ls_mesclar(&aqui, &la) == 0 && ls_achar(&aqui, "legacytube-p{P}.txt")->t == 5000 && ls_achar(&aqui, "guia-ltv-fav-p{P}.txt")->t == 9000 &&
       ls_achar(&aqui, "m3u-p{P}-s4.txt")->t == 6000 && !ls_achar(&aqui, "m3u-p{P}-s4.txt")->h, "mesmo conteudo: fica a marca mais nova");
    // O arquivo daqui sumiu depois da conferencia (exportarCom, t -2): fica o de la.
    e = ls_achar(&aqui, "legacytube-p{P}.txt"); free(e->c); e->c = NULL; e->t = -2;
    OK(!ls_mesclar(&aqui, &la) && de(&aqui, "legacytube-p{P}.txt") && !strcmp(de(&aqui, "legacytube-p{P}.txt"), "bib nova\n") && e->t == 5000, "mesmo conteudo: o que sumiu daqui fica o da conta");
    ls_copia_limpar(&aqui); ls_copia_limpar(&la); }

  // Texto ida e volta (v3): conteudo com tab, quebra, aspas e acento; o apagado vai como marca.
  poe(&caixa, "guia-filtro-p{P}.txt", NULL, 3000);
  poe(&caixa, "salvos-org-p{P}.txt", "a \"b\"\\c\tNot\xc3\xad" "cias\n", 2500);
  txt = ls_copia_texto(&caixa, "tv1", 1 << 20);
  OK(txt && ls_copia_ler(txt, &lida), "v3: le o que escreveu");
  OK(ls_impressao(&lida) == ls_impressao(&caixa), "v3: mesma impressao depois da volta");
  OK(!strcmp(de(&lida, "salvos-org-p{P}.txt"), "a \"b\"\\c\tNot\xc3\xad" "cias\n"), "v3: conteudo volta byte a byte");
  { LsArq *e = ls_achar(&lida, "guia-filtro-p{P}.txt");
    OK(e && !e->h && e->t == 3000, "v3: o apagado volta como marca de apagado"); }
  { LsArq *e = ls_achar(&lida, "m3u-p{P}-s1.txt");
    OK(e && e->t == 1000, "v3: a marca de cada arquivo volta"); }
  free(txt);

  // Envio mesclado com a copia da conta: o arquivo mais novo que esta TV
  // ainda nao aplicou nao se perde.
  ls_copia_limpar(&base);
  poe(&base, "m3u-p{P}-s3.txt", "url\thttp://a/3.m3u\n", 5000);
  poe(&base, "m3u-p{P}-s1.txt", "url\thttp://a/1-novo.m3u\n", 6000);
  ls_mesclar(&caixa, &base);
  OK(de(&caixa, "m3u-p{P}-s3.txt") != NULL, "envio: lista nova da conta entra na copia que sobe");
  OK(!strcmp(de(&caixa, "m3u-p{P}-s1.txt"), "url\thttp://a/1-novo.m3u\n"), "envio: versao mais nova da conta vence");

  // Copia v2 (betas da 2.0.9): marca 1, so preenche o que falta.
  { const char *c2 = "{\"v\":2,\"t\":99999,\"h\":\"1\",\"de\":\"x\",\"arquivos\":{"
                     "\"m3u-p{P}-s1.txt\":\"url\\thttp://velho\\n\",\"ltv-urls-p{P}.txt\":\"u\\n\"}}";
    static LsCopia migrado;
    poe(&migrado, "m3u-p{P}-s1.txt", "url\thttp://meu\n", 1);
    OK(ls_copia_ler(c2, &v2), "v2: le");
    OK(ls_achar(&v2, "ltv-urls-p{P}.txt")->t == 1, "v2: marca 1 em todo arquivo");
    ls_mesclar(&migrado, &v2);
    OK(!strcmp(de(&migrado, "m3u-p{P}-s1.txt"), "url\thttp://meu\n"), "v2: nao troca o que a TV migrada tem");
    OK(de(&migrado, "ltv-urls-p{P}.txt") != NULL, "v2: preenche o que falta");
    ls_copia_limpar(&migrado); }

  // Teto: Live TV grande demais = nao envia; extra grande vai so a marca + "fora".
  { static LsCopia g; char *grande = malloc(5000);
    memset(grande, 'x', 4999); grande[4999] = 0;
    poe(&g, "m3u-p{P}-s1.txt", "url\tu\n", 10);
    poe(&g, "fileirasui-p{P}.txt", grande, 10);
    txt = ls_copia_texto(&g, "tv", 1000);
    OK(txt && !strstr(txt, "xxxx") && strstr(txt, "\"fora\"") && strstr(txt, "\"fileirasui-p{P}.txt\":\""),
       "teto: extra grande fica fora, com marca");
    OK(txt && ls_copia_ler(txt, &lida) && ls_achar(&lida, "fileirasui-p{P}.txt") &&
       !ls_achar(&lida, "fileirasui-p{P}.txt")->c, "teto: a marca sem conteudo nao aplica nada");
    free(txt);
    poe(&g, "m3u-p{P}-s2.txt", grande, 10);
    OK(ls_copia_texto(&g, "tv", 1000) == NULL, "teto: Live TV grande demais nao sobe");
    free(grande); ls_copia_limpar(&g); }

  // Estado local: formato antigo vira "ja trocava copias" com tLegado.
  { static LsCopia m; int rec = 9; long long tl = 0; char *st;
    OK(ls_estado_ler("hash\t1a2b\nt\t1765500000000\n", &m, &rec, &tl) && rec == 1 && tl == 1765500000000LL,
       "estado: formato antigo = recebido, com a marca de antes");
    OK(ls_estado_ler("hash\t0\nt\t0\n", &m, &rec, &tl) && rec == 0 && tl == 0, "estado: antigo vazio = nunca trocou");
    poe(&m, "m3u-p{P}-s1.txt", "x", 1234567890123LL);
    poe(&m, "guia-filtro-p{P}.txt", NULL, 77);
    st = ls_estado_texto(&m, 1);
    { static LsCopia m2; int r2 = 0; long long t2 = 5;
      OK(st && ls_estado_ler(st, &m2, &r2, &t2) && r2 == 1 && t2 == 0 && m2.n == 2 &&
         ls_achar(&m2, "m3u-p{P}-s1.txt")->t == 1234567890123LL && !ls_achar(&m2, "guia-filtro-p{P}.txt")->h,
         "estado: marcas e recebido ida e volta");
      ls_copia_limpar(&m2); }
    free(st); ls_copia_limpar(&m); }

  OK(ls_nome_permitido("m3u-p1-s2.txt") && ls_nome_permitido("livetv-contas-p3.txt"), "nomes: os da Live TV passam");
  OK(!ls_nome_permitido("m3u-cache-p1.txt") && !ls_nome_permitido("../m3u-p1.txt") &&
     !ls_nome_permitido("ajustes.txt"), "nomes: cache, caminho e outros arquivos nao");
  // Legacy Arena: as preferencias por perfil viajam; o cache da ESPN nunca.
  OK(ls_nome_permitido("arena-times-p1.txt") && ls_nome_permitido("arena-ligas-p1.txt") &&
     ls_nome_permitido("arena-lembretes-p1.txt"), "nomes: prefs da Legacy Arena passam");
  // Addons de musica: a ficha de cada um e a ordem viajam; o que e desta TV
  // (manifest guardado, estado, fonte por musica) nunca.
  OK(ls_nome_permitido("lm-addon-p1-0123456789ab.txt") && ls_nome_permitido("lm-addon-ordem-p1.txt") &&
     ls_nome_extra("lm-addon-p{P}-0123456789ab.txt") && ls_nome_extra("lm-addon-ordem-p{P}.txt"), "nomes: addons de musica passam");
  OK(!ls_nome_permitido("legacymusic-addons-p1.txt") && !ls_nome_permitido("legacymusic-addon-man-p1-0123456789ab.json") &&
     !ls_nome_permitido("legacymusic-fonte-p1.txt") && !ls_nome_permitido("legacymusic-adn-p1.txt"), "nomes: o resto dos addons de musica nao");
  { char ga[80], la[80];
    legasync_nome_generico("lm-addon-p3-0123456789ab.txt", 3, ga, sizeof ga); legasync_nome_local(ga, 5, la, sizeof la);
    OK(!strcmp(ga, "lm-addon-p{P}-0123456789ab.txt") && !strcmp(la, "lm-addon-p5-0123456789ab.txt"), "nomes: addon de musica entre perfis"); }
  // Remover em um aparelho apaga no outro; o addon que so o outro tinha fica.
  { static LsCopia tv, fone;
    poe(&tv, "lm-addon-p{P}-aaaaaaaaaaaa.txt", "a", 100); poe(&fone, "lm-addon-p{P}-aaaaaaaaaaaa.txt", "a", 100);
    poe(&fone, "lm-addon-p{P}-bbbbbbbbbbbb.txt", "b", 150);
    poe(&tv, "lm-addon-p{P}-aaaaaaaaaaaa.txt", NULL, 200);
    ls_mesclar(&fone, &tv); ls_mesclar(&tv, &fone);
    OK(!de(&fone, "lm-addon-p{P}-aaaaaaaaaaaa.txt") && de(&fone, "lm-addon-p{P}-bbbbbbbbbbbb.txt") &&
       !de(&tv, "lm-addon-p{P}-aaaaaaaaaaaa.txt") && de(&tv, "lm-addon-p{P}-bbbbbbbbbbbb.txt"), "addons de musica: remover vale nos dois, o do outro fica");
    ls_copia_limpar(&tv); ls_copia_limpar(&fone); }
  OK(!ls_nome_permitido("arena-cache-sb-soccer-eng.1.json") && !ls_nome_permitido("arena-cache-sb-soccer-eng.1-d1.json") &&
     !ls_nome_permitido("arena-cache-sm.json"), "nomes: cache da Legacy Arena nao");
  // As contas Google desta TV (lgdcontas.h) nunca viajam: indice e tokens.
  OK(!ls_nome_permitido("contas-google.txt") && !ls_nome_permitido("legadrive-1.txt") &&
     !ls_nome_permitido("legadrive.txt") && !ls_nome_permitido("ytconta-token-2.txt") &&
     !ls_nome_permitido("ytconta-token.txt") && !ls_nome_permitido("ytconta.txt"), "nomes: contas google ficam na TV");
  OK(ls_nome_extra("fileirasui-p{P}.txt") && !ls_nome_extra("m3u-p{P}-s1.txt"), "nomes: extra x Live TV");
  ls_copia_limpar(&celular); ls_copia_limpar(&caixa); ls_copia_limpar(&lida);
  ls_copia_limpar(&base); ls_copia_limpar(&v2);
}

int main(void) {
  char g[80], l[80];
  legasync_nome_generico("xtream-p3-s7.txt", 3, g, sizeof g);
  OK(!strcmp(g, "xtream-p{P}-s7.txt"), "generico: conta Xtream");
  legasync_nome_local(g, 5, l, sizeof l);
  OK(!strcmp(l, "xtream-p5-s7.txt"), "local: outro numero de perfil");
  legasync_nome_generico("livetv-contas-p3.txt", 3, g, sizeof g);
  OK(!strcmp(g, "livetv-contas-p{P}.txt"), "generico: cadastro");
  legasync_nome_generico("m3u-p31-s2.txt", 3, g, sizeof g);
  OK(!strcmp(g, "m3u-p31-s2.txt"), "perfil 3 nao casa com o 31");
  legasync_nome_generico("ltv-urls.txt", 0, g, sizeof g);
  OK(!strcmp(g, "ltv-urls.txt"), "sem perfil fica como esta");
  { unsigned long long a = legasync_hash(legasync_hash(0, "ab"), "c");
    unsigned long long b = legasync_hash(legasync_hash(0, "a"), "bc");
    OK(a && b && a != b, "hash separa nome de conteudo");
    OK(legasync_hash(0, "x") == legasync_hash(0, "x"), "hash estavel"); }
  // Conteudo de arquivo ida e volta pelo JSON: quebra de linha, tab, aspas,
  // barra e acento chegam iguais (o js_cadeia trocava \n e \t por espaco e a
  // outra TV gravava cada arquivo numa linha so).
  { const char *orig = "account\t7\t1\t1\nurl\thttp://a.b/c?x=\"1\"\\d\r\nNot\xc3\xad" "cias\n";
    char dst[256];
    Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w); jsw_cs(&w, "a", orig); jsw_obj_fim(&w);
    const char *t = jsw_texto_final(&w), *v = strchr(t, ':') + 1;
    OK(js_cadeia_exata(v, dst, sizeof dst) && !strcmp(dst, orig), "js_cadeia_exata: arquivo volta igual");
    OK(!js_cadeia_exata(v, dst, 10), "js_cadeia_exata: nao coube = 0");
    jsw_livre(&w); }
  { char dst[8] = "x";
    OK(js_cadeia_exata("\"\"", dst, sizeof dst) && !dst[0], "js_cadeia_exata: vazia vale");
    OK(js_cadeia_exata("\"\\u00e9\"", dst, sizeof dst) && !strcmp(dst, "\xc3\xa9"), "js_cadeia_exata: \\u vira UTF-8");
    OK(!js_cadeia_exata("\"aberta", dst, sizeof dst), "js_cadeia_exata: sem fechar = 0"); }
  testesPorArquivo();
  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
