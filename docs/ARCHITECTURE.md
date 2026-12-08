# pli — Architecture

A modern PL/I compiler with an LLVM backend, specified against
**TR 25.084, *Concrete Syntax of PL/I*** (IBM Laboratory Vienna, 1968) with
semantics from the **Y33-6003** language specifications. Both are in
`references/`; the extracted grammar is `TR25.084-concrete-syntax.md`.

This page describes the implementation that exists today. The target language
is broader than current support; use `GRAMMAR-COVERAGE.md` for implemented and
diagnosed forms. In particular, the planned machine-independent IR (MIR) in
`design-docs/OPTIMIZATION.md` does not exist yet: the current HIR lowers directly to LLVM
IR.

## 1. Goals and non-goals

**Design goal: generate efficient native code without changing PL/I behavior.**
The current backend emits LLVM IR and delegates optimization and machine-code
generation to clang. The more detailed HIR/MIR optimization strategy in
`design-docs/OPTIMIZATION.md` is planned work, not a description of passes already present.

**Goals**

1. Accept the language defined by TR 25.084 rules (1)–(151), i.e. full
   PL/I as of the 1968 specifications: aggregates, `BASED`/`CONTROLLED`
   storage, areas and offsets, conditions and `ON`-units, stream and record
   I/O, `PICTURE` data, decimal arithmetic, multitasking.
2. Native code quality competitive with C for the scalar/array subset, via
   LLVM's optimizer.
3. Diagnostics of modern quality: source spans, spec rule citations, fix-it
   hints, no cascading errors.
4. Interoperate with C ABIs so PL/I can be introduced into existing systems
   incrementally (`OPTIONS(BYVALUE)`-style extensions, C-compatible structs).
5. Be a *usable migration target* for legacy IBM PL/I: compatibility modes for
   the 48-character set, EBCDIC source, `%INCLUDE`, and IBM extensions.

**Non-goals**

1. Bit-exact reproduction of IBM S/360 floating point or storage layout
   (offered per-declaration, not globally).
2. Source-level compatibility with dialect-specific IBM preprocessor macros
   beyond `%INCLUDE`/`%IF`/`%DECLARE`.
3. Preserving PL/I's undefined behaviour where the spec leaves it undefined —
   we define it and document it.

## 2. Pipeline

### 2.1 Pipeline (as implemented)
```
file.pli
   │
   ▼
Preprocessor       expands supported directives and `%INCLUDE`
   │
   ▼
Lexer              creates tokens; words are not classified as keywords
   │
   ▼
Parser             builds the AST and recognizes keywords by context
   │
   ▼
Semantic analysis  resolves names, types, attributes, and conversions
   │
   ▼
HIR                typed representation with explicit conversions
   │
   ▼
IRGen              builds an LLVM module with `llvm::IRBuilder`
   │
    ├── Lowering policy dispatch (experimental, see §3.3)
    │     • W1/W2/W3 string operations (assign_char, index, verify, substr, …) → direct LLVM IR
    │     • W4 conversions (fixed_of_float, fixed_of_char, char_of_fixed, char_of_float) → direct LLVM IR
    │     • W4b math with backend support (sqrt, exp, log, sin, cos, atan2, …) → LLVM intrinsics
    │     • W4c code-point ops (rank, collate, isochar) and W6 aggregate copy → direct LLVM IR
    │     • 8 math wrappers without backend support (atanh, erf, erfc, cbrt, sind/cosd/tand/atand) → `pli_*` calls
    │     • I/O, conditions, allocation, tasking, host services → `pli_*` C runtime calls in `pli_runtime`
    │
   ├── `-emit-llvm` ──► textual `.ll` file
   │
   └── in-process object (integrated assembler; LTO bitcode with `--flto`) ──► in-process lld link with `pli_runtime` ──► executable
```
Self-containment (ADR-227, ADR-349): the link sysroot is embedded in the
binary — `musl` (Linux, `-static`, needs only the kernel), `mingw` (Windows,
MinGW driver, needs only OS DLLs), `sdk` (macOS stubs, ADR-226) and the vendored Darwin runtime bitcode (`darwin-runtime`, ADR-396) — and
materializes to a temp dir at link time, so release archives hold only
`pli`/`pli.exe`. There is no exe-relative sysroot override and no host
fallback: a build whose embedded set is incomplete for its arch fails the
user link with a clear diagnostic. The link itself is always in-process lld,
never a subprocess; `-shared`/`-static-pie` are not supported.

Given several input files, pli runs the pipeline once per file to an
independent relocatable object and links them all with `pli_runtime` into one
executable (cc-style separate compilation, ADR-162). `-c` stops after the
objects; `-emit-llvm` writes a `.ll` per input. External procedures and
variables (rule (42)) resolve at the object link, so no cross-file semantic
analysis is needed.

### 2.3 Lowering policy (experimental)

IRGen owns lowering policy behind the experimental flag
`--experimental-lowering=auto|runtime|llvm|mlir` (with per-operation overrides
via `<op>:<mode>`). Each pilot operation has a policy entry in
`kRuntimeDefault()` (the default selection) and, when a direct LLVM body exists,
an entry in `kLLVMLowerings()`. Call sites always go through dispatch wrappers
(`emitAssignChar`, `emitIndex`, etc.), which consult the policy table. In
`runtime` mode every operation uses its `pli_*` C runtime call; in `llvm` mode
admitted operations lower directly to LLVM IR (e.g. `assign_char` → `memmove`
+ `memset`, `index` → a counted search loop, `verify` → nested search loops,
`substr` → `memmove` + blank-pad, `sqrt` → `llvm.sqrt.f64`, `rank` → guarded
first-byte load). W1/W2/W3, W4 conversions, W4b intrinsics-backed math, W4c,
and W6 (via `assign_char`) now default to direct LLVM (`kRuntimeDefault()`
sets them to `true`); the 8 math wrappers without backend support (atanh, erf,
erfc, cbrt, sind/cosd/tand/atand) stay runtime-only, as do `mod`/`round`
(`AlwaysInline` bodies, no separate lowering). Complex `a**b` and complex
`abs` reuse the same math gates. The runtime
call remains the differential regression oracle throughout migration. See
`design-docs/archive/MLIR-RUNTIME-MIGRATION-MATRIX.md` for the full operation matrix and
`design-docs/mlir-runtime-migration-plan.md` for the phased plan.

The policy table also carries the *shape* peepholes of WS-C, whose fallback is
not a runtime call but the generic lowering: `concat_const` (a concatenation
with constant-length leaves stored at constant offsets, ADR-242) and
`bit_merge` (two masked bit tests on one value merged into one, ADR-243). Their
`runtime` mode keeps the generic shape — the concatenation's temporary buffer
and the two separate tests — so `--experimental-lowering=concat_const:runtime`
and `--experimental-lowering=bit_merge:runtime` lower the same program the
other way, and the differential oracle compares the two.

### 2.2 Why separate AST, HIR, and LLVM IR

The AST records source syntax. HIR is a typed, lower-level representation that
makes implicit conversions explicit before code generation. This separation
keeps parsing and semantic analysis independent of LLVM.

The original design planned a fourth, machine-independent IR (MIR) between HIR
and LLVM. It would lower PL/I-specific aggregates, checks, and control flow
before LLVM code generation. That layer is still future work; do not assume
that passes described for MIR are present in the current compiler.

## 3. Components

| Component | Files | Responsibility |
|---|---|---|
| Driver | `src/main.cpp` | option parsing, phase sequencing, in-process codegen/link (no subprocesses, ADR-225) |
| Platform seam | `src/platform/pli_platform.h`, `src/platform/<host>/pli_platform.cpp` | host services the driver may not name directly: path-list separator, static system dirs, anonymous-fd blobs for the in-process link (ADR-398) |
| Diagnostics | `src/diag.{h,cpp}` | locations, severity, rule citations, caret output |
| Preprocessor | `src/preprocessor.{h,cpp}` | `%INCLUDE`/`%XINCLUDE` and supported preprocessor directives; diagnostics for unsupported forms |
| Lexer | `src/lexer.{h,cpp}`, `src/token.h` | rules (130)–(151); comments; composite operators; not-symbol spellings |
| Parser | `src/parser.{h,cpp}` | rules (1)–(129); keyword recognition; multiple closure; recovery |
| AST | `src/ast.h` | syntax tree |
| Types | `src/types.h` | attribute → type mapping |
| Sema | `src/sema.{h,cpp}` | scopes, declarations, defaults, typing, conversions |
| HIR | `src/hir.{h,cpp}` | typed AST lowering with explicit conversions (ADR-005); `--print-hir` |
| IR generation | `src/irgen.{h,cpp}` | LLVM IR via `llvm::IRBuilder<>` (ADR-002); consumes HIR; lowering policy dispatch for pilot operations |
| Runtime | `runtime/` | C support routines for I/O, strings, conditions, storage, and other implemented features |

### 3.1 Source input

The driver passes the source file to the preprocessor; there is no separate
source-manager phase or CLI option for source encoding or card margins. The
lexer handles the source spellings supported by the implementation, including
the three not-symbol spellings.
### 3.2 Preprocessor

Expands `%INCLUDE member;` recursively before lexing, plus the
include-once `%XINCLUDE a[, b...];` list form (quoted, bare, or
parenthesized names; repeats skip). Members resolve relative
to the containing source file; a name without an extension falls back to
`.inc`. Quoted paths are also accepted. Include paths can be supplied with
`-I` or `PLI_INCLUDE_PATH`, or discovered automatically by an upward
filesystem walk from the source root and the pli executable (ADR-188).
Directives inside comments and strings are ignored;
include cycles and missing members are diagnosed. The preprocessor also
supports the directives listed in the grammar-coverage ledger; other Chapter 9
forms are diagnosed rather than silently passed through.

### 3.3 Lexer

Produces `Word`, `Number`, `CharLit`, `BitLit`, punctuation and operators.
Two PL/I-specific obligations:

- **No keyword classification.** Keywords are recognised by the parser
  (ADR-004). The token stream for `IF IF = THEN THEN THEN = ELSE;` is nine
  words and two operators.
- **Composite operators are single words** (`**`, `||`, `>=`, `<=`, `¬=`,
  `¬>`, `¬<`, `->`), because TR §2.3.1 step 1 treats them as indivisible
  notation constants; the not-symbol is accepted as `¬`, `^` or `~`.

### 3.4 Parser

Recursive descent, one function per production group, plus precedence climbing
for expressions with the exact precedence of rules (115)–(122):

```
|  <  &  <  comparison  <  ||  <  + -  <  * /  <  ** / prefix + - ¬
```

Two features drive the design:

- **Positional keyword recognition** with bounded lookahead and speculative
  parsing plus symbol-table consultation — ADR-004.
- **Multiple closure** (TR §2.3.2.2): `END L;` closes every open block up to
  the one labelled `L`. Implemented by returning an `EndInfo` outward through
  the block-parsing functions until the owning block claims it.

Error recovery is statement-granular: a malformed statement is reported once
and the parser resynchronises on the next `;`, which suits a language whose
statements are unambiguously `;`-terminated.

### 3.5 Semantic analysis

Semantic analysis is organized into ordered passes. Declarations are collected
before uses are checked because attribute defaults and procedure signatures can
depend on declarations that appear later in the block:

1. **Block structure**: build the scope tree (external procedure, internal
   procedures, `BEGIN` blocks, `DO` groups do *not* introduce a scope).
2. **Declaration collection**: `DECLARE` (rule 9) including factored lists and
   level-numbered structures; `ENTRY`/`FILE`/label declarations; `LIKE`
   expansion; `DEFINED`/`iSUB` base resolution.
3. **Contextual declarations**: resolve names whose attributes come from
   context, such as `BASED` locators and `SET` targets.
4. **Implicit declarations**: undeclared identifiers get `FIXED BINARY` for
   initials I–N, otherwise `FLOAT DECIMAL`; implicit declarations produce a
   warning.
5. **Attribute defaults and conflict checking**: rules (14)–(43).
6. **Structure layout**: offsets and alignment for supported member types.
7. **Expression typing and conversion insertion**: the target-type algorithm
   for arithmetic (base/scale/mode/precision), string, and bit operands.
8. **Condition prefixes**: preserve supported enable/disable prefixes so
   code generation can emit or omit the corresponding checks.

This is a conceptual summary, not a promise that every rule is implemented.
The coverage ledger identifies unsupported declaration forms and conditions.

### 3.6 Runtime interface (pli_runtime)

The compiler's LLVM module calls C runtime routines for operations that are not
emitted inline. These routines form the internal `pli_*` ABI. The specific
entry points and supported data types evolve with the feature set; consult the
runtime declarations and `GRAMMAR-COVERAGE.md` rather than treating this page
as an exhaustive ABI reference.

Common runtime responsibilities include list-directed and edit-directed I/O,
character operations, condition dispatch, dynamic storage, and task/event
support. Some language forms that would use these services are still diagnosed.

String, conversion, math, code-point, and aggregate-copy operations with a
direct LLVM lowering (W1–W4c, W6) bypass the runtime call when
`--experimental-lowering=llvm` (mode selection, or the `auto` default now that
the policy table is flipped to LLVM in P5). The 8 math wrappers without
backend support keep their `pli_*` call in every mode. The runtime call path
remains available and tested in all modes.

### 3.7 The fiber scheduler

A PL/I task is a *fiber*: a stack plus the registers that switch it. The
runtime multiplexes the fibers of a program on a small pool of OS worker
threads (`runtime/rt_sched.c`, `runtime/platform/*/rt_fiber_asm.c`). This is the model
ADR-234 introduced and ADR-235 and ADR-236 refined.

| Piece | Where | What it does |
|---|---|---|
| The context switch | `runtime/platform/{posix,windows}/.../rt_fiber_asm.c` | Saves the callee-saved registers, the stack pointer and the resume address of the suspended fiber, restores the target's, and jumps. Hand-written assembly, because the compiler cannot express it. x86-64 (SysV and Win64) and AArch64 (AAPCS64). |
| The scheduler | `runtime/rt_sched.c` | The worker pool, the run queues, the work stealing, the DELAY timer heap, the park and unpark, and the fiber pool (one private spare per worker plus a tagged stack, ADR-331). |
| The lock layer | `runtime/rt_sync.c` | Locks and conditions that work on tasks rather than on OS threads. The fiber mode parks a task that cannot proceed; the legacy mode blocks the thread. |
| The stack arena | `runtime/platform/{posix,windows}/rt_plat.c` | The fiber stacks come from one reservation carved into slots, so a program with many tasks does not make many system calls. The stack grows in chunks, each with a guard page at its bottom. |
| The input broker | `runtime/rt_input.c` | A reader thread that does the blocking read on standard input, so a task that waits for input parks instead of holding its worker. |

The rules that make it work, each of them learned the hard way:

* **A task that parks belongs to the worker that parked it.** Between "the
  task decided to sleep" and "the task's registers are saved" another worker
  could pick the task up and restore a half-saved context, so an unpark hands
  the task to its owner and only its owner runs it again.
* **A task's owner is recorded before it is published.** A wakeup can arrive
  before the task reaches its park, and the unpark has to know where to put
  the task. `rt_sched_park` therefore does not re-store the owner: the wait
  path (`rt_sync.c`, `rt_input.c`, `rt_fbroker.c`) records it while it holds
  the lock that publishes the waiter, and a second store after publication
  would only race with the unparker's read. The fiber's status flag is atomic
  for the same reason: a parked fiber is marked waiting by its own worker and
  runnable by whatever thread unparks it.
* **A worker's run queue is a LIFO, and the task it spawned last is not
  stealable.** A program that spawns a task and waits for it keeps both on
  one worker; without that, every task costs an OS thread wakeup. In a
  fan-out, the worker that keeps spawning wakes a peer at most every 200 µs,
  so tasks run while the loop is still going and their stacks are recycled
  instead of one stack per task (ADR-325). The queue's head is atomic and so
  is each link: a thief reads a link while the owner is between its load and
  its compare-and-swap, and a plain field would be a data race there.
* **A worker does not sleep once MAIN has finished.** MAIN can be taken by a
  thief while it is moved from its home worker's ready list into the run
  queue, so it may finish on a peer. That peer sets `rt_main_done` and wakes
  every worker; worker 0 re-reads the flag inside its own park decision, or
  the wake can arrive just before it marks itself parked and is lost, leaving
  the program alive with no worker to end it (ADR-332).
* **A condition variable is keyed.** The event table has one condition for
  all the events, so a plain broadcast would wake every waiter for every
  task that ends. A waiter says what it waits for, and a signal wakes only
  those that said so. A waiter whose event is already complete returns on one
  acquire load, without the lock (ADR-331); the completing task's release
  store publishes its writes.
* **The fiber pool hands back a fiber once, and usually locally.** A worker
  keeps one finished fiber as its private spare, so a spawn/join cycle on one
  worker touches no shared cache line. The shared remainder is a stack whose
  head carries a generation tag: a stale pop cannot hand the same fiber to two
  tasks (ABA), because every push and pop changes the tag (ADR-331).
* **A stack that grows has to fault where the handler can run.** The kernel
  builds the exception record on the task's own stack, so the memory below
  the stack pointer that faulted must be committed. The fiber stack grows in
  chunks with a guard page at the bottom of each: the fault happens on the
  guard, and the room the kernel needs is in the chunk above it (ADR-239).
  A frame larger than a chunk moves the stack pointer past several
  boundaries before it touches one, so the handler commits every chunk
  between the top and the fault, not only the next one; on POSIX the stacks
  come from an arena of slots, so a live task's ceiling costs address space
  and not a reservation of its own (ADR-313). A new stack commits one page,
  not the whole top chunk, so an idle task maps only the page it starts on
  (ADR-324).
* **A report about a full stack cannot run on that stack.** The overflow
  report runs on an emergency stack that the handler switches to through the
  exception context, so it needs no room on the task's stack (ADR-239). On
  POSIX that emergency stack is the signal handler's alternate stack, which
  is *per thread*: every worker installs its own before it runs a task,
  because a worker that only steals tasks may be the one that overflows
  (ADR-237).
* **A blocking read is not something a fiber can wait for.** A read on
  standard input is a system call, and the fiber model has no way to park a
  task around one, so the read moved to a helper thread (ADR-238). The
  parsing stayed on the task's side, under the input lock, so a record is
  still read as a unit.

The model is the default; `PLI_TASK_MODEL=os` selects the legacy OS-thread
model, which is also the default on the platforms that have no fiber
backend. `PLI_TASK_WORKERS` sets the worker count (the default is
`min(cores, 8)`) and `PLI_TASK_STACK` the stack ceiling (8 MiB).

Two things are known not to be finished: a task that reads a *file* still
holds the worker it runs on, because a file read can block on a slow drive
and the input broker covers standard input only; and the AArch64 fiber
backend has not been run on AArch64 hardware - it is verified to assemble
and to build, but not to switch.

## 4. Data representation and ABI

| PL/I data | Representation | Notes |
|---|---|---|
| `FIXED BINARY` | `i32` or `i64`, based on precision | Scaled forms use an integer representation; see the coverage ledger for supported precision and scale cases. |
| `FIXED DECIMAL` | Scaled integer for supported precision | Scale is a compile-time property (ADR-006); this is not full decimal conformance. |
| `FLOAT` | `float`, `double`, or LLVM extended precision | Exact precision mappings depend on the declared type. |
| `CHARACTER(n)` | Byte buffer, blank padded | |
| `CHARACTER(n) VARYING` | Length plus byte buffer | Stores the current length as well as the maximum capacity. |
| `CHARACTER(n) VARYINGZ` | Length plus byte buffer (IBM extension, ADR-168) | Reuses the VARYING layout inside PL/I; a by-value C entry receives a NUL-terminated `char *`. |
| Adjustable `CHARACTER` parameter | Caller buffer plus hidden length argument | Passed by reference. |
| `BIT(n)` | Packed bytes; `BIT(1)` uses a scalar representation in expressions | Supported operations vary by context. |
| `COMPLEX` | Pair of floating-point values | The pair stores the real and imaginary components. |
| `POINTER` | LLVM pointer | |
| `OFFSET` | LLVM pointer | An opaque locator into an `AREA`; shares the POINTER representation, so a `BASED` variable may be addressed through it (ADR-170); an array of OFFSET is an array of pointers, one locator per element (ADR-312), and the AREA in `OFFSET(area)` is the default region for `ALLOCATE`/`FREE` when `IN` is omitted (ADR-317). |
| `AREA` | LLVM pointer to a runtime region | A region created at procedure entry and destroyed on exit; `ALLOCATE ... IN(area)` takes blocks from it and `FREE ... IN(area)` returns any block in any order (ADR-170); a `STATIC` region lives for the whole program (ADR-310) and an `EXTERNAL` one is a common global slot, so every module shares it (ADR-318). |
| structure | LLVM struct | Members in declaration order; `ALIGNED` (the default) uses natural padding, `UNALIGNED` emits a packed struct for C interop and its member loads/stores use `align 1` (ADR-169). |
| array | Contiguous, row-major storage | Dynamic bounds and parameter extents use runtime values. |

This table describes representation choices for supported forms, not a claim
that every listed PL/I type or attribute is complete. `PICTURE`, label
variables, and full entry descriptors remain limited or unimplemented; `AREA`
and `OFFSET` serve automatic and static regions and their locators, including
`AREA(*)` parameters, arrays of offsets, and byte offset arithmetic, while
EXTERNAL areas remain out of scope. See the coverage ledger.

**Parameter passing.** PL/I arguments are generally passed by reference: the
callee receives addresses. If an argument needs conversion, is an expression,
or is a constant, the caller materializes a **dummy argument** and passes its
address (`tests/core/procs.pli`). Adjustable arrays and character parameters
use additional hidden extent or length arguments. Internal procedures use a
static link to access enclosing automatic storage. Storage classes and
aggregate descriptors have restrictions documented in the coverage ledger.

**Linkage.** External procedures use their lower-cased PL/I name for linkage
(ADR-393: the identifier's external spelling folds to lowercase; the
internal fold stays upper-cased for case-insensitive matching). Package
exports and other naming restrictions are described in the coverage
ledger.

**Entry point.** An `OPTIONS(MAIN)` procedure is exposed through a C `main`
entry that initializes and shuts down the runtime around the PL/I procedure.

## 5. Condition handling (`ON` units)

PL/I conditions have dynamic scope and can resume after a handler runs. The
compiler implements a subset of the condition rules; non-local `GO TO` and
many condition kinds are still diagnosed.

- The implemented `ON`/`SIGNAL`/`REVERT` paths include `ERROR`, `SIZE`,
  `SUBSCRIPTRANGE`, `ZERODIVIDE`, `CONVERSION`, `UNDERFLOW`, `OVERFLOW`,
  `FIXEDOVERFLOW`, and programmer-named conditions. Check the coverage ledger
  for each condition's behavior and unsupported cases.
- Condition prefixes are resolved during compilation. Supported prefixes such
  as `(NOSIZE)` and `(NOCONVERSION)` omit the matching runtime check; they are
  not runtime switches. `(CHECK(...))` puts a check back on for its scope and
  `(NOCHECK(...))` turns the named checks off (ADR-320).
- On-unit control flow and recovery are implemented only for the supported
  condition subset. Do not assume general non-local `GO TO` or all standard
  condition actions are available.

## 6. Diagnostics

Every diagnostic carries a source location, and — where a syntactic rule is
implicated — the TR 25.084 production number, e.g.

```
tests/core/bad_attrs.pli:4:12: error: FIXED and FLOAT are conflicting attributes  [TR 25.084 rule (16)]
     DECLARE A FIXED FLOAT;
             ^
```

This is deliberate: PL/I's rule set is large and unfamiliar to most working
programmers, and a citation makes a diagnostic checkable against the spec.
`--explain <rule>` prints the TR 25.084 production for a rule number (generated
from the spec by `scripts/gen_rules.py`, so it cannot drift). A fix-it is an
insertion suggested at the caret column — e.g. `expected THEN` renders the
missing `THEN` under the offending token — for the unambiguous recovery cases
(missing `THEN`, `=`, `PROCEDURE`, or `END`). Planned: `-fdiagnostics-format=json`.

## 7. Testing architecture

| Layer | Mechanism | Status |
|---|---|---|
| IR checks | `tests/ir/*.pli` and ordered `*.check` patterns against `-emit-llvm` output; optional `.flags` sidecar supplies per-test compiler flags (e.g. `--experimental-lowering=llvm`) | Implemented |
| Execution tests | Compile and run; compare `expected/` output or check self-reported `PASS` | Implemented |
| Driver tests | `tests/driver/*.sh` scripts compile one source under multiple modes and compare outputs | Implemented |
| Diagnostic tests | `bad_*.pli` cases must fail as expected | Implemented |
| Coverage ledger | `GRAMMAR-COVERAGE.md` maps each rule to implementation notes and tests | Maintained with feature work |
| Corpus compilation, differential tests, grammar fuzzing | Proposed broader conformance tools | Roadmap; see implementation plans |
| QEMU cross-compile | `tests/driver/qemu_cross.sh` — `-emit-llvm` triple preservation + link+run under `qemu-<arch>-static` for all runtime-supported platforms (Linux musl + gnu x86_64/aarch64/arm/riscv64 with QEMU execution; Windows gnu + macOS emit-llvm only); local image `docker/Dockerfile.qemu-test`, CI on ubuntu-latest | Implemented (Phase 2: x86_64 + aarch64 + riscv64 Linux) |

## 8. Current implementation snapshot

The compiler supports procedures, control flow, arrays and structures, storage
and pointer features, conditions, input/output, selected built-ins, and
preprocessor forms. Support is deliberately partial: a construct may be
accepted only for some types or contexts, while unsupported forms produce
diagnostics. Read the matching rule row in `GRAMMAR-COVERAGE.md` before relying
on a feature. That ledger is the current source for detailed behavior; the
milestone names in older planning documents describe when work was grouped,
not the current implementation boundary.
