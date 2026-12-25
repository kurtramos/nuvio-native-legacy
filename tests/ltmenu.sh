#!/bin/bash
# O menu do player do LegacyTube (src/ltmenu.c) mostra tudo o que tem para mostrar: o cabecalho
# nunca cai em cima das abas, a descricao inteira passa com BAIXO e CIMA do controle, e um titulo
# comprido em russo ou japones termina em "…" (parava no meio, sem sinal). O menu, a quebra de
# linhas e a leitura dos numeros sao os de verdade; desenho, texto e dados sao dublados.
#
#   bash tests/ltmenu.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ltmenu.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
FONTES="${FONTES:-src}"      # para provar que o teste ve um defeito antigo
# A regra da tecla Menu na tela cheia, cortada do player.
awk '/SDLK_F10/ && /ltmenu_disponivel\(\)/ { on = 1 } on { print } on && /^  }/ { exit }' "$FONTES/player.c" > "$d/tecla_player.inc"
grep -q 'ltmenu_abrir' "$d/tecla_player.inc" || { echo "nao achei a tecla Menu em player.c"; exit 1; }
# E a faixa do video no canto, que a mesma tecla foca.
awk '/^int player_mini_tecla\(/ { on = 1 } on { print } on && /^}/ { exit }' "$FONTES/player.c" | tr -d '\r' > "$d/faixa_player.inc"
grep -q 'miniEngolirUp' "$d/faixa_player.inc" || { echo "nao achei a faixa do canto em player.c"; exit 1; }
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-parameter -DNV_ANDROID -DNV_TOUCH_UI -DNV_GLES_NO_MAC \
  tests/ltmenu.c "$FONTES/ltmenu.c" src/lttexto.c src/ltplayer.c src/js.c src/layout.c \
  -I"$d" -Itests/falsos -I"$FONTES" -Isrc -lm -lpthread -o "$d/t" -O1 -g
"$d/t"
