// "DIGITAR PELO CELULAR" (celular.h): o servidor de verdade, falado por um
// cliente HTTP de verdade (curl), em 127.0.0.1 e no IP da LAN que o QR mostra.
// Prova as regras de seguranca uma a uma: token errado, Host/Origin de fora,
// metodo, corpo grande, uso unico, expiracao, bloqueio por tentativas.
// O texto de teste NAO e chave de ninguem.
#include "celular.h"
#include "posterprov.h"
#include "nvtmp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Dublês: so o que celular.c usa de fora.
const char *i18n(const char *s) { return s; }
int ajustes_idioma(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.96f; *g = 0.55f; *b = 0.2f; }
int ajustes_tinta_foco(void) { return 18; }
static int modoTeste = 1;   // 1 = link de uso unico (os testes de sempre); 0 = codigo rapido
int ajustes_cel_modo(void) { return modoTeste; }
int ajustes_cel_porta(void) { return 18090; }

static char saida[16384];
static int curl(const char *args) {
  char cmd[2048];
  FILE *f;
  size_t n;
  int cod = 0;
  snprintf(cmd, sizeof cmd, "curl -s -m 5 -o '%s/nv-celular-corpo.txt' -w '%%{http_code}' %s", nvt_dir(), args);
  f = popen(cmd, "r");
  if (!f) return -1;
  if (fscanf(f, "%d", &cod) != 1) cod = 0;
  pclose(f);
  f = fopen(nvt("/nv-celular-corpo.txt"), "r");
  saida[0] = 0;
  if (f) { n = fread(saida, 1, sizeof saida - 1, f); saida[n] = 0; fclose(f); }
  return cod;
}

int main(void) {
  char a[512], txt[8192], local[160], tok[16];
  const char *u, *barra;
  int p, i;

  assert(celular_disponivel());
  assert(!celular_abrir_link("bad","javascript:alert(1)"));
  assert(celular_abrir_link("External","https://example.invalid/?a=1&b=2"));
  snprintf(a,sizeof a,"'%s'",celular_url());
  assert(curl(a)==200 && strstr(saida,"href=\"https://example.invalid/?a=1&amp;b=2\"") && !strstr(saida,"<textarea"));
  assert(strstr(saida, "radial-gradient(80%") && strstr(saida, "--a:#f58c33"));
  assert(strstr(saida, "class=\"ok link\"") && strstr(saida, "rel=\"noreferrer noopener\""));
  celular_fechar();
  assert(celular_abrir("Chave do Seekr"));
  u = celular_url();
  p = celular_porta();
  assert(!strncmp(u, "http://", 7) && p > 0);
  barra = strrchr(u, '/');
  snprintf(tok, sizeof tok, "%s", barra + 1);
  assert(strlen(tok) == 8);
  snprintf(local, sizeof local, "http://127.0.0.1:%d/%s", p, tok);
  printf("url no QR: http://<ip-lan>:%d/<token> (%zu caracteres)\n", p, strlen(u));

  // Pagina pelo IP DA LAN (o caminho do celular) e por 127.0.0.1.
  snprintf(a, sizeof a, "'%s'", u);
  assert(curl(a) == 200 && strstr(saida, "<textarea") && strstr(saida, "Chave do Seekr"));
  assert(strstr(saida, "lang='pt-BR'") || strstr(saida, "lang='pt"));
  // O maxlength da textarea segue o teto do modelo de URL (PP_MODELO_MAX):
  // modelos longos colados pelo celular nao podem ser cortados pelo navegador.
  { char ml[40]; snprintf(ml, sizeof ml, "maxlength=%d", PP_MODELO_MAX - 1);
    assert(strstr(saida, ml)); }
  snprintf(a, sizeof a, "-I '%s'", local);
  assert(curl(a) == 200);
  // Sem CORS: nenhum Access-Control na resposta.
  snprintf(a, sizeof a, "-D - '%s'", local);
  { char cmd[600]; FILE *f; char l[512]; int cors = 0;
    snprintf(cmd, sizeof cmd, "curl -s -D - -o /dev/null '%s'", local);
    f = popen(cmd, "r");
    while (f && fgets(l, sizeof l, f)) if (strcasestr(l, "access-control")) cors = 1;
    if (f) pclose(f);
    assert(!cors); }

  // Token errado: 404. Host de fora (rebinding): 403. Origin de fora: 403.
  snprintf(a, sizeof a, "'http://127.0.0.1:%d/aaaaaaaa'", p);
  assert(curl(a) == 404);
  snprintf(a, sizeof a, "-H 'Host: evil.example:%d' '%s'", p, local);
  assert(curl(a) == 403);
  snprintf(a, sizeof a, "-H 'Origin: http://evil.example' --data-urlencode 't=x' '%s'", local);
  assert(curl(a) == 403);
  // A pagina tem de pedir ao navegador o Origin de verdade no POST: com
  // Referrer-Policy no-referrer o Chrome manda "Origin: null" (recusado abaixo)
  // e o envio do formulario falhava.
  { char cmd[600]; FILE *f; char l[512]; int ok = 0;
    snprintf(cmd, sizeof cmd, "curl -s -D - -o /dev/null '%s'", local);
    f = popen(cmd, "r");
    while (f && fgets(l, sizeof l, f)) if (strcasestr(l, "referrer-policy: same-origin")) ok = 1;
    if (f) pclose(f);
    assert(ok); }
  snprintf(a, sizeof a, "-H 'Origin: null' --data-urlencode 't=x' '%s'", local);
  assert(curl(a) == 403);
  // Metodo: so GET/HEAD/POST.
  snprintf(a, sizeof a, "-X PUT '%s'", local);
  assert(curl(a) == 405);
  // Corpo acima do teto: 413, e o token continua valido.
  snprintf(a, sizeof a, "-H 'Content-Type: application/x-www-form-urlencoded' --data-binary @'%s/nv-celular-grande.txt' '%s'", nvt_dir(), local);
  { FILE *g = fopen(nvt("/nv-celular-grande.txt"), "w"); fputs("t=", g);
    for (i = 0; i < CEL_CORPO_MAX * 3 + 10; i++) fputc('a', g); fclose(g); }
  assert(curl(a) == 413);
  assert(celular_estado() == CEL_ESPERANDO && !celular_pegar(txt, sizeof txt));

  // O ENVIO: texto de teste com espaco nas pontas e quebra de linha.
  snprintf(a, sizeof a, "-H 'Origin: http://127.0.0.1:%d' --data-urlencode 't=  TEXTO_de-TESTE_123 nao-e-chave  \n' '%s'", p, u);
  assert(curl(a) == 200 && strstr(saida, "Enviado"));
  assert(celular_pegar(txt, sizeof txt));
  assert(!strcmp(txt, "TEXTO_de-TESTE_123 nao-e-chave"));
  assert(!celular_pegar(txt, sizeof txt));   // consumido na leitura
  assert(celular_estado() == CEL_RECEBIDO && !celular_url()[0]);
  // USO UNICO: o servidor ja fechou.
  usleep(100 * 1000);
  snprintf(a, sizeof a, "--data-urlencode 't=segundo' '%s'", local);
  assert(curl(a) == 0);
  celular_fechar();
  assert(celular_estado() == CEL_PARADO);

  // Token novo a cada abertura; fechar derruba o servidor na hora.
  assert(celular_abrir("Busca"));
  assert(strcmp(strrchr(celular_url(), '/') + 1, tok));
  p = celular_porta();
  celular_fechar();
  snprintf(a, sizeof a, "'http://127.0.0.1:%d/'", p);
  assert(curl(a) == 0);

  // BLOQUEIO: CEL_ERROS_MAX caminhos errados fecham o servidor.
  assert(celular_abrir("Busca"));
  p = celular_porta();
  for (i = 0; i < CEL_ERROS_MAX; i++) {
    snprintf(a, sizeof a, "'http://127.0.0.1:%d/chute%03d'", p, i);
    assert(curl(a) == 404);
  }
  usleep(100 * 1000);
  assert(celular_estado() == CEL_FALHOU);
  celular_fechar();

  // Envio vazio nao conta: o token continua valendo.
  assert(celular_abrir("Busca"));
  snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
  snprintf(a, sizeof a, "--data-urlencode 't=   ' '%s'", local);
  assert(curl(a) == 200 && strstr(saida, "<textarea"));
  assert(celular_estado() == CEL_ESPERANDO && !celular_pegar(txt, sizeof txt));
  // UTF-8 inteiro (busca do guia aceita acento no alfabeto do campo? o filtro e
  // do teclado.c; aqui o servidor entrega o que veio).
  snprintf(a, sizeof a, "--data-urlencode 't=ação' '%s'", local);
  assert(curl(a) == 200);
  assert(celular_pegar(txt, sizeof txt) && !strcmp(txt, "ação"));
  celular_fechar();

  // CODIGO RAPIDO: porta fixa, caminho "/", PIN de 4 digitos; PIN errado conta
  // e CEL_PIN_TENTATIVAS erros fecham; o certo entrega o texto.
  modoTeste = 0;
  assert(celular_abrir("Busca"));
  assert(celular_modo_pin() && celular_porta() == 18090 && strlen(celular_pin()) == 4);
  // O cartao com o PIN mostra o endereco curto; o QR das telas sem o PIN a vista leva o token.
  assert(strstr(celular_endereco(), ":18090") && !strchr(celular_endereco(), '/'));
  assert(strlen(strrchr(celular_url(), '/') + 1) == 8);
  snprintf(a, sizeof a, "'%s'", celular_url());
  assert(curl(a) == 200 && !strstr(saida, "name=p ") && strstr(saida, "<textarea"));
  snprintf(local, sizeof local, "http://127.0.0.1:%d/", celular_porta());
  snprintf(a, sizeof a, "'%s'", local);
  assert(curl(a) == 200 && strstr(saida, "name=p") && strstr(saida, "<textarea"));
  { char errado[8]; snprintf(errado, sizeof errado, "%04d", (atoi(celular_pin()) + 1) % 10000);
    snprintf(a, sizeof a, "--data-urlencode 'p=%s' --data-urlencode 't=oi' '%s'", errado, local);
    assert(curl(a) == 200 && strstr(saida, "class=err"));
    assert(celular_estado() == CEL_ESPERANDO && !celular_pegar(txt, sizeof txt)); }
  snprintf(a, sizeof a, "--data-urlencode 'p=%s' --data-urlencode 't=the last of us' '%s'", celular_pin(), local);
  assert(curl(a) == 200);
  assert(celular_pegar(txt, sizeof txt) && !strcmp(txt, "the last of us"));
  celular_fechar();
  // Bloqueio do PIN.
  assert(celular_abrir("Busca"));
  { char errado[8]; snprintf(errado, sizeof errado, "%04d", (atoi(celular_pin()) + 1) % 10000);
    snprintf(local, sizeof local, "http://127.0.0.1:%d/", celular_porta());
    for (i = 0; i < CEL_PIN_TENTATIVAS; i++) {
      snprintf(a, sizeof a, "--data-urlencode 'p=%s' --data-urlencode 't=x' '%s'", errado, local);
      curl(a);
    } }
  usleep(100 * 1000);
  assert(celular_estado() == CEL_FALHOU);
  celular_fechar();
  modoTeste = 1;

  // The film of a cover: a file goes to where the app said, whole or not at all, with the part that was chosen.
  for (modoTeste = 1; modoTeste >= 0; modoTeste--) {
    char dst[300], env[300], base[200];
    long ini, dur;
    float cx, cy;
    FILE *f;
    snprintf(dst, sizeof dst, "%s", nvt("/nv-celular-filme.bin")); snprintf(env, sizeof env, "%s", nvt("/nv-celular-envio.bin"));
    remove(dst);
    f = fopen(env, "wb"); assert(f); for (i = 0; i < 300000; i++) fputc(i * 7 & 255, f); fclose(f);
    assert(celular_abrir_filme("Um vídeo para esta capa", dst));
    snprintf(base, sizeof base, "http://127.0.0.1:%d/%s", celular_porta(), strrchr(celular_url(), '/') + 1);
    snprintf(a, sizeof a, "'%s'", base);
    assert(curl(a) == 200 && strstr(saida, "type=file") && strstr(saida, "</script></body></html>") && !strstr(saida, "<textarea"));
    snprintf(a, sizeof a, "-d x '%s/f?i=1&d=8000&x=1'", base); assert(curl(a) == 400);     // incomplete
    snprintf(a, sizeof a, "-X POST -H 'Content-Length: 90000000' '%s/f?i=1&d=8000&x=1&y=1'", base); assert(curl(a) == 413);   // too large
    snprintf(a, sizeof a, "-m 1 -X POST -H 'Content-Length: 500' --data-binary abc '%s/f?i=1&d=8000&x=1&y=1'", base); curl(a);   // cut in the middle
    assert(!celular_filme_pegar(&ini, &dur, &cx, &cy) && !(f = fopen(dst, "rb")));
    snprintf(a, sizeof a, "-H 'Content-Type: application/octet-stream' -X POST --data-binary '@%s' '%s/f?i=2500&d=8000&x=250&y=5000'", env, base);
    assert(curl(a) == 200);
    assert(celular_filme_pegar(&ini, &dur, &cx, &cy) && ini == 2500 && dur == 8000 && cx == 0.25f && cy == 1.0f);
    assert(!celular_filme_pegar(&ini, &dur, &cx, &cy) && celular_filme_andamento() < 0.0f);
    f = fopen(dst, "rb"); assert(f); for (i = 0; i < 300000; i++) if (fgetc(f) != (i * 7 & 255)) break; assert(i == 300000 && fgetc(f) == EOF); fclose(f);
    remove(dst); remove(env);
    celular_fechar();
  }
  modoTeste = 1;

  puts("PASS: celular (servidor, token, Host/Origin, metodo, teto, uso unico, bloqueio, codigo rapido + PIN)");
  return 0;
}
