#!/bin/bash
# Link de resultado do Google e pagina de meta refresh no lugar da lista M3U/XMLTV
# (src/urlredir.c). Ver o cabecalho de tests/urlredir.c. NAO precisa de rede.
#
#   bash tests/urlredir.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-urlredir.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=c11 -D_POSIX_C_SOURCE=200809L -O1 -g -Wall -Wextra -Werror -Isrc)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/urlredir.c src/urlredir.c -o "$work/test"
"$work/test"
