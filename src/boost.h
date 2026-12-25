// LEGACY+ BOOST (Settings > This TV): one click measures how smoothly the app
// runs here, tries lighter settings one at a time and keeps only those that help
// (the rules are in boostregra.h). Approved mockups: "Legacy+ Boost", 2026-12-26.
//
// WHAT IS MEASURED: the real Home, scrolled by the page itself, drawn under a dark
// veil behind it. The page's own drawing is the same in every measurement (no
// effect in it follows the setting under test), so only the setting makes the
// difference. The automatic effects ladder stands still meanwhile (gpunivel.h).
//
// NOTHING IS SAVED until "Keep it". boost.txt notes the starting values first, so
// an app closed in the middle starts the next time as it was.
#ifndef NV_BOOST_H
#define NV_BOOST_H
#include <SDL2/SDL.h>

void boost_iniciar(void);            // once, after the settings are loaded
void boost_abrir(void);
int  boost_aberto(void);             // the full-screen page
int  boost_medindo(void);            // the page needs Home drawn (and updated) behind it
int  boost_oferta(void);             // the suggestion card, over Home
void boost_evento(const SDL_Event *e);
// `homeOk`: Home has rows to scroll. `homeLivre`: Home is in front, nothing over it,
// and this profile may change settings. `ocupado`: a video opened, give the screen back.
void boost_atualizar(Uint32 agora, int homeOk, int homeLivre, int ocupado);
void boost_desenhar(Uint32 agora);
#endif
