#!/bin/bash
# O que a pessoa digita aparece, chega inteiro e chega ao campo certo: o teclado do app
# (src/teclado.c), o campo que o celular pareado ve (src/celbotao.c), quem abre o teclado
# (Arena, "Meu servidor", guia, categorias, nome para os amigos) e a ilha da musica, que nao
# pode tapar a barra da tela (src/lmilha.c). Tudo de verdade; so o desenho, o texto e o
# sistema sao dublados. Sem SDL, sem OpenGL e sem rede.
#
#   bash tests/teclado_campos.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-teclado-campos.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
FONTES="${FONTES:-src}"      # para provar que o teste ve um defeito antigo
mkdir -p "$d/inc"
# Quem abre o teclado e quem le o que voltou, tirados das fontes como estao.
corta() { awk -v ini="$2" 'index($0, ini) == 1 { on = 1 } on { print } on && /^}/ { exit }' "$FONTES/$1"; }
bloco() { awk -v ini="$2" -v fim="$3" 'index($0, ini) == 1 { on = 1 } on { print } on && $0 == fim { exit }' "$FONTES/$1"; }
{
  corta arena_ui.inc 'static int arContem(const char *t, const char *q) {'
  corta arena_ui.inc 'static int arListaItens(int *itens, int max) {'
  corta arena_ui.inc 'static void arAtBusca(int a, int b) {'
  echo 'static void arenaLer(void) {'
  bloco arena_ui.inc '  if (arPedindoBusca && !teclado_aberto()) {' '  }'
  echo '}'
  corta arena2_ui.inc 'static void arAtPhEditarFonte(int idx, int campo) {'
  corta lmstudio_ui.c 'static void ptSrvCampo(int c, int b) {'
  echo 'static void servidorLer(void) {'
  bloco lmstudio_ui.c '  if ((buscando || srvCampoEdit >= 0) && !teclado_aberto()) {' '  }'
  echo '}'
  # Entrar no Jellyfin ou no Emby: usuario, depois senha, no mesmo campo de Ajustes.
  awk '/^static const char \*JF_ALFA_SENHA/ { on = 1 } on { print } on && /;$/ { exit }' "$FONTES/ajustes.c"
  echo 'static void jfLer(void) { int r = teclado_resultado(); if (r == TECLADO_PRONTO) { if (0) ;'
  awk 'index($0, "      else if ((stCampo == AJ_JF_ENTRAR") == 1 { on = 1 } on { print } on && /memset\(jfUsuario, 0/ { exit }' "$FONTES/ajustes.c"
  echo '} } (void)r; }'
  corta guia.c 'static void buscaAbrir(void) {'
  grep '^static const char \*ALFA_NOME\|^#define SP_NOME_LETRAS\|^enum { TK_NADA' "$FONTES/salvospainel.c"
  grep '^enum { CF_CAMPO\|^static int  catForm,\|^static char catFormTxt\|^static float animForm' "$FONTES/salvospainel.c"
  corta salvospainel.c 'static void catFormTeclado(void) {'
  corta salvospainel.c 'static void tecladoNome(int para, const char *inicial) {'
  echo 'static void nomeSocial(void) {'
  bloco salvospainel.c '        teclado_abrir_com("Como você aparece",' '        return;'
  echo '}'
} > "$d/inc/campos.inc"
[ "$(wc -l < "$d/inc/campos.inc")" -gt 70 ] || { echo "as funcoes dos campos mudaram de nome nas fontes"; cat "$d/inc/campos.inc"; exit 1; }
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-function -DNV_ANDROID -DNV_TOUCH_UI -DNV_GLES_NO_MAC \
  tests/teclado_campos.c "$FONTES/teclado.c" "$FONTES/celbotao.c" "$FONTES/lmilha.c" src/buscanorm.c src/layout.c \
  -I"$d/inc" -Itests/falsos -I"$FONTES" -Isrc -lm -o "$d/t" -O1 -g
"$d/t"
