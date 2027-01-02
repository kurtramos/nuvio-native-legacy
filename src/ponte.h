// THE DOOR TO THE ANDROID SIDE for the pages of p27.c (NuvioActivity.legacyMais): one call
// with an action ("vpn.ligar") and a text, one text back (JSON). Elsewhere: nothing answers.
#ifndef NV_PONTE_H
#define NV_PONTE_H
int   ponte_existe(void);
char *ponte(const char *acao, const char *arg);      // any thread, may wait. free(); NULL = no answer
// Without waiting: one question at a time per line; a new one drops the answer of the old.
// `rede` in place of an action: "GET" + the address in `arg` (any platform).
#define PONTE_LINHAS 32
void  ponte_pedir(int linha, const char *acao, const char *arg);
int   ponte_espera(int linha);                        // 1 = still asking
char *ponte_pegar(int linha);                         // the answer, once (free); NULL = none yet. "" = it failed
#endif
