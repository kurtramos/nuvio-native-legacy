// Pure part of lmfilme.c (tests/lmfilme.c includes it alone).
void lmf_chave(const char *u, const char *id, char *d, size_t n) {
  unsigned long long h = 1469598103934665603ull;
  const char *p, *f;
  if (!u || !u[0]) u = id ? id : "";
  f = u + strlen(u);
  // Addresses carry the size (=w226-h226, /mqdefault.jpg, 600x600bb.jpg) or a new password each time (?u=..&t=..).
  if ((strstr(u, "googleusercontent.com") || strstr(u, "ggpht.com")) && (p = strrchr(u, '=')) != NULL && (p[1] == 'w' || p[1] == 's')) f = p;
  else if ((p = strstr(u, "i.ytimg.com/vi/")) != NULL || (strstr(u, "mzstatic.com") && (p = u)) || (strstr(u, "dzcdn.net/") && (p = u))) { const char *b = strrchr(u, '/'); if (b && b > p) f = b; }
  else if ((p = strchr(u, '?')) != NULL) {
    f = p;
    for (const char *q = p; q; q = strchr(q + 1, '&'))
      if (!strncmp(q + 1, "id=", 3)) { for (q += 4; *q && *q != '&'; q++) h = (h ^ (unsigned char)*q) * 1099511628211ull; break; }
  }
  for (p = u; p < f; p++) h = (h ^ (unsigned char)*p) * 1099511628211ull;
  snprintf(d, n, "%016llx", h);
}
int lmf_ler(const char *t, LmfGuardado *g, int max) {
  int n = 0;
  while (t && *t && n < max) {
    LmfGuardado x;
    char c[20];
    int cx, cy;
    if (sscanf(t, "%16[0-9a-f] %ld %ld %d %d", c, &x.ini, &x.dur, &cx, &cy) == 5 && strlen(c) == 16 && x.ini >= 0 && x.dur > 0 && x.dur <= LMF_MAX_MS) {
      memcpy(x.chave, c, sizeof c);
      x.cx = (float)(cx < 0 ? 0 : cx > 1000 ? 1000 : cx) / 1000.0f; x.cy = (float)(cy < 0 ? 0 : cy > 1000 ? 1000 : cy) / 1000.0f;
      g[n++] = x;
    }
    t = strchr(t, '\n');
    if (t) t++;
  }
  return n;
}
int lmf_escrever(const LmfGuardado *g, int n, char *t, size_t max) {
  size_t k = 0;
  if (max) t[0] = 0;
  for (int i = 0; i < n; i++) {
    int r = snprintf(t + k, max - k, "%s %ld %ld %d %d\n", g[i].chave, g[i].ini, g[i].dur, (int)(g[i].cx * 1000.0f + 0.5f), (int)(g[i].cy * 1000.0f + 0.5f));
    if (r < 0 || (size_t)r >= max - k) return 0;
    k += (size_t)r;
  }
  return 1;
}
void lmf_quadrado(float asp, float cx, float cy, float *c) {
  c[0] = c[1] = 0.0f; c[2] = c[3] = 1.0f;
  if (asp > 1.0f) { c[2] = 1.0f / asp; c[0] = (1.0f - c[2]) * cx; }
  else if (asp > 0.01f && asp < 1.0f) { c[3] = asp; c[1] = (1.0f - c[3]) * cy; }
}
// THE ANIMATED COVER of an album (lmfilme_animada.inc): from the page of the album to one small file.
// The addresses of the films a page names, without repeats.
int lmf_anim_links(const char *t, char (*d)[LMF_ANIM_URL], int max) {
  static const char C[] = "https://mvod.itunes.apple.com/";
  int n = 0;
  for (const char *p = t ? strstr(t, C) : NULL; p && n < max; p = strstr(p + 1, C)) {
    size_t k = strcspn(p, "\"'\\<> \r\n");
    int ja = 0;
    if (k < sizeof C + 5 || k >= LMF_ANIM_URL || strncmp(p + k - 5, ".m3u8", 5)) continue;
    for (int i = 0; i < n; i++) if (strlen(d[i]) == k && !strncmp(d[i], p, k)) ja = 1;
    if (!ja) { memcpy(d[n], p, k); d[n++][k] = 0; }
  }
  return n;
}
static const char *animCampo(const char *l, const char *f, const char *nome) {   // inside one line
  size_t k = strlen(nome);
  for (const char *p = l; (p = strstr(p, nome)) != NULL && p < f; p++) if (p > l && (p[-1] == ',' || p[-1] == ':') && p[k] == '=') return p + k + 1;
  return NULL;
}
// The square H.264 version that fits `teto` pixels and `taxa` bits a second: its side, 0 = none (the tall film).
int lmf_anim_variante(const char *t, int teto, long taxa, char *url, size_t n) {
  int lado = 0;
  long melhor = 0;
  for (const char *l = t; l && (l = strstr(l, "#EXT-X-STREAM-INF:")) != NULL; ) {
    const char *f = strchr(l, '\n'), *q, *u;
    int w = 0, h = 0;
    long b = 0;
    size_t k;
    if (!f) break;
    if ((q = animCampo(l, f, "RESOLUTION"))) sscanf(q, "%dx%d", &w, &h);
    if ((q = animCampo(l, f, "AVERAGE-BANDWIDTH")) || (q = animCampo(l, f, "BANDWIDTH"))) b = atol(q);
    q = animCampo(l, f, "CODECS");
    u = f + 1; k = strcspn(u, "\r\n");
    l = f;
    if (!q || strncmp(q, "\"avc1", 5) || w < 200 || w != h || w > teto || b <= 0 || b > taxa || k < 9 || k >= n || strncmp(u, "https://", 8)) continue;
    if (w > lado || (w == lado && b > melhor)) { lado = w; melhor = b; memcpy(url, u, k); url[k] = 0; }
  }
  return lado;
}
// The one file behind a version. 0 = it is cut in several files, or has a password.
int lmf_anim_arquivo(const char *t, const char *base, char *url, size_t n) {
  const char *m = t ? strstr(t, "#EXT-X-MAP:") : NULL, *f = m ? strchr(m, '\n') : NULL, *b = strrchr(base, '/');
  char nome[LMF_ANIM_URL];
  size_t k;
  if (!m || !f || !b || strstr(t, "#EXT-X-KEY") || !(m = animCampo(m, f, "URI")) || *m != '"') return 0;
  k = strcspn(++m, "\"\r\n");
  if (!k || k >= sizeof nome) return 0;
  memcpy(nome, m, k); nome[k] = 0;
  for (const char *l = t; l && *l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
    size_t c = strcspn(l, "\r\n");
    if (c && *l != '#' && (c != k || strncmp(l, nome, k))) return 0;
  }
  if (!strncmp(nome, "https://", 8)) return snprintf(url, n, "%s", nome) < (int)n;
  if (strchr(nome, ':') || nome[0] == '/') return 0;
  return snprintf(url, n, "%.*s/%s", (int)(b - base), base, nome) < (int)n;
}
// What is known of a song: "song file day", file "-" = there is none. 1 = known.
int lmf_anim_ler(const char *t, const char *ch, long hoje, char *arq, size_t n) {
  char c[20], a[20];
  long d;
  for (const char *p = t; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL)
    if (sscanf(p, "%16[0-9a-f] %16[0-9a-f-] %ld", c, a, &d) == 3 && !strcmp(c, ch)) {
      if (!strcmp(a, "-") && (hoje - d > 14 || hoje < d)) return 0;   // a cover may get its film later
      snprintf(arq, n, "%s", a);
      return 1;
    }
  return 0;
}
