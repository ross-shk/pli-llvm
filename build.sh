#!/bin/sh
# build.sh — thin wrapper around the CMake/Ninja build (Linux / macOS).
# Usage: ./build.sh          # configure + build
#        ./build.sh run      # build and show version
#        ./build.sh clean    # remove build dir
#        ./build.sh test     # build and run tests
#
set -eu

ACTION=${1:-build}
BUILD_DIR="build/cmake"
LLVM_PREFIX="${PLI_LLVM_STATIC_PREFIX:-$HOME/pli-deps}"
MINGW_PREFIX="${PLI_MINGW_PREFIX:-$HOME/pli-mingw}"
PLI_EXE="$BUILD_DIR/pli"

need_cmd() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "build.sh: required command not found: $1" >&2
    exit 1
  }
}

need_cmd cmake
need_cmd ninja
need_cmd python3

shasum_of() {
  if command -v sha256sum >/dev/null 2>&1; then
    sha256sum "$1" 2>/dev/null | awk '{print $1}'
  else
    shasum -a 256 "$1" 2>/dev/null | awk '{print $1}'
  fi
}

ensure_mingw_headers() {
  # Respect an explicit caller-supplied header dir.
  if [ -n "${PLI_WINDOWS_MINGW_INCLUDE_DIR:-}" ] && [ -f "$PLI_WINDOWS_MINGW_INCLUDE_DIR/stdio.h" ]; then
    export PLI_WINDOWS_MINGW_INCLUDE_DIR
    return 0
  fi

  # Probe whether clang already finds stdio.h for Windows without extra flags.
  probe_dir="${TMPDIR:-/tmp}/pli-mingw-probe.$$"
  mkdir -p "$probe_dir"
  printf '#include <stdio.h>\nint main(void){return 0;}\n' > "$probe_dir/p.c"
  if "$LLVM_PREFIX/bin/clang" -target x86_64-pc-windows-gnu -c "$probe_dir/p.c" -o "$probe_dir/p.o" 2>/dev/null; then
    rm -rf "$probe_dir"
    return 0
  fi
  rm -rf "$probe_dir"

  # Fetch the pinned llvm-mingw headers into a persistent prefix outside build/.
  MINGW_INCLUDE="$MINGW_PREFIX/generic-w64-mingw32/include"
  if [ ! -f "$MINGW_INCLUDE/stdio.h" ]; then
    need_cmd curl
    pins="$(dirname "$0")/scripts/llvm_static.pins"
    ver=$(awk -F= '/^LLVM_MINGW_VER=/{print $2; exit}' "$pins")
    sha=$(awk -F= '/^LLVM_MINGW_SHA256=/{print $2; exit}' "$pins")
    top="llvm-mingw-${ver}-ucrt-ubuntu-22.04-x86_64"
    archive="${top}.tar.xz"
    cache_dir="${XDG_CACHE_HOME:-$HOME/.cache}/pli-deps"
    mkdir -p "$cache_dir" "$MINGW_PREFIX"

    got=$(shasum_of "$cache_dir/$archive")
    if [ ! -f "$cache_dir/$archive" ] || [ "$got" != "$sha" ]; then
      echo "build.sh: downloading $top headers"
      curl -fLsS --retry 3 -o "$cache_dir/$archive" \
        "https://github.com/mstorsjo/llvm-mingw/releases/download/${ver}/${archive}"
    fi
    got=$(shasum_of "$cache_dir/$archive")
    [ "$got" = "$sha" ] || {
      echo "build.sh: sha256 mismatch for $archive" >&2
      rm -f "$cache_dir/$archive"
      exit 1
    }
    tar -xJf "$cache_dir/$archive" -C "$MINGW_PREFIX" --strip-components=1 \
      "${top}/generic-w64-mingw32/include"
  fi
  test -f "$MINGW_INCLUDE/stdio.h"
  PLI_WINDOWS_MINGW_INCLUDE_DIR="$MINGW_INCLUDE"
  export PLI_WINDOWS_MINGW_INCLUDE_DIR
}

configure() {
  # Fetch the pinned static LLVM stash if the prefix is empty.
  if [ ! -f "$LLVM_PREFIX/bin/clang" ] && [ ! -f "$LLVM_PREFIX/bin/clang++" ]; then
    echo "build.sh: fetching pinned static LLVM into $LLVM_PREFIX"
    sh "$(dirname "$0")/scripts/fetch_llvm_static.sh" --prefix "$LLVM_PREFIX"
  fi

  # Fetch pinned llvm-mingw headers when the host cannot already compile for Windows.
  ensure_mingw_headers

  cmake -S . -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}" \
    -DCMAKE_C_COMPILER="$LLVM_PREFIX/bin/clang" \
    -DCMAKE_CXX_COMPILER="$LLVM_PREFIX/bin/clang++" \
    -DPLI_LLVM_STATIC_PREFIX="$LLVM_PREFIX" \
    "-DPLI_WINDOWS_MINGW_INCLUDE_DIR=${PLI_WINDOWS_MINGW_INCLUDE_DIR:-}"
}

case "$ACTION" in
  build)
    configure
    cmake --build "$BUILD_DIR" -j
    ;;
  run)
    configure
    cmake --build "$BUILD_DIR" -j
    "$PLI_EXE" --version
    ;;
  clean)
    if [ -d "$BUILD_DIR" ]; then
      cmake --build "$BUILD_DIR" --target clean 2>/dev/null || true
      rm -rf "$BUILD_DIR"
    fi
    ;;
  test)
    configure
    cmake --build "$BUILD_DIR" -j
    ctest --test-dir "$BUILD_DIR"
    ;;
  *)
    echo "build.sh: unknown action: $ACTION. Use: build, run, clean, test" >&2
    exit 1
    ;;
esac
