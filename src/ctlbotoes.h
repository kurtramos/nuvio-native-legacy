// REMOTE BUTTONS (approved mockup "Remote buttons and watch next").
//
// What each button of each remote does on Home, in the player and in TV Guide, on
// a press and on a hold. Pure decisions and one text file; no drawing and no app
// calls, so tests/ctlbotoes.c runs it alone. app.c performs the jobs, botoesui.c is the
// page and NuvioActivity.kt hands over ONLY the buttons listed by bt_presos(): a
// button nobody changed keeps the path it always had.
//
// The file belongs to the device, not to the profile: the remote lies on the sofa.
#ifndef NV_CTLBOTOES_H
#define NV_CTLBOTOES_H
#include <stddef.h>

enum { BT_HOME = 0, BT_PLAYER, BT_GUIA, BT_CTX_N };
enum { BT_PROPRIO = 0, BT_IGUAL, BT_BASICO };              // own buttons / acts as one with `igual` / extra buttons off
enum { BA_PADRAO = 0, BA_NADA,
  BA_CONTINUAR, BA_FAIXAS, BA_CENA, BA_PROXIMO, BA_ESTAT, BA_ASPECTO, BA_OPCOES, BA_PAUSA, BA_SALTO,
  BA_BUSCA, BA_VOZ, BA_INICIO, BA_BIBLIOTECA, BA_EXPLORAR, BA_GUIA, BA_ARENA, BA_TUBE, BA_MUSICA, BA_AVISOS, BA_AJUSTES,
  BA_MINIGUIA, BA_ULTIMO, BA_GRAVAR, BA_FAVORITO, BA_ESPORTES, BA_MULTIVIEW, BA_RECARREGAR,
  BA_CENTRAL, BA_REGISTRO, BA_N };

#define BT_NUM 100001        // the digits, one row
#define BT_SEM_NOME 100100   // + the scan code: a button Android has no name for
#define BT_SEGURAR_MS 550u
#define BT_REMOTOS 12
#define BT_TECLAS 40

typedef struct {
  char nome[64], igual[64];
  int modo, nTeclas, teclas[BT_TECLAS];
} BtRemoto;
// What the app must do with a button now.
enum { BS_NADA = 0, BS_ACAO, BS_PADRAO_BAIXO, BS_PADRAO_SOLTA };
typedef struct { int tipo, acao, tecla, repete; } BtSaida;

void bt_ler(const char *txt);
int  bt_escrever(char *d, size_t n);
int  bt_mudou(void);                                       // since the last call: save and hand the list to Android
void bt_presos(char *d, size_t n);                         // "name\tkey\n"; "name\t*\n" = every extra button

int  bt_n(void);
const BtRemoto *bt_remoto(int i);
int  bt_achar(const char *nome);
int  bt_ver(const char *nome, int tecla);                  // seen now; tecla 0 = only the remote. Returns its index
void bt_modo(int i, int modo, const char *igual);
int  bt_dono(int i);                                       // whose buttons this remote uses
int  bt_job(int i, int ctx, int tecla, int segurar);       // as saved, BA_PADRAO when nobody chose
void bt_definir(int i, int ctx, int tecla, int segurar, int acao);
int  bt_mudados(int i, int tecla);                         // tecla 0 = all of them; i < 0 = every remote
void bt_repor(int i, int tecla);

int  bt_grupo(int tecla);                                  // 7..16 and the number pad -> BT_NUM
int  bt_digito(int tecla);                                 // 0..9, -1
BtSaida bt_evento(const char *nome, int tecla, int baixo, int repete, int ctx, unsigned agora);
BtSaida bt_passo(int ctx, unsigned agora);                 // the hold that became due
void bt_soltar(void);

const char *bt_acao_nome(int acao);
const char *bt_acao_icone(int acao);
const char *bt_acao_sobre(int acao);
int  bt_acao_serve(int acao, int ctx, int tecla);
int  bt_acao_padrao(int tecla, int ctx);                   // what the button has always done, BA_NADA = nothing
const char *bt_tecla_nome(int tecla, char *d, size_t n);   // untranslated, or a number of its own in `d`
#endif
