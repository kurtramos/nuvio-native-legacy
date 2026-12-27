// THE SOUND THAT IS HEARD NOW, for what moves with the music (needles, bars, speakers).
//
// The player hands over each piece of decoded sound with its time (SaidaAudioSink.kt) some
// hundreds of ms before it is heard, and says all the time where the listener is. Here each
// ~16 ms is measured and kept with its time; lmnivel_ler gives the measure of what is heard.
//
// Bass is honest: `grave` stays at 0 in a song that has none, whatever its volume.
// Only Android hands the sound over; elsewhere, and with the sound sent undecoded to a
// receiver, lmnivel_ler answers 0 and nobody may invent a beat.
#ifndef NV_LMNIVEL_H
#define NV_LMNIVEL_H
#include <stdint.h>

#define LMNIVEL_FAIXAS 8
typedef struct {
  float esq, dir;                 // level of each side, 0..1 (a needle)
  float grave;                    // the push of the bass, 0..1; falls by itself between two beats
  float faixa[LMNIVEL_FAIXAS];    // from low to high, 0..1 each
} LmNivel;

enum { LMNIVEL_PCM16 = 0, LMNIVEL_FLOAT = 1 };

// 1 = this device can measure (Android). With 0 the old movement by the clock stays.
int  lmnivel_ha(void);
// Reading keeps the measuring on for a moment; nobody reading = no work at all.
int  lmnivel_ler(unsigned agora, LmNivel *o);   // 0 = not known now (o is zeroed)

// From the player (its own thread). us: time of the first sample, in the clock of the output.
int  lmnivel_ativo(void);
void lmnivel_som(const void *pcm, int bytes, int64_t us, int hz, int canais, int tipo);
void lmnivel_relogio(int64_t us, unsigned agora);
void lmnivel_limpar(void);   // seek, other song: what was kept is of no use
#endif
