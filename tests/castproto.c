// "Enviar para a TV" (src/castcripto.c, src/castproto.c): SHA-256, HMAC e
// X25519 contra os vetores das RFCs, o pareamento (compromisso, codigo,
// segredo), os pedidos assinados (assinatura, hora, repeticao), o JSON
// minimo, os enderecos aceitos, o limite de tentativas e o arquivo dos pares.
// Os valores do protocolo foram conferidos a parte com o hashlib/hmac do Python.
#include "castcripto.h"
#include "castproto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define CONFERE(c) do { if (!(c)) { printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)

static void hexDe(const unsigned char *p, size_t n, char *dst) { cc_hex(p, n, dst); }
static int igualHex(const unsigned char *p, size_t n, const char *esperado) {
  char h[257];
  hexDe(p, n, h);
  if (strcmp(h, esperado)) { printf("  obtido   %s\n  esperado %s\n", h, esperado); return 0; }
  return 1;
}
static void deHex(const char *s, unsigned char *dst, size_t n) {
  if (!cc_de_hex(s, dst, n)) { printf("hex ruim no teste: %s\n", s); exit(2); }
}

static void testeSha(void) {
  unsigned char d[32];
  char *mi;
  cc_sha256("abc", 3, d);
  CONFERE(igualHex(d, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
  cc_sha256("", 0, d);
  CONFERE(igualHex(d, 32, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
  mi = malloc(1000000);
  memset(mi, 'a', 1000000);
  { CcSha s; size_t i; cc_sha_ini(&s);
    for (i = 0; i < 1000000; i += 333) cc_sha_mais(&s, mi + i, i + 333 <= 1000000 ? 333 : 1000000 - i);
    cc_sha_fim(&s, d); }
  CONFERE(igualHex(d, 32, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
  free(mi);
}

static void testeHmac(void) {
  unsigned char k[131], d[32];
  memset(k, 0x0b, 20);
  cc_hmac(k, 20, "Hi There", 8, d);
  CONFERE(igualHex(d, 32, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7"));
  cc_hmac((const unsigned char *)"Jefe", 4, "what do ya want for nothing?", 28, d);
  CONFERE(igualHex(d, 32, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"));
  memset(k, 0xaa, 131);
  cc_hmac(k, 131, "Test Using Larger Than Block-Size Key - Hash Key First", 54, d);
  CONFERE(igualHex(d, 32, "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54"));
}

static void testeX25519(void) {
  unsigned char n[32], u[32], q[32], a[32], b[32], pa[32], pb[32], s1[32], s2[32];
  deHex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4", n, 32);
  deHex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c", u, 32);
  cc_x25519(q, n, u);
  CONFERE(igualHex(q, 32, "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552"));
  deHex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a", a, 32);
  deHex("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb", b, 32);
  cc_x25519_base(pa, a);
  cc_x25519_base(pb, b);
  CONFERE(igualHex(pa, 32, "8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a"));
  CONFERE(igualHex(pb, 32, "de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f"));
  cc_x25519(s1, a, pb);
  cc_x25519(s2, b, pa);
  CONFERE(igualHex(s1, 32, "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742"));
  CONFERE(cc_igual(s1, s2, 32));
}

static void testePareamento(void) {
  unsigned char pkP[32], pkT[32], nP[16], nT[16], c[32], dh[32], seg[32], seg2[32];
  char txt[8], conf[65], conf2[65];
  int i, codigo, outro;
  for (i = 0; i < 32; i++) { pkP[i] = (unsigned char)i; pkT[i] = (unsigned char)(32 + i); }
  for (i = 0; i < 16; i++) { nP[i] = (unsigned char)(0xA0 + i); nT[i] = (unsigned char)(0x10 + i); }
  codigo = cp_codigo(pkP, pkT, nP, nT);
  CONFERE(codigo == 267724);
  cp_codigo_texto(codigo, txt);
  CONFERE(!strcmp(txt, "267 724"));
  cp_codigo_texto(42, txt);
  CONFERE(!strcmp(txt, "000 042"));
  cp_compromisso(nT, pkT, pkP, c);
  CONFERE(igualHex(c, 32, "e994c959af1b8e45fd5d05a398744160b244ea5ba9ea354d375c4af1961597da"));
  memset(dh, 7, 32);
  cp_segredo(dh, pkP, pkT, nP, nT, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", seg);
  CONFERE(igualHex(seg, 32, "8cd297c13c641c2f3962842c1cb8a4de9ec92cac3a90cc87d5f1115f5faf5b95"));
  // Quem troca a chave da TV no meio muda o codigo (aqui, com estes bytes).
  pkT[5] ^= 1;
  outro = cp_codigo(pkP, pkT, nP, nT);
  CONFERE(outro != codigo);
  pkT[5] ^= 1;
  // Pareamento de verdade: chaves efemeras dos dois lados dao o mesmo segredo.
  { unsigned char skP[32], skT[32], pP[32], pT[32], dP[32], dT[32];
    for (i = 0; i < 32; i++) { skP[i] = (unsigned char)(i * 7 + 1); skT[i] = (unsigned char)(i * 13 + 5); }
    cc_x25519_base(pP, skP); cc_x25519_base(pT, skT);
    cc_x25519(dP, skP, pT); cc_x25519(dT, skT, pP);
    cp_segredo(dP, pP, pT, nP, nT, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", seg);
    cp_segredo(dT, pP, pT, nP, nT, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", seg2);
    CONFERE(cc_igual(seg, seg2, 32));
    cp_confirmacao(seg, "0123abcd", conf);
    cp_confirmacao(seg2, "0123abcd", conf2);
    CONFERE(!strcmp(conf, conf2) && strlen(conf) == 64);
    cp_confirmacao(seg2, "0123abce", conf2);
    CONFERE(strcmp(conf, conf2)); }
}

static void testePedidos(void) {
  static const char ID[] = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
  unsigned char seg[32], outro[32];
  char h[200], id[CP_ID_N], hex[65], r1[65], r2[65];
  const char *corpo = "{\"c\":\"pausa\"}";
  long long ctr, hora, ultimo = 0;
  memset(seg, 0x42, 32);
  memset(outro, 0x43, 32);
  cp_assinar(seg, "POST", "/v1/cmd", ID, 5, 1700000000LL, corpo, strlen(corpo), hex);
  CONFERE(!strcmp(hex, "5637c5fb8145ac16ceda894c8dc467602414d28464295d7d606e47506ca5caeb"));
  CONFERE(cp_auth_montar(h, sizeof h, seg, "POST", "/v1/cmd", ID, 5, 1700000000LL, corpo, strlen(corpo)));
  CONFERE(cp_auth_ler(h, id, &ctr, &hora, hex));
  CONFERE(!strcmp(id, ID) && ctr == 5 && hora == 1700000000LL);
  CONFERE(cp_conferir(seg, "POST", "/v1/cmd", id, ctr, hora, hex, corpo, strlen(corpo), 1700000030LL, &ultimo) == CP_OK);
  CONFERE(ultimo == 5);
  // O mesmo pedido de novo: repeticao.
  CONFERE(cp_conferir(seg, "POST", "/v1/cmd", id, ctr, hora, hex, corpo, strlen(corpo), 1700000030LL, &ultimo) == CP_REPETIDO);
  // Corpo trocado, caminho trocado, outro segredo: assinatura.
  CONFERE(cp_conferir(seg, "POST", "/v1/cmd", id, ctr, hora, hex, "{\"c\":\"parar\"}", 13, 1700000030LL, &ultimo) == CP_ASSINATURA);
  CONFERE(cp_conferir(seg, "POST", "/v1/estado", id, ctr, hora, hex, corpo, strlen(corpo), 1700000030LL, &ultimo) == CP_ASSINATURA);
  CONFERE(cp_conferir(outro, "POST", "/v1/cmd", id, ctr, hora, hex, corpo, strlen(corpo), 1700000030LL, &ultimo) == CP_ASSINATURA);
  // Hora velha ou do futuro.
  ultimo = 0;
  CONFERE(cp_conferir(seg, "POST", "/v1/cmd", id, ctr, hora, hex, corpo, strlen(corpo), 1700000000LL + CP_JANELA_S + 1, &ultimo) == CP_FORA_DA_HORA);
  CONFERE(cp_conferir(seg, "POST", "/v1/cmd", id, ctr, hora, hex, corpo, strlen(corpo), 1700000000LL - CP_JANELA_S - 1, &ultimo) == CP_FORA_DA_HORA);
  CONFERE(ultimo == 0);
  // Contador maior passa; menor, nao.
  ultimo = 4;
  CONFERE(cp_conferir(seg, "POST", "/v1/cmd", id, ctr, hora, hex, corpo, strlen(corpo), 1700000000LL, &ultimo) == CP_OK);
  ultimo = 9;
  CONFERE(cp_conferir(seg, "POST", "/v1/cmd", id, ctr, hora, hex, corpo, strlen(corpo), 1700000000LL, &ultimo) == CP_REPETIDO);
  // Cabecalhos malformados.
  CONFERE(!cp_auth_ler("xyz 1 2 3", id, &ctr, &hora, hex));
  CONFERE(!cp_auth_ler("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 0 1700000000 5637c5fb8145ac16ceda894c8dc467602414d28464295d7d606e47506ca5caeb", id, &ctr, &hora, hex));
  CONFERE(!cp_auth_ler("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 1 1700000000 5637", id, &ctr, &hora, hex));
  CONFERE(!cp_auth_ler(NULL, id, &ctr, &hora, hex));
  // Resposta assinada: depende do contador e do corpo.
  cp_assinar_resposta(seg, 5, "{}", 2, r1);
  cp_assinar_resposta(seg, 6, "{}", 2, r2);
  CONFERE(strcmp(r1, r2));
  cp_assinar_resposta(seg, 5, "{}", 2, r2);
  CONFERE(!strcmp(r1, r2));
}

static void testeJson(void) {
  const char *j = "{ \"k\" : \"vod\", \"n\":{\"x\":[1,\"]\",{}]}, \"titulo\":\"A \\\"B\\\" \\u00e9 \\ud83d\\ude00\\n\","
                  " \"pos\": 1934.5, \"t\":-2, \"s\":\"12\", \"aud\":[\"Ingl\\u00eas 5.1\", \"Portugu\\u00eas\", 3, \"x\"], \"v\":true }";
  char t[64];
  double d = 0;
  CONFERE(cp_json_txt(j, "k", t, sizeof t) && !strcmp(t, "vod"));
  CONFERE(cp_json_txt(j, "titulo", t, sizeof t) && !strcmp(t, "A \"B\" \xc3\xa9 \xf0\x9f\x98\x80\n"));
  CONFERE(cp_json_num(j, "pos", &d) && d == 1934.5);
  CONFERE(cp_json_num(j, "t", &d) && d == -2);
  CONFERE(cp_json_num(j, "s", &d) && d == 12);
  CONFERE(!cp_json_num(j, "k", &d));
  CONFERE(!cp_json_txt(j, "x", t, sizeof t));       // so o nivel de cima
  CONFERE(!cp_json_txt(j, "nada", t, sizeof t) && !t[0]);
  CONFERE(cp_json_lista(j, "aud", 0, t, sizeof t) && !strcmp(t, "Ingl\xc3\xaas 5.1"));
  CONFERE(cp_json_lista(j, "aud", 1, t, sizeof t) && !strcmp(t, "Portugu\xc3\xaas"));
  CONFERE(!cp_json_lista(j, "aud", 2, t, sizeof t));  // numero: nao e texto
  CONFERE(cp_json_lista(j, "aud", 3, t, sizeof t) && !strcmp(t, "x"));
  CONFERE(!cp_json_lista(j, "aud", 4, t, sizeof t));
  // Corte sem partir o caractere.
  { char p[5]; CONFERE(cp_json_txt("{\"a\":\"\\u00e9\\u00e9\\u00e9\"}", "a", p, sizeof p) && !strcmp(p, "\xc3\xa9\xc3\xa9")); }
  CONFERE(!cp_json_txt("nao json", "a", t, sizeof t));
  CONFERE(!cp_json_txt("{\"a\":\"sem fim", "a", t, sizeof t) || t[0] == 's');
  // Escapar e ler de volta.
  { char b[128]; size_t k = 0;
    cp_json_esc(b, sizeof b, &k, "{\"a\":\"");
    k = 0; b[0] = 0;
    { char obj[160]; size_t m = 0;
      memcpy(obj, "{\"a\":\"", 6); m = 6;
      cp_json_esc(obj, sizeof obj, &m, "di\"z \\ \t\x01 \xc3\xa9");
      memcpy(obj + m, "\"}", 3);
      CONFERE(cp_json_txt(obj, "a", b, sizeof b) && !strcmp(b, "di\"z \\ \t\x01 \xc3\xa9")); } }
  // Escapar com pouco espaco: nunca parte o UTF-8 nem passa do fim.
  { char b[4]; size_t k = 0;
    cp_json_esc(b, sizeof b, &k, "a\xc3\xa9\xc3\xa9");
    CONFERE(k == 3 && !strcmp(b, "a\xc3\xa9")); }
}

static void testeEnderecos(void) {
  CONFERE(cp_ip_local(0x0A000001u));       // 10.0.0.1
  CONFERE(cp_ip_local(0xAC100001u));       // 172.16.0.1
  CONFERE(cp_ip_local(0xAC1FFFFEu));       // 172.31.255.254
  CONFERE(!cp_ip_local(0xAC200001u));      // 172.32.0.1
  CONFERE(cp_ip_local(0xC0A80501u));       // 192.168.5.1
  CONFERE(cp_ip_local(0xA9FE0102u));       // 169.254.1.2
  CONFERE(cp_ip_local(0x7F000001u));       // 127.0.0.1
  CONFERE(!cp_ip_local(0x08080808u));      // 8.8.8.8
  CONFERE(!cp_ip_local(0x64400001u));      // 100.64.0.1 (CGNAT: fora)
}

static void testeLimite(void) {
  CpLimite l;
  memset(&l, 0, sizeof l);
  CONFERE(cp_limite(&l, 1000, 3, 60));
  CONFERE(cp_limite(&l, 1001, 3, 60));
  CONFERE(cp_limite(&l, 1002, 3, 60));
  CONFERE(!cp_limite(&l, 1003, 3, 60));
  CONFERE(!cp_limite(&l, 1059, 3, 60));
  CONFERE(cp_limite(&l, 1061, 3, 60));      // a primeira saiu da janela
}

static void testePares(void) {
  CpPar p[3], q[CP_PARES_MAX];
  char txt[2048];
  int n;
  memset(p, 0, sizeof p);
  p[0].papel = 't'; snprintf(p[0].id, sizeof p[0].id, "%s", "0123456789abcdef0123456789abcdef");
  snprintf(p[0].nome, sizeof p[0].nome, "%s", "Sala\tde \nestar");
  snprintf(p[0].modelo, sizeof p[0].modelo, "%s", "TCL Google TV");
  memset(p[0].segredo, 0x5a, 32);
  snprintf(p[0].host, sizeof p[0].host, "%s", "192.168.5.248"); p[0].porta = 47480; p[0].quando = 1765600000LL;
  p[1].papel = 'c'; snprintf(p[1].id, sizeof p[1].id, "%s", "fedcba9876543210fedcba9876543210");
  snprintf(p[1].nome, sizeof p[1].nome, "%s", "Poco de Kurt \xc3\xa9");
  memset(p[1].segredo, 0xa5, 32);
  CONFERE(cp_pares_texto(p, 2, txt, sizeof txt));
  n = cp_pares_ler(txt, q, CP_PARES_MAX);
  CONFERE(n == 2);
  CONFERE(q[0].papel == 't' && !strcmp(q[0].id, p[0].id) && !strcmp(q[0].nome, "Sala de estar"));
  CONFERE(!strcmp(q[0].modelo, "TCL Google TV") && !strcmp(q[0].host, "192.168.5.248") && q[0].porta == 47480);
  CONFERE(q[0].quando == 1765600000LL && cc_igual(q[0].segredo, p[0].segredo, 32));
  CONFERE(q[1].papel == 'c' && !strcmp(q[1].nome, "Poco de Kurt \xc3\xa9") && cc_igual(q[1].segredo, p[1].segredo, 32));
  // Linhas estragadas ficam de fora; as boas continuam.
  { const char *ruim = "x\tid\tn\tm\t00\th\t1\t2\n"
                       "t\t0123456789abcdef0123456789abcdef\tA\tB\tzz\th\t1\t2\n"
                       "c\t0123456789abcdef0123456789abcdef\tA\tB\t5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a\th\t99999\t2\r\n";
    n = cp_pares_ler(ruim, q, CP_PARES_MAX);
    CONFERE(n == 1 && q[0].papel == 'c' && q[0].porta == 0); }
  // Teto do texto.
  CONFERE(!cp_pares_texto(p, 2, txt, 40));
  // Nome limpo.
  { char b[CP_NOME_N];
    cp_nome_limpo("  Living\r\nroom  TV  ", b, sizeof b); CONFERE(!strcmp(b, "Living room  TV"));
    cp_nome_limpo("a\xff" "b", b, sizeof b); CONFERE(!strcmp(b, "ab"));
    cp_nome_limpo("\xc3\xa9\xc3\xa9", b, 4); CONFERE(!strcmp(b, "\xc3\xa9"));
    cp_nome_limpo(NULL, b, sizeof b); CONFERE(!b[0]); }
}

int main(void) {
  testeSha();
  testeHmac();
  testeX25519();
  testePareamento();
  testePedidos();
  testeJson();
  testeEnderecos();
  testeLimite();
  testePares();
  if (falhas) { printf("castproto: %d falha(s)\n", falhas); return 1; }
  printf("castproto: ok\n");
  return 0;
}
