#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/release_cross.sh — the RISC-V release must separate native
# build-time tools from target libraries and validate its outputs under QEMU.
set -u
ROOT=${ROOT:-.}
CMAKELISTS="$ROOT/CMakeLists.txt"
WORKFLOW="$ROOT/.github/workflows/release.yml"
PINS="$ROOT/scripts/llvm_static.pins"
RUNNER="$ROOT/tests/run_tests.py"
SAN_COMMON="$ROOT/tests/driver/sanitizer_common.inc"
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
grep -Fq -- 'set(_pli_musl_target "${CMAKE_CXX_COMPILER_TARGET}")' "$CMAKELISTS" \
  || fail "CMake does not preserve an explicitly configured musl compiler target"
grep -Fq -- 'target_link_options(pli PRIVATE --target=${_pli_musl_target}' "$CMAKELISTS" \
  || fail "musl link options do not use the preserved compiler target"

# The v1.0a release has five targets; Windows ARM64 is deferred.
for asset in \
  pli-linux-x86_64 pli-linux-aarch64 pli-linux-riscv64 \
  pli-darwin-arm64 pli-windows-x86_64; do
  grep -Fq -- "\"asset\": \"$asset\"" "$WORKFLOW" || fail "release matrix lacks $asset"
done
if grep -Fq -- '"asset": "pli-windows-arm64"' "$WORKFLOW"; then
  fail "release matrix still includes deferred Windows ARM64"
fi
# Ubuntu 26.04 dropped qemu-user-static; keep RISC-V on the supported LTS image.
grep -Fq -- '"os": "ubuntu-24.04", "asset": "pli-linux-riscv64", "platdir": "linux-riscv64"' "$WORKFLOW" \
  || fail "RISC-V release is not pinned to Ubuntu 24.04 with qemu-user-static"
grep -Fq -- 'riscv64-lp64d--musl--stable-2024.05-1.tar.xz' "$WORKFLOW" \
  || fail "RISC-V release does not use a complete musl C++ cross toolchain"
grep -Fq -- '481c9353467f42d02edf9080954b3c14a75ff7c19ed9e8fbf9cfa67d028587d3' "$WORKFLOW" \
  || fail "RISC-V musl cross-toolchain checksum is not pinned"
if grep -Fq -- 'ln -sf /usr/lib/gcc-cross/riscv64-linux-gnu' "$WORKFLOW"; then
  fail "RISC-V release mixes glibc GCC headers/libraries with musl"
fi
grep -Fq -- 'ZSTD_SRC_SHA256=eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3' "$PINS" \
  || fail "zstd source checksum is not pinned"
grep -Fq -- '-DPLI_HOST_LLVM_TOOLS_DIR="$HOME/pli-deps-native/bin"' "$WORKFLOW" \
  || fail "RISC-V release does not select native build-time tools"
grep -Fq -- '-DPLI_TEST_CLANG="$PWD/build/riscv64-test-clang"' "$WORKFLOW" \
  || fail "RISC-V tests do not select a target clang wrapper"
grep -Fq -- '-DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=lld -static"' "$WORKFLOW" \
  || fail "RISC-V CMake compiler checks do not use static LLD links"
grep -Fq -- '-DCMAKE_SYSROOT="$RISCV_SYSROOT"' "$WORKFLOW" \
  || fail "RISC-V CMake compiler checks cannot find the musl sysroot"
grep -Fq -- '-DPLI_MUSL_ROOT="$RISCV_SYSROOT"' "$WORKFLOW" \
  || fail "RISC-V compiler does not use the cross toolchain's musl sysroot"
grep -Fq -- '-DCMAKE_C_COMPILER_EXTERNAL_TOOLCHAIN="$RISCV_TOOLCHAIN"' "$WORKFLOW" \
  || fail "RISC-V C compiler checks cannot find the musl GCC toolchain"
grep -Fq -- '-DCMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN="$RISCV_TOOLCHAIN"' "$WORKFLOW" \
  || fail "RISC-V C++ compiler checks cannot find the musl GCC toolchain"
grep -Fq -- '-fuse-ld=lld -static "\$@"' "$WORKFLOW" \
  || fail "RISC-V test programs link with the host linker instead of LLD"
grep -Fq -- '-DCMAKE_SYSTEM_PROCESSOR=riscv64' "$WORKFLOW" \
  || fail "RISC-V release does not select the target processor"
grep -Fq -- '-DCMAKE_C_COMPILER_TARGET=riscv64-buildroot-linux-musl' "$WORKFLOW" \
  || fail "RISC-V C compiler does not select Bootlin's GCC installation"
grep -Fq -- '-DCMAKE_CXX_COMPILER_TARGET=riscv64-buildroot-linux-musl' "$WORKFLOW" \
  || fail "RISC-V C++ compiler does not select Bootlin's GCC installation"
grep -Fq -- 'clang" --target=riscv64-buildroot-linux-musl' "$WORKFLOW" \
  || fail "RISC-V test clang does not select Bootlin's GCC installation"
grep -Fq -- 'update-binfmts --enable qemu-riscv64' "$WORKFLOW" \
  || fail "RISC-V CTest does not enable QEMU binfmt execution"
grep -Fq -- 'export JOBS=2' "$WORKFLOW" \
  || fail "RISC-V release tests do not bound nested runner parallelism"
grep -Fq -- 'if: github.event_name == '"'"'push'"'"' || inputs.publish' "$WORKFLOW" \
  || fail "tag-push builds do not enable the publish job"
grep -Fq -- 'description: "Platform to rebuild"' "$WORKFLOW" \
  || fail "manual releases cannot select a single platform"
grep -Fq -- 'matrix: ${{ fromJSON(needs.select.outputs.matrix) }}' "$WORKFLOW" \
  || fail "the release matrix does not honor the platform selector"
grep -Fq -- 'matrix: ${{ steps.select.outputs.matrix }}' "$WORKFLOW" \
  || fail "the setup job does not expose the filtered release matrix"
if grep -Fq -- "if: github.event_name == 'push' || inputs.platform == 'all' || matrix.platdir == inputs.platform" "$WORKFLOW"; then
  fail "job-level if cannot use the matrix context before matrix expansion"
fi
grep -Fq -- 'name: RISC-V release preflight' "$WORKFLOW" \
  || fail "RISC-V has no fast cross-release preflight"
grep -Fq -- 'python3 tests/run_tests.py "driver/$test.sh" || exit 1' "$WORKFLOW" \
  || fail "RISC-V preflight does not stop at the first failing driver"
grep -Fq -- 'ctest --test-dir build/cmake -j2 -V --output-on-failure' "$WORKFLOW" \
  || fail "RISC-V CTest does not stream verbose test progress"
grep -Fq -- 'RANGE_FACTS_TIMEOUT = 420' "$RUNNER" \
  || fail "the 17-case range-facts driver lacks its measured cross-test budget"
grep -Fq -- 'elif self.name == "range_facts":' "$RUNNER" \
  || fail "the range-facts budget is not scoped to its driver"
grep -Fq -- 'if [ -n "${CLANG:-}" ] && [ -x "$CLANG" ]; then' "$SAN_COMMON" \
  || fail "sanitizer tests do not honor the configured cross-Clang wrapper"
grep -Fq -- 'platform/posix/riscv64/rt_fiber_asm' "$SAN_COMMON" \
  || fail "sanitizer runtime builds lack the RISC-V fiber implementation"
grep -Fq -- '"$1" -dumpmachine' "$SAN_COMMON" \
  || fail "sanitizer runtime builds do not select architecture from the compiler target"
grep -Fq -- 'qemu-riscv64-static ./build/cmake/pli --version' "$WORKFLOW" \
  || fail "RISC-V smoke test does not query the compiler version under QEMU"
if grep -Fq -- './build/cmake/pli version' "$WORKFLOW"; then
  fail "RISC-V smoke test treats version as a source file"
fi
grep -Fq -- 'pli-deps-native/bin/llvm-strip' "$WORKFLOW" \
  || fail "RISC-V packaging does not use a native LLVM strip tool"
if grep -Fq -- '$(uname -m)' "$WORKFLOW"; then
  fail "release setup still derives the target architecture from uname"
fi

# Every Unix release artifact must embed both Windows platform runtimes.
grep -Fq -- 'LLVM_MINGW_VER=20261006' "$PINS" \
  || fail "llvm-mingw header version is not pinned"
grep -Fq -- 'LLVM_MINGW_SHA256=5f9c6ed95b2d4bdb2869a488c5fd5857fbdabcf288a0aa3eb1da43f6a08d8ab4' "$PINS" \
  || fail "llvm-mingw header checksum is not pinned"
grep -Fq -- 'generic-w64-mingw32/include' "$WORKFLOW" \
  || fail "release setup does not fetch Windows runtime headers"
grep -Fq -- 'test -f "$LLVM_MINGW_INCLUDE/stdio.h"' "$WORKFLOW" \
  || fail "release setup does not validate Windows runtime headers"
[ "$(grep -Fc -- '-DPLI_REQUIRE_WINDOWS_RUNTIME=ON' "$WORKFLOW")" -eq 3 ] \
  || fail "Linux and macOS release configurations do not all require Windows runtimes"
python3 - "$WORKFLOW" <<'PY' || fail "macOS release setup does not fetch pinned MinGW headers"
import sys

text = open(sys.argv[1], encoding="utf-8").read()
block = text.split("- name: Fetch pinned MinGW headers", 1)[1].split("- name:", 1)[0]
if "if: runner.os != 'Windows'" not in block:
    sys.exit(1)
PY
grep -Fq -- 'elif [ "${{ runner.os }}" = "macOS" ]; then' "$WORKFLOW" \
  || fail "macOS release has no dedicated CMake configuration"
grep -Fq -- 'PLI_WINDOWS_MINGW_INCLUDE_DIR' "$CMAKELISTS" \
  || fail "CMake has no explicit MinGW runtime header directory"
grep -Fq -- 'PLI_REQUIRE_WINDOWS_RUNTIME' "$CMAKELISTS" \
  || fail "CMake cannot require embedded Windows runtimes"
grep -Fq -- '--target x86_64-pc-windows-gnu' "$WORKFLOW" \
  || fail "release smoke test does not build for x86_64 Windows from Unix"
grep -Fq -- '--target aarch64-pc-windows-gnu' "$WORKFLOW" \
  || fail "release smoke test does not build for ARM64 Windows from Unix"
python3 - "$WORKFLOW" <<'PY' || fail "Unix release smoke skips Windows cross-links on macOS"
import sys

text = open(sys.argv[1], encoding="utf-8").read()
block = text.split("- name: Smoke test (Unix)", 1)[1].split("- name:", 1)[0]
if "--target x86_64-pc-windows-gnu" not in block or '== linux-*' in block:
    sys.exit(1)
PY

# Publishing must replace assets without PATCHing target_commitish under GITHUB_TOKEN.
grep -Fq -- 'gh release upload "$TAG" release-artifacts/* --clobber' "$WORKFLOW" \
  || fail "publish job does not upload release assets with gh release upload --clobber"
if grep -Fq -- 'softprops/action-gh-release' "$WORKFLOW"; then
  fail "publish job still uses action-gh-release which resends target_commitish on update"
fi

if [ "$ok" -eq 1 ]; then
  echo "PASS release_cross"
  exit 0
fi
exit 1
