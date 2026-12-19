// AO SAIR DE UM VIDEO (mini player, Nuvio Legacy+): a parte pura das escolhas
// "Ao sair de um canal" (TV ao vivo), "Ao sair de um video" (LegacyTube) e
// "Ao sair do app" (LegacyMusic). Sem SDL, sem GL: testes em tests/sairmodo.c.
//
// Canal e LegacyTube (SAIR_*):
//   Mini player  o video segue no canto (o PiP de canal de sempre).
//   Perguntar    o cartao "Continuar assistindo?" (miniask.h) a cada Voltar.
//   So audio     o som segue, o video some; tambem com o app fechado.
//   Parar        Voltar fecha o video (o de sempre).
// LegacyMusic (SAIRM_*): Continuar tocando / Perguntar / Parar.
#ifndef NV_SAIRMODO_H
#define NV_SAIRMODO_H

enum { SAIR_MINI = 0, SAIR_PERGUNTAR = 1, SAIR_AUDIO = 2, SAIR_PARAR = 3, SAIR_N = 4 };
enum { SAIRM_CONTINUAR = 0, SAIRM_PERGUNTAR = 1, SAIRM_PARAR = 2, SAIRM_N = 3 };

// O pip-modo.txt de antes (o cartao da primeira saida, pipintro.c): "1" =
// continuar no canto -> SAIR_MINI, "0" = fechar o video -> SAIR_PARAR. NULL,
// vazio ou outra coisa = -1 (nunca escolheu).
int sairmodo_de_pipmodo(const char *conteudo);
// O inverso, para o pip-modo.txt continuar valendo em quem ainda le ele: so
// Mini player ("1") e Parar ("0") tem par; o resto devolve NULL (nao grava).
const char *sairmodo_para_pipmodo(int modo);

// Manter o player tocando com o app fora da tela? So audio no ar (canal ou
// LegacyTube) ou a LegacyMusic tocando com "Continuar tocando". Mini player
// com o app fechado pausa, como sempre.
int sairmodo_manter_no_fundo(int soAudioAtivo, int musicaTocando, int modoMusica);

// O canto do mini player mais perto do centro (cx, cy) numa tela w x h:
// 0 = cima-esquerda, 1 = cima-direita, 2 = baixo-esquerda, 3 = baixo-direita.
int sairmodo_canto(float cx, float cy, float w, float h);

// "3:30 / 24:37" (ou "1:02:03 / 2:00:00"); dur <= 0 = so a posicao.
void sairmodo_tempo(double pos, double dur, char *dst, int n);

#endif
