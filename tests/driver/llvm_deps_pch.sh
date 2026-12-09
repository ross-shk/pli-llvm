#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/llvm_deps_pch.sh — Windows ARM64 LLVM builds must disable PCH
# through CMake's supported switch; LLVM_ENABLE_PCH/CLANG_ENABLE_PCH are unused
# by LLVM 23 and leave the MSVC C1001 failure in clangSerialization active.
set -u
ROOT=${ROOT:-.}
SCRIPT="$ROOT/scripts/build_llvm_static.sh"
WORKFLOW="$ROOT/.github/workflows/llvm-deps.yml"
ok=1
fail() { echo "FAIL: $1"; ok=0; }

# The build script owns the workaround so manual and CI builds behave alike.
grep -Fq 'VSCMD_ARG_TGT_ARCH' "$SCRIPT" \
  || fail "build_llvm_static.sh does not detect the MSVC ARM64 target"
grep -Fq 'LLVM_ENABLE_PCH_OFF=1' "$SCRIPT" \
  || fail "build_llvm_static.sh does not enable its ARM64 PCH workaround"
grep -Fq -- '-DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON' "$SCRIPT" \
  || fail "build_llvm_static.sh does not disable precompiled headers through CMake"
if grep -Eq 'LLVM_ENABLE_PCH_OFF|CMAKE_DISABLE_PRECOMPILE_HEADERS' "$WORKFLOW"; then
  fail "llvm-deps.yml duplicates the build script's PCH workaround"
fi

# LLVM 23 ignores the old project-specific switches on every entry point.
for file in "$SCRIPT" "$WORKFLOW"; do
  if grep -Eq -- '-D(LLVM|CLANG)_ENABLE_PCH=OFF' "$file"; then
    fail "$file uses obsolete LLVM-specific PCH flags"
  fi
done

if [ "$ok" -eq 1 ]; then
  echo "PASS llvm_deps_pch"
  exit 0
fi
exit 1
