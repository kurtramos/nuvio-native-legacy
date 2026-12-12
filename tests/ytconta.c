// tests/ytconta.sh: a parte pura da conta do YouTube (src/ytconta_texto.c) —
// escopos, erros do Google, paginas da API, cache e a mescla das inscricoes.
#include "../src/ytconta.h"
#include "../src/ltbib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

static YtcCanal subs[YTC_SUBS];
static YtcLista listas[YTC_LISTAS];
static YtcVideo vids[YTC_CURTIDOS];
static YtcCache c1, c2;
static LtBib bib;

static const char *SUBS1 =
  "{\"kind\":\"youtube#subscriptionListResponse\",\"nextPageToken\":\"CDIQAA\",\"pageInfo\":{\"totalResults\":3},"
  "\"items\":[{\"kind\":\"youtube#subscription\",\"etag\":\"x\",\"id\":\"sub-AAA\",\"snippet\":{"
  "\"publishedAt\":\"2020-01-02T03:04:05Z\",\"title\":\"Canal \\\"Um\\\"\",\"description\":\"o \\\"title\\\" aqui\","
  "\"resourceId\":{\"kind\":\"youtube#channel\",\"channelId\":\"UCaaaaaaaaaaaaaaaaaaaaaa\"},"
  "\"channelId\":\"UCminhaContaXXXXXXXXXXXX\",\"thumbnails\":{\"default\":{\"url\":\"https://yt3.ggpht.com/a=s88\"},"
  "\"medium\":{\"url\":\"https://yt3.ggpht.com/a=s240\"},\"high\":{\"url\":\"https://yt3.ggpht.com/a=s800\"}}}},"
  "{\"kind\":\"youtube#subscription\",\"id\":\"sub-BBB\",\"snippet\":{\"title\":\"Dois\","
  "\"channelId\":\"UCminhaContaXXXXXXXXXXXX\",\"resourceId\":{\"kind\":\"youtube#channel\",\"channelId\":\"UCbbbbbbbbbbbbbbbbbbbbbb\"},"
  "\"thumbnails\":{\"default\":{\"url\":\"https://yt3.ggpht.com/b=s88\"}}}}]}";
static const char *SUBS2 =
  "{\"items\":[{\"id\":\"sub-AAA\",\"snippet\":{\"title\":\"Repetido\",\"resourceId\":{\"channelId\":\"UCaaaaaaaaaaaaaaaaaaaaaa\"}}},"
  "{\"id\":\"sub-CCC\",\"snippet\":{\"title\":\"Tres\",\"resourceId\":{\"channelId\":\"UCcccccccccccccccccccccc\"}}}]}";

static const char *CANAL =
  "{\"kind\":\"youtube#channelListResponse\",\"items\":[{\"kind\":\"youtube#channel\",\"id\":\"UCminhaContaXXXXXXXXXXXX\","
  "\"snippet\":{\"title\":\"Kurt TV\",\"description\":\"\",\"localized\":{\"title\":\"Outro\"}}}]}";

static const char *LISTAS =
  "{\"items\":[{\"kind\":\"youtube#playlist\",\"id\":\"PLxyz123-_abc\",\"snippet\":{\"channelId\":\"UCminha\",\"title\":\"Treino\","
  "\"thumbnails\":{\"default\":{\"url\":\"https://i.ytimg.com/vi/a/default.jpg\"},\"medium\":{\"url\":\"https://i.ytimg.com/vi/a/mqdefault.jpg\"}}},"
  "\"contentDetails\":{\"itemCount\":42}},{\"id\":\"PLvazia\",\"snippet\":{\"title\":\"Vazia\"},\"contentDetails\":{\"itemCount\":0}}]}";

static const char *ITENS =
  "{\"items\":[{\"id\":\"UExabc\",\"snippet\":{\"title\":\"Musica A\",\"channelTitle\":\"Dono da lista\",\"channelId\":\"UCdono\","
  "\"resourceId\":{\"kind\":\"youtube#video\",\"videoId\":\"dQw4w9WgXcQ\"},\"videoOwnerChannelTitle\":\"Rick Astley\","
  "\"videoOwnerChannelId\":\"UCuAXFkgsw1L7xaCfnd5JJOw\"},\"contentDetails\":{\"videoId\":\"dQw4w9WgXcQ\","
  "\"videoPublishedAt\":\"2009-10-25T06:57:33Z\"}},"
  "{\"id\":\"UExdel\",\"snippet\":{\"title\":\"Deleted video\",\"resourceId\":{\"videoId\":\"xxxxxxxxxxx\"}},"
  "\"contentDetails\":{\"videoId\":\"xxxxxxxxxxx\"}}]}";

static const char *CURTIDOS =
  "{\"items\":[{\"kind\":\"youtube#video\",\"id\":\"vid00000001\",\"snippet\":{\"publishedAt\":\"2021-05-06T07:08:09Z\","
  "\"channelId\":\"UCmusica0000000000000000\",\"title\":\"Cancao\",\"channelTitle\":\"Artista - Topic\",\"categoryId\":\"10\","
  "\"localized\":{\"title\":\"x\"}},\"contentDetails\":{\"duration\":\"PT3M33S\",\"dimension\":\"2d\"}},"
  "{\"id\":\"vid00000002\",\"snippet\":{\"title\":\"Tutorial\",\"channelTitle\":\"Ensina\",\"channelId\":\"UCensina\","
  "\"categoryId\":\"27\"},\"contentDetails\":{\"duration\":\"PT1H2M3S\"}}],\"nextPageToken\":\"\"}";

int main(void) {
  char a[200], b[200];
  int n;

  // --- escopos -------------------------------------------------------------------
  OK(ytc_escopo_youtube("https://www.googleapis.com/auth/drive.file https://www.googleapis.com/auth/youtube"), "escopo: drive + youtube");
  OK(ytc_escopo_youtube("https://www.googleapis.com/auth/youtube"), "escopo: so youtube");
  OK(ytc_escopo_youtube("https://www.googleapis.com/auth/youtube.force-ssl https://www.googleapis.com/auth/drive.file"), "escopo: force-ssl");
  OK(!ytc_escopo_youtube("https://www.googleapis.com/auth/drive.file"), "escopo: so drive nao vale");
  OK(!ytc_escopo_youtube("https://www.googleapis.com/auth/youtube.readonly"), "escopo: readonly nao basta (inscrever)");
  OK(!ytc_escopo_youtube(""), "escopo: vazio");
  OK(!ytc_escopo_youtube(NULL), "escopo: NULL");

  // --- arquivo do token (legadrive.txt / ytconta-token.txt) ----------------------
  { char ref[64], esc[128], txt[300];
    int cop = 9;
    OK(ytc_token_ler("1//abc\n", ref, sizeof ref, esc, sizeof esc, &cop) && !strcmp(ref, "1//abc") && !esc[0] && !cop,
       "token: arquivo antigo, so a linha do token");
    OK(ytc_token_ler("1//abc\r\nscope https://www.googleapis.com/auth/drive.file https://www.googleapis.com/auth/youtube\r\n",
                     ref, sizeof ref, esc, sizeof esc, &cop) && !strcmp(ref, "1//abc") && ytc_escopo_youtube(esc) && !cop,
       "token: com scope (CRLF)");
    OK(ytc_token_ler("1//abc\nscope x\nyt copiado\n", ref, sizeof ref, esc, sizeof esc, &cop) && !strcmp(esc, "x") && cop,
       "token: marca da copia do YouTube");
    OK(!ytc_token_ler("", ref, sizeof ref, esc, sizeof esc, &cop) && !ref[0], "token: vazio");
    OK(!ytc_token_ler(NULL, ref, sizeof ref, esc, sizeof esc, &cop), "token: NULL");
    OK(!ytc_token_ler("\nscope y\n", ref, sizeof ref, esc, sizeof esc, &cop) && !strcmp(esc, "y"), "token: sem a 1a linha nao ha token");
    { char curto[4];
      OK(!ytc_token_ler("1234567890\n", curto, sizeof curto, esc, sizeof esc, &cop), "token: longo demais nao corta pela metade"); }
    ytc_token_texto("1//abc", "https://www.googleapis.com/auth/youtube", 0, txt, sizeof txt);
    OK(!strcmp(txt, "1//abc\nscope https://www.googleapis.com/auth/youtube\n"), "token: texto");
    ytc_token_texto("1//abc", "e", 1, txt, sizeof txt);
    OK(ytc_token_ler(txt, ref, sizeof ref, esc, sizeof esc, &cop) && !strcmp(ref, "1//abc") && !strcmp(esc, "e") && cop,
       "token: texto e leitura de volta, com a marca"); }

  // --- migracao do login antigo (Drive e YouTube juntos) -------------------------
  { const char *ambos = "https://www.googleapis.com/auth/drive.file https://www.googleapis.com/auth/youtube";
    OK(ytc_migrar_youtube(0, "1//r", ambos, 0), "migrar: login antigo com o YouTube passa");
    OK(!ytc_migrar_youtube(1, "1//r", ambos, 0), "migrar: ja ha token do YouTube");
    OK(!ytc_migrar_youtube(0, "1//r", ambos, 1), "migrar: ja copiado (quem desconectou nao ganha de volta)");
    OK(!ytc_migrar_youtube(0, "1//r", "https://www.googleapis.com/auth/drive.file", 0), "migrar: so Drive nao");
    OK(!ytc_migrar_youtube(0, "", ambos, 0), "migrar: sem token do Drive nao");
    OK(!ytc_migrar_youtube(0, NULL, ambos, 0), "migrar: NULL"); }

  // --- canal ------------------------------------------------------------------------
  OK(ytc_canal_id("https://www.youtube.com/channel/UCuAXFkgsw1L7xaCfnd5JJOw", a, sizeof a) &&
     !strcmp(a, "UCuAXFkgsw1L7xaCfnd5JJOw"), "canal: id da url");
  OK(ytc_canal_id("https://www.youtube.com/channel/UCuAXFkgsw1L7xaCfnd5JJOw/videos", a, sizeof a) &&
     !strcmp(a, "UCuAXFkgsw1L7xaCfnd5JJOw"), "canal: id com /videos");
  OK(!ytc_canal_id("https://www.youtube.com/@rickastley", a, sizeof a) && !a[0], "canal: @nome nao tem id");
  OK(!ytc_canal_id("https://www.youtube.com/channel/\"x", a, sizeof a), "canal: lixo");
  ytc_canal_url("UCx", a, sizeof a);
  OK(!strcmp(a, "https://www.youtube.com/channel/UCx"), "canal: url");

  // --- duracao ---------------------------------------------------------------------
  OK(ytc_duracao_iso("PT3M33S") == 213, "duracao: PT3M33S");
  OK(ytc_duracao_iso("PT1H2M3S") == 3723, "duracao: PT1H2M3S");
  OK(ytc_duracao_iso("PT45S") == 45, "duracao: PT45S");
  OK(ytc_duracao_iso("P1DT2H") == 93600, "duracao: P1DT2H");
  OK(ytc_duracao_iso("P0D") == 0, "duracao: ao vivo P0D");
  OK(ytc_duracao_iso("PT1.5S") == 1, "duracao: fracao");
  OK(ytc_duracao_iso("") == 0 && ytc_duracao_iso(NULL) == 0 && ytc_duracao_iso("3M") == 0, "duracao: invalida");

  // --- erros ----------------------------------------------------------------------
  OK(ytc_erro(200, NULL) == YTC_E_NADA && ytc_erro(204, "") == YTC_E_NADA, "erro: 2xx");
  OK(ytc_erro(401, "{}") == YTC_E_TOKEN, "erro: 401");
  OK(ytc_erro(403, "{\"error\":{\"code\":403,\"errors\":[{\"domain\":\"youtube.quota\",\"reason\":\"quotaExceeded\"}]}}") == YTC_E_COTA,
     "erro: quotaExceeded");
  OK(ytc_erro(403, "{\"error\":{\"errors\":[{\"reason\":\"accessNotConfigured\"}],\"status\":\"PERMISSION_DENIED\"}}") == YTC_E_API,
     "erro: accessNotConfigured");
  OK(ytc_erro(403, "{\"error\":{\"status\":\"PERMISSION_DENIED\",\"details\":[{\"reason\":\"SERVICE_DISABLED\"}]}}") == YTC_E_API,
     "erro: SERVICE_DISABLED");
  OK(ytc_erro(403, "{\"error\":{\"errors\":[{\"reason\":\"insufficientPermissions\"}]}}") == YTC_E_ESCOPO, "erro: escopo");
  OK(ytc_erro(500, "oops") == YTC_E_OUTRO && ytc_erro(404, NULL) == YTC_E_OUTRO, "erro: outro");

  // --- paginas ---------------------------------------------------------------------
  OK(ytc_ler_canal(CANAL, a, sizeof a, b, sizeof b) && !strcmp(a, "UCminhaContaXXXXXXXXXXXX") && !strcmp(b, "Kurt TV"),
     "canal: id e titulo da raiz do snippet");
  OK(!ytc_ler_canal("{\"items\":[]}", a, sizeof a, b, sizeof b) && !a[0], "canal: conta sem canal");
  n = 0;
  OK(ytc_ler_subs(SUBS1, subs, &n, YTC_SUBS) == 2 && n == 2, "subs: pagina 1");
  OK(!strcmp(subs[0].canalId, "UCaaaaaaaaaaaaaaaaaaaaaa") && !strcmp(subs[0].subId, "sub-AAA"),
     "subs: resourceId.channelId, nao o da pessoa");
  OK(!strcmp(subs[0].nome, "Canal \"Um\"") && !strcmp(subs[0].avatar, "https://yt3.ggpht.com/a=s240"), "subs: nome e miniatura media");
  OK(!strcmp(subs[1].canalId, "UCbbbbbbbbbbbbbbbbbbbbbb") && !strcmp(subs[1].avatar, "https://yt3.ggpht.com/b=s88"),
     "subs: channelId antes do resourceId, so default");
  OK(ytc_proxima(SUBS1, a, sizeof a) && !strcmp(a, "CDIQAA"), "subs: proxima pagina");
  OK(ytc_ler_subs(SUBS2, subs, &n, YTC_SUBS) == 1 && n == 3 && !strcmp(subs[2].nome, "Tres"), "subs: pagina 2 sem repetir");
  OK(!ytc_proxima(SUBS2, a, sizeof a), "subs: ultima pagina");
  { int m = 0; OK(ytc_ler_subs(SUBS1, subs, &m, 1) == 1 && m == 1, "subs: teto"); }
  n = 0;
  OK(ytc_ler_listas(LISTAS, listas, &n, YTC_LISTAS) == 2 && !strcmp(listas[0].id, "PLxyz123-_abc") &&
     !strcmp(listas[0].titulo, "Treino") && listas[0].n == 42 && !strcmp(listas[0].capa, "https://i.ytimg.com/vi/a/mqdefault.jpg"),
     "listas: id, titulo, itemCount, capa");
  OK(listas[1].n == 0 && !listas[1].capa[0], "listas: vazia sem capa");
  n = 0;
  OK(ytc_ler_itens(ITENS, vids, &n, YTC_ITENS) == 1 && !strcmp(vids[0].id, "dQw4w9WgXcQ") && !strcmp(vids[0].canal, "Rick Astley") &&
     !strcmp(vids[0].canalId, "UCuAXFkgsw1L7xaCfnd5JJOw") && vids[0].quando == 1256453853LL,
     "itens: dono do video, nao da lista; apagado fora");
  OK(!ytc_proxima("{\"nextPageToken\":\"\"}", a, sizeof a), "proxima: token vazio");
  n = 0;
  OK(ytc_ler_videos(CURTIDOS, vids, &n, YTC_CURTIDOS) == 2, "curtidos: dois");
  OK(!strcmp(vids[0].id, "vid00000001") && vids[0].cat == 10 && vids[0].dur == 213 && !strcmp(vids[0].canal, "Artista - Topic") &&
     !strcmp(vids[0].titulo, "Cancao") && vids[0].quando == 1620284889LL, "curtidos: musica");
  OK(vids[1].cat == 27 && vids[1].dur == 3723, "curtidos: outro");
  { LtItem it;
    ytc_item(&vids[0], &it);
    OK(!strcmp(it.id, "vid00000001") && !strcmp(it.capa, "https://i.ytimg.com/vi/vid00000001/hqdefault.jpg") &&
       !strcmp(it.canalUrl, "https://www.youtube.com/channel/UCmusica0000000000000000") && it.duracao == 213, "item: do video"); }

  // --- cache ------------------------------------------------------------------------
  memset(&c1, 0, sizeof c1);
  c1.quando = 1765500000LL; c1.subsCompleta = 1; c1.cotaDia = 20434; c1.apiAvisada = 1;
  snprintf(c1.meuId, sizeof c1.meuId, "UCeu"); snprintf(c1.meuNome, sizeof c1.meuNome, "Meu\tcanal");
  memcpy(c1.subs, subs, sizeof subs[0] * 3); c1.nSubs = 3;
  memcpy(c1.listas, listas, sizeof listas[0] * 2); c1.nListas = 2;
  memcpy(c1.curtidos, vids, sizeof vids[0] * 2); c1.nCurtidos = 2;
  { char *t = ytc_cache_texto(&c1);
    OK(t && ytc_cache_ler(&c2, t), "cache: ida e volta");
    OK(c2.quando == c1.quando && c2.subsCompleta && c2.cotaDia == 20434 && c2.apiAvisada, "cache: cabecalho");
    OK(!strcmp(c2.meuNome, "Meu canal"), "cache: TAB vira espaco");
    OK(c2.nSubs == 3 && !strcmp(c2.subs[0].subId, "sub-AAA") && !strcmp(c2.subs[0].nome, "Canal \"Um\"") &&
       !strcmp(c2.subs[0].avatar, c1.subs[0].avatar) && !c2.subs[2].avatar[0], "cache: inscricoes");
    OK(c2.nListas == 2 && c2.listas[0].n == 42 && !strcmp(c2.listas[1].titulo, "Vazia"), "cache: playlists");
    OK(c2.nCurtidos == 2 && c2.curtidos[1].dur == 3723 && c2.curtidos[0].cat == 10 &&
       !strcmp(c2.curtidos[0].canal, "Artista - Topic") && c2.curtidos[0].quando == 1620284889LL, "cache: curtidos");
    free(t); }
  OK(!ytc_cache_ler(&c2, "q\t1080\n") && !c2.nSubs, "cache: outro arquivo nao e cache");
  OK(!ytc_cache_ler(&c2, NULL), "cache: nada");

  // --- corpo -----------------------------------------------------------------------
  ytc_corpo_inscrever("UCabc\"}", a, sizeof a);
  OK(!strcmp(a, "{\"snippet\":{\"resourceId\":{\"kind\":\"youtube#channel\",\"channelId\":\"UCabc\"}}}"), "corpo: so o id");

  // --- mescla ----------------------------------------------------------------------
  ltbib_zerar(&bib);
  ltbib_sub_alternar(&bib, "https://www.youtube.com/channel/UCbbbbbbbbbbbbbbbbbbbbbb", "", "");   // local e na conta
  ltbib_sub_alternar(&bib, "https://www.youtube.com/channel/UClocal0000000000000000", "Local", "x");
  ltbib_sub_alternar(&bib, "https://www.youtube.com/@semid", "Handle", "");
  n = ytc_mesclar_subs(&bib, subs, 3, 1);
  OK(bib.nSubs == 5, "mescla: duas novas entram");
  OK(bib.subs[0].conta && !strcmp(bib.subs[0].nome, "Dois"), "mescla: local que esta na conta ganha marca e nome");
  OK(!bib.subs[1].conta && !bib.subs[2].conta, "mescla: locais ficam sem marca");
  OK(bib.subs[3].conta && !strcmp(bib.subs[3].url, "https://www.youtube.com/channel/UCaaaaaaaaaaaaaaaaaaaaaa"), "mescla: nova marcada");
  OK(n > 0 && ytc_mesclar_subs(&bib, subs, 3, 1) == 0, "mescla: de novo nao muda");
  { char *t = ltbib_texto(&bib);
    LtBib *b2 = malloc(sizeof *b2);
    ltbib_ler(b2, t);
    OK(b2->nSubs == 5 && b2->subs[0].conta && !b2->subs[1].conta && b2->subs[4].conta, "mescla: marca vai para o arquivo");
    free(b2); free(t); }
  // Cancelada no celular: a lista nova nao tem o canal A.
  n = ytc_mesclar_subs(&bib, &subs[1], 2, 0);
  OK(n == 0 && bib.nSubs == 5, "mescla: leitura cortada nao apaga");
  n = ytc_mesclar_subs(&bib, &subs[1], 2, 1);
  OK(n == 1 && bib.nSubs == 4 && !ltbib_sub_tem(&bib, "https://www.youtube.com/channel/UCaaaaaaaaaaaaaaaaaaaaaa"),
     "mescla: marcada que saiu da conta sai");
  OK(ltbib_sub_tem(&bib, "https://www.youtube.com/channel/UClocal0000000000000000") &&
     ltbib_sub_tem(&bib, "https://www.youtube.com/@semid"), "mescla: locais ficam");
  n = ytc_mesclar_subs(&bib, NULL, 0, 1);
  OK(bib.nSubs == 2, "mescla: conta vazia tira so as marcadas");
  // Troca de conta: as marcadas da anterior saem, as locais ficam.
  ltbib_zerar(&bib);
  ltbib_sub_alternar(&bib, "https://www.youtube.com/channel/UClocal0000000000000000", "Local", "x");
  ytc_mesclar_subs(&bib, subs, 3, 1);
  { int marcadas = 0; for (int i = 0; i < bib.nSubs; i++) marcadas += bib.subs[i].conta;
    n = ytc_limpar_conta(&bib);
    OK(n == marcadas && n > 0 && bib.nSubs == 1 && !bib.subs[0].conta &&
       ltbib_sub_tem(&bib, "https://www.youtube.com/channel/UClocal0000000000000000"), "troca de conta: so as da conta saem"); }
  OK(ytc_limpar_conta(&bib) == 0 && bib.nSubs == 1, "troca de conta: de novo nao muda");
  // Teto da biblioteca.
  ltbib_zerar(&bib);
  { static YtcCanal muitos[LTB_SUBS + 10];
    for (int i = 0; i < LTB_SUBS + 10; i++) snprintf(muitos[i].canalId, sizeof muitos[i].canalId, "UC%022d", i);
    ytc_mesclar_subs(&bib, muitos, LTB_SUBS + 10, 1);
    OK(bib.nSubs == LTB_SUBS, "mescla: teto da biblioteca"); }

  printf(falhas ? "\n%d falha(s)\n" : "\ntudo certo\n", falhas);
  return falhas ? 1 : 0;
}
