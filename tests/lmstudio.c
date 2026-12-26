#include "lmstudio_core.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void testar_cue(void) {
  const char *cue =
    "PERFORMER \"Mara Lin\"\n"
    "TITLE \"Live at the Pier\"\n"
    "FILE \"live.flac\" WAVE\n"
    "  TRACK 01 AUDIO\n"
    "    TITLE \"Blue Hour Drive\"\n"
    "    INDEX 01 00:00:00\n"
    "  TRACK 02 AUDIO\n"
    "    TITLE \"Harbor Lights\"\n"
    "    PERFORMER \"Mara Lin feat. Ray\"\n"
    "    INDEX 01 03:18:37\n"
    "  TRACK 03 AUDIO\n"
    "    TITLE \"Pier Echoes\"\n"
    "    INDEX 01 07:00:00\n";
  char alb[140], art[120];
  LmsCueFaixa f[8];
  int n = lms_cue_parse(cue, alb, sizeof alb, art, sizeof art, f, 8);
  assert(n == 3);
  assert(!strcmp(alb, "Live at the Pier"));
  assert(!strcmp(art, "Mara Lin"));
  assert(!strcmp(f[0].titulo, "Blue Hour Drive"));
  assert(!strcmp(f[0].artista, "Mara Lin"));
  assert(!strcmp(f[0].arquivo, "live.flac"));
  assert(fabs(f[0].inicioSeg - 0.0) < 0.01);
  assert(fabs(f[1].inicioSeg - (198.0 + 37.0 / 75.0)) < 0.02);
  assert(fabs(f[0].duracaoSeg - f[1].inicioSeg) < 0.02);
  assert(!strcmp(f[1].artista, "Mara Lin feat. Ray"));
  assert(fabs(f[2].inicioSeg - 420.0) < 0.01);

  // CRLF, UTF-8 BOM, backslash FILE normalization, invalid ff>74, and TITLE after max tracks
  const char *cue2 =
    "\xef\xbb\xbfPERFORMER \"Disc Art\"\r\n"
    "TITLE \"Disc Album\"\r\n"
    "FILE \"sub\\track one.flac\" WAVE\r\n"
    "  TRACK 01 AUDIO\r\n"
    "    TITLE \"First\"\r\n"
    "    INDEX 01 00:10:90\r\n"   // invalid ff=90 ignored
    "  TRACK 02 AUDIO\r\n"
    "    TITLE \"Overflow Should Not Overwrite Album\"\r\n"
    "    INDEX 01 01:00:00\r\n";
  LmsCueFaixa f1[1];
  n = lms_cue_parse(cue2, alb, sizeof alb, art, sizeof art, f1, 1);
  assert(n == 1);
  assert(!strcmp(alb, "Disc Album"));
  assert(!strcmp(f1[0].arquivo, "sub/track one.flac"));
  assert(fabs(f1[0].inicioSeg - 0.0) < 0.01); // invalid ff=90 rejected
}

static void testar_playlists(void) {
  const char *m3u = "\xef\xbb\xbf#EXTM3U\r\n#EXTINF:270,Aurora Avenue\r\n/music/aurora.flac\r\n/music/second.wav\r\n";
  LmsPlItem it[8];
  int n = lms_playlist_parse(m3u, it, 8);
  assert(n == 2);
  assert(!strcmp(it[0].caminho, "/music/aurora.flac"));
  assert(!strcmp(it[0].titulo, "Aurora Avenue"));
  assert(it[0].duracao == 270);
  assert(!strcmp(it[1].caminho, "/music/second.wav"));

  const char *pls = "[playlist]\nFile1=/usb/a.flac\nTitle1=Track One\nLength1=195\nNumberOfEntries=1\n";
  n = lms_playlist_parse(pls, it, 8);
  assert(n == 1);
  assert(!strcmp(it[0].caminho, "/usb/a.flac"));
  assert(!strcmp(it[0].titulo, "Track One"));
  assert(it[0].duracao == 195);
}

static void testar_subsonic(void) {
  char md5[33], url[512];
  // RFC 1321 test vector: MD5("sesamec19b2d") = 26719a1196d2a940705a59634eb18eab
  lms_md5_hex("sesamec19b2d", md5);
  assert(!strcmp(md5, "26719a1196d2a940705a59634eb18eab"));

  assert(lms_subsonic_url("http://192.168.1.20:4533/", "kurt", "sesame", "c19b2d", "ping", NULL, url, sizeof url));
  assert(strstr(url, "http://192.168.1.20:4533/rest/ping.view?u=kurt&t=26719a1196d2a940705a59634eb18eab&s=c19b2d") != NULL);
  assert(!lms_subsonic_url("ftp://bad", "u", "p", "s", "ping", NULL, url, sizeof url));

  // Random salt per call when salt == NULL
  char u1[512], u2[512];
  assert(lms_subsonic_url("http://192.168.1.20:4533", "kurt", "sesame", NULL, "ping", NULL, u1, sizeof u1));
  assert(lms_subsonic_url("http://192.168.1.20:4533", "kurt", "sesame", NULL, "ping", NULL, u2, sizeof u2));
  assert(strstr(u1, "&s=nuvio") == NULL && strstr(u1, "&s=nvstudio") == NULL);
  assert(strcmp(u1, u2) != 0);

  // Short deterministic id (< 24 chars) + percent-encoded file URI
  char sid[24], furi[256];
  lms_id_curto("sub:", "a1b2c3d4e5f6g7h8i9j0k1l2m3n4o5p6", sid, sizeof sid);
  assert(!strncmp(sid, "sub:", 4) && strlen(sid) == 16);
  lms_file_uri("/storage/Music", "sub\\My Song #1.flac", furi, sizeof furi);
  assert(!strcmp(furi, "file:///storage/Music/sub/My%20Song%20%231.flac"));

  const char *pingOk = "{\"subsonic-response\":{\"status\":\"ok\",\"version\":\"1.16.1\"}}";
  assert(lms_subsonic_ping_ok(pingOk) == 1);
  assert(lms_subsonic_ping_ok("{\"subsonic-response\":{\"status\":\"failed\"}}") == 0);

  const char *albJson = "{\"subsonic-response\":{\"status\":\"ok\",\"albumList2\":{\"album\":[{\"id\":\"al1\",\"name\":\"Northern Lights\",\"artist\":\"The Velvet Hours\",\"coverArt\":\"al-1\",\"songCount\":9,\"year\":2025}]}}}";
  LmsSubAlbum a[4];
  int na = lms_subsonic_parse_albuns(albJson, a, 4);
  assert(na == 1);
  assert(!strcmp(a[0].id, "al1"));
  assert(!strcmp(a[0].nome, "Northern Lights"));
  assert(!strcmp(a[0].artista, "The Velvet Hours"));
  assert(a[0].faixas == 9 && a[0].ano == 2025);

  const char *songJson = "{\"subsonic-response\":{\"status\":\"ok\",\"album\":{\"song\":[{\"id\":\"s1\",\"title\":\"Aurora Avenue\",\"artist\":\"The Velvet Hours\",\"album\":\"Northern Lights\",\"suffix\":\"flac\",\"duration\":270,\"bitDepth\":24,\"samplingRate\":96000,\"channelCount\":2}]}}}";
  LmsSubFaixa s[4];
  int ns = lms_subsonic_parse_faixas(songJson, s, 4);
  assert(ns == 1);
  assert(!strcmp(s[0].titulo, "Aurora Avenue"));
  assert(!strcmp(s[0].sufixo, "flac"));
  assert(s[0].bits == 24 && s[0].hz == 96000);
}

static void testar_cores_e_badges(void) {
  LmsPaleta p;
  lms_cores_capa(NULL, &p);
  assert(p.acento[1] > 0.8f); // verde-menta padrao

  unsigned char px[16 * 16 * 4];
  for (int i = 0; i < 256; i++) {
    px[i * 4 + 0] = 220; px[i * 4 + 1] = 60; px[i * 4 + 2] = 40; px[i * 4 + 3] = 255;
  }
  lms_cores_capa(px, &p);
  assert(p.acento[0] > p.acento[2]);

  char b[64];
  lms_badge_qualidade("flac", 24, 96000, 0, 2, 0, b, sizeof b);
  assert(!strcmp(b, "FLAC 24/96"));
  lms_badge_qualidade("flac", 24, 96000, 0, 2, 1, b, sizeof b);
  assert(strstr(b, "FLAC") && strstr(b, "24-bit") && strstr(b, "96 kHz") && strstr(b, "Stereo"));
  lms_badge_qualidade("opus", 0, 0, 256, 2, 0, b, sizeof b);
  assert(!strcmp(b, "OPUS 256"));

  // Caminho do audio: a nota de fidelidade.
  int v = -1;
  LmsCaminho c = { "flac", 24, 96000, 0, 0, 0, 96000, 24 };
  assert(lms_fidelidade(&c, &v) == 100 && v == LMS_FID_BITPERFEITO);
  c.saidaHz = 48000; c.saidaBits = 16;   // reamostra e corta para 16 bits
  assert(lms_fidelidade(&c, &v) == 80 && v == LMS_FID_HIRES);
  c.eq = 1;
  assert(lms_fidelidade(&c, &v) == 70 && v == LMS_FID_SEMPERDAS);
  LmsCaminho o = { "opus", 0, 48000, 160, 0, 0, 48000, 16 };
  assert(lms_fidelidade(&o, &v) == 70 && v == LMS_FID_ALTA);
  o.kbps = 96; o.reforco = 1;
  assert(lms_fidelidade(&o, &v) == 50 && v == LMS_FID_COMPRIMIDO);
  assert(lms_codec_sem_perdas("FLAC") && !lms_codec_sem_perdas("aac"));
}

static void testar_romanizar_e_offsets(void) {
  char out[128];
  // Hangul: "안녕" -> "annyeong"
  lms_romanizar("\xec\x95\x88\xeb\x85\x95", out, sizeof out);
  assert(!strcmp(out, "annyeong"));
  // Hiragana: "さよなら" -> "sayonara"
  lms_romanizar("\xe3\x81\x95\xe3\x82\x88\xe3\x81\xaa\xe3\x82\x89", out, sizeof out);
  assert(!strcmp(out, "sayonara"));
  // ASCII stays untouched
  lms_romanizar("Hey now, we'll be ok", out, sizeof out);
  assert(!strcmp(out, "Hey now, we'll be ok"));

  LmsOffsets o;
  char buf[512];
  lms_offsets_ler("", &o);
  lms_offsets_definir(&o, "s1", 400);
  lms_offsets_definir(&o, "s2", -600);
  assert(lms_offsets_obter(&o, "s1") == 400);
  assert(lms_offsets_obter(&o, "s2") == -600);
  lms_offsets_gravar(&o, buf, sizeof buf);
  LmsOffsets o2;
  lms_offsets_ler(buf, &o2);
  assert(lms_offsets_obter(&o2, "s1") == 400);
  assert(lms_offsets_obter(&o2, "s2") == -600);
  // Malformed line without tab must not swallow next line's number
  lms_offsets_ler("badline\ns3\t250\n", &o2);
  assert(o2.n == 1 && lms_offsets_obter(&o2, "s3") == 250);
}

static void testar_hardware(void) {
  int nv;
  // Duas linhas empilhadas (toca-discos, radio, telefone): Baixo/Cima trocam de
  // linha na mesma coluna; Cima da linha de cima sobe ao seletor; Baixo da de
  // baixo so desce a barra se ela estiver na tela (sem barra: fica na tecla).
  assert(lms_hw_nav(1, LMS_HW_BAIXO, 1, 1, &nv) == LMS_HW_FICA && nv == 5);
  assert(lms_hw_nav(7, LMS_HW_CIMA, 1, 1, &nv) == LMS_HW_FICA && nv == 3);
  assert(lms_hw_nav(2, LMS_HW_CIMA, 1, 1, &nv) == LMS_HW_TOPO);
  assert(lms_hw_nav(6, LMS_HW_BAIXO, 1, 1, &nv) == LMS_HW_BARRA);
  assert(lms_hw_nav(6, LMS_HW_BAIXO, 1, 0, &nv) == LMS_HW_FICA && nv == 6);
  assert(lms_hw_nav(3, LMS_HW_DIR, 1, 1, &nv) == LMS_HW_FICA && nv == 3);
  assert(lms_hw_nav(4, LMS_HW_ESQ, 1, 1, &nv) == LMS_HW_FICA && nv == 4);
  assert(lms_hw_nav(4, LMS_HW_DIR, 1, 1, &nv) == LMS_HW_FICA && nv == 5);
  // Todas as 8 alcancaveis a partir do play (Baixo + Direita), nas duas formas.
  for (int lado = 0; lado < 2; lado++) {
    int visto = 0, f = 1;
    visto |= 1 << f;
    if (lado) { lms_hw_nav(f, LMS_HW_BAIXO, 1, 0, &f); visto |= 1 << f; }
    for (int i = 0; i < 8; i++) { lms_hw_nav(f, LMS_HW_DIR, lado, 0, &f); visto |= 1 << f; }
    for (int i = 0; i < 8; i++) { lms_hw_nav(f, LMS_HW_ESQ, lado, 0, &f); visto |= 1 << f; }
    if (lado) { lms_hw_nav(f, LMS_HW_CIMA, 1, 0, &f); visto |= 1 << f;
                for (int i = 0; i < 8; i++) { lms_hw_nav(f, LMS_HW_DIR, 1, 0, &f); visto |= 1 << f; } }
    assert(visto == 0xFF);
  }
  // Lado a lado (toca-fitas e rolo na TV): Esquerda/Direita andam pelas 8.
  assert(lms_hw_nav(3, LMS_HW_DIR, 0, 1, &nv) == LMS_HW_FICA && nv == 4);
  assert(lms_hw_nav(7, LMS_HW_DIR, 0, 1, &nv) == LMS_HW_FICA && nv == 7);
  assert(lms_hw_nav(5, LMS_HW_CIMA, 0, 1, &nv) == LMS_HW_TOPO);
  assert(lms_hw_nav(-3, LMS_HW_ESQ, 1, 1, &nv) == LMS_HW_FICA && nv == 0);

  // Sons mecanicos: cada um cabe em LMS_SOM_MAX, tem som e termina em silencio.
  short buf[LMS_SOM_MAX];
  for (int id = 0; id < LMS_SOM_N; id++) {
    int n = lms_som_mec(id, buf, LMS_SOM_MAX), pico = 0;
    assert(n > 300 && n <= LMS_SOM_MAX);
    for (int i = 0; i < n; i++) { int a = buf[i] < 0 ? -buf[i] : buf[i]; if (a > pico) pico = a; }
    assert(pico > 3000 && pico <= 26000);
    assert(buf[n - 1] > -300 && buf[n - 1] < 300);
  }
  assert(lms_som_mec(9, buf, LMS_SOM_MAX) == 0);
  unsigned char h[44];
  lms_wav_cabecalho(h, 100);
  assert(!memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVEfmt ", 8) && !memcmp(h + 36, "data", 4));
  assert(h[40] == 200 && h[4] == 236 && h[24] == (LMS_SOM_HZ & 255));
}

int main(void) {
  testar_cue();
  testar_playlists();
  testar_subsonic();
  testar_cores_e_badges();
  testar_romanizar_e_offsets();
  testar_hardware();
  printf("lmstudio tests ok\n");
  return 0;
}
