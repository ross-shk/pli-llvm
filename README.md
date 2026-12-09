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

`benchmarks/run_benchmarks.py` compares PL/I against C across 33 micro-benchmarks (scalar, string, decimal, array, I/O); `benchmarks/run_tasking_bench.py` compares the tasking models against Go and C. Methodology and the validity rules are in [`benchmarks/README.md`](benchmarks/README.md).

```sh
cmake --build build/cmake -j                   # rebuild before timing
python3 benchmarks/run_benchmarks.py
python3 benchmarks/run_benchmarks.py --c-musl  # Linux: C twin on the same static musl
python3 benchmarks/run_tasking_bench.py --models fiber,os
```

### PL/I vs C (micro-benchmarks, -O2, median)

22 of 32 comparable benchmarks are at parity with or faster than the matched C baseline, and every row is within 1.06×. The IR corpus geomean is 0.75× (acceptance gate < 0.90×); the language corpus geomean is 0.57×.

Measured on macOS 26 arm64, five samples per side, unpinned. The C twin uses the same target policy as the PL/I output (generic CPU, no FP contraction); `--c-native` builds it for the host CPU instead. Rows whose PL/I median is under 50 ms are indicative.

On x86-64, with alternating PL/I/C samples, the IR geomean is **0.84× on Windows** (gate passes) and **0.96× on Linux** against the host-glibc C twin. `--c-musl` builds the C twin with the same static musl libc as the Linux PL/I output; that fair baseline is **0.89×** (gate passes). Per-row numbers and run IDs are in [`docs/OPTIMIZATION-BASELINE.md`](docs/OPTIMIZATION-BASELINE.md) §15.

**IR corpus** (C parity — the acceptance gate):

| Benchmark | Ratio | What it measures |
|---|---:|---|
| `string_search` | 0.07× | Searches for matches in a 76 KB text buffer |
| `string_ops` | 0.22× | Joins text and extracts substrings |
| `decimal_ops` † | 0.59× | Decimal-number arithmetic (fixed-point style) |
| `controlled_stack` | 0.73× | Repeated push/fill/sum/pop on a stack-like array |
| `bcd_decimal` | 0.78× | Decimal arithmetic using a BCD-style representation |
| `array_sort` | 0.80× | Bubble-sorts 18,000 integers |
| `condition_ops` | 0.81× | Array access with built-in error handling for bad indexes |
| `fixed_bin63` | 0.82× | 63-bit integer math |
| `io_throughput` | 0.84× | Prints 200,000 output lines |
| `scalar_arith` | 0.85× | Integer and floating-point math on single values |
| `file_io` | 0.95× | Writes then reads 500,000 records in order |
| `on_conditions` | 0.96× | Repeatedly handles divide-by-zero during division |
| `collatz` | 0.98× | Runs the Collatz sequence for 2 to 400,000 |
| `mandelbrot` | 1.00× | Computes Mandelbrot iterations for a 1200×800 image |
| `bit_ops` | 1.01× | AND/OR/NOT on 32-bit values |
| `division` | 1.01× | Fixed-point division using a divisor derived from modulo |
| `matrix_float` | 1.02× | Multiplies a 400×400 matrix (with trig/math seeding) |
| `math_functions` | 1.02× | Runs math library functions inside nested loops |
| `proc_calls` | 1.03× | Repeated function calls (including recursive and iterative) |
| `linked_list` | 1.04× | Builds, walks, and frees a list with 3 million nodes |
| `array_matmul` | 1.05× | Multiplies two 512×512 integer matrices |

**Language corpus** (PL/I semantics a C program cannot express; the C twin is a reference):

| Benchmark | Ratio | What it measures |
|---|---:|---|
| `select_chain` | 0.09× | Picks from many constant choices |
| `picture_fold` | 0.19× | Converts a formatted constant value |
| `decimal_scale` | 0.44× | Adjusts decimal scale and rounds correctly |
| `by_name` | 0.47× | Copies a group of fields using name-based mapping |
| `pure_call` | 0.65× | Lets the compiler reuse a helper call safely inside a loop |
| `io_list` | 0.69× | Writes a list of mixed value types |
| `fixed_narrow` | 0.74× | Does narrow FIXED BINARY arithmetic inside its declared range |
| `concat_const` | 0.85× | Builds a final string using fixed offsets |
| `checks_on` | 0.85× | Does array and overflow checks that can’t be skipped |
| `bit_merge` | 0.98× | Combines two masked bit tests into one |
| `alias_scope` | 0.98× | Copies arrays efficiently when it’s safe they don’t overlap |
| `on_dispatch` | 1.02× | Handles divide-by-zero with a multi-step handler |
| `bit_fields` | 1.05× | Tests multiple masked 32-bit fields |

† `decimal_ops` is descriptive: its PL/I side is fixed decimal and its C side is `double`, so the row informs but does not gate. Every row matches its C twin exactly, except the float-sensitive rows (`scalar_arith`, `math_functions`, `matrix_float`), which are compared with a tolerance and also match.

Full results and the methodology live in `benchmarks/`.

### PL/I vs Go (tasking, fiber model)

<table class="markdown-table">
  <tr><th>Benchmark</th><th>PL/I / Go ratio</th><th>Result</th></tr>
  <tr><td>task_loop (spawn–join lifecycle)</td><td>0.69×</td><td>PL/I beats Go</td></tr>
  <tr><td>task_spawn (20 000 live tasks)</td><td>1.1×–1.5×</td><td>Near parity: peers wake during the spawn loop and recycle stacks (ADR-324/325)</td></tr>
</table>

The fiber model recycles a stack per task, making it faster than Go on the spawn–join lifecycle. A fan-out now wakes idle peers while it is still spawning, so finished tasks hand their stacks back instead of every task keeping one: 20 000 tasks peak at ~10 MiB, and the remaining gap to Go is its smaller copied stack.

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

`build.sh` fetches the pinned static LLVM into `~/pli-deps` (via `scripts/fetch_llvm_static.sh`), configures Ninja + clang, and builds `build/cmake/pli` — self-contained, no distro LLVM or external DLLs.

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

Every `pli` binary embeds all four platform bitcodes by default:

```sh
cmake -G Ninja -S . -B build/cmake
cmake --build build/cmake -j

./build/cmake/pli --triple x86_64-unknown-linux-gnu program.pli -o program
./build/cmake/pli --triple x86_64-pc-windows-gnu program.pli -o program.exe
./build/cmake/pli --triple arm64-apple-macosx15.0 program.pli -o program     # Apple Silicon
```

Supported triples: `x86_64-unknown-linux-gnu`, `aarch64-unknown-linux-gnu`, `x86_64-pc-windows-gnu`, `aarch64-pc-windows-gnu`. `arm64-apple-macosx15.0`, `x86_64-apple-macosx13.0`. The Darwin platform blob (`pli_rtplat.bc`) is vendored under `platform/darwin-runtime/arm64/` (ADR-396); the portable blob is universal and embedded once.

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
