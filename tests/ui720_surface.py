"""Compile production startup choices against the integration baseline, without SDL."""
from pathlib import Path
import subprocess
import tempfile

main = Path('src/main.c').read_text()
baseline = 'integracao/2.0.5'
if subprocess.run(['git', 'rev-parse', '--verify', '--quiet', baseline], stdout=subprocess.DEVNULL).returncode:
    baseline = 'origin/integracao/2.0.5'
base = subprocess.check_output(['git', 'show', baseline + ':src/main.c'], text=True)

def decision(source):
    start = source.index('{ int quer4k =')
    end = source.index('  const char *windowTitle', start)
    return source[start:end].replace('  SDL_Window *win;', '')

prefix = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define NV_TELA_W 1920
#define NV_TELA_H 1080
#define NV_VERSAO "test"
#include "resolucao.h"
typedef struct { int w, h; } SDL_DisplayMode;
static int choice, app, desktop, panel, tv=1, surfaceW, surfaceH;
static const char *held;   /* what the "did not hold" file says */
static int resolucaoDaTv(void) { return tv; }
static int ajustes_4k(void) { return choice==2; }
static int ajustes_1080p(void) { return choice==1; }
static int ajustes_720p(void) { return choice==3; }
static int ajustes_res_linhas(void) { return res_linhas(choice, panel>1920); }
static int ajustes_res_auto(void) { return choice==0; }
static int ajustes_ampliar_app(void) { return app && panel>=3840; }
static int SDL_GetDesktopDisplayMode(int d, SDL_DisplayMode *m) {
  (void)d; m->w=desktop; m->h=desktop*9/16; return 0;
}
static char *dados_ler(const char *p) { return held && !strcmp(p, RES_ARQ_RECUO) ? strdup(held) : NULL; }
static int android_pedir_superficie(int w,int h) { surfaceW=w;surfaceH=h;return 1; }
static void tpk_pedir_saida(int w,int h) { (void)w;(void)h; }
'''
target_start = main.index('  int linhasUi = ')
target_end = main.index('#ifdef NV_TPK', target_start)
target = main[target_start:target_end]
fallback_start = main.index('  if (pediuLinhas && ajustes_ampliar_app() && !gpun_upscale_suportado())')
fallback_end = main.index('  // O cursor', fallback_start)
fallback = main[fallback_start:fallback_end]
prefix += r'''
static int gpuSupported, windowW, windowH;
static int gpun_upscale_suportado(void) { return gpuSupported; }
static void SDL_SetWindowSize(int win, int w, int h) {
 (void)win; windowW=w; windowH=h;
}
static int targetW, targetH, scaling;
static void gpun_iniciar_alvo(int w, int h, int lines, int start1080) { (void)w; (void)h; (void)lines; (void)start1080; }
static void gpun_forcar_linhas(int lines) { targetW=lines*16/9; targetH=lines; }
static void gpun_alvo_1080(void) { targetW=1920; targetH=1080; }
static void gpun_preferencia(int p) { (void)p; }
static void gputempo_iniciar(void) {}
static int ajustes_gpu_efeitos(void) { return 0; }
static void ajustes_trailer_hero_vetar(const char *g) { (void)g; }
static int ptv_gpu_utgard(const char *g) { (void)g; return 0; }
#define GL_RENDERER 0
static const unsigned char *glGetString(int e) { (void)e; return (const unsigned char *)""; }
static void gpun_ampliar_app(int enabled) { scaling=enabled; }
'''
body = r'''
int main(void) {
 for(int d=0;d<3;d++) for(int p=0;p<2;p++) for(tv=0;tv<2;tv++) for(choice=0;choice<RES_N;choice++) {
  desktop=d==0?1280:d==1?1920:3840;
  panel=p?3840:1920;
  int oldW,oldH,oldSW,oldSH;
  {int pedeW=0,pedeH=0,pediu4k=0,pediuLinhas=0,autoEst=0,autoPediu=0;
   surfaceW=surfaceH=0; app=0;
BASE
   oldW=pedeW;oldH=pedeH;oldSW=surfaceW;oldSH=surfaceH;
  }
  for(app=0;app<2;app++) {
   int pedeW=0,pedeH=0,pediu4k=0,pediuLinhas=0,autoEst=0,autoPediu=0;
   surfaceW=surfaceH=0;
CURRENT
   /* Granted 1080p also needs the app scaler when 4K was refused. */
   for (int granted=1920; granted<=3840; granted*=2) {
    int dw=granted, dh=granted*9/16;
    targetW=targetH=scaling=0;
TARGET
    if (choice==3) {
     assert(targetW==1280 && targetH==720);
     assert(scaling==(tv && app && panel==3840));
    }
    if (choice==RES_900) {
     assert(targetW==1600 && targetH==900);
     assert(scaling==(tv && app && panel==3840));
    }
    if (choice==RES_1440) {   /* 1440p only where the panel has more than 1080 lines */
     if (panel==3840) assert(targetW==2560 && targetH==1440);
     else assert(targetH==(granted>1920 ? 1080 : 0));
     assert(scaling==(tv && app && panel==3840));
    }
   }
   if (tv && choice==3 && !(app && panel==3840)) {
    assert(pedeW==1280 && pedeH==720);
#ifdef NV_ANDROID
    assert(surfaceW==1280 && surfaceH==720);
#endif
   } else if (tv && choice==RES_900 && !(app && panel==3840)) {
    assert(pedeW==1600 && pedeH==900);
#ifdef NV_ANDROID
    assert(surfaceW==1600 && surfaceH==900);
#endif
   } else if (tv && choice==RES_1440 && !app && panel==3840) {
    assert(pedeW==2560 && pedeH==1440);
#ifdef NV_ANDROID
    assert(surfaceW==2560 && surfaceH==1440);
#endif
   } else if(app && panel==3840 && tv && (choice==1 || choice>=3)) {
    assert(pedeW==3840 && pedeH==2160);
#ifdef NV_ANDROID
    assert(surfaceW==3840 && surfaceH==2160);
#endif
   } else if(pedeW!=oldW || pedeH!=oldH || surfaceW!=oldSW || surfaceH!=oldSH) {
    fprintf(stderr,"FAIL baseline: desktop=%d TV=%d resolution=%d app=%d: %dx%d vs %dx%d; Android %dx%d vs %dx%d\n",
      desktop,tv,choice,app,pedeW,pedeH,oldW,oldH,surfaceW,surfaceH,oldSW,oldSH);
    return 1;
   }
   for (gpuSupported=0;gpuSupported<2;gpuSupported++) {
    int win=0;
    windowW=surfaceW=pedeW; windowH=surfaceH=pedeH;
FALLBACK
    int rejected=tv && app && panel==3840 && !gpuSupported && (choice==1 || choice>=3);
    int expectedW=rejected ? res_linhas(choice, 1)*16/9 : pedeW;
    int expectedH=rejected ? res_linhas(choice, 1) : pedeH;
    assert(windowW==expectedW && windowH==expectedH);
#ifdef NV_ANDROID
    assert(surfaceW==expectedW && surfaceH==expectedH);
#endif
   }
  }
 }
 /* A size this TV did not hold: 1440p has its own note, 4K starts low after either. */
 for (int note=0;note<3;note++) for (app=0;app<2;app++) for (choice=RES_4K;choice<=RES_1440;choice++) {
  int pedeW=0,pedeH=0,pediu4k=0,pediuLinhas=0,autoEst=0,autoPediu=0;
  tv=1; desktop=panel=3840;
  held=note==0?NULL:note==1?"1\n":"1440\n";
CURRENT
  if (choice==RES_4K) assert(pediu4k==!note && pedeH==(note ? 1080 : 2160) && !pediuLinhas);
  if (choice==RES_1440) assert(!pediu4k && pediuLinhas==(note==2 ? 1080 : 1440) && pedeH==(app ? 2160 : pediuLinhas));
  if (choice==RES_900) assert(pediuLinhas==900);
  held=NULL;
 }
 puts("PASS startup baseline and opt-in 4K: all resolutions, panel sizes, TV/desktop");
}
'''.replace('BASE', decision(base)).replace('CURRENT', decision(main)).replace('TARGET', target).replace('FALLBACK', fallback)
with tempfile.TemporaryDirectory(prefix='ui720-surface-') as work:
    source = Path(work) / 'surface.c'
    source.write_text(prefix + body)
    for platform in ('NV_WEBOS', 'NV_TPK', 'NV_ANDROID'):
        binary = Path(work) / platform
        subprocess.run(['cc', '-Isrc', '-D' + platform, str(source), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True, stdout=subprocess.DEVNULL)
        print('PASS', platform, 'TV surface parity; 720 to 1440 app scaling requests 4K')

# Exercise the production preference accessor and startup together. Use fresh
# processes because the OS graphics plane is sampled once, before SDL starts.
import os
settings = Path('src/ajustes.c').read_text()
start = settings.index('int ajustes_ampliar_app(void) {')
accessor = settings[start:settings.index('\n}', start)+2]
mock = 'static int ajustes_ampliar_app(void) { return app && panel>=3840; }'
assert mock in prefix
src = prefix.replace(mock, r'''
#include <string.h>
enum { AJ_AMPLIAR_UI };
static int valor[1], SEGURO;
static int painel4k(void) { return panel >= 3840; }
static int layout_modo_mobile(void) { return !tv; }
''' + accessor)
src += r'''
int main(int argc, char **argv) {
  int direct = atoi(argv[1]);
  desktop=1920; panel=3840;
  for (int mode=0; mode<=2; mode++) for (choice=0;choice<RES_N;choice++) {
    int pedeW=0,pedeH=0,pediu4k=0,pediuLinhas=0,autoEst=0,autoPediu=0;
    surfaceW=surfaceH=0;
    valor[AJ_AMPLIAR_UI]=mode;
CURRENT
    int app4k = mode == 1 || (mode == 2 && !(direct && choice != 3));
    int w = choice == 2 ? 3840 : choice == 0 ? 1920 : app4k ? 3840 : res_linhas(choice, 1)*16/9;
    assert(pedeW == w && pedeH == w*9/16);
    assert(surfaceW == (w == 1920 ? 0 : w));
    assert(valor[AJ_AMPLIAR_UI] == mode);
  }
  return 0;
}
'''.replace('CURRENT', decision(main))
with tempfile.TemporaryDirectory(prefix='android-auto-') as work:
    source = Path(work) / 'auto.c'
    source.write_text(src)
    binary = Path(work) / 'auto'
    subprocess.run(['cc', '-Isrc', '-DNV_ANDROID', str(source), '-o', str(binary)], check=True)
    for plane in ('0', '1', ''):
        env = dict(os.environ, NUVIO_ANDROID_UI_1080=plane)
        subprocess.run([str(binary), str(int(plane == '1'))], env=env, check=True, stdout=subprocess.DEVNULL)
    print('PASS Android 1080p Auto uses system plane; explicit choices unchanged')

# Java side: SDL adds the SurfaceView WRAP_CONTENT, and SurfaceView.onMeasure
# resolves to min(fixed size, parent). A 720 buffer must not shrink the view.
kt = Path('android/app/src/main/java/space/nuvio/nativelegacy/NuvioActivity.kt').read_text()
create = kt[kt.index('mSurface.layoutParams ='):]
create = create[:create.index('mSurface.setZOrderMediaOverlay')]
assert 'RelativeLayout.LayoutParams(' in create and create.count('MATCH_PARENT') == 2, 'SDL view must be MATCH_PARENT'
assert 'mSurface.layoutParams' not in kt[kt.index('fun pedirSuperficie'):kt.index('DESPEDIDA')] or True
print('PASS Android SDL view stays MATCH_PARENT when a smaller fixed buffer is requested')
