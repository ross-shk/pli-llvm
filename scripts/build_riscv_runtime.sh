#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# scripts/build_riscv_runtime.sh — build the RISC-V (riscv64-unknown-linux-gnu)
# platform runtime bitcode on a Linux host with RISC-V toolchain.
#
# Prerequisites (install on the build host):
#   sudo apt-get install clang lld llvm riscv64-linux-gnu-gcc \
#                        riscv64-linux-gnu-libc6-dev
#
# Usage:
#   ./scripts/build_riscv_runtime.sh [llvm-bindir]
#
# Output:
#   runtime/platform/posix/vendored/riscv64-unknown-linux-gnu/pli_rtplat.bc
set -eu

LLVM_BINDIR="${1:-/usr/bin}"
CLANG="${LLVM_BINDIR}/clang"
LLVM_LINK="${LLVM_BINDIR}/llvm-link"
RISCV_TRIPLE="riscv64-unknown-linux-gnu"

OUTDIR="runtime/platform/posix/vendored/${RISCV_TRIPLE}"
STAGEDIR="$(mktemp -d)"
trap 'rm -rf "$STAGEDIR"' EXIT

mkdir -p "$OUTDIR"

echo "building RISC-V platform runtime bitcode ..."

# --- portable platform TU (rt_plat.c) ---
"$CLANG" -target "$RISCV_TRIPLE" -emit-llvm -c "runtime/platform/posix/rt_plat.c" \
    -DPLI_LLVM_VERSION="23.1.3" \
    -I"runtime" -O2 -ffunction-sections -fdata-sections -fPIC \
    -o "$STAGEDIR/rt_plat.bc"

# --- RISC-V fiber context switch assembly (rt_fiber_asm.c) ---
"$CLANG" -target "$RISCV_TRIPLE" -emit-llvm -c "runtime/platform/posix/riscv64/rt_fiber_asm.c" \
    -DPLI_LLVM_VERSION="23.1.3" \
    -I"runtime" -O2 -ffunction-sections -fdata-sections -fPIC \
    -o "$STAGEDIR/rt_fiber_asm.bc"

# --- link into single platform blob ---
"$LLVM_LINK" "$STAGEDIR/rt_plat.bc" "$STAGEDIR/rt_fiber_asm.bc" \
    -o "$OUTDIR/pli_rtplat.bc"

echo "done: $OUTDIR/pli_rtplat.bc"
