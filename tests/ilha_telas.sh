#!/bin/bash
# A ilha da musica (src/lmilha.c) nao tapa o que se toca nem o que se le no alto de cada tela: o
# campo da Busca e o que vem embaixo dele, os botoes, a hora e a ficha do guia, Lista/Mes da Agenda no tablet, o seletor de
# amigo do Perfil e o botao da Vitrine; e o menu no alto so conta onde ele e desenhado. A escolha
# (lmIlhaMedir), a ilha e as medidas de cada tela sao as das fontes, cortadas daqui; so o
# desenho e as outras telas sao dublados. Sem SDL, sem OpenGL e sem rede.
#
#   bash tests/ilha_telas.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ilha-telas.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
FONTES="${FONTES:-src}"      # para provar que o teste ve um defeito antigo
mkdir -p "$d/inc"
corta() { awk -v ini="$2" 'index($0, ini) == 1 { on = 1 } on { print } on && /^}/ { exit }' "$FONTES/$1"; }
# Funcao curta: acaba na primeira linha que termina em "}".
curta() { awk -v ini="$2" 'index($0, ini) == 1 { on = 1 } on { print } on && /}[ \t]*$/ { exit }' "$FONTES/$1"; }
medida() { local f="$1" n; shift; for n in "$@"; do grep -m1 "^#define $n[ (]" "$FONTES/$f"; done; }
{
  medida escala.h ANC

  echo '// --- busca.c'
  corta busca.c 'static int buRetrato(void) {'
  corta busca.c 'static int buTelefone(void) {'
  for f in 'int buTecladoNativo' 'int buSoSistema' 'int buCampoTopo' 'int buUmaColuna' 'float buCampoH'; do curta busca.c "static $f(void)"; done
  medida busca.c BU_CAMPO_H BU_TOPO_VAO
  corta busca.c 'static float buTopoEsq(void) {'
  corta busca.c 'float busca_ilha_fim(void) {'
  echo '#define BU_KB_Y 0.0f'; echo '#define BU_KB_PAD 0.0f'; echo '#define BU_TECLA_W 0.0f'; echo '#define BU_TECLA_GAP 0.0f'; echo 'static int kbFil;'
  corta busca.c 'static float buResY(void) {'

  echo '// --- legacytubeui.c'
  sed -n 's/^#define CONT_Y0 \( *[0-9.]*f\).*/#define LT_CONT_Y0 \1/p' "$FONTES/legacytubeui.c"

  echo '// --- guia.c'
  corta guia.c 'static int gRetrato(void) {'
  grep -m1 '^static float gTopoFim' "$FONTES/guia.c"
  echo 'static float gPreviewLargura(void);'
  medida guia.c G_AREA_X G_AREA_W G_AREA_DIR G_HERO_Y G_PREVIEW_W G_PREVIEW_H G_PREVIEW_X G_PREVIEW_Y G_INFO_H \
    G_TOPO G_TOPO_Y G_TOPO_H G_CHIPS_Y G_L_BASE G_L_ROW G_L_HEAD G_TOPO_PRIMARIOS
  corta guia.c 'static float gPreviewLargura(void) {'
  awk '/^enum { G_TOPO_BUSCAR/ { on = 1 } on { print } on && /};/ { exit }' "$FONTES/guia.c"
  echo 'static GfxRect gTopoRects[G_TOPO_N];'
  corta guia.c 'static void gTopoDistribuir(const float *larguras) {'
  curta guia.c 'static int guiaCamadaAberta(void)'
  corta guia.c 'float guia_ilha_fim(void) {'

  echo '// --- agendaui.c'
  medida agendaui.c AG_ESCALA_MIN AG_MARGEM
  curta agendaui.c 'static float agEscala(void)'
  corta agendaui.c 'static int agColunaUnica(void) {'
  curta agendaui.c 'static float agX(void)'
  curta agendaui.c 'static float agFim(void)'
  awk 'index($0, "static float P(float px)") == 1 { on = 1 } on { print } on && $0 == "}" { exit }' "$FONTES/agendaui.c"

  echo '// --- perfil.c'
  corta perfil.c 'static float pfDy(void) {'
  medida perfil.c PF_DY PF_TOPO PF_AVATAR
  # Metade da altura do seletor de amigo, do proprio desenho dele.
  sed -n 's/^  plrui_seg(rot, cont, m, amigo - ini, dLinha == 0, xDir - w, cy - \([0-9.]*f\), a);.*/#define SELETOR_MEIO \1/p' "$FONTES/perfil.c"
  echo 'static float seletorCy(float cy) {'
  grep -m1 '^  cy = fmaxf(cy, NV_ILHA_Y' "$FONTES/perfil.c"
  echo '  return cy; }'

  echo '// --- vertudo.c'
  corta vertudo.c 'static int vtTelefone(void) {'
  curta vertudo.c 'static float vtEscala(void)'
  echo 'static void vitrineCab(void) {'
  grep -m1 '^  cabCy = NV_ILHA_Y' "$FONTES/vertudo.c"
  echo '}'
  medida vertudo.c VT_AB_Y VT_AB_H
  corta vertudo.c 'static int nAbas(void) {'
  corta vertudo.c 'float vertudo_ilha_fim(void) {'

  echo '// --- app.c: onde a ilha comeca'
  echo 'static float telaFim(void) {'
  awk '/^  { float fim = 0.0f;/ { on = 1 } /^    lmilha_definir\(/ { if (on) exit } on { print }' "$FONTES/app.c"
  echo '    return fim; }'
  echo '}'
} > "$d/inc/telas.inc"
for x in SELETOR_MEIO 'cy = fmaxf(cy, NV_ILHA_Y' 'cabCy = NV_ILHA_Y' 'static AgC1 c1' 'float fim = 0.0f' 'gTopoFim = y'; do
  grep -qF "$x" "$d/inc/telas.inc" || { echo "nao achei nas fontes: $x"; exit 1; }
done
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-function -DNV_ANDROID -DNV_TOUCH_UI -DNV_GLES_NO_MAC \
  tests/ilha_telas.c "$FONTES/lmilha.c" src/layout.c \
  -I"$d/inc" -Itests/falsos -I"$FONTES" -Isrc -o "$d/t" -O1 -g -lm
"$d/t"
