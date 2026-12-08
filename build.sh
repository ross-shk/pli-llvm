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

configure() {
  # Fetch the pinned static LLVM stash if the prefix is empty.
  if [ ! -f "$LLVM_PREFIX/bin/clang" ] && [ ! -f "$LLVM_PREFIX/bin/clang++" ]; then
    echo "build.sh: fetching pinned static LLVM into $LLVM_PREFIX"
    sh "$(dirname "$0")/scripts/fetch_llvm_static.sh" --prefix "$LLVM_PREFIX"
  fi

  cmake -S . -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_C_COMPILER="$LLVM_PREFIX/bin/clang" \
    -DCMAKE_CXX_COMPILER="$LLVM_PREFIX/bin/clang++" \
    -DPLI_LLVM_STATIC_PREFIX="$LLVM_PREFIX"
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
