#!/usr/bin/env bash
# The OpenVPN engine of the app's VPN: libnvovpn.so for each ABI, from the official OpenVPN 3
# core (MPL 2.0), asio (Boost), lz4 (BSD) and mbedTLS (Apache 2.0), all static, stripped.
# usage: openvpn.sh <out dir> [abi...]  ->  <out dir>/<abi>/libnvovpn.so and <out dir>/licencas
# Every download is pinned by its sha256. Nothing is built again while the recipe is the same.
set -euo pipefail
OUT="$1"; shift; ABIS=("$@"); [ ${#ABIS[@]} -gt 0 ] || ABIS=(arm64-v8a armeabi-v7a)
AQUI="$(cd "$(dirname "$0")" && pwd)"; BRIDGE="$AQUI/ovpn/nvovpn.cpp"
OV=3.11.9;     OV_S=18cff8ea50407d0c48aa4826d118ac6bd9a5a932bf21aff8874ecf769b395bbe
ASIO=1-24-0;   ASIO_S=cbcaaba0f66722787b1a7c33afe1befb3a012b5af3ad7da7ff0f6b8c9b7a8a5b
LZ=1.10.0;     LZ_S=537512904744b35e232912055ccf8ec66d768639ff3abe5788d90d792ec5f48b
MB=3.6.7;      MB_S=a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6
NDK="${ANDROID_NDK_HOME:?ANDROID_NDK_HOME}"; TC="$(ls -d "$NDK"/toolchains/llvm/prebuilt/*/ | head -1)bin"
CACHE="${NUVIO_ANDROID_CACHE:-$HOME/.cache/nuvio-android}/ovpn"; mkdir -p "$CACHE/src" "$OUT"
JOBS="${NUVIO_ANDROID_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
MARCA="$(cat "$AQUI/openvpn.sh" "$BRIDGE" "$NDK/source.properties" | sha256sum | cut -c1-16)"
pega() {          # pega <name> <url> <sha256>: unpacked in $CACHE/src/<name>
  local d="$CACHE/src/$1" n="$CACHE/src/$1.$$"
  [ -d "$d" ] && return 0
  curl -fsSL --retry 3 -o "$CACHE/$1.tar" "$2"
  echo "$3  $CACHE/$1.tar" | sha256sum -c - >/dev/null || { echo "openvpn.sh: $1 is not what was expected" >&2; exit 1; }
  mkdir -p "$n"; (cd "$n" && tar -xf "../../$1.tar" --strip-components=1)
  if [ "$1" = asio ]; then for p in "$CACHE"/src/ov/deps/asio/patches/*.patch; do patch -s -p1 -d "$n" < "$p"; done; fi
  if [ "$1" = mb ]; then sed -i.bak -e 's|^//#define MBEDTLS_THREADING_C$|#define MBEDTLS_THREADING_C|' -e 's|^//#define MBEDTLS_THREADING_PTHREAD$|#define MBEDTLS_THREADING_PTHREAD|' \
    -e 's|^//#define MBEDTLS_PLATFORM_DEV_RANDOM .*|#define MBEDTLS_PLATFORM_DEV_RANDOM "/dev/urandom"|' "$n/include/mbedtls/mbedtls_config.h"; fi   # as tools/android/deps.sh, for the same reasons
  mv "$n" "$d"
}
falta=0; for a in "${ABIS[@]}"; do [ "$(cat "$CACHE/$a/marca" 2>/dev/null)" = "$MARCA" ] || falta=1; done
if [ $falta = 1 ]; then
  pega ov "https://github.com/OpenVPN/openvpn3/archive/refs/tags/release/$OV.tar.gz" $OV_S
  pega asio "https://github.com/chriskohlhoff/asio/archive/refs/tags/asio-$ASIO.tar.gz" $ASIO_S
  pega lz "https://github.com/lz4/lz4/archive/refs/tags/v$LZ.tar.gz" $LZ_S
  pega mb "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-$MB/mbedtls-$MB.tar.bz2" $MB_S
fi
cd "$CACHE/src"
for a in "${ABIS[@]}"; do
  B="$CACHE/$a"
  if [ "$(cat "$B/marca" 2>/dev/null)" != "$MARCA" ]; then
    echo "== openvpn $a"
    case "$a" in arm64-v8a) T=aarch64-linux-android24 ;; armeabi-v7a) T=armv7a-linux-androideabi24 ;; x86_64) T=x86_64-linux-android24 ;; *) echo "openvpn.sh: $a?" >&2; exit 1 ;; esac
    O="$B/o-$MARCA"; mkdir -p "$O"          # the objects of this recipe only: an old one never gets in
    F="-O2 -fPIC -fvisibility=hidden -ffunction-sections -fdata-sections -DNDEBUG"
    CF="$F -Imb/include -Imb/library -Imb/3rdparty/everest/include -Imb/3rdparty/everest/include/everest -Imb/3rdparty/everest/include/everest/kremlib -Imb/3rdparty/p256-m/p256-m/include -Imb/3rdparty/p256-m/p256-m/include/p256-m -Imb/3rdparty/p256-m/p256-m_driver_interface"
    CX="$F -std=c++17 -fexceptions -frtti -w -Iov -Iasio/asio/include -Ilz/lib -Imb/include -DASIO_STANDALONE -DUSE_ASIO -DHAVE_LZ4 -DUSE_MBEDTLS -DOPENVPN_PLATFORM_ANDROID"
    compila() { "$TC/clang" --target="$T" $CF -c "$1" -o "$O/$(echo "$1" | tr '/' '_').o"; }
    export -f compila; export TC T CF O
    "$TC/clang++" --target="$T" $CX -c "$BRIDGE" -o "$O/bridge.o" & P1=$!
    "$TC/clang++" --target="$T" $CX -c ov/openvpn/crypto/data_epoch.cpp -o "$O/epoch.o"
    ls mb/library/*.c lz/lib/lz4.c mb/3rdparty/everest/library/everest.c mb/3rdparty/everest/library/x25519.c mb/3rdparty/everest/library/Hacl_Curve25519_joined.c mb/3rdparty/p256-m/p256-m_driver_entrypoints.c mb/3rdparty/p256-m/p256-m/p256-m.c \
      | xargs -P "$JOBS" -n 1 bash -c 'compila "$0"'
    wait $P1
    "$TC/clang++" --target="$T" -shared -static-libstdc++ -Wl,--gc-sections -Wl,--exclude-libs,ALL -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384 -Wl,-soname,libnvovpn.so -Wl,--no-undefined -s -o "$B/libnvovpn.so" "$O"/*.o -llog
    echo "$MARCA" > "$B/marca"
  fi
  mkdir -p "$OUT/$a"; cp "$B/libnvovpn.so" "$OUT/$a/"
done
mkdir -p "$CACHE/licencas" "$OUT/licencas"
if [ -d ov ]; then cp ov/LICENSES/MPL-2.0.txt "$CACHE/licencas/openvpn3-MPL-2.0.txt"; cp asio/asio/LICENSE_1_0.txt "$CACHE/licencas/asio-BSL-1.0.txt"; cp lz/lib/LICENSE "$CACHE/licencas/lz4.txt"; echo "OpenVPN 3 core $OV: https://github.com/OpenVPN/openvpn3 (unchanged)" > "$CACHE/licencas/openvpn3-SOURCE.txt"; fi
cp "$CACHE"/licencas/* "$OUT/licencas/"
