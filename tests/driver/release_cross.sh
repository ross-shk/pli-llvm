#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/release_cross.sh — the RISC-V release must separate native
# build-time tools from target libraries and validate its outputs under QEMU.
set -u
ROOT=${ROOT:-.}
CMAKELISTS="$ROOT/CMakeLists.txt"
WORKFLOW="$ROOT/.github/workflows/release.yml"
ok=1
fail() { echo "FAIL: $1"; ok=0; }

# Target LLVM archives cannot supply executable tools on a different host.
grep -Fq -- 'set(PLI_HOST_LLVM_TOOLS_DIR "${LLVM_TOOLS_BINARY_DIR}" CACHE PATH' "$CMAKELISTS" \
  || fail "CMake has no independent host LLVM tools directory"
grep -Fq -- 'set(PLI_TEST_CLANG "${PLI_HOST_LLVM_TOOLS_DIR}/clang${CMAKE_HOST_EXECUTABLE_SUFFIX}" CACHE FILEPATH' "$CMAKELISTS" \
  || fail "CMake has no target-aware test clang override"
grep -Fq -- 'COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -emit-llvm' "$CMAKELISTS" \
  || fail "runtime bitcode does not use host clang"
grep -Fq -- 'COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/llvm-link' "$CMAKELISTS" \
  || fail "runtime bitcode does not use host llvm-link"
grep -Fq -- 'CLANG=${PLI_TEST_CLANG}' "$CMAKELISTS" \
  || fail "CTest does not use the configured test clang"
grep -Fq -- 'set(PLI_GCC_TOOLCHAIN "" CACHE PATH' "$CMAKELISTS" \
  || fail "cross builds cannot select a GCC sysroot toolchain"

# The v1.0a release has five targets; Windows ARM64 is deferred.
for asset in \
  pli-linux-x86_64 pli-linux-aarch64 pli-linux-riscv64 \
  pli-darwin-arm64 pli-windows-x86_64; do
  grep -Fq -- "asset: $asset" "$WORKFLOW" || fail "release matrix lacks $asset"
done
if grep -Fq -- 'asset: pli-windows-arm64' "$WORKFLOW"; then
  fail "release matrix still includes deferred Windows ARM64"
fi
# Ubuntu 26.04 dropped qemu-user-static; keep RISC-V on the supported LTS image.
awk '
  /- os:/ { os=$3 }
  /asset: pli-linux-riscv64/ { found=(os == "ubuntu-24.04") }
  END { exit !found }
' "$WORKFLOW" || fail "RISC-V release is not pinned to Ubuntu 24.04 with qemu-user-static"
grep -Fq -- 'platdir: linux-riscv64' "$WORKFLOW" \
  || fail "release matrix lacks the RISC-V platform directory"
grep -Fq -- 'musl-1.2.4.tar.gz' "$WORKFLOW" \
  || fail "RISC-V release does not build the pinned musl source"
grep -Fq -- '7a35eae33d5372a7c0da1188de798726f68825513b7ae3ebe97aaaa52114f039' "$WORKFLOW" \
  || fail "RISC-V musl source checksum is not pinned"
grep -Fq -- '-DPLI_HOST_LLVM_TOOLS_DIR="$HOME/pli-deps-native/bin"' "$WORKFLOW" \
  || fail "RISC-V release does not select native build-time tools"
grep -Fq -- '-DPLI_TEST_CLANG="$PWD/build/riscv64-test-clang"' "$WORKFLOW" \
  || fail "RISC-V tests do not select a target clang wrapper"
grep -Fq -- '-DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=lld -static"' "$WORKFLOW" \
  || fail "RISC-V CMake compiler checks do not use static LLD links"
grep -Fq -- '-DCMAKE_SYSROOT="$HOME/pli-musl-riscv64"' "$WORKFLOW" \
  || fail "RISC-V CMake compiler checks cannot find the musl sysroot"
grep -Fq -- '-DCMAKE_C_COMPILER_EXTERNAL_TOOLCHAIN=/usr' "$WORKFLOW" \
  || fail "RISC-V C compiler checks cannot find the GCC toolchain"
grep -Fq -- '-DCMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN=/usr' "$WORKFLOW" \
  || fail "RISC-V C++ compiler checks cannot find the GCC toolchain"
grep -Fq -- '-fuse-ld=lld -static "\$@"' "$WORKFLOW" \
  || fail "RISC-V test programs link with the host linker instead of LLD"
grep -Fq -- '-DCMAKE_SYSTEM_PROCESSOR=riscv64' "$WORKFLOW" \
  || fail "RISC-V release does not select the target processor"
grep -Fq -- 'update-binfmts --enable qemu-riscv64' "$WORKFLOW" \
  || fail "RISC-V CTest does not enable QEMU binfmt execution"
grep -Fq -- 'qemu-riscv64-static' "$WORKFLOW" \
  || fail "RISC-V smoke test does not use QEMU"
grep -Fq -- 'pli-deps-native/bin/llvm-strip' "$WORKFLOW" \
  || fail "RISC-V packaging does not use a native LLVM strip tool"
if grep -Fq -- '$(uname -m)' "$WORKFLOW"; then
  fail "release setup still derives the target architecture from uname"
fi

if [ "$ok" -eq 1 ]; then
  echo "PASS release_cross"
  exit 0
fi
exit 1
