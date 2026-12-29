# pli-llvm — a PL/I compiler targeting LLVM

`pli-llvm` is a modern PL/I compiler implementing the TR25 PL/I Language Specification with some IBM Enterprise PL/I extensions. It ships as a single self-contained binary with no external dependencies.

## Install

Download the [latest release](https://github.com/ross-shk/pli-llvm/releases/latest) for your system manually and put the `pli`executable on your `PATH`, or use the recommended one-liners.

### Linux (x86/ARM) and macOS (Apple Silicon)

```sh
curl -fsSL https://github.com/ross-shk/pli-llvm/releases/latest/download/install.sh | sh
```

The install script detects your platform, downloads and verifies the matching tarball, copies the `pli` executable to `~/.pli/bin`, and adds it to your `PATH`.

### Windows (x86):

```pwsh
irm https://github.com/ross-shk/pli-llvm/releases/latest/download/install.ps1 | iex
```

The install script downloads, verifies and copies `pli.exe` to `%USERPROFILE%\pli`, and adds `%USERPROFILE%\pli` to your **user** PATH.

## Run

A basic hello program:

```pli
hello: procedure options(main);
  declare name char(40) varying;
  
  put skip list('Enter your name: ');
  get list(name);
  put skip list('Hello, ' || name || '!');
end;
```

Compile and run with:

```sh
pli hello.pli -o hello
./hello

# When running, enter your name at the prompt, e.g. "Alice"
# Output: Hello, Alice!
```

For a complete tour — arrays, structures, storage, conditions, concurrency — see the [Programming Guide](guides/programming.md). Supported built-ins are described in the [Built-ins reference](guides/builtins.md), also see the examples. 
See the [Compiler Usage](guides/compiler-usage.md) guide for a detailed description on how to use the compiler.

## Benchmarks

`benchmarks/run_benchmarks.py` compares PL/I against C across 43 micro-benchmarks (scalar, string, decimal, array, I/O); `benchmarks/run_tasking_bench.py` compares the tasking models against Go and C (see the methodology and the validity rules in [`benchmarks/README.md`](benchmarks/README.md)).

```sh
cmake --build build/cmake -j                   # rebuild before timing
python3 benchmarks/run_benchmarks.py
python3 benchmarks/run_benchmarks.py --c-musl  # Linux: C twin on the same static musl
python3 benchmarks/run_tasking_bench.py --models fiber,os
```

### PL/I vs C (micro-benchmarks, -O2, median)

All 43 benchmarks produced valid measurements at every optimization level, and all 15 paired PL/I-vs-PL/I comparisons were valid on both hosts. Ratios below 1.0× mean PL/I is faster.

| Host | C runtime | IR geomean (26 rows) | Gate < 0.90× | Language geomean (16 rows) | Comparable rows at parity or faster |
|---|---|---:|---|---:|---:|
| Windows 11 x86-64 | host UCRT | **0.89×** | PASS | 0.91× | 18/42 |
| Linux x86-64 (WSL2) | host glibc | **0.97×** | MISS | 0.97× | 24/42 |
| Linux x86-64 (WSL2) | static musl | **0.80×** | PASS | 0.75× | 37/42 |

Fresh rebuild at source revision `0e9208e5`, LLVM 23.1.3, five interleaved samples per side, with the harness's affinity/priority pinning. The C twin uses the same generic-CPU and no-FP-contraction target policy as the PL/I output. Rows whose PL/I median is under 50 ms are indicative rather than precise. Full medians, pair results, and run IDs are in [`docs/OPTIMIZATION-BASELINE.md`](docs/OPTIMIZATION-BASELINE.md) §18.

**IR corpus** (C parity — the acceptance gate):

| Benchmark | Windows | Linux glibc | Linux musl |
|---|---:|---:|---:|
| `scalar_arith` | 1.03× | 0.98× | 0.92× |
| `array_matmul` | 0.98× | 0.99× | 0.88× |
| `string_ops` | 0.20× | 0.68× | 0.36× |
| `decimal_ops` † | 1.58× | 1.52× | 1.53× |
| `condition_ops` | 1.00× | 1.03× | 0.91× |
| `proc_calls` | 1.08× | 0.87× | 0.48× |
| `math_functions` | 1.02× | 1.18× | 0.85× |
| `bit_ops` | 0.99× | 1.00× | 1.00× |
| `array_sort` | 1.19× | 1.02× | 0.80× |
| `linked_list` | 0.98× | 1.30× | 1.20× |
| `collatz` | 0.98× | 0.88× | 0.84× |
| `controlled_stack` | 0.45× | 1.07× | 0.77× |
| `on_conditions` | 1.02× | 1.02× | 0.88× |
| `matrix_float` | 1.02× | 0.91× | 0.57× |
| `mandelbrot` | 1.10× | 1.02× | 1.09× |
| `io_throughput` | 0.70× | 0.64× | 0.64× |
| `division` | 1.00× | 0.96× | 0.98× |
| `fixed_bin63` | 1.04× | 1.07× | 0.84× |
| `bcd_decimal` | 0.99× | 0.93× | 0.85× |
| `string_search` | 0.57× | 0.93× | 0.88× |
| `file_io` | 0.99× | 0.96× | 0.49× |
| `llm_tokenize` | 0.73× | 0.69× | 0.67× |
| `llm_sample` | 1.01× | 1.49× | 0.80× |
| `llm_kvcache` | 1.18× | 1.07× | 0.96× |
| `llm_grammar` | 0.99× | 0.98× | 0.80× |
| `llm_expert_tier` | 1.06× | 1.07× | 0.98× |
| `llm_lookup` | 0.91× | 0.95× | 1.04× |

**Language corpus** (PL/I semantics; the C twin is a reference):

| Benchmark | Windows | Linux glibc | Linux musl |
|---|---:|---:|---:|
| `checks_on` | 1.01× | 1.13× | 0.99× |
| `fixed_narrow` | 1.01× | 0.87× | 1.01× |
| `narrow_int` | 1.01× | 1.03× | 0.86× |
| `on_dispatch` | 1.03× | 1.00× | 0.88× |
| `decimal_scale` | 0.94× | 0.91× | 0.83× |
| `bit_fields` | 1.00× | 0.98× | 0.90× |
| `bit_merge` | 1.02× | 0.96× | 0.88× |
| `concat_const` | 1.05× | 1.11× | 0.62× |
| `io_list` | 0.73× | 0.64× | 0.64× |
| `alias_scope` | 1.03× | 1.45× | 0.66× |
| `pure_call` | 0.81× | 1.11× | 0.72× |
| `picture_fold` | 0.11× | 0.36× | 0.20× |
| `by_name` | 1.05× | 0.61× | 0.71× |
| `select_chain` | 0.26× | 0.25× | 0.22× |
| `index_flip` | 12.12× | 9.96× | 5.12× |
| `loop_fusion` | 1.06× | 1.06× | 0.73× |

† `decimal_ops` is descriptive and excluded from the gate: its PL/I side is fixed decimal and its C side is `double`. Float-sensitive rows (`scalar_arith`, `math_functions`, `matrix_float`) use the harness's tolerance; all other C comparisons require exact output.

### PL/I vs Go (tasking, fiber model)

Twenty thousand tasks, one warmup plus nine timed runs, median whole-process time. The gate applies to `task_loop` and requires PL/I / Go ≤ 0.90×.

| Workload | Windows PL/I / Go | Linux PL/I / Go |
|---|---:|---:|
| `task_loop` | 0.91× | 0.80× |
| `task_spawn` | 4.38× | 1.35× |

- Windows fiber gate: **MISS** (0.91×).
- Linux fiber gate: **PASS** (0.80×).

Absolute times, C-thread comparisons, and both OS-thread-model rows are in [`docs/OPTIMIZATION-BASELINE.md`](docs/OPTIMIZATION-BASELINE.md) §18 and [`benchmarks/tasking/README.md`](benchmarks/tasking/README.md).

## Build from source

Builds on Linux (x86_64, ARM64, RISC-V64), macOS (Intel, Apple Silicon), and Windows (x86_64, ARM64).

| Requirement | Minimum | Notes |
| --- | --- | --- |
| C++20 compiler | gcc 12 / clang 15 / clang-cl 18+ | Windows: VS 2022 Build Tools (MSVC headers + Windows SDK) |
| CMake | 3.20 | All platforms |
| Ninja | recent | Ships with VS 2022; present in the Developer PowerShell |
| Pinned static LLVM (fetched automatically) | 23 | `scripts/fetch_llvm_static.*` downloads + verifies the pinned stash; no distro install needed |
| Python | 3 | Build scripts and test runner |
| Git | recent | Optional; without it `pli version` reports `unknown` |

The pinned static toolchain is the only supported build path — no distro LLVM, no vcpkg, no external DLLs.

### Linux / macOS

Single command (recommended):

```sh
./build.sh          # configure + build
./build.sh run      # build and show version
./build.sh clean    # remove build dir
./build.sh test     # build and run tests
```

`build.sh` fetches the pinned static LLVM into `~/pli-deps` (via `scripts/fetch_llvm_static.sh`), configures Ninja + clang in Release mode (`CMAKE_BUILD_TYPE=Release` overrides), and builds `build/cmake/pli` — self-contained, no distro LLVM or external DLLs. On hosts without MinGW headers, it also downloads the pinned llvm-mingw headers into `~/pli-mingw` (override with `PLI_MINGW_PREFIX` or `PLI_WINDOWS_MINGW_INCLUDE_DIR`) so Windows cross-compilation works out of the box.

### Windows

Single command (recommended):

```pwsh
.\build.ps1          # configure + build
.\build.ps1 run      # build and show version
.\build.ps1 clean    # remove build dir
.\build.ps1 test     # build and run tests
```

`build.ps1` sets up clang-cl + Ninja, fetches the pinned static LLVM via `PLI_LLVM_STATIC_PREFIX`, and builds `build/cmake/pli.exe` — self-contained, no vcpkg or external DLLs.

## Test

```sh
ctest --test-dir build/cmake -j              # full suite
python3 tests/run_tests.py usecases          # one group
cmake --build build/cmake --target check     # formatting + static analysis + -Werror
```

### Install the build

```sh
cmake --install build/cmake
```

Add `--prefix /opt/pli` to install elsewhere. The default prefix may need `sudo` or an elevated shell.

## Cross-compilation

Every `pli` binary embeds the portable runtime plus platform blobs for the cross targets whose headers (or vendored blobs) are available at configure time. Pass `--triple <t>` (aliases: `--target <t>`, `-target <t>`); omitting `--triple` targets the host (`arm64-apple-darwin…` on Apple Silicon).

Targets below are link-verified with a default `./build.sh` build (pinned LLVM with `X86`, `AArch64`, `RISCV` backends, MinGW headers in `~/pli-mingw`, vendored Linux/Darwin blobs):

| OS | Target triple(s) | Output |
| --- | --- | --- |
| Linux | `x86_64-unknown-linux-gnu`, `aarch64-unknown-linux-gnu`, `riscv64-unknown-linux-gnu` | Statically linked ELF executable against the embedded musl sysroot |
| Linux (musl spelling) | `x86_64-unknown-linux-musl`, `aarch64-unknown-linux-musl`, `riscv64-unknown-linux-musl` | Same static musl link (platform blob is selected by arch + OS, so `-gnu` and `-musl` behave identically) |
| Windows (MinGW) | `x86_64-pc-windows-gnu`, `aarch64-pc-windows-gnu` | PE32+ console `.exe` (`.exe` appended to an extensionless `-o`) |
| macOS (Apple Silicon) | `arm64-apple-macosx15.0` (any macOS version suffix, e.g. `arm64-apple-macosx14.0`, matches the arm64 blob) | Mach-O arm64 executable linked via vendored `.tbd` stubs |

Not embedded out of the box: `x86_64-pc-windows-msvc` (MSVC target — only MinGW platform blobs are embedded) and `x86_64-apple-macosx…` (only an arm64 Darwin platform blob is vendored). Custom/unsupported platform blobs can still be supplied with `--rt-platform <file.bc>`.

```sh
./build.sh     # recommended: pinned LLVM + MinGW headers, then builds build/cmake/pli

./build/cmake/pli --triple x86_64-unknown-linux-gnu program.pli -o program
./build/cmake/pli --triple riscv64-unknown-linux-gnu program.pli -o program-riscv64
./build/cmake/pli --triple x86_64-pc-windows-gnu program.pli -o program.exe
./build/cmake/pli --triple arm64-apple-macosx15.0 program.pli -o program     # Apple Silicon
```

To configure CMake directly instead of `./build.sh`, pass the pinned toolchain so `find_package(LLVM)` uses the static LLVM rather than a system/distro LLVM:

```sh
cmake -G Ninja -S . -B build/cmake \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER="$HOME/pli-deps/bin/clang" \
  -DCMAKE_CXX_COMPILER="$HOME/pli-deps/bin/clang++" \
  -DPLI_LLVM_STATIC_PREFIX="$HOME/pli-deps" \
  -DPLI_WINDOWS_MINGW_INCLUDE_DIR="$HOME/pli-mingw/generic-w64-mingw32/include"
```

Object emission needs the matching target backend in the LLVM build; the current pinned Linux and macOS prefixes provide `X86`, `AArch64`, and `RISCV`. The Darwin platform blob (`pli_rtplat.bc`) is vendored under `platform/darwin-runtime/arm64/` (ADR-396); Linux falls back to vendored blobs when target headers are missing; Windows blobs compile from MinGW headers (`PLI_WINDOWS_MINGW_INCLUDE_DIR`, or `~/pli-mingw` auto-detected by CMake). The portable blob is universal and embedded once.

## Layout

```text
.
├── .github/workflows/           # CI: build/test, release, LLVM deps, AI review
├── benchmarks/                  # PL/I, C, and Go benchmark corpora and runners
├── docker/                      # Linux and Wine cross-test images
├── docs/                        # architecture, ADRs, coverage, optimization baseline
├── examples/                    # curated PL/I example programs
├── guides/                      # programming guide and built-ins reference
├── platform/                    # vendored link sysroots (musl, mingw-w64, macOS stubs)
├── runtime/                     # PL/I runtime cross-platform code
├── scripts/                     # build, LLVM fetch, embed, and install helpers
├── src/                         # compiler sources
│   ├── lexer.cpp/.h             # tokenization
│   ├── parser.cpp/.h            # TR 25.084 concrete syntax → AST
│   ├── sema.cpp/.h              # semantic analysis and type checking
│   ├── hir.cpp/.h               # high-level IR
│   ├── irgen.cpp/.h             # HIR → LLVM IR (language lowering)
│   ├── preprocessor.cpp/.h      # %INCLUDE, %REPLACE, and preprocessor statements
│   ├── codegen.cpp/.h           # object emission and linking
│   ├── target.cpp/.h            # target triples, libc/startup, and link policy
│   ├── ...                      # AST, CLI, diagnostics, constant folding, embedding, host CRT
│   ├── mlir/                    # experimental MLIR dialect (PLI_ENABLE_MLIR)
│   └── win/                     # Windows shims for the build
├── tests/                       # golden, self-checking, negative, IR, and driver tests
│   ├── run_tests.py             # test runner
│   ├── bad/                     # programs that must fail to compile
│   ├── builtins/                # built-in functions
│   ├── core/                    # language conformance
│   ├── corner_cases/            # edge-case regressions
│   ├── driver/                  # CLI, linking, and toolchain
│   ├── hardening/               # stress and condition combinations
│   ├── ir/                      # LLVM IR checks
│   ├── multimodule/             # separate compilation and linking
│   ├── preprocessor/            # %INCLUDE and preprocessor statements
│   ├── smoke/                   # quick end-to-end checks
│   └── usecases/                # end-to-end programs
├── tools/                       # coverage audit, corpus ranking, and reconciliation scripts
├── CMakeLists.txt               # canonical build: LLVM C++ API + lld, embedded RT bitcode
├── CONTRIBUTING.md              # contributor workflow and invariants
├── LICENSE                      # Apache 2.0
├── README.md                    # this file
└── TR25.084-concrete-syntax.md  # concrete syntax specification (rules 1–151)
```

## License

Apache 2.0 — see `LICENSE`.
