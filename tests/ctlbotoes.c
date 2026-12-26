// Remote buttons (src/ctlbotoes.c): who a button belongs to, press, hold, the file and the way back.
#include "../src/ctlbotoes.h"
#include <stdio.h>
#include <string.h>
static int falhas;
#define OK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); falhas++; } } while (0)
#define GL "B07A"
#define SO "cec_input"
int main(void) {
  char t[6000], u[6000], q[16];
  BtSaida s;
  bt_ler(NULL); OK(bt_n() == 0);
  s = bt_evento(GL, 183, 1, 0, BT_PLAYER, 0); OK(s.tipo == BS_PADRAO_BAIXO);            // unknown remote: as always
  OK(bt_ver(GL, 183) == 0 && bt_ver(SO, 183) == 1 && bt_ver(GL, 82) == 0 && bt_ver(GL, 9) == 0 && bt_ver("", 5) < 0);
  OK(bt_remoto(0)->nTeclas == 3 && bt_remoto(0)->teclas[0] == 183 && bt_remoto(0)->teclas[2] == BT_NUM);
  bt_presos(t, sizeof t); OK(!t[0]);                                                     // nothing changed: Android keeps every button
  // press only
  bt_definir(0, BT_PLAYER, 183, 0, BA_FAIXAS); OK(bt_mudou() && !bt_mudou());
  bt_presos(t, sizeof t); OK(!strcmp(t, GL "\t183\n"));
  s = bt_evento(GL, 183, 1, 0, BT_PLAYER, 0); OK(s.tipo == BS_ACAO && s.acao == BA_FAIXAS);
  s = bt_evento(GL, 183, 1, 1, BT_PLAYER, 60); OK(s.tipo == BS_NADA);                     // held: once
  s = bt_passo(BT_PLAYER, 900); OK(s.tipo == BS_NADA);
  s = bt_evento(GL, 183, 0, 0, BT_PLAYER, 950); OK(s.tipo == BS_NADA);
  // elsewhere the same button does what it always did, press and release
  s = bt_evento(GL, 183, 1, 0, BT_HOME, 1000); OK(s.tipo == BS_PADRAO_BAIXO);
  s = bt_evento(GL, 183, 1, 1, BT_HOME, 1050); OK(s.tipo == BS_PADRAO_BAIXO && s.repete);
  s = bt_evento(GL, 183, 0, 0, BT_HOME, 1100); OK(s.tipo == BS_PADRAO_SOLTA);
  // hold: the press waits for the release
  bt_definir(0, BT_PLAYER, 183, 1, BA_ESTAT);
  s = bt_evento(GL, 183, 1, 0, BT_PLAYER, 2000); OK(s.tipo == BS_NADA);
  s = bt_passo(BT_PLAYER, 2300); OK(s.tipo == BS_NADA);
  s = bt_evento(GL, 183, 0, 0, BT_PLAYER, 2350); OK(s.tipo == BS_ACAO && s.acao == BA_FAIXAS);
  s = bt_evento(GL, 183, 1, 0, BT_PLAYER, 3000); OK(s.tipo == BS_NADA);
  s = bt_passo(BT_PLAYER, 3000 + BT_SEGURAR_MS); OK(s.tipo == BS_ACAO && s.acao == BA_ESTAT);
  s = bt_passo(BT_PLAYER, 5000); OK(s.tipo == BS_NADA);
  s = bt_evento(GL, 183, 0, 0, BT_PLAYER, 5100); OK(s.tipo == BS_NADA);
  // hold chosen, press left as always: down on the release, up one step later
  bt_definir(0, BT_HOME, 82, 1, BA_AJUSTES);
  s = bt_evento(GL, 82, 1, 0, BT_HOME, 6000); OK(s.tipo == BS_NADA);
  s = bt_evento(GL, 82, 0, 0, BT_HOME, 6100); OK(s.tipo == BS_PADRAO_BAIXO && s.tecla == 82);
  s = bt_passo(BT_HOME, 6110); OK(s.tipo == BS_PADRAO_SOLTA && s.tecla == 82);
  s = bt_passo(BT_HOME, 9000); OK(s.tipo == BS_NADA);
  // two remotes as one
  bt_modo(1, BT_IGUAL, GL); OK(bt_dono(1) == 0 && bt_job(1, BT_PLAYER, 183, 0) == BA_FAIXAS);
  bt_definir(1, BT_GUIA, 186, 0, BA_FAVORITO); OK(bt_job(0, BT_GUIA, 186, 0) == BA_FAVORITO);
  bt_presos(t, sizeof t); OK(strstr(t, SO "\t183\n") && strstr(t, SO "\t186\n") && strstr(t, GL "\t186\n"));
  bt_modo(0, BT_IGUAL, SO); OK(bt_dono(0) == 1 && bt_dono(1) == 1);                       // never in a circle
  bt_modo(1, BT_IGUAL, SO); OK(bt_dono(1) == 1);
  bt_modo(0, BT_PROPRIO, NULL); bt_modo(1, BT_IGUAL, GL); OK(bt_dono(1) == 0);
  // numbers
  bt_definir(0, BT_PLAYER, 12, 0, BA_SALTO); OK(bt_job(0, BT_PLAYER, 149, 0) == BA_SALTO && bt_digito(12) == 5 && bt_digito(149) == 5);
  bt_definir(0, BT_PLAYER, 183, 0, BA_SALTO); OK(bt_job(0, BT_PLAYER, 183, 0) == BA_FAIXAS); // only numbers can jump
  bt_definir(0, BT_HOME, 183, 0, BA_FAIXAS); OK(bt_job(0, BT_HOME, 183, 0) == BA_PADRAO);    // a job of another place
  bt_presos(t, sizeof t); OK(strstr(t, GL "\t7\n") && strstr(t, GL "\t16\n") && strstr(t, GL "\t144\n") && strstr(t, GL "\t153\n") && !strstr(t, "\t100001\n"));
  s = bt_evento(SO, 12, 1, 0, BT_PLAYER, 7000); OK(s.tipo == BS_ACAO && s.acao == BA_SALTO && bt_digito(s.tecla) == 5);
  // the file
  OK(bt_escrever(t, sizeof t)); bt_ler(t); OK(bt_n() == 2 && bt_dono(1) == 0 && bt_mudados(0, 0) == 5 && bt_mudados(1, 0) == 5 && bt_mudados(0, 183) == 2);
  OK(bt_escrever(u, sizeof u) && !strcmp(t, u)); OK(!bt_escrever(u, 40));
  bt_ler("R\tA\t1\tB\nM\tA\t9\t5\tp\tnada\nM\tA\t1\t183\tp\tfuture\nM\tZ\t1\t183\tp\tnada\nlixo\n"); OK(bt_n() == 1 && bt_dono(0) == 0 && bt_mudados(-1, 0) == 0);
  bt_ler(t);
  // extra buttons off
  bt_ver("K", 82); bt_modo(2, BT_BASICO, NULL); bt_presos(u, sizeof u); OK(strstr(u, "K\t*\n") != NULL);
  s = bt_evento("K", 82, 1, 0, BT_HOME, 8000); OK(s.tipo == BS_NADA);
  // the way back
  bt_repor(0, 183); OK(bt_mudados(0, 0) == 3 && bt_job(1, BT_PLAYER, 183, 0) == BA_PADRAO);
  bt_repor(-1, 0); OK(bt_mudados(-1, 0) == 0 && bt_dono(1) == 1 && bt_remoto(2)->modo == BT_PROPRIO); bt_presos(u, sizeof u); OK(!u[0]);
  OK(!strcmp(bt_tecla_nome(183, q, sizeof q), "Vermelho") && !strcmp(bt_tecla_nome(131, q, sizeof q), "F1") && !strcmp(bt_tecla_nome(BT_SEM_NOME + 383, q, sizeof q), "#383"));
  for (int a = 0; a < BA_N; a++) OK(bt_acao_nome(a)[0] && bt_acao_icone(a)[0] && bt_acao_sobre(a)[0]);
  printf(falhas ? "botoes: %d failures\n" : "botoes: ok\n", falhas);
  return falhas != 0;
}
