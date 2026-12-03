#!/bin/bash
# Build a PortMaster package for one OpenMinotaur standalone game on SDL2.
#
#   packaging/portmaster/build.sh [game]      (default: gridrunner)
#
# Run it on the target architecture (an aarch64 Linux machine, chroot or
# container) with a C++17 compiler, CMake 3.20+, Python 3 and SDL2 (2.24+)
# development files. Build on an old distribution so the binary runs on old
# firmware: the glibc version of the build machine is the minimum on device.
# For example, from the repository root:
#
#   docker run --rm -it --platform linux/arm64 -v "$PWD":/src -w /src debian:bullseye bash
#   apt update && apt install -y build-essential python3-pip libsdl2-dev zip
#   pip3 install cmake && packaging/portmaster/build.sh
#
# Extra CMake arguments can be passed in CMAKE_ARGS (e.g. SDL2_INCLUDE_DIR and
# SDL2_LIBRARY when SDL2 has no CMake or pkg-config files).
#
# Output: dist/portmaster/<game>.zip, laid out as a PortMaster port.
set -euo pipefail

GAME=${1:-gridrunner}
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
ARCH=$(uname -m)
BUILD=${BUILD_DIR:-$ROOT/build/portmaster-$GAME-$ARCH}
OUT=${OUT_DIR:-$ROOT/dist/portmaster}
STAGE="$OUT/stage-$GAME"

cmake -S "$ROOT" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DMINO_STANDALONE_GAME="$GAME" \
  -DMINO_SDL2=ON \
  -DBUILD_TESTING=OFF \
  -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" \
  ${CMAKE_ARGS:-}
cmake --build "$BUILD" --target "$GAME" -j"$(nproc)"

rm -rf "$STAGE"
mkdir -p "$STAGE/$GAME/licenses"
install -m 755 "$BUILD/$GAME" "$STAGE/$GAME/$GAME.$ARCH"
strip "$STAGE/$GAME/$GAME.$ARCH" || true
cp "$HERE/port.json" "$HERE/README.md" "$STAGE/$GAME/"
cp "$ROOT/LICENSE.txt" "$ROOT/THIRD-PARTY-NOTICES.txt" "$STAGE/$GAME/licenses/"
cp "$ROOT"/LICENSES/*.txt "$STAGE/$GAME/licenses/"
case "$GAME" in
  gridrunner) LAUNCHER="Gridrunner.sh" ;;
  *) echo "No launcher script for $GAME yet; add packaging/portmaster/<Title>.sh" >&2; exit 1 ;;
esac
install -m 755 "$HERE/$LAUNCHER" "$STAGE/$LAUNCHER"

mkdir -p "$OUT"
rm -f "$OUT/$GAME.zip"
(cd "$STAGE" && zip -qr "$OUT/$GAME.zip" .)
echo "Wrote $OUT/$GAME.zip"
