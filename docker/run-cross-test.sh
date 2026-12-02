#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# docker/run-cross-test.sh — agent entry point for Linux/Windows testing from
# macOS or Windows. Linux tests run against a prebuilt static-musl pli binary
# (built in docker/Dockerfile.linux-build with PLI_LLVM_STATIC_PREFIX; TinyCore
# has no LLVM >= 23 tcz). Wine runs Windows .exe files headless.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
LINUX_IMG=${LINUX_IMG:-pli-linux-test}
WINE_IMG=${WINE_IMG:-pli-wine-test}
QEMU_IMG=${QEMU_IMG:-pli-qemu-test}
BUILD_IMG=${BUILD_IMG:-pli-linux-build}
# PLATFORM="--platform linux/amd64" forces x86_64 emulation on ARM Macs.
PLATFORM=${PLATFORM:-}
# Host path to the pli binary under test; build/linux/pli for the Linux build.
PLI_BIN=${PLI_BIN:-${PLI:-$ROOT/build/cmake/pli}}

usage() {
  echo "usage: $(basename "$0") build|linux-build|linux-native [test-group]|wine-run <prog.exe>|qemu-cross|smoke-cross"
  exit 2
}

# Translate a host path under the repo into its /work path inside a container.
pli_rel() {
  case "$PLI_BIN" in
    "$ROOT"/*) echo "/work/${PLI_BIN#"$ROOT/"}" ;;
    *) echo "$PLI_BIN" ;;
  esac
}

cmd_build() {
  # Build both test images (run once; rebuild after Dockerfile edits).
  # TinyCore image is a test-runner only — pli itself is built on a Debian host
  # (scripts/fetch_llvm_static.sh + PLI_LLVM_STATIC_PREFIX) and mounted in.
  docker build -f "$ROOT/docker/Dockerfile.linux-test" -t "$LINUX_IMG" "$ROOT/docker"
  docker build -f "$ROOT/docker/Dockerfile.wine-test" -t "$WINE_IMG" "$ROOT/docker"
}

cmd_linux_build() {
  # Build the static-musl Linux pli + Linux/Windows platform blobs. The LLVM
  # prefix and download cache persist on the host so rebuilds are fast.
  docker build -f "$ROOT/docker/Dockerfile.linux-build" -t "$BUILD_IMG" "$ROOT/docker"
  DEPS=${PLI_DEPS_PREFIX:-$HOME/pli-deps-linux}
  CACHE=${PLI_DEPS_CACHE:-$HOME/.cache/pli-deps-linux}
  mkdir -p "$DEPS" "$CACHE"
  docker run --rm $PLATFORM \
    -v "$ROOT:/work" \
    -v "$DEPS:/opt/pli-deps" \
    -v "$CACHE:/root/.cache" \
    -w /work "$BUILD_IMG" sh /work/scripts/build_linux.sh
}

cmd_linux_native() {
  # Smoke-test a prebuilt static-musl pli binary mounted at /work/<path>.
  # TinyCore has no CMake/ctest — this only compiles + runs hello.pli.
  # Run the full suite on the host: ctest --test-dir build/cmake -j
  [ -f "$PLI_BIN" ] || { echo "run-cross-test.sh: $PLI_BIN not found — build pli first (linux-build)" >&2; exit 1; }
  docker run --rm $PLATFORM -v "$ROOT:/work" -w /work "$LINUX_IMG" \
    sh -c "$(pli_rel) tests/core/hello.pli -o /tmp/hello && /tmp/hello"
}

cmd_wine_run() {
  # Run a Windows .exe produced by pli under headless Wine.
  [ $# -ge 1 ] || usage
  EXE=$1
  docker run --rm $PLATFORM -v "$ROOT:/work" -w /work "$WINE_IMG" wine64 "$EXE"
}

cmd_qemu_cross() {
  # QEMU user-mode cross-compile test: build the Alpine + qemu-user-static
  # image, then run tests/driver/qemu_cross.sh against the selected pli.
  docker build -f "$ROOT/docker/Dockerfile.qemu-test" -t "$QEMU_IMG" "$ROOT/docker"
  [ -f "$PLI_BIN" ] || { echo "run-cross-test.sh: $PLI_BIN not found — build pli first (linux-build)" >&2; exit 1; }
  docker run --rm $PLATFORM -v "$ROOT:/work" -w /work -e PLI="$(pli_rel)" "$QEMU_IMG" \
    sh /work/tests/driver/qemu_cross.sh
}

cmd_smoke_cross() {
  # Full examples/smoke_test.pli cross-compile + run. Linux runs natively and
  # under QEMU in the Linux build image; Windows .exe execution needs wine-run.
  [ -f "$PLI_BIN" ] || { echo "run-cross-test.sh: $PLI_BIN not found — build pli first (linux-build)" >&2; exit 1; }
  docker run --rm $PLATFORM -v "$ROOT:/work" -w /work \
    -e PLI="$(pli_rel)" -e CLANG=/opt/pli-deps/bin/clang "$BUILD_IMG" \
    sh /work/tests/driver/cross_smoke.sh
}

case ${1:-} in
  build) shift; cmd_build "$@" ;;
  linux-build) shift; cmd_linux_build "$@" ;;
  linux-native) shift; cmd_linux_native "$@" ;;
  wine-run) shift; cmd_wine_run "$@" ;;
  qemu-cross) shift; cmd_qemu_cross "$@" ;;
  smoke-cross) shift; cmd_smoke_cross "$@" ;;
  *) usage ;;
esac
