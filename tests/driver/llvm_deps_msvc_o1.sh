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

# Exercise the patcher against the upstream CMake shape, including idempotence.
TMP=${TMPDIR:-/tmp}/pli-msvc-o1-test-$$
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
FIXTURE="$TMP/CMakeLists.txt"
printf '%s\n' 'set(LLVM_LINK_COMPONENTS Support)' '' \
  'add_clang_library(clangSerialization' '  ASTWriterDecl.cpp' '  )' > "$FIXTURE"
if [ ! -f "$HELPER" ]; then
  fail "MSVC ARM64 source patcher is missing"
elif ! python "$HELPER" "$FIXTURE"; then
  fail "MSVC ARM64 source patcher rejected the upstream CMake shape"
else
  grep -Fq 'set_source_files_properties(ASTWriterDecl.cpp PROPERTIES COMPILE_OPTIONS /O1)' "$FIXTURE" \
    || fail "ASTWriterDecl.cpp does not override Release /O2 with /O1"
  python "$HELPER" "$FIXTURE" || fail "MSVC ARM64 source patcher is not idempotent"
  [ "$(grep -Fc 'set_source_files_properties(ASTWriterDecl.cpp' "$FIXTURE")" -eq 1 ] \
    || fail "MSVC ARM64 source patch was inserted more than once"
fi

# Only the explicit Windows ARM64 build path may enable the source patch.
grep -Fq 'LLVM_MSVC_ASTWRITERDECL_O1' "$SCRIPT" \
  || fail "build_llvm_static.sh does not invoke the MSVC ARM64 source patcher"
grep -Fq 'LLVM_MSVC_ASTWRITERDECL_O1' "$WORKFLOW" \
  || fail "llvm-deps.yml does not enable the MSVC ARM64 source patcher"

if [ "$ok" -eq 1 ]; then
  echo "PASS llvm_deps_msvc_o1"
  exit 0
fi
exit 1
