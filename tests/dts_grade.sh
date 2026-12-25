#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-dts-grade"
<<<<<<< 2a6f33c22
cc tests/dts_grade.c -o "$out" -O1 -g -Wall -lm && "$out"
||||||| 20df29935
=======
flags=()
if [[ ${SANITIZE:-0} == 1 ]]; then flags=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" tests/dts_grade.c -o "$out" -O1 -g -Wall -lm && "$out"
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
