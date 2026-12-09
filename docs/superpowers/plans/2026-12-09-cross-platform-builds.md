# Cross-Platform Build Completion Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Produce and verify `pli` executables for Linux x86_64/AArch64/RISC-V64, macOS ARM64, and Windows x86_64/ARM64.

**Architecture:** Keep the Windows ARM64 MSVC PCH workaround. Build RISC-V LLVM with target libraries plus a same-source native TableGen toolset. Cross-build the RISC-V `pli` release on Ubuntu x86_64 using separate target-library and host-tool prefixes, a pinned musl sysroot, and QEMU execution for tests.

**Tech Stack:** POSIX shell, CMake/Ninja, GitHub Actions YAML, Python test runner, LLVM 23.1.3, musl 1.2.4, QEMU user mode.

## Global Constraints

- Preserve all pre-existing uncommitted platform work and vendored binaries.
- Write and watch each regression test fail before implementing its fix.
- Run smoke plus focused tests; do not repeatedly run the full local CTest suite.
- Fix build configuration, not tests that expose compiler defects.
- Do not add host preprocessor branches to portable compiler sources.
- Do not commit or push without explicit owner approval.
- Six release artifacts must pass their platform smoke checks; Windows ARM64 must also pass with an empty `LIB`.

---

### Task 1: Native TableGen bootstrap for the RISC-V LLVM stash

**Files:**
- Create: `tests/driver/llvm_deps_cross.sh`
- Modify: `scripts/build_llvm_static.sh`
- Modify: `.github/workflows/llvm-deps.yml`

**Interfaces:**
- Consumes: `CMAKE_EXTRA_FLAGS` containing `-DLLVM_NATIVE_TOOL_DIR=<host-bin>`.
- Produces: executable `llvm-min-tblgen`, `llvm-tblgen`, and `clang-tblgen` in the configured host-bin directory.

- [ ] **Step 1: Write the failing regression test**

Create a shell test that requires all three native TableGen targets in `build_llvm_static.sh`, requires a native build of those targets, rejects the old stash-based `llvm-min-tblgen` alias in `llvm-deps.yml`, and requires the RISC-V matrix row to use `LLVM_NATIVE_TOOL_DIR`.

- [ ] **Step 2: Watch the test fail**

Run: `sh tests/driver/llvm_deps_cross.sh`
Expected: FAIL because no same-source native TableGen stage exists and the workflow still fetches/aliases stash tools.

- [ ] **Step 3: Implement the native-tools stage**

After unpacking the pinned LLVM source, parse `LLVM_NATIVE_TOOL_DIR` from `CMAKE_EXTRA_FLAGS`. If any required tool is absent, configure `$WORKDIR/llvm-native-build` explicitly with host `clang`/`clang++`, then run:

```sh
cmake --build "$NATIVE_BUILD" -j"$JOBS" \
  --target llvm-min-tblgen llvm-tblgen clang-tblgen
```

Copy the three executables into `LLVM_NATIVE_TOOL_DIR` and execute `llvm-tblgen --version` as an architecture check. Remove the workflow's x86_64 stash fetch and `llvm-min-tblgen` alias steps.

- [ ] **Step 4: Verify the focused tests**

Run: `sh -n scripts/build_llvm_static.sh && sh tests/driver/llvm_deps_cross.sh && python tests/run_tests.py driver/llvm_deps_pch.sh`
Expected: shell syntax succeeds, the new test prints PASS, and the existing PCH test passes.

### Task 2: Separate target LLVM libraries from host build tools

**Files:**
- Create: `tests/driver/release_cross.sh`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Produces: `PLI_HOST_LLVM_TOOLS_DIR` (directory containing native `clang` and `llvm-link`) and `PLI_TEST_CLANG` (C compiler used by tests, optionally a target wrapper).
- Consumes: `PLI_LLVM_STATIC_PREFIX` remains the target library/header prefix; `PLI_MUSL_ROOT` remains the target musl sysroot.

- [ ] **Step 1: Extend the failing regression test**

Require `release_cross.sh` to check that CMake defines both new cache variables and uses the host-tools variable for custom-command clang/llvm-link invocations and the default test clang.

- [ ] **Step 2: Watch the test fail**

Run: `sh tests/driver/release_cross.sh`
Expected: FAIL because build-time tools currently come from the target prefix through `LLVM_TOOLS_BINARY_DIR`.

- [ ] **Step 3: Add the tool-path cache controls**

Default `PLI_HOST_LLVM_TOOLS_DIR` to `LLVM_TOOLS_BINARY_DIR` and `PLI_TEST_CLANG` to its clang executable. Replace custom-command tool paths with `PLI_HOST_LLVM_TOOLS_DIR`; set the CTest `CLANG` entry from `PLI_TEST_CLANG`. Add optional `PLI_GCC_TOOLCHAIN`, appended as `--gcc-toolchain=<path>` to Linux compiler/link options when set.

- [ ] **Step 4: Verify configuration remains compatible**

Run the focused test, the existing local build, and smoke tests. Expected: the default native configuration is unchanged and all selected tests pass.

### Task 3: Add the RISC-V release leg and emulated validation

**Files:**
- Modify: `.github/workflows/release.yml`
- Modify: `tests/driver/release_cross.sh`
- Modify: `docs/DESIGN-DECISIONS.md`

**Interfaces:**
- Consumes: pinned `linux-riscv64` target stash, existing `linux-x86_64` host-tool stash, `PLI_HOST_LLVM_TOOLS_DIR`, `PLI_TEST_CLANG`, and `PLI_GCC_TOOLCHAIN`.
- Produces: `pli-linux-riscv64.tar.gz` and its SHA256 file, with the executable under `linux-riscv64/pli`.

- [ ] **Step 1: Add failing workflow assertions**

Require a six-row release matrix with `linux-riscv64` on `ubuntu-latest`, a pinned musl 1.2.4 sysroot, separate native/target prefixes, RISC-V CMake target flags, QEMU binfmt setup, and explicit QEMU smoke execution.

- [ ] **Step 2: Watch the assertions fail**

Run: `sh tests/driver/release_cross.sh`
Expected: FAIL because the release matrix has no RISC-V row.

- [ ] **Step 3: Implement the release leg**

Add the RISC-V matrix row. Drive Linux setup from `matrix.platdir`, install the RISC-V GCC sysroot and QEMU, build musl 1.2.4 with SHA256 `7a35eae33d5372a7c0da1188de798726f68825513b7ae3ebe97aaaa52114f039`, and fetch the x86_64 tools into `$HOME/pli-deps-native`. Configure with:

```sh
-DPLI_LLVM_STATIC_PREFIX="$HOME/pli-deps"
-DPLI_HOST_LLVM_TOOLS_DIR="$HOME/pli-deps-native/bin"
-DPLI_MUSL_ROOT="$HOME/pli-musl-riscv64"
-DPLI_GCC_TOOLCHAIN=/usr
-DPLI_TEST_CLANG="$PWD/build/riscv64-test-clang"
-DCMAKE_SYSTEM_NAME=Linux
-DCMAKE_SYSTEM_PROCESSOR=riscv64
-DCMAKE_C_COMPILER_TARGET=riscv64-linux-musl
-DCMAKE_CXX_COMPILER_TARGET=riscv64-linux-musl
```

The test-clang wrapper invokes native clang with the RISC-V musl target, sysroot, GCC toolchain, and static linking. Enable QEMU binfmt before CTest. Use native `llvm-strip` for packaging and `qemu-riscv64-static` for the compiler and emitted-program smoke tests. Record the tool separation and emulation decision in a new ADR without editing existing ADRs.

- [ ] **Step 4: Run local verification**

Run: `sh tests/driver/release_cross.sh && python -c 'import yaml; yaml.safe_load(open(".github/workflows/release.yml"))' && python tests/run_tests.py smoke driver/llvm_deps_pch.sh driver/release_cross.sh`
Expected: focused checks pass, YAML parses, and no smoke test fails.

### Task 4: Produce stashes and six release artifacts

**Files:**
- Modify: `scripts/llvm_static.pins` only after successful stash jobs provide real hashes.

- [ ] **Step 1: Present the complete diff and obtain commit/push approval**

Include ignored AArch64 sysroot objects/libraries required by the pre-existing objective. Do not stage unrelated line-ending-only changes.

- [ ] **Step 2: Build and pin missing dependency stashes**

Dispatch `linux-riscv64` and `windows-arm64` after the approved push. Extract actual SHA256 values from successful jobs or release asset digests, record them, and obtain approval for the pin update if it is separate from the approved build commit.

- [ ] **Step 3: Build and inspect all six artifacts**

Look up the existing release tag, dispatch `release.yml` with `publish=false`, and require all six build legs plus their test/smoke steps to succeed. Download the six Actions artifacts into the workspace and inspect archive contents and checksums.

- [ ] **Step 4: Final verification**

Confirm Linux x86_64/AArch64/RISC-V64, macOS ARM64, Windows x86_64/ARM64 artifacts exist; RISC-V checks ran under QEMU; Windows ARM64 native tests and the empty-`LIB` smoke test passed. Report exact run URLs and any unverified platform behavior explicitly.
