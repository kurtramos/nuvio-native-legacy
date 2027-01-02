// THE CHAT OF A LIVE VIDEO OF LEGACYTUBE over the picture (drawing 10), read only. Drawn in p27_chat.inc.
#ifndef NV_LTCHAT_H
#define NV_LTCHAT_H
#include <SDL2/SDL.h>
int  ltchat_pode(void);               // a live video of LegacyTube plays, and this device can ask for its chat
int  ltchat_ligado(void);
void ltchat_alternar(void);           // remembered on this device
void ltchat_passo(Uint32 agora);
void ltchat_desenhar(Uint32 agora);
#endif
