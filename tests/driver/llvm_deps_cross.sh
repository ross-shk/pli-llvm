#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/llvm_deps_cross.sh — cross LLVM builds must use native TableGen
# tools built from the same pinned sources, not target executables from the
# target build or optional tools missing from an installed stash.
set -u
ROOT=${ROOT:-.}
SCRIPT="$ROOT/scripts/build_llvm_static.sh"
WORKFLOW="$ROOT/.github/workflows/llvm-deps.yml"
ok=1
fail() { echo "FAIL: $1"; ok=0; }

# Build every TableGen flavor LLVM 23 needs with the host compiler.
grep -Fq -- '-DLLVM_NATIVE_TOOL_DIR' "$WORKFLOW" \
  || fail "RISC-V workflow does not select a native tool directory"
grep -Fq -- 'NATIVE_BUILD="$WORKDIR/llvm-native-build"' "$SCRIPT" \
  || fail "build script has no separate native-tools build tree"
grep -Fq -- '--target llvm-min-tblgen llvm-tblgen clang-tblgen llvm-config' "$SCRIPT" \
  || fail "build script does not build all required native tools"
grep -Fq -- '-DLLVM_TABLEGEN=$NATIVE_TOOL_DIR/llvm-tblgen' "$SCRIPT" \
  || fail "build script does not override the native minimal TableGen path"
grep -Fq -- '-DCLANG_TABLEGEN=$NATIVE_TOOL_DIR/clang-tblgen' "$SCRIPT" \
  || fail "build script does not select native clang-tblgen explicitly"
grep -Fq -- '-DLLVM_CONFIG_PATH=$NATIVE_TOOL_DIR/llvm-config' "$SCRIPT" \
  || fail "build script does not select native llvm-config"
grep -Fq -- '-DCMAKE_C_COMPILER="$HOST_CC"' "$SCRIPT" \
  || fail "native-tools configure does not use the host C compiler"
grep -Fq -- '-DCMAKE_CXX_COMPILER="$HOST_CXX"' "$SCRIPT" \
  || fail "native-tools configure does not use the host C++ compiler"
if grep -Fq -- 'Add llvm-min-tblgen alias' "$WORKFLOW"; then
  fail "workflow still relies on an optional TableGen binary from the installed stash"
fi

if [ "$ok" -eq 1 ]; then
  echo "PASS llvm_deps_cross"
  exit 0
fi
exit 1
