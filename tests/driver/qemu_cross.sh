#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/qemu_cross.sh — QEMU user-mode cross-compile testing across all
# runtime-supported platforms:
#   - -emit-llvm triple preservation for every supported triple (always)
#   - link + run for Linux triples: natively for host arch, under qemu-<arch>-static
#     for cross arches when QEMU + target runtime bitcode are available;
#     graceful SKIP otherwise (missing toolchain or runtime bitcode).
#   - Windows/macOS triples: -emit-llvm only (cannot execute under QEMU on Linux CI)
set -u
PLI=${PLI:-./build/cmake/pli}
OUT=tests/driver/out/qemu_cross
mkdir -p tests/driver/out "$OUT"
ok=1

# Host OS: only a Linux host can run a same-arch Linux ELF natively. On
# macOS arm64 the arch matches but the OS does not, so QEMU is still needed.
case "$(uname -s)" in
  Linux*) HOST_OS="linux" ;;
  Darwin*) HOST_OS="darwin" ;;
  *) HOST_OS="other" ;;
esac

cat > "$OUT.pli" <<'EOF'
  qemu_cross: proc options(main);
     put skip list('PASS qemu_cross');
  end qemu_cross;
EOF

# Host arch (must match CMakeLists.txt default musl triple arch).
case "$(uname -m)" in
  x86_64|AMD64) HOST_ARCH="x86_64" ;;
  aarch64|arm64) HOST_ARCH="aarch64" ;;
  *) HOST_ARCH="" ;;
esac

# QEMU static binary per arch; empty = native (Linux host arch, no QEMU needed).
qemu_for_arch() {
  arch=$1
  [ "$HOST_OS" = "linux" ] && [ "$arch" = "$HOST_ARCH" ] && { echo ""; return; }
  case "$arch" in
    x86_64) echo "qemu-x86_64-static" ;;
    aarch64) echo "qemu-aarch64-static" ;;
    arm) echo "qemu-arm-static" ;;
    riscv64) echo "qemu-riscv64-static" ;;
    *) echo "" ;;
  esac
}

# OS family from a triple: linux, windows, darwin, or other.
os_of() {
  case "$1" in
    *linux*) echo "linux" ;;
    *windows*|*pc-windows*) echo "windows" ;;
    *apple*|*darwin*|*macosx*) echo "darwin" ;;
    *) echo "other" ;;
  esac
}

# Test one triple: emit-llvm (always) then link+run for Linux triples only.
test_triple() {
  triple=$1
  qemu=$2
  safe=$(echo "$triple" | sed 's/[.-]/_/g')
  base="$OUT.$safe"

  # --- 1. -emit-llvm: triple preserved in IR (blob-independent) -----------
  $PLI --triple "$triple" "$OUT.pli" --emit-llvm -o "$base.ll" \
    || { echo "FAIL: $triple -emit-llvm"; ok=0; return; }
  grep -q "target triple = \"$triple\"" "$base.ll" \
    || { echo "FAIL: $triple triple not preserved in IR"; ok=0; return; }

  # --- 2. link + run (Linux triples only) ---------------------------------
  os=$(os_of "$triple")
  if [ "$os" != "linux" ]; then
    echo "SKIP: $triple link+run (non-Linux, cannot execute under QEMU on Linux CI)"
    return
  fi

  if [ -z "$qemu" ]; then
    # Native: host arch, no emulation needed.
    $PLI --triple "$triple" "$OUT.pli" -o "$base" \
      || { echo "FAIL: $triple link"; ok=0; return; }
    out=$("$base" 2>/dev/null | tr -d '\r')
    [ "$out" = "PASS qemu_cross" ] \
      || { echo "FAIL: $triple run (got '$out')"; ok=0; return; }
  else
    # Cross: QEMU user-mode. Link needs embedded target runtime bitcode;
    # SKIP when not embedded (target headers unavailable on this host).
    if ! command -v "$qemu" >/dev/null 2>&1; then
      echo "SKIP: $qemu not installed — cannot run $triple under QEMU"
      return
    fi
    if ! $PLI --triple "$triple" "$OUT.pli" -o "$base" 2>"$base.link.err"; then
      if grep -qi "no embedded" "$base.link.err"; then
        echo "SKIP: $triple link (no embedded platform runtime bitcode)"
        return
      fi
      echo "FAIL: $triple link (unexpected error)"
      cat "$base.link.err"
      ok=0
      return
    fi
    qemu_out=$("$qemu" "$base" 2>/dev/null | tr -d '\r')
    [ "$qemu_out" = "PASS qemu_cross" ] \
      || { echo "FAIL: $triple qemu run (got '$qemu_out')"; ok=0; return; }
  fi
}

# --- triples to test -------------------------------------------------------
# Linux musl + gnu (runtime-supported arches): link+run when runtime bitcode
# embedded; x86_64/aarch64 are host-capable, arm/riscv64 are QEMU-only cross.
test_triple "x86_64-unknown-linux-musl" "$(qemu_for_arch x86_64)"
test_triple "aarch64-unknown-linux-musl" "$(qemu_for_arch aarch64)"
test_triple "arm-unknown-linux-musl" "$(qemu_for_arch arm)"
test_triple "riscv64-unknown-linux-musl" "$(qemu_for_arch riscv64)"

test_triple "x86_64-unknown-linux-gnu" "$(qemu_for_arch x86_64)"
test_triple "aarch64-unknown-linux-gnu" "$(qemu_for_arch aarch64)"
test_triple "arm-unknown-linux-gnu" "$(qemu_for_arch arm)"
test_triple "riscv64-unknown-linux-gnu" "$(qemu_for_arch riscv64)"

# Windows gnu (runtime-supported arches): emit-llvm only, no QEMU execution.
test_triple "x86_64-pc-windows-gnu" "$(qemu_for_arch x86_64)"
test_triple "aarch64-pc-windows-gnu" "$(qemu_for_arch aarch64)"

# macOS (runtime-supported arch): emit-llvm only, no QEMU execution.
test_triple "arm64-apple-macosx15.0" "$(qemu_for_arch aarch64)"

[ "$ok" = 1 ] && echo "PASS qemu_cross"
exit $([ "$ok" = 1 ] && echo 0 || echo 1)
