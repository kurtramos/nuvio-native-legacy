#include "naovideo.h"
#include "mediaurl.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>

static int terminaCom(const char *s, size_t n, const char *suf) {
  size_t k = strlen(suf);
  return n >= k && !strncasecmp(s + n - k, suf, k);
}

// Manifesto identificado pela extensao, sem query nem fragmento.
static int urlDeManifesto(const char *url) {
  size_t n;
  if (!url) return 0;
  n = strcspn(url, "?#");
  return terminaCom(url, n, ".m3u8") || terminaCom(url, n, ".mpd") || terminaCom(url, n, ".m3u");
}

int naovideo_mime(const char *mime, const char *url, long corpo) {
  static const char *const ruins[] = { "text/html", "application/xhtml", "application/json",
    "text/json", "text/javascript", "application/javascript" };
  char m[96];
  size_t k = 0;
  url = nv_media_url(url);
  int manifesto = urlDeManifesto(url);
  // Links antigos de HLS tambem anunciam o formato fora da extensao.
  int hls = manifesto || (url && (strstr(url, "m3u8") || strstr(url, "M3U8")));
  if (mime) for (; *mime && *mime != ';' && k + 1 < sizeof m; mime++)
    if (*mime != ' ') m[k++] = (char)tolower((unsigned char)*mime);
  m[k] = 0;
  // Corpo inteiro e minusculo: nenhum video cabe em 63 bytes. Manifesto fica de
  // fora porque a playlist sem segmento tem o proprio veredito (playlistVazia).
  if (corpo >= 0 && corpo < 64 && !hls) return 1;
  if (!m[0]) return 0;
  for (size_t i = 0; i < sizeof ruins / sizeof *ruins; i++)
    if (!strncmp(m, ruins[i], strlen(ruins[i]))) return 1;
  if (!strcmp(m, "application/x-nzb") || !strcmp(m, "application/nzb")) return 1;
  if (!strcmp(m, "application/xml") || !strcmp(m, "text/xml")) return !manifesto;
  if (!strcmp(m, "text/plain")) return !hls;
  return 0;
}

// Palavra inteira (nao "terror" para "error").
static int palavra(const char *t, const char *p) {
  size_t k = strlen(p);
  for (const char *a = t; (a = strstr(a, p)); a += k) {
    int ini = a == t || !isalnum((unsigned char)a[-1]);
    int fim = !isalnum((unsigned char)a[k]);
    if (ini && fim) return 1;
  }
  return 0;
}

// Tokens que so um arquivo de video traz. Presente qualquer um, e filme.
static int temDadoDeVideo(const char *t) {
  static const char *const fr[] = { "2160p", "1080p", "720p", "480p", "576p", "1440p", "4k",
    "uhd", "hdr", "hdr10", "dolby", "hevc", "x265", "x264", "h264", "h.264", "h265", "h.265",
    "av1", "remux", "bluray", "blu-ray", "web-dl", "webrip", "webdl", "hdtv", "bdrip", "dvdrip",
    "atmos", "ddp", "dts", "aac", "ac3", ".mkv", ".mp4", ".avi" };
  for (size_t i = 0; i < sizeof fr / sizeof *fr; i++)
    if (strstr(t, fr[i])) return 1;
  // "12.4 GB", "800 MB", "1.2GB".
  for (const char *a = t; *a; a++)
    if (isdigit((unsigned char)*a)) {
      const char *b = a;
      while (isdigit((unsigned char)*b) || *b == '.' || *b == ',') b++;
      while (*b == ' ') b++;
      if ((b[0] == 'g' || b[0] == 'm') && b[1] == 'b' && !isalnum((unsigned char)b[2])) return 1;
      a = b > a ? b - 1 : a;
    }
  return 0;
}

// An add-on selling itself: "CDN (Premium) Upgrade", "Christmas Sale", "Upgrade to Premium".
// Only a short line (an advert is the whole entry), and "upgrade" only next to a plan word and
// without a year, so a film's own link never counts.
static int temAno(const char *t) {
  for (const char *a = t; *a; a++)
    if ((a == t || !isdigit((unsigned char)a[-1])) && (!strncmp(a, "19", 2) || !strncmp(a, "20", 2)) &&
        isdigit((unsigned char)a[2]) && isdigit((unsigned char)a[3]) && !isdigit((unsigned char)a[4])) return 1;
  return 0;
}
static int propaganda(const char *t) {
  static const char *const vendas[] = { "christmas sale", "xmas sale", "new year sale", "black friday sale",
    "cyber monday sale", "summer sale", "winter sale", "halloween sale", "holiday sale", "limited time offer",
    "% off", "promo code", "discount code", "go premium", "get premium", "buy premium", "subscribe to premium" };
  static const char *const planos[] = { "premium", "vip", "pro", "plan", "subscription", "account" };
  if (strlen(t) > 160) return 0;
  for (size_t i = 0; i < sizeof vendas / sizeof *vendas; i++)
    if (strstr(t, vendas[i])) return 1;
  if (!palavra(t, "upgrade") || temAno(t)) return 0;
  for (size_t i = 0; i < sizeof planos / sizeof *planos; i++)
    if (palavra(t, planos[i])) return 1;
  return 0;
}

int naovideo_nome(const char *rotulo, const char *descricao, int altura, long tamanhoMB) {
  // Frases (casam em qualquer ponto), em ingles, portugues, espanhol, frances e
  // alemao: os idiomas do app em que os addons mais escrevem.
  static const char *const frases[] = {
    "support the project", "support this project", "support the addon", "support the add-on",
    "support the development", "support us", "support me", "support our", "donate", "donation",
    "patreon", "ko-fi", "kofi", "buymeacoffee", "buy me a coffee", "paypal.me", "become a patron",
    "join the discord", "join our discord", "join us on discord", "join discord", "discord.gg",
    "join the telegram", "join our telegram", "join telegram", "t.me/",
    "not available", "currently unavailable", "stream unavailable", "no streams available",
    "nao disponivel", "indisponivel", "não disponível", "indisponível", "sem fontes disponiveis",
    "no disponible", "non disponible", "nicht verfugbar", "nicht verfügbar",
    "please configure", "configure the addon", "configure your", "configure addon",
    "not configured", "needs configuration", "configuration required", "configuracao necessaria",
    "configuração necessária", "configure o addon", "please install", "install the addon",
    "install the add-on", "install our", "install addon", "instale o addon",
    "apoie o projeto", "apoie o addon", "faca uma doacao", "faça uma doação", "doacao", "doação",
    "donacion", "donación", "apoya el proyecto", "faire un don", "soutenez le projet",
    "spenden", "unterstutze das projekt", "unterstütze das projekt",
    "note:", "notice:", "warning:", "aviso:", "nota:", "link expired", "token expired",
    "subscription expired", "trial expired", "api key", "invalid key", "invalid api",
    "{}", "[object object]", "missing config", "no config"
  };
  static const char *const palavras[] = { "unavailable", "error", "erro", "expired", "expirado",
    "indisponivel", "fehler", "configure", "unconfigured" };
  char t[2048];
  size_t k = 0;
  if (altura > 0 || tamanhoMB > 0) return 0;
  for (const char *a = rotulo; a && *a && k + 1 < sizeof t; a++) t[k++] = (char)tolower((unsigned char)*a);
  if (k + 1 < sizeof t) t[k++] = ' ';
  for (const char *a = descricao; a && *a && k + 1 < sizeof t; a++) t[k++] = (char)tolower((unsigned char)*a);
  t[k] = 0;
  if (!t[0] || temDadoDeVideo(t)) return 0;
  for (size_t i = 0; i < sizeof frases / sizeof *frases; i++)
    if (strstr(t, frases[i])) return 1;
  for (size_t i = 0; i < sizeof palavras / sizeof *palavras; i++)
    if (palavra(t, palavras[i])) return 1;
  for (char *a = t; *a; a++) if (*a == '\n' || *a == '\r' || *a == '\t') *a = ' ';   // one name over two lines
  return propaganda(t) ? 2 : 0;
}
