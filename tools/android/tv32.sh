#!/bin/bash
# tv32.sh <full.apk> <small.apk>
# The same app for a TV with a 32-bit processor: without the 64-bit half, signed again with the same key.
# While installing, Android holds the file and the unpacked libraries twice and keeps 500 MB back. A small TV does
# not have that: the full 2.1.0.201 asked a TCL with 2 GB of memory for about 920 MB, this copy asks for about 850.
# It installs over the full app, and the full app over it; the data stays.
set -euo pipefail
in=$1; out=$2
[ -n "${NUVIO_DEBUG_KEYSTORE:-}" ] || { echo "tv32: no signing key" >&2; exit 1; }
bt=$(ls -d "$ANDROID_HOME"/build-tools/*/ | sort -V | tail -1)
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
cp "$in" "$tmp/a.apk"
zip -q -d "$tmp/a.apk" 'lib/arm64-v8a/*'
# And without the 1 GB of addresses Java reserves with largeHeap (tools/android/semheap.py says why).
(cd "$tmp" && unzip -q a.apk AndroidManifest.xml)
python3 "$(dirname "$0")/semheap.py" "$tmp/AndroidManifest.xml"
(cd "$tmp" && zip -q a.apk AndroidManifest.xml)
"${bt}zipalign" -f -p 4 "$tmp/a.apk" "$tmp/b.apk"
mkdir -p "$(dirname "$out")"
"${bt}apksigner" sign --ks "$NUVIO_DEBUG_KEYSTORE" --ks-pass pass:android --ks-key-alias androiddebugkey \
  --key-pass pass:android --out "$out" "$tmp/b.apk"
rm -f "$out.idsig"
cert() { "${bt}apksigner" verify --print-certs "$1" | awk -F': ' '/certificate SHA-256 digest/ && !v {v=$NF} END{print v}'; }
[ -n "$(cert "$out")" ] && [ "$(cert "$in")" = "$(cert "$out")" ] || { echo "tv32: not the same key" >&2; exit 1; }
n32=$(unzip -l "$out" | grep -c ' lib/armeabi-v7a/' || true); n64=$(unzip -l "$out" | grep -c ' lib/arm64-v8a/' || true)
"${bt}aapt2" dump xmltree --file AndroidManifest.xml "$out" | grep -c 'largeHeap(0x0101035a)=false' >/dev/null || { echo "tv32: largeHeap still on" >&2; exit 1; }
all=$(unzip -l "$in" | grep -c ' lib/armeabi-v7a/' || true)
[ "$n32" -gt 0 ] && [ "$n32" = "$all" ] && [ "$n64" = 0 ] || { echo "tv32: libraries 32-bit=$n32 of $all, 64-bit=$n64" >&2; exit 1; }
echo "tv32: $(basename "$out") $(( $(stat -c %s "$out") / 1048576 )) MB (the full one: $(( $(stat -c %s "$in") / 1048576 )) MB), $n32 libraries"
