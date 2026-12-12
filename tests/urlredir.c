// Link de resultado do Google e pagina de meta refresh no lugar da lista
// M3U/XMLTV (src/urlredir.h). Sem rede.
//
//   bash tests/urlredir.sh
#include "urlredir.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define CONFERE(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

static void google(const char *in, int esperado, const char *saida) {
  char d[1100];
  int r = urlredir_google(in, d, sizeof d);
  if (r != esperado || strcmp(d, saida)) {
    printf("FALHOU google(\"%s\"): %d \"%s\", esperava %d \"%s\"\n", in, r, d, esperado, saida);
    falhas++;
  }
}

static void refresh(const char *html, int esperado, const char *saida) {
  char d[1100];
  int r = urlredir_meta_refresh(html, strlen(html), d, sizeof d);
  if (r != esperado || strcmp(d, saida)) {
    printf("FALHOU refresh(\"%s\"): %d \"%s\", esperava %d \"%s\"\n", html, r, d, esperado, saida);
    falhas++;
  }
}

int main(void) {
  // google.com/url?q= (o caso da TCL), com &sa= e outros parametros atras.
  google("https://www.google.com/url?q=http://lista.exemplo.tv/get.php?x=1&sa=D&source=editors&ust=17&usg=AOv",
         1, "http://lista.exemplo.tv/get.php?x=1");
  // Query codificada: %3A%2F%2F, %3F, %26, %3D voltam a ser URL.
  google("https://www.google.com/url?sa=t&rct=j&q=&esrc=s&url=https%3A%2F%2Fiptv.exemplo.org%2Flista.m3u%3Fusuario%3Dana%26senha%3Dx1%26tipo%3Dm3u_plus&ved=2ah&usg=AOv",
         1, "https://iptv.exemplo.org/lista.m3u?usuario=ana&senha=x1&tipo=m3u_plus");
  // google.com.ph/url?url=, sem www, http, maiusculas no esquema e no host.
  google("HTTP://Google.COM.PH/url?url=https%3a%2f%2fcdn.exemplo.ph%2fpinoy.m3u&sa=U", 1,
         "https://cdn.exemplo.ph/pinoy.m3u");
  google("https://www.google.co.uk/url?q=https://a.exemplo/x.xml.gz", 1, "https://a.exemplo/x.xml.gz");
  google("https://google.de/url?q=https://a.exemplo/b", 1, "https://a.exemplo/b");
  google("https://www.google.com:443/url?q=https://a.exemplo/b", 1, "https://a.exemplo/b");
  // Sem esquema (copiado da barra de endereco) e com espaco/linha nas pontas.
  google("www.google.com/url?q=https://a.exemplo/lista.m3u", 1, "https://a.exemplo/lista.m3u");
  google("  https://www.google.com/url?q=https://a.exemplo/l.m3u&sa=D \n", 1, "https://a.exemplo/l.m3u");
  // q= vazio e url= depois: vale o que for URL.
  google("https://www.google.com/url?q=&sa=t&url=http%3A%2F%2Fb.exemplo%2Fc.m3u", 1, "http://b.exemplo/c.m3u");
  // Fragmento depois do destino nao entra.
  google("https://www.google.com/url?q=https://a.exemplo/l.m3u#frag", 1, "https://a.exemplo/l.m3u");
  // Duas camadas de Google.
  google("https://www.google.com/url?q=https%3A%2F%2Fwww.google.com%2Furl%3Fq%3Dhttps%253A%252F%252Fz.exemplo%252Fz.m3u",
         1, "https://z.exemplo/z.m3u");
  // % sem dois hexadecimais fica como esta.
  google("https://www.google.com/url?q=https://a.exemplo/100%25%zz", 1, "https://a.exemplo/100%%zz");

  // NAO e redirecionamento do Google: fica igual, devolve 0.
  google("http://lista.exemplo.tv/get.php?username=a&password=b&type=m3u", 0,
         "http://lista.exemplo.tv/get.php?username=a&password=b&type=m3u");
  google("https://www.google.com/search?q=https://a.exemplo/l.m3u", 0,
         "https://www.google.com/search?q=https://a.exemplo/l.m3u");
  google("https://google.exemplo.com/url?q=https://a.exemplo/l.m3u", 0,
         "https://google.exemplo.com/url?q=https://a.exemplo/l.m3u");
  google("https://notgoogle.com/url?q=https://a.exemplo/l.m3u", 0, "https://notgoogle.com/url?q=https://a.exemplo/l.m3u");
  google("https://drive.google.com/url?q=https://a.exemplo/l.m3u", 0,
         "https://drive.google.com/url?q=https://a.exemplo/l.m3u");
  google("https://user@www.google.com/url?q=https://a.exemplo/", 0, "https://user@www.google.com/url?q=https://a.exemplo/");
  google("https://www.google.com/urlx?q=https://a.exemplo/", 0, "https://www.google.com/urlx?q=https://a.exemplo/");
  google("ftp://www.google.com/url?q=https://a.exemplo/", 0, "ftp://www.google.com/url?q=https://a.exemplo/");

  // Malformados: destino ausente, sem http, sem host, com espaco ou controle.
  google("https://www.google.com/url?sa=D", 0, "https://www.google.com/url?sa=D");
  google("https://www.google.com/url?q=", 0, "https://www.google.com/url?q=");
  google("https://www.google.com/url?q=javascript:alert(1)", 0, "https://www.google.com/url?q=javascript:alert(1)");
  google("https://www.google.com/url?q=https://", 0, "https://www.google.com/url?q=https://");
  google("https://www.google.com/url?q=https%3A%2F%2Fa.exemplo%2Fl%0A.m3u", 0,
         "https://www.google.com/url?q=https%3A%2F%2Fa.exemplo%2Fl%0A.m3u");
  google("https://www.google.com/url?q=https://a.exemplo/a%20b", 0, "https://www.google.com/url?q=https://a.exemplo/a%20b");
  google("https://www.google.com/url", 0, "https://www.google.com/url");
  google("", 0, "");
  google("%", 0, "%");
  { char d[8] = "x";
    CONFERE(urlredir_google(NULL, d, sizeof d) == 0 && !d[0]);
    CONFERE(urlredir_google("https://www.google.com/url?q=https://a.exemplo/l.m3u", NULL, 0) == 0);
    // Nao cabe: fica a original (cortada), devolve 0.
    CONFERE(urlredir_google("https://www.google.com/url?q=https://a.exemplo/l.m3u", d, sizeof d) == 0);
    CONFERE(!strcmp(d, "https:/")); }
  // No proprio buffer.
  { char b[200] = "https://www.google.com/url?q=https%3A%2F%2Fa.exemplo%2Fl.m3u&sa=D";
    CONFERE(urlredir_google(b, b, sizeof b) == 1 && !strcmp(b, "https://a.exemplo/l.m3u"));
    CONFERE(urlredir_google(b, b, sizeof b) == 0 && !strcmp(b, "https://a.exemplo/l.m3u")); }

  // META REFRESH: a pagina "Redirecting" do Google e variacoes.
  refresh("<html><head><meta content=\"0;url=https://a.exemplo/l.m3u?x=1&amp;y=2\" http-equiv=\"refresh\">"
          "</head><body>Redirecting</body></html>", 1, "https://a.exemplo/l.m3u?x=1&y=2");
  refresh("<HTML><HEAD><META HTTP-EQUIV=\"Refresh\" CONTENT=\"5; URL='http://b.exemplo/c.m3u'\"></HEAD></HTML>", 1,
          "http://b.exemplo/c.m3u");
  refresh("<meta http-equiv='refresh' content='0; url=https://c.exemplo/d&#38;e&#x26;f'>", 1,
          "https://c.exemplo/d&e&f");
  refresh("<meta http-equiv=refresh content=0;url=https://d.exemplo/e.m3u>", 1, "https://d.exemplo/e.m3u");
  // Dois <meta>: vale o de refresh.
  refresh("<meta charset=\"utf-8\"><meta name=\"refresh\" content=\"0;url=https://x.exemplo/\">"
          "<meta http-equiv=\"refresh\" content=\"0;url=https://y.exemplo/y.m3u\">", 1, "https://y.exemplo/y.m3u");
  // Sem URL, URL relativa, outro http-equiv, sem meta, tag sem fim: 0.
  refresh("<meta http-equiv=\"refresh\" content=\"30\">", 0, "");
  refresh("<meta http-equiv=\"refresh\" content=\"0;url=/outra/pagina\">", 0, "");
  refresh("<meta http-equiv=\"content-type\" content=\"text/html; url=https://a.exemplo/\">", 0, "");
  refresh("#EXTM3U\n#EXTINF:-1,Canal\nhttp://a.exemplo/1.ts\n", 0, "");
  refresh("<meta http-equiv=\"refresh\" content=\"0;url=https://a.exemplo/", 0, "");
  refresh("", 0, "");
  { char d[8];
    CONFERE(urlredir_meta_refresh(NULL, 10, d, sizeof d) == 0 && !d[0]);
    // Nao cabe: 0.
    const char *html = "<meta http-equiv=refresh content=\"0;url=https://a.exemplo/l.m3u\">";
    CONFERE(urlredir_meta_refresh(html, strlen(html), d, sizeof d) == 0 && !d[0]); }
  // O corpo nao precisa de NUL: so os `n` bytes contam.
  { const char corpo[] = "<meta http-equiv=\"refresh\" content=\"0;url=https://a.exemplo/x\">LIXO";
    char d[100];
    CONFERE(urlredir_meta_refresh(corpo, strlen(corpo) - 4, d, sizeof d) == 1 && !strcmp(d, "https://a.exemplo/x"));
    CONFERE(urlredir_meta_refresh(corpo, 30, d, sizeof d) == 0); }

  if (falhas) { printf("urlredir: %d falha(s)\n", falhas); return 1; }
  printf("urlredir: ok\n");
  return 0;
}
