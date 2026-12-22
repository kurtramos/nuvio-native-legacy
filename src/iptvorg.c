// Canais gratuitos do iptv-org — ver iptvorg.h.
#include "iptvorg.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

// Categorias de iptv-org.github.io/iptv/categories/ (docs/en/playlists.md).
// Ficam de fora: interactive, woman e xxx (vazias ou adultas) e undefined (sem
// categoria). general passa de 2.900 canais: marcada como grande.
static const IptvOrgLista CATEGORIAS[] = {
  { "categories/news", "Notícias", 0 },
  { "categories/sports", "Esportes", 0 },
  { "categories/movies", "Filmes", 0 },
  { "categories/series", "Séries", 0 },
  { "categories/entertainment", "Entretenimento", 0 },
  { "categories/music", "Música", 0 },
  { "categories/kids", "Infantil", 0 },
  { "categories/animation", "Animação", 0 },
  { "categories/documentary", "Documentários", 0 },
  { "categories/comedy", "Comédia", 0 },
  { "categories/family", "Família", 0 },
  { "categories/classic", "Clássicos", 0 },
  { "categories/culture", "Cultura", 0 },
  { "categories/education", "Educação", 0 },
  { "categories/science", "Ciência", 0 },
  { "categories/lifestyle", "Estilo de vida", 0 },
  { "categories/cooking", "Culinária", 0 },
  { "categories/travel", "Viagem", 0 },
  { "categories/outdoor", "Ao ar livre", 0 },
  { "categories/auto", "Automóveis", 0 },
  { "categories/business", "Negócios", 0 },
  { "categories/weather", "Clima", 0 },
  { "categories/shop", "Compras", 0 },
  { "categories/relax", "Relaxar", 0 },
  { "categories/public", "Público", 0 },
  { "categories/legislative", "Legislativo", 0 },
  { "categories/religious", "Religioso", 0 },
  { "categories/general", "Geral", 1 },
};
// Idiomas (ISO 639-3) de iptv-org.github.io/iptv/languages/. Ingles e
// espanhol passam de 2.400 canais cada: grandes.
static const IptvOrgLista IDIOMAS[] = {
  { "languages/eng", "Inglês", 1 },
  { "languages/spa", "Espanhol", 1 },
  { "languages/por", "Português", 0 },
  { "languages/fra", "Francês", 0 },
  { "languages/deu", "Alemão", 0 },
  { "languages/ita", "Italiano", 0 },
  { "languages/fil", "Filipino", 0 },
  { "languages/tgl", "Tagalo", 0 },
  { "languages/kor", "Coreano", 0 },
  { "languages/jpn", "Japonês", 0 },
  { "languages/zho", "Chinês", 0 },
  { "languages/hin", "Hindi", 0 },
  { "languages/ara", "Árabe", 0 },
  { "languages/rus", "Russo", 0 },
  { "languages/ind", "Indonésio", 0 },
  { "languages/msa", "Malaio", 0 },
  { "languages/vie", "Vietnamita", 0 },
  { "languages/tha", "Tailandês", 0 },
  { "languages/tur", "Turco", 0 },
  { "languages/nld", "Holandês", 0 },
  { "languages/pol", "Polonês", 0 },
  { "languages/ron", "Romeno", 0 },
  { "languages/ukr", "Ucraniano", 0 },
  { "languages/ell", "Grego", 0 },
  { "languages/swe", "Sueco", 0 },
  { "languages/dan", "Dinamarquês", 0 },
  { "languages/nor", "Norueguês", 0 },
  { "languages/fin", "Finlandês", 0 },
  { "languages/ces", "Tcheco", 0 },
  { "languages/slk", "Eslovaco", 0 },
  { "languages/hun", "Húngaro", 0 },
  { "languages/bul", "Búlgaro", 0 },
  { "languages/srp", "Sérvio", 0 },
  { "languages/hrv", "Croata", 0 },
  { "languages/bos", "Bósnio", 0 },
  { "languages/slv", "Esloveno", 0 },
  { "languages/lit", "Lituano", 0 },
  { "languages/lav", "Letão", 0 },
  { "languages/est", "Estoniano", 0 },
  { "languages/cat", "Catalão", 0 },
  { "languages/fas", "Persa", 0 },
  { "languages/heb", "Hebraico", 0 },
  { "languages/tam", "Tâmil", 0 },
  { "languages/ben", "Bengali", 0 },
  { "languages/urd", "Urdu", 0 },
};

int iptvorg_categorias(const IptvOrgLista **out) {
  if (out) *out = CATEGORIAS;
  return (int)(sizeof CATEGORIAS / sizeof *CATEGORIAS);
}
int iptvorg_idiomas(const IptvOrgLista **out) {
  if (out) *out = IDIOMAS;
  return (int)(sizeof IDIOMAS / sizeof *IDIOMAS);
}

int iptvorg_pais_caminho(const char *iso2, char *dst, size_t n) {
  char c[3];
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!iso2 || !isalpha((unsigned char)iso2[0]) || !isalpha((unsigned char)iso2[1]) || iso2[2]) return 0;
  c[0] = (char)tolower((unsigned char)iso2[0]);
  c[1] = (char)tolower((unsigned char)iso2[1]);
  c[2] = 0;
  if (!strcmp(c, "gb")) { c[0] = 'u'; c[1] = 'k'; }   // o iptv-org chama o Reino Unido de UK
  int k = snprintf(dst, n, "countries/%s", c);
  return k > 0 && (size_t)k < n;
}

// Caminho aceito: "countries/<2 letras ou int>", "categories/<letras>" ou
// "languages/<3 letras>", tudo minusculo. Nada de barra, ponto ou consulta.
static int caminhoValido(const char *s, size_t len) {
  static const struct { const char *pre; size_t min, max; } F[] = {
    { "countries/", 2, 3 }, { "categories/", 3, 16 }, { "languages/", 3, 3 },
  };
  for (size_t f = 0; f < sizeof F / sizeof *F; f++) {
    size_t p = strlen(F[f].pre), resto;
    if (len <= p || strncmp(s, F[f].pre, p)) continue;
    resto = len - p;
    if (resto < F[f].min || resto > F[f].max) return 0;
    for (size_t i = p; i < len; i++) if (s[i] < 'a' || s[i] > 'z') return 0;
    if (f == 0 && resto == 3 && strncmp(s + p, "int", 3)) return 0;
    return 1;
  }
  return 0;
}

int iptvorg_url(const char *caminho, char *dst, size_t n) {
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!caminho || !caminhoValido(caminho, strlen(caminho))) return 0;
  int k = snprintf(dst, n, "%s%s.m3u", IPTVORG_BASE, caminho);
  if (k <= 0 || (size_t)k >= n) { dst[0] = 0; return 0; }
  return 1;
}

int iptvorg_caminho(const char *url, char *dst, size_t n) {
  size_t b = strlen(IPTVORG_BASE), len;
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!url) return 0;
  // http:// tambem conta: a mesma lista, digitada a mao.
  if (!strncmp(url, "http://", 7) && !strncmp(url + 7, &IPTVORG_BASE[8], b - 8)) url += 7 + (b - 8);
  else if (!strncmp(url, IPTVORG_BASE, b)) url += b;
  else return 0;
  len = strlen(url);
  if (len < 5 || strcmp(url + len - 4, ".m3u")) return 0;
  len -= 4;
  if (!caminhoValido(url, len) || len >= n) return 0;
  memcpy(dst, url, len);
  dst[len] = 0;
  return 1;
}

int iptvorg_grande(const char *caminho) {
  if (!caminho) return 0;
  for (size_t i = 0; i < sizeof CATEGORIAS / sizeof *CATEGORIAS; i++)
    if (!strcmp(caminho, CATEGORIAS[i].caminho)) return CATEGORIAS[i].grande;
  for (size_t i = 0; i < sizeof IDIOMAS / sizeof *IDIOMAS; i++)
    if (!strcmp(caminho, IDIOMAS[i].caminho)) return IDIOMAS[i].grande;
  return 0;
}
