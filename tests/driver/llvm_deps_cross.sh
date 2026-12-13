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
FETCH="$ROOT/scripts/fetch_llvm_static.sh"
PINS="$ROOT/scripts/llvm_static.pins"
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

# zstd is configured separately and must receive the same target toolchain.
awk '/^# zstd /,/^# LLVM \+ clang \+ lld:/' "$SCRIPT" \
  | grep -Fq -- '${CMAKE_EXTRA_FLAGS:-}' \
  || fail "zstd configure does not propagate the cross-compilation flags"
awk '/^# zstd /,/^# LLVM \+ clang \+ lld:/' "$SCRIPT" \
  | grep -Fq -- 'ZSTD_SRC_SHA256' \
  || fail "zstd source archive is not checksum-verified"

# The whole RISC-V stash must use one coherent musl C/C++ runtime.
grep -Fq -- 'riscv64-lp64d--musl--stable-2024.05-1.tar.xz' "$WORKFLOW" \
  || fail "RISC-V dependency build does not use the Bootlin musl toolchain"
grep -Fq -- '481c9353467f42d02edf9080954b3c14a75ff7c19ed9e8fbf9cfa67d028587d3' "$WORKFLOW" \
  || fail "RISC-V dependency toolchain checksum is not pinned"
grep -Fq -- 'TARGET=riscv64-buildroot-linux-musl' "$WORKFLOW" \
  || fail "RISC-V dependencies do not select the musl compiler target"
grep -Fq -- 'CMAKE_C_COMPILER_TARGET=$TARGET' "$WORKFLOW" \
  || fail "RISC-V dependency flags do not propagate the musl target"
# LLVM still builds shared libraries and loadable plugins for a static stash.
grep -Fq -- 'CMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld' "$WORKFLOW" \
  || fail "RISC-V shared-library links do not select LLD"
grep -Fq -- 'CMAKE_MODULE_LINKER_FLAGS=-fuse-ld=lld' "$WORKFLOW" \
  || fail "RISC-V loadable-module links do not select LLD"
if grep -Fq -- 'gcc-riscv64-linux-gnu' "$WORKFLOW"; then
  fail "RISC-V dependencies still use the incompatible glibc cross toolchain"
fi
grep -Fq -- 'DEPS_TAG_LINUX_RISCV64=llvm-deps-23.1.3-riscv64-musl' "$PINS" \
  || fail "RISC-V musl stash has no independent release tag"
grep -Fq -- 'DEPS_TAG_LINUX_RISCV64' "$FETCH" \
  || fail "fetch script cannot select the RISC-V musl stash tag"
grep -Fq -- 'DEPS_TAG_LINUX_RISCV64' "$WORKFLOW" \
  || fail "dependency workflow does not publish the RISC-V musl stash tag"

if [ "$ok" -eq 1 ]; then
  echo "PASS llvm_deps_cross"
  exit 0
fi
exit 1
