#!/bin/bash
# Build PortMaster packages for OpenMinotaur's standalone games on SDL2.
#
#   packaging/portmaster/build.sh [game ...]   (default: every game in games.txt)
#
# Run it on the target architecture (an aarch64 Linux machine, chroot or
# container) with a C++17 compiler, CMake 3.20+, Python 3, zip and SDL2 (2.24+)
# development files. Build on an old distribution so the binaries run on old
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
# Output: dist/portmaster/<game>.zip for each game, laid out as a PortMaster
# port: "<Title>.sh" plus a <game>/ folder.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
ARCH=$(uname -m)
BUILD=${BUILD_DIR:-$ROOT/build/portmaster-$ARCH}
OUT=${OUT_DIR:-$ROOT/dist/portmaster}

declare -A TITLES=()
ALL=()
while IFS='|' read -r id title; do
  [[ -z "$id" || "$id" == \#* ]] && continue
  TITLES[$id]=$title
  ALL+=("$id")
done < "$HERE/games.txt"

GAMES=("$@")
[ ${#GAMES[@]} -eq 0 ] && GAMES=("${ALL[@]}")
for game in "${GAMES[@]}"; do
  [ -n "${TITLES[$game]:-}" ] || { echo "Unknown game '$game' (see games.txt)" >&2; exit 1; }
done

# One build tree for all games shares the engine and core libraries.
cmake -S "$ROOT" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DMINO_STANDALONE_GAME=all \
  -DMINO_SDL2=ON \
  -DBUILD_TESTING=OFF \
  -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" \
  ${CMAKE_ARGS:-}
cmake --build "$BUILD" --target "${GAMES[@]}" -j"$(nproc)"

mkdir -p "$OUT"
for game in "${GAMES[@]}"; do
  title=${TITLES[$game]}
  stage="$OUT/stage/$game"
  rm -rf "$stage"
  mkdir -p "$stage/$game/licenses"

  install -m 755 "$BUILD/$game" "$stage/$game/$game.$ARCH"
  strip "$stage/$game/$game.$ARCH" || true
  cp "$HERE/README.md" "$stage/$game/"
  cp "$ROOT/LICENSE.txt" "$ROOT/THIRD-PARTY-NOTICES.txt" "$stage/$game/licenses/"
  cp "$ROOT"/LICENSES/*.txt "$stage/$game/licenses/"

  sed -e "s|@GAME@|$game|g" -e "s|@TITLE@|$title|g" "$HERE/launcher.sh.in" > "$stage/$title.sh"
  chmod 755 "$stage/$title.sh"

  cat > "$stage/$game/port.json" <<EOF
{
    "version": 3,
    "name": "$game.zip",
    "items": [
        "$title.sh",
        "$game"
    ],
    "items_opt": [],
    "attr": {
        "title": "$title (OpenMinotaur)",
        "porter": [],
        "desc": "$title from Llamasoft's iOS catalogue, reconstructed as native C++ by the OpenMinotaur project. Original game and assets copyright Llamasoft Ltd.",
        "inst": "Ready to run. No extra files needed.",
        "genres": ["arcade"],
        "image": {},
        "rtr": true,
        "exp": false,
        "runtime": null,
        "reqs": [],
        "arch": ["$ARCH"]
    }
}
EOF

  rm -f "$OUT/$game.zip"
  (cd "$stage" && zip -qr "$OUT/$game.zip" .)
  echo "Wrote $OUT/$game.zip"
done
rm -rf "$OUT/stage"
