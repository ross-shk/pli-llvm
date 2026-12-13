#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/llvm_deps_msvc_o1.sh — confine the MSVC ARM64 optimizer
# workaround to ASTWriterDecl.cpp and wire it into the dependency build.
set -u
ROOT=${ROOT:-.}
HELPER="$ROOT/scripts/patch_llvm_msvc_arm64.py"
SCRIPT="$ROOT/scripts/build_llvm_static.sh"
WORKFLOW="$ROOT/.github/workflows/llvm-deps.yml"
ok=1
fail() { echo "FAIL: $1"; ok=0; }
PYTHON=${PYTHON:-}
if [ -z "$PYTHON" ]; then
  if command -v python3 >/dev/null 2>&1; then
    PYTHON=python3
  else
    PYTHON=python
  fi
fi

# Exercise the patcher against the upstream CMake shape, including idempotence.
TMP=${TMPDIR:-/tmp}/pli-msvc-o1-test-$$
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
FIXTURE="$TMP/CMakeLists.txt"
printf '%s\n' 'set(LLVM_LINK_COMPONENTS Support)' '' \
  'add_clang_library(clangSerialization' '  ASTWriterDecl.cpp' '  )' > "$FIXTURE"
if [ ! -f "$HELPER" ]; then
  fail "MSVC ARM64 source patcher is missing"
elif ! "$PYTHON" "$HELPER" "$FIXTURE"; then
  fail "MSVC ARM64 source patcher rejected the upstream CMake shape"
else
  grep -Fq 'set_source_files_properties(ASTWriterDecl.cpp PROPERTIES COMPILE_OPTIONS /O1)' "$FIXTURE" \
    || fail "ASTWriterDecl.cpp does not override Release /O2 with /O1"
  "$PYTHON" "$HELPER" "$FIXTURE" || fail "MSVC ARM64 source patcher is not idempotent"
  [ "$(grep -Fc 'set_source_files_properties(ASTWriterDecl.cpp' "$FIXTURE")" -eq 1 ] \
    || fail "MSVC ARM64 source patch was inserted more than once"
fi

# Automatic target detection must cover manual builds as well as CI.
grep -Fq 'VSCMD_ARG_TGT_ARCH' "$SCRIPT" \
  || fail "build_llvm_static.sh does not detect the MSVC ARM64 target"
grep -Fq 'LLVM_MSVC_ASTWRITERDECL_O1=1' "$SCRIPT" \
  || fail "build_llvm_static.sh does not enable the ARM64 source patch automatically"
if grep -Fq 'LLVM_MSVC_ASTWRITERDECL_O1' "$WORKFLOW"; then
  fail "llvm-deps.yml duplicates the build script's optimizer workaround"
fi

if [ "$ok" -eq 1 ]; then
  echo "PASS llvm_deps_msvc_o1"
  exit 0
fi
exit 1
