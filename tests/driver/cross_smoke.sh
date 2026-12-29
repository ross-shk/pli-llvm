#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/cross_smoke.sh — cross-compile examples/smoke_test.pli for every
# supported triple and run it where this host can: native Linux, qemu-<arch>-
# static, or wine64. A triple whose platform blob is not embedded (or whose
# target backend is not compiled into this LLVM) SKIPs, so the test stays green
# on hosts that only embed the host blob (ADR-397).
set -u
PLI=${PLI:-./build/cmake/pli}
CLANG=${CLANG:-clang}
if [ -z "${READOBJ:-}" ]; then
  if command -v llvm-readobj >/dev/null 2>&1; then
    READOBJ=llvm-readobj
  else
    READOBJ=$(dirname "$(command -v "$CLANG" 2>/dev/null || echo clang)")/llvm-readobj
  fi
fi
SRC=examples/smoke_test.pli
OUT=tests/driver/out/cross_smoke
RUN="$OUT/run"
mkdir -p "$OUT" "$RUN"
ok=1

# Host arch and the QEMU user-mode binary for a cross arch (empty = native).
# Only Linux can execute the ELF smoke binaries natively; on Windows/macOS the
# same arch still needs QEMU (or is skipped).
host_arch() {
  [ "$(uname -s)" = "Linux" ] || { echo unknown; return; }
  case "$(uname -m)" in
    x86_64|AMD64) echo x86_64 ;;
    aarch64|arm64) echo aarch64 ;;
    *) echo unknown ;;
  esac
}
qemu_for() {
  case "$1" in
    x86_64) echo qemu-x86_64-static ;;
    aarch64) echo qemu-aarch64-static ;;
    riscv64) echo qemu-riscv64-static ;;
    *) echo "" ;;
  esac
}
have() { command -v "$1" >/dev/null 2>&1; }

# Run a smoke binary from the scratch dir and look for its final PASS line.
run_smoke() {
  runner=$1
  bin=$2
  bin=$(CDPATH= cd -- "$(dirname "$bin")" && pwd)/$(basename "$bin")
  if [ -n "$runner" ]; then
    out=$(cd "$RUN" && "$runner" "$bin" 2>/dev/null | tr -d '\r')
  else
    out=$(cd "$RUN" && "$bin" 2>/dev/null | tr -d '\r')
  fi
  echo "$out" | grep -q "PASS smoke test"
}

# Link one target; SKIP when its platform blob is absent from this build.
link_target() {
  triple=$1
  bin=$2
  rm -f "$bin"
  if ! $PLI --triple "$triple" "$SRC" -o "$bin" 2>"$bin.err"; then
    if grep -qi "no embedded" "$bin.err"; then
      echo "SKIP: $triple link (no embedded platform runtime)"
      return
    fi
    if grep -qi "no target\|cannot find target" "$bin.err"; then
      echo "SKIP: $triple link (target backend not in this LLVM build)"
      return
    fi
    echo "FAIL: $triple link"
    cat "$bin.err"
    ok=0
    return
  fi
  echo "PASS: $triple link"
}

# ELF triples: link, check the object arch, run natively or under QEMU.
check_linux() {
  triple=$1
  arch=$2
  bin="$OUT/smoke_$arch"
  link_target "$triple" "$bin"
  [ -f "$bin" ] || return
  if have "$READOBJ"; then
    hdr=$("$READOBJ" --file-headers "$bin" 2>/dev/null)
    echo "$hdr" | grep -qi "Format: elf" \
      || { echo "FAIL: $triple not ELF"; ok=0; return; }
    echo "$hdr" | grep -q "Arch: $arch" \
      || { echo "FAIL: $triple wrong arch (expected $arch)"; ok=0; return; }
  fi
  runner=""
  if [ "$arch" != "$(host_arch)" ]; then
    q=$(qemu_for "$arch")
    if [ -z "$q" ] || ! have "$q"; then
      echo "SKIP: $triple run (no ${q:-QEMU} for $arch)"
      return
    fi
    runner=$q
  fi
  if run_smoke "$runner" "$bin"; then
    echo "PASS: $triple run"
  else
    echo "FAIL: $triple run"
    ok=0
  fi
}

# COFF triples: link, then run under Wine when available.
check_windows() {
  triple=$1
  arch=$2
  bin="$OUT/smoke_${arch}.exe"
  link_target "$triple" "$bin"
  [ -f "$bin" ] || return
  if have "$READOBJ"; then
    hdr=$("$READOBJ" --file-headers "$bin" 2>/dev/null)
    echo "$hdr" | grep -qi "Format: COFF" \
      || { echo "FAIL: $triple not COFF"; ok=0; return; }
    echo "$hdr" | grep -q "Arch: $arch" \
      || { echo "FAIL: $triple wrong arch (expected $arch)"; ok=0; return; }
  fi
  if have wine64; then
    if run_smoke wine64 "$bin"; then
      echo "PASS: $triple run"
    else
      echo "FAIL: $triple run"
      ok=0
    fi
  else
    echo "SKIP: $triple run (wine64 not installed)"
  fi
}

# Darwin: emit-llvm is blob-independent; link/run only when the blob is vendored.
check_macos() {
  triple=arm64-apple-macosx15.0
  ll="$OUT/smoke_macos.ll"
  if ! $PLI --triple "$triple" "$SRC" --emit-llvm -o "$ll"; then
    echo "FAIL: $triple -emit-llvm"
    ok=0
    return
  fi
  grep -q "target triple = \"$triple\"" "$ll" \
    || { echo "FAIL: $triple triple not preserved in IR"; ok=0; }
  if [ ! -e platform/darwin-runtime/arm64/pli_rtplat.bc ]; then
    echo "SKIP: $triple link (no vendored Darwin blob)"
    return
  fi
  bin="$OUT/smoke_macos"
  link_target "$triple" "$bin"
  [ -f "$bin" ] || return
  if have "$READOBJ"; then
    "$READOBJ" --file-headers "$bin" 2>/dev/null | grep -qi "Format: Mach-O" \
      || { echo "FAIL: $triple not Mach-O"; ok=0; return; }
  fi
  if [ "$(uname -s)" = "Darwin" ]; then
    if run_smoke "" "$bin"; then
      echo "PASS: $triple run"
    else
      echo "FAIL: $triple run"
      ok=0
    fi
  else
    echo "SKIP: $triple run (not a Darwin host)"
  fi
}

check_linux x86_64-unknown-linux-gnu x86_64
check_linux aarch64-unknown-linux-gnu aarch64
check_linux riscv64-unknown-linux-gnu riscv64
check_windows x86_64-pc-windows-gnu x86_64
check_windows aarch64-pc-windows-gnu aarch64
check_macos

[ "$ok" = 1 ] && echo "PASS cross_smoke"
exit $([ "$ok" = 1 ] && echo 0 || echo 1)
