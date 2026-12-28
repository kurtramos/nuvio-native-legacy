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
