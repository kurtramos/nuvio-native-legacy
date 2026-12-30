// THE ANIMATED COVER OF AN ALBUM (included by lmfilme.c). Some albums have one: a silent film of a few
// seconds, made by the record company, that repeats without a cut. The song is looked for in Apple's
// public catalog, the page of its album names the film, and the film is one small file. It is kept in
// the cache of the app: the songs of an album share it and it is not downloaded again while it repeats.
//
// No account and no key; only the title and the artist are sent. NOT SURE = no film: the song has to
// be the same one (lma_casar, with its length), and a collection of several artists does not count,
// its cover is another one. Those pages may change one day: then the cover moves by itself as before.
#define ANIM_MAX   (20L * 1024 * 1024)
#define ANIM_FICAM 8
#define ANIM_TOTAL (48LL * 1024 * 1024)   // all the kept ones together: TVs are short of space

// The TV player draws the cover about 850 units wide: 768 was stretched there. The 1080 film is for a
// screen that can show it and a chip that is not weak; the others keep the smaller ones.
static int animFraca(void) { return ptv_gpu_fraca_atual() || gfx_efeitos_minimos(); }
static int animGrande(void) { return !animFraca() && gfx_px_por_unidade() > 0.9f; }

static const char *animPasta(void) {
  static char d[1024];
  if (!d[0]) {
    const char *c = nv_android_cache_dir();
    if (!c || !c[0]) c = dados_dir();
    if (c && c[0]) { snprintf(d, sizeof d, "%s/capas-animadas", c); mkdir(d, 0700); }
  }
  return d;
}
static int animVale(int ger) { int r; pthread_mutex_lock(&trava); r = ger == gerF; pthread_mutex_unlock(&trava); return r; }
typedef struct { FILE *f; int ger; long n; } AnimBaixa;
static int animPedaco(const char *b, size_t n, void *u) {
  AnimBaixa *a = u;
  if (!animVale(a->ger)) return 0;   // another song already
  a->n += (long)n;
  return fwrite(b, 1, n, a->f) == n;
}
static int animBaixar(const char *url, const char *dst, int ger) {
  AnimBaixa a = { NULL, ger, 0 };
  char tmp[1200], cab[5];
  int st = 0, ok;
  long long total = 0;
  snprintf(tmp, sizeof tmp, "%s.%d.tmp", dst, ger);
  if (!(a.f = fopen(tmp, "wb+"))) return 0;
  ok = rede_baixar_fluxo(url, 40, NULL, animPedaco, &a, ANIM_MAX, &st, &total) && animVale(ger);
  // A film, and all of it: a cut answer is not kept.
  if (ok && (a.n < 20000 || fseek(a.f, 4, SEEK_SET) || fread(cab, 1, 4, a.f) != 4 || memcmp(cab, "ftyp", 4))) ok = 0;
  if (ok) lmf_anim_zero(a.f);
  if (fclose(a.f)) ok = 0;
  if (!ok || rename(tmp, dst)) { remove(tmp); return 0; }
  return 1;
}
static void animLimpar(void) {   // the ones used last stay
  struct { char nome[64]; time_t em; long long n; } v[64], t;
  long long soma = 0;
  DIR *d = opendir(animPasta());
  struct dirent *e;
  int n = 0;
  if (!d) return;
  while ((e = readdir(d)) != NULL && n < 64) {
    char a[1200];
    struct stat s;
    if (e->d_name[0] == '.' || strlen(e->d_name) >= sizeof v[0].nome) continue;
    snprintf(a, sizeof a, "%s/%s", animPasta(), e->d_name);
    if (stat(a, &s) || !S_ISREG(s.st_mode)) continue;
    if (strstr(e->d_name, ".tmp")) { if (time(NULL) - s.st_mtime > 600) remove(a); continue; }
    snprintf(v[n].nome, sizeof v[n].nome, "%s", e->d_name); v[n].n = (long long)s.st_size; v[n++].em = s.st_mtime;
  }
  closedir(d);
  for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (v[j].em > v[i].em) { t = v[i]; v[i] = v[j]; v[j] = t; }
  for (int i = 0; i < n; i++) {
    char a[1200];
    soma += v[i].n;
    if (!i || (i < ANIM_FICAM && soma <= ANIM_TOTAL)) continue;   // the newest one is playing
    snprintf(a, sizeof a, "%s/%s", animPasta(), v[i].nome); remove(a);
  }
}
static void animAnotar(const char *ch, const char *arq) {
  char *t = dados_ler("legacymusic-animadas.txt"), *n = malloc(20000);
  size_t k;
  int linhas = 0;
  if (n) {
    k = (size_t)snprintf(n, 20000, "%s %s %ld\n", ch, arq, (long)(time(NULL) / 86400));
    for (const char *p = t; p && *p && linhas < 399;) {
      const char *f = strchr(p, '\n');
      size_t l = f ? (size_t)(f - p + 1) : strlen(p);
      if (strncmp(p, ch, strlen(ch)) && k + l < 19999) { memcpy(n + k, p, l); k += l; linhas++; }
      p = f ? f + 1 : NULL;
    }
    n[k] = 0;
    dados_gravar("legacymusic-animadas.txt", n);
  }
  free(t); free(n);
}
static int animPronta(const char *arq, int grande, char *a, size_t n) {
  struct stat s;
  // .z: its clock starts at 0 (up to build 218 it was kept as it came). .g: looked for with the 1080 limit,
  // so a song that remembers the 768 film of build 219 is looked for again.
  snprintf(a, n, "%s/%s.%s.mp4", animPasta(), arq, grande ? "g" : "z");
  if (stat(a, &s) || s.st_size < 20000) return 0;
  utime(a, NULL);   // used now: it stays longer
  return 1;
}
// One album: 1 = `arq` is its film, on this device; 0 = it has none; -1 = no answer.
static int animAlbum(const char *pagina, int grande, int ger, char *arq, size_t n) {
  static const char *const CAB[] = { "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0 Safari/537.36", NULL };
  int fraca = !grande && animFraca(), nl, r = 0;
  char l[4][LMF_ANIM_URL], v[LMF_ANIM_URL], u[LMF_ANIM_URL * 2], a[1200], *t = rede_baixar_com(pagina, 20, CAB);
  if (!t) return -1;
  nl = lmf_anim_links(t, l, 4); free(t);
  for (int i = 0; i < nl && !r; i++) {
    int lado;
    if (!animVale(ger) || !(t = rede_baixar(l[i], 15))) return -1;
    lado = lmf_anim_variante(t, fraca ? 500 : grande ? 1080 : 800, fraca ? 1300000 : grande ? 5000000 : 2600000, v, sizeof v); free(t);
    if (!lado) continue;   // the tall one, for a phone held upright
    lmf_chave(v, "", arq, n);
    if (animPronta(arq, grande, a, sizeof a)) return 1;   // another song of the album brought it
    if (!(t = rede_baixar(v, 15))) return -1;
    lado = lmf_anim_arquivo(t, v, u, sizeof u); free(t);
    if (!lado) continue;
    if (!animBaixar(u, a, ger)) return -1;
    r = 1;
  }
  return r;
}
static void animUsar(const char *a, LmfFonte *f) { f->tipo = LMF_ANIMADA; snprintf(f->uri, sizeof f->uri, "%s", a); f->ini = f->dur = 0; f->cx = f->cy = 0.5f; }
static void animCodificar(const char *s, char *d, size_t n) {
  size_t k = 0;
  for (; *s && k + 4 < n; s++) {
    if ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9')) d[k++] = *s;
    else if (*s == ' ') d[k++] = '+';
    else k += (size_t)snprintf(d + k, n - k, "%%%02X", (unsigned char)*s);
  }
  d[k] = 0;
}
static void acharAnimada(const LtItem *it, int ger, LmfFonte *f) {   // a thread that may wait
  char q[320], e[960], url[1100], ch[20], arq[20] = "", a[1200], junto[340], *j, *t;
  char vistas[4][200];
  int nv = 0, falhou = 0, sabe, grande = animGrande();   // decided once for the whole search
  if (!it->titulo[0] || !it->canal[0] || it->duracao <= 0 || !animPasta()[0]) return;
  snprintf(junto, sizeof junto, "%s|%s", it->canal, it->titulo); lmf_chave("", junto, ch, sizeof ch);
  t = dados_ler("legacymusic-animadas.txt");
  sabe = lmf_anim_ler(t, ch, (long)(time(NULL) / 86400), arq, sizeof arq); free(t);
  if (sabe && !strcmp(arq, "-")) return;
  if (sabe && animPronta(arq, grande, a, sizeof a)) { animUsar(a, f); return; }
  j = legacytube_chamar("redeCelular", "");
  if (j && strstr(j, "\"v\":1")) { free(j); return; }   // mobile data: only what the song needs
  free(j);
  lma_consulta(it->titulo, it->canal, q, sizeof q); animCodificar(q, e, sizeof e);
  snprintf(url, sizeof url, "https://itunes.apple.com/search?entity=song&limit=25&term=%s", e);
  if (!(j = rede_baixar(url, 15))) return;
  for (const char *p = js_array(j, j + strlen(j), "results"), *fp; p && nv < 4 && animVale(ger); p = js_prox(fp)) {
    char tit[220], art[160], dono[160] = "", pag[400];
    int ja = 0, r;
    fp = js_fim(p);
    if (!js_texto(p, fp, "trackName", tit, sizeof tit) || !js_texto(p, fp, "artistName", art, sizeof art) || !js_texto(p, fp, "collectionViewUrl", pag, sizeof pag)) continue;
    js_texto(p, fp, "collectionArtistName", dono, sizeof dono);
    if (!strcmp(dono, "Various Artists") || strncmp(pag, "https://music.apple.com/", 24)) continue;
    if (lma_casar(it->titulo, it->canal, it->duracao, tit, art, (long)(js_num(p, fp, "trackTimeMillis", 0) / 1000.0 + 0.5)) < 60) continue;
    pag[strcspn(pag, "?")] = 0;
    for (int i = 0; i < nv; i++) if (!strncmp(vistas[i], pag, sizeof vistas[i] - 1)) ja = 1;
    if (ja) continue;
    snprintf(vistas[nv++], sizeof vistas[0], "%.199s", pag);
    r = animAlbum(pag, grande, ger, arq, sizeof arq);
    if (r < 0) falhou = 1;
    if (r > 0) { animAnotar(ch, arq); animPronta(arq, grande, a, sizeof a); animUsar(a, f); animLimpar(); break; }
  }
  free(j);
  if (f->tipo) printf("[movingcover] animated cover of the album: found\n");
  else if (!animVale(ger)) return;
  else { printf("[movingcover] animated cover of the album: %s (%d looked at)\n", falhou ? "no answer" : "none", nv); if (!falhou) animAnotar(ch, "-"); }
  fflush(stdout);
}
