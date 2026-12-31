// tests/legacytube.sh: desistir de um video que ainda esta abrindo. O pedido, o fio que
// pergunta ao YouTube e o cancelamento sao os de src/legacytube.c (pedido.inc); o YouTube
// responde quando o teste manda.
#include "../src/js.h"
#include "../src/legacytube.h"
#include "../src/ltfiltro.h"
#include "../src/ltplayer.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned Uint32;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static char erroTocar[200];
static LtItem recusado;
static LtpInfo pendInfo;

// Cada pedido espera a vez dele: soltar('A') deixa a resposta do video A chegar.
static pthread_mutex_t mResp = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cResp = PTHREAD_COND_INITIALIZER;
static int solto[128], esperando[128], acabaram;
static void teste_fim(void) { pthread_mutex_lock(&mResp); acabaram++; pthread_cond_broadcast(&cResp); pthread_mutex_unlock(&mResp); }
static char *chamarKotlin(const char *acao, const char *arg) {
  char r[200];
  int c = arg[0];
  (void)acao;
  pthread_mutex_lock(&mResp);
  esperando[c]++; pthread_cond_broadcast(&cResp);
  while (!solto[c]) pthread_cond_wait(&cResp, &mResp);
  solto[c]--;
  pthread_mutex_unlock(&mResp);
  if (c == 'X') snprintf(r, sizeof r, "{\"erro\":\"privado\"}");
  else if (c == 'R') snprintf(r, sizeof r, "{\"erro\":\"SignInConfirmNotBotException: YouTube probably temporarily blocked anonymous watch access\"}");
  else snprintf(r, sizeof r, "{\"url\":\"http://v/%c\",\"titulo\":\"video %c\",\"modo\":\"dash\"}", c, c);
  return strdup(r);
}
static char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
#include "pedido.inc"

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

static int pedir(char id, int troca, int forcado, int retry) {
  Tocar *t = calloc(1, sizeof *t);
  t->it.id[0] = id; t->modo = LT_VIDEOS; t->troca = troca; t->forcado = forcado; t->retry403 = retry;
  return disparar(t);
}
static void responder(char id) {   // solta a resposta e espera o fio terminar de entregar
  int ja;
  pthread_mutex_lock(&mResp);
  while (!esperando[(int)id]) pthread_cond_wait(&cResp, &mResp);
  esperando[(int)id]--; ja = acabaram;
  solto[(int)id]++; pthread_cond_broadcast(&cResp);
  while (acabaram == ja) pthread_cond_wait(&cResp, &mResp);
  pthread_mutex_unlock(&mResp);
}

int main(void) {
  // Escolheu A, desistiu, e a resposta de A chega depois: nada abre.
  OK(!legacytube_abrindo(), "nada abrindo no comeco");
  OK(pedir('A', 0, 0, 0) && pend.resolvendo && legacytube_abrindo(), "A comeca a abrir");
  OK(!pedir('B', 0, 0, 0), "com A abrindo, outro pedido espera a vez");
  esperaCatAte = 77;
  OK(legacytube_abertura_cancelar() && !pend.resolvendo && !esperaCatAte, "desistir solta o lugar na hora");
  responder('A');
  OK(!pend.pronto && !pend.falhou && !pend.resolvendo, "a resposta de A, atrasada, nao abre nada");

  // Escolheu A e depois C: a resposta de A no meio nao toma o lugar de C, em qualquer ordem.
  pedir('A', 0, 0, 0); legacytube_abertura_cancelar(); pedir('C', 0, 0, 0);
  responder('A');
  OK(pend.resolvendo && !pend.pronto, "A chegou primeiro: C ainda esta abrindo");
  responder('C');
  OK(!pend.resolvendo && pend.pronto && !strcmp(pend.url, "http://v/C") && !strcmp(pend.it.titulo, "video C"), "C abre, com o link de C");
  pend.pronto = 0;
  pedir('A', 0, 0, 0); legacytube_abertura_cancelar(); pedir('C', 0, 0, 0);
  responder('C');
  responder('A');
  OK(pend.pronto && !strcmp(pend.url, "http://v/C") && !strcmp(pend.it.titulo, "video C"), "C chegou primeiro: A nao escreve por cima");

  // Ja tinha chegado, mas ainda nao abriu (perfil carregando): desistir vale tambem.
  OK(!pend.resolvendo && legacytube_abrindo(), "resolvido e ainda na espera: a tela sabe que ele vai abrir");
  OK(legacytube_abertura_cancelar() && !pend.pronto && !legacytube_abrindo(), "e desistir vale");

  // Um video que falha depois da desistencia nao avisa ninguem; sem ela, avisa.
  pedir('X', 0, 0, 0); legacytube_abertura_cancelar(); responder('X');
  OK(!pend.falhou && !erroTocar[0], "a falha de um video largado fica calada");
  pedir('X', 0, 0, 0); responder('X');
  OK(pend.falhou && !pend.renovacao && !strcmp(erroTocar, "privado"), "a falha do video escolhido vira aviso");
  pedir('X', 1, 0, 1); responder('X');
  OK(pend.falhou && pend.renovacao, "a da outra fonte de um video que parou, nao");

  // YouTube takes the app for a robot: the screen is told once which video it was, and only when a person opened it.
  { LtItem r;
    OK(!legacytube_recusado(&r), "um video privado nao e um bloqueio");
    pedir('R', 0, 0, 0); responder('R');
    OK(legacytube_recusado(&r) && r.id[0] == 'R' && !legacytube_recusado(&r), "o bloqueio diz o video, uma vez");
    pedir('R', 0, 0, 0); responder('R'); pedir('C', 0, 0, 0); responder('C');
    OK(!legacytube_recusado(&r) && pend.pronto, "outro video escolhido: o recusado e esquecido");
    pend.pronto = 0;
    pedir('R', 0, 0, 0); legacytube_abertura_cancelar(); responder('R');
    OK(!legacytube_recusado(&r), "desistiu dele: nada");
    pedir('R', 1, 0, 1); responder('R'); pedir('R', 0, 1, 0); responder('R');
    OK(!legacytube_recusado(&r), "nem a outra fonte, nem o enviado do celular");
    OK(legacytube_bloqueio("ReCaptchaException: reCaptcha") && !legacytube_bloqueio("sem resposta") && !legacytube_bloqueio(NULL), "o que e um bloqueio"); }

  // A outra fonte do video que ja toca nao e um video abrindo.
  pedir('T', 1, 0, 0); responder('T');
  OK(pend.pronto && pend.troca && !legacytube_abrindo(), "a troca de qualidade nao conta como abrindo");
  pend.pronto = 0;

  // O video enviado do celular fica.
  pedir('P', 0, 1, 0);
  OK(!legacytube_abertura_cancelar() && pend.resolvendo, "o enviado do celular nao e cancelado");
  responder('P');
  OK(pend.pronto && pend.forcado && !legacytube_abertura_cancelar() && pend.pronto, "e abre");
  pend.pronto = 0;
  pedir('C', 0, 0, 0);
  OK(legacytube_abertura_cancelar(), "o seguinte, escolhido na TV, volta a poder ser cancelado");
  responder('C');

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  return 0;
}
