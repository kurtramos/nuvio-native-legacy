#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-instances.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-O1 -g -pthread -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -ffunction-sections -fdata-sections)
if [[ $(uname -s) == Darwin ]]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
<<<<<<< 2a6f33c22
cc "${flags[@]}" tests/aiostream_instances_ui.c src/fontesmortas.c src/stream_parse.c src/clearkey.c src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c src/badges.c src/streamfit.c src/naovideo.c -o "$work/ui"
||||||| 20df29935
cc "${flags[@]}" tests/aiostream_instances_ui.c src/fontesmortas.c src/stream_parse.c src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c src/badges.c src/streamfit.c src/naovideo.c -o "$work/ui"
=======
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/aiostream_instances_ui.c src/fontesmortas.c src/stream_parse.c src/cachemarca.c src/dobra.c src/fontefiltro.c src/linguas.c src/js.c src/addonevent.c src/badges.c src/streamfit.c src/naovideo.c src/fontefalha.c src/fontenota.c -lm -o "$work/ui"
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
"$work/ui"
<<<<<<< 2a6f33c22
cc "${flags[@]}" tests/aiostream_instances.c src/js.c src/jsw.c src/watchstate.c src/addonstats.c src/fontefalha.c src/stream_parse.c src/clearkey.c src/cachemarca.c src/dobra.c src/linguas.c src/badges.c src/fontefiltro.c src/idcanal.c src/descoberta.c -o "$work/transport"
||||||| 20df29935
cc "${flags[@]}" tests/aiostream_instances.c src/js.c src/jsw.c src/watchstate.c src/addonstats.c src/fontefalha.c src/stream_parse.c src/cachemarca.c src/dobra.c src/linguas.c src/badges.c src/fontefiltro.c src/idcanal.c src/descoberta.c -o "$work/transport"
=======
cc "${flags[@]}" tests/aiostream_instances.c src/aiostreams.c src/aiojson.c src/js.c src/addonevent.c src/jsw.c src/watchstate.c src/addonstats.c src/fontefalha.c src/stream_parse.c src/cachemarca.c src/dobra.c src/linguas.c src/badges.c src/fontefiltro.c src/idcanal.c src/descoberta.c src/addonmodo.c -lm -o "$work/transport"
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
"$work/transport"
