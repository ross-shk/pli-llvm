# Contributing to pli

How to add a feature to the PL/I compiler. Written for humans and coding agents: the workflow is the same, the invariants are non-negotiable.

Read first: `docs/ARCHITECTURE.md` (pipeline), `docs/GRAMMAR-COVERAGE.md `(what exists), `docs/DESIGN-DECISIONS.md` (why). Feature scope comes from `TR25.084-concrete-syntax.md`, not from another dialect.

## Build and test

```bash
# Hermetic static build (Linux + macOS): fetch the pinned static LLVM once,
# then configure with -DPLI_LLVM_STATIC_PREFIX instead of CMAKE_PREFIX_PATH:
sh scripts/fetch_llvm_static.sh --prefix ~/pli-deps
cmake -G Ninja -S . -B build/cmake -DPLI_LLVM_STATIC_PREFIX=~/pli-deps
cmake --build build/cmake -j$(nproc)        # build/cmake/pli (runtime embedded)
ctest --test-dir build/cmake              # compile, run, diff every tests/*/*.pli
```

On Windows, the same Linux build (static musl `pli` plus the Linux and
Windows platform blobs) can be produced in the build container without a
Linux host:

```bash
sh docker/run-cross-test.sh linux-build   # build/linux/pli, LLVM prefix cached
PLI_BIN=build/linux/pli sh docker/run-cross-test.sh qemu-cross
```

```pwsh
# Windows (clang-cl + lld-link), from a Developer PowerShell for VS 2022.
# One command does everything (vcvars, mt.exe pin, fetch stash, zlib staging,
# configure, link; add -Smoke to run the smoke suite):
.\scripts\build.ps1
```

Manual equivalent, when debugging (run from a Developer PowerShell for VS 2022):

```pwsh
.\scripts\fetch_llvm_static.ps1 -Prefix $env:USERPROFILE\pli-deps
$env:PATH = "$env:USERPROFILE\pli-deps\bin;$env:PATH"
# zlib needs a local static build (zstd ships inside the static prefix):
cmake -S <zlib-src> -B zlib-build -DCMAKE_C_COMPILER=clang-cl -DZLIB_BUILD_STATIC=ON
cmake --build zlib-build
# Configure (CMAKE_MT can't be auto-located from a Developer shell — pass it):
cmake -G Ninja -S . -B build/cmake -DPLI_LLVM_STATIC_PREFIX=$env:USERPROFILE\pli-deps -DPLI_ZSTD_ROOT=$env:USERPROFILE\pli-deps -DPLI_ZLIB_ROOT=<zlib-root> -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release "-DCMAKE_MT=C:/Program Files (x86)/Windows Kits/10/bin/10.0.22000.0/x64/mt.exe"
cmake --build build/cmake -j
ctest --test-dir build/cmake
```

Optional MLIR canary build (proves the `pli_mlir` bridge, lowers no PL/I operation — see ADR-230):

```bash
cmake -G Ninja -S . -B build/mlir -DPLI_ENABLE_MLIR=ON -DMLIR_DIR=<llvm-install>/lib/cmake/mlir
cmake --build build/mlir -j
```

`MLIR_DIR` must come from the same install as the LLVM CMake packages (matching version and prefix), otherwise configure warns. Without it, `--emit-mlir` and `--experimental-lowering=mlir` diagnose cleanly and the build has no MLIR dependency.

## Layer map — where a feature lands

| Feature kind                  | Touch                                                                                                      | Example        |
| ----------------------------- | ---------------------------------------------------------------------------------------------------------- | -------------- |
| New token / operator spelling | `src/lexer.cpp`, `src/token.h`                                                                             | `¬` spellings  |
| New statement                 | `parser.cpp:parseStatement` + a `parseXxx`, `ast.h:Stmt::Kind`, `sema.cpp:checkStmt`, `irgen.cpp:emitStmt` | `PUT`          |
| New expression form           | `parser.cpp:parseExpr/parsePrimary`, `sema.cpp:typeExpr`, `irgen.cpp:emitExpr`                             | `              |
| New attribute                 | `parser.cpp:parseDeclItem`, `types.h`, `sema.cpp`                                                          | `VARYING`      |
| New data type                 | `types.h` (+ `llvmTy`, `desc`), `irgen.cpp:convert/loadSym/storeTo`                                        | `BIT(1)`       |
| Runtime behaviour             | `runtime/pli_rt.{h,c}` + `declare` in `irgen.cpp:run`                                                      | `pli_cmp_char` |
| Driver flag                   | `src/main.cpp` + README usage block                                                                        | `--emit-llvm`   |
| Host-specific driver behaviour | `src/platform/pli_platform.h` + `src/platform/<host>/pli_platform.cpp`                                    | path-list separator |

One statement usually means five edits: AST kind → parse → check → emit → test. Keep them in one change.

## Workflow

1. **Pick the rule or approved extension.** For standard PL/I, find the feature in `docs/GRAMMAR-COVERAGE.md` and note its rule number, e.g. `(104)-(109)` for stream I/O. For an extension, confirm it is listed in the relevant plan and follow its ADR and test requirements. Do not infer scope from another dialect.
2. **Write the test first.** `tests/core/<feature>.pli`, lowercase PL/I, with a header comment naming the rules exercised. Add `tests/core/bad_<feature>.pli` if the feature has error cases. For IR-level checks, add a `tests/ir/<feature>.pli` with a `<feature>.check` FileCheck patterns file; supply per-test compiler flags via an optional `<feature>.flags` sidecar.
3. **Implement across the layers** in the table above, smallest change that works (KISS). Diagnose what you do not implement — never accept silently.
4. **Verify**: `ctest --test-dir build/cmake` (or `./tests/run_tests.py`). For a golden test, record the baseline: `./build/cmake/pli tests/core/x.pli -o /tmp/x && /tmp/x > tests/core/expected/x.out` and read it before committing — it becomes the specification of behaviour, so a wrong line is a permanent wrong answer. A self-contained test needs no baseline: its `PASS` is the verdict. For a major edit run `cmake --build build/cmake --target check` — the analysis gate (`-Werror` build + clang-format drift + clang-tidy + scan-build) must stay green; `cmake --build build/cmake --target fmt` normalizes formatting first.
5. **Check the IR** for anything non-trivial: `--emit-llvm` and read it. Cheap, and catches silently-dropped work (see the worked example below).
6. **Update docs**: flip the row in `docs/GRAMMAR-COVERAGE.md`; adjust `docs/ARCHITECTURE.md` §8 status and the README feature list if user-visible; add an ADR to `docs/DESIGN-DECISIONS.md` if you made a real decision (new number, never edit an existing ADR); note deviations from the spec.
7. **Stage, do not commit.** `git add -A` and report what changed. Committing needs the maintainer's approval.

## Invariants

Break these and the design breaks:

1. **The lexer never classifies keywords.** PL/I has no reserved words; keyword recognition is positional, in `parser.cpp:atStmtKeyword` / `looksLikeAssignment`. `tests/core/keywords.pli` guards this.
2. **Unimplemented is diagnosed, never accepted.** Every gap produces an error citing its rule number: `d_.error(loc, "… is not implemented in this stage", "(91)")`. Silent acceptance produces wrong answers; an error is a to-do list entry.
3. **Diagnostics cite the specification.** Third argument to `d_.error`/`d_.warn` is the TR 25.084 rule, e.g. `"(16)"`.
4. **`tests/` is the source of truth.** Change the compiler to satisfy tests, not the reverse. Changing an `expected/*.out` file requires justification.
5. **`IRGen` is the only place that knows about LLVM.** Parser and sema must stay backend-agnostic; `IRGen` uses the LLVM C++ API (ADR-002).
6. **Layer separation**: lexing knows no grammar, parsing knows no types, sema knows no LLVM, codegen adds no diagnostics that sema could have made.
7. **Deviations get written down** — ADR or an explicit note in the docs, plus a diagnostic where the user could be surprised.
8. **No external dependencies** — `pli` and every executable it emits are statically linked and run on a bare OS with no host toolchain, compiler-rt, or installed LLVM. The embedded link sysroot (ADR-227, ADR-395) is the only link input; the runtime is one portable blob plus per-target platform blobs (ADR-397).

## Worked example — a real fix

A small `if`/`else` program compiled cleanly and printed *nothing*:

```pli
 dcl x fixed bin(31) init(1);
 if x = 1 then put skip list('ok');
```

Diagnosis, in workflow order:

1. `-emit-llvm` showed `@pli_g_X = internal global i32 0` — the `INITIAL` value never reached the IR. Root cause: variables of the external procedure get static storage (ADR-010), and `irgen.cpp:emitGlobals` always emitted a zero initializer while the prologue-store path was reserved for automatic variables. The value was dropped between two correct-looking branches.
2. Test first: `tests/core/init.pli`, covering `INITIAL` for `FIXED`, `FLOAT`, `CHAR`, `CHAR VARYING`, `BIT`, a negative constant, and both storage classes.
3. Fix across layers: sema attaches the folded constant to the symbol (`sema.h:Symbol::initExpr`) and checks it is assignable to the declared type; `emitGlobals` renders it per type.
4. `ctest --test-dir build/cmake` (9/9) and the same program now prints `ok`.

The lesson worth generalising: **a feature that is "accepted" by the parser and sema but ignored by codegen is worse than one that is rejected.** Invariant 2  exists because of this class of bug.

## Test conventions

| Convention                                             | Meaning                                                                                 |
| ------------------------------------------------------ | --------------------------------------------------------------------------------------- |
| `tests/<group>/x.pli` + `tests/<group>/expected/x.out` | golden: compile, run, diff stdout                                                       |
| `tests/<group>/x.pli` without `expected/`              | self-contained: passes iff it prints `PASS` and never `FAIL`                            |
| Self-check body                                        | each check prints `FAIL <name>: expected X, got Y` (or its line) then `STOP` — no counter |
| `tests/<group>/bad_x.pli`                              | must be rejected; `run_tests.py` checks exit status                                     |
| `tests/<group>/out/`                                   | scratch binaries, logs and diffs; gitignored                                            |
| Header comment                                         | names the rules exercised, e.g. `rules (74),(75)`                                       |
| Style                                                  | modern lowercase PL/I: one leading space, margins 2–72, as in `tests/usecases/expr.pli` |

`run_tests.py` auto-discovers every `tests/*/` subfolder — create one and it  runs; `run_tests.py [group ... | <group>/<name>.pli]` runs whole groups or single tests. Golden groups diff against `expected/`; self-contained groups (no `expected/`) verify themselves: every internal check must hold for the final `PASS` — see `tests/usecases/`.

Existing uppercase tests stay as they are — follow the style of the file you  are editing.

## Code style

- C++20, `-Wall -Wextra` clean on clang-cl (and gcc/clang on Linux/macOS). Two-space indent, `lowerCamelCase` functions, `snake_case_` for private members with a trailing underscore as in `src/irgen.h`.
- One-line comment above a block stating its **intent**, not its mechanics. Cite rule numbers in comments where a production is implemented: `// if-statement ::= if-clause statement …  rules (74),(75)`.
- No exceptions, no RTTI, no dependencies beyond the standard library.
- Runtime is C11 and must stay free of C++ and of allocation on hot paths.
- Keep functions short enough to read whole; prefer adding a function to growing a `switch` arm past a screenful.

## Reviewing a change (checklist)

- [ ] rule number identified, and in TR 25.084 scope
   - [ ] test added; `ctest --test-dir build/cmake` green; expected output read and correct
- [ ] IR inspected for non-trivial codegen
- [ ] unimplemented sub-cases diagnosed with rule numbers
- [ ] `docs/GRAMMAR-COVERAGE.md` updated; ADR added if a decision was made
- [ ] no `expected/*.out` weakened; no invariant above violated
- [ ] staged, not committed

## Notes for coding agents

- Start with `docs/GRAMMAR-COVERAGE.md` to choose work and to know what is already there; do not infer features from other PL/I dialects found in `references/code/` — that corpus is later dialects (`select`, `do until`, `%process`) which this compiler deliberately rejects. A later-dialect feature may only be served as a *documented extension* (ADR + a row in GRAMMAR-COVERAGE's "Extensions (not in TR 25.084)" table, e.g. `select` ADR-104, `!!` ADR-125) — never as if it were TR 25.084 scope.
- Reproduce before fixing: compile the failing program, read the diagnostic or the IR, state the root cause in one sentence, then change code.
- Prefer `grep` for a symbol, then `read` with `offset`/`limit`; the large files are `src/parser.cpp`, `src/irgen.cpp`, `TR25.084-concrete-syntax.md`.
- Report: what changed, which rules moved, test counts before/after, and any deviation introduced. Leave the tree building and tests green, staged not committed.

- Changing `runtime/` now requires regenerating the vendored Darwin runtime blobs on macOS (`scripts/gen_darwin_runtime.py`) or the source-hash gate trips (ADR-396).
