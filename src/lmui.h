// THE LOOK OF LEGACYMUSIC the person chose (Settings > LegacyMusic > Design): V1 Classic
// (lmusicaui.c), V2 Studio (lmstudio_ui.c) or V3 New look (lmnovo_ui.c). The three have the
// same entrances, and app.c only knows these.
#ifndef NV_LMUI_H
#define NV_LMUI_H
#include "ajustes.h"
#include "lmnovo_ui.h"
#include "lmstudio_ui.h"
#include "lmusicaui.h"
static inline void lmui_abrir(void) {
  switch (ajustes_lm_design()) {
    case 1: lmstudio_ui_abrir(); break;
    case 2: lmnovo_ui_abrir(); break;
    default: lmusicaui_abrir(); break;
  }
}
static inline void lmui_retomar(void) {
  switch (ajustes_lm_design()) {
    case 1: lmstudio_ui_retomar(); break;
    case 2: lmnovo_ui_retomar(); break;
    default: lmusicaui_retomar(); break;
  }
}
static inline void lmui_evento(const SDL_Event *e) {
  switch (ajustes_lm_design()) {
    case 1: lmstudio_ui_evento(e); break;
    case 2: lmnovo_ui_evento(e); break;
    default: lmusicaui_evento(e); break;
  }
}
static inline void lmui_atualizar(float dt, Uint32 agora) {
  switch (ajustes_lm_design()) {
    case 1: lmstudio_ui_atualizar(dt, agora); break;
    case 2: lmnovo_ui_atualizar(dt, agora); break;
    default: lmusicaui_atualizar(dt, agora); break;
  }
}
static inline void lmui_desenhar(Uint32 agora) {
  switch (ajustes_lm_design()) {
    case 1: lmstudio_ui_desenhar(agora); break;
    case 2: lmnovo_ui_desenhar(agora); break;
    default: lmusicaui_desenhar(agora); break;
  }
}
static inline int lmui_quer_sair(void) {
  switch (ajustes_lm_design()) {
    case 1: return lmstudio_ui_quer_sair();
    case 2: return lmnovo_ui_quer_sair();
    default: return lmusicaui_quer_sair();
  }
}
static inline int lmui_pediu_relogio(void) {
  switch (ajustes_lm_design()) {
    case 1: return lmstudio_ui_pediu_relogio();
    case 2: return lmnovo_ui_pediu_relogio();
    default: return lmusicaui_pediu_relogio();
  }
}
#endif
