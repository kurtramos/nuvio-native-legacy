#!/bin/bash
# The Down row and the V3 controls of LegacyTube: the keys, on the real code of src/ltfaixa_ui.inc.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ltfaixa.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import sys
s = Path('src/ltfaixa_ui.inc').read_text(encoding='utf-8').replace('\r\n', '\n')
(Path(sys.argv[1]) / 'faixa.h').write_text(s[:s.index('// --- touch ---')], encoding='utf-8')
PY
cc -Wall -Wextra -Wno-unused-function -I"$work" tests/ltfaixa.c -o "$work/t" -O1 -g -lm && "$work/t"
