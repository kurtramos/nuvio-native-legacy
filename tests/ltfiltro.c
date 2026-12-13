// tests/ltfiltro.sh: a parte pura do passo 3 do LegacyTube (src/ltfiltro.c) e
// as listas novas da biblioteca (src/ltbib.c).
#include "../src/ltfiltro.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

static LtItem item(const char *id, const char *titulo, const char *canal, const char *url, long dur) {
  LtItem it;
  memset(&it, 0, sizeof it);
  snprintf(it.id, sizeof it.id, "%s", id);
  snprintf(it.titulo, sizeof it.titulo, "%s", titulo);
  snprintf(it.canal, sizeof it.canal, "%s", canal);
  snprintf(it.canalUrl, sizeof it.canalUrl, "%s", url);
  it.duracao = dur;
  return it;
}

int main(void) {
  static LtBib b;
  char u[600], t[200];
  double tempo;

  // --- SponsorBlock ---
  OK(ltf_sb_mascara(0) == LTF_SB_PADRAO, "sb: gravado 0 = o padrao");
  OK(ltf_sb_gravado(LTF_SB_PADRAO) == 0, "sb: o padrao grava 0");
  { int m = LTF_SB_PADRAO | (1 << LTF_SB_INTRO);
    OK(ltf_sb_mascara(ltf_sb_gravado(m)) == m, "sb: ida e volta"); }
  OK(ltf_sb_indice("poi_highlight") == LTF_SB_HIGHLIGHT && ltf_sb_indice("filler") == LTF_SB_FILLER &&
     ltf_sb_indice("x") == -1 && ltf_sb_indice(NULL) == -1, "sb: indice pelo nome da API");
  OK(ltf_sb_cor(LTF_SB_SPONSOR) == 0x00D400 && ltf_sb_cor(LTF_SB_HIGHLIGHT) == 0xFF1684, "sb: cores oficiais");
  OK(!ltf_sb_url(0, "abc", u, sizeof u) && !u[0], "sb: nada ligado, nada pedido");
  OK(ltf_sb_url(1 << LTF_SB_SPONSOR, "abc", u, sizeof u) &&
     !strcmp(u, "https://sponsor.ajay.app/api/skipSegments?videoID=abc&categories=%5B%22sponsor%22%5D&actionTypes=%5B%22skip%22%5D"),
     "sb: url com uma categoria");
  OK(ltf_sb_url(LTF_SB_PADRAO, "abc", u, sizeof u) && strstr(u, "%22selfpromo%22%2C%22interaction%22") &&
     strstr(u, "poi_highlight") && strstr(u, "%22poi%22"), "sb: padrao pede o destaque com actionType poi");

  { LtTrecho tr[8];
    int n = legacytube_ler_trechos("[{\"category\":\"sponsor\",\"actionType\":\"skip\",\"segment\":[30,60]},"
                                   "{\"category\":\"poi_highlight\",\"actionType\":\"poi\",\"segment\":[120.5,120.5]}]", tr, 8);
    OK(n == 2 && tr[1].ini == 120.5 && tr[1].fim == 120.5, "trechos: o destaque entra como ponto");
    OK(legacytube_trecho_indice(tr, n, 40, 0) == 0 && legacytube_trecho_indice(tr, n, 40, 1u) == -1 &&
       legacytube_trecho_indice(tr, n, 120.5, 0) == -1, "trechos: indice sem o destaque e sem os pulados"); }

  // --- feed ---
  { LtItem s = item("a", "x", "c", "", 45);
    OK(ltf_eh_short(&s), "short: ate 60 s");
    s.duracao = 300; OK(!ltf_eh_short(&s), "short: video comum");
    s.curto = 1; OK(ltf_eh_short(&s), "short: marcado pelo Kotlin");
    s.curto = 0; s.duracao = 30; s.vivo = 1; OK(!ltf_eh_short(&s), "short: ao vivo nao"); }
  OK(ltf_visto(540, 600) && ltf_visto(580, 600) && !ltf_visto(300, 600) && !ltf_visto(0, 600) && !ltf_visto(10, 0),
     "visto: 90% ou ultimos 30 s");
  ltf_minusculas("ÁRVORE Ção ÉPICO ×", t, sizeof t);
  OK(!strcmp(t, "árvore ção épico ×"), "minusculas: latin-1 em utf-8, sem mexer no sinal de vezes");
  OK(ltf_palavra_casa("o grande trailer", "TRAILER") && !ltf_palavra_casa("o grande", "trailer") &&
     !ltf_palavra_casa("x", ""), "palavra: sem caixa");

  ltbib_zerar(&b);
  OK(ltbib_palavra_add(&b, "  Reaction ") && !ltbib_palavra_add(&b, "Reaction") && !ltbib_palavra_add(&b, "  ") &&
     b.nPalavras == 1 && !strcmp(b.palavras[0], "Reaction"), "palavras: aparada, sem repetir, sem vazia");
  OK(ltbib_bloq_add(&b, "https://www.youtube.com/channel/UCx", "Canal X") && !ltbib_bloq_add(&b, "https://www.youtube.com/channel/UCx", "Outro") &&
     ltbib_bloq_add(&b, "", "So Nome") && b.nBloq == 2, "canais: por url e so pelo nome");
  OK(ltbib_bloq_tem(&b, "https://www.youtube.com/channel/UCx", "") && ltbib_bloq_tem(&b, "https://y/UCz", "So Nome") &&
     !ltbib_bloq_tem(&b, "https://y/UCz", "Canal X"), "canais: url manda; nome so onde nao ha url");
  { LtItem v[5];
    float p[5] = { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f };
    LtfFiltro f = { 1, 1, &b };
    v[0] = item("v0", "Bom video", "A", "https://y/UCa", 600);
    v[1] = item("v1", "REACTION ao trailer", "A", "https://y/UCa", 600);
    v[2] = item("v2", "Outro", "Canal X", "https://www.youtube.com/channel/UCx", 600);
    v[3] = item("v3", "Curtinho", "A", "https://y/UCa", 40);
    v[4] = item("v4", "Ja visto", "A", "https://y/UCa", 600);
    ltbib_hist_registrar(&b, LT_VIDEOS, &v[4], 590, 600, 1);
    OK(ltf_filtrar_par(&f, v, p, 5) == 1 && !strcmp(v[0].id, "v0") && p[0] == 0.1f, "filtrar: palavra, canal, short e visto saem");
    f.semShorts = 0; f.semVistos = 0;
    v[1] = item("v3", "Curtinho", "A", "https://y/UCa", 40);
    v[2] = item("v4", "Ja visto", "A", "https://y/UCa", 600);
    OK(ltf_filtrar(&f, v, 3) == 3, "filtrar: shorts e vistos ficam com os ajustes desligados"); }

  // As listas no arquivo (o LegaSync leva junto com a biblioteca).
  ltf_abas_normalizar("smIvb", b.abas, sizeof b.abas);
  { char *txt = ltbib_texto(&b);
    static LtBib c;
    ltbib_ler(&c, txt);
    OK(c.nPalavras == 1 && c.nBloq == 2 && !strcmp(c.bloq[1].nome, "So Nome") && !c.bloq[1].url[0] &&
       !strcmp(c.abas, b.abas), "arquivo: palavras, canais e abas voltam iguais");
    OK(!ltbib_vazia(&c), "arquivo: so filtros ja nao e biblioteca vazia");
    free(txt); }
  OK(ltbib_palavra_tirar(&b, 0) && b.nPalavras == 0 && ltbib_bloq_tirar(&b, 0) && b.nBloq == 1 &&
     !ltbib_bloq_tirar(&b, 5), "listas: tirar");

  // --- abas ---
  ltf_abas_normalizar(NULL, t, sizeof t);
  OK(!strcmp(t, LTF_ABAS_PADRAO), "abas: vazio = padrao");
  ltf_abas_normalizar("bIxsSm", t, sizeof t);
  OK(!strcmp(t, "bismvgneh"), "abas: inicio sempre visivel, desconhecida e repetida fora, faltantes no fim");
  { char l[16];
    ltf_abas_normalizar("iSvmgnehB", t, sizeof t);
    OK(ltf_abas_visiveis(t, l, 16) == 7 && l[0] == 'i' && l[1] == 'v', "abas: so as visiveis, na ordem");
    OK(!ltf_abas_alternar(t, 0) && ltf_abas_alternar(t, 1) && t[1] == 's' && ltf_abas_n_visiveis(t) == 8,
       "abas: o inicio nao esconde; as outras alternam");
    ltf_abas_mover(t, 8, 0);
    OK(t[0] == 'B' && t[1] == 'i', "abas: mover para o topo");
    ltf_abas_mover(t, 0, 8);
    OK(t[8] == 'B' && t[0] == 'i', "abas: mover para o fim"); }
  OK(!strcmp(ltf_aba_nome('H'), "Shorts") && !strcmp(ltf_aba_icone('g'), "aj_gamepad-2"), "abas: nome e icone");

  // --- DeArrow ---
  OK(ltf_dearrow_ler("{\"titles\":[{\"title\":\">This is a >Better title\",\"original\":false,\"votes\":2,\"locked\":false}],"
                     "\"thumbnails\":[{\"timestamp\":42.5,\"original\":false,\"votes\":0,\"locked\":false}],\"randomTime\":0.3}",
                     t, sizeof t, &tempo) == 3 && !strcmp(t, "This is a Better title") && tempo == 42.5,
     "dearrow: titulo sem as marcas e o instante da capa");
  OK(ltf_dearrow_ler("{\"titles\":[{\"title\":\"Original\",\"original\":true,\"votes\":5}],"
                     "\"thumbnails\":[{\"original\":true,\"votes\":1}]}", t, sizeof t, &tempo) == 0 && !t[0] && tempo < 0,
     "dearrow: original = nada a trocar");
  OK(ltf_dearrow_ler("{\"titles\":[{\"title\":\"Ruim\",\"original\":false,\"votes\":-1,\"locked\":false}],\"thumbnails\":[]}",
                     t, sizeof t, &tempo) == 0, "dearrow: voto negativo nao vale");
  OK(ltf_dearrow_ler("{\"titles\":[{\"title\":\"Travado\",\"original\":false,\"votes\":-2,\"locked\":true}]}",
                     t, sizeof t, &tempo) == 1 && !strcmp(t, "Travado"), "dearrow: travado vale mesmo com voto negativo");
  OK(ltf_dearrow_ler(NULL, t, sizeof t, &tempo) == 0 && ltf_dearrow_ler("Not Found", t, sizeof t, &tempo) == 0,
     "dearrow: sem resposta");
  ltf_dearrow_capa_url("abc", 12.25, u, sizeof u);
  OK(!strcmp(u, "https://dearrow-thumb.ajay.app/api/v1/getThumbnail?videoID=abc&time=12.250"), "dearrow: url da capa");

  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
