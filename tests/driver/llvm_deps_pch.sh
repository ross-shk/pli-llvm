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

# Keep the ARM64 workaround on CMake's supported PCH control in both entry points.
for file in "$SCRIPT" "$WORKFLOW"; do
  grep -Fq -- '-DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON' "$file" \
    || fail "$file does not disable precompiled headers through CMake"
  if grep -Eq -- '-D(LLVM|CLANG)_ENABLE_PCH=OFF' "$file"; then
    fail "$file uses obsolete LLVM-specific PCH flags"
  fi
done

if [ "$ok" -eq 1 ]; then
  echo "PASS llvm_deps_pch"
  exit 0
fi
exit 1
