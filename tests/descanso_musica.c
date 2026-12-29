// Which screensaver comes while LegacyMusic plays (descanso.h).
#include "descanso.h"
#include "esmaecer.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
  for (int n = 0; n < 3; n++) for (int e = 0; e < 4; e++) assert(descanso_estilo_musica(0, 0, e, n) == n);   // no music: the usual one
  assert(descanso_estilo_musica(1, 0, 0, ESM_ESTILO_VITRINE) == ESM_ESTILO_MUSICA);
  assert(descanso_estilo_musica(1, 0, 1, ESM_ESTILO_RELOGIO) == ESM_ESTILO_VITRINE);
  assert(descanso_estilo_musica(1, 0, 2, ESM_ESTILO_VITRINE) == ESM_ESTILO_RELOGIO);
  assert(descanso_estilo_musica(1, 0, 3, ESM_ESTILO_VITRINE) == ESM_ESTILO_ESCURECER);
  assert(descanso_estilo_musica(0, 1, 0, ESM_ESTILO_VITRINE) == ESM_ESTILO_MUSICA);   // paused there with the media key: it stays
  assert(descanso_estilo_musica(1, 0, 99, 1) == ESM_ESTILO_MUSICA);
  // It takes the screen like the other two, not like the dim one.
  assert(esmaecer_estagio_para(esmaecer_ms(1) + ESM_DESCANSO_MS, 1, ESM_ESTILO_MUSICA) == ESM_ESCURO);
  assert(esmaecer_alfa_do_estagio(ESM_ESCURO, ESM_ESTILO_MUSICA) == 1.0f);
  // The showcase: no channels, and no upright, square or small picture over the whole screen.
  assert(descanso_tipo_canal("tv") && descanso_tipo_canal("Channel") && descanso_tipo_canal("live"));
  assert(!descanso_tipo_canal("movie") && !descanso_tipo_canal("series") && !descanso_tipo_canal(NULL) && !descanso_tipo_canal(""));
  assert(descanso_arte_boa(1920, 1080, 940) && descanso_arte_boa(1280, 720, 940) && descanso_arte_boa(960, 540, 940));
  assert(!descanso_arte_boa(400, 600, 940) && !descanso_arte_boa(1000, 1500, 940));   // posters, small and big
  assert(!descanso_arte_boa(312, 200, 940) && !descanso_arte_boa(1200, 1200, 940) && !descanso_arte_boa(1920, 0, 940));
  puts("ok descanso_musica");
  return 0;
}
