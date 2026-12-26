// SOUNDS WHEN MOVING: a short sound at each arrow press, chosen in Settings. All of
// them are made here from numbers (no file, nothing borrowed); Kotlin only plays them
// (SomNavegar.kt), without asking for the audio focus: music never stops for them.
#ifndef NV_SOMNAV_H
#define NV_SOMNAV_H
#define SOMNAV_HZ 22050
#define SOMNAV_MAX 2646                                   // 120 ms
enum { SN_NADA = 0, SN_TECLA, SN_SUAVE, SN_NITIDO, SN_BRILHANTE, SN_MADEIRA, SN_GRAVE, SN_BOLHA, SN_ABAFADO, SN_FELTRO, SN_SISTEMA, SN_N };
int  somnav_gerar(int id, short *out, int max);          // samples written; 0 = nothing to make (off, system)
void somnav_mover(int quieto);                           // an arrow was pressed; quieto = a video is on the whole screen
void somnav_passo(void);                                 // each frame: a newly chosen sound is heard at once
#endif
