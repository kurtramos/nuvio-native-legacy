// tests/lmletra.sh: a parte pura da letra da LegacyMusic (src/lmletra_texto.c)
// — limpar o titulo do YouTube, ler o LRC, escolher o resultado do LRCLIB.
#include "../src/lmletra.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

static int limpa(const char *titulo, const char *canal, const char *tEsperado, const char *aEsperado) {
  char t[200], a[100];
  lmletra_limpar(titulo, canal, t, sizeof t, a, sizeof a);
  if (strcmp(t, tEsperado) || strcmp(a, aEsperado)) {
    printf("   limpar(\"%s\", \"%s\") = \"%s\" / \"%s\"\n", titulo, canal, t, a);
    return 0;
  }
  return 1;
}

int main(void) {
  LmLinha l[32];
  char txt[1024];
  int n;

  // --- limpar ------------------------------------------------------------------
  OK(limpa("Never Gonna Give You Up", "Rick Astley - Topic", "Never Gonna Give You Up", "Rick Astley"),
     "limpar: canal Topic vira o artista");
  OK(limpa("Rick Astley - Never Gonna Give You Up (Official Music Video)", "Rick Astley",
           "Never Gonna Give You Up", "Rick Astley"), "limpar: Artista - Musica (Official Music Video)");
  OK(limpa("Adele - Hello [Lyrics]", "7clouds", "Hello", "Adele"), "limpar: [Lyrics] e canal de terceiros");
  OK(limpa("Shape of You (feat. Stormzy) [Official Audio]", "Ed Sheeran - Topic", "Shape of You", "Ed Sheeran"),
     "limpar: (feat. X) e [Official Audio]");
  OK(limpa("Calvin Harris ft. Rihanna - This Is What You Came For", "CalvinHarrisVEVO",
           "This Is What You Came For", "Calvin Harris"), "limpar: ft. no artista, canal VEVO");
  OK(limpa("Hello ft. Someone", "Adele - Topic", "Hello", "Adele"), "limpar: ft. solto no titulo");
  OK(limpa("Here Comes the Sun - Remastered 2009", "The Beatles - Topic", "Here Comes the Sun", "The Beatles"),
     "limpar: - Remastered 2009 e versao, nao artista");
  OK(limpa("(I Can't Get No) Satisfaction (Mono)", "The Rolling Stones - Topic",
           "(I Can't Get No) Satisfaction (Mono)", "The Rolling Stones"), "limpar: parentese do titulo fica");
  OK(limpa("BLACKPINK - 'How You Like That' M/V", "BLACKPINK", "How You Like That", "BLACKPINK"),
     "limpar: M/V solto no fim e aspas simples saem");
  OK(limpa("Dua Lipa - Levitating (Official Lyrics Video) | Future Nostalgia", "Dua Lipa", "Levitating", "Dua Lipa"),
     "limpar: corte no | e no ruido");
  OK(limpa("\xe2\x80\x9c" "Anti-Hero\xe2\x80\x9d", "Taylor Swift - Topic", "Anti-Hero", "Taylor Swift"),
     "limpar: aspas curvas saem, hifen sem espaco fica");
  OK(limpa("Despacito \xe3\x80\x90" "MV\xe3\x80\x91 (Video Oficial)", "Luis Fonsi", "Despacito", "Luis Fonsi"),
     "limpar: \xe3\x80\x90" "MV\xe3\x80\x91 e (Video Oficial)");
  OK(limpa("Song Title (Live)", "Band - Topic", "Song Title", "Band"), "limpar: (Live) sai");
  OK(limpa("", "Artist", "", "Artist"), "limpar: titulo vazio");

  // --- LRC ---------------------------------------------------------------------
  n = lmletra_lrc("[ar:Rick Astley]\n[ti:Never Gonna]\n[length: 03:33]\n[offset:+100]\n"
                  "[00:18.68]We're no strangers to love\r\n"
                  "[00:22.85] You know the rules  \n"
                  "[01:02][02:30.5]Never gonna give you up\n"
                  "[00:27.104]And so do I\n"
                  "texto sem tempo\n"
                  "[00:30.00]\n"
                  "[00:31:50]Separador com dois pontos\n", l, 32, txt, sizeof txt);
  OK(n == 7, "lrc: 7 linhas (etiquetas e linha sem tempo fora; dois tempos = duas linhas)");
  OK(n == 7 && l[0].ms == 18680 && !strcmp(txt + l[0].off, "We're no strangers to love"), "lrc: [mm:ss.xx] e \\r\\n");
  OK(n == 7 && l[1].ms == 22850 && !strcmp(txt + l[1].off, "You know the rules"), "lrc: pontas aparadas");
  OK(n == 7 && l[2].ms == 27104, "lrc: [mm:ss.xxx] em ms, em ordem de tempo");
  OK(n == 7 && l[3].ms == 30000 && !strcmp(txt + l[3].off, ""), "lrc: linha vazia fica (pausa)");
  OK(n == 7 && l[4].ms == 31500, "lrc: [mm:ss:xx]");
  OK(n == 7 && l[5].ms == 62000 && l[6].ms == 150500 && l[5].off == l[6].off &&
     !strcmp(txt + l[6].off, "Never gonna give you up"), "lrc: [mm:ss] e [mm:ss.x], varios tempos, um texto");
  n = lmletra_lrc("[00:01.00]<00:01.00> Ola <00:01.50> mundo\n", l, 32, txt, sizeof txt);
  OK(n == 1 && !strcmp(txt + l[0].off, "Ola mundo"), "lrc: tempo de palavra sai do texto");
  OK(lmletra_lrc("[ar:x]\nsem tempo\n[99:7]\n", l, 32, txt, sizeof txt) == 0, "lrc: nada valido = 0");
  OK(lmletra_lrc(NULL, l, 32, txt, sizeof txt) == 0, "lrc: NULL");
  n = lmletra_lrc("\xef\xbb\xbf[00:05.00]A\n[00:06.00]B\n[00:07.00]C\n", l, 2, txt, sizeof txt);
  OK(n == 2 && l[0].ms == 5000, "lrc: BOM e teto de linhas");

  // --- linha em -----------------------------------------------------------------
  n = lmletra_lrc("[00:10.00]a\n[00:20.00]b\n[00:30.00]c\n", l, 32, txt, sizeof txt);
  OK(lmletra_linha_em(l, n, 0) == -1 && lmletra_linha_em(l, n, 10000) == 0 && lmletra_linha_em(l, n, 19999) == 0 &&
     lmletra_linha_em(l, n, 25000) == 1 && lmletra_linha_em(l, n, 999999) == 2, "linha_em: a ultima que ja comecou");

  // --- simples -------------------------------------------------------------------
  n = lmletra_simples("\n\nPrimeira\r\n  Segunda  \n\n\n\nTerceira\n\n", l, 32, txt, sizeof txt);
  OK(n == 4 && l[0].ms == -1 && !strcmp(txt + l[0].off, "Primeira") && !strcmp(txt + l[1].off, "Segunda") &&
     !strcmp(txt + l[2].off, "") && !strcmp(txt + l[3].off, "Terceira"), "simples: vazias juntas, pontas fora");
  OK(lmletra_linha_em(l, n, 5000) == -1, "simples: sem tempo, nenhuma linha atual");

  // --- url -----------------------------------------------------------------------
  { char u[64];
    lmletra_url_cod("Ação & Co/1", u, sizeof u);
    OK(!strcmp(u, "A%C3%A7%C3%A3o%20%26%20Co%2F1"), "url: UTF-8, espaco, & e /");
    lmletra_url_cod("abc def", u, 6);
    OK(!strcmp(u, "abc"), "url: corta sem quebrar %XX"); }

  // --- LRCLIB ---------------------------------------------------------------------
  { const char *busca =
      "[{\"id\":1,\"trackName\":\"Hello\",\"duration\":366.0,\"plainLyrics\":\"x\",\"syncedLyrics\":\"[00:01.00]x\"},"
      "{\"id\":2,\"trackName\":\"Hello\",\"duration\":295.0,\"plainLyrics\":\"Hello, it's me\",\"syncedLyrics\":null},"
      "{\"id\":3,\"trackName\":\"Hello\",\"duration\":296.0,\"plainLyrics\":\"Hello\",\"syncedLyrics\":\"[00:01.00]Hello\\n[00:05.00]It's me\"},"
      "{\"id\":4,\"trackName\":\"Hello\",\"duration\":295.0,\"instrumental\":true,\"plainLyrics\":null,\"syncedLyrics\":null}]";
    const char *f = NULL, *o = lmletra_escolher(busca, 295.0, &f);
    LmLetra le;
    OK(o && strstr(o, "\"id\":3") == o + 1, "escolher: sincronizada perto da duracao ganha");
    OK(o && lmletra_ler(o, f, &le) == 1 && le.sincronizada && le.n == 2 && le.linhas[1].ms == 5000 &&
       !strcmp(le.texto + le.linhas[1].off, "It's me"), "ler: syncedLyrics com \\n do JSON");
    lmletra_liberar(&le);
    o = lmletra_escolher(busca, 100.0, &f);
    OK(o == NULL, "escolher: duracao longe demais = nenhum");
    o = lmletra_escolher(busca, 0.0, &f);
    OK(o && strstr(o, "\"id\":1") == o + 1, "escolher: sem duracao, a primeira sincronizada");
    { int q = 0;   // "Find other lyrics": the best first, then the next ones
      o = lmletra_escolher_n(busca, 295.0, 20.0, 0, &f, &q); OK(q == 2 && o && strstr(o, "\"id\":3") == o + 1, "escolher_n: the best one, and how many");
      o = lmletra_escolher_n(busca, 295.0, 20.0, 1, &f, &q); OK(o && strstr(o, "\"id\":2") == o + 1, "escolher_n: the second");
      OK(!lmletra_escolher_n(busca, 295.0, 20.0, 2, &f, &q), "escolher_n: no more");
      o = lmletra_escolher_n(busca, 295.0, 0.0, 2, &f, &q); OK(q == 3 && o && strstr(o, "\"id\":1") == o + 1, "escolher_n: any length");
      OK(lmletra_ler(o, f, &le) && (lmletra_sem_tempo(&le), !le.sincronizada && le.n == 1 && le.linhas[0].ms == -1), "sem_tempo: the words stay, the times go"); lmletra_liberar(&le); }
    OK(lmletra_escolher("[]", 200.0, &f) == NULL && lmletra_escolher("{\"code\":404}", 200.0, &f) == NULL,
       "escolher: vazio e erro"); }
  { const char *get = "{\"id\":9,\"instrumental\":false,\"plainLyrics\":\"Linha um\\nLinha dois\",\"syncedLyrics\":null}";
    LmLetra le;
    OK(lmletra_ler(get, NULL, &le) == 1 && !le.sincronizada && le.n == 2 && !strcmp(le.texto + le.linhas[1].off, "Linha dois"),
       "ler: so a simples");
    lmletra_liberar(&le);
    OK(lmletra_ler("{\"instrumental\":true,\"plainLyrics\":null,\"syncedLyrics\":null}", NULL, &le) == 0, "ler: instrumental");
    OK(lmletra_ler("{\"syncedLyrics\":\"sem tempo nenhum\",\"plainLyrics\":\"A\"}", NULL, &le) == 1 && !le.sincronizada &&
       le.n == 1, "ler: LRC invalido cai na simples");
    lmletra_liberar(&le); }

  // Legacy+ step 3: fontes permitidas e legendas WebVTT do YouTube.
  { const char *ambas = "{\"syncedLyrics\":\"[00:01.00]Um\\n[00:02.00]Dois\",\"plainLyrics\":\"Um\\nDois\"}";
    LmLetra le;
    OK(lmletra_ler_fontes(ambas, NULL, &le, 0, 1) == 1 && !le.sincronizada && le.n == 2, "fontes: so simples");
    lmletra_liberar(&le);
    OK(lmletra_ler_fontes(ambas, NULL, &le, 1, 0) == 1 && le.sincronizada && le.linhas[1].ms == 2000, "fontes: so sincronizada");
    lmletra_liberar(&le);
    OK(lmletra_ler_fontes("{\"plainLyrics\":\"A\"}", NULL, &le, 1, 0) == 0, "fontes: simples recusada");
    OK(lmletra_ler_fontes(ambas, NULL, &le, 0, 0) == 0, "fontes: nenhuma"); }
  { const char *vtt = "WEBVTT\nKind: captions\nLanguage: en\n\n1\n00:00:01.500 --> 00:00:04.000 align:start\n"
                      "<c>Hello</c> &amp; world\nsecond line\n\n00:05.250 --> 00:07.000\n\u266a Hello &amp; world \u266a\n\n"
                      "00:00:07.000 --> 00:00:08.000\n\u266a Hello &amp; world \u266a\n\n00:00:09.000 --> 00:00:10.000\n\n";
    LmLetra le;
    OK(lmletra_de_vtt(vtt, &le) == 1 && le.sincronizada && le.n == 2, "vtt: duas falas (repetida e vazia saem)");
    OK(le.n == 2 && le.linhas[0].ms == 1500 && !strcmp(le.texto + le.linhas[0].off, "Hello & world second line"), "vtt: tags, entidade e linhas juntas");
    OK(le.n == 2 && le.linhas[1].ms == 5250, "vtt: tempo mm:ss.mmm");
    lmletra_liberar(&le);
    OK(lmletra_de_vtt("WEBVTT\n\n", &le) == 0, "vtt: sem fala"); }

  printf(falhas ? "\nlmletra: %d falha(s)\n" : "\nlmletra: tudo ok\n", falhas);
  return falhas ? 1 : 0;
}
