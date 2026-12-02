#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# scripts/build_linux.sh — build the fully static Linux pli inside
# docker/Dockerfile.linux-build. The container has musl-dev (static musl link)
# and mingw-w64 headers, so CMake also generates the Linux and Windows
# cross-target platform blobs embedded in the binary (ADR-395, ADR-397).
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
PREFIX=${PLI_DEPS_PREFIX:-/opt/pli-deps}
BUILD_DIR=${BUILD_DIR:-build/linux}
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 4)}

# Fetch the pinned static LLVM once; fetch_llvm_static.sh caches the tarball.
if [ ! -x "$PREFIX/bin/clang" ]; then
  sh scripts/fetch_llvm_static.sh --prefix "$PREFIX"
fi

# Configure against the hermetic toolchain. On Linux CMake selects the
# static-musl target and embeds every platform blob whose headers it finds.
cmake -G Ninja -S . -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE=Release \
  -DPLI_LLVM_STATIC_PREFIX="$PREFIX" \
  -DCMAKE_C_COMPILER="$PREFIX/bin/clang" \
  -DCMAKE_CXX_COMPILER="$PREFIX/bin/clang++"
cmake --build "$BUILD_DIR" -j"$JOBS"
