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
# As telas que medem pela escala de texto (NV_TXT_TELA) tem outra NV_TELA_W: a delas, so nas funcoes delas.
txtTela() { printf '%s\n' '#pragma push_macro("NV_TELA_W")' '#undef NV_TELA_W' '#define NV_TELA_W (NV_LAYOUT_REAL_W / gfx_escala_tela_txt())'; }
fimTxtTela() { echo '#pragma pop_macro("NV_TELA_W")'; }
medida() { local f="$1" n; shift; for n in "$@"; do grep -m1 "^#define $n[ (]" "$FONTES/$f"; done; }
{
  medida escala.h ANC

  echo '// --- busca.c'
  txtTela
  corta busca.c 'static int buRetrato(void) {'
  corta busca.c 'static int buTelefone(void) {'
  medida busca.c BU_CAMPO_H BU_TOPO_VAO BU_MARG BU_COL_W BU_COL_BASE
  medida kbbusca.h KBB_LARG KBB_PAD
  for f in 'int buRetratoTelefone' 'int buTecladoNativo' 'int buSoSistema' 'int buCampoTopo' 'int buUmaColuna' 'float buCampoH' \
    'float buMargem' 'float buX' 'float buDir' 'float buColW'; do curta busca.c "static $f(void)"; done
  corta busca.c 'static float buTopoEsq(void) {'
  corta busca.c 'static GfxRect buCampoRect(void) {'
  curta busca.c 'int busca_alto_no_relogio(void)'
  corta busca.c 'float busca_ilha_fim(void) {'
  echo '#define BU_KB_Y 0.0f'; echo '#define BU_KB_PAD 0.0f'; echo '#define BU_TECLA_W 0.0f'; echo '#define BU_TECLA_GAP 0.0f'; echo 'static int kbFil;'
  corta busca.c 'static float buResY(void) {'
  fimTxtTela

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
  medida agendaui.c AG_ESCALA_MIN
  corta agendaui.c 'static int agColunaUnica(void) {'
  corta agendaui.c 'static float agEscala(void) {'
  curta agendaui.c 'static float agX(void)'
  curta agendaui.c 'static float agFim(void)'
  awk 'index($0, "static float P(float px)") == 1 { on = 1 } on { print } on && $0 == "}" { exit }' "$FONTES/agendaui.c"

  echo '// --- agendatv.inc: o seletor Lista/Mes da TV'
  medida agendatv.inc TV_M
  corta agendatv.inc 'static float tvSeletorDir(void) {'

  echo '// --- vertudo.c'
  corta vertudo.c 'static int vtTelefone(void) {'
  curta vertudo.c 'static float vtEscala(void)'
  corta vertudo.c 'static float vitCabLinhaY(void) {'
  echo 'static void vitrineCab(void) {'
  echo '  cabCy = vitCabLinhaY();'
  echo '}'
  medida vertudo.c VT_AB_Y VT_AB_H
  curta vertudo.c 'static int vitLay(void) {'
  corta vertudo.c 'static int abaFontesGrade(void) {'
  corta vertudo.c 'static int nAbas(void) {'
  curta vertudo.c 'int vertudo_alto_no_relogio(void)'
  corta vertudo.c 'float vertudo_ilha_fim(void) {'
  medida relogiocap.h REL_MARGEM_D REL_PAD REL_VAGA REL_GAP REL_AV REL_COLA REL_W
  medida colecaopag.inc U CP_EXIB_DIR
  txtTela
  corta colecaopag.inc 'static float cpExibDir(void) {'
  fimTxtTela

  echo '// --- app.c: onde a ilha comeca'
  echo 'static float telaFim(void) {'
  awk '/^  { float fim = 0.0f;/ { on = 1 } /^    lmilha_definir\(/ { if (on) exit } on { print }' "$FONTES/app.c"
  echo '    return fim; }'
  echo '}'
} > "$d/inc/telas.inc"
for x in tvSeletorDir lmilha_curta cpExibDir buCampoRect 'static float vitCabLinhaY' 'float fim = 0.0f' 'gTopoFim = y'; do
  grep -qF "$x" "$d/inc/telas.inc" || { echo "nao achei nas fontes: $x"; exit 1; }
done
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-function -DNV_ANDROID -DNV_TOUCH_UI -DNV_GLES_NO_MAC \
  tests/ilha_telas.c "$FONTES/lmilha.c" src/layout.c \
  -I"$d/inc" -Itests/falsos -I"$FONTES" -Isrc -o "$d/t" -O1 -g -lm
"$d/t"
