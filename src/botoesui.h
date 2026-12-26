// The page "Remote buttons" (Settings > Legacy+) and what ties ctlbotoes.h to the device:
// the file botoes.txt and the list of buttons Android must hand over.
#ifndef NV_BOTOESUI_H
#define NV_BOTOESUI_H
#include <SDL2/SDL.h>
void botoesui_iniciar(void);
void botoesui_passo(void);                                 // each frame: saves and tells Android what changed
void botoesui_tv(const char *marca);                       // the maker of the TV on the HDMI cable ("SNY")
int  botoesui_mudados(void);
int  botoesui_aberto(void);
void botoesui_abrir(void);
void botoesui_fechar(void);
int  botoesui_conferindo(void);                            // "Check a button" is on the screen: every button goes there
void botoesui_usado(const char *nome);                     // the remote in the person's hand
void botoesui_tecla(const char *nome, int tecla);
void botoesui_evento(const SDL_Event *e);
void botoesui_desenhar(Uint32 agora);
#endif
