# Design decisions

Numbered, immutable records. Each states the context, the decision, its
consequences, and what was rejected. "M*n*" refers to the historical milestone
labels recorded in GRAMMAR-COVERAGE.md; the remaining rows are tracked in
DEFERRED-WORK.md.

---

## Topic index

ADRs are grouped by concern below. Each ADR is immutable and cross-referenced by number; see the ADR body for full context. ADRs marked "(ext)" are documented extensions not in TR 25.084.

| Topic | ADRs |
|-------|------|
| Language foundations (implementation language, IR levels, storage classes, declarations, character sets, diagnostics, testing, build tooling, rebrand) | 001, 002, 003, 004, 005, 010, 011, 012, 013, 019, 020, 042, 218 |
| Lexer, parser & preprocessor (%INCLUDE, %REPLACE, %IF, line comments, keyword recognition) | 003, 004, 071, 077, 078, 082, 083, 156 (ext), 157 (ext), 316, 327, 328 |
| Types — numeric (FIXED DECIMAL/BINARY, FLOAT, scale, overflow, conversion, constants) | 006, 014, 056, 089, 095, 096, 190, 191, 240, 282, 283, 284, 289, 343, 345, 361, 362 |
| Types — character, string & bit (VARYING, VARYINGZ, CHAR(*), SUBSTR, UNSPEC, BOOL, bit logic) | 007, 141, 142, 144, 151, 152, 153, 154, 155, 160, 161, 168, 169, 194, 196, 198, 200, 201, 205, 206, 207, 208, 245, 246, 314, 377, 378 |
| Aggregates, arrays & structures (structures, arrays, cross-sections, DEFINED, iSUB, BY NAME, LIKE, INITIAL, UNION/CELL) | 008, 033, 034, 035, 036, 037, 038, 039, 040, 041, 043, 044, 045, 046, 047, 048, 049, 050, 051, 053, 054, 055, 057, 058, 059, 060, 061, 062, 074, 090, 091, 092, 093, 107, 138, 139, 140, 145, 146, 150, 157, 163, 164, 165, 166, 167, 170, 173, 174, 175, 176, 181, 184, 185, 192, 199, 202, 203, 204, 211, 216, 241, 261, 267, 271, 303, 304, 305, 306, 307, 308, 333, 334, 335, 336, 337, 338, 339, 340, 344, 346, 347, 364, 365, 368, 373, 374, 375, 377, 378, 381, 383, 384, 385, 386, 387, 388, 389 |
| Pointers, BASED & AREA/OFFSET (POINTER, BASED, ALLOCATE/FREE, AREA, OFFSET, locators) | 063, 064, 065, 070, 171, 172, 174, 184, 243, 278, 279, 300, 301, 309, 310, 311, 312, 313, 317, 318, 319, 324, 326, 348, 349, 353, 356, 357, 372 |
| Storage classes & allocation (CONTROLLED, STATIC, AUTOMATIC, generations, freelist) | 010, 150, 152, 155, 161, 175, 176, 214, 321, 326, 356 |
| Procedures, ENTRY & parameters (ENTRY, internal procs, static links, parameters, call by ref/value, memory effects, REDUCIBLE) | 021, 022, 023, 024, 025, 026, 027, 072, 075, 094, 171, 215, 264, 268, 302, 335, 351, 359 |
| Statements & control flow (BEGIN, GO TO, DO, IF, blocks, ABNORMAL/NORMAL) | 015, 023, 172, 308, 354, 372 |
| Conditions & condition handling (ON, SIGNAL, REVERT, ONCODE, specific conditions, handler stack) | 009, 076, 080, 147, 187, 223, 263, 273, 297, 298, 299, 320, 321, 322, 323, 329, 350, 357, 379 |
| I/O — list-directed & edit-directed (GET/PUT LIST, EDIT, format items, DISPLAY) | 066, 067, 068, 069, 070, 081, 209, 287, 371, 374, 375, 376, 385, 388 |
| I/O — record & FILE (OPEN/CLOSE, READ/WRITE/REWRITE/DELETE, keyed/direct, FILE slots) | 068, 181, 285, 286, 291, 292, 342, 355, 367, 380 |
| PICTURE (picture variables, P edit item, picture parsing, sterling) | 017, 088, 209, 273, 274, 288, 290, 291, 292, 293, 294, 295, 346, 347, 371, 374 |
| Built-in functions (scalar math, complex, string, enquiries, DATETIME, TRIM/TALLY, etc.) | 072, 073, 074, 084, 085, 086, 087, 107, 148, 149, 186, 193, 195, 197, 199, 248, 260 |
| Complex numbers | 073, 074, 084, 085, 086, 182 |
| Multitasking & tasking (TASK, EVENT, fibers, scheduler, FINISH, input broker) | 016, 181, 233, 234, 235, 236, 237, 238, 239, 298, 299, 313, 322, 324, 325, 331, 332, 356 |
| Diagnostics & error messages | 019, 030, 266 |
| Testing (golden tests, rule coverage, self-checking, benchmarks) | 020, 031, 262, 280, 315, 329, 330 |
| Build tooling, driver & linking (clang driver, cmake, sysroot, in-memory link, host CRT, vendored SDK) | 042, 179, 224, 225, 226, 227, 228, 229, 232, 280, 281, 348, 349, 357, 360, 372, 398 |
| Optimization & codegen (folding, inlining, alias, LTO/PGO, MLIR, vectorization, memory effects) | 158, 179, 180, 212, 213, 214, 215, 216, 217, 240, 241, 242, 243, 244, 245, 246, 252, 253, 254, 257, 260, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 293, 314, 366 |
| Extensions (IBM Enterprise PL/I, dialect, SUBSET-G) | 156, 157, 168, 169, 193, 195, 197, 199, 230, 231, 364, 387 |
| Deprecated / renumbered ADRs (duplicate numbers, originally remote) | 192, 194, 202, 203, 204, 232, 278, 279, 259, 369, 381, 382, 383, 384 |


**Context.** The compiler must link against LLVM, whose stable API is C++.
**Decision.** C++20 for the compiler; C11 for the runtime library.
**Consequences.** Direct use of `llvm::IRBuilder`, LLVM's pass manager, and
MLIR later if wanted. The runtime stays C so it is trivially linkable into
foreign environments and has no C++ runtime dependency.
**Rejected.** Rust with `llvm-sys`/`inkwell` (FFI churn against a moving LLVM
C++ API, and the C API omits much of what we need); OCaml (excellent for the
front end, poor LLVM story); self-hosting in PL/I (attractive as a stunt,
disastrous for contributor supply).

---

## ADR-002 — LLVM interface: textual IR now, C++ API from M1

**Context.** M0 must build and run in an environment with `clang` but no LLVM
development libraries and no CMake.
**Decision.** M0 emits textual LLVM IR and invokes `clang` to
assemble/optimize/link. All emission goes through the `IRGen`/`Val` interface
in `src/irgen.h`.
**Consequences.** Zero build dependencies, and the emitted IR is human
readable, which is a real debugging asset early on (`plic -emit-llvm`). Costs:
no in-process verification, no access to LLVM analyses, string-formatting
overhead.
**Migration.** M1 re-implements the *bodies* of `IRGen`'s methods against
`llvm::IRBuilder<>` (`Val::reg` becomes `llvm::Value*`); parser and sema are
untouched. The M0 textual emitter is retained behind `--emit-textual-ir`
because it is useful in tests.
**Rejected.** Emitting C (loses precise control of overflow/EH); a bespoke
backend (decades of work); MLIR as the *only* level (valuable for the aggregate
dialect later, overkill for scalars now).

---

## ADR-003 — Hand-written lexer and parser

**Context.** PL/I is not LL(k) or LALR(k) in any comfortable sense: no reserved
words, statements distinguished only by their leading keyword *in context*,
declarations whose meaning depends on attribute sets, and an `IF(3)=5;` /
`IF (X)=1 THEN` ambiguity that needs unbounded lookahead or symbol knowledge.
**Decision.** Hand-written recursive-descent parser with precedence climbing.
**Consequences.** Full control over lookahead, speculation, and error recovery;
diagnostics can cite rule numbers; no generator in the build.
**Rejected.** Bison/ANTLR: both need lexer feedback hacks for keywords, and
their error recovery would be worse than statement-level resynchronisation for
a `;`-terminated language. GLR/Earley: general enough, but the ambiguity
resolution rules would still have to be written by hand, and performance and
diagnostics suffer.

---

## ADR-004 — Keyword recognition: positional, with bounded speculation

**Context.** TR 25.084 defines keywords as *notation constants*, not reserved
words. `DECLARE IF FIXED BINARY(31); IF = 1; IF IF = 1 THEN ...` is legal.
**Decision.** The lexer never classifies words. The parser applies, in order:

1. **Position.** Only in statement-initial position (after label prefixes and
   condition prefixes) is a word a candidate statement keyword; only in
   operator position are the 48-character-set words operators.
2. **Bounded lookahead** (implemented, M0). `WORD =` and `WORD ( … ) =` are
   assignments; anything else with a keyword spelling is that keyword.
3. **Speculative parse** (M1). Where 1–2 remain ambiguous, parse both
   alternatives on a saved token position and keep the one that succeeds;
   prefer the interpretation consistent with the symbol table (a declared
   variable named `IF` biases towards assignment).

**Consequences.** `tests/core/keywords.pli` compiles and runs, using `IF`, `THEN`,
`ELSE`, `DO`, `END`, `PUT` as variables. Keyword-position parsing is a single
predicate (`atStmtKeyword`), so the rule is stated once.
**Rejected.** Reserving keywords (rejects valid PL/I, and legacy code does use
`DATE`, `TIME`, `COUNT`, `LINE` as variables); lexer feedback from the symbol
table (fragile, and wrong for implicit declarations that do not exist yet).

---

## ADR-005 — Four-level IR: AST → HIR → MIR → LLVM IR

**Context.** PL/I semantics that LLVM cannot represent: aggregate expressions,
`BY NAME` assignment, conversion lattice, condition enable-state, descriptors,
`DEFINED`/`iSUB` overlays.
**Decision.** HIR = PL/I with everything implicit made explicit (conversions,
descriptors, on-unit establishment, loop semantics), still structured.
MIR = scalarised, PL/I-free, explicit checks and temporaries, CFG with EH
regions.
**Consequences.** Each optimization has an obvious home (OPTIMIZATION.md);
aggregate loops can be fused before LLVM sees them; conversions fold once.
Cost: two extra data structures and their maintenance.
**Rejected.** AST → LLVM directly (M0's approach; does not scale past scalars);
a single "mid" IR (either too abstract for checks or too low for aggregates).

---

## ADR-006 — Decimal arithmetic: statically scaled binary integers

**Context.** `FIXED DECIMAL(p,q)` is pervasive in real PL/I (money), and its
arithmetic has *exactly specified* result precision/scale rules. Y33-6003 also
defines a `FIXED` division whose result scale surprises newcomers
(`7/2 = 3.5`).
**Decision.** Represent `FIXED DECIMAL(p,q)` with p≤18 as an `i64` holding the
value scaled by 10^q, with p and q compile-time properties; p≤38 uses `i128`;
larger uses packed BCD with runtime helpers. Precision/scale of every operation
is computed at compile time; rescaling is explicit multiply/divide by powers of
ten. `SIZE`/`FIXEDOVERFLOW` checks compare against the declared precision.
**Consequences.** Decimal arithmetic becomes ordinary integer arithmetic that
LLVM optimizes well (constant folding, strength reduction, vectorisation),
while remaining exact. Division needs care: the result scale is derived from
the rules, then the quotient is computed with a widening multiply.
**M0 deviation.** Only scale 0 is implemented; scaled declarations are
diagnosed. `/` and `**` are evaluated in floating point, which reproduces the
observable result for the common `I = 7/2` case (truncation on assignment) but
is *not* the specified behaviour and is fixed in M2.
**Rejected.** Packed BCD everywhere (slow, defeats LLVM); binary floating point
for `DECIMAL` (wrong: 0.10 is not representable, and PL/I programs depend on
exact decimal); IBM zoned decimal in registers (no hardware support off-Z).

---

## ADR-007 — Varying strings: inline length prefix, descriptors at boundaries

**Context.** `CHARACTER(n) VARYING` has a maximum length fixed at declaration
and a current length that changes.
**Decision.** In storage: `{ i32 current_length, [n x i8] data }`. Across
parameter boundaries and for `CHARACTER(*)`: a descriptor `{ ptr, i32 }`.
**Consequences.** No heap traffic for the overwhelmingly common automatic case;
SROA promotes short strings into registers; the length is one load. Passing a
`VARYING` argument by reference exposes the same layout, as PL/I requires
(the callee may assign to it).
**Rejected.** Heap-allocated string objects (allocation per assignment,
lifetime problems with `BASED` storage); NUL termination (PL/I strings may
contain NUL, and length is O(1) information we already have).

---

## ADR-008 — Aggregates: static layout, descriptors only when necessary

**Context.** Arrays and structures may have constant or dynamic extents, may be
`ALIGNED`/`UNALIGNED`, and may be passed to procedures expecting `*` extents.
**Decision.** Compute layout statically whenever bounds and lengths are
constants; emit LLVM aggregate types so that LLVM's own analyses apply. Emit a
dope vector (bounds, multipliers, element descriptor) only for: dynamic
extents, `CONTROLLED`/`BASED` allocations with `*`, parameters declared with
`*`, and `LIKE`-cloned aggregates whose base is dynamic.
**Consequences.** The common `DECLARE A(100) FIXED BIN(31);` becomes
`[100 x i32]` with all subscripting visible to LLVM.
**Rejected.** Descriptors everywhere (uniform but pessimises the common case
and blocks vectorisation).

---

## ADR-009 — Conditions: runtime handler stack + compile-time enable-state

**Context.** `ON` units are dynamically scoped and can be left by a non-local
`GO TO`; prefixes enable/disable computational checks lexically.
**Decision.** Handler establishment is a runtime stack, touched only by blocks
containing `ON`/`REVERT`. Enable-state is resolved entirely at compile time and
governs whether a check is emitted. Non-local exits use LLVM
`invoke`/`landingpad` cleanups plus `pli_goto_nonlocal`; `LABEL` values carry a
frame pointer.
**Consequences.** Programs that establish no handlers pay nothing; disabled
checks vanish; the optimizer sees ordinary branches and can hoist them out of
loops.
**Rejected.** `setjmp`/`longjmp` per block (kills optimization across the
block); a flag word tested at each operation (defeats the point of lexical
prefixes); mapping every condition onto C++ exceptions (wrong semantics: PL/I
on-units *resume* by default rather than unwind).

---

## ADR-010 — Storage classes

**Context.** `AUTOMATIC`, `STATIC`, `CONTROLLED`, `BASED`, plus `AREA`.
**Decision.** `AUTOMATIC` → `alloca` (SROA-friendly). `STATIC` → LLVM globals,
`internal` unless `EXTERNAL`. `CONTROLLED` → runtime-managed generation stack
(`pli_ctl_push/pop`), since `ALLOCATE` on an already-allocated variable pushes
a new generation. `BASED` → no storage; references are `ptr` + offset
arithmetic. `AREA` → a runtime sub-allocator inside the area's bytes so that
`OFFSET` values stay valid when the area is assigned or written to a file.
**M0 deviation.** Variables of the *external* procedure are given static
storage so internal procedures can reach them without a static link. This is
observationally equivalent unless the external procedure recurses, which M0
does not support. M1 introduces static links and makes them `AUTOMATIC`.
**Rejected.** Making everything static (breaks `RECURSIVE`, tasking, and
reentrancy); heap-allocating automatic storage (needless cost).

---

## ADR-011 — Implicit and contextual declarations are implemented, not banned

**Context.** Y33-6003 declares undeclared identifiers implicitly (initial
letters I–N → `FIXED BINARY`, otherwise `FLOAT DECIMAL`). This is a notorious
source of bugs but is *required* to compile legacy code.
**Decision.** Implement faithfully; warn by default; provide
`--strict-declare` to make it an error.
**Consequences.** Legacy code compiles; new code can opt into safety. The
warning text names the attributes chosen, which is what a reader needs.
**Rejected.** Silence (unhelpful); hard error by default (rejects valid PL/I).

---

## ADR-012 — Multiple closure via outward propagation

**Context.** TR §2.3.2.2: `END L;` closes every block up to the one labelled
`L`; an unlabelled `END` closes the innermost.
**Decision.** Block-parsing functions return an `EndInfo`; a block that does
not own the label re-propagates it to its parent. A `pendingEnd_` slot carries
the information across statement-level returns.
**Consequences.** ~20 lines, no backtracking, and the error "END label 'X' does
not match any open block" falls out naturally. Verified by
`tests/core/loops.pli`, where one `END OUTER;` closes two nested groups.
**Rejected.** Post-hoc AST surgery (loses the diagnostic); requiring labels
(non-conforming).

---

## ADR-013 — Character sets: UTF-8 default, 48-char and EBCDIC as modes

**Context.** Source may arrive as EBCDIC card images using the 48-character
set, or as modern UTF-8 files.
**Decision.** Default: UTF-8, free-form, 60-character set, with `¬` accepted as
`¬`/`^`/`~`. `--charset=48` enables the operator words as reserved and the
substitution rules; `--source-encoding=ebcdic` and `--margins=m,n` handle card
images. Character *data* is bytes; `--data-encoding` selects the collating
sequence used by comparisons and `PICTURE` validation.
**Consequences.** The M0 lexer already accepts both not-symbol spellings and
the operator words in operator position (`tests/core/arith.pli`).
**Rejected.** UTF-8-only (cannot read the corpus); making the 48-character
words unconditionally reserved (would break 60-char programs using `OR` as a
variable).

---

## ADR-014 — `/` and `**` in M0 are floating point

**Context.** Exact `FIXED` division requires the precision/scale machinery of
ADR-006, which M0 does not have.
**Decision.** Evaluate `/` and `**` in `double` during M0; document it.
**Consequences.** `I = 7/2` yields 3 (truncation on assignment) and
`PUT LIST(7/2)` prints 3.5 — both match PL/I. Results diverge for values beyond
53 bits of significand and for exact decimal scales. M2 replaces this.
**Rejected.** Integer division (wrong: PL/I's `7/2` is 3.5, and
`PUT LIST(7/2)` must print 3.5); refusing to compile `/` (useless wireframe).

---

## ADR-015 — Statement-level error recovery

**Decision.** On a syntax error: report once with the rule number, skip to the
next `;`, continue. Sema errors do not stop analysis of sibling statements.
**Consequences.** One bad statement yields one diagnostic, not a cascade —
visible in `tests/core/bad_attrs.pli`, which reports five independent declaration
errors in one run.
**Rejected.** Panic-to-`END` (loses too much); error productions in a grammar
generator (n/a per ADR-003).

---

## ADR-016 — Multitasking deferred to M9, with a thread-based design

**Context.** `TASK`, `EVENT`, `PRIORITY`, `WAIT` (rules 79, 82, 94) are in the
1968 language.
**Decision.** Defer. When implemented: PL/I tasks map to OS threads;
`EVENT` variables to a condition-variable + state pair; `PRIORITY` to a
best-effort thread priority; the condition handler stack and `CONTROLLED`
generation stacks become thread-local; `ABNORMAL` data becomes `volatile`-like
(no cross-task caching).
**Consequences.** Everything the runtime does before M9 must be written so
these can be made thread-local without touching generated code.
**Rejected.** Green threads (would need our own scheduler and blocking-I/O
shims); dropping tasking (it is part of the specified language).

---

## ADR-017 — `PICTURE` is compiled, not interpreted

**Context.** A picture specification (rules 146–148) is a small program:
digit positions, zero suppression, drifting signs, insertion characters,
scaling factor, sterling fields.
**Decision.** Sema parses each distinct picture once into a *field program*;
codegen either calls a generic runtime interpreter (cold paths) or emits a
specialised routine (hot paths, monomorphic pictures).
**Consequences.** Edit-directed I/O and numeric-character assignment share one
implementation; common pictures like `'ZZZ,ZZ9.99'` become straight-line code.
**Rejected.** Interpreting the picture string at every use (slow and repeats
parsing); rejecting `PICTURE` (it is central to PL/I's business use).

---

## ADR-018 — `DEFINED` and `iSUB` overlays are address computations plus alias metadata

**Context.** `DEFINED` overlays one declaration on another's storage; `iSUB`
defining applies a subscript transformation (`DECLARE Y(5) DEFINED X(2*1SUB)`).
The `iSUB` dummy variable is a genuine part of the concrete syntax — rule (134),
`isub ::= integer SUB`.
**Decision.** Resolve the base reference in sema; represent a defined reference
as an address computation over the base; record the overlay in an alias-set
graph exported to LLVM as `!alias.scope`/`!noalias` metadata so the optimizer
knows the two names touch the same bytes.
**Consequences.** No copying, correct aliasing, and `iSUB` transformations
become ordinary index arithmetic that LLVM can simplify.
**Rejected.** Copy-in/copy-out (wrong semantics); treating everything as
may-alias (pessimises the whole procedure).

---

## ADR-019 — Diagnostics cite specification rules

**Decision.** Diagnostics carry `[TR 25.084 rule (n)]` where a production is
implicated, and Y33-6003 section names where semantics are.
**Consequences.** Reports are auditable against the spec; the "not implemented
in this stage" messages double as a machine-checkable to-do list — grep the
sources for rule numbers to find gaps.
**Rejected.** Opaque error codes (require a manual to decode).

---

## ADR-020 — Testing: execution tests plus a rule-coverage matrix

**Decision.** Every feature lands with (a) an execution test whose stdout is
diffed, (b) a diagnostic test if it can fail, (c) an entry in
GRAMMAR-COVERAGE.md. Later: IR golden tests, corpus compilation over
`references/code/**`, grammar-directed fuzzing, differential testing against
another PL/I implementation.
**Consequences.** Coverage is measured against the *specification*, not against
our own code.
**Rejected.** Unit tests alone (they would not catch semantic drift in
codegen); relying on the corpus alone (it does not exercise dark corners like
`iSUB` defining or multiple closure).

---

## ADR-021 — External C entries: `DECLARE … ENTRY` and by-reference calls

**Context.** PL/I must be able to call procedures written in C (architecture
goal 4: "interoperate with C ABIs"; `OPTIONS(BYVALUE)` / C-interop attributes
are M9). Rule (38) `ENTRY` was "not implemented in this stage".

**Decision.** `DECLARE name ENTRY ( t1, … tn )` declares an external entry: a
`ProcName` symbol with no PL/I body whose C symbol is resolved at link time.
Because the lexer uppercases identifiers but C names are case-sensitive (and
usually lowercase), the `EXTERNAL('symbol')` extended form spells the exact C
symbol (the z/OS PL/I ILC convention); without it the default is the
upper-cased identifier. Codegen emits a forward `declare` (one `ptr` per
parameter) and a `CALL` passes each argument **by reference** (the PL/I
default), so the C callee receives pointers — matching how an `ENTRY`
descriptor parameter is passed. A `-c` flag compiles a unit to a relocatable
object so a PL/I program can be linked against C objects (and a PL/I library
unit against a foreign `main`).

**Consequences.** PL/I can call C functions in a separate compilation unit,
linked together with `libpli` (test `tests/core/cinterop.{pli,c}` calls a
lowercase `c_set` via `EXTERNAL('c_set')`). `ENTRY` parameters may also be
passed as expressions via a dummy argument, like any PL/I by-reference call.
`RETURNS` (function values), full descriptors, and `USES`/`SETS` remain M2;
`OPTIONS(BYVALUE)` for value-passing is M9.
**Rejected.** Implicit external entries (any undeclared `CALL` target) — this
would mask typos and break the "diagnose, never silently accept" invariant;
keeping the `@PLI_` prefix on entry symbols (breaks the C symbol name match);
blindly lower-casing every imported symbol (would make an upper-case C
function unreachable).

---

## ADR-022 — Function procedures: scalar results by value

**Context.** M1's exit criterion is a recursive `FACTORIAL` function. Rule (34)
`RETURNS` was "not implemented in this stage". A function procedure needs a
calling convention for its result and a rule for what `RETURN(value)` means
(rule (81)).

**Decision.** `PROC [...] RETURNS(t)` marks a function procedure whose result
type `t` is the scalar computational type carried by its symbol and by
`Expr::Call`. The result is returned **by value in a register** of LLVM type
`t.llvmTy()` (`i32`/`i64`/`double`/`i8` for `BIT`); `RETURN(value)` converts the
expression to `t` and `ret`s it, and a function falling off its end returns a
zero value. Arguments stay **by reference** like any PL/I procedure, so a
recursive call passes a fresh dummy alloca for each by-value argument and reads
its parameter through the per-frame pointer — recursion needs no static link.
`RETURN(value)` is an error in a non-function procedure, and a function
procedure must contain a `RETURN(value)` (diagnosed, invariant 2).

**Consequences.** Recursive and mutually-referential scalar functions run
(`tests/core/func.pli`). Character-valued results are **not** yet supported —
they are diagnosed in codegen (ADR-021 kept them pending); a later milestone
will return strings via an sret descriptor or an out-parameter. By-value
parameters (`OPTIONS(BYVALUE)`) remain M9.

**Rejected.** Returning character values through the same register path (a
`char[n]` is not a first-class return type and would silently truncate); and
allowing a function to fall off without a value (would violate invariant 2).

---

## ADR-023 — `BEGIN` blocks are lexical scopes over a flat storage model

**Context.** Rule (68) `BEGIN` executed but shared the enclosing procedure's
scope: a name declared inside a block collided with an outer one ("already
declared in this block", rule (9)) and never leaked — but also could not
shadow. The plan assigns `BEGIN` "own scope in M1".

**Decision.** A `BEGIN` block opens a **child scope for name resolution only**:
names declared inside are visible in the block, shadow outer names of the same
spelling, and do not leak out. Storage, however, stays **flat** per ADR-010 —
block variables are still allocated at function entry (AUTOMATIC) or as module
globals (STATIC), not deallocated at block exit. Shadowed names therefore get
disambiguated `irName`s (a numeric `$N` suffix) so two same-spelled variables
map to distinct storage, resolved by lexical lookup.

**Consequences.** `tests/core/begin.pli` pins shadowing and outer-variable
preservation; an inner declaration no longer errors as a duplicate. There is no
run-time deallocation at block exit, so a block does not bound an automatic
variable's lifetime — a known simplification over full PL/I block activation
(M1's static-link work will revisit it). `INITIAL` on a nested-block variable
is still served by the existing static/automatic initialisation paths (flat
storage); block-entry initialisation of AUTOMATIC storage is deferred.

**Rejected.** Allocating (and deallocating) a fresh activation per `BEGIN`
block — the flat model keeps codegen simple and matches the M0 storage
simplification of ADR-010.

---

## ADR-024 — `SUBSTR` as a pseudo-variable is a runtime write into the source string

**Context.** Rule (86) allows a *reference* on the left of `=`. The M2 plan
lists `SUBSTR` as a pseudo-variable, i.e. `SUBSTR(v, i, n) = x` must overwrite
part of the character variable `v` in place.

**Decision.** The parser already routes `WORD ( … ) =` to an assignment (its
`looksLikeAssignment` lookahead), so no parse change is needed. Sema restricts
the target to a SUBSTR call whose first argument is a modifiable character
variable. Codegen lowers the pseudo-variable to a runtime call
`pli_substr_assign(dst, dstcap, start, len, src, srclen)` that writes up to
`len` characters of the RHS into `dst` at the 1-based position, blank-filling
the tail when the RHS is shorter.

**Consequences.** Only the fixed-length `CHARACTER` and (via the shared data
pointer) `VARYING` forms are served; substring bounds past the end of the
variable clip rather than raise `SUBSCRIPTRANGE` (that is M3). `SUBSTR` on the
right of `=` is unaffected — it is the ordinary built-in.

**Rejected.** Building a general pseudo-variable infrastructure (other
pseudo-variables, or targets that are arbitrary expressions) — KISS, one
pseudo-variable now; the runtime call keeps codegen simple.

---

## ADR-025 — A program-level scope makes sibling external procedures callable

**Context.** Pass 1 of sema declared a procedure's name only in its *parent's*
scope (`if (outer)`), so a name at the top level was never registered: external
procedures could not call each other, only nested ones could. This blocks the
entry-namelist feature (rule (3)) — a two-entry-point external procedure is
unusable if the MAIN procedure cannot reach it.

**Decision.** Introduce a single program-level `rootScope_`. Every external
procedure (no parent) is declared there, and every external procedure's own
scope takes `rootScope_` as its parent. Nested procedures are unchanged: they
stay in their parent's scope and can still reach the root through the chain.
Each entry-namelist name (rule (3)) is declared in the same scope as its
procedure, resolving to the same `Proc`; codegen emits an internal LLVM alias
per extra name so the symbol exists.

**Consequences.** Sibling external procedures can call each other — correct
PL/I behaviour, previously missing. `multientry.pli` pins a two-entry-point
procedure callable by both names from MAIN. All existing tests still pass;
lookup order (own scope before parent before root) preserves shadowing.

**Rejected.** Keeping external procedures mutually invisible (blocks the M1
exit criterion); or emitting one function body per entry name with no shared
scope (duplicates logic and still cannot be called from a sibling).

---

## ADR-026 — `ENTRY` statements: a shared impl split into entry-point segments

**Context.** The `ENTRY` statement (rule (56)) `label: ENTRY (params)
[RETURNS(type)]` declares an alternate entry point into a procedure, with its
own parameters and result type; a call through that name starts executing at
the `ENTRY` and continues to the end of the body. Naive codegen — one LLVM
function per entry point — cannot share the procedure's locals across entries,
since LLVM cannot jump between functions.

**Decision.** When a procedure contains any `ENTRY` statement, emit one shared
implementation function `@PLI_<name>.impl` carrying the whole body, split into
segments (the procedure's start, then one segment per `ENTRY` in order). The
impl takes the *union* of every entry point's parameters (by-reference `ptr`,
deduplicated by symbol) plus an `i64` entry selector; its entry block switches
on the selector to the matching segment, and segments fall through in body
order. Each entry name (the procedure's own names and each `ENTRY` label) is a
small thunk with that entry point's exact signature that tail-calls the impl,
forwarding its own arguments and `undef` for the other union slots, then
returns the result. Entry-namelist aliases (rule (3)) point at the procedure's
segment-0 thunk. A `CALL`/function reference to an `ENTRY` name resolves to
that name's thunk and its parameters.

**Consequences.** Locals stay as allocas in the impl and are shared across
segments; each entry point has its own calling convention; every existing test
still passes. `entry.pli` pins a function with two entry points reachable
through either name. Two limitations are diagnosed rather than silently
accepted: the impl returns one type, so a mixed return type across entry
points is rejected (rule (56)); a segment that reads a parameter not supplied
on its entry path sees `undef` — the PL/I "unused parameter" case, left to the
programmer.

**Rejected.** One LLVM function per entry chained by tail calls (locals would
need promotion to globals or threaded pointers); or one function per entry
with no shared body (duplicates logic and cannot share storage).

---

## ADR-027 — Static links make internal procedures reach enclosing automatic storage

**Context.** ADR-010's M0 deviation gave external-procedure variables static
(global) storage so internal procedures could reach them without a static
link. That is observationally equivalent only when the external procedure
never recurses: with shared globals, a recursive external procedure's internal
procedures read the *deepest* activation's copy of an enclosing variable, not
their own — reproduced by a recursive function whose internal helper reads an
enclosing `v` after the recursion, returning 0 instead of the correct sum.

**Decision.** Remove the deviation: every procedure's variables are now
`AUTOMATIC` (LLVM `alloca`), so each activation owns its own copy and external
procedures are reentrant. An internal procedure that (directly or through its
own internal procedures) references a variable of an enclosing procedure is
given one *static-link* parameter per such variable — a pointer to that
variable in the enclosing activation. The caller supplies a link as its own
address when it owns the variable, or re-threads its own link for a variable
owned higher up. `IRGen::addressOf` routes a reference to an enclosing variable
through the link. The environment each procedure needs is computed bottom-up
in sema (`Proc::env`). Links are appended after the ordinary parameters in the
signature and after the arguments at every call site (CALL, function
references, and the `ENTRY`-statement impl/thunks).

**Consequences.** Reentrant external procedures with internal helpers behave
per spec (`tests/core/staticlink.pli`); `INITIAL` on these now-automatic
variables is a per-activation prologue store, so the STATIC global path's
type-aware literal handling moved into `IRGen::emitInitials`. A procedure that
has no enclosing variables gains no link — zero overhead. One case is
diagnosed unimplemented rather than silently miscompiled: a "cousin" call in
which a procedure reaches a variable owned by a non-adjacent procedure between
itself and the callee (rule (8)).

**Rejected.** A display (an array of frame pointers) — more machinery than the
M1 case needs; promoting enclosing variables to globals again (reintroduces the
reentrancy bug); heap-allocating automatic storage (needless cost).

---

## ADR-028 — `--explain`: rule productions generated from the spec

**Context.** Diagnostics cite TR 25.084 rule numbers; a user wants to look up a
cited rule without opening the spec. The productions live only in
`TR25.084-concrete-syntax.md`, and AGENTS.md forbids duplicating spec text into
the codebase by hand.
**Decision.** `--explain <rule>` prints a production's formal text from a C++
table that `scripts/gen_rules.py` extracts from the spec at build time
(`build/rules.cpp`). The spec stays the single source of truth; a regeneration
cannot drift from it. Only the formal grammar lines inside the code fences are
extracted; the surrounding prose (including ⚠ OCR-caveat notes) is left in the
spec, so `--explain` points the user at the rule without re-stating the prose.
**Consequences.** The build needs `python3` and the spec present at build time
(both already true in-repo). Driver tests (`tests/driver/*.sh`) were added to
`run_tests.sh` to cover a driver-level feature the `.pli` harness cannot.
**Rejected.** Hand-maintaining a rule table (duplicates the spec, drifts);
reading the spec file at runtime (requires the spec on the installed system,
and couples the binary to a repo path).

---

## ADR-029 — HIR as a field-for-field AST mirror plus explicit `Convert` nodes

**Context.** ADR-005 places an HIR between sema and codegen; the M1 plan asks
for it "initially as a thin mirror of the AST, plus `--print-hir`", and a later
decision adds explicit conversions. Sema annotates the AST in place (types,
symbols), so the lowering runs after sema and before IRGen.
**Decision.** HIR (`src/hir.h`) mirrors the AST node-for-node (same kinds and
fields), lowering (`src/hir.cpp`) copies the typed AST into it, and IRGen
consumes HIR. A new `Convert` node marks every implicit scalar conversion that
IRGen would otherwise apply inline (assignment, return, DO bounds, call args,
and the MIN/MAX/MOD/MULTIPLY/DIVIDE/PRECISION/ROUND built-in operands); `Convert`
is emitted by `emitExpr` through the existing conversion helper. Symbols keep
pointing at the still-alive AST procedures/entries — names mirror exactly, so
callee resolution is unchanged; each `HProc` carries a `src` back-pointer for
the rare AST↔HIR owner comparison.
**Consequences.** `plic --print-hir` shows the lowered, conversion-explicit
program; runtime behaviour is unchanged (a Convert wraps exactly where IRGen
already converted). Lowering mutates no AST. Cost: a parallel node set and its
maintenance.
**Rejected.** Making HIR a distinct, more abstract IR now (that is the MIR
milestone, M8); rewriting sema to build HIR directly (far beyond the M1 "thin
mirror" scope); dropping the mirror and keeping IRGen on the AST (leaves no
inspectable HIR for later passes to hang off).

---

## ADR-030 — Fix-its: insertions threaded through `Diags`, rendered at the caret

**Context.** The M1 diagnostics scope is "fix-its, `--explain <rule>`".
`--explain` is ADR-028. A fix-it should tell the reader what to type to repair
the error. Most syntax-recovery cases in this parser are *insertions* of a
missing token at the current token's position — `expected THEN`, `expected '='
in assignment statement`, `expected PROCEDURE after entry name`, and the EOF
case `missing END for '<name>'`.

**Decision.** `Diags::error`/`warn` gain one optional `replace` argument: the
text to insert at the diagnostic's location. `Diags::emit` renders it on a line
below the caret, padded to the same column, so the suggested text sits exactly
where it goes (clang-style "insert here"). Only unambiguous single-token
insertions carry a fix-it; a fix-it is only rendered where a real source line
exists (the EOF `missing END` case is guarded the same way the caret is).
Muted speculative-parse probes (ADR-004 step 3) never render fix-its because
they return before `emit`.

**Consequences.** `tests/driver/fixit.sh` checks that the four recovery cases
render their suggested token. Fix-its stay one-argument-simple; there is no
general replacement-span or multi-edit machinery yet. `-fdiagnostics-format=json`
(ARCHITECTURE §6) remains planned.
**Rejected.** A structured fix-it object with spans and kinds (a replacement of
an existing range, or a note attached to a *different* location) — more
machinery than the current recovery cases need; building it now would be
speculative (KISS).





---

## ADR-031 — IR golden tests: a dependency-free FileCheck-style matcher

**Context.** M1's exit criterion is "IR golden tests in place", and ARCHITECTURE
§7 lists them at M1, but no harness existed. A golden *diff* of emitted IR is
brittle — LLVM IR changes with version and optimization level. The plan names
"FileCheck-style matching" (ordered pattern checks, not whole-file diffs). The
LLVM install ships a `FileCheck` binary, but relying on it adds a test-time
dependency whose exact path is LLVM-version-specific (like `clang`).

**Decision.** A new `tests/ir/` group: each `<name>.pli` is compiled with
`plic -emit-llvm -o <out>/<name>.ll`, and a companion `<name>.check` holds
`CHECK: <regex>` directives matched **in order** against the IR by a minimal
matcher (`ir_match` in `tests/run_tests.py`). The matcher is dependency-free
(Python `re`); a FileCheck regex block `{{...}}` becomes a Python group
`(?:...)`, and the rest of the line is a Python regex. A new `ir` test kind in
the runner emits IR and applies the checks. `tests/ir/init.pli`, `arith.pli`,
`func.pli` (the recursive-factorial exit criterion) and `ifelse.pli` pin the
initial-value store, integer add/sub, signed compare + branch, and recursion.

**Consequences.** Codegen that silently drops work (e.g. an INITIAL never
reaching a store — the CONTRIBUTING worked example) fails the suite. No new
build or test dependency; the `.check` files double as documentation of the
expected IR shape. M1's exit criterion is now met.
**Rejected.** Whole-file IR diffs against `expected/*.ll` (brittle across LLVM
versions); invoking the `FileCheck` binary (an extra, version-pinned dependency
for what a few dozen lines of Python do).

---

## ADR-032 — Single source of truth for the pli_* runtime ABI

**Context.** Every runtime entry point's signature was hand-written twice: as a
C prototype in `runtime/pli_rt.h` and as an LLVM function type at each
`runtimeFn(...)` call site in `src/irgen.cpp`. A change to one side (a new
parameter, a different return type) could silently drift from the other,
producing IR that mismatches the C ABI at link time.

**Decision.** One table, `runtime/pli_rt_abi.def`, is the sole home of each
`pli_*` signature, written as type tokens (`VOID I64 I32 I8 DOUBLE PTR CPTR`).
Two consumers expand it by `#include` with redefined macros:
`runtime/pli_rt.h` maps the tokens to C types and emits prototypes;
`src/irgen.cpp` maps them to LLVM types and builds declarations. A function
with no parameters is written with a single `VOID` argument, which each
consumer drops. `irgen.cpp`'s `runtimeFn(name)` now looks up the signature
from the table instead of taking it from the caller, and `intrinsicFn(name,
ret, args)` is the narrow escape hatch for non-ABI LLVM builtins
(`llvm.pow.f64`, `llvm.fabs.f64`). The Makefile's `-MMD -MP` on the runtime
objects records the `.def` as a header dependency, so a signature change there
rebuilds both the C runtime and the code generator.

**Consequences.** The C ABI and the emitted IR cannot drift: one edit in the
`.def` propagates to both. `runtimeFn` call sites lose the error-prone explicit
signature. `pli_*` symbols not yet emitted (e.g. `pli_signal_error` for M5) live
in the table ahead of use, keeping it the complete ABI contract.
**Rejected.** Keeping two hand-written lists (drift, the original problem);
deriving one side from the other in a build script (a third source of truth for
the same information); having irgen read the `.def` at runtime (overkill — the
macro-expansion gives compile-time checking with zero cost).

---

## ADR-033 — Fixed-size arrays: static layout, scalar elements, SUBSCRIPTRANGE interim

**Context.** M2 begins with arrays (rules (12),(13),(126)). ADR-008 already
fixes the representation: constant bounds become an LLVM aggregate
(`DECLARE A(100) FIXED BIN(31);` → `[100 x i32]`), with dope vectors only when
bounds are dynamic. The first slice must decide how to lay out that aggregate,
which element types it serves, and how out-of-range subscripts are handled
before condition handling (M4) provides `ON SUBSCRIPTRANGE`.

**Decision.** A fixed-size array is stored as `[N x elemTy]` where `N` is the
upper bound and `elemTy` the element's scalar LLVM type (per ADR-008); the lower
bound defaults to 1 (a `(lb:ub)` bound pair is honoured). One dimension per axis
is served in this slice — a multi-axis declaration is diagnosed as rule (13).
Only scalar (numeric and `BIT(1)`) element types are served; a character-element
array is diagnosed as rule (12), never silently miscompiled (invariant 2).
`INITIAL` on an array (iteration factors) is diagnosed as rule (26). A
subscripted reference `A(i)` (rule (126)) lowers to a GEP with index `i - lb`;
a constant subscript is range-checked at compile time, and a runtime index is
guarded by an emitted check that calls a new `pli_subscript_oob` runtime helper,
which prints a `SUBSCRIPTRANGE` message and exits. The interim is a hard abort
because conditions are M4; ADR-009's handler mechanism replaces it when `ON
SUBSCRIPTRANGE` is implemented.

**Consequences.** Common vector/table programs compile and run with bounds
checking on (the M2 exit criterion). Out-of-range constant subscripts are caught
at compile time; out-of-range runtime subscripts stop the program deterministically
instead of corrupting memory. The dope-vector path (ADR-008) is deferred to
dynamic bounds and `*` extents. **Rejected.** Dope vectors for this slice
(unneeded for constant bounds); servicing character element arrays before the
string-addressing machinery is wired (incomplete and unsafe); silently skipping
bounds checks to gain speed before condition handling exists (invariant 2).

---

## ADR-034 — Array attribute built-ins `LBOUND`/`HBOUND`/`DIM`: compile-time constants

**Context.** ADR-033 serves fixed-size single-axis scalar arrays (rules
(12),(13),(126)). The next M2 increment (IMPLEMENTATION-PLAN) is the common array
built-ins `SUM`, `PROD`, `ANY`, `ALL`, `DIM`, `LBOUND`, `HBOUND`. The cheapest,
most broadly useful of these are the three attribute built-ins, because with
constant bounds they are pure compile-time values and they make bounds-driven
loops (`DO i = LBOUND(a) TO HBOUND(a)`) the idiomatic way to walk an array — the
pattern matrix/table programs depend on.

**Decision.** `LBOUND(a)` yields the declared lower bound (1 by default),
`HBOUND(a)` the upper bound, and `DIM(a)` the extent `ub - lb + 1`. Each takes a
single unsubscripted array argument (rule (127)) and, because bounds are
constants in this stage, folds in IRGen to an integer constant of the result
type's width (`FIXED BIN(31)`, an `i32`). A non-array argument, an extra argument
(incl. an axis number — only axis 1 exists), or a multi-axis array is diagnosed
as rule (123). The reduction built-ins (`SUM`/`PROD`/`ANY`/`ALL`) need a runtime
loop over the elements and are deferred to a later M2 slice.

**Consequences.** Bounds-driven loops compile to constant comparisons and work
with the existing `SUBSCRIPTRANGE` checks. The result constant must use the
result type's LLVM width — returning a 64-bit register for a 32-bit `FIXED
BIN(31)` result broke DO-loop bound storage (the TO bound was stored as `i64`
into an `i32` slot), so the value is built with `ConstantInt::get(llvmTy(e->ty))`
matching ADR-033's `[N x elemTy]` element width. **Rejected.** Returning the
bounds as 64-bit registers (width mismatch against `FIXED BIN(31)` storage);
implementing the reduction built-ins before the array-iteration machinery they
need; diagnosing the attribute built-ins as unimplemented when they are trivial
constants that directly enable the M2 exit criterion.

---

## ADR-035 — Array reduction built-ins `SUM`/`PROD`/`ANY`/`ALL`: an emitted loop

**Context.** ADR-034 deferred the reduction built-ins pending the array-iteration
machinery they need. ADR-033 lays arrays out as `[N x elemTy]`; this slice adds
`SUM`/`PROD` over numeric arrays and `ANY`/`ALL` over `BIT` arrays, walking the
whole single-axis extent (rule (123)). The open design question is how a reduction
gets the array elements: emit a loop in IRGen, or call a runtime helper.

**Decision.** Each reduction is lowered in IRGen to an LLVM loop over the extent
`0..N-1`: an entry alloca holds the accumulator (identity 0 for `SUM`, 1 for
`PROD`, `false` for `ANY`, `true` for `ALL`) and an i64 counter; each iteration
GEPs `base[0, i]`, loads the element, and combines it (`add`/`mul` for numeric —
float or integer per element type — `or`/`and` for bits). The result type is the
element type for `SUM`/`PROD` and `BIT(1)` for `ANY`/`ALL`. A non-array argument,
an unsupported element type (a `CHAR` or non-numeric array for `SUM`/`PROD`, a
non-`BIT` array for `ANY`/`ALL`), or an extra argument is diagnosed as rule (123).
The loop needs no `SUBSCRIPTRANGE` check because the walk stays within the extent.

**Consequences.** Common aggregate queries (`SUM`, `PROD`, `ANY`, `ALL` over a
vector or table) compile and run; the emitted loop reuses the existing
`addressOf` path, so arrays in an enclosing procedure's frame (static link) and
non-1 lower bounds are handled. The bit accumulator is held as an `i1` (matching
how `Val` represents `BIT` values) rather than the `i8` storage type. **Rejected.**
A per-element-type runtime helper (e.g. `pli_sum_i32`), because the arithmetic is
trivial in LLVM and a helper would fragment the ABI surface (ADR-032) and need
one entry per element type/operation; a `SUBSCRIPTRANGE` check on every iteration
(always in-bounds — pure overhead); and walking the array through the public
`A(i)` load (which would re-run bounds checks and be needlessly indirect).

---

## ADR-036 — Multi-axis fixed-size arrays: flat row-major layout

**Context.** ADR-033 served fixed-size **single-axis** scalar arrays and diagnosed
a multi-axis declaration as rule (13); ADR-034/035 read only `dims[0]` for the
bounds/reduction built-ins. The M2 plan (IMPLEMENTATION-PLAN, rules (12),(13),(126))
next needs matrix/table programs, which are 2-D and up. The open questions are how
to lay out a multi-axis array in the already-fixed `[N x elemTy]` aggregate and how
the bounds and reduction built-ins report a multi-axis array.

**Decision.** A multi-axis fixed-size array is stored in the same flat `[N x
elemTy]` aggregate with `N` the product of all axis extents, in **row-major**
order: the last axis is contiguous, and each earlier axis strides by the product
of the extents of the axes after it. A subscripted reference `A(i,j,...)` (rule
(126)) emits a per-axis `SUBSCRIPTRANGE` check (all flags OR-ed into one branch,
one `pli_subscript_oob` call) and computes the flat offset
`Σ_k (i_k − lb_k) · stride_k`, a single `GEP [0, offset]` into the aggregate. The
arity check in sema now requires one subscript per axis (rule (126)). The attribute
built-ins (ADR-034) keep their no-axis-argument form: `LBOUND`/`HBOUND` report the
**first** dimension (PL/I semantics for the single-argument form), while `DIM(a)`
now reports the total element count (the product of extents) — which is also what
the reduction built-ins (ADR-035) walk, so `SUM`/`PROD`/`ANY`/`ALL` and `DIM`
automatically span the whole array.

**Consequences.** Matrix and table programs compile and run with per-axis bounds
checking on (the M2 exit criterion), reusing the existing aggregate layout and the
`[N x elemTy]` element addressing. `DIM(a)` and the reductions are correct over
every axis with no change to their emitted loop. **Rejected.** A nested/GEP-per-axis
layout or a separate dope vector (neither needed for constant bounds — ADR-008
reserves dope vectors for dynamic extents and `*`); returning per-axis arrays for
the built-ins (out of scope until the axis-argument form `LBOUND(a,d)` is added);
and column-major order (PL/I is row-major). Dynamic bounds, `*` extents, and
cross-sections remain diagnosed.

---

## ADR-037 — Level-numbered structures: literal LLVM structs, members without symbols

**Context.** The M2 plan (rules (11),(124),(125)) needs `DECLARE 1 S, 2 A ..., 2 B ...`
— a level-numbered structure whose members are reached by qualified names like
`S.A`. A member has no storage of its own; the structure owns the aggregate, and
a qualified reference is a projection of it. Open questions are how to represent
the aggregate type and how sema/IRGen should resolve a qualification chain.

**Decision.** A structure compiles to an LLVM **literal struct** type laid out in
declaration order, recursing for nested (minor) structures. In sema,
`collectDecls` builds the level-numbered hierarchy (an item belongs to the nearest
preceding item with a strictly smaller level) into a `Type` of kind `Struct`; only
top-level items become symbols, and members get **no** standalone symbol. A
qualified reference `S.A.B` is resolved at sema time against the structure type,
recording the LLVM field index of each step in `memberPath`. IRGen descends with
one `CreateStructGEP` per field index, then loads/stores the leaf scalar. Whole
structures are **not** served this stage: using one as a value or as an
assignment target, or writing `INITIAL` on a structure, is diagnosed (rules
(26),(127)).

**Consequences.** Member qualification is a compile-time constant field index —
no descriptors, no runtime name lookup — and the layout is visible to LLVM's
analyses (per ADR-008). `CHARACTER` members are diagnosed pending varying-string
addressing. **Rejected.** Giving every member its own symbol/storage (breaks PL/I
semantics and complicates qualification); a per-member dope vector or descriptor
(unneeded for constant layout); serving whole-structure values in this stage
(diagnosed per unimplemented ≠ accepted).

---

## ADR-038 — Structure array members: `llvmTy` handles arrays, subscripted via memberPath

**Context.** Record-processing programs (the M2 exit criterion) declare array
fields inside structures, `2 A(10) FIXED BIN(31)`, referenced as `S.A(i)` (rules
(11),(124),(126)). A member is a `Type` with `dims`; the question is how to lay
it out and address a subscripted member array, and how a member array interacts
with the existing flat `[N x elemTy]` array codegen.

**Decision.** `llvmTy` now handles `isArray()` and emits `[N x elemTy]` (before,
only top-level arrays got their aggregate type via `addressOf`/`emitGlobals`
special-casing, so a member array collapsed to its scalar — a latent layout bug
that LLVM `-O2`/SROA miscompiled into `poison` for nested member arrays). A
member array therefore lays out as an `[N x elemTy]` field of the struct. In
sema, `S.A(i)` — which the parser sees as a Call with `path` — is reclassified
as a `Subscript` carrying the base structure symbol and the resolved
`memberPath`; arity and constant bounds are checked against the member's `dims`.
IRGen composes the two existing addressing schemes: `memberAddr` descends the
field indices to the member array's address, then `arrayElementAddr(arr, base,
…)` does the flat row-major GEP with the per-axis `SUBSCRIPTRANGE` check.
`memberType` mirrors `memberAddr` (no GEPs) to recover the leaf array type.

**Consequences.** Structure array members — nested (minor-struct) and multi-axis
— work in read/write/expression positions with the same bounds checking as
standalone arrays, reusing the existing aggregate layout (ADR-036/037).
**Rejected.** Giving array members their own symbol/allocation (breaks PL/I
member semantics); a dope vector for constant-bounds member arrays (unneeded —
ADR-008); re-deriving the member type by walking in IRGen instead of the single
`memberType` helper (duplication). `CHARACTER` array members remain diagnosed.

---

## ADR-039 — Array procedure parameters: by-reference addressing, widened sema checks

**Context.** The M2 exit criterion needs record/matrix programs to "pass arrays
and structures between procedures." Structures already pass by reference (a
parameter symbol's address is the passed pointer, ADR-037). Arrays did not: a
parameter array `X(I)` inside a callee errored because sema's Call→Subscript
reclassification only accepted `Symbol::Var`, and the array attribute/reduction
built-ins (`DIM`/`LBOUND`/`HBOUND`/`SUM`/`PROD`/`ANY`/`ALL`) did likewise.

**Decision.** Parameter arrays reuse the existing by-reference parameter
addressing: a callee's `addressOf(paramArray)` is the caller's array base
pointer, so subscripting and the array built-ins work unchanged once sema accepts
`Symbol::Param` wherever it accepted `Symbol::Var` for an array. No descriptor is
introduced for fixed, constant-bounds arrays; the callee checks bounds against
its own declared extents (ADR-036's flat `[N x elemTy]` layout and per-axis
`SUBSCRIPTRANGE` apply unchanged). Sema now accepts `Var` or `Param` in the
Call→Subscript reclassification and in the array attribute/reduction built-ins.
The parameter's static-link handling is unchanged: `resolveParams` sets a param's
owner to the current procedure, so a param is never treated as an enclosing
variable.

**Consequences.** Fixed-size arrays pass by reference into procedures and are
subscriptable on both sides of an assignment, multi-axis, and through the array
built-ins — with the same bounds checking as standalone arrays, satisfying the
M2 "pass arrays between procedures" criterion for constant bounds. **Rejected.**
A dope-vector descriptor for constant-bounds parameter arrays (unneeded — ADR-008
reserves descriptors for dynamic extents/`*`); copying array arguments by value
(PL/I is by reference); adding extent/shape checking between caller and callee
declarations in this stage (a later hardening step).

---

## ADR-040 — Whole-structure assignment: a storage copy between identical shapes

**Context.** The M2 scope ("aggregate ... assignment", rule (127)) and the
record-processing exit criterion need `S = T` — copying one structure's value
into another. Structures are literal LLVM structs with constant layout (ADR-037),
and only scalar/member-array assignment was served; a whole-structure assignment
was diagnosed. The open questions are what shapes are accepted and how to emit
the copy.

**Decision.** `S = T` is a whole-storage `memcpy` from the source structure's
address to the target's, of the target's LLVM struct store size. Sema accepts
only structures of **identical** `Type` (same member names and types, recursively
— a conservative by-position approximation), and diagnoses a shape mismatch or
mixing a structure with a non-structure (rule (127)). Either side may be a
top-level variable or a qualified member (`S.X = T.X`), resolved via `addressOf`
or `memberAddr`. To compute the copy size correctly the module is given a data
layout string derived from the target triple's pointer width (the OS mangling
does not affect type sizes).

**Consequences.** Record copying — including array members and nested minor
structures — works for identical shapes, reusing the existing literal-struct
layout and member addressing (ADR-037/038). Self-assignment is a harmless
no-op copy. **Rejected.** A by-position shape check that ignores member names
(real PL/I unqualified-assignment semantics; deferred until a mismatch-reporting
stage); whole-structure values in expressions and as return values (out of
scope — rule (127) keeps those diagnosed); computing the byte size by walking
members (wrong once a nested struct's padding is accounted for — the data layout
gives the true store size).

---

## ADR-041 — Multiple assignment: one shared RHS, same-type targets

**Context.** Rule (86) is `assignment-statement ::= {,• reference•••} = expression
[ , BY NAME ] ;` — a comma-separated list of targets all receive the value of the
single RHS. The M2 scope names "multiple assignment." The open questions are how
the shared RHS is evaluated and how per-target type conversion behaves.

**Decision.** `a, b, c = e` evaluates the RHS **once** and stores the resulting
value to every target through the existing scalar store paths (`storeTo`,
`storeArrayElement`, member stores), which each convert as needed. Because the HIR
lowers the value to the first target's type, sema requires every target to share
the **first target's type** and rejects SUBSTR and whole-structure targets inside a
multiple list (rule (86)); single-target assignment keeps its full behaviour
unchanged. The trailing `, BY NAME` suffix is diagnosed as unimplemented (BY NAME
is a separate M2 item).

**Consequences.** Scalar variables, array elements, and scalar structure members in
any mix store the same value, so `X(1), X(2), X(3) = 4` and `a, X(1), b = 9` work.
**Rejected.** Re-evaluating the RHS per target (wrong for a side-effecting
function-call RHS); per-target independent HIR value conversion (would re-derive
conversion once per target and require the RHS to be evaluated N times, and would
change the HIR/IR shape of the existing single-target case); serving mixed-type or
`BY NAME` multiple assignment in this stage.

---

## ADR-042 — Build tooling: clang stays the link driver; `cmake --build build/cmake --target check` is the analysis gate

**Context.** The driver shells out to clang to assemble/optimize/link the emitted
IR (ADR-002); there is no other linker in the picture, and the repo wants a single
gate the agents run for major edits so static analysis is actually exercised.

**Decision.** `plic` keeps clang as its link driver and gains explicit link
controls (`-L`, `-l`, `-Wl`, `--linker`, `-shared`, `-static`, `--extra`) passed
through to that driver — no direct lld invocation. On the build side,
`cmake --build build/cmake --target check` rolls the analyzers into one gate:
a `-Werror` rebuild (`cmake --build build/cmake --target werror`), a
clang-format drift check (`cmake --build build/cmake --target fmt-check`,
with `cmake --build build/cmake --target fmt` to normalize),
clang-tidy over the C++ sources (`cmake --build build/cmake --target tidy`,
scoped to bug-catching checks), and
the clang static analyzer (`cmake --build build/cmake --target scan`). `src/` is clang-format-normalized so the
gate is green from the start.

**Consequences.** CMake is the canonical build system; its `ctest` drives
`tests/run_tests.py` (fixing a dangling `run_tests.sh` reference). New edits
should pass `cmake --build build/cmake --target check`. The one-time
reformat of `src/` is mechanical and covered by the full test suite.

**Rejected.** Driving lld directly (platform-specific sysroot/library matching on
macOS, and no bare `lld` installed); making `fmt-check` a soft, non-failing check
(the user chose enforcement); wiring CI now (deferred); putting the full `check`
gate in CMake while the Makefile is the documented bootstrap build.

---

## ADR-043 — `BY NAME` assignment: layout-independent member matching

**Context.** Rule (86) is `assignment-statement ::= {,• reference•••} = expression
[ , BY NAME ] ;`. Unlike whole-structure assignment (ADR-040), which copies only
between structures of *identical shape*, `BY NAME` assigns a structure from the
members of another structure that *share the same name*, regardless of layout.
The M2 scope names it as a distinct item.

**Decision.** `S = T, BY NAME` requires a **single** whole-structure target and a
whole-structure value (sema `structLeafType`); with multiple targets or a
non-structure operand it is diagnosed. Sema (`checkByNameMatch`) walks the target
structure's members, finds the same-named member of the source when present, and
checks the pair is assignable — recursing into minor structures, requiring
identical array types, and rejecting CHAR members (rule 11, consistent with the
rest of the compiler). Members absent from either side are skipped, not errors.
IRGen (`emitByNameCopy`) emits a per-member copy by name: a scalar leaf is loaded,
converted and stored; an array member is memcpy'd whole; a minor structure recurses.

**Consequences.** Two differently-declared structures sharing member names can be
copied field-wise, enabling record-style programmes without identical layouts. The
parse of `, BY NAME` sets `Stmt::byName` (and its HIR mirror); sema runs before the
multiple-assignment path so a multi-target `BY NAME` is caught early. `BY NAME` in
a multiple-assignment list stays rejected.

**Rejected.** Requiring identical shapes (that is already ADR-040 and defeats the
point of `BY NAME`); serving CHAR members (not yet supported anywhere, so it would
introduce a half-working case); storing a materialised member-pair plan from sema
to IRGen (the two structure types let codegen re-derive the same name walk cheaply,
keeping the change KISS).

---

## ADR-044 — `INITIAL` iteration factors on arrays: parse-time item tree, sema expansion

**Context.** Rule (26) is `initial-attribute ::= INITIAL ( { initial-call |
initial-itemlist } )`; the itemlist (rules (28)-(31)) holds constants, iteration
factors `(n)`, `*` repeat-last, and nested groups. M0 served only a single scalar
constant. M2 names "`INITIAL` iteration factors" for populating arrays.

**Decision.** The parser builds an `InitItem` tree (Value/Iter/Repeat/Group) from
the itemlist. Sema (`expandInitItems`) expands it into a flat sequence of folded
element values (`Symbol::initElems`), resolving iteration factors and `*` at
semantic time, and requires the expanded count to equal the array extent (a
mismatch is diagnosed, rule (26)). IRGen stores one constant per element: the
`emitInitials` AUTOMATIC path emits per-element stores; `emitGlobals` builds a
constant-array initializer for STATIC. `INITIAL CALL` (rule 27) and `INITIAL` on a
structure remain diagnosed. Character-element arrays stay diagnosed (rule 12).

**Consequences.** `DECLARE A(6) INIT((3) (1,2))`, `INIT((1,2,*,*))`, and nested
factors fill arrays element-by-element. The existing single-value scalar path is
unchanged (a one-item plain list still sets `item.init`). `*` repeats the already-
folded last value, so a repeated negative constant is not double-negated.

**Rejected.** Carrying the `InitItem` tree through HIR (sema already flattens to
`sym->initElems`, which codegen reads via the symbol); folding element values in
place twice (breaks `*` over a negative constant); padding a short list to the
extent (PL/I requires a full list; a mismatch is an error); implementing
`INITIAL CALL` now (independent, deferred).

---

## ADR-045 — `LIKE` template: the item deep-copies the referenced structure's type

**Context.** Rule (43) is `like-attribute ::= LIKE unsubscripted-reference`. The
declared item takes the structure shape of an already-declared structure
variable, so its members are qualified like the template's. M2 names "`LIKE`".
A template is only a shape; the copy and the template are distinct storage.

**Decision.** The parser records the template reference in `DeclItem::like`
(qualified `S.A.B` templates are diagnosed, rule (43)). Sema, when building an
item's type in `collectDecls`, deep-copies the template symbol's `Type` (the
same struct `Type` used by ordinary level-numbered structures) onto the item.
Because the copy is a fresh struct type, top-level `1 T LIKE S;` and nested
`2 M LIKE S;` (a member of S's shape) both work, and whole-structure assignment
`T = S;` works when the shapes match. A non-structure or undeclared template is
diagnosed; LIKE combined with a dimension (an array of the template) or with its
own member list (the extend form) is diagnosed, never silently dropped.

**Consequences.** `LIKE` needs no IRGen or HIR changes: the copied struct type is
handled by the existing structure code paths. `tests/core/like.pli` covers a
top-level copy, a nested member copy, and whole-structure assignment between
template and copy.

**Rejected.** Sharing the template's `Type` (member paths and layouts would alias
the template); emitting a member-tree copy into `children` (the struct `Type`
already carries the full shape); allowing a dimension after `LIKE` (an array of a
template needs the whole-template dimension machinery, independent); allowing the
extend form (members after `LIKE`); resolving qualified `S.A.B` templates now.

---

## ADR-046 — Cross-sections: a `*` axis marker and a gather loop on assignment

**Context.** Rule (126) is `unqualified-reference ::= identifier [ ( {,• {
expression | * }•••} ) ]`; a `*` subscript selects every index along that axis,
yielding a cross-section — a reduced-rank array value (`A(3,*)`, `X(1,*,3)`).
M2 names cross-sections for matrix programs; the core use is copying a row or
column out of a 2-D array into a 1-D array.

**Decision.** A `*` is parsed as a distinct `Star` expression node held in the
subscript argument list (an axis marker, not a value). Sema types a subscript
with at least one `*` as an array whose rank and bounds are those of the `*`
axes in order; the fixed axes are collapsed by their indices. Exactly one `*` is
served in this stage; more than one is diagnosed (rule (126)). The only use is
`B = A(i, *)` with `B` a whole array of the reduced shape (validated in sema).
IRGen emits a gather loop (`emitCrossSectionAssign`): the fixed-axis indices are
evaluated and SUBSCRIPTRANGE-checked once, then the `*` axis is iterated,
reading each source element by row-major flat offset and storing it into the
target's corresponding slot. A cross-section used anywhere else (as a general
expression value) is diagnosed.

**Consequences.** The row/column copy needs no new AST kind beyond the `Star`
marker and no HIR change beyond mirroring it; the existing `arrayElementAddr`
strides and `memberAddr` addressing are reused for the source and target bases.
`tests/core/cross_section.pli` covers a row, a column, and an array-member
cross-section; `bad_cross_section.pli` covers a scalar target, more than one
`*`, and a shape mismatch.

**Rejected.** Multi-`*` cross-sections now (a reduced-rank sub-block needs a
general nested-loop gather and broader value semantics); a cross-section as a
first-class expression value / function argument (array-value semantics,
independent); reusing `arrayElementAddr` per gather step by wrapping the
induction variable in an `IntLit` (fixed indices may be runtime values, so the
source flat offset is computed incrementally instead).

---

## ADR-047 — `DEFINED` overlays: no storage, an address alias to the base

**Context.** Rule (24) is `defined-attribute ::= DEFINED basic-reference
[ POSITION ( integer ) ]`. A `DEFINED` declaration overlays the storage of
another variable, so the two names touch the same bytes. ADR-018 framed this as
an address computation over the base, with alias metadata for the optimizer.

**Decision.** `DECLARE Y ty DEFINED X;` where `X` is an already-declared variable
of the same type in the same procedure makes `Y` an alias for `X`'s storage: sema
records `Y.sym->definedBase = X` and omits `Y` from the procedure's allocation
list; `IRGen::addressOf(Y)` returns `addressOf(X)`. Because `Y` and `X` share a
type, loads and stores through either name use the same LLVM pointer type, so the
overlay is a pure address alias with no copying and no reinterpretation. The base
is required to be same-type, in-scope, and not a structure; `POSITION`, a
subscripted base, a different-type (memory-view) overlay, and an `iSUB` subscript
(rule 134) are diagnosed rather than partially accepted.

**Consequences.** Writing through `Y` is immediately visible through `X` and vice
versa for both scalars and arrays. No new HIR node is needed — the alias lives on
the `Symbol`, so every existing load/store/address path works unchanged.
`tests/core/defined.pli` covers a scalar and an array overlay; `bad_defined.pli`
covers an undeclared base and a type mismatch.

**Rejected.** Copy-in/copy-out (wrong semantics — the whole point is shared
storage); emitting alias.scope/noalias metadata now (the optimizer has no
visible-alias bug at -O0, and both names already share one alloca, so LLVM sees
the aliasing structurally); a different-type overlay (needs an address bitcast and
a size check, an independent slice); `POSITION`, subscripted bases, and `iSUB`
(rule 134) now.

---

## ADR-048 — iSUB and subscripted `DEFINED`: an element-address redirect to the base

**Context.** Rule (24) `defined-attribute ::= DEFINED basic-reference
[POSITION(integer)]` and rule (134) `isub ::= integer SUB`. A `DEFINED` base may
be subscripted; an `iSUB` dummy variable (`1SUB`, `2SUB`) in that subscript
stands for the DEFINED array's own index, transforming it into a subscript of
the base (`DECLARE Y(5) DEFINED X(2*1SUB)`). ADR-018 framed these as address
computations over the base.

**Decision.** `integer SUB` is lexed as a distinct `Isub` token (no blanks, rule
134). A `DEFINED` base subscript list holds either a constant integer or a single
`iSUB` dummy. In sema a base with only constant subscripts makes the item a
scalar overlay of one element (stable GEP, `definedConstAddr`); a base with one
`iSUB` makes the item a 1-D array overlaying that axis of X. IRGen redirects an
iSUB-defined `Y(k)` (in both the load and store subscript paths) to the base
element `X(fixed..., k, fixed...)` via `definedSubElementAddr`, bounds-checking
the `k` slot; the fixed subscripts were compile-time checked. Writes through the
overlay are visible in the base and vice versa, because both name the same bytes.

**Consequences.** A row view `DECLARE R(4) DEFINED A(2, 1SUB)` is a live overlay
(unlike the copy produced by the `A(2, *)` cross-section, ADR-046). No copying
and no alias metadata needed: `Y(k)` and `X(2, k)` both resolve to the same GEP.
`tests/core/isub_defined.pli` covers a row overlay, a whole-array iSUB, and an
element overlay; `bad_isub_defined.pli` covers two iSUBs, a scalar item on an
iSUB base, a non-constant subscript, and an out-of-bounds constant.

**Rejected.** General iSUB index arithmetic (`X(2*1SUB)`, a transformed offset)
now (needs evaluating an index expression against the iSUB variable, an
independent slice); multi-axis iSUB (a sub-block overlay, broader address logic);
non-constant fixed subscripts (would need the address recomputed per reference
rather than at a stable point).

---

## ADR-049 — Multi-`*` cross-sections: a general affine gather over the star axes

**Context.** ADR-046 served exactly one `*` axis (`A(i, *)`, `A(*, j)`), a 1-D
row or column copy, and diagnosed more than one `*` as unimplemented. M2 names
cross-sections for matrix and table programs; copying a sub-block (`A(*, *)`,
`D(2, *, *)`, `D(*, 3, *)`) out of an N-D array is the same gather with several
star axes. Sema already reduced the type of any cross-section to the rank of its
`*` axes in order (`crossSectionType`), so only the one-star guard and the 1-D
gather loop were the limiting pieces.

**Decision.** The `nStar > 1` diagnostics are removed: sema types any
cross-section to the array of its `*`-axis dims in order, and the existing
whole-array-target shape check validates it. `emitCrossSectionAssign` becomes a
general affine gather. The fixed axes' indices are evaluated and
SUBSCRIPTRANGE-checked once and folded into a fixed source flat offset; then the
target's linear row-major index is iterated, decomposed into star-axis
coordinates against the target strides, and each coordinate maps back to a
source flat offset through the corresponding star axis's stride. A single `*` is
the rank-1 case of the same loop. Bounds are identical on both sides (the target
is the reduced array), so coordinates run `0..extent-1` and all offset
arithmetic is unsigned.

**Consequences.** Sub-block copies need no new AST/HIR node beyond the existing
`Star` marker. `tests/core/cross_section2.pli` covers `A(*, *)`, `D(2, *, *)`,
`D(*, 3, *)`, and a two-star array-member cross-section `S.M(2, *, *)`;
`bad_cross_section.pli` still rejects a cross-section to a scalar or a
shape-mismatched target (including a multi-`*` cross-section of the wrong
shape). GRAMMAR-COVERAGE rule (126) now lists multi-`*` copies as served.

**Rejected.** A cross-section as a general expression value or function argument
(still an array-value-semantics concern, independent of the gather); dynamic
(non-constant) cross-section bounds via a runtime dope vector (deferred with
dynamic extents generally); nesting the gather as one loop per `*` axis rather
than a single linear decomposition (more basic blocks for no benefit at this
stage).

---

## ADR-050 — Dynamic array extents: a single-axis `AUTOMATIC` array with a runtime upper bound

**Context.** M2 names dynamic bounds (rule (13)) for matrix and table programs.
The constant-bounds path (`ADR`-adjacent to (12)) lays out `[N x elemTy]` arrays
in the frame, so an extent must be a compile-time constant. A runtime extent
`DECLARE A(n) ...` cannot be an LLVM aggregate field; it needs a buffer sized at
block entry from the live value of `n`, plus a way to bounds-check subscripts
against that runtime bound.

**Decision.** This stage serves exactly one dynamic form: a single-axis
`AUTOMATIC` array with a constant lower bound (default 1) and a runtime upper
bound, e.g. `A(n)` or `A(lb:n)`. The upper-bound expression is kept on the
`DeclItem` (`dynBounds`), lowered to HIR and stashed on `Symbol::dynUb`, and run
through sema's `typeExpr` so its symbol resolves. `allocaLocals` evaluates it in
a second pass (after fixed-size locals, so referenced variables are addressable),
allocates `alloca i32, i64 extent` where `extent = ub - lb + 1`, records the
buffer in `symAddr_` and the live bound in a `dynUb_` dope slot. `arrayElementAddr`
takes the dynamic 1-D path: one runtime SUBSCRIPTRANGE against the recorded bound,
then `GEP i - lb` on the bare element pointer. `LBOUND` reports the constant lower
bound; `HBOUND`/`DIM` read the recorded runtime bound. Because AUTOMATIC storage
is sized at entry, the bound is evaluated at block entry and fixed for the block's
lifetime.

**Consequences.** `tests/core/dynamic_array.pli` drives the bound via a procedure
parameter and checks runtime read/write and `LBOUND`/`HBOUND`; `bad_dynamic_array.pli`
and `bad_dynamic_array_ext.pli` reject the unsupported forms. Dynamic arrays cannot
be structure members, multi-axis, or carry `INITIAL` in this stage (diagnosed, rule
(13)/(26)); `*` adjustable extents and dynamic lower bounds are rejected at parse
time. GRAMMAR-COVERAGE rules (12),(13) and the implementation table list the served
form.

**Rejected.** Dynamic structure members and multi-axis dynamic arrays (need dope
vectors; ADR-008 defers them); `*` adjustable extents (a descriptor with
re-allocation on entry); a dynamic lower bound (bounds stay constant here); a
heap allocation for dynamic arrays (the runtime-sized `alloca` is valid for the
block-scoped AUTOMATIC lifetime and needs no deallocator); evaluating the bound
lazily at each subscript instead of once at entry (would allow the extent to
change mid-block, which AUTOMATIC semantics forbid).

---

## ADR-051 — Arrays of structures: a dimensioned level item reached by subscript-then-qualify

**Context.** M2 names nested arrays of structures. A structure whose level item
carries a dimension, `1 arr(3), 2 x, 2 y`, is an array whose elements are
structures; a member of one element is `arr(i).x` — subscript the array to a
structure element, then qualify into a member. The existing access forms were
qualify-then-subscript (`S.A(i)`, a structure with an array *member*, ADR-037) and
plain array subscript (`A(i)`); `arr(i).x` (subscript *then* qualify) was
unparseable, and `buildType` dropped a level item's dimension when it had members,
so `arr` was typed as a plain structure rather than an array of structures.

**Decision.** An array of structures is represented as a structure `Type` that
keeps its `dims` (`buildType` copies `it.ty.dims` onto the built struct type), so
`isArray()` and `elementType().isStruct()` are both true and `llvmTy` lays it out
as `[N x structTy]`. The parser collects member qualifiers after the subscript
group (`parsePrimary`), so `arr(i).x` is a `VarRef` with `args=[i]`, `path=[x]`;
sema's `Call` case recognizes a base that is an array of structures, checks the
subscript count against the array dims, reclassifies as `Subscript`, and resolves
the path against the element structure type. Codegen addresses a member of one
element as `arrayElementAddr` to the element struct, then `elementMemberAddr` — a
GEP through the recorded field indices from the caller-supplied element address,
mirroring `memberAddr` which starts from the symbol's own base. The parse-time
dimension heuristic is extended: a bare extent `(n)` directly after a name is a
dimension when an attribute keyword *or a comma* follows it, because a scalar
precision can never follow a name bare, and the comma is the structure-array form
`1 arr(3), 2 x`.

**Consequences.** `tests/core/struct_array_of.pli` writes and reads `arr(i).x`/
`arr(i).y` with runtime subscripts and in expressions; `bad_struct_array_of.pli`
rejects a wrong subscript count and a missing member. A member array of an element
(`arr(i).x(j)`) is diagnosed unimplemented. GRAMMAR-COVERAGE rules (11),(124),(126)
and the implementation table list the served form.

**Rejected.** A member array of an element (`arr(i).x(j)`) — two-level subscripting
in one reference, deferred until the array-of-structures access is well covered; a
whole element as a value (`arr(i)`) — already diagnosed as a whole-structure value
(rule 127); a distinct AST/HIR node for subscript-then-qualify — the existing
`VarRef` with `args`+`path` and the `Subscript` reclassification carry it without
new nodes.

---

## ADR-052 — INITIAL CALL: a function-call initializer evaluated at block entry

**Context.** M2 names `INITIAL CALL` (rule 27). The existing `INITIAL` machinery
folds the value to a compile-time constant (`foldInitialConstant` → `initExpr`,
or an array element list `initElems`), which cannot represent a runtime call.
`INITIAL(CALL f(args))` was diagnosed at parse time.

**Decision.** `INITIAL(CALL identifier ( argumentlist ))` (rule 27) is parsed as a
function-call expression and carried on the `DeclItem` (`initCall`), distinct from
the scalar-constant `init`. Sema type-checks it with `typeExpr`, which resolves the
function, its arguments, and its return type, and rejects a non-value-returning
(plain) procedure; the call is stashed on the symbol. HIR lowering owns the lowered
call on `HDeclItem.initCall` and rides a raw `HExpr*` (`sym->initCallH`) on the
symbol (mirroring the `dynUb` pattern, ADR-050). `emitInitials` evaluates the call
via `emitExpr` at block entry and stores the return value through `storeTo`, which
converts it to the variable's type. Because STATIC storage is not implemented
(storage classes are accepted-but-inert), the call runs on every procedure entry,
matching AUTOMATIC semantics.

**Consequences.** `tests/core/init_call.pli` initializes two variables from a
value-returning function with different arguments; `bad_init_call.pli` rejects
calling a procedure that does not return a value. `INITIAL CALL` in a factored
declaration is diagnosed. GRAMMAR-COVERAGE rules (26)-(32) and the implementation
table list the served form.

**Rejected.** `INITIAL CALL` with no argument list (`CALL f` without parens) — rule
(27) requires `( argumentlist )`; a call initializer for an array or structure
initializer list — served only for a scalar variable here, arrays/structures
continue to use the constant itemlist; a one-time (STATIC) evaluation — STATIC is
not yet implemented, so the call runs each entry, and a genuine STATIC `INITIAL CALL`
is deferred with STATIC storage.

---

## ADR-053 — iSUB index arithmetic: an affine 1-D overlay of one base axis

**Context.** ADR-048 served a bare `iSUB` dummy (`X(1SUB)`) making `Y(n)` a 1-D
overlay of one axis of `X`, and explicitly rejected the general form `X(2*1SUB)`
(a transformed offset). Rule (134) `isub ::= integer SUB` permits the iSUB dummy
to appear within the arithmetic of a base subscript. This ADR covers the affine
form.

**Decision.** A `DEFINED` base subscript that is an iSUB dummy may carry an
affine coefficient and offset, giving the base index `m*1SUB + c` for the axis
(`X(2*1SUB)`, `X(1SUB+2)`, `X(2*1SUB-1)`). In the AST each `DefinedSub` carries
`mult` (m, default 1) and `add` (c, default 0); a bare `1SUB` is `m=1, c=0` and a
constant base subscript stays a fixed `expr`. Parser accepts `[m] [*] 1SUB [+/- c]`
and rejects a non-affine iSUB (a second linear occurrence such as `1SUB*1SUB` is
rejected at parse, per rule (126)). Sema checks the overlay's affine image: with
`Y` ranging `[lb,ub]`, the image `m*[lb,ub]+c` must stay within the base axis
bounds `[lo,hi]`, swapping the endpoints when `m<0`, and records `definedIsubMult`
and `definedIsubAdd` on the symbol. IRGen computes the base index `m*yidx+c` for
both the bounds check and the flat element address.

**Consequences.** `tests/core/isub_arith.pli` covers a strided (`2*1SUB`), an
offset (`1SUB+2`), and a combined (`2*1SUB-1`) overlay, each checked both by
reading through the overlay and by writing through it and reading the base;
`bad_isub_arith.pli` rejects an out-of-range image (`2*1SUB` on a 6-element
overlay of a 10-element base) and a non-linear iSUB. As in ADR-048, the overlay
is a live alias to the base bytes, so writes through it are visible in the base
and vice versa.

**Rejected.** Multi-axis iSUB (a sub-block overlay with an iSUB on more than one
axis — the affine image is computed per axis, but the address logic for a
multi-axis sub-block remains broader); a non-affine iSUB (e.g. `1SUB*1SUB`); a
non-constant coefficient or offset (constant-folded only in this stage).

---

## ADR-054 — Dynamic array parameters: a by-reference bound argument sized at callee entry

**Context.** ADR-050 served single-axis dynamic (`AUTOMATIC`) arrays **locally**:
`allocaLocals` evaluated the runtime upper bound at entry and recorded it in a
`dynUb_` dope slot, so subscripting and the array built-ins bounds-check against
the live extent. But a dynamic array passed to a procedure (`DECLARE X(K) ...` as a
parameter, rule (34)) has no local alloca and no entry in `dynUb_` — every
parameter is a by-reference pointer to the caller's data. Subscripting such a
parameter crashed irgen because `arrayElementAddr` received a null dynamic bound,
and the SUM/PROD/ANY/ALL reduce loop assumed a fixed `[N x elem]` layout.

**Decision.** Record a dynamic array **parameter's** runtime upper bound at entry,
mirroring ADR-050's locals. A new `recordDynParamUbs` runs after `allocaLocals`
(in both the plain and multi-entry procedure paths) and, for each dynamic-array
parameter, evaluates `Symbol::dynUb` (the bound argument, itself a by-reference
parameter, e.g. `k` in `x(k)`) and records it in the same `dynUb_` dope slot. The
parameter keeps `symAddr_` as the caller's data pointer, so `arrayElementAddr`'s
dynamic 1-D path then bounds-checks and GEPs the bare element pointer against the
live bound exactly as for a local. The SUM/PROD/ANY/ALL reduce loop is generalized
to the dynamic case: it drives the element count from the recorded bound (a runtime
value) and addresses a bare element pointer instead of the fixed `[N x elem]` GEP.

**Consequences.** `tests/core/dyn_param.pli` passes a fixed array to a procedure
whose parameter is dynamic, verifying by-reference writes (visible in the caller),
`LBOUND`/`HBOUND`/`DIM`/`SUM` against the live extent, and a value-returning
function with a dynamic array parameter; `bad_dyn_param.pli` rejects a multi-axis
dynamic parameter and a dynamic lower bound (rule (13)). The bound is read once at
entry, so it cannot change mid-block (matching AUTOMATIC semantics, ADR-050).
GRAMMAR-COVERAGE rules (12),(13) and (34)-(38) list the served form.

**Rejected.** Multi-axis dynamic parameters and a dynamic lower bound on a
parameter (need dope-vector descriptors, ADR-008); `*` adjustable-extent
parameters (a descriptor with re-allocation on entry); passing a dynamic array
that is a structure member (dynamic structure members remain diagnosed).

---

## ADR-055 — `*` adjustable-extent array parameters: a hidden extent argument

**Context.** ADR-054 served dynamic array parameters whose extent comes from an
explicit bound argument (`x(k)` bound by `k`). PL/I table programs also use the
`*` adjustable extent: `DECLARE X(*)` as a parameter takes its extent from the
caller's actual array, with no named bound argument. Rule (13) marks the axis
`dyn`; previously the parser diagnosed `*` outright.

**Decision.** `*` is accepted in a declaration dimension and recorded as a
distinct `Dim::adj` (adjustable) flag alongside `dyn`, so it is told apart from a
dynamic-bound axis (which has a bound expression). Sema gates it: a `*` axis is
valid only on a parameter, and only single-axis in this stage; a block-scope `*`
is diagnosed (rule 13). The extent flows caller-to-callee as a hidden i64
argument per `*` parameter, placed after the by-reference pointers and before the
static links. `declareProc` (plain impl, multi-entry impl, and each entry thunk)
and `calleeFn` add the i64 extent to the signature; `emitCall` and the
expression-call path compute the caller's actual element count (`argExtent`: a
constant for a fixed array, the live bound for a dynamic-bound array) and pass
it; the callee entry reads it into the same `dynUb_` dope slot as ADR-050/054, so
subscripting bounds-checks and the LBOUND/HBOUND/DIM/SUM/PROD built-ins report
against the live extent.

**Consequences.** `tests/core/star_param.pli` passes a fixed, a dynamic-bound, and
a multi-axis (first-axis extent) array to `*` parameters, verifies by-reference
writes are visible in the caller, and checks LBOUND/HBOUND/DIM/SUM in the callee;
`bad_star_param.pli` rejects a block-scope `*` and a multi-axis `*` parameter.
`bad_dynamic_array_ext.pli` still rejects a block-scope `*`. The hidden extent
argument is consistent across plain and multi-entry procedures and their thunks.
GRAMMAR-COVERAGE rules (12),(13) and (34)-(38) list the served form.

**Rejected.** Multi-axis `*` parameters (need dope-vector descriptors, ADR-008);
forwarding one `*` array to another `*` parameter (a second hidden extent whose
value is not a constant or a recorded dynamic bound); a dynamic lower bound on a
`*` parameter; `*` on a non-parameter declaration (a `*` local has no caller to
supply its extent).

---

## ADR-056 — Exact FIXED DECIMAL constants and scale-aware conversion

**Context.** ADR-006 represents `FIXED DECIMAL(p,q)` as an integer scaled by
10^q but left `scale` unused in codegen (M0 deviation: scale 0 only). QR1.2
needs exact decimal: a bare fractional literal (`2.5`) is a FIXED DECIMAL
constant (rule 135), and arithmetic, comparison, and assignment must honour
the scale.

**Decision.** A numeric literal with a fraction point and no exponent becomes an
exact `FIXED DECIMAL(p,q)` constant (`p` = digits, `q` = fraction digits, stored
integer = value·10^q); an exponent form stays FLOAT. `IRGen::convert` rescales a
FIXED DECIMAL value by powers of ten: to a DECIMAL target by 10^(dst−src), and a
scaled DECIMAL source to a BINARY target drops the fraction; scale reduction
rounds half away from zero. `FLOAT ↔ FIXED DECIMAL` scales by 10^q. `+ -` and
comparison rescale operands to the common (max) scale; `*` (and `MULTIPLY`)
multiply the raw scaled integers (product scale = sum) without pre-rescaling.
`arithResultType` yields a DECIMAL common type only when both operands are
DECIMAL, so FIXED BINARY scale (2^q) is never rescaled by ten.

**Consequences.** `tests/core/decimal.pli` covers entry from a FLOAT literal,
`FIXED DECIMAL ↔ FLOAT`, scale-aware `+ - *`, mixed-scale addition, product-scale
widening, round-half-away scale reduction, and scaled comparison. The existing
`scaled.pli` (FIXED BINARY, 2-based) and the float-literal builtin tests
(TRUNC/ROUND/MAX/MOD/PRECISION/MULTIPLY/ABS) stay green. `TRUNC` of a scaled
DECIMAL now drops the fractional digits. FIXED division still evaluates in FLOAT
(ADR-006 deviation, QR2).

**Rejected.** Binary floating point for decimal (0.10 not representable);
changing `scaled.pli`'s 2-based FIXED BINARY behavior; adding decimal overflow
(`SIZE`/`FIXEDOVERFLOW`) checks in this slice (deferred to QR2).

---

## ADR-057 — `INITIAL` on a structure: a per-leaf store walk

**Context.** ADR-044 expands an `INITIAL` itemlist for a fixed-size array into a
flat list of folded element values stored element-by-element (AUTOMATIC) or as a
constant array initializer (STATIC). A structure (rule 11) `INITIAL` was
diagnosed. CM1 needs structure initialization: a flat itemlist must fill the
structure's scalar leaves in declaration order.

**Decision.** The itemlist (with iteration factors, `*`, and groups) is first
flattened into raw values, then folded against each leaf's own type in
declaration order (`structureLeafCount` checks the count; `foldStructInit` walks
members — a nested structure recurses, an array member consumes its element
count, an array-of-structures recurses per element). The folded list reuses
`sym->initElems`. `emitInitials` stores it with a recursive member walk
(`emitStructInitValues`) mirroring `emitByNameCopy`'s GEP pattern, so it runs on
every activation for AUTOMATIC storage. STATIC structure `INITIAL` stays
diagnosed; CHARACTER leaves stay diagnosed (matching the existing "CHARACTER
structure members are not implemented" limitation).

**Consequences.** `tests/core/struct_init.pli` covers scalar, nested, and array
members, iteration factors, `*`, and re-initialization on each activation;
`bad_struct_init.pli` diagnoses a count mismatch. `ctest --test-dir build/cmake` (123) and
`cmake --build build/cmake --target check` stay green.

**Rejected.** Folding during itemlist expansion (the leaves are heterogeneous, so
a value must be folded against its own member type, not a single element type);
STATIC constant structure initializers and CHARACTER members in this slice
(deferred).

---

## ADR-058 — Dynamic lower bound: a runtime lower bound on a 1-D AUTOMATIC array

**Context.** ADR-050 serves a single-axis AUTOMATIC array with a runtime *upper*
bound (`dyn`/`dynUb`), a constant lower bound. A non-constant lower bound was
diagnosed at parse time. CM1 needs `A(lb:ub)` with both bounds runtime.

**Decision.** `Dim` gains `lbDyn` (marking a runtime lower bound; `isDynamic()`
includes it); the parser captures the lower-bound expression into a parallel
`dynLbBounds` (mirroring `dynBounds`), lowered to `Symbol::dynLb`, evaluated at
block entry into a `dynLb_` dope slot in `allocaLocals`. `arrayElementAddr` (and
its callers) bounds-check `i < lb` and offset `i - lb` against the live value;
`LBOUND`/`DIM`/reduction extents and `argExtent` use it. Scope stays single-axis
AUTOMATIC: a dynamic lower bound on a *parameter* is diagnosed (the dyn-param /
`*` calling conventions convey only the upper bound/extent, so a lower-bound
parameter would be sized from the wrong origin).

**Consequences.** `tests/core/dyn_lower.pli` covers runtime `LBOUND`/`HBOUND`/
`DIM`, fill/readback, and a `SUM` reduction over `A(lb:ub)` for several bound
pairs; `bad_dyn_lower.pli` keeps the multi-axis gate. `ctest --test-dir build/cmake` (125) and
`cmake --build build/cmake --target check` stay green.

**Rejected.** Threading a lower-bound argument through the dyn-param / `*`
calling conventions (extend the ABI in a later slice); multi-axis dynamic
arrays; a dynamic lower bound on a parameter in this slice.

---

## ADR-059 — Dynamic multi-axis arrays: a runtime first axis with fixed later axes

**Context.** ADR-050/058 serve a single-axis AUTOMATIC array with a runtime upper
and/or lower bound, allocated as a bare element buffer (offset `i - lb`). A
multi-axis array with any dynamic axis was gated ("must be single-axis"). CM1
needs `A(n,4)` — a 2-D VLA (C analogue `int a[n][4]`) whose first axis is runtime
and later axes are fixed.

**Decision.** Only the **first** axis may be dynamic; later axes stay constant.
The storage is a bare element buffer of `axis0_extent × ∏(later extents)`.
`arrayElementAddr`'s dynamic path accumulates a row-major flat offset with a
compile-time first-axis stride (the product of the fixed later extents) and
per-axis bounds checks (axis 0 against the runtime bounds, later axes against
their constants). `allocaLocals`, `DIM`, reduction counts, and `argExtent`
scale by the fixed later extents; LBOUND/HBOUND report the (runtime) first axis.
Sema rejects a dynamic axis beyond the first and a dynamic lower bound on a
parameter (the calling conventions convey only the upper bound/extent).

**Consequences.** `tests/core/dyn_multi.pli` covers `A(n,4)` for several `n`
(runtime LBOUND/HBOUND/DIM, row-major fill/readback); `bad_dyn_multi.pli`
rejects `A(3,n)`; a constant-upper dynamic array `A(lb:5,3)` runs (the 
`allocaLocals`/LBOUND paths no longer assume a runtime upper bound). `ctest --test-dir build/cmake`
(127) and `cmake --build build/cmake --target check` stay green.

**Rejected.** A dynamic extent on any axis beyond the first in this slice (needs
runtime strides for each such axis, deferred); a dynamic multi-axis array passed
to a `*` parameter beyond the total-extent case; a dynamic structure member
(still gated).

---

## ADR-060 — Dynamic array structure members: a bare buffer-pointer field

**Context.** ADR-050/058/059 serve standalone AUTOMATIC arrays with a runtime
extent, allocated as a bare element buffer whose bounds are recorded at entry.
A dynamic array that is a structure member was gated ("cannot be a structure
member in this stage"); `struct_dyn.pli` needs `1 s, 2 v(n) fixed bin(31)`,
reached by qualification `s.v(i)` on both sides of an assignment.

**Decision.** A dynamic-array member lays out in the LLVM struct as a **bare
buffer pointer** field (`ptr`), not an inline `[N x elemTy]` — the extent is
runtime, so the struct size cannot be compile-time. `llvmTy` emits `ptr` for a
member whose type `isArray && isDynamic`. At block entry, `allocaLocals` pass 3
allocates each member's runtime-sized element buffer (bounds evaluated from its
bound exprs, scaled by any fixed later axes), stores the pointer into the struct
field, and records the live bounds in `memberDyn_` keyed by (symbol, field path).
Subscript addressing loads the buffer pointer (`dynamicMemberBase`) before the
`arrayElementAddr` dynamic path, bounds-checking against the recorded bounds.
The dynamic member bound exprs are lowered in `hir.cpp` and owned by
`HDeclItem::dynMemberBounds`, referenced (non-owning) by
`Symbol::DynMemberH.ub/lb`.

**Consequences.** `tests/core/struct_dyn.pli` covers a fixed scalar member beside
a dynamic member, element write/readback via `s.v(i)` in loops, and scalar-member
integrity across the dynamic buffer; `ctest --test-dir build/cmake` stays green. Because a struct
field is now a pointer to separately-allocated data, a whole-structure storage
copy would copy the pointer, not the pointed-to data — `Sema::checkAssignable`
rejects a whole-structure assignment with a dynamic member (rule 13),
`bad_struct_dyn.pli`.

**Rejected.** An inline `[N x elemTy]` member for a dynamic array (struct size is
not compile-time); supporting whole-structure copy of a struct with a dynamic
member (needs deep copy of each buffer, deferred); a dynamic member of an array
of structures `arr(i).v(n)` (member buffer per element not yet served); `LIKE`
of a struct with a dynamic member is diagnosed, not deep-copied.

---

## ADR-061 — `INITIAL` on a dynamic array: fill the runtime buffer at entry

**Context.** ADR-044 serves an `INITIAL` itemlist on a **fixed-size** array by
expanding it (sema) into `sym->initElems` and storing one constant per element;
a count that does not match the extent is diagnosed at compile time. ADR-050+
serve dynamic (runtime-extent) AUTOMATIC arrays as a bare runtime-sized alloca,
but `INITIAL` on a dynamic array was still gated as rule (26) — the itemlist
cannot be count-checked because the extent is runtime.

**Decision.** `INITIAL` on a dynamic AUTOMATIC array is served by expanding the
itemlist into `sym->initElems` exactly as for a fixed array, but with **no
compile-time count check** (the extent is runtime). At block entry, `emitInitials`
GEPs each constant into its slot of the runtime-sized element buffer, straight
line — no loop — so it re-runs on every activation (AUTOMATIC semantics). To keep
a longer-than-extent itemlist from overflowing the buffer, `allocaLocals` pass 2
pre-sizes the alloca to the larger of the runtime extent and the itemlist length;
the logical extent used for bounds checks (`dynUb_` / `SUBSCRIPTRANGE` / `DIM`)
is unchanged. A dynamic lower bound and a dynamic first axis stay served by the
existing paths (ADR-058/059); multi-axis and structure-member dynamic arrays fill
the same flat row-major buffer.

**Consequences.** `tests/core/dyn_init.pli` covers a full matching itemlist with
an iteration factor, a list shorter than the extent (only the supplied elements
set; the rest stay uninitialized per AUTOMATIC semantics), a dynamic multi-axis
array filling flat row-major, and re-run on every activation; `ctest --test-dir build/cmake` stays
green. `bad_dynamic_array.pli` no longer rejects `INITIAL` on a dynamic array and
now rejects only the multi-axis form.

**Rejected.** Compile-time count-checking of a dynamic itemlist (the extent is
runtime); zero-filling the rest of a short itemlist (AUTOMATIC leaves it
uninitialized, matching scalar/array semantics); a loop for the store (the
itemlist is a fixed constant sequence, straight-line GEPs are leaner).

---

## ADR-062 — Runtime aggregate lengths on a dynamic structure member

**Context.** ADR-060 lays out a dynamic-array structure member `1 s, 2 v(n) fixed
bin(31)` as a bare buffer-pointer field, with the live bounds recorded in
`memberDyn_` at entry. ADR-050/058/059 serve `LBOUND`/`HBOUND`/`DIM` and the array
reductions `SUM`/`PROD`/`ANY`/`ALL` for **standalone** dynamic arrays, reading the
bounds from `dynUb_`/`dynLb_` keyed by the array symbol. The same built-ins on a
**qualified** member array `S.V` were gated (rule 123): sema only recognized a
plain array `VarRef` (`a->sym->ty.isArray()`), and irgen read `a->sym->ty` and
`dynUb_[a->sym]`, which for `S.V` is the struct symbol, not the member.

**Decision.** The array-attribute and array-reduction built-ins accept an
unsubscripted **member array** reference `S.V` as their argument. Sema
(`Sema::typeBuiltin`) recognizes an unsubscripted array by the resolved reference
type `a->ty.isArray()` (a qualified `VarRef` resolves `a->ty` to the member array
type), instead of `a->sym->ty.isArray()`, and derives the reduction element type
from `a->ty.elementType()`. IRGen distinguishes a member array by
`a->memberPath` non-empty: the array type comes from `memberType(a->sym, path)`,
the live lower/upper bounds (incl. a dynamic lower bound) from the `memberDyn_`
slot, and the reduction base from `dynamicMemberBase(...)` (a dynamic member) or
`memberAddr(...)` (a fixed member) instead of `addressOf(a->sym)`. The reduction
loop then walks the member buffer pointer the same way as a standalone dynamic
array.

**Consequences.** `tests/core/struct_dyn_len.pli` covers `LBOUND`/`HBOUND`/`DIM`
and `SUM` on `s.v(n)` for several extents (including 0), a dynamic lower bound
member `s.v(2:n+1)`, and fills then reduces the member buffer;
`tests/core/bad_struct_dyn_len.pli` keeps a scalar member `s.a` rejected as an
array built-in argument (rule 123); `ctest --test-dir build/cmake` stays green. A subscripted member
`S.V(i)` remains rejected (it is a `Subscript`, not an unsubscripted `VarRef`).

**Rejected.** Adding member knowledge to the symbol table (member bounds already
live in `memberDyn_`); requiring the whole structure as the built-in argument
(the built-ins reduce a single array, not a whole structure).

---

## ADR-063 — POINTER as a first-class address type

**Context.** QR1.3 (CM2 of the C-mirror sub-plan) needs `POINTER`, based data,
`->`, `ADDR`, `NULL`, and `ALLOCATE`/`FREE` for linked records. Before based
addressing and allocation can be built, POINTER must exist as a real value type:
declared `DECLARE P POINTER;`, holding the null pointer, the address of a
variable, or another pointer, assignable between pointer variables and compared
for equality/inequality.

**Decision.** Add a `TK::Pointer` scalar type (`Type::ptr()`, `isPointer()`). A
pointer variable is declared with the `POINTER`/`PTR` attribute (parsed into the
attribute bag and rejected if combined with a numeric/string attribute, rule 15)
and lays out in IR as an LLVM `ptr`. Pointer assignment copies the address
(`Sema::checkAssignable` allows pointer→pointer; `IRGen::convert` passes a
pointer through unchanged). `NULL` and `ADDR(x)` are built-ins typed in
`Sema::typeBuiltin` and emitted in `IRGen::emitBuiltin`: `NULL` yields a null
pointer constant, `ADDR(x)` the `addressOf` a variable. Pointer equality and
inequality are emitted as an integer `icmp eq/ne` on the two addresses; ordered
comparisons and mixing a pointer with an arithmetic value are diagnosed (rules
(15),(117)). Following the codebase's no-arg-builtin convention (DATE/TIME),
`NULL` is written `null()` with parentheses, not bare.

**Consequences.** `tests/core/pointer.pli` covers `p = null()`, `p = addr(x)`,
`q = p` pointer assignment, and `=`/`^=` comparisons against the null pointer and
other pointers; `tests/core/bad_pointer.pli` rejects assigning a pointer to a
numeric target; `ctest --test-dir build/cmake` stays green. A pointer value cannot be written with
`PUT LIST` in this stage (diagnosed, rule 110); pointer parameters, based data,
`->`, and `ALLOCATE`/`FREE` remain for later CM2 slices.

**Rejected.** An integer-typed pointer (LLVM `ptr` keeps the address opaque and
avoids accidental arithmetic); allowing bare `NULL` without parentheses (kept
consistent with DATE/TIME and other no-arg built-ins in this compiler); pointer
arithmetic or ordering.

---

## ADR-064 — BASED data and `->` locator qualification

**Context.** ADR-063 added POINTER as a first-class address type. QR1.3 (CM2)
needs based data for linked records: `DECLARE 1 X BASED(P);` where X has no
storage of its own and its members are addressed through the POINTER P, plus the
explicit locator-qualified form `P -> X.FIELD` (rule 124). Both were diagnosed as
unimplemented.

**Decision.** A based structure is a Symbol with a `basedBase` POINTER reference
(resolved in sema from the `BASED(P)` attribute; `BASED` without an explicit
pointer is diagnosed in this stage). It is excluded from `localSyms` (like
`DEFINED`), so it gets no own storage. `IRGen::addressOf(basedSym)` loads the
pointer value (`load(addressOf(basedBase))`), so an unqualified based reference
`X.FIELD` naturally GEPs off the pointer. A locator-qualified reference is a
`VarRef` carrying the left-hand pointer in a new `locPtr` field (mirrored through
HIR lowering); sema types it (locator must be a POINTER, right side a based
variable) and resolves the member path against the based structure type, and irgen
GEPs off the loaded pointer value (`locatorMemberAddr`) in both value emission and
assignment targets.

**Consequences.** `tests/core/based.pli` covers pointing P at an existing
structure via `addr(y)`, writing/reading `rec.a` through P, and the locator form
`P -> rec.a` on both sides of an assignment, observing the writes in `y`'s
storage; `tests/core/bad_based.pli` rejects a locator whose right side is not a
based variable; `ctest --test-dir build/cmake` stays green. A whole based structure as a value, based
array subscripts (`P -> X.arr(i)`), and `ALLOCATE`/`FREE` remain for later CM2
slices.

**Rejected.** Giving a based structure its own storage (it overlays the pointer's
target); requiring the locator pointer to equal the based structure's own
`BASED(P)` pointer (the locator may name any pointer); supporting bare `BASED`
without a pointer (needs an unqualified-locator rule deferred with
`ALLOCATE`/`FREE`).

---

## ADR-065 — ALLOCATE/FREE for based records via heap malloc/free

**Context.** ADR-063/064 added POINTER and based data with `->`. QR1.3 (CM2)
needs the last piece of linked records: `ALLOCATE` (rules 87-88) to create the
heap storage a based structure overlays and `FREE` (rule 90) to release it. Both
were diagnosed unimplemented, citing rule (87).

**Decision.** `ALLOCATE id SET(ref);` heap-allocates the based structure `id`
and stores the address in the POINTER `ref`; `FREE P -> id;` releases the block
addressed by the locator P, and `FREE id;` releases the block addressed by the
based variable's own `BASED` base. Both map to C `malloc`/`free` via two new
runtime entries `pli_alloc`/`pli_free` in `pli_rt_abi.def`. `emitAllocate` sizes
the block from the based structure's LLVM alloc size
(`getTypeAllocSize(llvmTy(sym->ty))`) and stores the returned pointer into the
SET target (a normal pointer `storeTo`); `emitFree` calls `pli_free` on the
loaded locator value or on `addressOf(basedSym)`. Sema requires a based variable
(a `basedBase` symbol) and a POINTER SET target/locator (rule 88/90), and defers
dynamic-extent based arrays and the `IN (AREA)` option to QR2.3.

**Consequences.** `tests/core/alloc.pli` covers two allocations of one based
variable producing independent blocks, locator read/write, and both FREE forms;
`tests/core/bad_alloc.pli` rejects allocating a non-based variable and
`tests/core/bad_alloc_set.pli` a non-pointer SET target; `ctest --test-dir build/cmake` and
`cmake --build build/cmake --target check` stay green. `pli_alloc` raises a hard ALLOCATION error on OOM until
condition handling (M4).

**Rejected.** Calling libc `malloc`/`free` directly in emitted IR (kept behind
the `pli_rt_abi.def` ABI so the C and IR signatures cannot drift, cf. ADR-002);
reusing the based structure's own `BASED` pointer for `ALLOCATE SET` (SET may
name any pointer); serving the `IN (AREA)` option, which needs a runtime
sub-allocator.

---

## ADR-066 — GET LIST list-directed input from SYSIN

**Context.** CM3 (QR1.5) of the C-mirror sub-plan needs list-directed input, the
input counterpart to the existing `PUT LIST`. The `GET` statement (rules
104-109) was diagnosed unimplemented citing rule (104).

**Decision.** `GET [SKIP] LIST (datalist);` reads list-directed values from SYSIN
(stdin) into the data-list references, which sema requires to be assignable
scalar variables (an array element, a structure member, or a plain variable),
not constants or procedures (rule 110). `GET` mirrors `PUT`: it is a
`Stmt::Get`/`HStmt::Get` statement reusing the `items` data list. Four new
runtime entries (`pli_get_list_fixed/float/char/bit` in `pli_rt_abi.def`) read a
whitespace/comma-delimited token from stdin and parse it as i64, double, a
blank-padded character field, or a bit. `emitGet` produces a value of the item's
type and stores it with the same target-addressing as an assignment
(`storeGetTarget`); scaled FIXED DECIMAL input is read as a plain integer and
converted, and `GET` of a CHARACTER member or array element is diagnosed (the
member/array-element character store paths are not served, matching assignment).

**Consequences.** `tests/driver/get.sh` compiles a program that `GET LIST`s a
pair of FIXED, a FLOAT, and a CHARACTER value, verifies each, and prints PASS;
`tests/core/bad_get.pli` rejects reading into a constant; `ctest --test-dir build/cmake` and
`cmake --build build/cmake --target check` stay green.

**Rejected.** Using C `scanf` directly in emitted IR (kept behind the
`pli_*` ABI so signatures cannot drift, cf. ADR-002); supporting `FILE`/`STRING`
sources, `EDIT`/`DATA` specifications, `COPY`, `LINE`, or `PAGE` in this stage
(QR2.5); list-directed `DO`-repetition data-list elements (rule 111).

---

## ADR-067 — STRING ( reference ) list-directed sinks and sources

**Context.** CM3 (QR1.5) of the C-mirror sub-plan needs file/string sources and
sinks. The `STRING ( reference )` stream option (rule 105) routes list-directed
I/O to/from an in-memory character variable instead of SYSPRINT/SYSIN — the
`sprintf`/`sscanf` analogue — and was diagnosed unimplemented citing rule (105).

**Decision.** `PUT STRING(s) LIST(...)` writes the list-directed output into the
NONVARYING character variable `s`; `GET STRING(s) LIST(...)` reads it back. The
target must be a NONVARYING character variable (sema `checkStringTarget`;
VARYING, arrays, and PAGE/SKIP-with-STRING are diagnosed). Rather than a second
set of per-type output/input functions, the runtime keeps a selectable sink
(`out_buf`/`out_cap`/`out_len`) and source (`in_buf`/`in_len`/`in_pos`): `put_raw`
writes into `out_buf` when active and `next_char`/`get_token` read from `in_buf`
when active, so the existing `pli_put_list_*`/`pli_get_list_*` functions work
unchanged. Four new entries (`pli_string_put_open/close`, `pli_string_get_open/
close` in `pli_rt_abi.def`) switch the mode; `put_close` blank-pads the unused
tail of the target. `emitPut`/`emitGet` open the STRING before the item loop and
close it after (target addressed like an assignment left-hand side).

**Consequences.** `tests/core/string.pli` does a `PUT STRING` → `GET STRING`
round-trip and verifies the values are recovered; `tests/core/bad_string.pli`
rejects a non-character STRING target; `ctest --test-dir build/cmake` and `cmake --build build/cmake --target check` stay green.

**Rejected.** Adding a parallel `pli_put_str_*`/`pli_get_str_*` per-type function
set (duplicated the whole list-directed surface); routing through the FILE
option (needs file-handle state, QR2.5); supporting `STRING` with `PAGE`/`SKIP`
or a VARYING target (not meaningful for a fixed in-memory sink/source).

---

## ADR-068 — OPEN/CLOSE and the FILE ( f ) stream option

**Context.** CM3 (QR1.5) of the C-mirror sub-plan needs file sources and sinks —
the `fopen`/`fclose` analogue. `OPEN`/`CLOSE` (rules 100-103) and the `FILE ( f )`
stream option (rule 105) were diagnosed unimplemented; the `FILE` attribute
(rules 39,40) was not declared.

**Decision.** A `FILE`-declared variable (`DECLARE f FILE;`) carries no runtime
storage: its identity is a compile-time slot (0–15) assigned by sema. The runtime
keeps a fixed `FILE*` table (`pli_files[16]`) plus two current-stream globals
(`out_f`/`in_f`). `OPEN FILE(f) TITLE('name') [INPUT|OUTPUT|STREAM|PRINT]` calls
`pli_file_open(slot, name, len, mode)` (`fopen` with "r"/"w"); `CLOSE FILE(f)`
calls `pli_file_close(slot)`. `PUT FILE(f) LIST(...)`/`GET FILE(f) LIST(...)`
call `pli_put_select`/`pli_get_select` before the item loop and the matching
unselect after, so `put_raw`/`next_char` route through the file before
falling back to SYSPRINT/SYSIN — reusing the same per-type `pli_put_list_*`/
`pli_get_list_*` functions as the STRING sink/source (ADR-067). sema's
`checkFileTarget` resolves `FILE ( f )` to the symbol and requires it to be a
FILE variable; FILE and STRING are mutually exclusive per statement. OPEN without
a `FILE ( f )` option is diagnosed (this stage names one file).

**Consequences.** `tests/driver/file.sh` does a `PUT FILE` → `GET FILE` round-trip
against a relative filename in the gitignored test output directory and verifies
the values; `tests/core/bad_file.pli` rejects a numeric variable as a FILE target;
`ctest --test-dir build/cmake` and `cmake --build build/cmake --target check` stay green. `IDENT`/`LINESIZE`/`PAGESIZE`,
`RECORD`/`UPDATE`/`KEYED`/`ENVIRONMENT`, and record I/O stay M6.

**Rejected.** Giving each FILE variable real runtime storage (it is only ever the
compiler-resolved name of a slot here); a new `TK::File` (would force a case in
every type switch for a value that never reaches arithmetic); `FILE` with `PAGE`/
`SKIP` (not part of this stage's stream surface).

---

## ADR-069 — edit-directed `PUT/GET EDIT` with common format items

**Context.** CM3 (QR1.5) of the C-mirror sub-plan needs edit-directed transmission
(rule 108) — the `printf`/`scanf` analogue. `PUT [SKIP] [PAGE] LIST` existed, but
`EDIT`/`DATA` were diagnosed unimplemented; the format items (rules 44-55) had no
engine.

**Decision.** `PUT/GET EDIT ( datalist ) ( formatlist )` (the real-PL/I spelling;
the TR grammar's outer-parenthesis reading is OCR-ambiguous) is served for the
common items: the numeric `F(w,d)`, the character `A(w)`, and the control
`X(w)`, `SKIP(n)`, `PAGE`, and `LINE(n)`. The AST statement carries a flat
`formats` list (`FormatItem`/`HFormatItem`) alongside the existing `items`; each
data item is paired in order with the next `A`/`F` format while the control items
act between them without consuming data. `A`/`F` require a CHARACTER/numeric item
(respectively); for GET every item must be an assignable reference. IRGen walks
the format list with a data index, emitting `pli_put_edit_char`/`_fixed`/`_float`/
`_x`/`_skip`/`_page`/`_line` for output and `pli_get_edit_num`/`_char`/`_x`/
`_skip` for input; output routes through `put_raw` and input through `next_char`
so the STRING (ADR-067) and FILE (ADR-068) sources/sinks are honoured. A FIXED
value is rescaled from its stored `10^scale` representation to `d` fractional
digits (rounding half away from zero) before right-justification in width `w`;
GET `F(w,d)` parses the field to a double and the target conversion applies the
scaling.

**Consequences.** `tests/core/edit.pli` round-trips `F(w)`, `A(w)`, `X(w)`, and
`F(w,d)` through a STRING buffer and verifies the spacing content; `bad_edit.pli`
diagnoses the unimplemented `E` format and a GET data item that is not a
reference. `ctest --test-dir build/cmake` and `cmake --build build/cmake --target check` stay green; emitted IR shows the paired
`pli_put_edit_*`/`pli_get_edit_*` calls. `DATA`, `COPY`, `LINE` options,
format iteration `(n) (item)`, `E`/`B`/`C`/`P`/`COLUMN`/`R` items, a standalone
`FORMAT` statement, and a third `F` scale operand stay diagnosed (M5/D1).

**Rejected.** Reusing the list-directed `pli_put_list_*`/`pli_get_list_*`
functions (they separate and tokenize, not position in fixed-width fields); an
`E` scientific item in this slice (FLOAT uses `F`); an implicit-decimal-point
`F(w,d)` read (a field with an explicit `'.'` is parsed; the implied-decimal form
is not).

---

## ADR-070 — `E(w,d)` scientific format and structures by value

**Context.** Two CM tails of the C-mirror sub-plan. CM3 left `E` (and `B`/`C`/
`P`/`COLUMN`/`R`) diagnosed unimplemented by ADR-069; CM1 needed a whole
structure usable as an expression value — a structure-valued function
(`RETURNS` a structure), a structure argument passed by value, and a
structure-returning call assigned to a same-shape structure (rule 127).

**Decision (E-format).** `E(w,d)` is served for both output and input alongside
the ADR-069 items. Output converts the item to FLOAT and emits
`pli_put_edit_float_e`, which formats scientific notation with one leading digit,
`d` fractional digits, and a signed two-digit exponent (e.g. `1.25E+01`),
right-justified in width `w`. Input reuses `pli_get_edit_num` (its `strtod`
already parses the exponent form) and converts to the target. `E` requires a
numeric item (rule 53).

**Decision (structures by value).** A structure is a first-class value carried by
its address (`Val.ptr`). A structure-valued function is declared `RETURNS(NAME)`
where `NAME` is an enclosing structure variable whose shape the function takes
(a deep copy of its type, like a LIKE template); sema resolves it into `retTy`.
Its ABI is a hidden result pointer: the function returns `void` and the caller
allocates the result buffer, passes its address as the first argument, and a
`RETURN(struct)` copies the value into it — avoiding a by-value struct return in
the ABI. A whole-structure argument is passed BY VALUE: `argAddr` copies the
source storage into a fresh buffer, so the callee's writes never reach the
caller's structure (scalars and arrays stay by reference). Whole-structure
assignment accepts any structure-valued RHS (variable, minor-structure member,
or a structure-returning call).

**Consequences.** `tests/core/e_format.pli` round-trips `E(w,d)` through a STRING
buffer and checks the rendered content; `tests/core/struct_return.pli` exercises
a structure-returning function, a structure-valued assignment, and a by-value
argument. `ctest --test-dir build/cmake` (149/149) and `cmake --build build/cmake --target check` stay green; emitted IR shows the
hidden result buffer and the by-value `memcpy`. `RETURNS` of a non-structure name,
a dynamic-member structure, or a structure-returning function with `ENTRY`
statements are diagnosed. `DATA`, `COPY`, `LINE` options, format iteration,
`B`/`C`/`P`/`COLUMN`/`R`, a standalone `FORMAT`, and a third `F` scale operand
stay diagnosed (M5/D1).

**Rejected.** A true by-value struct return in the LLVM ABI (sret requires
changing the caller/callee return convention for one type); struct-returning
functions with `ENTRY` statements in this slice; inline structure definitions in
`RETURNS` (a declared template name is the supported form).

---

## ADR-071 — Recursive `%INCLUDE` before lexical analysis

**Context.** QR1.6 and CM4 require the safe subset of the C28-6571-3 Chapter 9
processor before replacement and conditional directives. A raw `%` previously
reached the language lexer and failed as an invalid character. Included text
must itself be scanned for includes, while apparent directives in PL/I comments
and character strings must remain source text.

**Decision.** A preprocessor stage runs before `Lexer`. It recognizes directives
only outside comments and character strings and implements `%INCLUDE` with one
member or path. Resolution starts in the containing file's directory, with a
`.inc` fallback for extensionless member names; quoted paths are accepted for
filesystem-oriented sources. Included text is recursively processed in place.
An active canonical-path stack rejects include cycles. Missing members,
malformed includes, and every other directive are diagnosed with a
C28-6571-3 Chapter 9 citation. Separate handler stubs provide the dispatch points
for declarations and replacement, activation, conditionals, loops, transfers,
and compile-time procedures.

**Consequences.** `tests/core/include.pli` exercises nested relative includes,
quoted and unquoted members, and ignored directives inside a comment and string.
`bad_include.pli` rejects a missing member, `bad_include_cycle.pli` rejects a
cycle, and `bad_preprocessor.pli` proves that an unimplemented `%IF` is
diagnosed by its stub rather than leaking into the lexer. The driver now feeds
the expanded source to diagnostics and the lexer.

**Rejected.** Treating include text as a lexer token stream (nested includes
must be expanded first); silently passing unsupported directives through;
implementing Chapter 9 replacement or control flow in this slice; include
search-path flags and the implementation-defined multi-identifier data-set form
before a concrete use case requires them.

---

## ADR-072 — Scalar math built-ins lowered through pli_* runtime wrappers

**Context.** The C-mirror sub-plan (CM5) maps the remaining QR2.7 Appendix 1
functions to C `<math.h>`. `FLOOR`, `CEIL`, `SQRT`, `EXP`, `LOG`, `SIN`, `COS`,
and `TAN` each take one numeric argument and yield a FLOAT value. The runtime
already links `<math.h>` (used by `pli_round`, `pli_mod_dd`).

**Decision.** Each built-in is typed in `Sema::typeBuiltin` (one numeric
argument, `FLOAT(6)` result, non-numeric argument diagnosed with rule (123))
and lowered in `IRGen::emitBuiltin` to a call of a thin `pli_*` wrapper in
`runtime/pli_rt.c`, registered in `pli_rt_abi.def` so the emitted IR ABI cannot
drift from the C ABI. `LOG` is the natural logarithm. The argument is converted
to FLOAT before the call.

**Consequences.** `tests/core/math.pli` checks each built-in against an expected
value within a small tolerance (`ABS` delta) and prints `PASS math`;
`bad_math.pli` proves a non-numeric argument is diagnosed with its rule number.
Inspection of `-emit-llvm` shows `double @pli_*(double)` calls and declarations.

**Rejected.** Emitting `llvm.*` math intrinsics directly or calling `math.h`
symbols from IRGen: both would bypass the ABI-def single source of truth and
add the only non-`pli_*` external surface. Complex component/conjugate and the
remaining Appendix 1 families stay for later CM5 slices.


---

## ADR-073 — Complex values as an `{double,double}` pair, expression-only

**Context.** The C-mirror sub-plan (CM5) starts QR2.2 complex work with the
component/conjugate operations `COMPLEX`, `REAL`, `IMAG`, and `CONJG`
(Appendix 1). These need a complex value to flow through expressions, but full
complex declarations, arithmetic, conversions, and I/O are out of this slice's
scope.

**Decision.** A new `TK::Complex` type kind represents a complex value as an
LLVM `{double,double}` struct (real, imaginary), mapped by `llvmTy`. A
materialised complex value is carried in a new `Val::cpx` field rather than the
scalar `reg`. `COMPLEX(a,b)` builds the pair with `insertvalue`; `REAL(z)` and
`IMAG(z)` extract a part with `extractvalue` as a FLOAT; `CONJG(z)` negates the
imaginary part (`fneg`) and rebuilds the pair. Constant operands fold away
through LLVM's optimizer. `TK::Complex` is not added to `isNumeric` and is not
wired into storage, conversion, assignment, arithmetic, or list-directed I/O
(PUT of a COMPLEX value is diagnosed, mirroring POINTER).

**Consequences.** `tests/core/complex.pli` checks each built-in within a small
tolerance and prints `PASS complex`; `bad_complex.pli` proves a non-complex
argument to `REAL` is diagnosed with rule (123). `-emit-llvm` on a runtime
(variable) operand shows the `insertvalue`/`extractvalue`/`fneg` sequence; the
constant case folds to a single `double`. A COMPLEX value cannot yet be stored
in a variable or written out, which stays for the QR2.2 complex type work.

**Rejected.** A full `COMPLEX` data attribute with storage/assignment this
slice (too large, and not the sub-plan's "start with" item); reusing `TK::Struct`
to fake a complex (semantically wrong and would invite struct-path confusion);
adding `TK::Complex` to `isNumeric` (complex is not a real arithmetic type for
the existing `+ - * /` operators).

---

## ADR-074 — COMPLEX as a storable data type with real↔complex conversion

**Context.** The C-mirror sub-plan (CM5) completes the complex type begun in
ADR-073: `COMPLEX` should be usable as a declared variable, not just a transient
expression value. TR 25.084 rules (14),(15) list `COMPLEX` among the data
attributes, and the pair must be assignable and read back.

**Decision.** `COMPLEX` is a data attribute accepted by the declaration parser
(`AttrBag.complex`, conflicting with any other data attribute under rule (15))
that yields `Type::complexTy()`. IRGen wires the `{double,double}` pair through
storage and assignment: `loadSym` loads it into `Val::cpx`, `storeScalarTo`/
`storeTo` store it, and `convert` implements the real↔complex rules (complex→
complex passes through, complex→real takes the real part, real→complex sets a
zero imaginary part). `Sema::checkAssignable` allows these same conversion pairs
so assignment type-checks match the codegen.

**Consequences.** `tests/core/complex_var.pli` declares complex variables,
assigns a `COMPLEX(a,b)` value, assigns a real (imag part 0), assigns complex to
a real variable (real part), and reads back with `REAL`/`IMAG`/`CONJG`;
`bad_complex_var.pli` proves COMPLEX combined with another data attribute is
rejected under rule (15). `-emit-llvm` shows `store { double, double }`/
`load { double, double }` and `insertvalue`/`extractvalue` sequences. Complex
arithmetic (`+ - * /`), imaginary constants, and complex list-directed I/O stay
unimplemented (PUT of a COMPLEX value is diagnosed).

**Rejected.** Adding `TK::Complex` to `isNumeric()` (would make the existing
arithmetic operators treat a complex pair as a single real scalar and
miscompile); implementing complex arithmetic in this slice (a separate, larger
effort, out of the "declare, assign, convert" scope).

---

## ADR-075 — Mixed void/function ENTRYs: one common impl type, no fall-through

Context. ADR-026 shares one implementation function across a procedure's
primary entry and its ENTRY statements, returning one type: every
function-valued entry point (the procedure's own RETURNS and each ENTRY's
RETURNS, rule (34)) must agree on it, and a truly mixed return type is
diagnosed. Two gaps remained: a void (non-function) primary coexisting with
function ENTRYs had no specified shape, and the impl's segments fell through
into each other in body order, so a void primary segment could execute a
function segment's code (or emit a `ret void` inside a valued function).

Decision. The shared impl returns the single result type shared by every
function-valued entry point (void when none); a void primary may coexist with
function ENTRYs (`entry_mixed.pli`). The type agreement is enforced at both
ends: sema rejects a plain RETURN when the impl's common type is non-void and
a RETURN(value) when it is void (rules (56),(81); `bad_entry_ret.pli`), and it
tracks the current ENTRY segment through nested Group/Begin/DO bodies. Codegen
never falls through: each segment closes with a branch to its own return pad,
and each pad returns the impl's type. A RETURNS attribute on a non-ENTRY
DECLARE item is diagnosed (rule (34); `bad_returns_attr.pli`).

Consequences. `entry_mixed.pli` covers a void primary beside two function
ENTRYs plus an external ENTRY...RETURNS function call; the linkage (`.c`
helper, cross-unit link) reuses the existing `cinterop` pattern. Truly mixed
valued types stay diagnosed; USES/SETS/REDUCIBLE entry attributes stay
out of scope.

---

## ADR-076 — ON ERROR: handler-id stack, frameless units, ONCODE 1/0

Context. ADR-009 specifies the M4 condition mechanism (runtime handler stack,
units compiled to functions taking the establishing frame, compile-time
enable-state). The first served slice is ERROR only with the ONCODE code, and
it must not disturb programs that establish no handlers.

Decision. The runtime owns a stack of handler ids (0 means the SYSTEM action;
an empty stack behaves the same). Each established ON-unit gets a dense
1-based id and its own internal `void()` function; SIGNAL reads the top id
and either aborts (system action, exit 8 via the existing ERROR path) or
calls the handler with `pli_set_oncode(1)` around it, then resumes after the
SIGNAL. ONCODE() reads the runtime value: 1 inside a SIGNAL-raised unit, 0
elsewhere. Units run without the establishing frame, so sema diagnoses
automatic-variable access (including DO control variables), RETURN, nested
ON, DECLARE, ENTRY, calls needing static links (diagnosed at codegen, where
envs are known), and GO TO in an ON-establishing procedure. Scoping is
dynamic: procedure entry saves the depth and every RETURN plus fall-through
restores it; BEGIN blocks restore on exit; REVERT pops (a pop on an empty
stack is a no-op). When the module establishes no handlers, no condition code
is emitted at all. SNAP parses with a no-effect warning. Non-ERROR conditions
are diagnosed at parse time with their rule numbers (`bad_on_cond.pli`).

Consequences. `on_error.pli` (golden) covers establish/raise/resume, ONCODE
inside and out, re-establishment after REVERT, and the SYSTEM/REVERT no-op
path. Frame-carrying units, computational and I/O conditions, FINISH, and
non-local GO TO unwinding stay diagnosed for later slices.

---

## ADR-077 — %REPLACE: token-level substitution as a marked extension

Context. TR 25.084 defines no preprocessor: the only comment form is
`/* ... */` (rules (149)-(151)), and `%` is not a source character.
`%REPLACE` is requested anyway as an important directive, so it is served
as a documented dialect extension, not as spec conformance (it also lifts
the ARCHITECTURE non-goal #2 bar for this one directive only).

Decision. `%REPLACE name BY <tokens> ;` is expanded in the lexer after the
full token stream is built and before parsing: every later `Word` matching
the name is replaced by copies of the collected tokens, stamped with the
use-site location. One left-to-right pass: a use sees only earlier
directives, and spliced tokens are not re-expanded, so self-reference
terminates. Strings and comments never surface as words, so their contents
are unaffected. Only `%REPLACE` is served; any other `%` directive and any
malformed directive (missing name, missing BY, empty replacement) is
diagnosed, citing ADR-077 instead of a TR rule number. The directive's own
`;` terminates the directive and is not part of the replacement text.

Consequences. `replace.pli` covers single-token (array bound, value) and
multi-token (whole statement) substitution plus string immunity;
`bad_replace.pli` covers non-REPLACE directives. Redefinition takes the
last definition. `%INCLUDE`, `%IF`, `%DECLARE`, and recursive expansion
stay out of scope.

---

## ADR-078 — %INCLUDE search paths: file dir, -I, env, exe-relative default

Context. ADR-071 resolves `%INCLUDE` only against the including file's
directory, so shared snippet libraries need absolute paths baked into
sources. Clang solves the same problem with an ordered search (-I, CPATH,
built-in defaults) plus `-v` visibility.

Decision. Search in order: the including file's directory (unchanged),
repeatable `-I` (`-I dir` and `-Idir`, first wins), colon-separated
`PLIC_INCLUDE_PATH` (CPATH-like, skipped when empty), then the
executable-relative `share/plic/include` default (mirroring the runtime-lib
fallback idiom; a missing default simply never hits). `-v` prints the
configured dirs. No `-isystem`/`-iquote` split: one ordered list is enough
for snippet libraries.

Consequences. `driver/include_dirs` covers -I discovery, first-wins order,
env discovery, missing-file rejection, and the -v default listing.

---

## ADR-079 — Small binaries: sectioned runtime archive + link-time strip

Context. `libpli.a` is a single object, and static archives link at object
granularity, so any runtime reference pulled all of `pli_rt.c` into every
binary: a hello-world carried 85 runtime functions. Splitting the source
per area was rejected as churn against active feature work.

Decision. Compile the runtime with `-ffunction-sections -fdata-sections`
and always pass the platform strip flag on the link step (`-dead_strip` on
macOS, `--gc-sections` elsewhere; `--release` already stripped). Hello now
keeps exactly its reachable set (`pli_rt_init/fini`, `put_skip`,
`put_list_char`).

Consequences. `driver/link` asserts an unused probe (`pli_sin`) is absent
and a used one present. A future source split composes with this unchanged.

---

## ADR-080 — Programmer-named conditions: use-declared names, tagged dispatch

Context. Rule (99) names conditions as `CONDITION (identifier)`, but no TR
production declares the name (rule (15) has no CONDITION attribute), so
names are use-declared in first-use order, consistent with implicit
declarations (ADR-011). Dispatch must isolate conditions while sharing
block scoping with ERROR.

Decision. Sema registers each name program-wide (key = order + 1, key 0 is
ERROR) and rejects names that collide with a declared variable, parameter,
or procedure, and `CONDITION(ERROR)`. The runtime stack carries tagged
(key, id) entries: SIGNAL runs the topmost handler for its own condition
(or aborts when none), REVERT drops the topmost entry for its condition
(no-op when none), and depth/reset scope both conditions uniformly.
Handlers are per-(key, id); only ERROR touches ONCODE, so units observe
state through globals/output.

Consequences. `on_cond.pli` (golden) covers per-condition dispatch beside
ERROR, resume, and re-establishment; `bad_on_cond_decl.pli` and
`bad_on_cond_error.pli` pin the two diagnostics. Computational, I/O,
FINISH, AREA, and CHECK conditions stay diagnosed.

---

## ADR-081 — Minimal DISPLAY: one scalar plus a newline

Context. Rule (114) is `DISPLAY ( expression )` (Y33 attests a scalar print
and a REPLY form). The runtime terminates lines lazily (a `col` counter plus
`fini`), while DISPLAY must end its own line eagerly.

Decision. Serve `DISPLAY (scalar)` for fixed/float/char/bit via four
`pli_display_*` runtime functions sharing the list-directed value formats;
array/struct operands are diagnosed by sema, POINTER/COMPLEX at codegen
(mirroring PUT LIST), and `REPLY` stays diagnosed. Each call starts on a
fresh line (ending a pending PUT line first, as SKIP does) and resets the
column/item state, so mixed PUT/DISPLAY output never joins or splits lines.

Consequences. `display.pli` (golden) covers all four scalar types;
`bad_display.pli` pins the non-scalar diagnostic. `REPLY` is a later slice.

---

## ADR-082 — Quoted %REPLACE operands are re-scanned as source text

Context. Iron Spring writes replacements as double-quoted strings
(`%replace X by "...";`), but `"` is not a plic source character. The
quoted form must work without making `"..."` legal elsewhere.

Decision. The lexer produces a dedicated `DqString` token (`""` escapes a
quote, as with `'`). A replacement that is exactly one `DqString` is
re-lexed as source through a fresh lexer over the contents (locations
stamped at the directive; nested directives are not expanded, keeping the
single-pass guarantee); anything mixing quotes with raw tokens is
diagnosed. The parser rejects a stray `DqString` with an explicit
diagnostic instead of the generic expression error.

Consequences. `replace_quoted.pli` (golden) covers quoted single-token,
quoted multi-token, and unquoted coexistence; `bad_replace_mixed.pli` and
`bad_dqstring.pli` pin the two diagnostics. Unquoted behavior is unchanged.

---

## ADR-083 — Preprocessor conditionals: %IF over integer variables

Context. CM4 needs conditional compilation (`#if` analogue); the Chapter 9
stubs reject everything past `%INCLUDE`. Literals-only conditions would
prove machinery without utility, so minimal integer variables ship in the
same slice.

Decision. `%DECLARE a, b;` declares integer variables (default 0;
redeclaration keeps the value, so double inclusion is idempotent);
`%X = expr;` assigns (undeclared target and bare `%X` diagnosed).
`%IF expr %THEN directive [%ELSE directive]` evaluates literals, vars,
parens, unary minus, `+-*/` (div-by-zero diagnosed), comparisons, and
`& | ¬` (all not-sign spellings) to select exactly one arm; arms are full
directives run or structurally skipped recursively, so nesting, conditional
`%INCLUDE`, and conditional `%REPLACE` text all work. Skipped arms have no
effects and raise no file errors; newlines stay preserved for diagnostics.
`CHARACTER` variables, `%ACTIVATE`, and the other stubs stay diagnosed.

Consequences. `pp_if.pli` (golden, with `pp_yes.inc`/`pp_no.inc`) covers
taken/untaken/else/nested arms; `bad_pp_if.pli` pins the undeclared-name
diagnostic. `%DO` groups (multi-directive arms) stay out per the subplan.

---

## ADR-084 — Complex arithmetic over pairs, exact equality, imaginary constants

Context. CM5 serves complex values as {double,double} pairs with REAL/IMAG/
COMPLEX/CONJG already in place, but operators were missing: arithmetic
diagnosed complex operands, `2i` was rejected at lex time, and comparisons
silently compared real parts only.

Decision. `+ - * /` over complex-or-numeric operands yield COMPLEX (mixed
reals convert with a zero imaginary part through the existing conversion);
`/` divides by c^2+d^2 inline; `**` on complex stays diagnosed. `=`/`^=`
compare part-wise exactly; ordered comparisons are diagnosed. An imaginary
constant `2i` is a complex value with a zero real part (fractional and
binary-radix forms reuse the existing value parsing).

Consequences. `complex_arith.pli` covers all four operators, mixed reals,
imaginary constants, and both equalities; `bad_complex_power.pli` and
`bad_complex_cmp.pli` pin the two diagnostics. Complex I/O and remaining
Appendix-1 math stay out. Bare factored `a, b <attr>;` typing only the
last item is a known pre-existing parser limitation, untouched here.

---

## ADR-085 — Complex output as real, sign, imaginary, I

Context. CM5 values exist with arithmetic served, but output was diagnosed
while input parsing (`4+6I` back into a pair) is a separate string-parsing
feature. List-directed input of complex also slipped past sema to a codegen
backstop, invisible to `-fsyntax-only`.

Decision. `PUT LIST` and `DISPLAY` print complex as `%.6g%+.6gI` (real,
sign, magnitude, I) through `pli_put_list_complex` / `pli_display_complex`,
the latter framed by the DISPLAY line discipline. `GET LIST` of complex is
diagnosed in sema beside the struct case, so front-end checks reject it.

Consequences. `complex_io.pli` (golden) covers single/multi-item PUT and
DISPLAY including negative parts; `bad_get_complex.pli` pins the input
diagnostic. Complex input parsing stays out.

---

## ADR-086 — Complex input as re+imI tokens through element pointers

Context. Output serves `re+imI`; input was diagnosed in sema only, after
slipping past it to a codegen backstop invisible to `-fsyntax-only`.

Decision. `pli_get_list_complex` parses one token: an optional trailing
`I` selects complex shape, split at the last interior sign that is not an
exponent marker (so `1e-3+2I` works); no `I` means a bare real with zero
imaginary part; missing or malformed parts read as zero, mirroring the
other lenient readers. IRGen reads through element pointers into a pair
alloca and loads it, reusing the normal store path; the sema diagnostic
is lifted (the codegen backstop stays as defense).

Consequences. `driver/get_complex` covers both shapes plus the bare-real
rule; the transient `bad_get_complex.pli` pin is removed.

---

## ADR-087 — ASIN, ACOS, ATAN2, CBRT through thin runtime wrappers

Context. The Appendix-1 math family stops at ATAND, leaving the remaining
C counterparts ASIN, ACOS, two-argument ATAN2, and CBRT unserved.

Decision. ASIN/ACOS/CBRT join the one-argument table (numeric in, FLOAT
out); ATAN2 gets its own two-numeric-argument block in C order (y, x),
mirroring the one-arg shape otherwise. All four lower through thin
`pli_*` wrappers over C99 `asin`/`acos`/`atan2`/`cbrt`, like the family.

Consequences. `math4.pli` checks all four within tolerance;
`bad_math4.pli` pins arity and numeric diagnostics.

---

## ADR-088 — Decimal I/O prints and reads the 10^q point

Context. FIXED DECIMAL values store integer x 10^q, but PUT printed the
raw integer (`12.5` as `1250`) and GET read it back unscaled: silently
wrong output with no test coverage.

Decision. New `pli_put_list_decfixed` / `pli_display_decfixed` print
exactly q fraction digits (the DISPLAY form framed by the line
discipline); `pli_get_list_decfixed` scales the token (truncating beyond
q, lenient like the other readers). IRGen routes scaled FIXED DECIMAL
through them; the GET value is truncated to the target width without
rescaling so the store passes it through (an i64-into-narrow store
miscompiled this once during development).

Consequences. `decimal_io.pli` (golden) and `driver/get_decimal` cover
output, DISPLAY, and round-trip input. Overflow checks stay out (D1/QR2).

---

## ADR-089 — FIXED BINARY overflow traps to hard ERROR

Context. QR1.2 needs overflow checks, but routing them needs a SIZE
condition (QR1.4). Wraparound was silent. The SUBSCRIPTRANGE interim
(M2) sets the precedent: check now, hard error now, routable later.

Decision. `+ - *` over FIXED BINARY lower through overflow intrinsics
(width-generic via bit width) and unary minus guards INT_MIN; a set flag
branches to `pli_fixed_overflow`, which raises through the ERROR path so
a future ON ERROR/SIZE already observes it. FLOAT, BIT-modular, and
DECIMAL-precision arithmetic are untouched. `TRUNC`/`MOD` sdiv edges and
decimal precision overflow stay follow-ups; condition prefixes will gate
the checks in QR1.4.

Consequences. `driver/overflow` covers all four traps plus in-range
edges; the `tests/ir` arith/func expectations track the checked shape.

---

## ADR-090 — Dynamic lower-bound params read both bounds at entry

Context. QR1.1 serves single-axis `A(lb:ub)` locals (ADR-058) and `x(k)`
params (ADR-054), but `x(l:u)` was diagnosed: the convention was thought
to convey only the upper bound, so a lower-bound param would index from
the wrong origin.

Decision. No ABI change. The bound exprs name caller-supplied params
already passed by reference, so the callee evaluates both at entry into
`dynUb_`/`dynLb_` (mirroring locals). Indexing is remap-by-position:
`x(l)` addresses the caller's first element, with per-axis
SUBSCRIPTRANGE and `LBOUND`/`HBOUND`/`DIM`/reductions over the live
bounds. Multi-axis dynamic params stay diagnosed.

Consequences. `dyn_param_lower.pli` covers l=1, remapped l=0/2/5,
writes-through, and a function result; `bad_dyn_param.pli` keeps only
the multi-axis case and `bad_dyn_lower.pli` the beyond-first-axis
lower case.

---

## ADR-091 — Whole-structure copy with dynamic members deep-copies

Context. QR1.1 serves whole-structure copy for fixed shapes by storage
`memcpy` (rule 127), but a struct holding a dynamic-array member stores
a buffer pointer: `memcpy` would alias the source buffer, so a later
write through either side would corrupt the other. The copy was
diagnosed rather than miscompiled.

Decision. Plain assignment `t = s` (identical shapes) deep-copies:
save each target buffer pointer, `memcpy` the storage, restore the
pointers, then `memcpy` each buffer's contents positionally (lower
bounds may differ; only the extent matters). Live extents are compared
first and a mismatch traps through `pli_subscript_oob` rather than
overflowing or silently truncating. Non-`VarRef` struct sources are
diagnosed. `LIKE`, `RETURNS`, by-value arguments, and `BY NAME` stay
diagnosed follow-ups (QR2.1); struct-typed call-argument checking for
nested callees is a known hole (params resolve after callers type-check,
so the check is skipped) and needs its own fix.

Consequences. `struct_dyn_copy.pli` covers scalar/element copy,
`LBOUND`/`HBOUND`/`DIM`/`SUM` over the copied member, and
deep-not-aliased divergence; `bad_struct_dyn.pli` now pins the
`LIKE`-with-dynamic-member diagnostic.

---

## ADR-092 — INITIAL on structures with a trailing dynamic member

Context. QR1.1 serves `INITIAL` on dynamic arrays (ADR-061) and on
fixed-member structures (ADR-057), but a struct-level itemlist covering
a dynamic member was rejected with a misleading leaf-count diagnostic:
the member's runtime extent counted as one leaf. Member-level
`INITIAL` (on a `2`-level item) is silently dropped, for fixed members
too — a separate pre-existing hole left untouched here.

Decision. Only a trailing top-level dynamic array member with scalar,
non-`CHARACTER` elements is served: the flat itemlist (already
flattened for iteration factors, `*`, groups) fills the static leaves
first with the usual count check ("too few" diagnosed), then one buffer
element per remaining value with no count check (the extent is
runtime), each folded against the element type. Codegen stores the
statics to their fields and the remainder straight-line into the loaded
member buffer, which pass 3 pre-sizes by the whole itemlist length (an
over-approximation — only trailing values target the member — mirroring
the ADR-061 pre-size). Any other dynamic layout (non-trailing, nested,
struct/`CHARACTER` elements) is diagnosed with rule (26), never
silently misfilled. The shape walk tests each top-level member for
being or holding a dynamic array directly, since `hasDynamicMember`
only sees dynamics nested inside its argument.

Consequences. `struct_dyn_init.pli` covers full/short/iterated lists,
bounds inquiries, per-variable buffers, and reactivation;
`bad_struct_dyn_init.pli` pins the non-trailing and nested
diagnostics.

---

## ADR-093 — BY NAME copies dynamic members by buffer contents

Context. QR1.1 serves `BY NAME` across differing layouts (ADR-043) and
plain whole-structure deep copy (ADR-091), but a same-named dynamic
member was storage-copied: the field holds a buffer pointer, so the
target aliased the source buffer and later writes bled across. Sema
already requires identical array types for `BY NAME` array members, so
the mismatch shape was diagnosed (rule (86)) and only the identical
shape miscompiled.

Decision. Thread each side's symbol and root field path through
`emitByNameCopy` (layouts may differ, so paths extend independently on
recursion) and copy a matched dynamic member's buffer contents
positionally, never the pointer field. Live extents compare first with
a mismatch trap through `pli_subscript_oob` (same convention as
ADR-091); unresolvable buffers are diagnosed with rule (13). No sema
change was needed. Fixed members keep their paths untouched.

Consequences. `struct_by_name_dyn.pli` covers cross-layout matching,
`SUM` over the copied member, skip-on-absent both ways, and
deep-not-aliased divergence; `bad_by_name_dyn.pli` pins the
dynamic-vs-fixed pairing diagnostic.

---

## ADR-094 — Callee parameters resolve before any body is typed

Context. Argument checks (`checkAssignable` on `CALL` and function-call
arguments, rules (34),(78)) read the callee's `paramSyms`, but those
resolved in `processProc` — i.e. in procedure order. A caller typed
before its callee saw an empty descriptor list and skipped every check,
so e.g. a whole-structure value with a dynamic member passed by value
to a nested procedure compiled cleanly into a pointer-aliased
`memcpy` (the ADR-091 follow-up hole).

Decision. Resolve every procedure's own and `ENTRY` parameters in pass
1b right after its declarations are collected; `processProc` reuses the
same `resolveProcParams` helper, which is a no-op when the lists are
already populated (additionally guarded inside `resolveParams`). No
diagnostic wording or accepted surface changes otherwise — previously
silent mismatches now diagnose, previously valid calls type-check
identically.

Consequences. `bad_struct_dyn.pli` gains the by-value-argument case
alongside its `LIKE` case; the full suite stays green (201/201), so no
passing test relied on the hole.

---

## ADR-095 — FIXED DECIMAL overflow traps to hard ERROR

Context. QR1.2 serves FIXED DECIMAL storage, scaled arithmetic, I/O,
and comparison (ADR-006/056/088), and ADR-089 traps FIXED BINARY
`+ - *`/negation while explicitly leaving DECIMAL precision overflow
wrapping silently: `999.99 + 0.01` into `(5,2)` printed `1000.00`, and
narrowing conversions truncated. Full precision conformance (widened
intermediates, exact result precisions) is D1/QR2 scope, not this slice.

Decision. Two complementary checks through the existing
`pli_fixed_overflow` hard-ERROR path (routable by a future SIZE, same
as ADR-089): binary `+ - *` and the `MULTIPLY` builtin use width-checked
ops for decimal intermediates too (a wrapped intermediate always
exceeds any declared digits); narrowing conversions trap past the
target — `10^prec` digits for a `FIXED DECIMAL` target at prec 18 or
below (any i64 fits wider targets, so they skip), storage width for a
32-bit `FIXED BINARY` target — with statically fitting values
(same-or-wider decimal source after rescale) skipping the check and
scale-up rescaling itself overflow-checked so the magnitude check never
reads a wrapped value. Unary minus needs no guard: every storable
decimal magnitude fits its width, so negation cannot wrap.

Consequences. `driver/decimal_overflow` covers add/sub/mul/convert
traps plus fitting edges (rescaled narrowing, decimal-to-binary);
`decimal.pli` and `decimal_io.pli` stay green unchanged. Known
limitation: an intermediate wider than its storage width traps even
when the final target could hold the value — serving that needs the
deferred widened intermediates.

---

## ADR-096 — FLOAT to FIXED conversions trap outside the range

Context. QR1.2 traps FIXED arithmetic and narrowing overflow (ADR-089,
ADR-095), but `FLOAT -> FIXED` converted via a bare `FPToSI`, which is
UB outside the destination range: `1.0e20` into `FIXED BIN(31)`
silently produced garbage. `FIXED -> FLOAT` needs no check (every i64
is representable, approximately).

Decision. Check the float domain before converting, through the same
`pli_fixed_overflow` hard-ERROR path: binary targets use a closed lower
bound (so exact `INT_MIN` stays storable) with an open upper bound;
decimal targets use open digit bounds at prec 18 or below and the i64
bounds above (the conversion itself goes through i64). Ordered
compares make NaN trap as well. No sema change was needed.

Consequences. `driver/float_fixed_overflow` covers binary-32,
binary-64, and scaled-decimal aborts plus fitting edges (exact
`INT32_MIN`, `±999.99`); `decimal.pli` stays green unchanged. While
landing this, the runner's timeout path (which crashed the whole suite
on one slow job instead of failing it) was fixed, the overflow message
generalized from `FIXED BINARY overflow` to `FIXED overflow`, and
`driver/decimal_overflow` dropped its redundant subtraction case to
 stay comfortably inside the per-job timeout under parallel load.

 ## ADR-097 — SIZE routes fixed-overflow traps with abort fallback

 Context. QR1.4 needs recoverable conditions, and ADR-089/095/096 leave
 every fixed-overflow trap (binary `checkedArith`, decimal `magTrap`,
 float-to-fixed `floatRangeTrap`, neg-`INT_MIN`) on the abort path
 `pli_fixed_overflow` pending a SIZE condition that can route it.

 Decision. SIZE is a builtin with fixed key -1 (0 is ERROR, >= 1 are
 rule (99) names in first-use order), so it never collides with user
 conditions; `CONDITION(SIZE)` is diagnosed like `CONDITION(ERROR)`.
 `ON`/`REVERT`/`SIGNAL SIZE` reuse the generic keyed push/top/pop and
 per-(key, id) handlers (`PLI_ON_SIZE_n`); `SIGNAL SIZE` without a
 handler aborts like ERROR. Each trap site calls `emitSizeTrap(okBB)`:
 with no ON SIZE in the module it keeps the unconditional abort call
 (no IR change for existing programs); otherwise it checks
 `pli_on_top_cond(SIZE)` — empty aborts, established switches to the
 handler and resumes at `okBB` with the wrapped value. Block/procedure
 scoping reuses the shared stack depth/reset, so SIZE pops with ERROR.
 Only ERROR touches ONCODE in this stage.

 Consequences. `on_size.pli` covers establish/raise/resume,
 re-establishment, and a binary-overflow recovery
 (`2147483647 + 1` resumes as `-2147483648`); `bad_on_cond_size.pli`
 pins the `CONDITION(SIZE)` diagnostic; `driver/overflow`,
 `driver/decimal_overflow`, and `driver/float_fixed_overflow` still
 abort unhandled. Known limits: resume continues with the wrapped
 value, SIZE sets no ONCODE, and remaining computational conditions
 stay diagnosed.

 ## ADR-098 — PUT DATA output as NAME=value pairs

 Context. QR1.5 needs data-directed transmission (rule (106)); only
 list-directed and edit-directed PUT exist. GET DATA input (matching
 `NAME=value` pairs back to variables) is the larger half; output alone
 is independently useful (state dumps, golden-testable) and shares the
 SKIP/PAGE/FILE/STRING routing with LIST.

 Decision. `PUT DATA(a, ...)` parses like a LIST datalist with a `data`
 flag carried through HIR; sema requires plain scalar variable
 references (names must be printable), diagnosing constants,
 subscripted/qualified references, and non-scalar types. IRGen emits
 each name as a compile-time global via `pli_put_data_name` (", "
 between items, "=" after each name) then the value through the
 existing list-directed printer, closing with `pli_put_data_end`
 (";"). The runtime suppresses the value's blank separator after a
 name via a `data_value_next` flag, so FILE/STRING sinks keep working
 through `put_raw`.

 Consequences. `put_data.pli` covers FIXED/FLOAT/CHAR/BIT output
 (`A=42, X=2.5, S=ab  , B=1;`; CHAR keeps its blank padding, as in
 LIST); `bad_put_data.pli` pins the non-variable diagnostic. Known
 limits (see ADR-099 for the input half): subscripted/qualified items
 and non-scalar types stay diagnosed.

 ## ADR-099 — GET DATA input matches NAME=value pairs in any order

 Context. ADR-098 serves PUT DATA output; the input half (rule (106))
 must read `NAME=value` pairs back, in any order and skipping unknown
 names, through the same SYSIN/FILE/STRING sources as GET LIST.

 Decision. `GET DATA(a, ...)` parses like PUT DATA with the same sema
 shape rule (plain scalar variable references only). IRGen emits a
 runtime-driven pair loop: `pli_get_data_next` returns each uppercased
 NAME length (0 at `;`/EOF, consuming the terminator; malformed pairs
 without `=` are skipped), a per-item `pli_data_name_is` chain stores
 into the matching variable through the existing typed list-directed
 readers and `storeGetTarget`, and `pli_get_data_skip` discards unknown
 names' values. `get_token` also terminates at `;` (raising `tok_semi`
 for the following pair call); numbers already tolerate the prefix
 parse, so GET LIST behaviour is unchanged.

 Consequences. `get_data.pli` covers a PUT/GET round-trip over
 FIXED/FLOAT/CHAR/BIT plus out-of-order pairs with an unknown name
 skipped; `bad_get_data.pli` pins the non-variable diagnostic. Known
 limits: subscripted/qualified items and non-scalar types stay
 diagnosed, as do `COPY`/`LINE` options.

 ## ADR-100 — Static recursion cycles require RECURSIVE on every member

 Context. Rule (5) carries a `RECURSIVE` procedure option, but the
 parser accepted and discarded it, so direct and mutual recursion
 compiled with or without it. Codegen already gives each activation
 its own AUTOMATIC storage, so recursion happens to work; the gap is
 conformance, not lowering.

 Decision. Record `RECURSIVE` on the AST `Proc` (mirrored to HIR and
 shown by `--print-hir`) and check it in sema after all bodies are
 typed, when `CALL` and function-reference callees are resolved. Build
 the static call graph (a call through an entry-namelist alias or an
 `ENTRY` name maps to the same owning `Proc`, so it is still a
 self-edge; `INITIAL CALL`, bound/format expressions, and `ON`-unit
 bodies count as edges) and report one error at the procedure
 definition of each cycle member lacking the attribute, citing rule
 (5). Every procedure in a cycle must carry `RECURSIVE`, since each
 activation is re-entered while still live.

 Consequences. `recursive.pli` covers direct, mutual, `CALL`, and
 per-activation AUTOMATIC recursion with the attribute present;
 `bad_recursive.pli` pins the direct diagnostic and
 `bad_recursive_mutual.pli` the mutual one; `func.pli`,
 `multientry.pli`, `staticlink.pli`, and `ir/func.pli` now carry
 `RECURSIVE`. Known limits: calls across translation units cannot be
 seen and stay unchecked, and `STATIC` storage keeps its existing
 AUTOMATIC treatment across recursion.

 ## ADR-101 — Sequential RECORD files transfer fixed-size binary records

 Context. Rules (112),(113) record I/O stood fully diagnosed (`diag →
 M6`), so files were stream-text only; full record I/O (sequential,
 direct, keyed, buffering, file status) is QR2.5 scale. The smallest
 change that proves file processing beyond text streams is one
 organisation end to end.

 Decision. Serve the SEQUENTIAL record form only: `OPEN FILE ( f )
 RECORD SEQUENTIAL [INPUT|OUTPUT] TITLE ('name')` opens a binary file
 (`wb`/`rb` on the existing FILE slot table via `pli_file_open_record`);
 `WRITE FILE ( f ) FROM (v)` appends one record, `READ FILE ( f ) INTO
 (v)` consumes one, with new `Read`/`Write` AST/HIR kinds flowing
 through the usual chain. FROM accepts any scalar value expression
 (only the value is read, as with DISPLAY); INTO requires a plain
 scalar variable (it needs storage, as with PUT DATA). The image is
 FIXED 8B, FLOAT 8B, BIT(1) 1B, CHAR(n) nB in host byte order
 (implementation-defined). A use of a closed slot, a failed transfer,
 or a short READ raises ERROR in the runtime, since ON ENDFILE stays
 diagnosed (97); cross-mode misuse (stream verbs on a record slot and
 vice versa) is unchecked in this slice.

 Consequences. `driver/record` round-trips FIXED (incl. negative),
 FLOAT, CHAR, and BIT through a RECORD SEQUENTIAL file;
 `bad_record.pli` pins the REWRITE/DELETE diagnostic and
 `bad_record_into.pli` the INTO-variable diagnostic. Known limits:
 REWRITE/DELETE/LOCATE/UNLOCK, IGNORE/KEYTO/KEY/NOLOCK/SET/KEYFROM/
 EVENT, keyed/direct organisations, RECORD+STREAM, and ON ENDFILE
 stay diagnosed for the M6/QR2.5 remainder.

 ## ADR-102 — Recoverable SUBSCRIPTRANGE and ZERODIVIDE traps

 Context. Only ERROR/SIZE/`CONDITION(name)` dispatched through the
 handler stack; a subscript slip died in `pli_subscript_oob` with no
 handler, and a zero divisor died downstream as a misleading FIXED
 overflow (`7/0` is float division yielding inf, which then fails the
 float-to-fixed conversion). Both conditions are rule (94) and share
 the SIZE establish/raise/pop mechanics, so they plug into the same
 keyed dispatch.

 Decision. New fixed keys (-2/-3) served in the parser (which now
 rejects them in `CONDITION()`), resolved in sema, and dispatched in
 irgen through a shared `emitCondTrap` (the SIZE emitter is now a
 wrapper with identical output). A trapped SUBSCRIPTRANGE on an
 index check resumes with the index clamped into range
 (implementation-defined; the guarded computation uses the clamped
 index); by-name extent mismatches notify the handler, then abort,
 since no index exists to resume with. A trapped ZERODIVIDE (`/`,
 DIVIDE, MOD over a zero divisor) resumes with 0
 (implementation-defined). Unhandled traps keep the old aborts
 (`pli_subscript_oob`, new `pli_zerodivide`), so code without these
 ON-units is unchanged apart from two selects per subscript axis and
 one compare per division. Float `/` by zero now traps instead of
 yielding inf, and complex division by zero is untouched.

 Consequences. `on_subscriptrange.pli` covers SIGNAL plus fixed and
 dynamic read/write slips; `on_zerodivide.pli` covers SIGNAL plus
 `/` (float and fixed targets) and MOD; `bad_on_cond_subrange.pli`
 and `bad_on_cond_zerodivide.pli` pin the `CONDITION()` exclusions,
 and `bad_on_cond.pli` now uses OVERFLOW. Known limits: complex
 division by zero, CONVERSION/FIXEDOVERFLOW/OVERFLOW/UNDERFLOW/
 STRINGRANGE/AREA/FINISH and the I/O conditions stay diagnosed.

 ## ADR-103 — External linkage for top-level PL/I procedures

 Context. Every procedure was emitted with internal linkage under a
 `PLI_`-prefixed name, so a cross-module `ENTRY...EXTERNAL`
 reference (rules (34),(38)) could only resolve against C: linking
 two PL/I units failed with undefined `_NAME`. The documented model
 (ARCHITECTURE name mangling) already promises that EXTERNAL
 procedures keep their upper-cased PL/I name.

 Decision. A top-level non-MAIN procedure is externally linked under
 its upper-cased name (already upper-cased by the lexer); the MAIN
 procedure keeps its module-private name since only its own `main`
 shim invokes it, and nested procedures and rule-(3) extra entry
 names stay module-private as documented. Multi-entry primaries
 expose the primary thunk; the shared impl stays private. Each unit
 still compiles with `-c` and links with `cc` plus libpli; the
 driver keeps its single-input form.

 Consequences. `driver/multimod` links a MAIN unit against a
 library unit (function return plus `CALL` across the link);
 `tests/ir/func.check` now expects `@FACT`. Known limits: array and
 structure parameters need full entry descriptors (rule (38), M2);
 shared `EXTERNAL` variables need storage promotion from AUTOMATIC
 allocas to agreed globals and stay a follow-up; multi-file driver
 arguments stay a follow-up.

 ## ADR-104 — SELECT desugars to an IF-chain in the parser

 Context. `SELECT`/`WHEN`/`OTHERWISE` is the highest-value modern
 nicety (MX1) but has no TR production, so it enters through the
 Extensions vehicle with contextual keywords only: the lexer still
 classifies nothing, and `select` keeps working as an identifier.

 Decision. Desugar in `parseSelect` rather than adding an AST kind:
 a bare `SELECT` takes one boolean predicate per `WHEN`, while
 `SELECT (expr)` takes value lists compiled to `expr=value`
 comparisons ORed per clause (the expression is cloned per value).
 The result is ordinary `If` nodes, so sema, all statement walkers,
 ON-unit restrictions, HIR, and codegen work unchanged; `--print-hir`
 shows the chain. Missing `WHEN`, `WHEN`-after-`OTHERWISE`, a second
 `OTHERWISE`, mixed forms, and a labeled `END` for an outer block
 (multiple closure) are all handled; diagnostics cite ADR-104.

 Consequences. `select.pli` covers boolean WHENs, value lists,
 nested use, omitted OTHERWISE, and `select` as an identifier;
 `bad_select.pli` pins the missing-WHEN diagnostic. Known limits:
 `WHEN` value ranges/patterns beyond equality lists stay a
 follow-up; MX2–MX8 are untouched.

 ## ADR-105 — LEAVE/ITERATE over iterative DO-groups

 Context. Loop exit/continue (MX2) has no TR production, so it
 enters through the Extensions vehicle with contextual keywords
 only: `leave` and `iterate` keep working as identifiers. A dead
 `Stmt::Leave` kind (rejected in M0) already held the place.

 Decision. `LEAVE [label]` exits and `ITERATE [label]` continues
 the innermost enclosing iterative DO-group, or the named one;
 plain groups and `BEGIN` blocks are transparent, and a label
 naming one reports the same unknown-target diagnostic. WHILE
 re-entry branches to the condition, DO-loop re-entry to the
 step. Scope validation lives in sema on a loop-label stack;
 codegen keeps a parallel block stack. `LEAVE`/`ITERATE` inside
 an ON-unit is diagnosed alongside `RETURN` (the unit has no
 loop frame to branch to).

 Consequences. `leave.pli` covers unlabeled and labeled exit and
 continue over `DO`-loop and `WHILE` groups plus identifier
 coexistence; `bad_leave.pli` pins outside-loop uses and
 `bad_leave_label.pli` unknown/plain-group targets. Known limits:
 MX3–MX8 are untouched.

 ## ADR-106 — DO UNTIL as a post-test flag on the DO-group

 Context. Post-test loops (MX3) have no TR production; only `DO
 WHILE` (rules (69)–(73)) is served. The gap between them is one
 branch direction, so a new AST kind would duplicate every
 statement walker for no semantic difference.

 Decision. `DO UNTIL (expr)` sets an `until` flag on the ordinary
 DO-group (mirrored to HIR and shown by `--print-hir`); codegen
 emits body-first with a true-condition exit, sharing the
 LEAVE/ITERATE re-entry targets with WHILE. Iterative or combined
 WHILE+UNTIL forms are diagnosed, never silently accepted;
 `until` stays usable as an identifier via the existing
 assignment-lookahead dispatch.

Consequences. `do_until.pli` covers runs-once, counting, nesting,
and LEAVE/ITERATE interplay; `bad_do_until.pli` pins the
iterative-combination diagnostic. Known limits: MX4–MX8 are
untouched.

## ADR-370 — DO FOREVER as a flag on the DO-group

Context. Infinite loops have no TR production; only `DO WHILE`
(rules (69)–(73)) and `DO UNTIL` (ADR-106) are served. The gap
between `DO UNTIL` and `DO FOREVER` is one branch direction, so a new
AST kind would duplicate every statement walker for no semantic
difference.

Decision. `DO FOREVER;` sets a `forever` flag on the ordinary
DO-group (mirrored to HIR and shown by `--print-hir`); codegen emits
body-first with an unconditional branch back to the body start,
sharing the LEAVE/ITERATE re-entry targets (contBB = bodyL,
breakBB = endL). `forever` implies "body runs at least once; never
exits by condition", so sema keeps body assignments on fall-through
(like `until`) and skips condition type-checking (cond is null).
`forever` stays usable as an identifier via the existing
assignment-lookahead dispatch; `do forever` plus WHILE/UNTIL or an
iterative specification is diagnosed, never silently accepted.

Consequences. `do_forever.pli` covers runs-once, counting, LEAVE/
ITERATE interplay, nesting, and identifier coexistence;
`bad_do_forever.pli` pins the iterative-combination diagnostic.
Known limits: MX4–MX8 are untouched.

## ADR-107 — TRIM and TALLY string built-ins

 Context. Enterprise verification first: `TALLY(x, y)` is confirmed
 (FIXED BINARY(31,0) non-overlapping case-sensitive count, zero
 when absent or null, character and bit strings) and `TRIM` is
 confirmed as a both-ends trimmer; `LTRIM`/`RTRIM` do not appear in
 the Language Reference index, so they are not implemented rather
 than invented.

 Decision. `TRIM(s[, pad])` takes one or two character arguments
 and returns fixed `CHAR(n)` at the input length, left-justified
 and blank-padded (the TRANSLATE precedent; a null pad means
 blanks, an empty pad set trims nothing); varying-length results
 stay a follow-up. `TALLY(x, y)` takes two character arguments and
 returns `FIXED BIN(31)`. Non-character arguments and arities are
 diagnosed under rule (123) like the neighbouring built-ins; `BIT`
 stays diagnosed until longer bit strings arrive (QR2.2).

 Consequences. `trim.pli` covers blank and pad-set trims plus the
 all-blank input; `tally.pli` mirrors the IBM examples including
 the non-overlapping `aaa`/`aa` case; `bad_trim.pli` and
 `bad_tally.pli` pin the arity/type diagnostics. Known limits:
 MX5–MX8 are untouched.

 ## ADR-108 — VALUE named constants as read-only storage

 Context. Named constants (MX6) have no TR production. Folding
 use-sites to literals would break address-taken uses (`ADDR`,
 by-reference call arguments), so the stage keeps ordinary
 storage and enforces read-only use instead.

 Decision. `VALUE(const)` stores its folded constant through the
 existing scalar-`INITIAL` path (`initExpr`, initialized once at
 entry) and marks the symbol; every write position — plain and
 multiple assignment, `SUBSTR`-target, `GET LIST`/`GET EDIT`,
 `READ INTO`, `DO` control, `PUT STRING` (`GET STRING` reads and
 stays allowed) — is diagnosed via one helper. Scalar-only:
 arrays, structures, pointers, complex data, `FILE`, and
 `DEFINED`/`BASED` combinations are diagnosed, as is any
 `INITIAL`+`VALUE` combination (in either order). Diagnostics
 cite ADR-108.

 Consequences. `value.pli` covers fixed, float, character, and
 bit constants in expressions and a dynamic bound;
 `bad_value.pli` pins all seven write positions and
 `bad_value_init.pli` the combination (split because a parse
 diagnostic skips sema per the pipeline staging). Known limits:
 by-reference writes through call arguments are invisible to the
 checker; MX7–MX8 are untouched.

 ## ADR-109 — PACKAGE blocks as link-level namespaces

 Context. Every top-level procedure links externally since
 ADR-103, so same-named helpers in two modules collide at link
 time and libraries cannot hide internals. `PACKAGE`/`EXPORTS`
 (MX7) has no TR production and enters through the Extensions
 vehicle with a contextual keyword.

  Decision. `name: PACKAGE [EXPORTS (a, ...)] ... END [name]`
  creates a real scope level reusing the nesting machinery
  (lazy scopes, static links, HIR parents all work unchanged):
  members resolve in the package scope, so same-named members of
  different packages coexist. EXPORTS is resolved against hoisted
  members before pass 1 assigns linkage; listed members link
  externally, the rest stay module-private, and the MAIN
  procedure is never exported. Package-level DECLARE statements
  collect into rootScope_ as module-scope globals (static storage),
  accessible by member procedures; bad EXPORTS names, nested and
  multi-name packages, and non-member body statements are
  diagnosed; a packages-only unit needs `-c`, else it has no
  entry point. Diagnostics cite ADR-109.

  Consequences. `package.pli` covers member calls, isolation, and
  in-file ENTRY references; `driver/package` proves the cross-link
  plus `nm` visibility (`T _PUB`, no `T _PRIV`);
  `bad_package.pli` pins bad EXPORTS diagnostic;
  `bad_package_nest.pli` structural ones; `package_data.pli` verifies
  shared counter via member procedures; `cousin_call.pli` verifies that
  sibling procs with different signatures can reach the same package-level
  data through global addresses (no static-link parameter mismatch).
  Known limits: struct/array initializers still diagnosed, MX8 untouched.

 ## ADR-110 — Condition-prefix enablement framework with NOSIZE

 Context. Condition prefixes (rules (60)–(63), MX4) parsed with a
 blanket "not yet enforced" warning. Per ARCHITECTURE §8 the
 enable-state propagates down the statement tree to codegen.

 Decision. The parser records `SIZE` (no-op, already enabled) and
 `NOSIZE` (a `noSize` flag mirrored to HIR and forwarded with
 labels at every `parseStatement` return point, including the
 probe path); every other condition keeps the warning. IRGen
 carries an OR-inheriting stack pushed/popped in `emitStmt`, so a
 prefixed group covers its body (including lexically nested
 handler bodies). All four SIZE trap sites
 (`checkedArith`, decimal `magTrap`, float-range, neg-`INT_MIN`)
 elide with the wrapped value standing. Diagnostics cite ADR-110.

 Consequences. `nosize.pli` covers wrap-on-overflow, the `(SIZE)`
 no-op, and group inheritance. Known limits: `NOSUBSCRIPTRANGE`
 and `NOZERODIVIDE` keep the warning until MX4b; handler-body
 inheritance is lexical, not dynamic.

 ## ADR-111 — Global --no-size-checks off-switch

 Context. Benchmarking showed the per-add SIZE traps cost ~45% on
 a tight integer loop (0.038s vs 0.021s with `(NOSIZE)`), and
 annotating every statement is impractical for numerically hot
 programs. The remaining gap to C (0.002s) is auto-vectorization,
 which needs loop-codegen work and stays out of this slice
 (measured: `--extra -march=native` changes nothing on arm64).

 Decision. `--no-size-checks` threads a flag from the driver to
 `IRGen::sizeChecks`, eliding every SIZE trap program-wide
 through the same mechanism as `(NOSIZE)`. Established `ON SIZE`
 handlers never fire under the flag — opting out removes the
 guarantee, like the prefix. `SUBSCRIPTRANGE`/`ZERODIVIDE` checks
 are unaffected (separate conditions, separate switches).

 Consequences. `driver/nosize_flag` proves an unprefixed overflow
 wraps instead of aborting. Known limits: no per-procedure
 granularity (use `(NOSIZE)` for that); MX4b is untouched.

 ## ADR-112 — NOSUBSCRIPTRANGE and NOZERODIVIDE elision

 Context. The MX4a enable-state stack carried only `SIZE`; the
 `SUBSCRIPTRANGE` and `ZERODIVIDE` traps still fired under their
 prefixes. The stack generalizes to a three-flag state with the
 same OR-inheritance.

 Decision. `(NOSUBSCRIPTRANGE)` uses raw indices with no bounds
 blocks at all four index sites (fixed/dynamic subscripts,
 cross-sections, DEFINED-`iSUB` overlays); by-name extent
 mismatches keep notifying-then-aborting since no index exists
 to resume with and skipping the copy would corrupt memory.
 `(NOZERODIVIDE)` returns the raw result from the shared
 `zerodivideResume` helper, covering `/`, `DIVIDE`, and both
 `MOD` forms at once. Both reuse the MX4a stack, parser
 forwarding (fixed to carry all three flags), and warning rule:
 only fully-handled prefix lists stay silent.

 Consequences. `driver/nochecks` asserts the trap blocks vanish
 from the IR and that formerly-aborting programs complete, plus
 in-bounds behavior. Known limits: extent-mismatch aborts stay;
 MX8 is untouched.

 ## ADR-113 — Parameterized includes via activated substitution

 Context. Preprocessor variables (`%DECLARE`, ADR-083) could only
 drive `%IF` conditions: a bare `%NAME` fell into the assignment
 path and errored, so no include could depend on includer-set
 values. `%ACTIVATE` was a stub rejection.

 Decision. `%ACTIVATE`/`%DEACTIVATE` take a name list (undeclared
 names diagnosed; idempotent like `%DECLARE` redeclaration) and
 gate substitution: a bare `%NAME` with any other following text
 expands an activated variable to its decimal value, ending at
 the name so mid-statement uses like `a(%N)` work; anything with
 `=` stays an assignment, and declared-but-inactive or
 undeclared names are diagnosed. Substitution shares state
 across `%INCLUDE` nesting, which is exactly the parameter
 mechanism; strings, comments, and inactive `%IF` arms are
 untouched. Diagnostics cite C28 Chapter 9.

 Consequences. `pp_param.pli` with `pp_arr.inc`/`pp_tag.inc`
 proves context-driven bounds and member selection;
 `bad_pp_active.pli` and `bad_pp_activate.pli` pin the gate.
 Known limits: `%DO`, `%GO TO`, and `%PROCEDURE` macros stay
 diagnosed; activation is not consulted inside `%IF`
 expressions (pre-existing behavior).

 ## ADR-114 — DEFINE ALIAS with TYPE references

 Context. User-defined type names (stretch-listed, now admitted
 per-request with Enterprise verification) need `DEFINE ALIAS`
 plus `TYPE` references. Enterprise confirms the shape:
 `DEFINE ALIAS name attrs;`, use as `DCL x TYPE name;`, no
 arrays/structures in the body, no aliases of aliases,
 define-before-use.

 Decision. The alias body parses as one declaration item, so
 attribute spellings and defaults match `DECLARE` exactly; only
 scalar data attributes survive (dimensions, `INITIAL`/`VALUE`,
 `LIKE`/`DEFINED`/`BASED`, `ENTRY`/`FILE`, and `TYPE`-in-body
 are diagnosed). The type lives in a per-scope alias namespace
 separate from variables. `DECLARE x TYPE a` resolves lexically
 (unknown names diagnosed) and keeps the declaration's own
 dimensions, so arrays of aliased elements work; combining
 `TYPE` with explicit data attributes is diagnosed either
 order. File-scope aliases register in the root scope before
 pass 1; `TYPE` required its `isAttrWord` entry for dimension
 disambiguation. HIR and codegen are untouched — aliases vanish
 into ordinary types. Diagnostics cite ADR-114.

 Consequences. `define_alias.pli` covers scalar aliases,
 `INITIAL` composition, arrays of aliases, and `define`/`type`
 as identifiers; three bad files pin unknown/combined/
 duplicate aliases, array bodies, and aliases of aliases.
 Known limits: `DEFINE STRUCTURE`/`ORDINAL`, package-level
 `DEFINE`, and `IF`-branch definitions stay diagnosed.

 ## ADR-115 — Static-analysis robustness batch

 Context. `cmake --build build/cmake --target check` (the `-Werror` + format + `tidy` + `scan-build`
 gate) was red, and no dedicated analyzer had ever run cleanly over
 the tree (`scan-build`/`clang-tidy`/`cppcheck` were absent from
 `PATH`; the LLVM cellar ships all three). Fixes below, each
 verified by the gate plus the full suite.

 Decision. P0: `-Wreorder-ctor` init-list order in `irgen.h`, plus
 a latent `-Wsign-compare` it had masked (`idx < (int)raw.size()`).
 P3: two shadowed `idx` locals renamed `foldIdx`. P2: bounded
 `strtol` parsing for attribute precisions/scales/lengths/levels,
 which previously wrapped silently via `atoi` (`bad_attr_range.pli`).
 P1: null-guard on the `ENTRY`-without-`Proc` path in `calleeFn`
 (unreachable — every ENTRY symbol is created with its Proc — but
 flagged independently by both analyzer runs and the gate's own
 scan step). P4: audited the `int`/`size_t` bound-arithmetic
 cluster as provably non-negative; added `array_negbounds.pli`
 runtime coverage for negative lower bounds instead of touching
 working code. P5: `parseDeclTail` now returns `void`. cppcheck
 style nits (`useStlAlgorithm`, const-correctness) and the `Stmt`
 padding note dismissed as churn; the two `identicalInnerCondition`
 hits are balanced-scan-loop false positives.

  Consequences. `cmake --build build/cmake --target check` is green end to end including the
  `scan-build` step ("No bugs found"). Known limits: oversized
  integer literals still clamp via `strtoll` to a loud runtime
  trap rather than a compile-time diagnostic; parser recursion
  depth on adversarial nesting remains fuzzer territory.

  ## ADR-116 — Character-valued functions via hidden result buffer

  Context. Rules (34),(37) allow `RETURNS(CHAR(n) [VARYING])`, but
  IRGen rejected every character-valued function (rule (34)). The
  Multics PL/I design for variable-length returns extends the
  callee frame on the stack; LLVM allocas plus the existing rule-127
  struct-`sret` path offer the same discipline with less machinery.

  Decision. Fixed-max `CHAR(n)` and `CHAR(n) VARYING` results return
  through a caller-allocated hidden buffer (first LLVM argument,
  void return), mirroring `struct_return.pli` (ADR-070): `RETURN`
  copies via the shared `storeCharTo` helper (blank-pad/truncate,
  live length for VARYING), and a call rebuilds a `Val{ptr,len}`
  from the buffer. True `CHAR(*)` runtime-max, `ENTRY` segments
  with a character result (rule 56), and external C entries with a
  character result (rule (34), no PL/I caller for the buffer) stay
  diagnosed; a `*` string length anywhere else is diagnosed (18)/(38).

  Consequences. `char_func.pli` runs (pad, varying length,
  truncation, call-in-expression); `bad_char_func_star.pli`
  pins the star rejection. Entry/external-char limits follow the
  struct+ENTRY precedent: IRGen-stage diagnostics, no `bad_` test
  (`-fsyntax-only` never reaches them).

  ## ADR-117 — Forwarding `*` hidden extents through chained calls

  Context. A `*` adjustable-extent parameter (rule (13)) receives
  its live extent as a hidden i64 argument (ADR-055), but `argExtent`
  returned null for a `*` actual, so passing one `*` parameter to
  another was diagnosed — the descriptor was dropped at the second
  hop instead of riding the call like any other argument.

  Decision. `argExtent` forwards the frame's own hidden-extent slot
  (`dynUb_`) when the actual is a parameter of the procedure being
  emitted (primary or ENTRY segment); any other `*` reference (e.g.
  an outer procedure's parameter, which has no addressable extent
  value in this frame) stays diagnosed at the call site. Both call
  paths (CALL statement, function reference) share the helper, and
  the base address already chains by reference, so writes stay
  visible end to end.

  Consequences. `star_forward.pli` runs (live `HBOUND`/`DIM`/`SUM`
  and two-level writes through a forwarded `*`). Cross-frame
  forwarding stays a rule-(13) diagnostic. ENTRY array descriptors
  (rule 36) remain unparsed — the next descriptor slice, not this one.

  ## ADR-118 — Bare RETURN in ON-units resumes after the SIGNAL

  Context. Every RETURN inside an ON-unit was diagnosed (rule 91),
  even though the handler already resumes by falling off its end:
  the dispatcher runs the handler function and rejoins after the
  SIGNAL. Full frame capture for units (Multics-style internal
  procedures with environments) needs runtime + signature surgery
  and stays M4; but bare RETURN-as-resume needs none of it.

  Decision. A valueless RETURN in a unit is served: sema tracks an
  `inUnit_` flag so the must-RETURN-a-value (81) and common-type
  (56) checks skip it, `checkOnUnit` accepts it while still
  diagnosing RETURN with a value, and IRGen emits a plain `RetVoid`
  (which also hardens error paths — a valueless RETURN in a
  struct/char function previously reached memcpy-from-null).

  Consequences. `on_return.pli` runs (early unit exit proven by
  skipped output, resume proven by post-SIGNAL output). Units in
  FUNCTION procedures work too. Frame access, valued RETURN,
  nested-ON/DECLARE/ENTRY, and GO TO with ON stay diagnosed.

  ## ADR-119 — OPTIONAL parameters (Enterprise PL/I form)

  Context. Enterprise PL/I lets a parameter carry OPTIONAL: callers
  omit it with `*` in any position or drop trailing OPTIONALs, the
  generated code supplies null pointers, and the receiver tests with
  OMITTED/PRESENT. TR 25.084 has no such attribute, so this is an
  extension in the PACKAGE/SELECT/VALUE line, not a rule move.

  Decision. `OPTIONAL` parses as a declaration attribute (parameters
  only, ENTRY params included); both call checkers accept `*` for
  OPTIONAL params and trailing elision while keeping exact-count
  rule (78) otherwise; arity counts parameter NAMES because resolved
  symbols still lag for nested callees at INITIAL CALL time
  (ADR-094); omitted args marshal as null (zero hidden extent),
  which OMITTED/PRESENT compare without loading through. Externals
  keep exact counts (`*` diagnosed — descriptors carry no OPTIONAL);
  a cross-section check that misfired on call args is scoped back to
  subscripts (rule 126).

   Consequences. `optional.pli` runs (`*`, trailing, and function-ref
   omission with omitted()/present() cross-checks); three bad tests
   pin the diagnostics. Omitted-to-OPTIONAL forwarding works
   unchanged (null flows through). ENTRY-descriptor OPTIONAL stays
   out (rule 36 is its own slice).

  ## ADR-120 — Pthread tasking slice: EVENT as i32, per-site wrappers

  Context. QR2.8 tasking (rules (15),(79),(82),(83)) needs async CALL
  without freezing the backend: pthread types cannot live in LLVM IR,
  and a fast task must not complete before the caller resets its event.

  Decision. EVENT/TASK are i32 words (flag/handle id); one runtime
  mutex+cond serialises all events. Each async CALL site gets an
  internal `ptr(ptr)` wrapper that unpacks a `pli_alloc` context
  (event addr, callee args, extents, static links), calls the
  procedure, completes the event, frees the context. The call site
  resets the event before `pli_task_spawn` (no lost wakeup); a fresh
  EVENT starts complete (1). PRIORITY evaluates then ignored;
  shared-variable races are the programmer's (WAIT before block
  exit). ON stacks and ONCODE are `_Thread_local`.

  Consequences. `task.pli`/`task_count.pli`/`delay.pli` run;
  `bad_task.pli` pins WAIT-on-non-EVENT. Out: EVENT/TASK arrays and
  members, external/function async, I/O EVENT, manual EVENT()
  assignment, PRIORITY/COMPLETION, output interleaving order.

  ## ADR-121 — Qualified LIKE templates narrow to a minor structure

  (Renumbered from ADR-120 at the builtins merge: the tasking slice
  already carried that number.)

  Context. Rule (43) reads `LIKE unsubscripted-reference`, and the
  corpus (B2) narrows templates to a minor structure (`1 T LIKE S.G`).
  Plain `LIKE S` already deep-copies the template's type in sema, so
  no codegen change is needed if a qualified template resolves to a
  type the same way.

  Decision. The parser carries the dotted path (`S.A.B`) on the item
  and sema walks it: the head must be an already-declared structure
  variable, each segment a member, the final a structure type. The
  item takes a deep copy of that minor structure's type (dynamic
  members still diagnosed under rule 13, item-level dimension and
  extend-form members still diagnosed under 43). A scalar final, a
  scalar intermediate, or an unknown member is diagnosed with (43).

  Consequences. `like_qualified.pli` runs (two- and three-segment
  paths, nested member position, independence, whole-assign from the
  same minor structure); `bad_like_qualified.pli` pins the three
  diagnostics. `LIKE` with a dimension on the item and the extend
  form stay out as before.

  ## ADR-122 — Whole-array expressions desugar to DO loops

  Context. Sema accepted whole-array assignment through the scalar
  `isNumeric` hole (dims ignored), but codegen only lowered the first
  element: `a = 5` printed `5 2 3`, dynamic `d = e` printed `5 0 0`,
  and `b = a / 2` aborted the compiler. Rules (86),(127) want
  element-wise semantics (the Plasma `QG = QG / 2` form).

  Decision. Sema rewrites `T = <array expression>` into explicit
  `DO` loops over the target's axes with fresh `PLI$WAk` indices
  (pre-declared `FIXED BIN(31,0)` so no implicit warning fires).
  Bounds are constants for static axes and live `LBOUND`/`HBOUND`
  for a dynamic first axis (the only dynamic axis in this stage), so
  a source/target extent mismatch traps through the ordinary
  per-element `SUBSCRIPTRANGE` checks. Whole references outside
  calls become subscripts typed by the existing `Call`
  reclassification; reductions (`SUM`) and array-parameter calls
  keep their whole form and evaluate per iteration, exactly as the
  written loop would. Identical static plain copies and scalar
  broadcasts keep riding the existing paths. Shape mismatches, a
  scalar target for an array value, array involvement in multiple
  assignment, and parameters/`DEFINED`/`BASED`/dynamic-member
  storage are diagnosed with (86) (nested cross-sections with
  (126)).

  Consequences. `array_expr.pli` runs (scalar/array/unary/in-place/
  multi-axis/`**`/reduction/member-dynamism-free/dynamic forms);
  `bad_array_expr.pli` pins the three diagnostics. Array-valued
  `SUM(expr)` reductions, whole-row `PUT EDIT`, adjustable autos,
  and multi-dim `CONTROLLED` allocation stay later slices.

  ## ADR-123 — Reductions over array expressions via static temps

  Context. `SUM(a ** 2)` (rule (123)) was diagnosed: reductions only
  took bare array references. The corpus reduces expressions
  directly (`sum(a*b)`, `sqrt(sum(A**2)/n)`), and the expression may
  nest anywhere inside an assignment value.

  Decision. `typeBuiltin` validates an array-expression argument
  (every whole reference outside calls shares one static
  plain-storage shape; the temp takes the argument's scalar type so
  `SUM(a/2)` sums exact floats) and defers it on a per-procedure
  pending list instead of diagnosing. Direct assignment expands each
  pending call found in its value into a static `PLI$WS` temp filled
  by the ordinary whole-array desugar (ADR-122), then checks itself
  as a `Group` of the fills plus the original with bare-temp
  arguments. Anything left pending at `processProc` end (other
  positions, dynamic extents, mismatched shapes, nested
  cross-sections) is diagnosed once with (123). Reductions keep
  whole references inside calls, so `SUM(a)+SUM(b)` gets one temp
  per call and served nested reductions compose.

  Consequences. `sum_expr.pli` runs (squares, dot product, nesting,
  `PROD`, `ANY`/`ALL` over `BIT` expressions, member arrays);
  `bad_sum_expr.pli` pins dynamic/mismatch/cross/position
  diagnostics. Dynamic-shape reductions, cross-section reductions,
  and non-assignment positions stay later slices.

  ## ADR-124 — Aggregate PUT/GET items expand to element items

  Context. `PUT LIST(a)` and `GET LIST(a)` reached codegen, which
  only lowers scalar items, and crashed LLVM verification; a
  cross-section item was rejected in irgen instead. Rules
  (104)-(110) transmit data items in order, and EDIT pairs each
  item with a format.

  Decision. Sema expands whole-array and cross-section items into
  element subscript calls in row-major order before any other item
  checks, so EDIT pairing counts the expanded list. Only static
  plain-storage shapes expand (cross-sections need static star
  axes; a `dm(1,*)` row of a dynamic array expands over its static
  axis); dynamic extents and parameter/`DEFINED`/`BASED` storage
  are diagnosed with the position's rule, and `GET` re-checks
  `VALUE` on the original item. The statement itself is retained,
  so `SKIP`/`PAGE` positioning is unchanged. A test-side lesson:
  comparing a never-assigned element is undefined behaviour that
  `-O2` traps on — tests must initialise everything they read.

  Consequences. `put_array.pli` golden covers LIST whole/2-D/row/
  column/member/dynamic-base rows plus EDIT pairing;
  `driver/get_array` covers LIST whole/cross reads with piped
  stdin; `bad_put_array.pli` pins the dynamic diagnostics.
  Dynamic aggregates, `PUT`/`GET DATA` aggregates, and format
  iteration stay later slices.

  ## ADR-125 — `!!` lexes as concatenation

  Context. Modern PL/I spells the rule-(119) concatenation
  operator `||` or `!!` (the corpus, B4, uses `!!`), but the lexer
  rejected `!` as an invalid character, so no `!!` program parsed.

  Decision. Lex `!!` as the existing `Tok::Concat`: one token
  carries both spellings, so precedence, typing, and codegen are
  shared by construction and no downstream component changes. A
  lone `!` is not an operator and keeps the byte-identical
  invalid-character diagnostic (a `break` there would push an
  unset token — the error path must `continue` the lex loop).

   Consequences. `concat_bang.pli` runs (single and chained `!!`);
   `bad_bang.pli` pins the lone-`!` rejection. Quad `1.0q0`
   literals and `BIT(n>1)` storage stay later slices.

   ## ADR-185 — Implicit CHAR(24) conversion in concatenation

   Context. Rule (119) `||` was implemented for character operands only
   (`concat_flat.pli`, M0). Non-character operands (`5 || 'abc'`)
   were diagnosed as "not implemented" — a placeholder gap, not a
   spec deviation.

   Decision. Non-character operands in `||` receive an implicit
   `CHAR(24)` conversion (rule (123) image width) before concatenation,
   reusing the existing `pli_char_of_fixed` / `pli_char_of_float`
   runtime helpers — the same path as the `CHAR(x)` builtin. A new
   `charOf(HExpr*)` helper in IRGen (`irgen.h:394`, previously an
   unimplemented stub) centralises the leaf materialisation: char
   operands delegate to `emitExpr` (zero overhead), non-char operands
   allocate a `charTemp(24)` and call the runtime image function.
   Sema computes the result length by accumulating per-operand widths
   (char → `operand.len`, non-char → 24) instead of rejecting mixed
   operands.

   Consequences. `concat_mixed.pli` pins the conversion for FIXED and
   FLOAT operands; interior blanks from 24-char images are not stripped
   by `trim()` (documented in the test); char-only concat paths are
   unchanged (zero-overhead fast path).

  ## ADR-126 — Packed BIT(n) strings, big-endian bytes

  Context. Only `BIT(1)` was served (held as `i8`, `i1` in
  registers); wider strings were rejected at declaration, and the
  literal, conversion, logic, and `INITIAL` paths read just the
  first character. The corpus (B4) needs `BIT(8/16/32)`.

  Decision. A `BIT(n)` stores `[ceil(n/8) x i8]` (BIT(1) keeps its
  exact layout), big-endian bits: the first character in the top
  bit of byte 0, unused low bits of the last byte zero. Literals
  pack fully; assignment pads and truncates on the right (string
  semantics); `&`/`|`/`¬` map over bytes with last-byte masking;
  `=`/`^=` and ordering ride the existing integer comparison
  through a big-endian pack; numeric conversion takes the binary
  value (low bits into `BIT`, pack out of it); conditions
  OR-reduce bytes. `BIT(1)` keeps legacy truthiness conversions
  rather than risking its served paths; conversions beyond 64
  bits are diagnosed. Only HIR's `convIf` rule needed a length
  clause — differing bit lengths now emit `Convert`.

  Consequences. `bitn.pli` runs (literals, copy, pad/truncate,
  conversions, logic, comparisons, multi-byte, masking,
  `INITIAL`, members, by-reference parameters);
  `bad_bitn.pli`/`bad_bitn_array.pli` pin mixed-length logic,
  stream items, and wide arrays; `bad_bitlen.pli` is deleted,
  superseded. Two latent crashes fixed along the way: HIR
  converted member stores to the base struct type (now the leaf),
  and member/element/cross loads assumed single-bit storage.
  Wide arrays, stream items, wide reductions, function results,
  and descriptors stay later slices.

  ## ADR-127 — COL(n) positioning for PUT EDIT

  Context. The `COLUMN` family was rejected at parse (rule (48)),
  so no column-positioned EDIT program compiled. The runtime
  already tracks the output column for `SKIP` handling, and format
  emission is table-driven per format kind with one runtime call
  each, but `GET` tracks no input column.

  Decision. Parse `COL(n)` (the full word `COLUMN` stays
  diagnosed; a bare `COL` without parentheses is diagnosed) into
  a `Column` format kind appended to both format enums so the
  `static_cast` lowering holds. Sema pairs it as a control item
  consuming nothing; `GET` positions are diagnosed with (108).
  `pli_put_edit_column(n)` pads blanks to 1-based column `n` and
  opens a fresh line first when already past `n`, so the next
  item always starts at column `n` (`n < 1` behaves as 1).

  Consequences. `edit_col.pli` golden covers forward pads,
  newline-on-past, expression widths, F-field interplay, and a
  `col(16)` landing; `bad_col.pli` pins bare/`COLUMN`
  diagnostics, `bad_col_get.pli` the input diagnosis. Adjacent
  gaps left alone: bare `A` (no width) prints nothing even on the
  base compiler, and literal `A` items share it — both
  pre-existing, diagnosed nowhere, out of this slice.

  ## ADR-128 — Literal format repetition unrolls at parse time

  Context. Repetition groups `(n)(...)` (rules (45)-(54)) were
  rejected at the first parenthesis, so corpus-style dense
  formats (`(5)E(...)`, `(10)F(...)`) never parsed. Counts can be
  runtime expressions in full PL/I, which would need looped
  emission.

  Decision. A group whose count is an integer literal unrolls
  inline during parsing: the items parse once into a side vector
  (nested groups recurse), then fan out to one clone per use.
  Anything else — a non-literal count, a missing group opener —
  is diagnosed with (48). Unrolling at parse time keeps every
  downstream stage (pairing, HIR, codegen) untouched. Cloned
  width expressions type once each downstream, so a broken width
  can report per copy — duplicates only on already-broken input,
  same wart class as ADR-123.

  Consequences. `edit_iter.pli` golden covers flat, nested, and
  control-item groups; `bad_edit_iter.pli` pins dynamic and
  negative counts. Dynamic counts, `R()` remote formats, a
  standalone `FORMAT` statement, and iterative data lists stay
  later slices.

  ## ADR-129 — SIGNAL stores SET ONCODE before dispatch

  Context. libnet signals every error path as `SIGNAL
  CONDITION(neterror) SET ONCODE(c_get_errno())`, but `SIGNAL`
  took no code expression: only `SIGNAL ERROR` touched `ONCODE`
  (fixed 1/0), so errno-style codes never reached handlers.

  Decision. Parse an optional `SET ONCODE(expr)` on `SIGNAL`
  (carried as a statement field through HIR, printed by
  `--print-hir`); sema requires a numeric code; irgen evaluates
  it and calls `pli_set_oncode` (via the usual `FIXED BIN(31)`
  conversion) before handler lookup, so the unit observes it
  through `ONCODE()` whether or not a handler is established.
  The errno pattern needs nothing special — any numeric
  expression, including a call result, flows the same way.

  Consequences. `signal_oncode.pli` golden covers a variable
  code and a call-result code; `bad_signal_oncode.pli` pins the
  non-numeric diagnosis. The test uses output-only observation
  because ON-units cannot yet reach automatic variables (rule
  (91), separate listed item).

  ## ADR-130 — By-value C entries marshal scalars as values

  Context. External `ENTRY` calls passed every argument by
  reference, so a C function taking `int` read caller addresses
  as integers. libnet's `c_bridge` takes scalars by value
  (`socket(int,int,int)`, `c_send(int,void*,int,int)`), declared
  with `OPTIONS(LINKAGE(SYSTEM))` — a spelling this compiler
  rejected on declarations outright, as it did `POINTER`
  descriptor parameters (silently mistyped as FIXED).

  Decision. `ENTRY` declarations accept `OPTIONS(...)` where
  `LINKAGE(SYSTEM)` and `BYVALUE` both set one flag (internal
  `OPTIONS(BYVALUE)` keeps its existing ignore: the internal
  convention is fixed); anything else warns like rule (5), and
  the flag anywhere else is diagnosed with (34). A flagged
  entry builds a per-parameter C signature and marshals
  `FIXED`/`FLOAT` by converted value and `POINTER` as the
  pointer itself; all other kinds keep the address form.
  `POINTER` joins the descriptor types. Sema checks descriptor
  arity as before plus, on flagged entries, pointer-argument
  shape, structure parameters (C struct-by-value stays out),
  and general assignability; irgen carries a backstop for the
  pointer case. Scalar C results already lowered by value and
  needed no change.

  Consequences. `cbyvalue.pli` + C covers both spellings,
  FIXED vars and literals, `ADDR` pointers, FLOAT, scalar
  returns, and the CALL-statement path; `bad_cbyvalue.pli` pins
  the non-ENTRY flag and the pointer mismatch. Struct params,
  wide-bit/char conversions at the boundary beyond `convert`,
  and descriptors stay later slices.

  ## ADR-131 — CHAR/FIXED value conversions as builtins

  Context. libnet converts at the boundary everywhere it parses
  or renders: `port = fixed(substr(url, pos+1))`,
  `trim(char(moves))`, `'...' || char(port)`. The compiler had
  no `CHAR`/`FIXED` value builtins, so every such call failed
  name resolution. The entregent semantics were already
  delivered and C-tested in `examples/builtins`
  (`pli_fixed_of_char`, `pli_char_of_fixed/float`); this slice
  merges them natively into `pli-llvm/runtime`.

  Decision. Sema types `FIXED(x)` as `FIXED BIN(31,0)` over
  character or numeric arguments and `CHAR(x)` as `CHAR(24)`
  over numeric/bit (character passes through at its own
  length); structures are diagnosed. Irgen lowers to four new
  runtime helpers matching the entregent contracts: decimal
  text parsing with truncation (`FIXED(char)`), `%.6g` images
  (`CHAR(float)`), decimal images (`CHAR(fixed)`), and
  truncation toward zero (`FIXED(float)`, with NaN-as-0 and
  clamping documented as SIZE-routing follow-ups).

  Consequences. `conv_cf.pli` runs (parsing incl. truncation of
  fractions, both `CHAR` images, float narrowing, the `||`
  corpus chain); `bad_conv_cf.pli` pins the structure
  diagnoses. One observable pinned along the way: compiler
  `FIXED DECIMAL` literals round-half-away at lowering
  (`fixed(9.9)` is 10), so the test pins 10 rather than C-trunc
  9. `FLOAT`/`DECIMAL`/`BINARY` precision forms and the
  conversion lattice stay later slices.

  ## ADR-132 — Runtime split into category files

  Context. `runtime/pli_rt.c` held the whole libpli (~1350
  lines, ~134 entry points) in one translation unit: every
  change touched the same file, and blame/category ownership
  was by comment only. ADR-079 had rejected a split as churn
  against active feature work; with the libnet slices landing
  (BYVALUE, CHAR/FIXED) the file was growing again.

  Decision. Partition the sources by category, mirroring the
  `examples/builtins` layout: `rt_core` (lifecycle),
  `rt_stream` (PUT LIST/DATA, DISPLAY), `rt_string`
  (assign/concat/substr + helpers), `rt_math` (MOD/ROUND +
  libm wrappers), `rt_cond` (signal, ON stack/ONCODE, traps),
  `rt_storage` (ALLOCATE/FREE), `rt_get` (list/data input),
  `rt_file` (named files + RECORD), `rt_edit` (edit-directed
  I/O), `rt_task` (EVENT/WAIT/DELAY/TASK). `pli_rt.h` +
  `pli_rt_abi.def` stay the single ABI source; a new
  `pli_rt_state.h` (included via `pli_rt.h`) owns the shared
  TU state (SYSPRINT/STRING/FILE statics as `rt_*` with macro
  aliases) and the intra-runtime helpers, so split sources
  keep their original identifiers with zero logic changes.
  Pure code motion: no signature, semantic, or output change.

  Consequences. `Makefile RT_SRCS` lists the ten files (the
  existing `rt_%.o` pattern rule covers them); `pli_rt.c` is
  deleted. ADR-079's section/strip machinery is untouched, so
  binary sizes are unchanged. Verified by full suite green
  plus byte-identical golden outputs (`edit_col`,
  `put_array`) and live runs (`conv_cf`, `cbyvalue`).

  ## ADR-133 — Bridge string-search builtins merge (libc-native)

  Context. `examples/builtins` carried C-tested string builtins
  the compiler could not name (`LOWERCASE`, `CENTER`, `SEARCH`,
  `VERIFY`-from, `RANK`, `COLLATE`); the merge plan asked for
  them end-to-end with the "bridge" label dropped. The in-tree
  runtime already uses libc (`snprintf`, `memmove`), so the
  bridge's self-contained `pbi_*` helpers were unnecessary —
  only plain loops and padding were ported, no helper header.

  Decision. Append the six ABI rows and port the six functions
  verbatim-logic into `rt_string.c` (blank-padded, 1-based
  positions). `VERIFY` grows a 3-arg form (`pli_verify_from`)
  alongside the served 2-arg `pli_verify`; the four landed
  `CHAR`/`FIXED` conversions and `pli_cmp_char` are untouched
  (no duplicates). Sema/irgen follow the UPPERCASE precedent:
  char builders via `charTemp`, scalars via direct calls.

  Consequences. `tests/builtins/strcase.pli` runs (folding,
  centering incl. truncation, set searches, code points);
  `bad_strcase.pli` pins operand/arity diagnostics. Remaining
  bridge rows (INLIST/BETWEEN/IFTHENELSE-char, bits, dates,
  random, numeric, storage, conversions, arithmetic) merge in
  later slices per the boot order.

  ## ADR-134 — REVERSE plus constant-folded MAXLENGTH

  Context. libnet's two heap-guard forms needed builtins the
  compiler could not name: `verify(reverse(host), letters)`
  and `length(heap) + n > maxlength(heap)`. Neither was in the
  bridge sources (REVERSE/MAXLENGTH are libnet's own gaps G5/G6),
  so both are implemented natively.

  Decision. `REVERSE(s)` lowers to a new `pli_reverse` mirror
  helper in `rt_string.c` (blank-padded, same length as the
  argument). `MAXLENGTH(v)` takes no runtime at all: sema
  requires a VARYING argument and irgen emits its declared
  maximum as a constant — the same fold class as `DIM`'s axis
  count. Non-character REVERSE, non-VARYING MAXLENGTH, and bad
  arities are diagnosed with (123).

  Consequences. `tests/builtins/revmax.pli` runs (mirroring
  incl. single-char, both guard directions);
  `bad_revmax.pli` pins the four diagnostics. Test lesson:
  comparing a `CHAR(5)` result against a longer literal pads
  the comparison, so single-char cases assert via `SUBSTR`
  instead of `TRIM`.

  ## ADR-135 — Hex X literals decode at parse time

  Context. libnet NUL-terminates C strings with `'00'X` and
  zero-fills buffers with `(64)'00'X`, but the lexer had no X
  suffix: `'4142'X` died as a stray `X` word. No downstream
  stage can see raw hex — the value must be bytes by the time
  sema types it.

  Decision. Lex `'..'X` as a `HexLit` token and decode it once
  in the parser (shared helper, also serving the replicated
  `(n)'..'X` expression form) into a plain `CharLit` carrying
  the bytes — NULs included. Odd digit counts and non-hex
  digits are diagnosed with (143); everything downstream
  (assignment padding, `SUBSTR`, `LENGTH`, repetition counts)
  rides unchanged. The INITIAL-list `(n)'..'X` spelling stays
  out: INITIAL iteration factors bind `(n)` to the next item,
  and a general fix there is its own slice.

  Consequences. `hexx.pli` runs (decode, NUL assignment,
  64-byte replication); `bad_hexx.pli` pins both (143)
  diagnostics.

  ## ADR-136 — Per-member structure INITIAL fills own leaves

  Context. `declare 1 s, 2 a init(1), 2 b init(2)` silently
  printed `0 0`: member `DeclItem`s get no standalone symbols,
  and the struct-level INITIAL path only fired on the
  top-level itemlist — member values were dropped, storage
  zero-filled. A silent wrong-code bug, the worst kind.

  Decision. When a structure carries member INITIALs (new
  subtree scan), gather the declaration subtree in member
  order: each member's own itemlist/init/valueInit expands
  against its own type, members without one contribute
  null zero-fill slots, and the existing `foldStructInit`
  path folds positionally. Nulls ride through the fold as
  placeholders so irgen's positional walk stays aligned and
  skips those stores. Structure-level + member-level INITIALs
  together stay diagnosed (single source). Also fixed en
  route: the parser back-compat alias moved (not copied) a
  single INITIAL value out of `initItems`, leaving a null
  that crashed the new gather — it now clones.

  Consequences. `struct_init.pli` runs (full, mixed
  init/uninit, member arrays, nesting);
  `bad_struct_init.pli` pins the mix and non-constant
  diagnoses. Static-struct and dynamic-member INITIAL stay
  diagnosed as before.

  ## ADR-137 — CHARACTER structure members ride char paths

  Context. Every CHARACTER member access was diagnosed with
  (11) at five irgen sites, although plain CHAR variables
  already had complete load/store/INIT paths. libnet's
  `conncb`-style blocks need fixed strings in structures.

  Decision. Route member CHAR through the existing variable
  paths: stores (single, multi-target, array-of-struct,
  member-array element) via `storeCharTo` (blank-padding),
  loads (scalar member, member-array element) via the
  ptr+len form, member INIT via a new `initValue` CHAR case
  (blank-padded bytes in a private global, giving the pointer
  form `pli_assign_char` needs). Also fixed en route: the
  per-member-INIT array walk in `emitStructInitValues`
  assumed non-null slots and overran `initElems` whenever a
  member array preceded a sibling INIT — it now consumes
  null zero-fill slots like the scalar walk.

  Consequences. `struct_charmem.pli` runs (scalar
  store/load, member-array elements, member INIT).
  VARYING members, DEFINED/BASED member overlays, and
  whole-struct char assignment stay later slices.

---

## ADR-138 — CONTROLLED attribute parses; allocation stays out

Context. `CONTROLLED` was rejected at parse with the other M3
storage classes, so no declaration using it compiled. libnet
needs generation-stack storage, but that is a multi-slice
backend project (Iron Spring `ctlvar.inc` model: static control
block per variable, LIFO generations).

Decision. Accept `CONTROLLED`/`CTL` as a storage-class
attribute (orthogonal to data attributes, so no conflict
checks) and flag the symbol. Diagnose invalid combinations
with rule cites — INITIAL (26), VALUE (ADR-108), LIKE (15),
DEFINED (24), BASED (25), dynamic extents (13) — plus
ALLOCATE (87) and FREE (90) of CONTROLLED storage as the seam
for the generation-stack slice. Plain declarations (even
fixed arrays) pass sema; codegen for them rides with B3.

Consequences. `bad_controlled.pli` pins seven sema
diagnostics; `bad_controlled_area.pli` pins the AREA parse
diagnostic separately (a parse error anywhere masks all sema
diagnostics in the same file, so the two levels cannot share
a test). Runtime generation stack (B2/B3) stays out.

---

## ADR-139 — CONTROLLED generation stack and wiring

Context. ADR-138 accepted the attribute and left allocation
diagnosed. libnet needs live generations with LIFO pop
semantics (Iron Spring `ctlvar.inc` model: static control
block per variable).

Decision. Runtime owns a per-slot LIFO stack in
`rt_storage.c` (`pli_ctl_alloc/free/addr`, indexed by the
compile-time slot sema assigns on the `nextFileSlot_`
pattern); empty-stack FREE and allocation failure route to
`pli_signal_error`, and references before ALLOCATE read NULL
(the BASED-before-allocation exposure, documented not fixed).
Sema accepts bare `ALLOCATE X;` at parse and moves the
BASED-requires-SET diagnostic from parser to sema so the
cite stays attached to the storage kind; SET on CONTROLLED
warns and is ignored. Codegen routes every CONTROLLED
reference through `pli_ctl_addr` at the single `addressOf`
choke point, sizes generations from the compile-time
descriptor exactly like BASED, and excludes CONTROLLED from
frame allocation. Struct params, wide-bit/char descriptor
conversions beyond `convert`, and `AREA`/`OFFSET`/dynamic
extents stay later slices.

Consequences. `controlled.pli` runs the full lifecycle
(alloc→11, alloc→22, free→11, free); `bad_controlled_alloc.pli`
pins the moved BASED-SET diagnostic and the locator FREE.
A C-level unit check (`/tmp`, uncommitted) pins push/shadow/
pop/NULL/sparse-slot behavior including the exit-8 empty pop.

---

## ADR-140 — BYADDR opts a call out of the struct copy

Context. Whole-structure arguments pass BY VALUE into a fresh
copy (rule 127), so callee writes never reach the caller.
libnet needs the opposite for out-structures (socket address
blocks, stat buffers): pass the caller's address. Changing
the default would silently alter every served program, so the
plan allows an explicit marker instead.

Decision. Call-site `BYADDR(s)` (rule (38); exactly one
structure argument, typed transparently so ordinary
call-argument checking still applies) rides the existing
`Call` nodes through HIR untouched and is honored at the
single `argAddr` choke point: whole-struct variables pass
`addressOf`, qualified members `memberAddr` — no copy, no
conversions, no descriptor or ABI change, since the callee
already binds the incoming pointer directly as param storage
(`irgen.cpp:1206`). Anything but a direct call argument hits
an irgen backstop diagnostic (sema's transparent typing
routes every such misuse into existing diagnostics first, so
the backstop is pure insurance). A callee-side parameter
attribute was rejected: it would need descriptor threading
and callee-decl lookup at every call site, fragile under
separate compilation, for zero additional expressiveness.

Consequences. `byaddr.pli` runs (writeback visible, untouched
member intact, default-copy contrast pinned);
`bad_byaddr.pli` pins arity/shape diagnostics. Param
forwarding (`f(byaddr(p))` through a struct param) works by
construction. Structs in by-value C entries and async calls
ride the same choke point unchanged.

---

## ADR-141 — Variable-length SUBSTR via VARYING results

Context. libnet slices receive buffers with `SUBSTR(buf,1,n)`
where `n` is the runtime byte count, but the length had to be
a constant: the result type carried a static length. The
runtime already transmitted arbitrary start/length safely
(truncate/pad, never overrun), and `Val` already flows
runtime lengths — only static typing stood in the way.

Decision. A non-constant length yields `CHAR(M)` VARYING
where M is the source's static maximum; the constant path is
byte-identical. Emission sizes the temp at M, clamps the live
length at zero and M (`select` pair, no runtime change), and
stores it as the result length — start keeps the shared
blank-fill semantics so both paths agree. The pseudo-variable
form needed no work: it already forwarded runtime lengths to
`pli_substr_assign`. `bad_substr.pli` is deleted, superseded
(the `bad_bitlen.pli` precedent).

Consequences. `substr_var.pli` runs (live lengths 5/0/64
through VARYING receivers, fixed blank-padded receivers,
varying source, pseudo-variable write-through);
`bad_substr_var.pli` pins the surviving operand rules.

---

## ADR-142 — Adjustable-length `CHAR(*)` procedure parameters

**Context.** A network bridge (`net_read(handle, buffer)`) needs to pass a
caller-sized buffer to a procedure rather than force a fixed `CHAR(n)` plus a
separate `buflen` argument. Rule (18) marks a `*` string length as an adjustable
extent; previously the parser diagnosed `CHAR(*)` as "not implemented in this
stage" and a runtime `CHAR(n)` declaration length also failed.

**Decision.** `CHAR(*)` (and `CHAR(expr)` with a non-constant length) is served
on a non-VARYING scalar parameter by the same hidden-argument discipline as the
`*` adjustable-extent array parameter (ADR-055): a `Type::starLen` flag marks
the adjustable length, the caller passes the actual character argument's buffer
capacity as a hidden i64 length argument (after the by-reference pointers,
before the static links), and the callee reads it into a `dynLen_` dope slot at
entry. The parameter storage is the caller's buffer itself (no local alloca):
`argAddr` passes a character variable by reference so callee writes reach the
caller, `loadSym` reports `dynLen_` as the live length (so `LENGTH` and reads see
the actual capacity), and `storeTo` blank-pads/truncates to that live length.
The hidden-length argument is threaded through `declareProc` (plain impl,
multi-entry impl, and each entry thunk), `emitPlainProc`/`emitMultiEntryProc`,
and every call site (`emitCall`, `emitAsyncCall`, the expression-call path) via
an `argLen` helper; forwarding a `CHAR(*)` parameter to another `CHAR(*)`
parameter passes the live length along. `CHAR(expr)`'s expression is typed for
validation in sema but the live length always comes from the hidden argument
(the caller's actual capacity), never from evaluating `expr`.

**Consequences.** `tests/core/starchar.pli` covers by-reference writes visible in
the caller, `LENGTH` reporting each caller buffer's actual size, different buffer
sizes, `CHAR(n)` with `n` a parameter, a function returning `LENGTH(b)`, and
forwarding. `bad_starchar.pli` rejects a non-parameter `CHAR(*)`;
`bad_starchar_varying.pli` rejects `CHAR(*) VARYING`; a non-variable character
argument (literal/expression) to a `CHAR(*)` parameter is diagnosed. GRAMMAR-
COVERAGE rule (18) lists the served form.

**Rejected.** VARYING `CHAR(*)` parameters (the live length prefix would have to
live inside the caller's buffer, changing its layout); adjustable-length
parameters on external C `ENTRY` descriptors (a separate interop surface);
adjustable-length characters in `RETURNS`; a non-parameter (local) adjustable
character (no caller to supply the length); and array-of-adjustable-char. A
runtime-length local `CHAR(n)` (not a parameter) stays diagnosed.

---

## ADR-143 — BASED directly on a procedure POINTER parameter

**Context.** Every library method takes a POINTER handle, but
`declare 1 c based(cp)` failed when `cp` was a procedure parameter:
sema resolved the base during `collectDecls`, so a POINTER declared
later in the procedure was not yet visible, and a bare parameter with
no DECLARE became implicit FLOAT instead of POINTER.

**Decision.** BASED bases resolve after all DECLAREs are collected
(`pendingBased_`, resolved before params so a bare parameter base is
declared POINTER, with a final `flushPendingBased` for enclosing
scopes). A based item is excluded from `localSyms` by its syntactic
attribute, so deferred resolution allocates no storage.

**Consequences.** `tests/core/based_param.pli` covers a bare parameter
base and a forward-declared POINTER parameter; writes through the
based reference land in the caller's storage. Non-pointer and
undeclared non-parameter bases still error under (25).

**Rejected.** Keeping immediate single-pass lookup (order-dependent);
inferring POINTER for any undeclared base (only procedure/ENTRY
parameter names get POINTER; other undeclared bases stay diagnosed).

---

## ADR-144 — `CHAR(*)` in ENTRY descriptor lists

**Context.** ADR-142 serves adjustable-length `CHAR(*)` on regular procedure
parameters: the hidden i64 length arg is appended at each CALL site and read at
callee entry, while the char data pointer itself is passed by reference (the
existing PL/I default). External C entries (`DECLARE name ENTRY(...)`) also pass
params by reference, but `CHAR(*)` was diagnosed as unimplemented in descriptor
types (rule (38), `parseDescriptorType`). The external entry path uses
`entryFn()` to emit a forward LLVM `declare`, then calls that symbol directly at
CALL/function-expression sites — no PL/I body to walk, so the hidden-length
mechanism must be added there independently of the callee-body codegen.

**Decision.** Remove the `d_.error` rejection for `starLen` in
`parseDescriptorType` and set `out.starLen = true` instead (same flag used by
regular procedure params). Keep `RETURNS(char(*))` diagnosed at both RETURNS
call-sites — returning an adjustable-length character value from an external
entry has no result buffer. In `entryFn()`, extend the hidden-arg loop to push
an `i64` parameter for every `CHAR(*)` entry param alongside existing `*`-extent
array extent args. In `emitCall` (statement CALL) and `emitExpr(Kind::Call)`
(function expression), add blocks that push `argLen(actual)` alongside the by-
reference pointer when calling an external entry with `CHAR(*)` params — mirroring
what ADR-055 already does for arrays and what ADR-142 does for callee-body
parameters. This means external entry declarations now carry the same signature
as their callee-body counterparts.

**Consequences.** `tests/core/starchar_entry.pli` covers `char(*)` ENTRY params
in both CALL statements and function-returning expressions, exercising the hidden
length argument at call time through different-size caller buffers. All existing
tests remain green; `bad_char_func_star.pli` still diagnoses `RETURNS(char(*))`.

 **Rejected.** Making `RETURNS(char(*))` work on external entries (no mechanism to
supply a result buffer to a foreign caller); handling `*`-extent chars via dope
vectors (overkill — a single i64 length suffices); deferring until M2 (blocks
practical C interop with string-handling functions).

---

## ADR-145 — `DECLARE name CONDITION;` programmer-named condition declaration

**Context.** TR 25.084 rule (9) allows `DECLARE name CONDITION;` to explicitly
declare a programmer-named condition, and rule (99) defines how condition names
are resolved. The compiler already supports implicit (use-declared) conditions
via SIGNAL/ON `CONDITION(name)` — the name is looked up in every scope, and if
not found it is registered on first use (`prog_->condNames`). The existing test
`tests/core/on_cond.pli` exercises this path. However, `DECLARE name CONDITION;`
is not parsed: the word `CONDITION` after a declare name falls through to the
attribute bag parser where it is not recognized as an attribute, so the parser
either misinterprets it or produces a parse error.

**Decision.** In `parseDeclTail()` (parser.cpp), add `CONDITION` as a recognized
attribute keyword that sets `item.isCondition = true` on the current `DeclItem`.
In sema's item processing pass, when `isCondition` is set, push the name into
`prog_->condNames` (matching the use-declared registration) and create a `ProcName`
symbol with a new `Symbol::isCond` flag — this same-flag check suppresses the
collision diagnosis at signal sites while still rejecting collisions against
ordinary variables/procedures. Copy `isCondition` to `HDeclItem` during AST→HIR
lowering (the HIR side is currently unused by codegen but preserves round-trip
completeness). No IRGen changes are needed: condition dispatch uses only the
name-to-key mapping in `prog_->condNames`, which is already populated.

**Consequences.** `tests/core/decl_cond.pli` verifies that `DECLARE name CONDITION;`
enables subsequent SIGNAL/ON REVERT usage with keyed dispatch. `on_cond.pli` still
works (use-declared path unchanged). `bad_on_cond_decl.pli` still diagnoses a name
collision between a declared variable and a condition use. All existing tests remain
green.

**Rejected.** Storing a Symbol kind change from ProcName → CondName — the existing
ProcName + `isCond` flag covers the collision semantics cleanly without adding a
new symbol category to sema's type system. Deferring until M2 — the feature is a
small parser+Sema change with no runtime cost beyond what use-declaration already
pays.

---

## ADR-146 — Package-level data symbols visible from member-proc LIKE references

**Context.** ADR-109 established `PACKAGE`/`EXPORTS` with package-level data as
module-scope globals registered in `rootScope_`. Member procedures use their own
scope whose parent chain traverses up through `rootScope_`, so name lookup works
for variable references in expressions. However, a `LIKE` reference inside a
member procedure's DECLARE block failed: `dcl 1 c based(h) like conn_rec;` where
`conn_rec` is declared at package level. Sema's pass 1b collected every member
procedure's declarations into its own scope **before** collecting package-level
data, so `lookup(sc, "conn_rec")` found nothing — the template variable had not yet
been registered in `rootScope_`. Because LIKE returned voidTy, every subsequent
field access on the derived variable (`c.fd`, `c.is_connected`) cascaded into a
second error class ("X is not a structure").

Separately, `MAXLENGTH(v)` required `v` to be a VARYING string but rejected
adjustable-length `CHAR(*)` parameters declared with the same intent (query buffer
capacity). And external entry calls (`calleeFn`, `emitCall`, `emitFunctionValue`)
appended hidden length/extent arguments for externals despite those functions using
their declared signatures verbatim — the hidden-arg convention is a PL/I inter-procedure
mechanism, not a C ABI convention, so externals received two sets of these args. The
result was LLVM verification failures when compiled modules called external C entries
with `char(*)` params.

**Decision.** Move the package-level data collection loop in `Sema::run` to execute
**before** pass 1b (member-proc declaration collection). Order is now: pass 1a
(procedure names), package-level data (ADR-109), pass 1b (member proc decls), pass
2 (body processing). In `MAXLENGTH` built-in handling (sema), accept both
`VARYING` and adjustable-length `CHAR(*)` character strings. In codegen, remove the
hidden-length/extent argument append paths for external entry calls because externals
use their declared signatures verbatim — any `char(*)` lengths must be explicit scalar
params on the ENTRY declaration (the `c_bridge.inc` pattern), passed positionally by
the caller.

**Consequences.** Sibling member procedures can reference package-level structures via
LIKE with zero errors, enabling compiled library modules like `libnet` that use
`based(h) like conn_rec` throughout. `MAXLENGTH` accepts `CHAR(*)` arguments, enabling
buffer-capacity queries on adjustable-length parameters. Three codegen call sites stop
appending hidden args for externals, so function signatures match their declared types
exactly and LLVM module verification passes. All existing tests remain green.

**Rejected.** Changing `lookup` to search a separate "package" table separately from
the scope chain (breaks the unified chain semantics); adding a special case in LIKE
resolution for module-level names (would diverge from the general lookup path).



---

## ADR-147 — Nested ON units establish handlers when the outer unit runs

**Context.** Rule (91) reads `ON condition [SNAP] {unconditional-statement |
SYSTEM ;}`, and an unconditional statement (rules (57)-(59),(66)) includes
`ON` itself and a `BEGIN` block containing `ON`. Nested establishment is
therefore in scope, but sema diagnosed every nested `ON` with (91).

**Decision.** Serve nested `ON`: drop the diagnostic; the inner `ON` is
type-checked by the normal `checkStmt` path, so the outer `checkOnUnit`
walk skips a nested `ON`'s unit to avoid duplicate diagnostics while still
rejecting automatic-variable access, valued `RETURN`, `DECLARE`/`ENTRY`,
and `LEAVE`/`ITERATE` inside the inner unit. No runtime change: the handler
stack already supports pushes from inside a handler, ids are assigned by
traversing `unit` recursively, and `SIGNAL` dispatch works inside a handler
function. `BEGIN` exit skips its depth restore when the body ends with a
terminator (a bare `RETURN` ending a nested unit), mirroring procedure exit,
so a `RETURN`-last nested unit verifies.

**Consequences.** `tests/core/on_nested.pli` covers a `BEGIN` unit that
establishes, signals, and `RETURN`s from a nested unit plus direct
`ON ERROR ON ZERODIVIDE ...` establishment. Frame access and the remaining
unit restrictions stay diagnosed; a nested `ON` inside a `BEGIN` unit is
scoped to that block (popped on block exit), while a direct nested `ON`
persists like any established handler.

**Rejected.** Saving handler-entry depth and restoring on unit exit: it
would pop a directly-nested handler when the outer unit returns, breaking
the establish-then-raise-later shape that direct nesting serves.


---

## ADR-148 — Array attribute axis argument and SYSPARM builtin

**Context.** Rules (12),(13),(123): `LBOUND`/`HBOUND`/`DIM` took one array
argument (ADR-034 kept the no-axis form); libnet calls the two-argument
Enterprise form `HBOUND(A,n)` and the zero-argument `SYSPARM()`, so both
failed to compile. Enterprise: `LBOUND(x[,n])`/`HBOUND(x[,n])`/`DIMENSION(x[,n])`
select axis `n` (1-based, default 1); `SYSPARM()` returns the `CHARACTER`
value of the `SYSPARM` compiler option.

**Decision.** Accept an optional second integer-constant axis on
`LBOUND`/`HBOUND`/`DIM` plus `DIMENSION` as an alias of `DIM`: sema checks
1–2 args, `IntLit` axis in `1..rank`, else diagnoses with (123). Single-arg
`DIM` keeps the total count (ADR-036 compat); `DIM(A,n)` is that axis's
extent. Dynamic first-axis requests read the live dope slot; later axes
fold constant. `SYSPARM()` takes no args and returns `CHARACTER(n)` baked
from `--sysparm <s>` (`--sysparm=<s>` too), else `$PLIC_SYSPARM`, else
empty; irgen emits it as a constant string (zero length allowed).

**Consequences.** `tests/builtins/array_axis.pli`, `bad_array_axis.pli`,
`sysparm.pli`, `bad_sysparm.pli`, `driver/sysparm.sh` cover per-axis bounds
on 2-D/3-D arrays, out-of-range/non-constant axes, empty/default and
`--sysparm HELLO` values, and arity misuse. `bad_array_builtin.pli` keeps
failing (3 args; axis 2 on rank-1 is now out-of-range).

**Rejected.** Runtime axis expressions (constant-only keeps codegen a fold;
diagnosed, never miscompiled); `DIM(A)` switching to first-axis extent
(would break `array2d.pli`'s total-count pin); a `SYSPARM` runtime call
(nothing to call — the value is a compile-time constant).

---

## ADR-149 — MAXLENGTH removed as a non-standard builtin

**Context.** ADR-134 added `MAXLENGTH(v)` to serve libnet's heap-guard form
`length(heap) + n > maxlength(heap)`. It is not a standard PL/I builtin: it
appears in neither TR 25.084 nor the IBM Enterprise / Iron Spring function
sets, so it is a compiler-specific extension. libnet reworked that guard to a
plain length comparison (`prevlen = length(buffer); …; if length(buffer) =
prevlen …`), leaving `MAXLENGTH` without any caller.

**Decision.** Remove `MAXLENGTH` from `sema` (`typeBuiltin`) and `irgen`
(`emitBuiltin`) entirely. `REVERSE` stays — it is an Enterprise builtin and
unrelated to the capacity query. A future `maxlength(…)` reference is no
longer special-cased, so it resolves as an ordinary (and therefore
unrecognised) function reference and is diagnosed.

**Consequences.** `tests/builtins/revmax.pli` keeps its `REVERSE` cases and
drops the `MAXLENGTH` assertions; `bad_revmax.pli` pins only the `REVERSE`
diagnostics (non-character argument, arity). No other test used `MAXLENGTH`.
`docs/GRAMMAR-COVERAGE.md` and `docs/BUILTINS-PLAN.md` drop the `MAXLENGTH`
entry.

**Rejected.** Keeping `MAXLENGTH` as a documented extension (a non-standard
builtin with no remaining consumer violates the no-extensions bar); replacing
it with a runtime `pli_maxlength` helper (there is nothing to compute — the
value was always a constant fold).

---

## ADR-150 — Implicit ALLOCATE/FREE for CONTROLLED variables

**Context.** ADR-139 routed every CONTROLLED reference through the runtime
generation stack but left the stack empty until an explicit `ALLOCATE`. Any
reference before allocation reads NULL, so the Iron Spring `ctlvar.inc` idiom
of declaring a CONTROLLED work variable and using it at once (relying on the
default generation) segfaults on first use.

**Decision.** A CONTROLLED declaration pushes a default-sized generation at
procedure entry (sized from the compile-time descriptor, exactly like an
explicit `ALLOCATE`) and pops that one generation at every procedure exit —
the plain fall-through return, each multi-entry return pad, and each explicit
`RETURN`. Only symbols owned by the current procedure are allocated (filtered
by `sym->owner == p->src`, since CONTROLLED variables are excluded from
`localSyms`); a per-procedure `ctlImplicitAlloc_` set records what was pushed
so the epilogue pops exactly one generation per symbol, leaving explicit
`ALLOCATE`/`FREE` pairs inside the body balanced on top of the implicit
generation. `CHAR(*)` is skipped — its runtime length cannot be known without
an explicit `ALLOCATE` — and ON-unit handlers allocate and free nothing.

**Consequences.** `implicit_controlled.pli` pins the implicit-generation
lifecycle (write/read before any ALLOCATE, explicit ALLOCATE/FREE balanced on
top, pop back to the implicit generation); `controlled.pli` and the existing
suite still pass. References before allocation no longer read NULL, so a
first-use read returns the default value of the type.

**Rejected.** Implicit FREE only at the primary entry (multi-entry and
explicit RETURN would leak generations); allocating across all procedures
without the owner filter (a nested procedure's CONTROLLED variable would be
pushed by every enclosing procedure).

---

## ADR-151 — Growing a `CHARACTER VARYING` argument through a mismatched-length parameter

**Context.** A network bridge (`net_read_all(handle, body)`) must grow a caller's
`CHARACTER VARYING` buffer as it receives data. `argAddr` already passed a
varying-char argument by reference when its declared length matched the
parameter's, but a differing length (e.g. caller `char(128) varying` against a
parameter declared `char(4096) varying`, the libnet `NET_BUF_CAP` surface) fell
through to the dummy-copy path: the caller's value was copied into a
parameter-sized alloca that was discarded on return, so every append the callee
performed silently vanished and the caller read an empty string.

**Decision.** A varying-char *variable* argument whose declared length differs
from the parameter's is still marshalled into a parameter-sized dummy (so the
callee's writes stay bounded by its own declared capacity), but the copy is now
round-tripped: `argAddr` records a `PendingVarWrite` and `flushVarWrites` runs
immediately after the synchronous call, copying the callee's result back into
the caller's variable through `pli_assign_varying` — clamped to the caller's
own capacity, mirroring how a PL/I descriptor carries the actual maximum
length. The write-back is emitted from every synchronous call site
(`emitCall` and both function-reference paths); the asynchronous call path
clears the pending writes, since its copy-back cannot be a synchronous
statement. Only plain varying-char variables round-trip — an expression or a
non-varying argument keeps the dump-and-discard behaviour, which is
unobservable for a value without a name.

**Consequences.** `varying_param.pli` pins both directions: a `char(8)` buffer
sees the grown string truncated to 8 (and `LENGTH` reports 8), and a `char(32)`
buffer sees the full 11 characters. The libnet `fetch` example, rebuilt with
this compiler, prints the HTTP response instead of a blank line.

**Rejected.** Passing by reference unconditionally for mismatched lengths: the
callee compiles against its declared `char(n)`, so it would write up to `n`
bytes into the caller's smaller buffer. Adjustable-length `CHARACTER VARYING`
(`*`) as the direct fix remains rejected for the same reason as ADR-142 (the
live-length prefix would have to live inside the caller's buffer, changing its
layout).

---

## ADR-152 — Deferred `CHAR(*) VARYING CONTROLLED` generations and caller-sized varying returns

**Context.** Rules (13),(18),(89) allow `DCL text CHAR(*) VARYING
CONTROLLED` with the maximum supplied per generation by `ALLOCATE text
(n) CHARACTER VARYING` (or `CHAR(n) VARYING`), and rule (34) allows
`PROC RETURNS(CHAR(*) VARYING)`. The static descriptor (`len` 1) cannot
size either: a VARYING generation is `{i32 cur, [max x i8]}`, and a STAR
return has no caller-declared max.

**Decision.** A VARYING STAR generation allocates `4+max` bytes (`max`
from the ALLOCATE dimension or `CHAR` length, else the `CHAR(expr)`
descriptor), starts with `cur = 0`, and stores truncate to the live max
(`pli_assign_varying`); `LENGTH`/concat/`SUBSTR` use the live max
(`pli_ctl_len - 4`). Non-VARYING `CHAR(*)` keeps the existing
auto-expand on overlong assign. A `RETURNS(CHAR(*) VARYING)` result
rides a caller-sized max (`kStarRetMax` 32767) through the hidden result
buffer; concat temporaries are runtime-sized from the live operand sum.

**Consequences.** `controlled_varying.pli` pins ALLOCATE `(n)` and
`CHAR(n)` forms, assign/`LENGTH`/concat/`SUBSTR`, truncation to max,
and a `ReadString`-style varying STAR return. GRAMMAR-COVERAGE rules
(18),(34)–(38),(87)–(90) list the served forms.

**Rejected.** Growing a VARYING generation on overlong assign (VARYING
semantics truncate to max); sizing STAR returns from the static
placeholder length (always truncates to 1).

---

## ADR-153 — SUBSTR pseudo-variable assignment grows VARYING targets

**Context.** Rule (86) serves the SUBSTR pseudo-variable, but only fixed
targets were pinned (`substr_var.pli` wrote through `buf CHAR(64)`). A
VARYING target kept its old live length: appending past the end with
`SUBSTR(B, total + 1, n) = ...` wrote bytes past `cur` that stayed
invisible, so `LENGTH` reported 0 and the libnet `fetch_dyn` example
printed a blank body.

**Decision.** A SUBSTR-assign whose target is a plain VARYING variable
calls a new `pli_substr_assign_varying` helper (same overwrite as
`pli_substr_assign`, clipped to the maximum) that then grows the i32
length prefix to the overlay end when it reaches past the old length,
blank-filling any gap. Other targets (fixed strings, members, array
elements) keep the in-place overwrite.

**Consequences.** `substr_var.pli` pins growth from empty, gap
blank-fill (`'ab'` + overlay at 4 → `'ab cd'`), in-place overwrite
without shrink, and clipping at the maximum; `fetch_dyn` appends chunks
into a `CHAR(*) VARYING CONTROLLED` generation and prints the fetched
response.

**Rejected.** Growing the length in IRGen inline (gap blank-fill still
needs runtime help; one helper keeps the semantics in a single place);
growing non-variable targets such as function results (unobservable).

---

## ADR-154 — flushVarWrites reloaded pointer for CONTROLLED CHAR(*) VARYING write-back

**Context.** Rule (86) assignment into a `CHAR(*) VARYING CONTROLLED` parameter requires copying data back from a callee's marshalling dummy to the caller's live generation buffer. The IRGen pass `flushVarWrites()` did two things wrong:

1. **Wrong capacity:** it used `cty.len = 1` (the STAR sentinel in the static descriptor) as the destination max, so `pli_assign_varying(..., 1, ...)` truncated every write to one byte.
2. **Wrong offset:** it used `CreateStructGEP(llvmTy(cty), target, 1)` where `ty = {i32, [1 x i8]}`, computing +5 bytes instead of the correct +4 (skip only the i32 length field).

Together these produced silent corruption of the caller's variable whenever an indirect argument path triggered `pendingVarWrites`.

**Decision.** For `w.sym->controlled && cty.starLen` the function now:
- Calls `pli_ctl_len(slot)` and subtracts 4 to get the real allocation capacity;
- Uses `CreateGEP(i8*, target, {4})` for the data pointer;
- Stores the returned clamped length at byte-offset 0 of the generation header.

**Consequences.** The pattern in ADR-152 (`spare = buf; FREE buf; buf = spare || chunk`) survives when its caller passes a `CHAR(*) VARYING CONTROLLED` through mismatched-length parameters (indirect path → `flushVarWrites`). Test `controlled_libproc.pli` exercises this full cycle across module-like boundaries. Updated GRAMMAR-COVERAGE rule (86) to note the write-back invariant.

**Rejected.** Keeping the pre-fix StructGEP arithmetic (would require casting away the type system); passing the whole-generation size rather than stripping 4 (runtime functions expect usable char capacity).

---

## ADR-155 — CONTROLLED `CHAR(*)` dummy shares the actual's generation stack

**Context.** Rule (15) lets a `CHAR(*) VARYING CONTROLLED` dummy alias the
actual's generations, but the callee used its own `ctlSlot` hash for every
`pli_ctl_*` call. A callee `ALLOCATE`/`FREE` then pushed/popped a private
stack, leaving the caller's top null; the libnet `fetch_dyn_helper`
reference crashed in `PLI_FETCH_DYN` on a null `pli_ctl_addr` load.

**Decision.** The hidden i64 for a `CHAR(*)` param is a slot-key when the
dummy is `CONTROLLED` (the actual's key, `-1` = non-controlled actual gets
its own stack), else the buffer length. The callee binds `ctlKey_` once at
entry (`hv == -1 ? own slot : hv`) before `ensureCtlAlloc`, routes every
`pli_ctl_*` through `ctlKeyOf`, and callers supply the key via
`hiddenAdjustArg`/`ctlKeyArg`. `Type::controlled` marks ENTRY-descriptor
dummies only and stays out of `operator==`; the parser propagates it. A
`VARYING` actual into a fixed `CHAR(*)` dummy passes its live length by
reference to the data area.

**Consequences.** `ctl_param_alias.pli` pins grow/trim/relay/fresh-stack;
`multimodule/ctl_xfer.pli` (+`_lib.pli`) pins the slot-key across object
files; `repro_ctl_alias.pli` and `fetch_dyn_helper.pli` fetch ~828 bytes
and exit cleanly. GRAMMAR-COVERAGE (15)/(18)/(34)–(38)/(87)–(90) list the
forms.

 **Rejected.** Passing a length for controlled dummies (loses stack sharing);
 folding `controlled` into type equality (breaks descriptor matching).

---

## ADR-156 — `//` line comments as a dialect extension

**Context.** TR 25.084 (149)–(151) defines only `/* … */`, and the
Enterprise LRM excerpts found define the same single comment form, so
`//` is not spec conformance. It is admitted as a small modern nicety
(MX10) on the `%REPLACE` (ADR-077) pattern: genuinely new syntax that
collides with no TR production, since `//` adjacent never parses as
two divisions today.

**Decision.** Adjacent `//` starts a comment running to (not including)
the newline, in the lexer (`skipSpaceAndComments`) and the
preprocessor (`expand`, plus `processIf` span scanning). `'//'` strings
and `/* … */` stay immune both ways; `%` directives inside `//` are
inert with newlines preserved for diagnostics; spaced `/ /` stays two
division tokens. Diagnostics cite ADR-156, not a TR rule.

**Consequences.** `tests/core/line_comment.pli` pins whole-line,
trailing, string-immunity, division, `/*`-in-`//`, and
`%INCLUDE`-in-`//` cases. GRAMMAR-COVERAGE Extensions and
MODERN-PLI-PLAN MX10 list the form.

**Rejected.** Treating spaced `/ /` as a comment (changes division);
stripping `//` text in the preprocessor instead of passing it through
(diverges columns from the lexer path).

---

## ADR-157 — `%XINCLUDE`: IBM Enterprise include-once

**Context.** C28-6571-3 Chapter 9 defines only `%INCLUDE` with one
member; the include-once list form is an IBM Enterprise extension:
`%XINCLUDE filename[, filename]...;` where each name is a string, a
bare member, or a parenthesized member, expanded only if not already
included.

**Decision.** Serve `%XINCLUDE` in the preprocessor on the ADR-071/
ADR-078 path: the same per-name resolution (including file's dir,
`-I`, `PLIC_INCLUDE_PATH`, exe-relative default, `.inc` fallback),
split on commas outside quotes and parens with `(NAME)` unwrapped to
`NAME`. A canonical-path `included_` set records every file pulled in
by `%INCLUDE` or `%XINCLUDE`; `%XINCLUDE` skips names already in the
set or currently on the active stack (so self-referential includes
terminate instead of diagnosing a cycle), while `%INCLUDE` stays
unconditional and still diagnoses cycles. Skipped `%IF` arms record
nothing. Missing members diagnose through the existing open failure.

**Consequences.** `tests/core/xinclude.pli` pins once-only repeats,
comma lists, bare/parenthesized names, cross-spelling once, the
`%INCLUDE`-then-`%XINCLUDE` skip, the `%XINCLUDE`-then-`%INCLUDE`
re-expand, and cycle safety; `bad_xinclude.pli` pins the missing-file
diagnostic. GRAMMAR-COVERAGE Extensions lists the form.

**Rejected.** Teaching `%INCLUDE` the comma list too (not required by
this task; its single-name diagnostic stays); case-folding member
names (the filesystem decides); recording skipped-arm names (an
un-taken arm never includes).

---

## ADR-158 — Merged optimization plan: C parity, staged SIMD, gated MLIR

**Context.** Two optimization sources existed: `OPTIMIZATION.md`
(HIR/MIR pipeline, pass discipline) and the M7 milestone
(scalar/array within 1.2x of C at `-O2`, check-heavy within 1.5x of
check-free). A September 2026 mirror probe (PL/I struct + affine loop
vs equivalent C, optimized with LLVM clang `-O2`) showed struct layout
already mirrors clang's `{ i32, double, [8 x i8] }`, but the loop stays
scalar while C vectorizes 4-wide — blocked by the in-loop overflow
check and unattributed `pli_*` calls — and loop control lives in
memory across six blocks pre-optimization.

**Decision.** Merge both sources into one `OPTIMIZATION.md` with
measurable gates (C parity, struct-mirror equivalence, vectorization
of clean loops, near-zero no-handler condition overhead), prioritized
P0–P3: runtime ABI attributes, mirror harness, and canonical loop
emission first; range/check elimination, `ON`-block zero-cost work,
and alloc attributes next; aggregate lowering and auto-vectorization
after; PGO/LTO, explicit vector codegen, and MLIR last. SIMD is staged
(auto-vectorization enablement first, explicit codegen only on measured
residual gaps); MLIR is deferred to an optional narrow
aggregate/vector slice with the same admission ticket as a custom LLVM
pass. No relaxed-semantics mode hides in `-O3`.

**Consequences.** `OPTIMIZATION.md` is rewritten around the scoreboard
and the probe findings; M7 exit criteria are adopted as plan targets.
`runtimeFn` gains per-entry LLVM attributes from an LLVM-only side
table (the shared `.def` stays signature-only); a mirror test pins
struct parity per commit.

**Rejected.** MLIR as the only or next-default level (dependency and
coupling cost before any measured gap — ADR-002 stands); a separate
`COMPILER-OPTIMIZATION-PLAN.md` (one plan, this merge, instead);
fast-math-style flag inside `-O3` (silently changes decimal results
and enabled conditions).

---

## ADR-159 — Shared `EXTERNAL` variables via common linkage

**Context.** Rule (42) shares variables across translation units, but the
parser's `item.external` flag was never consumed: the main module allocated
`EXTERNAL` names as frame locals while the library emitted `internal`
globals under the same spelling, so no storage was shared and `ext_var`
died with a trap (exit 133).

**Decision.** Add `Symbol.external`; in `collectDecls`, an `EXTERNAL` item
forces static storage with the shared name `@pli_g_<NAME>` (or the exact
`EXTERNAL('sym')` spelling for C interop). `emitGlobals` gives external
symbols `CommonLinkage` with a zero initializer so every object file
contributes one merged definition; `STATIC` stays `InternalLinkage`.
Zero-fill is equivalent for varying (length 0, data ignored), which the
verifier requires of commons.

**Consequences.** `multimodule/ext_var.pli` shares counter, flag, and
buffer across modules (counter/flag writes read back directly and through
entries; `set_buffer`/`get_buffer` round-trip). GRAMMAR-COVERAGE (42)
lists the form.

**Rejected.** `ExternalLinkage` duplicates in every unit (link-time
duplicate-symbol error); keeping a varying's blank-fill initializer
under `CommonLinkage` (LLVM verifier rejects non-zero commons).

---

## ADR-160 — Cross-module `CHAR(*)` varying ABI: max-passing, struct wrap, blank tails

**Context.** Rule (18) adjustable parameters broke across modules three
ways: a `VARYING` actual into a fixed `CHAR(*)` dummy passed its live
length (0 for an empty buffer → `substr_assign: corrupt dstcap` on the
first write in `star_param`); a non-varying actual into a `CHAR(*)
VARYING` dummy passed a bare data pointer while the callee reads the
struct path (length prefix), so `ext_var`'s `set_buffer('hello from
main')` arrived with length 64 and garbage; and varying assignments
left stale tails, so blank-scanning callees (`get_len`, `concat_buf`)
over-counted after `buf1 = 'hello'`.

**Decision.** Three small changes: (1) a `VARYING` actual into a fixed
`CHAR(*)` dummy passes its declared max — the capacity the callee may
read or write (this supersedes ADR-155's "live length" line for this
direction); (2) a non-varying actual into a `CHAR(*) VARYING` dummy is
wrapped at the call site into a temp varying struct (length prefix +
data) so the callee's struct read works; (3) varying storage is
blank-filled — the data area at allocation and the tail past the live
length in `pli_assign_varying` — so scans past the live length see
blanks, not stale bytes.

**Consequences.** `star_param`'s crash is gone and fill/concat round-trip
(`helloworld`); `ext_var`'s `set_buffer` arrives with length 15 intact.
Remaining `star_param`/`ctl_return`/`pkg_xfer`/`ext_var` deltas were
wrong author-guess expectations, corrected in the tests (first-blank
`get_len`, overwrite `fill_buf`, live-length `LENGTH`, uncleared
package array, flag-doubling write). GRAMMAR-COVERAGE (18) lists the
directions.

**Rejected.** Live-length passing for writes (an empty buffer can never
grow); data-pointer passing to a varying dummy (callee reads garbage
length); leaving tails uninitialized (scans read stale bytes).

---

## ADR-161 — CONTROLLED dynamic numeric arrays size from ALLOCATE, bound from the live generation

**Context.** libnet needs `DCL FDS FIXED BIN(31) CONTROLLED` plus
`ALLOCATE FDS(n)` (rules (13),(89)): a runtime-length fd array. The
compiler only served a per-ALLOCATE size for CHARACTER. A scalar
CONTROLLED has no array type for rule (126) subscripting, and a `(*)`
CONTROLLED array had no bound source: declaration bounds are absent and
a static dope slot cannot track LIFO generations.

**Decision.** Serve the 1-D numeric/BIT case only: a scalar CONTROLLED
numeric variable subscripted once, or a single-axis `(*)` CONTROLLED
numeric array, takes its extent from `ALLOCATE x (n)` with the
generation sized `n * elemSize`. Subscripting, `LBOUND`/`HBOUND`/`DIM`
derive the live bound at each use as `pli_ctl_len(key) / elemSize`
(lb 1, empty stack 0), so push/pop automatically restore the prior
bound. `(*)` CONTROLLED skips the implicit entry generation like
`CHAR(*)`; scalar keeps its 1-element implicit generation underneath.
Multi-axis, `DCL X(n) CONTROLLED`, structures, pointers, whole-array
assignment/PUT of a dynamic generation, and `CHAR` lengths on numeric
storage stay diagnosed.

**Consequences.** `controlled_dyn.pli` pins scalar + `(*)` fill/read,
live `HBOUND`/`DIM`/`LBOUND`, and LIFO restore;
`multimodule/ctl_dyn_array.pli` pins private per-module stacks across
the object boundary. `bad_controlled.pli` still rejects `DCL C8(n)
CONTROLLED`.

---

## ADR-162 — Multi-file driver arguments (separate compilation, cc-style)

**Context.** Cross-module PL/I works only through manual `-c` per unit
plus a `cc` link (ADR-103): `driver/multimod.sh` and
`tests/multimodule/*` compile each `_lib.pli` companion and the MAIN
unit separately, then link the objects with libpli. The driver
(`src/main.cpp`) accepted exactly one input and its consequences noted
"multi-file driver arguments stay a follow-up".

**Decision.** The driver now accepts several `.pli` inputs like `cc`:
each compiles through the full independent pipeline to a relocatable
object, and by default all are linked together with libpli into one
output (`-o`, default `a.out`). Every unit of a multi-input link is
treated as a relocatable object (sema `compileOnly`): only a unit that
actually declares `OPTIONS(MAIN)` emits a `main` shim, so a library
module with no entry point compiles cleanly. Per-file modes apply to
each input: `-c` writes `<base>.o` per file (no link), `-emit-llvm`
writes `<base>.ll` per file, `--print-hir` prints each, and
`-fsyntax-only` checks each (rc 0 only if all are clean). Matching
clang, a single `-o` cannot name multiple outputs: `-c`/`-emit-llvm`/
`--print-hir`/`-fsyntax-only` with several inputs and `-o` is rejected.
`--keep-ll` places each `.ll` next to the output. No cross-TU semantic
analysis: external procedures/variables resolve at the object link.

**Consequences.** `driver/multimod_onedriver.sh` links a MAIN unit
against a library unit in one invocation (previously two `-c` steps +
`cc`); `driver/multic.sh` pins `-c` multi-input `.o` naming and the
`-o` rejection; `driver/multiemit.sh` pins per-input `-emit-llvm`. The
manual `-c` path and `tests/multimodule/*` are unchanged. Mixing `.c`
inputs into the driver and intra-call parallel compilation remain
follow-ups.

---

## ADR-163 — Dimensioned BASED arrays overlay pointer storage, bounds from the declaration

**Context.** libnet needs BASED views over caller storage:
`DCL H_ARRAY POINTER BASED(HANDLES)` for the handle pool and
`DCL E_ARRAY FIXED BIN(31) BASED(EVENTS)` for fd/event arrays
(rule 25). Two gaps blocked this: the parser's dimension lookahead
did not count `POINTER`/`BASED`/`CONTROLLED` as attribute followers,
so `DCL H(4) POINTER` silently became a precision-4 scalar; and a
runtime-bound `(n)` BASED overlay recorded no live bound, since
BASED symbols own no frame storage and never pass through the
dynamic-alloca path.

**Decision.** Three small changes: (1) `tryParseDimension` accepts
`POINTER`/`PTR`/`BASED`/`CONTROLLED`/`CTL` as dimension followers,
so the bare-extent form composes with those attributes; (2) a new
`allocaLocals` pass 2b evaluates a BASED dynamic overlay's bound
expressions at entry into the existing dope slots (`dynUb_/dynLb_`)
without allocating anything; (3) a locator-qualified array
subscript `P->X(i)` is diagnosed — codegen would otherwise resolve
the own BASED pointer and silently use the wrong base. Served:
fixed 1-D and multi-axis numeric/POINTER-element BASED arrays with
element read/write, runtime-`(n)` overlays naming an entry-visible
length, `LBOUND`/`HBOUND`/`DIM` on both, and bare heap
`ALLOCATE X SET(p)` from the descriptor. Stay diagnosed: `CHAR`/
structure elements, `(*)` non-parameter extents, dimensioned heap
`ALLOCATE X(n) SET(p)` (no per-pointer bound store exists), and
whole-array assignment of based storage (pre-existing).

**Consequences.** `based_array.pli` pins fixed/POINTER/`(n)`/2-D
overlays, live bounds, and heap cells;
`multimodule/based_arr_xfer.pli` pins heap round-trips and callee
`(n)` views of caller buffers across the object boundary.
`bad_based_array.pli` / `bad_based_alloc_dim.pli` pin the
remaining diagnostics.

---

## ADR-164 — Locator-qualified BASED array subscripts address off the locator

**Context.** libnet handle/event views are addressed through
caller-supplied locators that differ from the declared BASED base
(`Q -> E(i)` where `E BASED(P)`). ADR-163 diagnosed this form
because codegen resolved the own BASED pointer and would silently
use the wrong base.

**Decision.** Sema now types `P -> X(i)` (rules 124,126) while
keeping the locator on the expression: the locator must be a
POINTER (124), the target must be BASED (124), and the arity must
match (126); bounds reuse `checkSubscriptBounds`, and
locator-qualified cross-sections plus `P -> S.A(i)` member forms
stay diagnosed rather than silently using the own base. IRGen
threads the locator through `loadArrayElement` /
`storeArrayElement` (optional base, defaulting to the declared
pointer): the element address comes from the existing
`arrayElementAddr` off the locator value, keeping runtime
SUBSCRIPTRANGE on every axis. The form composes with expression,
single/multi-assignment, and GET-target paths; CONTROLLED dynamic
arrays never carry a locator (sema rejects non-BASED targets).

**Consequences.** `based_locator_sub.pli` pins fixed,
POINTER-element, multi-axis, runtime-`(n)`, heap-alias, and
runtime-index reads/writes through a differing locator;
`multimodule/based_loc_arr.pli` pins library heap round-trips and
caller-buffer views through caller-supplied locators across the
object boundary. `bad_based_locator_sub.pli` pins the three
diagnostics (non-POINTER locator, non-BASED target, arity).

---

## ADR-165 — ADDR on array elements shares the subscript address path

**Context.** libnet's `net_poll_multi` passes C pointers to the
first element of fd/event arrays: `addr(fds(1))` (rule 123, wishlist
#4). The compiler diagnosed every subscripted ADDR as
unsubscripted-only, blocking the bridge even though fixed,
CONTROLLED dynamic (ADR-161), and BASED overlays (ADR-163/164)
already subscript correctly.

**Decision.** Sema accepts `ADDR(X(i))` where `X(i)` is a typed
subscript (rules 123,126); cross-sections are diagnosed with rule
(126), other non-variables with rule (123).
IRGen computes the same address the load/store path uses:
`arrayElementAddr` off the symbol (or locator) base for
fixed/dynamic/BASED arrays, `ctlDynElementAddr` off the live
CONTROLLED top, `definedSubElementAddr` for iSUB, plus member
(`S.A(i)`, `arr(i).x`) and locator (`P -> X(i)`) variants —
keeping runtime SUBSCRIPTRANGE on every axis. Qualified `ADDR(S.A)`
now GEPs through the member path instead of returning the base.

Spec conformance (Y33-6003 BASED builtin; IBM storage-control):
whole-aggregate `ADDR(A)` is the base (= first element, verified
`addr(buf) = addr(buf(1))`); components take subscripting and
qualification into account (scaled GEP); BASED returns the
qualifying pointer (own base or explicit locator); CONTROLLED
reads the live top via `pli_ctl_addr` (null when the stack is
empty); VARYING returns the struct base (length prefix).
Cross-sections stay diagnosed (ours are RHS gathers, not views);
AREA cannot occur (undeclared); all supported storage is
connected and BIT is effectively aligned (no UNALIGNED), so the
IBM BIT/connected exclusions do not trigger.

**Consequences.** `addr_elem.pli` pins fixed, CONTROLLED dyn,
BASED fixed/`(n)`, locator, 2-D, and pointer-arg cases via
scalar BASED write-through; `multimodule/addr_elem.pli` pins
cross-object poke/peek and `(n)` views through element
addresses. `bad_addr_elem.pli` pins the non-variable diagnostic.

---

## ADR-166 — `(*)` adjustable-extent array descriptors in ENTRY lists

**Context.** libnet's `net_poll_multi` takes caller fd/event
arrays without copying (wishlist #5). The workaround declares
them `CONTROLLED` in the ENTRY descriptor, forcing the caller
into a single-generation pattern. The compiler already serves
`*` adjustable-extent procedure parameters (ADR-055): the hidden
i64 extent rides each call, and IRGen's external-entry path
(`calleeFn`, `emitCall`, `emitExpr` Call) already pushed that
hidden arg for an `adj` descriptor type — but
`parseDescriptorType` (rule 38) never parsed a dimension, so no
descriptor could ever carry one: both `(*) FIXED ...` and
`FIXED ...(*)` failed with cascading parse errors.

**Decision.** Parse one single-axis `(*)` dimension in
`parseDescriptorType` (rules (36),(12),(13)) in either position:
the spec/IBM order `(*) FIXED BIN(31)` (rule (36) lists the
dimension before the attributes; IBM requires it first) and the
wishlist order `FIXED BIN(31)(*)`, plus `(*) POINTER` /
`POINTER(*)` for handle pools. Elements are numeric, `BIT(1)`,
or `POINTER`; CHARACTER arrays, VARYING, and fixed-bound or
multi-axis dimensions stay diagnosed with rule (36)/(12). No
sema or IRGen change: the descriptor `Type` carries
`dims[0].adj`, and the existing hidden-extent machinery
(`argExtent` for fixed, dynamic-bound, and forwarded actuals;
callee-side live bounds) applies unchanged to CALL and
function-call sites, cross-module.

**Consequences.** `multimodule/star_array_entry.pli` (+ lib)
pins both descriptor orders, CALL and function returns,
differing caller extents, dynamic-bound actuals, write-through,
a libnet-shaped pointer+arrays+scalar mix, POINTER pools in both
orders, and forwarding of a local `(*)` param into an ENTRY
descriptor. `bad_star_array_entry.pli` pins the fixed-bound and
multi-axis diagnostics.

**Rejected.** Fixed-bound descriptors `(6) FIXED ...` in this
slice (by-reference only, no hidden arg — a separate slice);
multi-axis `(*, *)` (needs dope vectors, ADR-008); accepting
only the spec order (the wishlist order is what libnet
declares, so both ride one code path).

---

## ADR-167 — General locator expressions address the BASED view

**Context.** libnet wishlist #6 wants handle-pool member
access with no temp copy (`s.handles(i) -> view.fd`).
TR25.084 rule (124) is left-recursive
(`reference ::= [reference ->] basic-reference`), so the
locator is any reference — but the parser accepted only a
plain `Word -> Word`, and `looksLikeAssignment` stopped at
the first parens, so every element locator failed to parse.
A latent codegen bug also hid here: the single-assignment
member store ignored `locPtr` (only the multi-assign and
load paths used `locatorMemberAddr`), so a differing locator
would silently store to the declared base.

**Decision.** Parse one basic reference
(`Word (.Word)* [(args)] (.Word)*`, rules 124-126) then loop
`while (->)` chaining `rhs->locPtr = lhs` (left-recursive,
`a -> b -> c` nests). Sema is unchanged in kind: the locator
is typed by recursion and must be POINTER (124), the target
must be BASED (124) — so the wishlist spelling with a
CONTROLLED template stays diagnosed and the compliant form
is a `BASED(...) LIKE` view plus an element locator.
IRGen fixes the single-assign member and whole-structure
stores to GEP off the loaded locator (`locatorMemberAddr`,
locator value for a whole struct), mirroring the load and
multi-assign paths; ON-unit capture and reduction scans now
recurse into `locPtr`. Locator-qualified member arrays
`P -> S.A(i)` stay diagnosed (124), as do FREE locators.

**Consequences.** `core/based_locator_expr.pli` pins
member-array and plain-array locators, read/write, runtime
index, expression context, and loop reads;
`multimodule/based_loc_expr.pli` (+ lib) pins `pool(i) ->
view.fd` write-through across the object boundary via `(*)`
POINTER params. `core/bad_based_locator_expr.pli` pins the
non-POINTER locator and non-BASED target diagnostics (124).

**Rejected.** Accepting `ptr -> CONTROLLED.member` directly
(not IBM: the right side must be BASED; use a LIKE view);
extending FREE locators or `P -> S.A(i)` in this slice.

---

## ADR-168 — `VARYINGZ`: NUL-terminated strings for the C ABI

**Context.** libnet wishlist #7 wants to drop the C helper
`pli_to_cstr`, which trims trailing blanks and NUL-terminates
before calling `connect`/`resolve`. IBM Enterprise PL/I serves
this with `VARYINGZ`: a varying-length CHARACTER string whose
storage is one byte longer than its declared maximum and whose
current length is the bytes before the first `'00'x`; it is
passed to a C entry as a bare `char *`. `VARYINGZ` is not in
TR 25.084 (rule (18) lists only `BIT | CHARACTER`), so it is a
documented extension.

**Decision.** Parse `VARYINGZ` (and its `VARZ` abbreviation) as
a CHARACTER string attribute in both declarations and ENTRY
descriptors, and record it as `Type::varyingz`. Internally it
reuses the VARYING layout and every VARYING operation (live
length, blank-padded truncation, comparison, interchange with
VARYING); `varyingz` is deliberately not part of type
equivalence. The one ABI-specific path is a by-value C entry
(`OPTIONS(LINKAGE(SYSTEM))`): `irgen`'s `cstrArg` copies the
actual's current value into a fresh `n+1` buffer, writes a NUL
after the live length, and passes that pointer, so the callee
sees an ordinary C `char *` with no hidden length argument.
A VARYINGZ actual into a PL/I procedure reuses the varying
descriptor ABI (pointer plus hidden maximum). `BIT ... VARYINGZ`
and `RETURNS(... VARYINGZ)` are diagnosed rather than silently
mismatched.

**Consequences.** `core/varyingz.pli` pins internal VARYINGZ
semantics and the `VARZ` abbreviation;
`multimodule/varyingz.pli` (+ C) pins the NUL-terminated
`char *` boundary (live length, empty string, embedded blanks,
blank-padded fixed CHAR); `multimodule/varyingz_xfer.pli`
(+ lib) pins cross-module PL/I parameters. `bad_varyingz.pli`
and `bad_varyingz_ret.pli` pin the rejected forms.
`libnet`'s `netc_connect`/`netc_resolve` can now take
`char(*) varyingz` and drop the manual trim/NUL helper.

**Rejected.** IBM's `n+1` in-memory layout with a scan-for-NUL
length (would fork every VARYING operation for no observable
gain inside PL/I); C write-back through a VARYINGZ argument
(input strings only in this slice).

---

## ADR-169 — `UNALIGNED` packed structures for C-interop records

**Context.** libnet wishlist #8 wants `conn_rec`/`server_rec`
to share a byte-for-byte layout with the equivalent C struct.
With the default `ALIGNED` layout, LLVM pads after a `FIXED
BIN(31)`/`BIT(1)` mix, so the C bridge and PL/I disagree on
member offsets. IBM Enterprise PL/I serves this with the
`UNALIGNED` attribute, which packs a structure's members with
no inter-member padding. `UNALIGNED` is absent from TR 25.084
rule (15) and the §3.3 word list (which list only `ALIGNED`),
so it is a documented extension.

**Decision.** Parse `UNALIGNED` as a structure attribute and
record it as `Type::unaligned`; `ALIGNED` is recorded too so an
explicit `ALIGNED` can re-align a member inside an unaligned
structure. A structure is packed when it is explicitly
`UNALIGNED`, or when it is nested inside an unaligned structure
and says no `ALIGNED` itself. `irgen` emits a packed LLVM
struct (`StructType::get(ctx, members, /*isPacked=*/true)`,
printed `<{ ... }>`) for such a type, and `LIKE` copies the
template's layout. `ALIGNED`+`UNALIGNED` on one item is
diagnosed under rule (15). Including the flag in `Type::operator==`
keeps a packed and an aligned structure with identical members
distinct, so whole-structure assignment never `memcpy`s across
mismatched layouts. Arrays of unaligned structures and nested
unaligned structures lay out recursively.

**Alignment.** A packed record cannot keep its members' natural
alignment, so a scalar load/store whose address lands in a packed
structure is emitted with `align 1` instead of the member type's
ABI alignment. `irgen`'s `packedMemberPath(root, path)` decides
this for every member access — direct and nested members, member
arrays, arrays of unaligned structures, `VARYING` length words,
dynamic-member buffer pointers, and the `BY NAME`, array-reduction
and cross-section walks — while naturally aligned structures keep
`align 4`/`align 8`. Whole-structure copies use `memcpy` with the
packed type's own `align 1`, so they were already exact.

**Consequences.** `core/unaligned.pli` pins member read/write,
whole-structure assignment, nesting, arrays of unaligned
structures, a `LIKE` copy and an explicit `ALIGNED` override;
`ir/unaligned.pli` pins the packed (`<{ i32, i8, i32 }>`) versus
aligned (`{ i32, i8, i32 }`) IR types and the `align 4`/`align 1`
split on their member accesses; `multimodule/unaligned.pli`
(+ C) proves the byte layout against a C
`__attribute__((packed))` struct (`sizeof` 9, `offsetof(code)` 5,
versus 12/8 for the ordinary C struct) and cross-language field
read/write; `bad_unaligned.pli` pins the conflicting-attribute
diagnostic.

**Rejected.** Emitting an aligned struct with explicit padding
bytes (cannot place a member at a non-natural offset while
keeping LLVM's inferred alignment honest); rejecting `UNALIGNED`
on non-structures (a standalone scalar has no observable
misalignment in this compiler, so it is accepted like `ALIGNED`).

---

## ADR-170 — AREA/OFFSET region allocation reuses the BASED locator path

**Context.** libnet wishlist #9 needs random-access, out-of-order
free of per-client records. CONTROLLED storage is strictly LIFO
(ADR-139/161), so freeing an arbitrary closed client while others
stay live is impossible without a hand-rolled freelist. TR 25.084
rules (20) `AREA [( expression | * )]` and (22)
`OFFSET [( reference )]` provide regions and their locators, and
rules (88)/(90) add the `IN ( reference )` option to
`ALLOCATE`/`FREE`.

**Decision.** Model an OFFSET as a distinct `TK::Offset` that
lowers to the *same* opaque LLVM address as POINTER: the existing
BASED dereference path (`addressOf` loads the based base value)
then works unchanged, and the type stays distinct so the AREA
options are checked. An AREA is a `TK::Area` lowered to a `ptr`
to a runtime `PliArea`; an AUTOMATIC area is created at procedure
entry (`pli_area_create(size)`, default 1000 bytes, IBM's default)
and destroyed on every exit path (`pli_area_destroy`) via the
existing `emitCtlEpilogue` hook. `DCL rec BASED(p)` accepts a
pointer *or* offset base; `ALLOCATE rec IN(a) SET(p)` and
`FREE rec IN(a)` route through `pli_area_alloc`/`pli_area_free`;
the `IN` target must be an AREA, and when the offset names an
area (`OFFSET(a)`) it must match. `IN` without `SET` stores the
block address in the based variable's own locator (rule (88)).

**Runtime.** `rt_storage.c` keeps a `{size, used, blocks}` region
and hands each block out of a 16-byte-aligned `malloc` block whose
header stores the payload size and links the region's live
blocks, so `FREE` returns the exact amount and *any* block may be
freed in *any* order; the region's `used` counter is decremented
on free, making the bytes reusable, and `pli_area_destroy`
releases whatever is still allocated. An allocation past the
declared size calls `pli_signal_error`
(the runtime AREA condition; `ON AREA` stays diagnosed under rule
(94)). This is observationally equivalent to a fixed in-region
freelist for PL/I programs, with far less code.

**Relaxation.** POINTER and OFFSET are interchangeable in
assignment and `=`/`^=` (`isLocator()`), because both are opaque
addresses at run time and `NULL()` must fit both; ordered
comparison and mixing with arithmetic stay diagnosed. This is a
deliberate, documented relaxation of the stricter IBM type rules.

**Diagnosed.** STATIC/EXTERNAL AREA, an array of AREA or OFFSET,
`AREA(*)`, `OFFSET` of a non-AREA, `ALLOCATE/FREE ... IN` of a
non-AREA, and `FREE ... IN (AREA)` of CONTROLLED storage.

**Consequences.** `core/area_offset.pli` pins allocate/dereference,
out-of-order free, region reuse, a second independent region, and
`NULL()`; `corner_cases/area_offset_edge.pli` pins the default
size, an unassociated OFFSET, multiple items in one `ALLOCATE`,
and `SET`/`IN` in either order; `multimodule/area_offset.pli`
(+ `_lib`) allocates in the caller's region from a library and
returns the offset; `bad_area_offset.pli`/`bad_area_attr.pli` pin
the diagnostics.

---

## ADR-171 — `ENTRY ... VARIABLE`: first-class procedure values

**Context.** libnet wishlist #10 wants per-connection callbacks: a
procedure stores a handler in a variable and a dispatcher invokes
it later (an epoll/IOCP loop, or the echo example). Without entry
variables the only callable name is a compile-time procedure
constant, so callbacks cannot be selected at run time. IBM
Enterprise PL/I serves this with the `VARIABLE` attribute on an
`ENTRY` declaration: `DCL p ENTRY(...) VARIABLE;` makes `p` an
assignable procedure value. `VARIABLE` is absent from TR 25.084
(rule (34) lists only `ENTRY`/`RETURNS`/`USES`/`SETS`/`REDUCIBLE`;
the §3.3 word list has no `VARIABLE`), so it is a documented
extension, like `VARYINGZ` (ADR-168) and `UNALIGNED` (ADR-169).

**Decision.** Parse `VARIABLE` as a modifier of an `ENTRY`
declaration and record `DeclItem::entryVariable`. Sema then declares
a storage `Symbol::Var` of the new `TK::Entry` type (lowered to an
opaque LLVM `ptr`) instead of a `ProcName` constant, copying the
declared descriptor (`entryParams`, `entryIsFunction`,
`entryRetTy`, `entryByValue`) onto the symbol. A bare procedure name
used as a value types as `TK::Entry`; `checkAssignable` admits
entry-to-entry copies, so a procedure name, an external `ENTRY`, or
another entry variable may be stored into one. `irgen` emits the
procedure's address for a procedure-name value and loads the stored
pointer for an entry variable. `CALL p(...)` and the function
reference `p(...)` build an LLVM function type from the declared
descriptor and emit an indirect call. A parameter declared
`ENTRY(...) VARIABLE` is an entry variable like any other (it is
resolved to a by-reference `Param`), and an `ENTRY(...)` nested in
a descriptor list declares a callback parameter for an external
procedure, so callbacks cross the module boundary.

**ABI.** An entry value is an opaque `ptr`. The descriptor drives
the generated signature exactly as for an external entry: every
argument rides by reference (`ptr`) with a hidden `i64` for each
`*`-extent / `CHAR(*)` parameter, unless the entry is a by-value C
entry (`OPTIONS(LINKAGE(SYSTEM)/BYVALUE)`), in which case
FIXED/FLOAT/POINTER scalars marshal by value. No static-link
arguments are threaded through a stored pointer, so assigning a
procedure that captures enclosing state (rule (8)) is diagnosed
rather than silently mis-called.

**Diagnosed.** `VARIABLE` without `ENTRY`; an array or
structure-member ENTRY variable; `INITIAL`/`VALUE`,
`DEFINED`/`BASED`/`LIKE`/`CONTROLLED`/`AREA`/`OFFSET`, and
`EXTERNAL` on an ENTRY variable; a `STRUCTURE`/`CHARACTER`
return type; and assigning a procedure that captures enclosing
state. A `PUT LIST` of an entry value is rejected like a
POINTER/OFFSET/AREA.

**Consequences.** `core/entry_var.pli` pins assignment from a
procedure name, reassignment, indirect `CALL`, indirect function
reference, passing an entry variable or a bare procedure name to a
dispatcher, and a varying-CHARACTER callback with write-back;
`multimodule/entry_var.pli` (+ `_lib`) pins a callback passed to a
library `ENTRY` whose parameter is itself an `ENTRY` descriptor;
`bad_entry_var.pli`, `bad_entry_var_ret.pli`, and
`bad_entry_var_init.pli` pin the rejected forms. libnet can now
carry per-connection read/write/close handlers.

**Rejected.** Closures over enclosing automatic storage (a raw
function pointer cannot carry a static link); arrayed ENTRY and
ENTRY structure members; and `STRUCTURE`/`CHARACTER` entry returns
(they would need to thread the hidden result buffer through the
stored pointer).

---

## ADR-172 — GO TO terminates BEGIN blocks, reverting their ON-units

**Context.** libnet wishlist #11 wants a per-connection ON-unit
armed inside a loop and torn down so the next iteration starts
clean. A scoped `BEGIN`/`END` already disarms on fall-through
(ADR-076, ADR-147), but a local `GO TO` out of the block was
rejected outright: sema diagnosed any procedure containing both
`ON` and `GO TO` ("GO TO in a procedure that establishes ON is
not implemented"), because the runtime handler stack was never
unwound on a non-sequential exit. Y33-6003 "Activation and
Termination of Blocks" rule 3 says a block is terminated on
execution of a `GO TO` that transfers control to a point not
contained in the block, and rule 6 terminates its dynamic
descendants; "Use of the ON Statement" scopes the unit to the
establishing block, so leaving the block reverts the unit. Blocks
are BEGIN blocks and procedures (rule "BLOCKS"); a `GO TO` may not
pass control to an inactive block.

**Decision.** `irgen` gives every BEGIN block a unique scope id
during `collectGotoBlocks` and records the chain of enclosing BEGIN
ids for each label. Emission keeps `onScopes_`, the active chain
paired with the handler depth saved at each block's entry
(`pli_on_depth_error`). On a local `GO TO`, `onExitDepth` finds the
target's chain as a prefix of the active chain and returns the depth
saved at the entry of the outermost exited block; `irgen` calls
`pli_on_reset_error` with it before branching, reverting exactly the
handlers the exited blocks established. A target in the same scope
leaves no block and needs no restore. `sema` no longer rejects
`ON`+`GO TO`; instead it records each label's enclosing BEGIN chain
and diagnoses a `GO TO` whose target chain is not a prefix of the
current one ("GO TO into an inactive block", rule (77)), which also
keeps the emitted depth value dominated. A `GO TO` *inside* an
ON-unit stays diagnosed (rule (91)): the unit runs off the
establishing frame's call chain, so a non-local transfer is a
separate, unserved slice.

**Consequences.** `core/on_scope_goto.pli` covers leaving two nested
blocks and leaving only the inner block, checking the exposed
enclosing handler each time; `multimodule/on_scope_goto.pli`
(+ `_lib`) raises the condition across the object boundary so the
unwind is observed through the shared runtime stack;
`multimodule/on_scope.pli` (+ `_lib`) pins the fall-through
per-iteration re-arm. `bad_on_goto.pli` and `bad_goto_block.pli`
pin the two diagnostics. TR 25.084 rule (77) and the
conditions row move in `GRAMMAR-COVERAGE.md`.

**Rejected.** Unwinding at runtime with block markers on the
handler stack (more state for no observable gain over the
compile-time chain, since a `GO TO` cannot enter a block);
restoring to the *target block's* entry depth (wrong for a backward
`GO TO` that keeps handlers established earlier in the same block);
supporting non-local `GO TO` from an ON-unit in this slice (needs
`invoke`/`landingpad` or `setjmp`-style frame unwinding, ADR-009's
deferred non-local-exit work).

---

## ADR-173 — Cross-section assignment targets write reduced-rank slices

**Context.** libnet wishlist #12 needs a 2-D member array with slice
reference for write buffering, e.g. `outq(j, *) = outq(i, *)` on a
`2 outq(NET_MAX_CLIENTS, NET_BUF_CAP) char(1)` member. TR 25.084
rule (126) allows `*` in a subscript list and Y33-6003 explicitly
defines cross-sections (`A(3,*)`, `X(1,*,3)`), so a cross-section is
an assignable reduced-rank view. The compiler already gathered a
cross-section *right-hand side* into a same-shape whole array
(ADR-046, ADR-049); a cross-section on the *left* was rejected in
`irgen` ("cross-section assignment requires a whole-array target")
and its `*` subscript then reached `emitExpr` ("a cross-section '*' is
only valid within a subscript"). Two/three-dimensional member arrays
themselves already worked (`cross_section2.pli`).

**Decision.** Generalize `emitCrossSectionAssign` from "copy a
cross-section RHS into a whole array" to a slice-to-slice copy.
Each side is lowered to a view over its full array: base address, the
positions of the `*` axes, the flat offset accumulated from the fixed
axes (evaluated and bounds-checked once, honouring
`(NOSUBSCRIPTRANGE)` and a handled slip), and the full row-major
strides. A whole array is the all-`*` case, so the two sides may
differ in rank. A single linear index over the reduced rank is
decomposed into star-axis coordinates and mapped to each view's flat
offset; the element is loaded and stored. A scalar value broadcasts
over the target slice. `sema` validates the target cross-section: the
value must be a same-shape array variable or cross-section, or a
scalar assignable to the element type; a shape mismatch is diagnosed
with rule (126).

**Consequences.** `core/slice_assign.pli` covers numeric rows,
columns, a 3-D sub-block with a runtime fixed axis, whole-array into a
slice, scalar broadcast, and a `CHARACTER(1)` member slice;
`multimodule/slice_xfer.pli` (+ `_lib`) drives the same writes through
a caller-owned structure reached by a BASED view across the object
boundary; `bad_slice_assign.pli` pins the rank/extent mismatch. The
rule (126) row moves in `GRAMMAR-COVERAGE.md`.

**Rejected.** A first-class slice/pseudo-variable descriptor
(offset + per-axis stride) — more machinery for no gain over the
existing affine gather until general array sections are needed;
requiring equal ranks on both sides (a whole-array source into a slice
is natural and falls out of the all-`*` view); accepting array
expressions or reductions as the slice value (kept diagnosed, as
elsewhere).

---

## ADR-174 — Bare `BASED` declares an unconnected variable

**Context.** libnet's `net_poll_multi` walks a caller handle pool
with a reusable view: `dcl 1 c based;` then, per client,
`c = based(s.client_handles(i)) like conn_rec;` and `c.fd`. TR
25.084 rule (25) is `based-attribute ::= BASED [ ( reference ) ]`,
so the bare declaration is in scope, but the parser diagnosed it
("BASED without an explicit pointer is not implemented"). The
assignment spelling is *not* PL/I: rule (86) takes an expression on
the right, and SC26-3114 §8.4.1.3 states that when a based variable
is declared without a locator-reference "any reference to the based
variable must always be explicitly locator-qualified" (the
left-recursive `reference -> basic-reference`, rule (124)). The
compliant form of the libnet loop is
`s.client_handles(i) -> c.fd`.

**Decision.** Parse bare `BASED` and mark the symbol unconnected
(`Symbol::basedNoPtr`, with `isBased()` covering both spellings).
An unconnected based variable keeps no storage and declares no
implicit locator: sema requires every reference to carry an explicit
locator (`P -> X`, rules (25),(124)), including member reads/writes,
array subscripts, and `FREE (P -> X)`. `ALLOCATE` always requires
`SET` (rules (87),(88)) because there is no own locator to receive
the block. The only reference allowed to omit the locator is the
named operand of an `ALLOCATE` item (`Expr::allocBaseRef`). IRGen is
unchanged: the existing locator paths (`addressOf` for connected
bases, `locatorMemberAddr`/`loadArrayElement` for explicit ones)
already address through the locator value. The non-spec
`c = based(p) like T;` pseudo-variable is left diagnosed rather than
silently accepted.

**Consequences.** `core/based_noptr.pli` pins locator-qualified member
read/write, a `LIKE` template, `ALLOCATE ... SET`, a bare-based array
subscript, and `FREE (P -> X)`; `multimodule/based_noptr_xfer.pli`
(+ `_lib`) pins a bare view addressing a caller structure across the
object boundary; `bad_based_noptr.pli`, `bad_based_alloc_noset.pli`,
and `bad_based_free_noloc.pli` pin the three diagnostics. The rule
(25) row moves in `GRAMMAR-COVERAGE.md`.

**Rejected.** Implementing the `c = based(p) like T;` assignment as a
compiler extension — it is absent from TR 25.084, the §3.3 word list,
and every reference text in `references/text/` (GC33-0009,
SC26-3114), and it contradicts the explicit-locator rule; libnet
should be refactored to `p -> c.fd`. Declaring an implicit hidden
locator for bare `BASED` (would silently make an unqualified
reference dereference a null locator instead of being diagnosed).

---

## ADR-175 — INITIAL on a CONTROLLED structure member assigns per allocation, including package scope

**Context.** `source/net.pli` declares `2 n_clients fixed bin(31)
init(0)` inside package-scope `1 server_rec controlled`. SC26-3114
(INITIAL): "for based and controlled variables … any specified
initial value is assigned with each allocation". Procedure-scope
member INITIAL was accepted (the top-level CONTROLLED+INITIAL check
only sees the parent's own init), but package scope rejected the
whole structure ("INITIAL on a static structure", rule (26)),
because ADR-109 collects package data as static. Worse, the accepted
procedure case segfaulted: `emitInitials` stored into `pli_ctl_addr`
before any `pli_ctl_alloc`, and explicit `ALLOCATE` never stored
inits at all. Package CONTROLLED without INITIAL segfaulted too:
`emitGlobals` made a dead global while every reference used the
(empty) generation stack, since implicit allocation only covered
`owner == proc` symbols.

**Decision.** CONTROLLED is never STATIC (rule (15)): sema clears
`isStatic` for controlled items (unless `EXTERNAL`) so package
CONTROLLED keeps generation-stack storage, and the static-structure
INITIAL diagnostic exempts controlled symbols — member INITIAL then
folds to `initElems` at package scope exactly as at procedure scope.
Top-level scalar/array CONTROLLED INITIAL stays diagnosed
(`bad_controlled.pli` unchanged). Codegen moves CONTROLLED INITIAL
out of block-entry `emitInitials` (now skipped) into per-allocation
`emitCtlInit`: zero-fill plus `emitStructInitValues` for structures
(and array/scalar/call forms for completeness), called after every
implicit entry push and every explicit `ALLOCATE`. Package
CONTROLLED gets one program-lifetime generation: each procedure
entry runs `emitPackageCtlEnsure`, which allocates plus inits only
when `pli_ctl_addr` is NULL and never pops, so member procedures
share state and `-c` libraries allocate on first exported call.

**Consequences.** `core/package_ctl_init.pli` pins implicit-init
values, cross-procedure sharing, explicit-`ALLOCATE` re-init, and
`FREE` popping back to the implicit generation. `bad_controlled.pli`
still rejects scalar CONTROLLED INITIAL; `core` (268),
`multimodule`+`corner_cases` (51), and `usecases`/`builtins`/`driver`/`ir`
(90) stay green. The rule (26) and PACKAGE rows move in
`GRAMMAR-COVERAGE.md`.

**Rejected.** Treating package CONTROLLED as a static global with a
constant initializer (loses ALLOCATE/FREE generations and contradicts
SC26-3114); pushing/popping a fresh package generation per procedure
entry (destroys sharing — each call would see a blank slate).

---

## ADR-176 — ALLOCATE bounds override DECLARE bounds; N-D CONTROLLED arrays

**Context.** libnet needs a fixed-size numeric CONTROLLED array whose
extent is chosen at runtime: `DCL FDS(10) FIXED BIN(31) CONTROLLED`
plus `ALLOCATE FDS(5)` (rules (13),(89)). TR 25.084 rule (89) is
`controlled-allocate-item ::= [integer] identifier dimension-attribute
[ {string-attribute | ...} ]` with `dimension-attribute ::= ( bound-pair,... )`,
so per-axis bounds belong in ALLOCATE, and IBM Enterprise PL/I /
MicroFocus state "any bound, length, size … specified in the ALLOCATE
statement overrides the corresponding attribute specified in the
declaration" and that asterisk notation copies a bound from the current
generation. The compiler served only a 1-D extent for scalar / `(*)`
CONTROLLED (ADR-161); a fixed `DCL A(10)` or any N-D form was
diagnosed, and the parser aborted on the comma/colon of a multi-axis
dimension.

**Decision.** Generalize CONTROLLED generation sizing to per-axis live
extents stored in the runtime (`pli_ctl_alloc_dims` / `pli_ctl_set_dim`
/ `pli_ctl_rank` / `pli_ctl_extent`, with the 1-D path unchanged).
Lower bounds are static — the DECLARE lb for a fixed axis, else 1 —
while each generation records its own extents, so push/pop restores
the prior shape and `ALLOCATE` overrides take effect per generation.

Served, for numeric/BIT element CONTROLLED arrays:
- a fixed 1-D `DCL A(10)` with bare `ALLOCATE A` (descriptor bounds,
  lb kept) or `ALLOCATE A(n)` (extent n, lb kept) — overriding larger
  or smaller than the DECLARE;
- fixed N-D `DCL M(3,4)` with bare or per-axis `ALLOCATE M(m,n)`;
- `(*)` DECLARE axes of any rank (`DCL X(*,*)`, mixed `DCL Y(10,*)`),
  sized per ALLOCATE, with `*` at ALLOCATE reusing that axis from the
  previous generation (ERROR trap when a `(*)` axis has no previous
  generation; a fixed axis falls back to the descriptor);
- `LBOUND`/`HBOUND`/`DIM` (per-axis and total) and element read/write
  address the live per-generation extents, with runtime
  SUBSCRIPTRANGE on every axis; implicit and package-scope CONTROLLED
  ensure record the descriptor extents for fixed N-D.

Still diagnosed (never silently mis-served): ALLOCATE `lb:ub` pairs
(rule (89) allows them but the served idiom is single extents / `*`);
bare `ALLOCATE` of a `(*)` array (no descriptor extent); arity
mismatch between ALLOCATE bounds and the DECLARE rank; whole-array
assignment/`PUT` of an overridden CONTROLLED array (element access and
the bound builtins are the served path).

**Consequences.** `core/controlled_fixed_override.pli` pins bare /
override / larger-than-declared / lb:ub DECLARE / LIFO for fixed 1-D;
`core/controlled_nd.pli` pins fixed / `(*,*)` / mixed / partial-reuse /
lb-preservation for N-D; `core/bad_controlled_nd.pli` pins the four
diagnostics; `core/package_ctl_array.pli` pins package-scope fixed N-D
arrays plus per-allocation member INITIAL. `controlled_dyn.pli` and
the multimodule CONTROLLED tests stay green. The rule (13)/(89)/(87)–
(90) rows move in `GRAMMAR-COVERAGE.md`.

**Rejected.** Supporting ALLOCATE `lb:ub` (adds per-axis live lower
bounds and runtime LOWER-bound dope for no libnet need — single
extents with static lb cover the override idiom); whole-array
element-wise ops on overridden CONTROLLED (the live bound is
per-generation in the runtime stack, unlike AUTOMATIC); a non-`*`
runtime DECLARE extent on a CONTROLLED axis (the DECLARE cannot size a
generation — declare `*` and size it at each ALLOCATE).

---

## ADR-177 — Procedure-precise condition-handler depth tracking

**Context.** ON-unit establishment is a runtime stack (ADR-009, ADR-076):
`ON` pushes a tagged entry, `REVERT`/procedure/block exit pop, `SIGNAL`
runs the top entry for its condition. The runtime's `pli_on_depth_error`
returns the *total* stack depth (`pli_err_sp`) and `pli_on_reset_error`
restores it, so a single shared depth spans every condition — ERROR,
SIZE, SUBSCRIPTRANGE, ZERODIVIDE, and programmer-named. IRGen saved this
depth at every procedure entry and every BEGIN-block entry, gated only by
the module-wide `if (!onHandlers_.empty())`. That made a lone `ON` in one
procedure force *every* procedure and BEGIN block in the module to pay a
`pli_on_depth_error`/`pli_on_reset_error` call pair, even when none of
them could push a handler — the "zero-cost absence" gap of OPTIMIZATION.md
§8.1 (P1).

**Decision.** Make the skip procedure- and block-precise. A procedure
saves/restores the handler depth iff its body establishes any `ON` at its
own block level — not just `ON ERROR`, because the shared stack means any
push must be undone, and not inside a nested BEGIN, because that BEGIN
restores its own entry depth on every exit (fall-through, `GO TO` via
`onExitDepth`, and a bare `RETURN` ending an ON-unit). The predicate
descends statement bodies and ON-unit bodies (a nested `ON` inside a
handler runs within the enclosing block's dynamic extent) but stops at
nested `BEGIN`s. Two tiny helpers, `hasOnAtLevel` / `procEstablishesOn`,
gate the three existing sites; the `onScopes_` push is kept so `GO TO`
scope-chain index alignment is preserved even when a block saves no depth.
No runtime change: `pli_on_depth_error`/`pli_on_reset_error` keep their
ABI.

**Consequences.** A module whose `ON`-bearing procedure sits beside
handler-free procedures now emits depth tracking only in the ones that can
push a handler; handler-free procedures and BEGIN blocks stay free of the
two calls. `ir/on_zero_cost.pli`/`.check` pins this at the IR level and
`core/on_proc_precise.pli` pins the runtime contract (a caller's handler
survives a handler-free callee; a callee that establishes its own pops it
on return so the caller's is re-exposed). `core/on_scope_goto.pli` keeps
guarding `GO TO`-driven reversion of ZERODIVIDE handlers across nested
BEGINs. GRAMMAR-COVERAGE needs no row (no syntax or rule changed); this is
an IRGen optimization only.

**Rejected.** Restricting the predicate to `ON ERROR` (wrong: the runtime
depth covers all conditions, so a ZERODIVIDE-only block would leak its
handler on a `GO TO` — the original `on_scope_goto.pli` regression);
computing the flag once per module (the very waste §8.1 removes);
threading a live depth through a block that establishes nothing (needed
only when a push is possible).

---

## ADR-178 — Concat chains flatten into one buffer with sequential `memcpy`

**Context.** OPTIMIZATION §7.4 (P2, aggregate/string lowering) calls for
flattening `A || B || C` chains into a single buffer with one length
computation instead of left-leaning temporaries. IRGen's `Concat` case
(rule (119)) lowered every concatenation as a binary `pli_concat` runtime
call into a freshly-allocated temp buffer, so a three-operand chain
allocated two buffers, emitted two `pli_concat` calls, and recomputed the
running length twice. The chain shape is common in string-building code
and the temporaries are pure overhead: each intermediate is consumed
immediately and never escapes.

**Decision.** In `emitExpr`, a `Concat` node now decomposes into its leaf
char operands (walking nested `Concat` operands depth-first, left to
right), evaluates each leaf once, allocates **one** runtime-sized buffer,
and copies each leaf's bytes into it with `llvm.memcpy` at a running
offset. The result `Val` keeps the same shape as before (fresh buffer +
total live length), so callers are unchanged. The flat buffer is fresh
storage, so no leaf can alias it; leaves that are themselves char-valued
expressions with their own temporaries (calls, `SUBSTR`) are copied in
source order, preserving evaluation order. The `pli_concat` runtime
helper and its attribute row stay for ABI/back-compat but are no longer
emitted by this path.

**Consequences.** `A || B || C` emits one buffer, one length
computation, and `n` `memcpy` intrinsics (vectorizable by LLVM) instead
of `n-1` temp buffers and `n-1` runtime calls. `ir/concat_chain.pli`/
`.check` pins the shape at the IR level (`CHECK-NOT: pli_concat`);
`core/concat_flat.pli` pins the runtime bytes, including a VARYING
target whose capacity truncates a too-long result. GRAMMAR-COVERAGE needs
no row (rule (119) is unchanged; this is an IRGen lowering only).

**Rejected.** Emitting `memmove` (no overlap is possible: the target
buffer is fresh); in-place `S = S || T` (needs aliasing proof and a
store-to-target shape this expression path does not yet carry — a later
§7.4 refinement); keeping the left-leaning `pli_concat` form (the exact
waste §7.4 removes).

---

## ADR-179 — Bitcode runtime and explicit opt-in PGO/LTO (OPTIMIZATION.md §10, P3)

**Context.** The final P3 tier of the merged optimization plan asks for
"explicit opt-in PGO/ThinLTO" and a bitcode runtime: build `runtime.bc`
alongside `libpli.a`, link runtime definitions into the module in
`IRGen::run()`, keep the archive with a `--no-bitcode-runtime` fallback,
and bake the LLVM version into the bitcode so a stale `runtime.bc` is
diagnosed at load time instead of silently mis-linking. Before this ADR
every `pli_*` call went through a bare declaration to an external archive
member, so clang could never inline or specialize the runtime.

**Decision.** The Makefile and CMake builds compile each `runtime/rt_*.c`
to LLVM IR with the same clang plic emits for and merge the results with
`llvm-link` into `build/runtime.bc`, stamped with the build-time LLVM
version (`rt_core.c` exports `plic_llvm_version[]`). `IRGen::run()`, in a
normal (non-`-emit-llvm`) build of the unit that declares `OPTIONS(MAIN)`,
parses `runtime.bc`, rejects a missing/mismatched version stamp or a
foreign arch/OS family (Apple's `darwin`/`macosx` split folds onto one
key), aligns the data layout, merges the **whole** runtime module, and
re-applies the P0 side-table facts to the now-real bodies. The archive
stays on the link line — its members are never pulled once the embedded
copy defines every `pli_*` symbol, and dead-stripping removes whatever the
program does not use. Library units keep external `pli_*` references
resolved by the embedded copy, so the runtime's global state (CONTROLLED
and ON stacks, I/O state) stays shared across units. Driver flags:
`--runtime-bc <path>` overrides the baked-in location (an explicitly named
missing file is an error; the baked default falls back to the archive),
`--no-bitcode-runtime` restores the pure-archive path, and `--flto=thin` /
`--flto=full` / `--fprofile-generate` / `--fprofile-use=<dir>` are
forwarded to both the per-file compile and the final link.

**Consequences.** Every executable now embeds a full runtime copy its
compiler can inline and specialize; `-emit-llvm` still shows the raw
module so the IR goldens (`tests/ir/*.check`) keep pinning compiler
output. `driver/bitcode_runtime.sh` pins the embed (kept `.ll` carries
`pli_*` bodies, not declarations), the archive fallback, multi-unit
linking without duplicates, and the version-stamp/missing-path
diagnostics; `driver/flto.sh` and `driver/pgo.sh` pin ThinLTO/full LTO and
the two-phase PGO round-trip plus a stale-profile (mismatch) rebuild. The
P0 attribute table's rows stay correct against the merged bodies because
they were audited against the same `runtime/*.c`. GRAMMAR-COVERAGE needs
no row (no syntax or rule changed). A fresh `runtime.bc` is rebuilt from
`cmake --build build/cmake`/`cmake --install build/cmake`; older build trees silently use the archive (the
`--no-bitcode-runtime` fallback). The CMake `libpli` target source list
was corrected to the real `rt_*.c` files (it referenced a never-existing
`runtime/pli_rt.c`).

**Rejected.** Internalizing the runtime per unit (CONTROLLED/ON stack
state diverges across units — the `ctl_*`/`on_scope*` regressions);
embedding with `LinkOnlyNeeded` (library units reference `pli_*` symbols
the MAIN unit never calls, so the archive would be pulled for them and
duplicate the embedded set); embedding into every unit with external
linkage (duplicate `pli_*` definitions at the final link); dropping the
archive from the link line (a mixed archive/embedded link is a duplicate
risk, and keeping it costs nothing); comparing target triples as strings
(two LLVM builds spell the same Darwin ABI differently, e.g.
`arm64-apple-darwin25.6.0` vs `arm64-apple-macosx26.0.0`).

---

## ADR-180 — Tier 1 completions: cross-section values by sema desugar, fixed CHARACTER arrays, CONTROLLED INITIAL and runtime extents

**Context.** Four Tier 1 gaps shared one shape: the value was already typed
(the reduced cross-section shape, the `[N x [len x i8]]` layout, the
generation record) but the use position was diagnosed. Each fix below
reuses an existing lowering instead of adding a new one, keeping codegen
untouched.

**Decision.** (1) A cross-section inside a whole-array expression or a
reduction argument (rule 126) rewrites in sema to a full subscript over
the target's loop indices — each `*` axis takes the next loop index, each
fixed axis keeps its expression — and `SUM`/`PROD`/`ANY`/`ALL` accept the
reduced shape as a whole reference; `ADDR` of a cross-section addresses
its first element (star axes lowered to their lower bounds). Positions
sema does not desugar (user-function arguments, locator-qualified
cross-sections, dynamic star axes in `ADDR`) stay diagnosed. (2) Fixed
`CHARACTER(n)` arrays lay out as `[N x [len x i8]]`; an element value is
a view of its bytes (`v.ptr`/`v.len`) and a whole-array value spans every
element, so `pli_assign_char` moves total bytes. VARYING, adjustable,
CONTROLLED, and dynamic-extent CHARACTER arrays stay diagnosed. (3) A
scalar `CONTROLLED ... INITIAL(v)` assigns `v` with every allocation
(implicit entry generation and each explicit `ALLOCATE`) through the
existing `emitCtlInit` path; top-level array itemlists and
`INITIAL(CALL)` stay diagnosed. (4) A non-`*` runtime DECLARE extent
`A(n)` on a CONTROLLED array sizes the implicit entry generation and
each bare `ALLOCATE` from the declared bound evaluated at allocation
time (`ctlAllocDeclared`), recorded as the generation's live per-axis
extent; a dynamic lower bound stays diagnosed.

**Consequences.** `cross_section_expr.pli`, `bad_cross_section_expr.pli`,
`char_array.pli`, `bad_char_array.pli`, `on_size_dec.pli`,
`controlled_struct.pli`, `controlled_dyn_decl.pli`,
`controlled_init_scalar.pli`, `bad_controlled_struct.pli` pin the newly
served forms and the remaining diagnoses. GRAMMAR-COVERAGE rows
(12),(13),(16),(17),(23),(26)–(32),(87)–(90),(91)–(99),(126) move. The
whole-array `CHAR` copy bug (one element's bytes moved) is fixed by the
same total-bytes change. No runtime helper was added, so `pli_rt_abi.def`
is untouched.

**Rejected.** An IRGen `emitCrossSectionValue` gather (a second lowering
for what the DO-desugar already expresses; kept the invariant that
sema owns shape expansion); serving `ADDR` of a cross-section as a
fat descriptor (no descriptor ABI exists — the first-element address
matches `ADDR(A(i, lb))` exactly); per-element VARYING descriptors
inside a generation (descriptor layout and copy semantics are D1 scope);
treating a runtime-bound `A(n)` CONTROLLED array as `A(*)` with the bound
supplied at each `ALLOCATE` (loses the implicit entry generation, so
first-use references would need an explicit `ALLOCATE` like `(*)` does).

---

## ADR-181 — TASK/EVENT aggregates in tasking options and equal-size different-type DEFINED overlays

**Context.** QR2.8 tasking (rules (15),(79),(82)) gated every TASK/EVENT
reference to a scalar variable: the CALL options, WAIT, and the EVENT
builtin rejected array elements and structure members. Worse, DECLARE
silently dropped a bare `(n)` dimension before TASK/EVENT — the
dimension-vs-precision follow set did not know those words — so
`DCL EV(2) EVENT` became a scalar and `ev(1)` misparsed as a call.
Rule (24) DEFINED required the identical type, rejecting same-size views
such as `FIXED DEC(9)` over `FIXED BIN(31)` even though both lower to
`i32` and every whole-base reference resolves to the base's address
through an opaque pointer.

**Decision.** (1) The dimension follow set accepts TASK/EVENT, so
`DCL EV(2) EVENT` declares a real array; constant-bound TASK/EVENT arrays
are served — each AUTOMATIC element starts unset (`TASK`) or complete
(`EVENT`), each STATIC EVENT element starts complete — while dynamic
extents stay diagnosed with rule (15). CALL TASK/EVENT options, WAIT
lists (with or without count), and the EVENT builtin accept a scalar,
an array element `ev(i)` (scalar, CONTROLLED, and dynamic element
paths), or a member `s.ev` through one `taskEventAddr` addressing
helper. (2) A whole-base DEFINED overlay accepts a different-type
scalar pair with equal storage size (FIXED width via `intBits`, FLOAT
8, COMPLEX 16, CHAR length, BIT `(n+7)/8`, TASK/EVENT 4); arrays,
structs, VARYING, and pointer-likes stay same-type-only, and a size
mismatch stays diagnosed with rule (24). Subscripted/iSUB DEFINED
bases keep the exact element-type match.

**Consequences.** `task_array.pli` and `task_member.pli` pin the newly
served tasking forms; `defined_diff.pli` pins the memory-view overlay
and `bad_defined.pli` pins the remaining diagnoses (undeclared base,
size mismatch). GRAMMAR-COVERAGE rows (24),(78)–(80),(82),(83) move.
Known limitation: an EVENT structure member still starts incomplete
(struct zero-fill) until its first CALL — CALL-before-WAIT programs
are unaffected.

**Rejected.** Initialising EVENT array elements through a runtime call
(entry stores match the scalar path and need no helper); serving
dynamic TASK/EVENT arrays (their per-element init paths are unprobed);
relaxing the iSUB/element DEFINED type match (element addressing there
is type-driven, unlike the whole-base opaque address).

---

## ADR-182 — Complex exponentiation via exp(b*log(a))

**Context.** Rule (121) served complex `+ - * /` over `{double,double}`
pairs, but `**` on a complex operand was diagnosed. A new runtime
entry for complex power would need a two-double struct across the
`pli_rt_abi.def` boundary.

**Decision.** Lower complex `**` inline in `emitExpr`: `log(a)` from
`pli_log`/`pli_atan2`, a complex multiply by `b`, then `pli_exp` with
`pli_cos`/`pli_sin` — no ABI change. `0**0` selects `1+0i` since the
log chain yields NaN there; other zero-base cases fall through to
the chain. Results carry floating-point residue (e.g. `1e-16`), so
tests compare within `1e-6`.

**Consequences.** `complex_pow.pli` pins `**2`, `**3`, `i**2`, and a
complex `**1`; `bad_complex_power.pli` is removed. GRAMMAR-COVERAGE
row (115)–(122) moves.

**Rejected.** A `pli_cpow` runtime helper (new struct ABI for one
operator); repeated-multiplication fast paths (extra runtime
branches for exactness the tolerance already covers).

---

## ADR-183 — Multiple assignment to whole arrays via a temp desugar

**Context.** Rule (86) served scalar multi-assignment (`a, b, c = e`
evaluates once, stores to each) but diagnosed any whole-array target
or array-valued source. Single whole-array assignment already served
variable copies, scalar broadcasts, and element-wise expression
expansion through separate paths.

**Decision.** In sema, `a, b, ... = v` with array targets desugars to
a Group: `PLI$MA = v` (RHS evaluated once) plus one plain single
whole-array copy per target, each riding its own served path. Served
for plain static same-shape array targets with variable,
scalar-broadcast, or expression sources; shape mismatches,
scalar/array mixes, array values into scalars, and
dynamic/parameter/DEFINED/BASED/member targets stay diagnosed with
rule (86).

**Consequences.** `multiassign_array.pli` pins variable, broadcast,
expression, and evaluate-once behavior; `bad_multiassign_array.pli`
pins the shape diagnosis; the stale `bad_array_multiassign` block
leaves `bad_corner_cases.pli` (served there now). GRAMMAR-COVERAGE
row (86) moves.

**Rejected.** Per-target expansion without a temp (re-evaluates
side-effecting RHS once per target); a new IRGen multi-target array
path (duplicates the three single-target paths it reuses).

---

## ADR-184 — Dynamic BASED heap arrays sized from live DECLARE bounds

**Context.** Rules (25),(89) served fixed-extent BASED heap cells
(`ALLOCATE x SET(p)` sized from the descriptor) but diagnosed any
dynamic-extent based array. The reference side already worked: based
subscripts address through the loaded pointer with live `dynUb_/dynLb_`
dope slots evaluated at entry (pass 2b), shared with runtime-`(n)`
overlays.

**Decision.** Sema lifts the blanket diagnostic — DECLARE stays the
gatekeeper for element types and later-axis dynamics, with a defensive
rule-(13) diagnostic for a dynamic non-first axis. IRGen sizes the
block in `emitAllocate` from the live bounds at ALLOCATE time
(`extent × elemSize` per axis) and refreshes the dope slots there, so
later references check against the ALLOCATE-time extent even when the
bound changed since entry. Per-ALLOCATE bounds stay rejected (dims
live on DECLARE, pinned by `bad_based_alloc_dim.pli`).

**Consequences.** `based_heap_dyn.pli` pins 1-D, re-allocated,
POINTER-element, multi-axis first-dynamic, and `IN (area)` heaps with
live `LBOUND`/`HBOUND`/`DIM`. GRAMMAR-COVERAGE row (25) moves.

**Rejected.** Storing extents in the heap block header (references
already read separate dope slots; a header would split the overlay
and heap representations); evaluating bounds only at entry (wrong
block size when the bound changes before ALLOCATE).

---

## ADR-185 — Multi-axis `*` adjustable-extent parameters

**Context.** Rule (13) served single-axis `*` parameters (`x(*)`) —
one hidden i64 extent argument, lower bound 1, stride addressing the
solo axis. A multi-axis parameter like `x(*, 3)` was diagnosed as
"single-axis only". The runtime multi-axis dynamic-array path
(`argExtent`, `dynUb_`, `arrayElementAddr`) already handled
multi-axis dynamic arrays; the gap was the hidden-argument convention
and the caller-side check.

**Decision.** Extend the `*` convention to `x(*, n[, m...])` where
only the first axis is `*` and later axes are constant. The parser
(`parseDescriptorType` and `tryParseDimension`) accepts a leading `*`
with constant later bounds; sema's `checkStarLaterAxes` verifies the
actual matches the parameter's later axes exactly; the single hidden
i64 carries the first-axis extent (ub − lb + 1, not the total element
count, so the callee's `dynUb_` is the first-axis upper bound).

**Consequences.** `star_param_multi.pli` pins bounds, `DIM`,
write-through, forwarding, and `hbound` return for `e(k, 3)` passed
to `x(*, 3)`. `argExtent` no longer multiplies by later-axis extents.
`bad_star_param.pli`'s `x(*, *)` still diagnosed (multiple `*`
axes). GRAMMAR-COVERAGE rows (12),(13) and (34)–(38) move.

**Rejected.** Passing a full dope vector (multiple i64 args per
parameter) — no caller-side precedent; a single extent with static
strides reuses the existing hidden-arg slot. Accepting `*` on later
axes (would need per-axis hidden extents, a different ABI).

---

## ADR-186 — SYSTEM(x) built-in function

**Context.** TR 25.084 rule (123) lists the miscellaneous built-in functions
(ONCODE, SYSPARM, and others). IBM Enterprise PL/I adds SYSTEM(x) to this group:
it invokes the system command processor with the command string x and returns
its exit code as FIXED BIN(31). The compiler had ONCODE and SYSPARM but no
SYSTEM, leaving a gap in the rule-(123) coverage.

**Decision.** Add SYSTEM as a rule-(123) builtin (not an extension, since it
appears in the IBM TR 25.084 appendix of miscellaneous built-ins alongside
ONCODE/SYSPARM). Sema accepts a single argument of CHARACTER or numeric type
(non-char/non-numeric is diagnosed); numeric arguments are implicitly converted
to character via the CHAR path (charTemp + pli_char_of_fixed/pli_char_of_float)
so the command string is correct. IRGen emits a call to pli_system(CPTR, I64)
which returns I32 (sign-extended to the FIXED BIN(31) register). The runtime
(pLi_system in rt_core.c) null-terminates the (ptr, len) input and invokes
popen/pclose on POSIX (with WEXITSTATUS extraction) or _popen/_pclose on
Windows, returning the shell's exit code.

**Consequences.** `system.pli` (self-check) and `bad_system.pli` (diagnostic)
pin the character and numeric argument paths and the arg-count/arg-type
rejections. GRAMMAR-COVERAGE row (123) moves to include SYSTEM. The runtime
function is not placed in kRuntimeAttrs — like pli_date/pli_time/pli_delay it
performs external I/O and receives only the default NoUnwind.

---

## ADR-187 — CONVERSION condition: FIXED(char) trap, ON/SIGNAL/REVERT, (NOCONVERSION)

**Context.** TR 25.084 rule (62) lists CONVERSION as a prefix, and rule (94)
includes it as a condition (usable in ON/SIGNAL/REVERT). The compiler
recognized only ERROR, SIZE, SUBSCRIPTRANGE, ZERODIVIDE — every other condition
was diagnosed. The most common CONVERSION trigger is `FIXED(char)` when the
character string has no valid numeric digits, but the compiler silently
returned 0 instead of signalling. The `CONVERSION`/`NOCONVERSION` prefixes
were accepted as syntax but produced no runtime behaviour.

**Decision.** Add CONVERSION as a fixed condition key (`kConversionCondKey =
-4`, mirroring the negative-key scheme for SIZE/SUBSCRIPTRANGE/ZERODIVIDE).

  - Parser: `CONVERSION` is accepted in `parseCondition` (rules 91/93);
    `CONDITION(CONVERSION)` is rejected as rule (99) (cannot name a built-in
    condition). The prefix parser accepts `CONVERSION` (no-op, already enabled)
    and `NOCONVERSION` (sets `noConv`).

  - Sema: `resolveCondKey` returns `kConversionCondKey` for "CONVERSION";
    `noConv` propgates through desugared assignment groups (BY NAME, multiple
    assign) and the DO/IF/BEGIN check-stack carries it to children.

  - IRGen: `FIXED(char)` calls `pli_fixed_of_char` with an `int *ok` out-param;
    when `ok == 0` (no digits consumed) and `convChecks()` is true, a
    `emitCondTrap`-style block routes through the CONVERSION dispatch (abort via
    `pli_conversion` when no handler, or run the top ON-unit and resume). The
    resume value is 0, which `pli_fixed_of_char` already returns in that case.
    The `--no-conversion` global flag and the `(NOCONVERSION)` prefix suppress
    the trap entirely.

  - Runtime: `pli_fixed_of_char` gains an `int *ok` parameter (ABI token `IPTR`,
    a new `int *` token alongside `PTR`/`CPTR`). `pli_conversion` is the abort
    path (calls `pli_signal_error`). `ONCODE()` is unaffected — it remains 1
    only inside the ERROR unit.

**Consequences.** `on_conversion.pli` (self-check) covers ON/SIGNAL/REVERT
CONVERSION, the FIXED(char) trap, ONCODE behavior (0 inside CONVERSION), and the
(NOCONVERSION) prefix. `bad_on_cond_conversion.pli` pins `CONDITION(CONVERSION)`
rejection. GRAMMAR-COVERAGE rows (60)–(63) and (91)–(99) updated.

---

## ADR-188 — Zig-style upward filesystem walk for library and include paths

**Context.** The compiler resolves the plic runtime (`libpli.a`, `runtime.bc`)
and include snippets via a combination of `-I`/`-L` flags, `PLIC_INCLUDE_PATH`,
and a baked-in/exe-relative default. When plic is relocatable (single-binary or
installed prefix) or invoked from a project tree with local `lib/` and
`include/` directories, the user must hand the paths to the driver. Zig and Go
solve this with an upward walk from both the source root and the toolchain
executable, then static system paths.

**Decision.** After argument parsing and after the early-exit checks
(`--explain`, `--version`, no inputs), plic computes its executable directory
(`executablePath(argv[0])`) and the source root (`current_path()`), then
walks upward from each via `searchUpwards()` (in `src/main.cpp`). At every
ancestor it checks for `lib` and `lib/pli` (library dirs) and `include` and
`inc` (header dirs); existing directories are collected, deduped by
weakly-canonical path, and ordered source-root-walk first, then exe-walk, then
static system paths on Linux/macOS (`/usr/lib`, `/usr/local/lib`,
`/usr/include`, `/usr/local/include` — existence-checked, deduped).

Library dirs are appended as `-L<dir>` entries to `linkArgs` after user `-L`
flags and a new colon-separated `PLIC_LIB_PATH` env var (mirroring
`LIBRARY_PATH`), so they feed both the in-process lld path and the clang
fallback path. Include dirs are added to the preprocessor after
`PLIC_INCLUDE_PATH` and before the exe-relative `share/plic/include` default.

The runtime-lib fallback (ADR-079 idiom) now searches the exe-dir walk results
for `libpli.a` / `runtime.bc` before falling back to `<exe>/../lib`. The
`runtime.bc` search is guarded by `useBitcode` (so `--no-bitcode-runtime` skips
it), and explicit `--runtime` / `--runtime-bc` flags are never overridden.

A `-v` flag lists all resolved include and library search dirs.

**Consequences.** `tests/driver/include_dirs` still passes (user `-I` and
`PLIC_INCLUDE_PATH` keep their first-wins priority over walk results).
Manual validation confirmed: (1) `-v` from a project with `include/` and
`lib/` lists the walked dirs, (2) `PLIC_LIB_PATH=/custom/lib` appears before
walk results, (3) a relocatable install under `/tmp/testprefix/{bin,lib,include}`
finds the runtime and dirs via the walk, (4) invoking from `/` still resolves
static system paths. The `linkArgs` vector mixes `-L`, `-l`, and `-Wl,` entries
(parsed flat during arg parsing), so discovered `-L` dirs appear after any
interleaved user `-l` flags — an accepted limitation noted in the plan.

---

## ADR-189 — Exact scaled-integer `BINARY * DECIMAL` (no FLOAT for integer BINARY)

**Context.** ADR-006/056 represent `FIXED DECIMAL(p,q)` as an `i64` scaled by 10^q,
so a `BINARY(scale 0)` times a `DECIMAL(scale>0)` product is exact: the raw stored
integers multiply and the product scale is the sum (e.g. `i*1.99` → `imul i, 199`,
scale 2). ADR-014 promoted mixed `BINARY × DECIMAL(scale>0)` to FLOAT to avoid
decimal-literal truncation (OPTIMIZATION-PLAN 2026-10-05); that FLOAT path turned
one exact `imul` into `fmul`+`fmul`+`fcvtzs`, dominating the `decimal_ops` benchmark
hot loop.

**Decision.** `mulResultType` promotes to FLOAT **only** for a genuine cross-base
product — a *fractional* `FIXED BINARY` operand (base-2 scale > 0) times a DECIMAL
operand, whose non-dyadic fraction no binary scale can represent. An integer BINARY
(scale 0) times a DECIMAL(scale>0) stays an exact `FIXED DECIMAL` (ADR-006/056), and
the existing raw-integer multiply emitter (`IRGen`, `op==Star && common.isFixed()`)
fires unchanged. `DECIMAL*DECIMAL`, `BINARY*BINARY`, and `BINARY * integer DECIMAL`
are unaffected.

**Consequences.** `i*1.99` lowers to a single `mul i64 …, 199` at all optimization
levels (`src/irgen.cpp` raw-mul path, `checkedArith`→`CreateMul`). The `math_functions`
parity test (`x = i*0.01` into FLOAT) is preserved by aligning the C baseline to
`i/100.0` (R1b): PL/I's DECIMAL→FLOAT convert already emits `(double)stored/10^scale`
= `i/100.0`, so the two match bit-for-bit. `tests/core/arith.pli` (`2+3*4`),
`tests/core/decimal.pli` (DEC*DEC), `tests/core/scaled.pli`, `tests/core/divide.pli`
and `driver/decimal_overflow` all stay green (322 ctest assertions, 0 regressions).
The remaining `i/10` FLOAT division in `decimal_ops` is deferred to P3/ADR-006's M2.

**Risks.** `BINARY(scale>0) * DECIMAL(scale>0)` still promotes to FLOAT (correct —
a base-2 fraction times a base-10 fraction is genuinely lossy). The intermediate
product type for `BINARY * DECIMAL(scale>0)` is widened to `FixedDec` so nested
products (e.g. `(i*1.99)*1.00`) keep the DECIMAL scale label instead of mis-reading
it as a binary scale. `BINARY * integer DECIMAL (scale 0)` keeps the existing `FixedBin`
kind — no widening for the common `3*n` case (collatz).

---

## ADR-190 — Exact integer `/` for integer-valued operands (M0→M2)

**Context.** M0 evaluated all `/` (and `**`) in FLOAT via ADR-014, even for integer
operands (`7 / 2` → `3.5` → truncate on assignment → `3`). This costs an `fdiv` in every
loop iteration that divides integer values: `qty = i / 10 + 1` in `decimal_ops.pli`
emits `fdiv` + `fadd` + `fmul` (scale-up) + `fcvtzs` (down to FIXED), where a single
`sdiv` + `add` + `mul` suffices (PL/I rule 121: integer division truncates toward zero).
A partial fast-path existed in `Convert` (irgen.cpp:6159) for direct `FIXED = int/int`,
but did not handle nested expressions like `(i / 10) + 1`.

**Decision.** `divResultType`: when both `/` operands are FIXED and integer-valued
(scale 0), the expression type is FIXED (arithmetic result, scale 0) — integer
truncation — not FLOAT. `**` stays FLOAT (no integer exponentiation in hardware,
rule 121 CM5). The sema `/` case is split from `**`. In irgen, the `Tok::Slash`
binary case branches on `flt`: FLOAT emits `fdiv` (unchanged); FIXED emits `sdiv`
with the same ZERODIVIDE guard pattern as the existing `Convert` fast-path
(constant-zero → no `sdiv`; runtime-zero → `ICmpEQ` guard + `zerodivideResume`).
The `Convert` fast-path is retained as a no-op (it still matches direct
`FIXED = int/int` and emits the same `sdiv`).

Non-integer `/` (any FLOAT operand, or DECIMAL/DECIMAL with scale > 0) stays FLOAT.
This preserves `divide(10,4) = 2.5` and `7.5 / 2.5 = 3.0`.

**Consequences.** `i / 10` lowers to `sdiv i64, 10` — the remaining `fdiv` in the
`decimal_ops.pli` hot loop is eliminated, completing the all-integer loop
(`mul` for `*`, `sdiv` for `/`, `sdiv` magic-multiply for rescale). Test impact:
`arith.pli` line 5 `7/2 into FLOAT = 3.5` → `3` (integer division truncates to 3,
then SIToFP gives 3.0, printed as `3`). This is correct PL/I M2 semantics.
`on_zerodivide.pli`, `on_scope_goto.pli`, `condition_edge.pli`, `line_comment.pli`,
`sum_expr.pli`, `array_expr.pli`, `scaled.pli` all preserve their results (integer
operands divide evenly or the result is assigned to FIXED via the same truncation).
`tests/driver/nochecks.sh` `(nozerodivide)` prefix: `q = 7 / z` where q is FLOAT
now emits `sdiv` (not `fdiv`); with z=0 on ARM64 `sdiv` yields 0 (no hardware trap),
and `zerodivideResume` with NOZERODIVIDE returns the `sdiv` result directly — same
"done" output, no `pli_zerodivide` in IR (check passes).

**Risks.** `sdiv` by a runtime-zero divisor is technically UB in LLVM IR (the `sdiv`
is emitted before the `ICmpEQ` branch). This is pre-existing in the `Convert`
fast-path (irgen.cpp:6186) and on ARM64 the hardware `SDIV` by zero returns 0
(defined), so all tests pass on macOS arm64. A future hardening pass could use
`select(dz, 0, sdiv_safe)` for cross-platform safety. `BINARY / BINARY(scale>0)`
(e.g. `fixed bin(15,2) / fixed bin(15,2)`) correctly stays FLOAT — the cross-base
scale mismatch is genuinely lossy.

---

## ADR-191 — Wide `FIXED DECIMAL` (>18 digit) as a 128-bit scaled integer

**Context.** `intBits()` (src/types.h:219-225) mapped every `FIXED DECIMAL` with
`prec > 9` to an i64 (~19 digits max). A `DECIMAL(25,2)` accumulator therefore
overflows i64 (wraps at `-O2`/`-O3`; traps "FIXED overflow" with size checks on),
so the `decimal_ops.pli` benchmark at 30 M iterations "diverges catastrophically"
(prints ~1.68e16 instead of the true ~1.95e21). This was the deferred "BCD path"
non-goal (DECIMAL-PERF-PLAN.md §5 P5).

**Decision.** Represent a genuinely declared `FIXED DECIMAL(p,q)` with `p > 18`
as an LLVM **i128** / C **__int128** scaled integer, reusing the existing exact
scaled-integer model (ADR-006, ADR-056). `intBits()` returns 128 for `FixedDec`
carrying the `wideDec` flag, which the `fixedDec` factory sets only for
genuinely declared `p > 18` — never for the inflated 31/63-digit sentinel
precisions that `arithResultType` uses as a storage-class hint (those stay i64
unless an operand is genuinely wide, in which case the flag propagates).
i128 holds ~38 digits, covering the PL/I maximum of 31 decimal digits and the
`DECIMAL(25,2)` case. The arithmetic emitters (`checkedArith`, `Star`) are
already width-generic; the work is i128 constant/rescale helpers, an i128 branch
in the `convert()` fixed→fixed rescale and the integer `/` path, i128-aware
precision traps, i128 `wideIval` decimal literals (`parseDecConstant`
accumulates in i128), and `__int128` runtime I/O entry points
(`pli_put_list_decfixed128` / `pli_display_decfixed128`).

**Consequences.** `DECIMAL(25,2)` accumulates exactly over 30 M iterations and
prints the true value. The p<=18 hot paths are untouched (still i32/i64), so
`decimal_ops` speed is preserved. The runtime I/O boundary gains a wide
entry point taking the value as explicit `(lo, hi)` i64 halves, never as a
by-value 128-bit integer: clang lowers a by-value `__int128` parameter
indirectly (by pointer) on x86_64-pc-windows-msvc but in registers on
SysV/ARM64, so by-value i128 in generated IR crashes against the runtime
body on Windows (fixed post-ADR).

**Rejected.** True packed BCD (4-bit-digit representation plus a full runtime
add/sub/mul/div library) — matches classic mainframe PL/I but is a large,
separate runtime subsystem with no benefit for this workload; 32-bit or wider
integer-only widening (i128 already fits the standard's 31-digit cap and the
`DECIMAL(25,2)` case).

---

## ADR-202 — `UNION` overlapping structure members

**Context.** PL/I `UNION` (Subset-G extension) declares minor structures that
all start at offset 0 and share storage (`DCL 1 u UNION, 2 a FIXED BIN(31),
2 b CHAR(10);`). This is the classic C `union` overlay: writing `u.a` clobbers
the bytes of `u.b`.

**Decision.** Add an `isUnion` flag to `Type` (src/types.h). When set,
`llvmTy()` returns a byte array `[maxBytes x i8]` sized to the largest member
(dynamic-array members contribute pointer size). The `structMemberGEP` helper
(src/irgen.cpp) skips the `CreateStructGEP` for union members — all return
the base address at offset 0. `emitByNameCopy`, `emitStructInitValues`, and
`emitByNameCopy`'s internal `fieldAddr` lambda all route through
`structMemberGEP`, so union layout is handled uniformly. Member types and
semantics are unchanged; only the address computation differs.

**Consequences.** No runtime support needed — the overlay is a compile-time
addressing decision (offset 0 for all members). The byte-array backing store
ensures correct sizing. Type equality (`operator==`) distinguishes union from
non-union structs, so BY NAME assignment (rule 86) requires identical
`isUnion` flags.

---

## ADR-203 — `RESERVED` attribute (storage reservation without initialization)

**Context.** TR 25.084 rule (15) allows `DCL x RESERVED;` to reserve storage
without zero-initialization or `INITIAL` processing. PL/I's `RESERVED` is an
attribute on the declaration, not a separate allocation class.

**Decision.** Accept the attribute at parse time and set `item.reserved =
true` (src/ast.h). No semantic or codegen effect is needed: the variable is
already allocated via the normal path (`allocaLocals` / `emitGlobals`), and
the C/C++ stack/globals are zero-initialized by default. The attribute is
accepted so that existing PL/I code using it compiles without diagnostic.

**Consequences.** Storage is zero-initialized implicitly by the C runtime.
The flag is available for future diagnostics (e.g., detecting `INITIAL` on a
`RESERVED` variable) if needed.

---

## ADR-204 — `NONPRINT` stream attribute (discard output to a file)

**Context.** PL/I `NONPRINT` (IBM Enterprise PL/I extension, Subset-G manual)
marks a FILE variable whose output is silently discarded instead of written to
the file. It is the complement of `PRINT` — the file's output stream is routed
to a null sink rather than a real file descriptor.

**Decision.** Add a `fileNonprint` flag to `Symbol` (src/sema.h:31) and a
`nonprint` field to `DeclItem` (src/ast.h). Sema propagates the flag from the
attribute to the symbol (src/sema.cpp). The runtime stores per-file nonprint
state: `pli_file_open` accepts a `nonprint` parameter (src/runtime/rt_file.c),
and when true stores a NULL file handle with the flag. A global `rt_out_discard`
flag (runtime/rt_stream.c) is set by `pli_put_select` before output and cleared
by `pli_put_unselect`; `rt_put_raw` checks the discard flag and skips the write.
IRGen passes `f->fileNonprint` to `pli_file_open` and calls
`pli_put_select`/`pli_put_unselect` around page/skip output (src/irgen.cpp).

**Consequences.** Output to a NONPRINT file is silently dropped with no
runtime side effects. The `rt_out_discard` flag is thread-local per the
existing `rt_out_f` pattern. The `pli_file_open` ABI signature changed to
include the `nonprint` parameter (runtime/pli_rt_abi.def).

---

## ADR-195 — `EVERY`/`SOME` reduction built-ins (Subset-G extension)

**Context.** Subset-G specifies `EVERY(array)` and `SOME(array)` as aggregate
reduction predicates (rule (123)): `EVERY` returns BIT(1) TRUE if every element
of the array is true (non-zero), `SOME` returns TRUE if any element is true.
IBM PL/I treats `EVERY` = `ALL` and `SOME` = `ANY`. These complement the
existing `ANY`/`ALL` built-ins (both reduce a BIT array expression to BIT(1)).

**Decision.** Treat `EVERY`/`SOME` identically to `ALL`/`ANY` in
`Sema::typeBuiltin` (src/sema.cpp) — same type-checking (BIT array or BIT
expression), same result type (BIT(1)), same accumulator identity (true for
EVERY/ALL, false for SOME/ANY), same reduce-loop in
`IRGen::emitBuiltin` (src/irgen.cpp). Add EVERY/SOME to the
`expandReductionTemps` scan so array-expression arguments (`EVERY(a > 0)`)
are expanded to a static temp in direct-assignment context, and to
`drainPendingReduces` for the backstop diagnostic.

**Consequences.** No new ABI entries or runtime helpers — pure LLVM. The
element-wise expression form (`EVERY(a > 0)`) is only served in direct
assignment (mirrors `SUM(a + 1)`), per the existing reduction restriction.
Tests: `tests/builtins/every_some.pli`, `tests/builtins/bad_every.pli`.

---

## ADR-197 — `DATETIME` built-in (Subset-G extension)

**Context.** Subset-G specifies `DATETIME(...)` alongside `DATE` and `TIME`
(rule (123)): where `DATE()` returns `CHARACTER(8)` (`YYYYMMDD`) and `TIME()`
returns `CHARACTER(6)` (`HHMMSS`), `DATETIME()` returns `CHARACTER(14)`
(`YYYYMMDDHHMMSS`). The existing runtime already serves DATE/TIME through
`pli_date`/`pli_time` (runtime/rt_string.c), which stamp the current local
time into a caller buffer and blank-pad the tail.

**Decision.** Extend the DATE/TIME handlers in `Sema::typeBuiltin`
(src/sema.cpp) and `IRGen::emitBuiltin` (src/irgen.cpp) with the `DATETIME`
name — same shape (no arguments, fixed-length character result of length
14), lowered through a new `pli_datetime` runtime helper
(`PLI_FN(pli_datetime, VOID, (PTR, I64))` in runtime/pli_rt_abi.def) that
writes the concatenated stamp with the same blank-pad convention.

**Consequences.** One small runtime function reusing the DATE/TIME pattern;
no new lowering machinery. `DATETIME() = DATE() || TIME()` character-wise
(the test asserts the concatenation). Tests: `tests/builtins/datetime.pli`,
`tests/builtins/bad_datetime.pli`.

---

## ADR-199 — `IDENTICAL` aggregate-comparison built-in (Subset-G extension)

**Context.** Subset-G specifies `IDENTICAL(a1, a2)` (rule (123)):
`BIT(1)` TRUE when the two operands have identical types and values —
element-wise for arrays, storage-wise for structures — FALSE otherwise.
The gap plan lists it as a Phase A-agg MLIR candidate, but per the lowering
policy (direct LLVM behind `--experimental-lowering=llvm`; MLIR only for W6
after the ADR-158 gate) it lands as direct LLVM first, reusing the
SUM/PROD/ANY/ALL loop shape already proven for EVERY/SOME (ADR-195).

**Decision.** `Sema::typeBuiltin` (src/sema.cpp) accepts any two arguments
and returns `BIT(1)`; unions (no active-member tracking), VARYING strings
and dynamic arrays nested inside compared structures, and arrays of
aggregates stay diagnosed (padding/garbage has no value semantics in this
stage). `IRGen::emitBuiltin` (src/irgen.cpp) lowers directly: differing
static types fold to FALSE; same-typed scalars compare once in their own
domain (`emitCmpChar` with blank extension for CHARACTER, part-wise
`FCmpOEQ` for COMPLEX, `FCmpOEQ` for FLOAT, `ICmpEQ` otherwise,
byte-unrolled for wide BIT); same-typed arrays AND-fold element pairs over
`min(nA, nB)` starting from a size-equality bit (so dynamic live-bound
mismatches read FALSE without overrunning, rules (12),(13)); same-typed
structures AND-fold member values recursively (fixed array members loop
element-wise), never padding bytes.

**Consequences.** No new ABI entries or runtime helpers — pure LLVM. Strict
static type identity means `IDENTICAL(3, 3.5)` and `IDENTICAL('abc',
'abcd')` are FALSE without emitting a comparison. Unions, nested
VARYING/dynamic shapes, and arrays of aggregates remain diagnosed gaps for
a later stage. Tests: `tests/builtins/identical.pli`,
`tests/builtins/bad_identical.pli`.

---

## ADR-192 — `LABEL` attribute (rule (21))

**Context.** TR 25.084 rule (21) gives label variables: a variable that can
hold a statement label so `GO TO` can indirect through it. The block-address
machinery already exists for direct `GO TO` (rule (64)).

**Decision.** `DCL lab LABEL;` declares a label variable holding an LLVM
block address. `ADDR(target)` yields a `LABEL` value; `lab = ADDR(target);`
stores it and `GO TO (lab)` indirects through it (src/sema.cpp,
src/irgen.cpp).

**Consequences.** No ABI change — pure compiler lowering. Test:
`tests/builtins/label_attr.pli`.

---

## ADR-193 — `ISOCHAR` built-in (IBM extension)

**Context.** IBM PL/I provides `ISOCHAR(i1, i2)`: the characters with code
points `i1..i2`. It is an extension here, not TR 25.084.

**Decision.** `Sema::typeBuiltin` (src/sema.cpp) takes two numeric arguments
and returns `CHARACTER(256)` — the maximum span for 8-bit code points.
`IRGen::emitBuiltin` (src/irgen.cpp) calls runtime `pli_isochar`
(`PLI_FN(pli_isochar, VOID, (PTR, I64, I32, I32))`), which fills
`dst[i] = (char)(lo + i)`.

**Consequences.** One runtime helper, fixed by the ABI. Tests:
`tests/builtins/isochar.pli`, `tests/builtins/bad_isochar.pli`.

---

## ADR-194 — `BOOL` built-in (rule (123), Appendix 1)

**Context.** `BOOL(b1, b2, b3)` selects `b2` when `b1` is true, else `b3` —
a pure value selection with no runtime semantics.

**Decision.** `Sema::typeBuiltin` (src/sema.cpp) requires `BIT(1)` for `b1`
and a common type for `b2`/`b3`, returning that type. `IRGen::emitBuiltin`
(src/irgen.cpp) lowers to a pure LLVM `select` (character branches select
the pointer/length pair). No ABI entries, no runtime helpers.

**Consequences.** Zero-cost conditional values for every servable type.
Tests: `tests/builtins/bool.pli`, `tests/builtins/bad_bool.pli`.

---

## ADR-196 — `UNSPEC` function + pseudo-variable (rule (123))

**Context.** `UNSPEC(x)` exposes the raw storage of `x` as a bit string;
`UNSPEC(var) = bits` writes a bit string into raw storage. Both directions
are needed (debugging, serialization) and share one definition of "storage".

**Decision.** `Sema::typeBuiltin` (src/sema.cpp) types the function result
from the operand's store size; the assignment target must be a modifiable
variable (rule (86) otherwise). `IRGen::emitBuiltin` (src/irgen.cpp)
materializes storage bytes as an `[N x i8]` array load; `IRGen::storeTo`
copies `min(srcLen, storage)` into the variable's address with the usual
blank/tail handling (runtime `pli_unspec_copy`, `runtime/rt_cond.c`).

**Consequences.** Raw views expose padding bytes — callers comparing values
must use `IDENTICAL` (ADR-199), not `UNSPEC` equality. Test:
`tests/builtins/unspec_test.pli` (round-trip incl. the pseudo-variable).

---

## ADR-198 — `CURRENTSIZE` built-in (rule (123), Appendix 1)

**Context.** `CURRENTSIZE(x)` reports the live size of `x`: the current
string length for characters, the element width otherwise. Numbered ADR-198
because ADR-199 was consumed by `IDENTICAL` (ADR-199), which landed first.

**Decision.** `Sema::typeBuiltin` (src/sema.cpp) takes one argument and
returns `FIXED BINARY(31)`. `IRGen::emitBuiltin` (src/irgen.cpp) lowers in
pure LLVM: character arguments return the live length (so `VARYING` strings
report their current length), anything else returns the type-derived byte
width. No ABI entries, no runtime helpers.

**Consequences.** Zero-cost size queries; dynamic bounds stay live because
lengths are read from the value, not the type. Tests:
`tests/builtins/currentsize.pli`, `tests/builtins/bad_currentsize.pli`.

---

## ADR-200 — `EMPTY` built-in (rule (123), Appendix 1)

**Context.** `EMPTY()` denotes the null `AREA` handle — the area equivalent
of `NULL`.

**Decision.** `Sema::typeBuiltin` (src/sema.cpp) takes no arguments and
returns `AREA`. `IRGen::emitBuiltin` (src/irgen.cpp) calls runtime
`pli_empty_area` (`PLI_FN(pli_empty_area, PTR, (VOID))`,
`runtime/rt_core.c`), which returns the null handle.

**Consequences.** One trivial runtime helper. Tests:
`tests/builtins/empty.pli`, `tests/builtins/bad_empty.pli`.

---

## ADR-201 — `PAGENO` pseudo-variable (rule (123))

**Context.** The `PAGENO(f)` function reads the current page counter of
file `f`; the assignment form `PAGENO(f) = n` sets it (e.g. after handling
a `PAGE` condition).

**Decision.** Sema (src/sema.cpp) types the target's file slot as a
modifiable variable (rule (86) otherwise) and checks the value against the
counter type. `IRGen::storeTo` (src/irgen.cpp) emits runtime
`pli_set_pageno` (`PLI_FN(pli_set_pageno, VOID, (I64, I64))`), the setter
matching the `pli_pageno` getter used by the function form.

**Consequences.** Symmetric getter/setter pair over per-file runtime state.
Tests: `tests/builtins/pageno_assign.pli`, reads in
`tests/builtins/fileopen.pli`.

---

## ADR-209 — picture `P` edit item in `PUT EDIT` (rules (53),(146)-(148))

**Context.** The `P('picstr')` format item renders the next numeric data
item through a picture string (`Z`/`9`/`V`/`.`/`+`/`-`/`S`/`X`/`A`). I/O
formatting stays in runtime C per the MLIR out-of-scope list, so this needs
no MLIR admission.

**Decision.** IRGen lowers `P` items to runtime `pli_put_edit_pic`
(`PLI_FN(pli_put_edit_pic, VOID, (I64, I64, I32, CPTR, I64))`,
`runtime/rt_edit.c`), passing value, scale, sign, and the picture string.
`GET EDIT P` stays diagnosed (Phase D1); the `PICTURE` attribute type and
the `VALID`/`EDIT` built-ins (Phase C1a/C1e) remain future work.

**Consequences.** Numeric picture output works end to end; picture-directed
input and declared picture variables are diagnosed gaps, not silent ones.
Test: `tests/builtins/picture_test.pli`.

---

## ADR-210 — `ONSOURCE` pseudo-variable (rule (123))

**Context.** The `ONSOURCE` function reads the source key of the
`SIGNAL` currently being handled; the assignment form `ONSOURCE = key`
sets it. Stray comments cited this as "ADR-202", which is the `UNION`
attribute — this ADR gives the pseudo-variable its own number and those
citations are corrected to ADR-210.

**Decision.** Sema (src/sema.cpp) gives bare `ONSOURCE` a type so it can
appear in expressions and accepts `ONSOURCE = key` with the key checked
against `FIXED BINARY(15)`. `IRGen::storeTo` (src/irgen.cpp) emits runtime
`pli_set_on_source` (`PLI_FN(pli_set_on_source, VOID, (I32))`), the setter
matching the `pli_on_source` getter.

**Consequences.** Symmetric with the function form; only meaningful inside
an `ON` handler, blank/default otherwise. Test:
`tests/builtins/onsource_assign.pli`.

---

## ADR-206 — `NULL(:ENTRY:/:FILE:/:LABEL:)` typed nulls

**Context.** `NULL()` yields the null `POINTER`, but `ENTRY` variables
(ADR-171) and `LABEL` variables (ADR-192) had no "unset" literal — every
null carried pointer type, so giving them an initial value required a live
procedure or label.

**Decision.** New `: ... :` designator syntax in enquiry call arguments: the
parser captures the raw words between the colons into an `Expr::TypeTag`
node, gated to the five enquiry built-ins (anywhere else the designator is
diagnosed, rule (123)). `NULL(:ENTRY:)` / `NULL(:LABEL:)` return `entryTy` /
`labelTy`; every one of these lowers to the same opaque null pointer, so
IRGen needs no new code beyond the typed result. `NULL(:FILE:)` is diagnosed
instead — files have no value type (rules (39),(40): `void` plus a slot
flag), so a null file value has no representation in this stage.

**Consequences.** Entry and label variables can be initialized to a typed
null; mistyped uses are caught by ordinary assignment checking. Tests:
`tests/builtins/enquiries.pli`, `tests/builtins/bad_enquiries.pli`.

---

## ADR-207 — `DECLARESIZE(:var:)` declared-size enquiry

**Context.** `CURRENTSIZE` (ADR-198) reports the *live* size of a value, but
nothing reported the *declared* (static) size — e.g. for sizing a buffer
without a live value at hand.

**Decision.** `DECLARESIZE(:var:)` resolves the single-word designator to
its symbol in the `Call` pre-pass and folds the byte count in sema
(`staticStoreBytes`: FIXED `intBits`/8, FLOAT 8, CHARACTER declared length,
BIT `ceil(n/8)`, pointer/area/offset/entry/label handles 8, TASK/EVENT 4,
COMPLEX 16, structures summed (unions take the max, ADR-202), static arrays
multiplied out). The count rides to IRGen on the call node's `ival`, which
emits a `FIXED BINARY(31)` constant. Unknown/non-variable designators are
diagnosed (123); dynamically-sized variables are diagnosed (13).

**Consequences.** Pure compile-time — no ABI entries, no runtime helpers.
Tests: `tests/builtins/enquiries.pli`, `tests/builtins/bad_enquiries.pli`.

---

## ADR-208 — `EPSILON`/`MAXVAL`/`MINVAL` float enquiries

**Context.** Code needing float limits (convergence thresholds, range
checks) tuned its literals by hand; nothing exposed the format's properties.

**Decision.** `EPSILON` / `MAXVAL` / `MINVAL` take a `:FLOAT ...:` designator
and return `FLOAT`. The designator only has to name a float type — precision
details are accepted but unrefined, because every `FLOAT` lowers to a
double. Values are the C doubles: `DBL_EPSILON`, `DBL_MAX`, and `DBL_MIN`
(`MINVAL` is the smallest positive normalized double, Fortran `TINY`),
emitted as pure LLVM constants.

**Consequences.** One set of values serves every float designator; if a
second float format ever lands, the designator text is already threaded
through for refinement. Tests: `tests/builtins/enquiries.pli`,
`tests/builtins/bad_enquiries.pli`.

---

## ADR-205 — DEFINE CONSTANT textual named constants

**Context.** Subset G has a `DEFINE CONSTANT` statement for textual
constants, but TR 25.084 has no such production. The `VALUE` attribute
(ADR-108) already implements named constants as read-only storage, so a
second implementation would duplicate the checker, the init emission, and
every write-position diagnostic.

**Decision.** `DEFINE CONSTANT name const;` declares a named constant whose
type is the literal's own expression type (integer → `FIXED DECIMAL`,
`3.14` → `FIXED DECIMAL(3,2)`, float → `FLOAT`, string → `CHAR(n)`, bit →
`BIT(n)`). Only a bare literal (optionally signed) is accepted; anything
else is diagnosed (ADR-205). The symbol rides the `VALUE` machinery
verbatim: ordinary `AUTOMATIC` storage (`STATIC` becomes a global),
initialized once from the folded literal, `isValue` set so every write
position is diagnosed by the shared checker (citing ADR-108). The statement
lowers in HIR to a `Declare` carrying the symbol, so `emitInitials` stores
the `CHAR`/`BIT` inits (`FIXED`/`FLOAT` store early in `allocaLocals` via
`localSyms`). Duplicates are diagnosed via `declare()` (9); a bare
`DEFINE CONSTANT` as an `IF` body is diagnosed (74); use inside an `ON`-unit
is diagnosed (91); file scope is diagnosed (ADR-205) since constants live
in a procedure frame, like `VALUE`.

**Consequences.** `tests/core/define_constant.pli` covers fixed, decimal,
float, character, bit, and negative constants in expressions plus use as an
array bound; `tests/core/bad_define_constant.pli` pins duplicates,
non-constant values, and reassignment. Known limits: no constant
expressions (`OTHER + 1` is diagnosed — the same limit `VALUE` has);
file-scope constants stay diagnosed.

---

## ADR-230 — Optional MLIR helper bridge architecture (P2 spike)

**Context.** ADR-002 keeps `IRGen` as the only LLVM-aware component; no
`mlir/` header may enter the parser, sema, AST, or HIR layers. ADR-158
gates production MLIR behind a measured W6 aggregate/vector admission ticket.
The P2 spike proves the integration boundary without touching PL/I semantics.

**Decision.** Add `PLIC_ENABLE_MLIR` (default `OFF`) controlling a
`src/mlir/` sub-library (`plic_mlir`). The canary dialect has one operation,
`pli.buffer_copy`, built from ODS TableGen (`src/mlir/pli_dialect.td`).
`-emit-mlir` forms a synthetic canary module, runs the conversion pipeline
(Pli -> LLVM dialect), verifies, and prints the resulting LLVM module — it
does not lower any W1-W5 PL/I operation. MLIR-disabled builds diagnose
`-emit-mlir` and `--experimental-lowering=mlir` with a clear error. The non-MLIR
build has zero MLIR headers or link dependencies.

**Integration boundary.** `src/main.cpp` calls `mlir::plic::runMlirCanary`
under `#ifdef PLIC_ENABLE_MLIR`. The canary builds and verifies an MLIR module
internally; codegen receives only a verified LLVM module (same path as the
existing `llvm::Module` pipeline). MLIR/LLVM contexts are owned by the canary
call and destroyed before return.

**Consequences.** An optional MLIR build adds ~1.3 MB to the `plic` binary
(126.8 MB -> 127.5 MB) and links against MLIR's shared `libMLIR.so`. The canary
reaches verified LLVM IR with no illegal operations or unresolved casts. Clean
configure/build time and the default-off policy preserve the non-MLIR path's
exact behavior. Production MLIR for W6 operations (P4) requires a separate
ADR-158 admission ticket and will not be enabled by this ADR.

**Rejected.** Whole-function HIR-to-MLIR lowering (would require coverage of
every HIR form and violates ADR-002); using `unrealized_conversion_cast` as the
final bridge (the conversion target must reject it); shipping MLIR enabled by
default (keeps P2 time-boxed and non-blocking for P3/P5).

---

## ADR-231 — Production MLIR lowering rejected; direct LLVM IR is the migration target (P4 outcome)

**Context.** The migration plan ended with P4 (lower migrated operations
through the MLIR `pli` dialect) once P2 proved the integration boundary
(ADR-230) and P3 delivered direct LLVM IR wave by wave (W1–W4c, W6). The
ADR-158 admission ticket gated production MLIR on a measured W6
aggregate/vector win.

**Decision.** P4 is closed without production MLIR. Direct LLVM IR built by
`IRGen` is the migration target for every wave, which upholds ADR-002 (IRGen
stays the only LLVM-aware component) with no dialect, conversion-pass, or
version-match maintenance. Concretely: W6 needed no MLIR because W1's
`assign_char` lowering (`llvm.memmove` + `llvm.memset`) already vectorizes
through LLVM's own passes, closing the ADR-158 gap; 8 math wrappers stay
runtime-only because LLVM 23 has no arm64 codegen for `atanh`/`erf`/`erfc`/
`cbrt` intrinsics and no intrinsic equivalent for the degree→radian wrappers
`sind`/`cosd`/`tand`/`atand`. MLIR stays a canary behind `PLIC_ENABLE_MLIR`
(`-emit-mlir` proves the bridge, it lowers no PL/I operation).

**Consequences.** The `--experimental-lowering=runtime` fallback and its IR
goldens remain the differential oracle; P6 runtime-body removal still waits on
its compatibility window. A future MLIR production attempt needs a new ADR
with fresh measurements against this baseline.

**Rejected.** Per-operation `pli` dialect lowering (all measured paths show
LLVM passes already recover the performance); deleting the 8 runtime-only
bodies now (they are the only implementation, P6 step 1 fails).

---

## ADR-211 — `NONPRINT` on SEQUENTIAL RECORD files (rules (112),(113))

**Context.** ADR-204 gave `NONPRINT` stream files discard semantics by
threading a fifth `nonprint` argument through `emitOpen` into
`pli_file_open`. The same commit passed the flag to
`pli_file_open_record` too, but the record callee kept its 4-argument
signature (`runtime/rt_file.c`, `runtime/pli_rt_abi.def`) — so every
`OPEN` of a RECORD file failed LLVM module verification
(`tests/corner_cases/record_io_edge.pli`, `tests/driver/record.sh`).

**Decision.** Extend the fifth `nonprint` argument to
`pli_file_open_record` (`PLI_FN(pli_file_open_record, VOID, (I64, CPTR,
I64, I64, I64))`): `nonprint=1` leaves the slot closed and flagged,
mirroring `pli_file_open`, so record output to such a file is silently
discarded. Discard (rather than diagnosing `NONPRINT` on RECORD files)
keeps one call shape in `emitOpen` and treats the print-file attribute
as meaningless-but-harmless for binary records.

**Consequences.** No sema change — `NONPRINT` was already accepted on the
`DECLARE`; only the runtime signature was missing. Tests:
`tests/corner_cases/record_io_edge.pli`, `tests/driver/record.sh`.

---

## ADR-212 — `!noalias`/`!alias.scope` on plain `AUTOMATIC` locals (P2)

**Context.** PL/I `AUTOMATIC` variables declared in a procedure are disjoint
unless the program explicitly aliases them — through `BASED` pointers
(ADR-164), `DEFINED` overlays (rules (39)/(40)), by-reference parameters, or
`CONTROLLED` generations. C pointers may always alias, so C compilers cannot
hoist or vectorize memory operations through pointers that could overlap.
PL/I's stronger locality fact is free knowledge the LLVM optimizer can exploit
for loop invariant code motion (LICM) and LoopAA-based vectorization — but
only if it is expressed as LLVM alias metadata.

**Decision.** In `allocaLocals` (`src/irgen.cpp:3135`), every plain
`AUTOMATIC` local `alloca` — non-`BASED`, non-`CONTROLLED`, non-`STATIC`,
non-`DEFINED`-overlay, non-parameter, no address taken — is tagged with a
per-function `!alias.scope` domain and `!noalias` against all sibling scopes.
The matching `annotateAlias` helper (`src/irgen.cpp:7547`) stamps
`!alias.scope={own}` + `!noalias={peers}` on the loads and stores for those
symbols. `BASED`/`CONTROLLED`/`STATIC`/`DEFINED`/parameter/temporary accesses
remain unannotated and fall back to BasicAA, which is always sound.

Litmus tests (`tests/core/alias_noalias.pli`, `tests/core/alias_defined.pli`,
`tests/core/alias_based.pli`):
- Positive: two plain `AUTOMATIC` arrays in a loop — after P2 the allocas
  carry `!noalias` and the loop vectorizes; output identical before/after.
- Negative (DEFINED): `DEFINED` overlay pair — no `!noalias`, output identical.
- Negative (BASED): `P->X(i)` store/load pair — no `!noalias`, output identical.

**Consequences.** Enables LICM hoisting and LoopAA vectorization on the hot
`matmul`/`sort`/`collatz` loops. The claim is narrow by construction: the
no-go set excludes every construct that can alias (ADR-018/047/048/140,
ADR-164/165), so the metadata is truthful, not approximate. All 21 benchmarks
pass `--checks-forced` parity (traps on, facts off — output unchanged).

---

## ADR-213 — Target-aware optimization pipeline for auto-vectorization

**Context.** At `-O2`/`-O3`, LLVM's loop vectorizer refuses to vectorize
PL/I DO-loops even when the IR is in canonical SSA form (phi induction
variable, `nsw` stepping, `!noalias` allocas, `!range` loads). Investigation
revealed that DO-control-variable allocas ARE promoted to SSA by SROA — the
control variable becomes a phi node (`lsr.iv`) in optimized IR. The real
blocker is that `optimizeModule` (`src/codegen.cpp:48`) builds the
`PassBuilder` without passing the `TargetMachine`, so
`buildPerModuleDefaultPipeline` uses the default `TargetIRAnalysis` — a
generic target that reports zero vector registers and no SIMD support. LLVM's
loop vectorizer consults this TTI and silently skips every loop.

Evidence: `opt -passes='default<O3>'` on the *same* plic-generated IR
vectorizes the DO-loop (4-wide SIMD on arm64). Plic's own `optimizeModule`
at the same `O3` level does not — the only difference is the missing
`TargetMachine*` in the `PassBuilder` constructor.

**Decision.** Pass the `TargetMachine` to the `PassBuilder` constructor so it
registers the target-specific `TargetIRAnalysis` (NEON on arm64, SSE/AVX on
x86). Change `optimizeModule` signature to accept `llvm::TargetMachine&` and
forward it as `PB.getTM()` (or `TM->getTMTargetIRAnalysis()`). All call sites
in `src/main.cpp` already hold a live `TargetMachine` before calling
`optimizeModule`.

**Consequences.** `-O2`/`-O3` loops that were scalar-only (e.g. `A(i) = A(i) + i`
over a 1000-element array) now vectorize to 4-wide SIMD, matching clang's
codegen. The `--march=native` flag already passes the host CPU to
`createTargetMachine`, so the vector features are correct on the build host.
`--checks-forced` parity is unaffected: vectorization is a code-quality gain,
not a semantic change. `tests/ir/do_ssa.pli` pins a vectorized phi induction
variable at `-O3`.

**Rejected.** Manually emitting phi nodes in `emitDoIter` (complex, error-prone,
duplicates what SROA already achieves); adding a separate `-passes=loop-vectorize`
invocation after the default pipeline (the vectorizer needs TTI registered in
the analysis manager, which `buildPerModuleDefaultPipeline` sets up only once).

---

## ADR-214 — One-slot CONTROLLED generation freelist

Rules (87)–(90): per-iteration `ALLOCATE`/`FREE` of the same size paid a
full `malloc`/`free` plus generation bookkeeping every trip. The
`controlled_stack` benchmark (1M push-fill-sum-pop cycles of 400 bytes) ran
1.76x behind its C baseline at `-O3`.

Evidence: per-outer-iteration call inventory vs C (`malloc` + `free` + 100
stores) is `pli_ctl_alloc` (table scan + grow check + `malloc` + 3
bookkeeping stores) + 2 hoisted `pli_ctl_addr`/`pli_ctl_len` reads + one
`pli_ctl_addr` for the post-loop read + `pli_ctl_free` (scan + 2 frees +
store). All runtime bodies stay `NoInline` (the dead-strip driver test
relies on it), so none of this folds at the call site.

**Decision.** Recycle the last freed 1-D generation buffer for the same
key and size inside `rt_storage.c` (no ABI change — signatures and
`pli_rt_abi.def` untouched). `pli_ctl_free` stashes the popped buffer in a
one-slot cache instead of freeing it; `pli_ctl_alloc` reuses the slot on a
same-key/same-size hit. Mismatch evicts first, so peak retention is one
buffer (reclaimed by the OS at exit; no cross-file fini hook, keeping the
diff to one file). N-D generations bypass the cache: anything with a
nonzero rank (including 1-D generations that later gained extents via
`pli_ctl_set_dim`) frees normally. `ALLOCATE(*)` reuse stays coherent
without consulting the cache: it reads the live top generation through
`pli_ctl_addr`/`pli_ctl_len`, which the cache can never alias (every
stashed buffer came from a popped slot). Threading matches the existing
table (process-global, not TLS). `tests/core/controlled_reuse.pli` pins
the semantics: same-size churn, size-change evict, LIFO depth restore,
cross-key separation, and the N-D `(*,*)` path.

**Consequences.** Same-shape LIFO churn becomes a pointer handoff: no
`malloc`/`free` on the hot path. Contents stay undefined per the language
(the test always writes before reading), and live generations can never
alias the slot. `pli_ctl_ensure` inherits the benefit via `pli_ctl_alloc`.

**Rejected.** A multi-slot or per-key cache (unbounded retention, more
bookkeeping than the one buffer it saves); teaching IRGen to elide the
pair (needs escape/provenance analysis across calls — the runtime owns the
table, so a local cache is the KISS fix); a `_Thread_local` slot (the
table it mirrors is already process-global — matching existing practice
instead of fixing threading here).



---

## ADR-215 — By-value passing for read-only scalar internal parameters

Rules (4),(34),(38): every internal parameter rode by reference (ptr), so
even a bounded self-recursion like `factorial` kept 33M runtime calls at
`-O2` while C folded the same shape to constants (2.97x). Marking the
recursive procedure `AlwaysInline` changed nothing (Exp1: 2.95x) — the -O2
inliner will not inline recursion through a pointer indirection. Passing
the same parameter as an `i32` value folds the whole nest at `-O2` (Exp2:
1.03x, in-tree: 1.04x).

**Decision.** `computeByValueParams` decides every internal parameter's
convention once per program, before `declareProc`. A parameter rides by
value when the procedure is internal, single-entry, unnamed,
never address-taken as an ENTRY value (ADR-171 uses the all-pointer
convention), never called asynchronously (rule (79) packs addresses), and
the `inlineProcs` gate holds (checks off); and when the parameter is a
plain FIXED/FLOAT/POINTER scalar (mirroring `marshalArg`) that no body in
its lexical subtree stores through or exposes the address of. The subtree
walk covers assignment targets (including SUBSTR/EXPONENT/UNSPEC
pseudo-variable targets and `ALLOCATE .. SET`), direct call arguments,
`ADDR`/`BYADDR`/`OMITTED`/`PRESENT`, DO control variables, GET items, and
nested-procedure bodies (static-link reads stay sound — only writes
disqualify). Multi-entry procedures, OPTIONAL parameters, DEFINED-overlay
bases, and any uncertainty keep by reference, which is always sound. The
callee materializes a frame cell for the value, so static links, nested
`argAddr` calls, and alias metadata keep working unchanged; call sites
marshal through the existing `marshalArg` path. `tests/ir/byval_param.pli`
pins `FACT(i32` vs `BUMP(ptr`; `tests/core/byval_semantics.pli` pins the
preserved semantics (visible stores, nested capture, mixed conventions,
OPTIONAL omission).

**Consequences.** Bounded recursion with constant arguments now folds at
`-O2` exactly like C (unroll + CGSCC inline/propagation cascade, unlocked
by the SSA argument). Non-inlined calls keep one store/load pair that SROA
removes after inlining; `--checks-forced` builds keep by reference via the
shared gate, so forced-checks parity is unaffected.

**Rejected.** Extending `AlwaysInline` to recursive procedures (measured
no-op — the inliner still refuses); a whole-program "all scalars by
value" switch (breaks ENTRY-variable and async conventions, needs the
eligibility proof anyway); forwarding-argument refinement for wrapper
procs (`g(x) { return f(x); }` stays by reference — documented future
work, unneeded for the measured gap).

---

## ADR-216 — Variable-tail in-place self-append for VARYING strings

Rule (119): `result = result || temp` in a loop paid a fresh `pli_alloc`
plus two full-buffer copies and a capacity-sized blank-pad per trip —
O(n²) traffic that left `string_ops` at 7.33x behind C's `strcat` loop.
The P4 `emitSelfAppend` peephole only fired for literal tails, so any
variable tail fell through to the generic temp-buffer path.

**Decision.** Extend `emitSelfAppend` to variable tails. A tail leaf is
safe when it is a string literal (as before) or a `VarRef` to disjoint
storage: a same-frame AUTOMATIC local (its frame alloca cannot overlap
the target), or a by-value parameter (a private stable cell, ADR-215).
By-reference parameters could alias the target through the caller, and
BASED/CONTROLLED/STATIC/DEFINED cells carry no disjointness guarantee,
so all of those keep the generic path. Self-concatenation (`X = X || X`)
is safe: reads always span `[0, old)` while writes land at `[old, ...)`.
Each leaf appends past the live length with the same
`min(cap, total)` truncation the generic path computes, then stores the
new length; the blank-pad stays skipped by the existing growth-only
argument. `tests/ir/self_append_var.pli` pins the shape (no `pli_alloc`
in the procedure); `tests/core/self_append.pli` pins the semantics
(values, truncation, self-concat, loop growth).

**Consequences.** Same-shape string churn drops from O(n²) to O(n):
`string_ops` goes 7.33x → 0.18x (C still rescans with `strcat`; we copy
only the new tail). The generic concat path is untouched, so every other
shape behaves exactly as before.

**Rejected.** Direct concat emission for `T = A || B...` (head ≠ target):
unneeded once the hot append reaches 0.18x — the remaining temp churn is
~3ms and shrinking it further is not worth a second lowering. Blank-pad
elimination on the generic path: the hot path no longer pads, so the
proof burden buys nothing measurable. Freeing the generic temp buffer:
it would fix the RSS leak (unfreed temp per concat-assign) but not the
traffic; recorded as a separate issue, not attempted here.

---

## ADR-217 — Free the generic concat temp buffer at assignment

Rule (119): the generic concat lowering evaluates into a fresh `pli_alloc`
buffer, and every assignment path copied it into the target and dropped
the pointer — one leaked buffer per evaluation. At `-O2` LLVM usually
removes the dead pair itself, but at `-O0` 500000 `r = a || b` trips
grow RSS to ~109MB (measured). Relying on the optimizer to take out the
garbage is not a memory policy.

**Decision.** `freeConcatTemp` frees the buffer after the consuming store
at every assignment shape that can receive a concat RHS: plain and
multi-target assignment, SUBSTR-target, array-element (including member
and iSUB paths), and member/locator-target assignment. The predicate is
the HIR shape (top node `Binary`/`Concat`, which the lowering always
materializes fresh with no aliases), so any other RHS is a no-op; each
temp is freed exactly once, after its last read.
`tests/ir/concat_free.pli` pins the shape (`pli_alloc` paired with
`pli_free`).

**Consequences.** `-O0` RSS for the 500K-assign loop drops ~109MB → ~1MB
with identical output; `-O2` timings are unchanged (`string_ops` 0.16x,
`proc_calls` 1.02x — the pair folds as before). One-shot consumers
(`PUT`/`CALL`/`RETURN`/compare temps) still leak their bounded buffer;
they execute once per statement rather than per loop trip, so they stay
as found.

**Rejected.** Ownership tracking on `Val` (every consumer would need the
same check — more sites for identical coverage); freeing one-shot temps
(unmeasured, adds call noise where the optimizer currently folds
cleanly).

---

## ADR-218 — Rebrand the toolchain from `plic` to `pli`

The working title `plic` (PL/I compiler) collided with nothing but read
as a typo of the language name everywhere it appeared: the binary, the
`PLIC_*` macros and env vars, the `plic::` namespace, and hundreds of
doc and test references. The shorter name matches the `.pli` extension
and the `pli_*` runtime symbols, so the whole toolchain now reads as one
thing.

**Decision.** Rename everything word-boundary `plic` to `pli`: the
`add_executable` target, help text and `pli:` diagnostics, the
`PLI_VERSION`/`PLI_ENABLE_MLIR`/etc. macros, the `PLI_SYSPARM`,
`PLI_INCLUDE_PATH` and `PLI_LIB_PATH` env vars, the `pli::` and
`mlir::pli` namespaces, `share/pli/include`, the `PLI` test-harness var,
and all doc/test/CI references including the `Copyright ... pli:` file
headers. The runtime archive moves from `libpli.a`/`pli.lib` to
`libpli_runtime.a`/`pli_runtime.lib` (target `pli_runtime`) so the new
`pli`/`pli.exe` binary shares no stem with it; `runtime.bc` keeps its
name. The old names are gone with no compatibility shim. History in this
file keeps its original wording (ADRs are immutable).

**Consequences.** Fresh `build/cmake` configure required (stale
`PLIC_*` cache entries); `pli version` plus the full `ctest` suite pass
after the rename. `rg -w plic` is empty outside this file's history.
Driver fallbacks move to the canonical `./build/cmake/pli` path.

---

## ADR-219 — Source-line attribution through `%include`

**Context.** `%INCLUDE` is expanded in place into one flattened source string
(ADR-071) before lexing, so the lexer counts a single linear `line_`. `Diags`
held only the root filename and echoed the flattened source by flat line
(`src/diag.cpp`), so a diagnostic inside an included file was reported against the
root file at a shifted line, and diagnostics after an include were shifted
forward by every line the include contributed. `loc.line`/`loc.col` are consumed
only by `Diags::emit`; `LINENO(x)` is the runtime I/O line counter (out of
scope).

**Decision.** The preprocessor records, per output newline, the canonical file
path and 1-based line within that file (`lineMap_`, `src/preprocessor.{h,cpp}`) plus
each file's verbatim text (`fileSrc_`). `Diags::emit` (`src/diag.cpp`) translates
a flat `loc.line` back to the real `FileLoc` and echoes that file's cited line,
keeping the root file's original spelling. `SourceLoc` stays `{line, col}` (flat)
and the lexer/parser/sema/IRGen are untouched. The mapping is exact: the lexer
input is exactly the preprocessor `output`, and both count newlines 1:1; columns
are already correct because included text begins at column 1 of its first output
line and root text is copied verbatim. The directive-newline preservation loop
was restructured to advance `line`/`col` in lockstep with recording, so multi-line
directives map each line to its real source line.

**Consequences.** `bad_pp_inc_line.pli` (`.check` FileCheck) pins an in-include
error to `pp_line.inc:3:` and a post-include root error to
`bad_pp_inc_line.pli:5:` (not the flattened `:8:`). Non-include diagnostics are
unchanged (flat line == root file-local line, root path matches `rootCanon_`).
No golden `.out` pinned diagnostic wording (none existed), so zero churn outside
include cases.

---

## ADR-220 — Buffered stdout in `rt_put_raw` (io_throughput fix)

`io_throughput.pli` performed 7 tiny `fwrite` calls per loop iteration (newline,
3 formatters each with a separator + data, plus the final line), so 200 K
iterations produced ~1.4 M single-byte-to-10-byte `fwrite` calls. At `-O2` this
left the benchmark at 1.53× behind the C baseline's one `printf` per line.

**Decision.** Add an 8 KiB slab buffer to `rt_put_raw` (`runtime/rt_stream.c`):
stdout writes accumulate in the slab via `pli_memcpy` and drain with a single
`fwrite` per fill; the buffer is flushed at `pli_rt_fini` (before the trailing
newline `fputc`, so ordering is preserved), at `pli_put_select` (before routing
to a named FILE, so `FILE(f)` output does not interleave ahead of buffered
stdout), and when the slab cannot contain the incoming write. The STRING sink,
named-file, and NONPRINT-discard paths are unchanged — they bypass the slab and
call through `rt_put_raw`'s existing branches directly. `rt_flush_stdout` is
declared in `pli_rt_state.h` so `rt_core.c` and `rt_file.c` can call it.

**Consequences.** `io_throughput` at `-O2` drops from 1.53× → 0.83× (now faster
than C, which still pays `printf` format-parse overhead per call). All 589
tests pass; `--checks-forced` parity is exact across every target benchmark;
the `-O2` geomean improves as a direct result.

---

## ADR-221 — Runtime portability layer (`pli_rt_port.h`)

**Context.** The runtime (`runtime/rt_*.c`) carried platform conditionals at
every call site: `popen`/`pclose` plus the `WIFEXITED`/`WEXITSTATUS` dance in
`rt_core.c`, `localtime_r`/`localtime_s` (3 sites) in `rt_string.c`, bare
`malloc`/`free`/`calloc`/`realloc` in `rt_storage.c`, and raw
`fopen`/`fclose`/`fread`/`fwrite`/`getc`/`getchar`/`fputc`/`fflush`/`fprintf`
in `rt_stream.c`/`rt_file.c`/`rt_cond.c`, with a per-function `#ifdef _WIN32`
in every body of `sync/pli_thread.h`. New runtime code had to remember both
branches, and the single-bitcode-blob embedding model (all `.c` files compile
to one `pli_runtime.bc` per target triple) rewards one branching point, since
`-target <triple>` predefines `_WIN32` for Windows targets and each `.bc`
inlines the correct branch. This completes the runtime-reduction plan's
remaining phases: 5 (allocation), 7 (time), 8 (process I/O), 9 (FILE I/O).

**Decision.** New header `runtime/pli_rt_port.h`, in the spirit of the
`pli_rt_state.h` libc ports (Phases 1 & 4): `static inline` wrappers
(`pli_malloc`, `pli_calloc`, `pli_realloc`, `pli_popen`, `pli_pclose`,
`pli_localtime`, `pli_fopen`, `pli_fclose`, `pli_fread`, `pli_fwrite`,
`pli_fgetc`, `pli_getchar`, `pli_fputc`, `pli_fflush`, `pli_ferror`,
`pli_fprintf`), each with one platform branch at its definition site. Every
`rt_*.c` reaches it transitively via `pli_rt.h`/`pli_rt_state.h` and includes
no system header of its own. `sync/pli_thread.h` keeps its `static inline` /
no-link-time-footprint property but collapses the per-function `#ifdef`s into
a single `#if`/`#else` block (Windows section, POSIX section, then shared
platform-independent wrappers). `pli_fopen` is a single forward — record
files already pass `"rb"`/`"wb"` and stream files `"r"`/`"w"`, so mode choice
stays with the callers. `pli_fprintf` forwards via `vfprintf` (no
`__builtin_va_list` ABI exposure in bitcode). `pli_pclose` maps `pclose`'s
`-1` through before touching `WIFEXITED`.

**Consequences.** Zero `#ifdef` in any `rt_*.c` outside the port header (the
only remaining `#if`s are the `PLI_LLVM_VERSION` fallback in `rt_core.c` and
the musl float-model guards in `rt_mathport.c`, neither platform-specific);
`_WIN32` appears exactly once in `pli_thread.h`. The two sanctioned raw calls
are the wrapper bodies themselves: `exit()` in `pli_exit` (`rt_core.c`) and
`free()` in `pli_free` (`rt_storage.c`) — self-wrapping either would recurse.
No CMake change: `runtime/` was already on the bitcode include path. Full
suite green; the Windows branches are byte-identical to the previously inline
code, syntax-checked against stub headers since no Windows SDK is present
locally (CI covers clang-cl).

**Rejected.** A `pli_exit_proc` wrapper duplicating `pli_exit` (one exit path
is enough); a `pli_free` in the port header (collides with the ABI's
`pli_free(char *)` for `FREE`, rule (90) — the ABI function is the single
free wrapper); split `pli_thread_win32.c`/`pli_thread_posix.c` backends
(out-of-line symbols would break the single-bitcode-blob embedding);
`windows.h`/`unistd.h` in the port header (nothing there needs them —
`Sleep`/`nanosleep` live in `pli_thread.h` — and `windows.h` risks macro
pollution in every TU).

---

## ADR-222 — Split runtime: portable blob plus swappable platform TU

**Context.** ADR-221 centralised every platform branch behind `pli_rt_port.h`,
but the seam was `static inline`: header-baked, un-overridable, and identical
in every TU. A custom runtime (freestanding target, alternate libc, or a
platform without `popen`/threads such as wasm) still meant reimplementing the
whole ~7,200-line runtime, even though only ~350 lines of it touch the host.
Meanwhile the driver already had whole-blob override (`--runtime-bc`), which
is the wrong granularity: it forces the author to re-supply the portable
half too.

**Decision.** Split the seam into real symbols. New contract header
`runtime/pli_rt_plat.h` declares everything the portable TUs import from the
host: 19 `pli_plat_*` functions (allocation, FILE I/O, `popen`/`pclose`,
`localtime`, exit/abort raw ends) plus the 13-function threading backend
(same names as before, now out-of-line). New `runtime/rt_plat_default.c`
implements them against host libc/pthreads (or Win32); `pli_rt_port.h` and
`sync/pli_thread.h` are deleted. CMake builds two blobs per triple —
`pli_runtime.bc` (portable, unchanged name) and `pli_rtplat.bc` — both
embedded via `gen_embed.py` (gained an `array_base` argument, ordered before
the suffix so CMake's empty-arg dropping can never shift the stem). New
driver flag `--rt-platform <file>` merges a custom platform TU instead of
the default; the portable blob always comes from the embedded bundle — the
old whole-blob `--runtime-bc` override is removed in the same change, leaving
`--rt-platform` the single substitution point.
`loadPlatformModule` / `isPlatformSeamSymbol` / `checkPlatformSeamComplete`
(`src/codegen.{h,cpp}`, reused by IRGen) triple-check the file and name every
still-undefined seam symbol instead of failing at the native link. Layering
rule, verified with `llvm-nm`: portable defines zero seam symbols, platform
references zero portable symbols — calls go strictly down. `pli_alloc` /
`pli_free` / `pli_exit` / `pli_abort` stay portable ABI entry points; only
their raw ends (`pli_plat_free`, `pli_plat_exit`, `pli_plat_abort`) are seam.
`time()` stays a direct call (branch-free standard C, no seam needed).
`tests/driver/rt_platform.sh` pins the contract: identical output under the
default and a custom platform, a marker function proving the custom TU runs,
the archive path, by-name rejection of an incomplete platform, the flag
conflict, and the missing-file error.

**Consequences.** Custom platforms implement 32 documented symbols instead of
the full runtime; the default path is behavior-identical (full suite green,
including the new test). The extra call layer on per-character I/O paths
costs nothing measurable: `io_throughput` at `-O2` is 0.84x vs the 0.83x
ADR-220 baseline (second run; a first run read 0.94x inside the run's own
±10% min/max spread — machine noise, bulk `fwrite` dominates). Platform
functions deliberately skip the portable blob's `NoInline` stamp so they stay
inlinable into portable callers, as when they were header-inline. Cross
targets without `PLI_CROSS_BITCODE` keep the existing host-blob fallback,
now for both blobs.

**Rejected.** `--rt-port-header` source redirect (needs runtime sources plus
a clang invocation at user-compile time — far more moving parts than linking
a second blob); weak-symbol overrides (COFF `/alternatename` fragility, and
half-overrides would fail silently where whole-blob swap names the missing
symbol); moving `pli_alloc`/`pli_free`/`pli_exit`/`pli_abort` into the
platform TU (would make platform code call back up into portable helpers —
the seam stays strictly one-directional); `NoInline` on platform functions
(would forbid the inlining the old header-inline world had for free).
---

## ADR-223 — Combined on-top condition dispatch (T2b/T4)

**Context.** `emitCondTrap` (all computational-condition traps: ZERODIVIDE,
SIZE, SUBSCRIPTRANGE, CONVERSION) called `pli_on_top_cond` and `pli_on_top_ctx`
as two separate `noinline` runtime calls, each a linear scan of the
thread-local handler stack in `rt_cond.c`. `emitSignal` made the same two-scan
pattern with `pli_on_top_fn` + `pli_on_top_ctx`. At a 1% fault rate the double
scan is the dominant cost of the faulting path.

**Decision.** Add two ABI entries that each perform the scan once and return
both the handler id (or address) and the capture context:

- `pli_on_top_pair(key, ctx_out) -> id` — replaces `pli_on_top_cond` +
  `pli_on_top_ctx` in `emitCondTrap` (irgen.cpp).
- `pli_on_top_fn_pair(key, ctx_out) -> fn` — replaces `pli_on_top_fn` +
  `pli_on_top_ctx` in `emitSignal` (irgen.cpp:4754).

Both use an out-pointer (`char *ctx_out`, LLVM `ptr`) for the capture context
rather than a `{i64, ptr}` struct return. This sidesteps the Windows x86_64
MSVC ABI mismatch where clang lowers a by-value `{i64, ptr}` struct return
through a hidden `sret` pointer that disagrees with the runtime body's C
return convention — the same portability discipline documented in ADR-032 for
>18-digit `FIXED DECIMAL` (lo, hi) halves.

`emitCondTrap`/`emitSignal` emit a stack `alloca` for `ctx_out` once, call the
pair function, then `load` the out-pointer — one call replaces two.

Both pair functions are `alwaysInline` in `kRuntimeAttrs()` (T2a sets the
precedent for the individual readers). The pre-existing `pli_on_top_cond`,
`pli_on_top_ctx`, and `pli_on_top_fn` symbols remain in the ABI and runtime
unchanged — they are simply no longer emitted by the compiler. `pli_on_top_pair`
and `pli_on_top_fn_pair` are self-contained (no internal `rt_pli_on_*`
helpers) and defined directly in `runtime/rt_cond.c`.

**Consequences.** Halves the per-fault stack walks on both the computational
trap path (`emitCondTrap`) and the SIGNAL dispatch path (`emitSignal`). With
T2a inlining the scan into the trap block at `-O2`/`-O3`, the entire dispatch
collapses to a single inlined loop.

**Root-cause note (post-hoc).** The `alwaysinline` attributes on the pair
functions were initially observed NOT to fire during in-process optimization
(`buildPerModuleDefaultPipeline(O3)` in codegen.cpp). Investigation found the
runtime bitcode carries a `tune-cpu` attribute (stamped by the macOS clang that
built it for `apple-m1`); LLVM's inliner refuses to honor `alwaysinline` when
the function's `tune-cpu` differs from the link-time target. The `tune-cpu`
attribute is now stripped in all three runtime link paths
(`IRGen::linkRuntimeBitcode`, `Codegen::linkEmbeddedLibPLI`,
`Codegen::emitRuntimeObject`), restoring inlining at -O2 and -O3. The
`RtMemArgReadWrite` memory attribute (vs `RtMemReadonly`) was also required:
the pair functions write to their out-pointer argument, and the optimizer
previously eliminated the `load` from the caller's `alloca` because it believed
nothing could write to that memory.

---

## ADR-224 — Hermetic static toolchain: LLVM built once from source, stashed, never rebuilt

**Context.** Release tarballs must run where LLVM is not installed. The
`bundle_standalone.sh` approach (ship `libLLVM`/`liblld`/`libz3`/`libzstd`
next to `pli` with rewritten rpaths) works but is fragile: Homebrew ships
`lld` and `z3` shared-only, so a single static binary is unbuildable from
packages, and every user compile additionally shells out to an external
`clang` (`main.cpp`: backend fallback, link fallback, and the `-print-*`
queries feeding the in-process lld link) whose path was baked in absolute at
build time (`PLI_CLANG`).

**Decision.** Build the toolchain once per platform from source
(`scripts/build_llvm_static.sh`: zlib + zstd + LLVM/clang/lld 23.1.3, static
archives only, targets `X86;AArch64`, `LLVM_ENABLE_Z3_SOLVER=OFF`,
`LLVM_ENABLE_LIBXML2=OFF`) and stash the install prefix as a tarball on a
versioned `llvm-deps` release. Normal CI and dev machines fetch the pinned,
checksummed tarball (`scripts/fetch_llvm_static.sh` +
`scripts/llvm_static.pins`) and configure with
`-DPLI_LLVM_STATIC_PREFIX=<prefix>`; a source build happens only when a pin
is bumped (`.github/workflows/llvm-deps.yml`, `workflow_dispatch`). `z3` and
`libxml2` are compiled out rather than built: `src/` has zero references to
either (both rode in transitively via `libLLVM.so`), LLVM uses z3 only for
opt-in SMT analyses, and Windows manifest merging was already covered by
in-tree stubs (`runtime/libxml2_stubs.c`). System libc/libm stay dynamic
(macOS forbids static libc; glibc `-static` breaks NSS). The shipped `clang`
is resolved exe-relative (`main.cpp:defaultClangPath`), falling back to the
baked path and PATH; `--clang` still overrides everything.

**Consequences.** Release tarballs become `pli` + `clang` with no `lib/` dir;
`bundle_standalone.sh --assert-static` gates it in CI and in
`tests/driver/bundle_standalone.sh`. The distro-LLVM path stays the default
for fast local iteration. Cold toolchain builds (0.5–2 h by platform) happen
once per LLVM version; per-PR cost is a minutes-long download.

**Rejected.** Fully static libc (platform-hostile, breaks DNS); building z3
and libxml2 from source to keep them enabled (cost for features pli never
calls); `actions/cache` as the stash (10 GB cap, LRU eviction — fine as a
speed layer, not the store of record); all-targets source build (2–3× build
time for triples pli has no runtime bitcode for).

---

## ADR-225 — Zero-subprocess driver: in-process codegen, link, LTO, and PGO

**Context.** ADR-224 made releases `pli` + a shipped `clang`, but every user
compile still shelled out: the backend fallback (`clang -c`), the link
fallback, and — on the primary in-process path — `clang -print-file-name=`,
`-print-search-dirs`, `-print-sysroot` to locate the host CRT, plus
`--flto`/`--fprofile-*` forcing the whole clang pipeline. A shipped clang is
a second toolchain to keep version-locked with the linked LLVM (IR syntax
drift otherwise), and `-print-*` answers go stale the moment the user moves
the binary. Zig proves the end state: one file, everything in-process.

**Decision.** Delete every subprocess from the driver; `PLI_HAVE_LLD` is a
hard configure requirement (not a gate with a fallback):
- Host CRT discovery moves to `src/hostcrt.cpp`: per-arch recipe tables
  probing stable distro locations (Debian-multiarch, Fedora `/usr/lib64`,
  Arch `/usr/lib`), first-hit-wins, `$PLI_SYSROOT` redirect, and a
  name-the-package diagnostic (`build-essential`) when CRT objects are
  missing. Mach-O/COFF probe nothing (SDK libs / MSVC `LIB` env).
- `--flto=thin|full` emits LTO bitcode in-process (`emitLTOObject`: the real
  LTO pre-link pipeline + embedded module summary, exactly what clang
  writes) and in-process lld runs its built-in LTO at link. A summary-less
  ThinLTO stamp mislinks — learned the hard way, hence the pre-link run.
- `--fprofile-generate/--fprofile-use=` ride `PassBuilder::PGOOptions`
  (`src/pgo.cpp`): raw `.profraw` accepted directly (no `llvm-profdata`
  merge step), the profile runtime links as a data file (exe-relative →
  `$PLI_TOOLCHAIN_PREFIX` → baked build prefix), and use-mode validates
  `pli;`-prefixed user-function records against the module (runtime-overlap
  excluded via the embedded blob's symbol set) so stale profiles fail loudly
  instead of silently optimizing nothing.
- PGO+LTO combined is rejected (needs link-time PGO — out of scope).
- `--clang` stays parsed but undocumented and uninvoked (hidden escape
  hatch); `xcrun --show-sdk-path` stays on macOS until vendored SDK stubs
  (Phase 4) — Apple tooling, not clang.

**Consequences.** Release tarballs are just `pli` (Unix) / `pli.exe` + two
tiny `clang_rt.*.lib` data files (Windows: builtins + profile runtime, copied
from our own toolchain — no clang binary). `tests/driver/hostcrt.sh` shadows
`clang` with a failing stub to prove independence; `flto.sh`/`pgo.sh` assert
no clang in any `-v` transcript.

**Known limits.** In-process LTO executes LLVM passes inside lld and needs a
single LLVM instance: mixed static-archive + `libLLVM.so` dev builds (brew)
crash there, so `flto.sh` gates its link half on `--assert-static` — green on
pure-static builds, SKIP elsewhere. `--debug` is `-O0` without DWARF (no
debug info is emitted yet). `--triple` for non-host triples diagnoses
(host-only CRT recipes; use `-c`).

**Rejected.** Keeping the clang fallbacks "just in case" (every fallback is a
second behavior to test and a stale-toolchain hazard); fully static libc
(ADR-224, unchanged); vendoring the macOS SDK now (license + drift — phased).

---

## ADR-226 — Vendored macOS SDK stubs: link with no Xcode

**Context.** ADR-225 left one subprocess standing: `xcrun --show-sdk-path`
for the Mach-O `-syslibroot`. Apple forbids redistributing the SDK, but only
lld's symbol names are needed at link time (no headers — pli emits its own
IR; no libraries — dyld loads the host's real libSystem at runtime).

**Decision.** Hand-write minimal `.tbd` stubs (`platform/darwin-sdk/`,
mirroring the SDK layout): `libSystem.tbd` exporting the union of undefined
symbols over the embedded runtime's objects plus compiler-builtin spillover
(43 symbols: stdio, malloc, pthread, strings, stack protector, `__udivti3`,
`__tlv_bootstrap`), and a defensive `libm.tbd`. The driver prefers
`<exeDir>/sdk` and falls back to `xcrun` otherwise — including all dev
builds, which keep working exactly as before. (ADR-227 later embeds the
stubs in the binary for the one-file goal; the exe-relative dir stays as a
dev override and `tests/driver/vendor_sysroot.sh` absorbs `sdk_stubs.sh`.)

**Consequences.** macOS releases need no Xcode CLT for user compiles. A user
program referencing a symbol outside the stub fails at link with lld's
`undefined symbol` naming it — the stub then grows by one line. The stub
must stay a subset of the real export list (superset links would fail at
runtime on the host instead).

**Rejected.** Copying Apple's `.tbd` files (redistribution restriction —
hence hand-written); covering iOS/simulator targets (host-only recipes).
(Embedding the stubs was deferred here and done in ADR-227.)

---

## ADR-227 — Embedded sysroots: one file, link with nothing except the OS

**Context.** ADR-225/226 left user links host-dependent everywhere but macOS:
Linux needs build-essential CRT objects (`Scrt1.o`, `crti.o`,
`crtbeginS.o`, …) probed from the filesystem (`src/hostcrt.cpp`), Windows
needs MSVC system libs (`kernel32.lib`, `ucrt.lib`, …) via `LIB`
(`src/target.cpp`). Zig proves the end state: the compiler ships its own
CRT + libc and links in-process, so the machine that *runs* `pli` needs no
C toolchain — only the OS. The distribution goal is one file: release
archives hold only `pli`/`pli.exe` — no sidecar dirs. (Side finding: the
host ELF recipe never searches GCC's libdir, so a stock-Ubuntu PIE link
already fails on `crtbeginS.o`; the embedded path below fixes the default
case. `-shared` stays host-routed.)

**Decision.** Vendor three minimal sysroots under `platform/` as embed
sources (provenance in `platform/README.md`) and compile them into the
binary (`scripts/gen_sysroot_embed.py`, one TU per file — the same
mechanism as the runtime bitcode, no binutils needed on any host):
- Linux `musl` (MIT): musl static sysroot — `crt1.o`, `crti.o`, `crtn.o`,
  `libc.a`, empty `libm.a`/`libpthread.a`/`libdl.a`/`librt.a` stubs (so user
  `-l` flags resolve), plus `libpli_builtins-<arch>.a` (compiler-rt 128-bit
  helpers musl omits, renamed so the hostcrt clang-shadow check never trips
  on the filename). The driver links `-static` (no interpreter, no host
  libdirs, no `-lgcc`, no `-lm`/`-lc`): the binary needs only the kernel.
- Windows `mingw` (public domain/Zope + GCC Runtime Exception for
  `libgcc.a`): mingw-w64 `crt2.o`, `crtbegin.o`/`crtend.o`, `fltused.o`
  (one-word `int _fltused` stub for the MSVC-ABI marker clang emits),
  `chkstk.o` (a `jmp ___chkstk_ms` thunk for the GNU-named stack probe of
  dynamic-`alloca` frames), `libgcc.a` (covers `__udivti3`/`___chkstk_ms`,
  so no compiler-rt builtins ride), and import libs `libkernel32.a`,
  `libmsvcrt.a`, `libmingw32.a`, `libmingwex.a`, `libmoldname.a`,
  `libucrt.a`, `libadvapi32.a`, `libshell32.a`, `libuser32.a`. The driver
  links via lld's MinGW driver (`lld::mingw::link`, new
  `linkMinGWExecutable` in `src/codegen.cpp` — the COFF driver rejects
  mingw objects' GNU-isms like `.refptr.__image_base__`) with the
  `mingw-gcc` recipe order. Runtime needs only OS DLLs.
- macOS `sdk` (ADR-226's stubs, now embedded): `usr/lib/libm.tbd`,
  `usr/lib/libSystem.tbd`, passed as the `-syslibroot`.
At link time the driver materializes the embedded set to a temp dir
(`materializeEmbeddedSysroot` in `src/hostcrt.{h,cpp}`, removed after the
link) and routes there with `-v` naming the source; an exe-relative
`musl/`/`mingw/`/`sdk/` dir next to the binary is a dev override (iterate
without rebuilding) and wins when complete. The host recipe is skipped
entirely on vendored paths — even a bogus `$PLI_SYSROOT` cannot break the
link. `tests/driver/vendor_sysroot.sh` proves it in two phases — binary
staged ALONE (embedded path) and with override dirs — host CRT hidden
(Linux) / `LIB` scrubbed (Windows) / no Apple SDK leak (macOS), static
output (Linux), no MSVC input (Windows); it absorbs `sdk_stubs.sh`, which
is deleted. `lldMinGW` joins the hard-required lld libs in `CMakeLists.txt`
(found in both the prebuilt and distro LLVM 23).

**Consequences.** Release tarballs are one file: `pli` (Linux/macOS),
`pli.exe` (Windows) — the binary grows ~3 MB (Linux), ~12 MB (Windows),
~8 KB (macOS); `pli version` reports the embedded sysroot bytes. Full suites
pass with no host toolchain (Windows 100%, Linux 590/594 with only
`-shared` host-routed). Only the build host's OS set is embedded, and only
when the checked-in files match the build arch (warns otherwise and falls
back to host): x86_64 ships now; aarch64 releases populate the arch-native
dirs before tagging (musl detection additionally requires the current
arch's builtins file, so a foreign-arch dir never counts).

**Known limits.** `-shared`/`-static-pie` stay on the host recipe (a static
sysroot cannot link them); cross-`--triple` links stay `-c`-only (ADR-225);
`--fprofile-generate` still needs its exe-relative profile runtime;
materialization needs a writable temp dir (falls back to host otherwise).

**Rejected.** Shipping exe-relative sidecar dirs (`musl/`, `mingw/`, `sdk/`
in the tarballs — violates the one-file goal); vendoring glibc CRT objects
+ versioned `.so` stubs (LGPL redistribution + per-distro symbol-version
drift — musl static sidesteps both); linking mingw objects with the COFF
driver (rejects GNU-isms — hence the MinGW driver); `libgcc_eh.a`
(unneeded: no C++ exceptions cross the link); aliasing `__chkstk` via
`--defsym` (driver-dependent spelling — the one-instruction thunk is exact
and portable); compressing the blobs (no decompressor dependency — raw
arrays ride the existing embed mechanism); a stash release for the ~12 MB
now (revisit if they grow — same evolution as ADR-224's LLVM stash).

---

## ADR-228 — Host CRT recipe searches GCC's libdir; `-Wl` non-PIE spellings reach lld

**Context.** ADR-227 made the embedded sysroot the default link (static musl
on Linux, mingw on Windows, SDK stubs on macOS) and left `-shared`/
`-static-pie` on the host recipe. Two gaps surfaced once the whole suite ran
on a stock Ubuntu/WSL host:
- `resolveHostCrt` (`src/hostcrt.cpp`) carried the comment "gcc's lib dir is
  added so -lgcc / -lgcc_s resolve" but the roots list never contained it.
  On Debian/Ubuntu/Fedora the GCC startup shims (`crtbeginS.o`, `crtendS.o`)
  and `libgcc.a`/`libgcc_s.so` live only under `/usr/lib/gcc/<triple>/<ver>/`,
  never the multiarch dir, so a host PIE or `-shared` link failed with
  "startup object 'crtbeginS.o' not found" (the side finding ADR-227 named
  but did not fix).
- The musl branch dropped every PIE spelling from the user `-Wl` stream,
  including the *non*-PIE `-Wl,-no_pie`. That silently swallowed a flag that
  agrees with `-static`, so the driver check "`-Wl` reaches in-process lld"
  (`tests/driver/link.sh`) failed even though the link was correct.

**Decision.** Enumerate GCC's versioned libdirs into the ELF recipe roots
(`appendGccLibDirs`, `src/hostcrt.cpp`): the version is part of the path, so
the directory is scanned and each existing subdir appended (first-hit-wins
like the other roots; a missing GCC dir appends nothing). On the vendored
musl path drop only the spellings that genuinely conflict or are not lld
flags — `-pie`, `-nopie`, `-no-pic` — and forward `-no-pie`/`-no_pie`
(hyphen-normalized) like any other `-Wl` argument (`src/main.cpp`).

**Consequences.** `-shared` and host-routed PIE links work on a stock
Ubuntu/WSL host with only the checked-in recipe; the full suite is green on
WSL (593/593). Windows is untouched (the change is in the ELF recipe arm and
the musl branch only). CMake still requires `liblldMinGW.a` at configure
time, present in both the prebuilt and distro LLVM 23.

**Rejected.** Hardcoding a GCC version (`13`) in the search list — breaks on
the next toolchain; dropping the `-Wl` passthrough test as "expected" — the
flag is valid and the test is the source of truth (change the compiler, not
the test); forwarding `-nopie`/`-no-pic` to lld — not lld spellings, an
explicit error would replace the old no-op.

---

## ADR-229 — Vendored sysroot stubs cover the codegen's symbol surface, gated by a driver test

**Context.** ADR-226 shipped hand-written macOS SDK stubs whose symbol list was
derived by hand from `nm -u runtime/*.o` — the undefined symbols of the
*unoptimized* runtime objects. That derivation misses two whole classes of
symbol, and the tree went red with 29 of 593 tests failing:

- The runtime ships as **bitcode optimized at link time**. The optimizer
  introduces libc calls the C source never mentions: `llvm.memset(p, 0, n)`
  lowers to `_bzero`, a pattern fill to `_memset_pattern4/8/16`, and
  `llvm.memchr` to `_memchr`. `nm -u` over the runtime objects shows none of
  them.
- The **codegen** lowers its math builtins to LLVM intrinsics
  (`llvm.exp.f64`, `llvm.atan2.f64`, `llvm.tanh.f64`, …), which the backend
  turns into libm calls: `_exp _atan2 _tanh _acos _asin _tan _sin _cos`. These
  come from the *user's* program, not the runtime, so no runtime-derived list
  can contain them.
- A C-interop program (`ENTRY ... EXTERNAL` into libc) references the POSIX
  surface directly (`_socketpair _read _write _close`).

A user program that links only against the vendored sysroot therefore failed
to link, while the test that was supposed to catch it passed: the sysroot
driver test's program did `x * 2.0`, which constant-folds and needs no libm
symbol at all. The suite was structurally unable to detect an incomplete stub
set.

**Decision.** Treat the stub set as the union of three surfaces, and state it
in the stub file's own header:

1. the embedded runtime's libc calls (derived from the *optimized* bitcode, not
   the unoptimized objects);
2. the codegen's LLVM-intrinsic lowerings — the libm and mem-intrinsic entry
   points the backend emits;
3. the POSIX surface a C-interop program may reference.

Enforce it with the driver test rather than a build-time script:
`tests/driver/vendor_sysroot.sh` links against the vendored sysroot *only*
(both the embedded and the exe-relative override path) and its program now
calls every math transcendental, the complex power (`exp`/`log`/`atan2`/
`sincos`), `INDEX` (`memchr`) and `COPY` (the `memset_pattern` family). A stub
set missing any of those symbols fails the link there.

**Consequences.** The suite is green again (593/593 on macOS, WSL and
Windows). The stubs grow from 11 + 43 to 38 + 71 symbols — still a small text
file, and still a strict subset of the real macOS libSystem export list, which
the linker only consults for names. The test now also guards the *codegen's*
symbol surface, so a future built-in that lowers to a new libm call fails the
driver test instead of shipping a broken release binary.

**Rejected.** A build-time script that derives the required set from the
optimized runtime bitcode — it cannot see the codegen's symbols (those live in
the user's program IR, so deriving them needs the compiler the script would
guard) and would give false confidence; a hand-maintained manifest of the
codegen's libm surface — it drifts exactly like the `nm -u` list did, and a
manifest the compiler does not read is documentation, not a gate; listing
*every* real libSystem export in the stub — the stub exists to stay a small
curated subset of a 9 800-symbol export list.

---

## ADR-232 — ADR numbers 192 and 194 were each used twice; the MLIR pair is renumbered 230/231

**Context.** The ADR log had two entries numbered 192 and two numbered 194,
covering unrelated decisions:

- 192 — the `LABEL` attribute (rule (21)) and the optional MLIR helper bridge
  architecture (P2 spike);
- 194 — the `BOOL` built-in (rule (123), Appendix 1) and the rejection of
  production MLIR lowering (P4 outcome).

The ambiguity was live, not cosmetic: `docs/GRAMMAR-COVERAGE.md` cites ADR-192
for the `LABEL` attribute, while `CONTRIBUTING.md` and the archived MLIR
migration matrix cite the same number for the MLIR bridge. A reader following
either reference could land on the wrong decision.

**Decision.** Renumber the *later* MLIR entries — ADR-230 (helper bridge
architecture) and ADR-231 (production MLIR lowering rejected) — and update the
three referring sites (`CONTRIBUTING.md`, the archived migration matrix, and
the cross-reference inside the MLIR rejection entry). The two earlier entries
(192 `LABEL`, 194 `BOOL`) keep their numbers and their text: an ADR's decision
is immutable, and the *later* duplicate is the one that moves.

**Consequences.** Every ADR number now names exactly one decision, and the
references resolve unambiguously. The renumbering touches no decision: only
the headings of the two MLIR entries and the three citations that named them.

**Rejected.** Editing the two earlier entries to fold the MLIR decisions into
them — an ADR records one decision, and merging two unrelated ones would
destroy the history. Deleting the duplicate entries — the decisions are still
in force. Adding a disambiguation note to ADR-192/194 instead of renumbering —
the number itself is the citation, so a note cannot fix a reference.

---

## ADR-233 — Serialised stream access for programs with tasks (CALL ... TASK)

**Context.** A `CALL ... TASK`/`EVENT` (rule (79)) runs its callee on another
thread, and the stream state is process-global: the stdout write slab, the
column, the item count, the FILE/STRING routing, the input column, and the
input token state. Two threads writing at once interleave their bytes in the
slab and corrupt each other's records; two threads reading at once split each
other's records between them. Reproduced with four tasks writing 300 `PUT SKIP
LIST` records each: 1653 lines came out instead of 1200, with lines like
`taskne 287`, `task 4 linet290` and `tae 300line 12`.

The obvious fix — make the stream state thread-local — was tried and reverted
(commit 7bd4f96). On Mach-O a thread-local access is a descriptor load plus an
indirect call to the TLS resolver, and the resolver call lands in the output
path of every PUT: measured on `benchmarks/io_throughput.pli` at +69% (20.0 ms
-> 33.9 ms for 200k PUTs). The cost is per *function* that touches the state,
not per variable, so grouping the state into one structure does not help. The
race was left open until a thread-safe stream design that does not tax the
common path existed.

**Decision.** One recursive mutex per direction, taken only once the program
has a task.

*Runtime.* `rt_out_mu` and `rt_in_mu` plus `volatile int rt_tasks_active`
(`runtime/rt_stream.c`). `rt_stream_enable_threads()` is called by
`pli_task_spawn` **before** the thread is created. The flag is written exactly
once — inside the one-time init, so no two threads ever write it — and the
first spawn always comes from the main thread (no task can exist before it),
so the transition carries no data race: the child reads the flag after its
`pthread_create`, which orders that read after the write, and the main thread
takes the locked path from then on. Until the flag is set, every stream
operation costs one predictable branch and no lock.

The locks are recursive (`pli_mutex_init_recursive`, a new platform-seam
function): an item writer calls the byte writer, which locks on its own. Every
public output entry point brackets its writes — the list-directed, DATA-
directed and EDIT-directed writers, DISPLAY, SKIP/PAGE, the FILE and STRING
routing, the stdout flush, and the program epilogue — so the slab, the column
and the item count stay consistent. The input side is the same: the token
reader, the DATA-directed name reader, the edit-directed readers, and the FILE
and STRING input routing take the input lock, so a token and the column state
it advances are read as a unit.

The two locks are separate: a task waiting for input must not hold off another
task's output (the classic prompt-then-read pattern would otherwise stall).

*Compiler.* A whole stream statement runs under one lock: the compiler defers
the statement's runtime calls and emits them between `pli_out_begin`/
`pli_out_end` (or `pli_in_begin`/`pli_in_end` for a GET) — see
`runtime/pli_rt_abi.def`, `src/irgen.cpp`. The deferral also puts the
statement's *expression evaluation* before the lock is taken, so an item
expression that blocks on another task never holds the lock — without that, a
task waiting for output while the waiting thread holds the lock would
deadlock. The GET path stores what it read *after* the lock is released, so the
target expressions run unlocked too.

The DATA-directed GET is the one form that cannot be deferred: the name that
comes next picks the item, so its reads drive its own control flow. It takes
the input lock around its read loop instead.

The bracket is emitted only in a program that has an asynchronous CALL: a
pre-pass over the HIR (`programHasAsync`) sets the flag. A program without one
keeps the same IR and the same code path — the calls are emitted in place, and
the runtime's lock check is a branch.

**Consequences.** The reproduction is clean: 1200 records, every one whole.
`tests/hardening/task_output.pli` (four tasks write 200 records into a file,
the program reads them back and checks every `(task, line)` pair),
`tests/driver/task_output.sh` (four tasks write 1000 records to SYSPRINT, the
driver checks every line) and `tests/hardening/task_input.pli` (two tasks read
the same file, each record's two values must stay together) all fail without
the serialiser and pass with it. The common path is untouched: `io_throughput`
stays at 0.80x the C baseline at `-O2`, and a program without tasks carries no
bracket calls at all.

The platform seam grew by one function, so a custom `--rt-platform` TU must
provide `pli_mutex_init_recursive` (the driver diagnoses it by name), and the
vendored macOS stub gained the three `pthread_mutexattr_*` names it needs.

**Rejected.** Thread-local stream state — the +69% measurement above, and the
cost is per function, not per variable. A per-thread sink flushed under a
lock — routing a task's output to its own sink needs per-thread state, which
is the same TLS problem, and it delays the task's output until the flush. The
task's output through a program-owned FILE — the sink selection is
process-global, so the same routing problem, and it changes the FILE semantics
of the program. A lock per byte write without the statement bracket — the
records of two tasks still interleave item by item, which reads as corruption
just the same. One mutex for both directions — a task blocked on input would
hold off every other task's output.

**Known limitations.** The STRING sink and the FILE routing stay
process-global: two tasks writing to a STRING sink share one buffer, so the
bytes stay intact but the split between them does not. The routing calls are
inside the statement's lock, so a task's record does not land in another task's
file — but a task that *selects* a file while another task's statement is open
still changes the destination for the statements that follow.

---

## ADR-234 - Go-style lightweight threading for PL/I tasking (the fiber model)

**Context.** ADR-016 chose the OS-thread model: one `CALL ... TASK` (rule (79))
is one OS thread, and `WAIT`/`DELAY` block it. A task therefore costs a
thread creation (~50 us on this host) and a program with a thousand tasks
costs a thousand threads. The requirement behind this ADR is a Go-style
model: a task costs a context switch, and a program with many tasks uses a
bounded number of OS threads.

The grammar does not change. TR 25.084 is a *syntax* standard: it has no
word for concurrency (the 48-character operator set of TR 2.3.3 has no
`THREAD`, `CTHREAD` or `MONITOR`), and rules (79), (82) and (83) describe
what a task *is* (a call with an event), not how it is scheduled. A
compiler change is therefore not required, and none was made: the whole
change lives in the runtime. The two call sites in `src/irgen.cpp` are the
only compiler-side edits (the MAIN procedure is run through the scheduler).

ADR-016 is **superseded** by this ADR. It is not edited.

**Decision.** A task is a *fiber*: a stack plus the registers that switch it.
The runtime runs the fibers on a small pool of OS workers.

*Assembly.* `runtime/rt_fiber_asm.c` carries the context switch as a
module-asm block, so it travels inside the runtime's bitcode blob (the
driver links the runtime in-process; there is no separate object to link
in). Two variants are selected by the preprocessor: x86-64 SysV and x86-64
Win64. The switch saves the platform's callee-saved set (SysV: RBX RBP
R12-R15; Win64: RBX RBP RDI RSI R12-R15 plus XMM6-XMM15), the stack
pointer and the resume address, and restores the target's. The saved stack
pointer is the switch's *entry* stack pointer, and the word at that address
is the resume address, so the restore ends with a `RET`. Two rules the
assembly must obey, both learned the hard way: a hand-written function may
only touch the *volatile* registers (the Win64 `pli_fiber_start` first
clobbered RSI, which is callee-saved, and the scheduler lost its own
pointer to the worker's context), and the switch must save *every*
callee-saved register of the suspended context (the first Win64 variant
omitted RSI, so a fiber that parked and resumed read the previous worker's
thread-local state).

*Scheduler.* `runtime/rt_sched.c`. Each worker owns a lock-free LIFO run
queue (the head is an atomic pointer; a push publishes the link with a
compare-and-swap, because a stealer may detach the list at any moment). A
worker with an empty queue steals half of a peer's queue, then takes a
matured `DELAY` from the timer heap, then parks on the scheduler's
condvar. The worker count is `min(cores, 8)` and `PLI_TASK_WORKERS`
overrides it; the extra workers are created when the first task appears, so
a program without tasks never pays for them.

A parked task belongs to the worker that parked it, and only that worker
may run it again. The reason is a window: between "the task decided to
sleep" and "the task's registers are saved", another worker that ran the
task would restore a half-saved context. So an unpark hands the task to its
owner's *ready* list, which is not stealable, and the owner picks it up
when it comes back from the switch. The same rule applies to a matured
`DELAY`.

*Per-task state.* QR2.8 gives every task its own ON-unit stack and ONCODE,
and the CONTROLLED generation stacks belong to the task that allocated
them. Under the OS-thread model that state was thread-local; under the
fiber model it follows the *fiber* (`runtime/rt_fiber.h`:
`struct pli_task_local`), because a worker runs many tasks in turn. The
copy is allocated on first use, so a task that touches neither pays
nothing. `runtime/rt_cond.c` and `runtime/rt_storage.c` are the only two
files that changed.

*Stacks.* A fiber stack is a *reservation* with a guard page below it
(`runtime/rt_plat_default.c`): the pages are committed as the stack grows
into them, by a vectored handler that recognises a fault inside a fiber
stack, commits the next window below the committed part and resumes the
faulting instruction. A fault in the guard page is a stack overflow and is
reported as one. The ceiling is `PLI_TASK_STACK` bytes (8 MiB by default),
so an idle task costs one page, not the whole ceiling.

*The model.* The fiber model is the default. `PLI_TASK_MODEL=os` selects the
legacy OS-thread model, for A/B runs and for the platforms that have no
fiber backend yet (the assembly exists for x86-64 only; the AArch64
variant is not written yet, so the legacy model is the default there).

**Measurements** (Windows x64, 20 000 tasks, 9 runs, median;
`benchmarks/run_tasking_bench.py`):

| Workload | PL/I (fibers) | C (OS threads) | Go (goroutines) | PL/I / Go |
|---|---|---|---|---|
| the task lifecycle (spawn, switch, join) | 2510.6 ns/task | 50 007.5 ns/task | 995.9 ns/task | **2.52x** |
| fan-out / fan-in (20 000 tasks live at once) | 8351.5 ns/task | 40 042.2 ns/task | 793.6 ns/task | **10.52x** |
| the context switch alone (`benchmarks/tasking/fiber_floor.c`) | 28.0 ns/start+join | - | ~210 ns | 0.13x |

**The gate is not met.** The requirement was to beat Go's goroutines by at
least 10 %; the measurement says the fiber model is 2.52x Go's time on the
task lifecycle. The goalposts do not move, so this ADR records the
measured ratio. The gap is not in the switch — the switch alone is 7x
faster than Go's goroutine spawn — but in the wait path around it: the
fiber-mode lock still protects its state with an OS mutex
(`runtime/rt_sync.c`), and a *contended* Windows `CRITICAL_SECTION` costs
1-2 us, which is most of the 2510 ns. The next step is the hot-path diet
the plan describes: an atomic owner with a lock-free waiter queue, so a
contended lock never enters the kernel. Until then, the model is still
**20x faster than the OS-thread model it replaces** (2510.6 ns against
50 007.5 ns per task), which is the win ADR-016 gave up.

**Consequences.**

* The runtime grows a scheduler, a lock layer, a fiber backend and a
  per-task state; the compiler grows two call sites.
* `WAIT` and `DELAY` no longer block an OS thread, so a program with many
  waiting tasks uses a bounded number of OS threads.
* The `DELAY` timer is a heap, not a thread per sleeper.
* The POSIX side has the lazy stack through `mmap`; the clean
  "task stack overflow" diagnostic on POSIX (a `SIGSEGV` handler with a
  per-worker `sigaltstack`) is not written yet — on POSIX an overflow is
  still a plain `SIGSEGV`.
* The AArch64 fiber backend is not written; the legacy model is the
  default there.

---

## ADR-235 - The fiber scheduler's locality and parking (amends ADR-234)

**Context.** ADR-234 put the PL/I task on a fiber and measured the result:
a task lifecycle cost 2510.6 ns against Go's 995.9 ns, so the fiber model
was 2.52x Go's time and the requirement (at least 10 % faster than Go's
goroutines) was not met. The context switch was not the problem - the
switch alone costs 28.0 ns, seven times less than a Go goroutine spawn.
The cost was in the *scheduler around* the switch, and the measurements
pointed at two places: a task that was stolen by another worker made its
waiter pay an OS thread wake-up, and the idle workers were not really
asleep.

**Decision.** Four changes to `runtime/rt_sched.c` and the platform seam.

*Locality: the runnext slot.* A worker keeps the task it spawned last in a
slot that no stealer may touch, and runs it before anything else. A
program that spawns a task and waits for it therefore keeps both on one
worker: the task is not stolen, and the join is a queue push instead of a
wake-up of a sleeping worker. Before the slot, the cost of a task
depended on the worker count (548 ns with one worker, 2418 ns with eight);
after it, it does not (about 650 ns with one worker and with eight).

*Parking: one condvar per worker.* Each worker has its own lock and its
own condvar, so a wake-up costs one thread and not the pool. The worker
decides to sleep while holding that lock, and the wait releases it
atomically, so a waker either finds the worker before it sleeps - and the
worker's own re-check finds the task - or wakes it from the wait. A
wake-up cannot be lost. (The first cut of ADR-234 woke the whole pool
through one condvar and re-checked only the worker's run queue, so a task
unparked to a worker that was on its way to sleep waited for a wake-up
that never came.)

*Waiting forever.* `pli_cond_timedwait` took a negative timeout to mean
"zero", so a worker that parked without a pending DELAY returned at once
and spun: seven workers burned seven cores while the program waited. A
negative timeout now waits forever, on Windows and on POSIX.

*The end of the program.* The program ends with the MAIN procedure, and the
MAIN procedure is a task: it may run on any worker, because a stealer may
take it. The worker that ran it therefore wakes every worker, the main
thread included - it is worker 0, and without that wake-up it slept
through the end of the program and the process never exited.

**Measurements** (Windows x64, 20 000 tasks, 9 runs, median;
`benchmarks/run_tasking_bench.py`):

| Workload | PL/I (fibers) | C (OS threads) | Go (goroutines) | PL/I / Go |
|---|---|---|---|---|
| the task lifecycle (spawn, switch, join) | 644.7 ns/task | 67 287.6 ns/task | 1291.5 ns/task | **0.50x** |
| fan-out / fan-in (20 000 tasks live at once) | 11 865.8 ns/task | 51 833.2 ns/task | 927.2 ns/task | **12.80x** |
| the context switch alone (`benchmarks/tasking/fiber_floor.c`) | 28.0 ns/start+join | - | ~210 ns | 0.13x |

**The requirement now holds.** The fiber model needs *half* of Go's time on
the task lifecycle, against the 2.52x ADR-234 measured, and it is two
orders of magnitude away from the OS-thread model it replaces. ADR-234's
numbers are the record of the first cut, not of the model as it stands.

The fan-out is still behind Go, and the reason is the stack, not the
tasking: on Windows a fiber stack is a `VirtualAlloc` reservation of the
ceiling (8 MiB by default) and a reservation costs a few microseconds,
while Go hands a goroutine a 2 KiB stack from a per-processor cache and
copies it when it grows. A program that starts and joins its tasks one at
a time never pays this: the fiber pool recycles the stack.

**Consequences.**

* `tests/core/task_many.pli` is the regression test: a fan-out that hangs
  without the per-worker condvars and the end-of-program wake-up.
* The platform seam gained a rule: a negative timeout on
  `pli_cond_timedwait` means "wait forever".
* A task that is live at the same time as thousands of others still costs
  a stack reservation on Windows; a Go-style small stack that is copied
  when it grows is the way to close that gap, and it is not written.

---

## ADR-236 - Keyed condition variables, a stack arena, and a lock-free fiber lock (amends ADR-234, ADR-235)

**Context.** ADR-235 brought the fiber model's task lifecycle to 0.50x
Go's time - the gate holds - but three things were left over, and all
three showed up in the same measurement: the *fan-out* benchmark (twenty
thousand tasks alive at once) was 12.8x Go's time, the *event table* woke
every waiter for every task that ended, and the lock that guards the
event table was an OS mutex.

**Decision.** Three changes, each measured.

*Keyed condition variables.* The event table has one condition for all
the events, and a plain broadcast wakes every waiter: a program with
twenty thousand events paid 19732 wakeups for 20000 tasks, nearly all of
them useless. A waiter now says what it waits for, and a signal wakes
only the waiters that said so (`rt_cond_wait_keyed`, `rt_cond_signal_key`);
the key is the event's address. A waiter with a NULL key waits for
anything, which is what a task that watches a whole set of events
(WAIT(evs)(k)) needs. The spurious wakeups fell from 19732 to 1.

*The stack arena.* A fiber stack was its own `VirtualAlloc`, and a
reservation is a kernel call: twenty thousand tasks meant twenty thousand
of them. The stacks now come from an *arena* - one reservation carved
into slots - and a slot's guard page sits below its usable region, so a
stack that runs out lands in its own guard and is reported as an
overflow. The slots are equal-sized, so the vectored handler names the
slot by arithmetic instead of searching a list. Two rules the arena
brought with it, both learned the hard way: the *commit window* must
cover the vectored handler's own frame (the handler runs on the stack
that faulted, so a stack that is not committed below the fault makes the
handler fault too - a 4 KiB window turned every task into a crash), and
the slot's layout must put the guard page *below* the usable region,
because a stack grows downward.

*The fiber lock.* The lock that guards the event table was an OS mutex,
and a contended Windows critical section is a kernel wait - about a
microsecond - on a lock that every task start and every task end takes.
In the fiber mode the lock's state is now guarded by a test-and-set spin
lock instead: the critical section is a handful of instructions, it is
never held across a park, and it never enters the kernel. The OS mutex
is still there for the legacy model.

*The park spin.* A worker that runs out of work looks for more before it
sleeps, but only when it has just run a task: a task that arrives in that
window is picked up without an OS thread wake-up, and a worker that has
been idle does not burn the core.

**Measurements** (Windows x64, 20 000 tasks, median;
`benchmarks/run_tasking_bench.py`):

| Workload | PL/I (fibers) | C (OS threads) | Go (goroutines) | PL/I / Go |
|---|---|---|---|---|
| the task lifecycle (spawn, switch, join) | 470.8 ns/task | 50 659.1 ns/task | 981.3 ns/task | **0.48x** |
| fan-out / fan-in (20 000 tasks live at once) | 9 667.7 ns/task | 25 447.3 ns/task | 631.4 ns/task | **15.31x** |

The lifecycle is now twice as fast as Go's goroutines. The fan-out is
still behind Go, and the reason is the stack: twenty thousand live tasks
mean twenty thousand live stacks, and a stack costs a commit of its top
window whether or not the task uses it. Go gives a goroutine a 2 KiB
stack out of a per-processor cache and copies it when it grows; the fiber
model reserves the ceiling up front, because a stack that cannot grow
cannot be moved either. The arena made the *reservation* cheap; the
*commit* is what remains.

**Consequences.**

* `tests/core/task_keyed.pli` is the regression test for the keyed
  signal: a task that waits for one event must not be released by
  another event's completion.
* The platform seam gained `pli_plat_now_us`, a monotonic microsecond
  clock.
* The fan-out still costs a stack per live task on Windows; a Go-style
  small stack that is copied when it grows is the way to close that gap,
  and it is not written.

---

## ADR-237 - The AArch64 fiber backend and the POSIX stack overflow diagnostic

**Context.** ADR-234 to ADR-236 built the fiber model for x86-64 and
left two platforms behind. On AArch64 there was no fiber backend at all,
so the model silently fell back to the legacy OS-thread one. On POSIX a
stack that ran out of room killed the program with a bare `SIGSEGV` and
no explanation, where Windows reported "TASK: stack overflow".

**Decision.**

*The AArch64 backend.* `runtime/rt_fiber_asm.c` gained an AAPCS64
variant of the switch. The contract is the same as on x86-64: the saved
stack pointer is the switch's *entry* stack pointer, the word at that
address holds the resume address, and the restore ends with a jump to it.
The callee-saved set is x19-x28, x29 and x30, plus the lower 64 bits of
v8-v15; the frame is 176 bytes and the stack pointer stays 16-byte
aligned, as the ABI requires. The AArch64 ABI keeps the return address
in x30 rather than on the stack, so the resume address is stored
explicitly in the frame and moved into x30 before the return.

*The POSIX overflow diagnostic.* The POSIX half of the platform seam now
remembers the guard page of every fiber stack and installs a `SIGSEGV`
and `SIGBUS` handler that runs on an alternate stack - the faulting
stack is full, so the handler cannot run on it. A fault inside a known
guard page is an overflow: the handler prints "TASK: stack overflow (the
task's stack ran out)" and exits. Every other fault restores the default
handler and lets the fault happen again, so a real bug still crashes the
program the way it should.

**Consequences.**

* AArch64 now uses the fiber model, like x86-64. The switch is
  verified to assemble for `aarch64-linux-gnu`; it has not been run on
  AArch64 hardware.
* A POSIX program whose task overflows its stack now says so, the same
  way a Windows program does. Verified on Linux: a recursive procedure
  that runs out of stack prints the message and exits with 134.
* The POSIX stack allocation is left as one `mmap` per stack. An arena
  would not pay there: `mmap` is already demand-paged, so the
  reservation costs address space and not memory, while the Windows
  `VirtualAlloc` reservation is the expensive part that the arena
  removed.
* A task that reads *standard input* still blocks the worker it runs on:
  the read is a system call, and the fiber model has no way to park a
  task around one. The fix is an input broker - the read moves to a
  helper thread, and the task parks until the bytes arrive. It is
  written but was not verified, so it is not in the tree.
* A separate, older problem: the *legacy* OS-thread model crashes at
  exit when a program starts many tasks (`tests/core/task_many.pli`
  under `PLI_TASK_MODEL=os`). It predates this ADR and is not caused
  by it; the fiber model, which is the default, does not have it.

---

## ADR-238 - The input broker: a task that reads standard input does not block its worker

**Context.** ADR-237 left one gap in the fiber model: a task that read
standard input blocked the worker it ran on. The read is a system call,
and a fiber cannot be parked around one, so the worker sat in the read
until the bytes arrived - and every other task on that worker waited
with it. That is the one thing the fiber model exists to avoid.

**Decision.** The read moves to a helper thread and the task parks.

* The broker is a reader thread that does the blocking read and fills a
  queue of chunks. A task that finds the queue empty publishes itself
  as the waiter, asks for a chunk, and *parks* - a scheduler park
  (ADR-234), not a thread wait - so the worker stays free to run the
  other tasks. The reader thread hands the bytes over and unparks the
  task.
* The parsing stays on the task's side, under the input lock (ADR-233):
  a record is read as a unit and two tasks never split one. Only the
  raw bytes cross the thread boundary.
* The task's owner is recorded *before* it is published. The reader
  thread may unpark the task before the task reaches its park, and an
  unpark hands the task to its owner - the worker that is running it
  now. Without the owner the task would go to the global queue, and
  another worker would run it while it is still running.
* The reader thread ends at the end of the input. It must not read
  again, or it would spin on the end of the file.
* The bytes are read without the stdio buffer, through a new seam
  function `pli_plat_stdin_read` (`ReadFile` on Windows, `read` on
  POSIX). The stdio buffer must not be in the way, or the tasks would
  see the bytes in a different order than the program would have read
  them.
* The broker serves standard input only. A file read is served by the
  page cache and does not block.

**Consequences.**

* A task that waits for input no longer stalls its worker. The
  regression test is `tests/driver/task_stdin.sh`: the program starts
  a reader and a ticker, the reader waits for a second number that
  never comes, and the driver checks that the ticker finished anyway.
  The test fails without the broker and passes with it.
* The legacy OS-thread model uses the same broker with a plain thread
  wait, so the bytes a program sees do not change with the tasking
  model.
* The broker costs one thread per program, started on the first read.
* Known gap: reading from a *file* still blocks the worker. A file read
  can block on a slow or network drive, and the broker does not cover
  it. A task that reads a file slowly will hold its worker.

---

## ADR-239 - The Windows fiber stack grows in chunks, and the overflow is reported on an emergency stack

**Context.** ADR-234 gave the Windows fiber stacks a reserved arena with
a 64 KiB commit window and a vectored handler that committed more of
the stack when the task ran into the edge of the committed part. That
does not work, and it fails in two ways.

The first is the growth. The kernel builds the exception record on the
*user's* stack, so the handler needs committed memory below the stack
pointer that faulted. A fiber stack that runs into uncommitted memory
faults the kernel's own bookkeeping first, and the process dies with a
bare access violation before the handler can do anything. The task that
needed more than one window of stack simply died.

The second is the overflow. The handler that was supposed to say "the
task's stack ran out" had no room to run in: the stack was full, and
the dispatcher that called the handler needed room below the faulting
stack pointer too. So the overflow was never reported on Windows, while
POSIX had reported it since ADR-237.

**Decision.**

*The stack grows in chunks.* A chunk is 64 KiB: usable stack with a
guard page at its bottom. The stack starts at the top of the first
chunk; when it fills the chunk it faults on the guard page, and the
handler commits the next chunk and lifts the guard, so the stack grows
on. The commit granularity is unchanged, so a program with many tasks
does not pay more than it did before.

*The guard page is what makes it work.* The fault has to happen on the
guard, not on the edge of the committed part: the room the kernel needs
below the faulting stack pointer is then in the chunk above the guard,
which is committed. A stack that ran into uncommitted memory would
fault the kernel's bookkeeping instead.

*The overflow is reported on an emergency stack.* The handler rewrites
the exception context to continue on a per-thread emergency stack, where
there is room, and the report prints "TASK: stack overflow (the task's
stack ran out)" and exits with 134. That is the same message and the
same exit code that POSIX gives (ADR-237).

**Consequences.**

* A task's stack grows on Windows as it does on POSIX. Before this ADR
  a task whose stack passed the first window died with a bare access
  violation, and the overflow report could never run.
* A task that runs out of stack is reported the same way on both
  platforms. The regression test is `tests/driver/task_stack_overflow.sh`:
  against the old runtime the program dies with a segmentation fault
  and the test fails; against this one it says what happened and exits
  with 134.
* The commit charge per task is one chunk, as before. The guard page
  of the last chunk is the overflow trap, and the slot's own guard page
  below it catches a write that lands outside the stack.
* The handler only touches the faulting stack through the context it is
  given; the report itself runs on the emergency stack, so it does not
  need the task's stack at all.
## ADR-278 — A constant subscript is already one constant GEP displacement

**Context.** The optimization plan's WS-B1 asks the compiler to fold a constant
subscript, a member displacement and an array's lower bound into a single
constant displacement, so that a reference is addressable by one base plus one
constant offset. MULTICS did the arithmetic in the front end
(`bound_pl1_.2.s.archive/simplify_offset.pl1:110-122`, the documented
transformation set `c`, `exp + c`, `exp - c`, `c + exp`, `c1 * c2`,
`c1 * (exp + c2)`, …) and kept a unit-conversion table beside it
(`simplify_offset.pl1:41`: 36, 1, 4.5, 9, 18, 36 units per word).

PL/I makes this arithmetic non-trivial where C does not: an array may have *any*
lower bound (`A(-3:7)`), an axis has a stride, and a multi-dimensional array's
element is addressed by a row-major offset. So the displacement is
`(index - lower bound) * stride` summed over the axes — not the index.

**Decision.** The port is *closed without a code change*: the property the plan
asks for is already delivered, by LLVM's own constant folding, and the plan's
own gate anticipated this ("Witness: an array loop with a constant lower bound.
If LLVM's SCEV already collapses the induction variable, close without a
diff"). The measurement, taken against the compiler at this commit:

| PL/I shape | displacement | emitted IR |
|---|---|---|
| `a(3)`, `a(0:9)` | `(3-0) * 1` | `getelementptr inbounds [10 x i32], ptr %A.addr, i64 0, i64 3` |
| `b(-1)`, `b(-3:7)` | `(-1+3) * 1` | `getelementptr inbounds [11 x i32], ptr %B.addr, i64 0, i64 2` |
| `c(2,3)`, `c(0:9,0:9)` | `2*10 + 3` | `getelementptr inbounds [100 x i32], ptr %C.addr, i64 0, i64 23` |
| `st.m(2)`, member array | member GEP + `(2-0)` | `getelementptr inbounds [4 x i32], ptr %mem, i64 0, i64 2` |
| `arr(2).x`, array of structures | `(2-1) * 1` | `getelementptr inbounds [3 x { i32 }], ptr %ARR.addr, i64 0, i64 1` |

`IRGen::arrayElementAddr` computes the offset as `Σ (i_k - lb_k) * stride_k`
(`src/irgen.cpp:8294-8306`) and emits it as the GEP displacement; with a
constant index and constant bounds, every term is a constant, and LLVM folds
the whole expression. The compile-time half of the plan's rule 1 — a constant
subscript that is out of range is *diagnosed*, not trapped — is already there
too: `Sema::checkSubscriptBoundsDims` (`src/sema.cpp:4045-4062`) rejects a
constant out-of-range subscript at compile time under rule (126), so the
SUBSCRIPTRANGE check for such a reference is statically dead.

**Consequences.** Nothing in the compiler changes, and the plan's ADR-239 is
recorded as *porting nothing*, which §19 of the plan explicitly allows. What
is added is the **regression test** `tests/ir/const_offset.pli`, whose
`.check` pins the three displacements above: the property is now guarded, so a
future change to the offset computation that broke it would fail the suite
rather than pass silently.

The one case the plan mentions that is *not* folded is a **dynamic** lower
bound, where `(i - L)` cannot be a constant. That case is left alone: the
emitted code is already affine in the induction variable, which is what the
plan says the fold is for ("what makes an array loop affine, which is the
precondition for LLVM's vectorizer and SCEV").

**Rejected.** *Folding the subscript in sema into a new `HExpr` field.* It
would duplicate what LLVM already computes, add a field to the HIR that the
IRGen would then have to honour, and — because the compiler would then own
the displacement arithmetic — make the *runtime* path and the *constant* path
two implementations of the same rule, with the risk that they disagree. The
plan's "close without a diff" is the cheaper and safer outcome.
*Folding only the lower bound.* `sub i64 %i, 0` is folded by instcombine and
`sub i64 %i, -3` becomes `add i64 %i, 3`; both are already affine.


---

## ADR-240 — Type-directed constant folding for `FIXED DECIMAL`

**Context.** A PL/I `FIXED DECIMAL(p,q)` stores an exact decimal: an integer
scaled by `10^q`, with `p` significant digits in the type. Arithmetic on it is
therefore *typed* — the scale and precision of the operands decide the scale
and precision of the result — and the compiler must not fold an expression
whose folding would change an observable condition.

MULTICS folded exactly three operators of constant operands, and only for
`FIXED BINARY` of scale 0 (`bound_pl1_.2.s.archive/simplify_expression.pl1:28-53`:
"if `s->symbol.constant` … `if `s->symbol.scale = 0` …" and "if
`tree->operator.op_code^=add & …^=sub & …^=mult` then return"), because a
`FIXED DECIMAL` has a scale and a precision that participate in the result
type, so folding it needs type-directed arithmetic — which MULTICS did
elsewhere (`decimal_op.pl1:156-190`). IBM folds `A+B` and `A*B` of constant
operands (`mvs:24317-24319`).

The repo had the *representation* — an exact `DEC` literal with `decScale` and
`decPrec` (`src/hir.h:53-54`) and exact decimal arithmetic (ADR-189/190/191) —
but no *folder*. Two consequences:

1. A constant expression was not a constant. `DECLARE a FIXED DECIMAL(9,2)
   INITIAL(99.99 + 0.01)` was rejected with *"INITIAL requires a constant in
   this stage"* (rule (26)), because `Sema::foldInitialConstant` accepted only
   a bare literal.
2. An integer literal was not rescaled to the declared type's scale.
   `DECLARE a FIXED DECIMAL(5,2) INITIAL(5)` stored `0.05`, not `5.00`: the
   INITIAL path read the literal's raw value while the assignment path (which
   converts to the target type) was already correct.

**Decision.** A typed constant folder, `src/constfold.{h,cpp}`, computes a
constant numeric expression exactly and folds it.

*What folds.* `+`, `-` and `*` of constant operands — the three MULTICS folded,
and the two IBM folds — plus a leading unary sign. A division never folds: PL/I
raises ZERODIVIDE when the divisor is zero, and folding would remove that
condition. This is the plan's rule 2 and MULTICS's reason for it.

*Type-directed.* The value is computed at the scale the operands imply — the
larger of the operand scales for `+` and `-`, the sum of them for `*`
(ADR-006) — which is exactly the scale of the expression's result type, so the
folded constant is the value the runtime path produces. The rescale rounds
half away from zero, the rule the runtime rescale uses
(`src/irgen.cpp:9511`, Y33-6003).

*Never removes a condition.* A value that does not fit the result type's
precision, or that does not fit its storage width, is not folded: the runtime
path stays, and the SIZE condition it would raise still fires. The same guard
covers the operands, because the runtime path converts each operand to the
common type and traps when one does not fit.

*Where it is used.* `Sema::typeExpr` folds a constant `+`, `-` or `*` in any
expression; `Sema::foldInitialConstant` accepts a constant *expression* for
`INITIAL` and `VALUE`, and expresses an integer literal as a `DEC` literal
when the target type carries a scale, so the declared scale is applied.

**Consequences.** `INITIAL` and `VALUE` now accept constant expressions, which
is what PL/I rule (26) asks for and what the plan's B2 was for. The
integer-literal scale bug is fixed: `INITIAL(5)` into `FIXED DECIMAL(5,2)`
now stores `5.00`. The fold of a general expression is *IR-neutral* — the
runtime path computed the same value with the same width, and LLVM folded it
identically — so the change adds a capability, not a new code shape.

The result type's *precision* is deliberately **not** the plan's rule
(`max(p1-q1, p2-q2) + max(q1,q2) + 1` for `+`/`-`, `p1+p2` for `*`). The
repo's `arithResultType` uses a precision as a *storage hint* (15 or 31), not
as a declared precision, and the plan's rule would narrow an intermediate below
the width the runtime path uses — `99999999.99 + 0.01` has a plan precision of
9, whose raw value overflows the i32 the repo would allocate for it. The
scale rule, which is the part that decides the *value*, is adopted as is.

`tests/core/decimal_const.pli` is the gate: it compares each folded value with
the runtime computation of the same expression, checks the scale of the stored
value, checks the integer-literal rescale, and — the negative test the plan
asks for — requires `1.0 / 0.0` still to raise ZERODIVIDE, which fails if the
division is ever folded.


---

## ADR-241 — Constant-argument built-in lowering: search tables, constant `REPEAT`, and `VALUE`-constant equivalence

**Context.** The plan's WS-B3 asks for the *constant* case of the string
built-ins. IBM states the conditions per call site, not per built-in: `VERIFY`
takes the first argument fixed-length and the second constant, `TRANSLATE` the
first fixed-length and the second and third constant, `REPEAT` the second
argument constant (`mvs:26023-26045`), and a `VALUE` constant and the literal
it stands for must produce *identical object code* (`zos:23492-23505`).
MULTICS's implementation of the same idea is a compile-time translate table for
`VERIFY`/`SEARCH` with a constant third argument
(`bound_pl1_.4.s.archive/compile_exp.pl1:1348-1380`) and the recognition of
`REPEAT(x,'c')` so the size is known at compile time (`compile_exp.pl1:482-485`).

The repo lowered `VERIFY` and `SEARCH` to a byte-at-a-time double loop — an
`O(n·m)` scan — and `REPEAT` to a loop that copies one character per
iteration. It also kept a `VALUE` constant's *storage*: `verify(s, v)` read
the constant's alloca while `verify(s, '0123456789')` read a global, so the
two forms of the same value produced different code.

**Decision.** Three changes, all in the lowering of a *constant* argument.

*One — the membership table.* `VERIFY` and `SEARCH` whose alphabet argument is
a character literal lower to a 256-entry table: entry `c` is 1 when the
character code `c` is in the alphabet. The scan of the alphabet becomes one
lookup per character, so the cost is `O(n)` rather than `O(n·m)`. The table is
a module-level constant named `pli_search_table`, one per distinct alphabet
and reused by every call site that uses it — the same shape MULTICS built at
compile time.

*Two — the constant `REPEAT`.* A constant string repeated a constant number of
times is itself a constant string: the text is built at compile time, so the
result is a constant instead of a runtime loop with a buffer. This covers the
plan's case (a constant character, which the plan proposed to lower to
`llvm.memset`) and more: a constant fold needs no memset at all, because
there is no run-time copy to make.

*Three — the `VALUE`-constant equivalence.* A use of a `VALUE` constant lowers
to the value it stands for, so a use of the constant and a use of the literal
produce the same code. The substitution is only made when the constant holds
*exactly* the literal: a character or bit string of the declared length, so
the stored value is the literal's text with no padding. A `CHAR(20)
VALUE('abc')` holds 'abc' blank-padded to twenty characters, which is not the
literal 'abc', so it keeps its storage.

**Consequences.** `verify(s, v)` and `verify(s, '0123456789')` now produce
identical IR — measured, not asserted: the two lowerings are byte-identical
once the value numbering is normalised away. A `VERIFY` against a constant
alphabet is `O(n)` instead of `O(n·m)`, and a constant `REPEAT` is a constant
instead of a loop.

Two guards keep the plan's architectural constraints intact.

*The differential oracle survives.* Every one of the three is gated on the
lowering policy, so `--experimental-lowering=runtime` still reaches the
library path and the two paths can still be compared. This is why the
constant `REPEAT` was **not** folded in the HIR lowering, where it would have
bypassed the policy: the first attempt did exactly that and broke
`tests/ir/w3_clipping_rt`, whose whole purpose is to assert that the runtime
call is still made. The fold therefore lives in the inline lowering path, and
the policy is consulted there.

*Decisions stay outside `irgen.cpp`.* The text-building decision for the
constant `REPEAT` lives in `src/irgen_decisions.cpp` (`pli::foldRepeatText`),
which is the module ADR-260 created for exactly this purpose.

The `VALUE` substitution is deliberately narrow — character and bit strings
whose declared length matches the literal. A numeric `VALUE` constant is not
substituted: its declared precision and the literal's differ, so the two forms
would not produce the same code, which is the property IBM requires. A
`VALUE` constant passed as a *by-reference* argument also keeps its storage:
the callee can write to it, and substituting the value would turn that write
into a write to a module-level constant.

`tests/ir/search_table.pli` asserts the table global and that no
`pli_verify`/`pli_search` call remains; `tests/ir/value_const_equiv.pli`
asserts that the scan never reads the constant's storage and that both forms
share one table; `tests/core/search_const.pli` checks that the table path and
the byte-scan path (a variable alphabet) agree exactly, and passes unchanged
under `--experimental-lowering=runtime`.

**Rejected.** *Folding the constant `REPEAT` in the HIR lowering.* It is the
natural place for a fold, but it sits below the lowering policy, so it would
remove the library path from the oracle — and it did, until the fold was moved
into the inline path. *A membership table for `TRANSLATE`.* `TRANSLATE` maps
each character through a 256-entry table already; a constant alphabet would
only let the table be built at compile time, and the win is smaller than for
the search operations, whose inner loop is the whole cost.
*Substituting a numeric `VALUE` constant.* Its declared precision and the
literal's differ, so the substitution would not deliver the identical-code
property it exists for.


---

## ADR-260 — A PL/I-specific decision layer, reported by `--print-facts`

**Context.** The PL/I compiler makes decisions that no C compiler makes: which
built-in is lowered inline against which `pli_*` library call, whether a range
check is proved away or kept, whether a procedure is pure enough to be
`readnone`, which variables the ON-unit can reach. Those decisions are the
whole subject of the optimization plan, and until now they were *invisible*: the
IR showed the consequence but never the reason, so a reviewer could not tell a
missed optimization from a deliberately rejected one.

The repo already had a reporting gap it could not fill: `--experimental-lowering`
selects a lowering per operation, but there was no way to ask "which path did
this program actually take?" — the answer had to be read out of the IR by hand.

The repo's own layering made the gap worse. `IRGen` is the only LLVM-aware
component (ADR-002), so every PL/I-specific decision lands in `src/irgen.cpp`
— already 12,185 lines. Adding the decision logic there would make it worse,
and the plan's constraint C2 ("no custom LLVM passes; decisions live outside
`irgen.cpp`") says a fact must reach LLVM as an attribute, metadata, or a
call-site hint, never as a pass.

**Decision.** Two parts.

*One.* The decision layer is its own translation unit, `src/irgen_decisions.{h,cpp}`,
holding the `pli::FactStore`: a record of what the compiler decided, and the
report `--print-facts` prints. It is pure data — no LLVM types, no IR — so a
decision can be read in a test without a backend. `IRGen` holds the store and
*records* into it; it does not decide anything the store then reports, so the
report always agrees with the code that produced it.

*Two.* `--print-facts` runs the front end and the lowering, prints the report,
and stops — no object, no link, exactly like `--print-hir`. The report is one
fact per line:

```
; pli facts
module
  lowering: auto
  checks: size off subscript off zerodivide on conversion on
proc PFACTS
  builtin index -> llvm x1
```

The module block states the lowering policy (the base mode plus any
per-operation override) and the check state. Each procedure block lists the
built-ins it called and the path each took, counted per call site.

**Consequences.** The decision layer is now inspectable from the command line,
which is what the plan's "measure, then act" culture needs: a claim like "the
inline form is never chosen" is checkable with one command instead of an IR
diff. `tests/driver/print_facts.sh` is the gate — it asserts that the dump
follows the flags, so the report cannot drift from the behaviour it describes.

The report is deliberately *sparse*: a fact appears only once the compiler
computes it. At this point that means the lowering policy, the check state, and
the built-in paths; purity verdicts, alias classes, folded subobject
identities, decimal result types, and elided checks arrive with the workstreams
that compute them (the plan's WS-A, WS-B, WS-E, WS-I). An empty section is
therefore never printed — the absence of a fact is the absence of the analysis,
not a zero.

The store lives outside `irgen.cpp` so that the plan's later extraction of a
LLVM-free fact/decision module is a file *move*, not a refactor. The numbering
skips 234-259: the optimization plan allocates those to its own techniques, and
an ADR number is never reused.

**Rejected.** *Printing the facts from `irgen.cpp`.* It would have been a few
lines shorter, but the report is not IR generation, and putting it in the one
LLVM-aware file makes the monolith the constraint was written to prevent.
*Recording a reason string per call site now.* The reason belongs to the
per-call-site predicate the plan's WS-K2 introduces; inventing a placeholder
reason here would be a field with one useless value. *Emitting the facts as
LLVM metadata.* They would then only be visible in the IR, which is exactly
where the reader is not looking.


---

## ADR-261 — The struct-mirror gate: PL/I and C structures must agree on layout

**Context.** PL/I structures are passed to C by pointer, so the two layouts
must agree byte for byte: a member at a different offset, or a structure of a
different size, is a silent data corruption, not a compile error. The repo
had one layout test — `tests/multimodule/unaligned.*`, which pins the
UNALIGNED layout against a packed C struct — but nothing that pins the
*default* ALIGNED layout, and nothing that would catch a change to the
layout rules themselves.

`design-docs/OPTIMIZATION.md` §4.3 called for a struct-mirror gate: *"This is
the parity gate for every layout-affecting change."* It was still open, and
the optimization plan makes it urgent — three of its workstreams change the
layout or the aliasing of a structure (the padding invariant, the whole-array
memcpy, the alias taxonomy), and each of them must be able to say "the layout
did not change".

Asking the compiler directly was not possible: PL/I's `SIZE` attribute (the
offset of a member within its structure) is not implemented, and `DECLARESIZE`
returns the *sum* of the member sizes (ADR-207), which is 17 bytes for a
structure whose real — and C `sizeof` — size is 20. So neither enquiry can
be the oracle.

**Decision.** `tests/driver/struct_mirror.sh` asserts three things about one
deliberately padded structure (`{i32, i8, i32, [8 x i8]}`, size 20, with a
hole between the byte member and the word that follows it):

1. **Layout.** The LLVM type of the PL/I structure and the type of the C
   structure must be the same. Both go through LLVM's layout algorithm on the
   same data layout, so identical types mean identical size *and* identical
   member offsets — the whole layout contract in one comparison, and it needs
   no PL/I enquiry at all.
2. **Interop.** C writes every member at its own offsets and PL/I reads them
   back at its own, and the other way round. A layout change shows up as a
   wrong value rather than as a matching string, so the gate cannot be
   satisfied by a coincidence in the type spelling.
3. **Vectorization.** The `-O2` loop over the structure must vectorize in the
   PL/I build exactly when it vectorizes in the C build. The PL/I IR comes
   from `--keep-ll`, which writes the module *after* the optimization
   pipeline has run, so both sides are compared as optimized IR.

**Consequences.** The gate is a per-commit check for every layout-affecting
change. It needs no compiler change: `--keep-ll` already emits the optimized
IR, and the C side is plain `clang -emit-llvm`.

It also produced a finding rather than a closure: `DECLARESIZE` reports 17
for the mirrored structure where the storage is 20 bytes, because
`staticStoreBytes` sums the member sizes without the alignment padding
(ADR-207). That gap is **not** fixed here — it is a question of PL/I
semantics for a different ADR, and the plan's rule is to fix one thing at a
time. The gate does not depend on it: the IR type gives the exact size, and
the interop gives the exact offsets.

The mirrored structure has a hole on purpose. A structure whose members need
no padding would agree with C whatever the compiler did with the padding
rules, so the gate would prove nothing about the rule it exists to protect.

The array in the gate holds **512** elements, and that number is a finding
rather than a choice: an array of the padded structure cannot be vectorized
(stride 20), so the optimizer fully unrolls the loop and then splits the
array into per-member slices — and the result is a **quadratic** compile. The
same program with 4096 elements took 25 seconds and with 20000 took seven
minutes; 512 elements compiles in two. The gate needs only enough elements
for the vectorizer to engage on the compact structure, so it stays small. The
quadratic behaviour itself is a separate matter and is not fixed here.

---

## ADR-262 — Two benchmark categories, and paired PL/I-vs-PL/I comparisons

**Context.** The benchmark corpus had one measure and one question: is the
PL/I program faster than the equivalent C program? That question answers the
C-parity campaign and nothing else. The optimization plan's workstreams are
about costs a C program does not have — the price of a range check, of an
ON-unit dispatch, of decimal scale reconciliation, of a bit-field test, of a
constant-offset concatenation, of list-directed item marshalling, of alias
uncertainty. A C twin cannot price any of them: the C program simply does
not have the feature.

So the corpus needed a second kind of measurement, and the plan's gates are
stated in those terms: *"check-heavy code within 1.5x of check-free code"*,
*"the ratio improved or the item is closed with the profile recorded"*.

**Decision.** Two things.

*One.* The corpus is split into two categories, by directory:

- `benchmarks/ir/` — the C-parity corpus. Generic workloads with an
  equivalent C program; the ratio measures the LLVM pipeline's output. Its
  **geomean is the project's acceptance gate**, and it is now computed and
  reported over the `ir` corpus alone.
- `benchmarks/lang/` — the PL/I-language corpus. Seven benchmarks that
  exercise PL/I semantics, each with a C twin for reference. Their ratios are
  reported on their own and never enter the `ir` geomean.

The split is a directory split, so the category is visible in the tree and in
every path, not a tag in a table.

*Two.* The harness gains **paired comparisons**: the same PL/I source
compiled two ways, compared against each other. `PAIRS` names a benchmark, a
label and a flag set for each side; the runner compiles both at `-O2`, runs
both, and reports the B/A median ratio. The two builds must print identical
output — a pair whose builds disagree is a bug, not a measurement.

**Consequences.** A PL/I-only cost can now be priced directly, and the
acceptance gate keeps its meaning: adding PL/I-specific benchmarks to the
`ir` corpus would have moved the geomean for reasons that have nothing to do
with C parity.

The first pair is the M7 criterion — `checks_on` compiled with and without
`--size-checks --subscript-checks`. The measurement is recorded in
`docs/OPTIMIZATION-BASELINE.md`: **1.82x**, so check-heavy code is
*not* within 1.5x of check-free code and the plan's WS-I1 stays open.

The mechanism is the general one: a later pair can compare two *passes*
rather than two flag sets, which is what the plan's "with vs. without a pass"
calls for.

**Paths.** The corpus moved, so a path that named a benchmark file now names
it one directory deeper (`benchmarks/collatz.pli` is
`benchmarks/ir/collatz.pli`). The working documents that carry runnable
commands were updated. ADR-233's text still says
`benchmarks/io_throughput.pli`, and it stays: an ADR is immutable, so the
correction is recorded here rather than by editing the ADR — the same rule
that applies to ADR-231's `PLIC_ENABLE_MLIR` name drift.


---

## ADR-263 — The ON-unit context slot is allocated in the entry block

**Context.** A program whose condition traps inside a loop crashed with a
segmentation fault — but only at `-O0`, `-O1` and `-O3`, never at `-O2`. The
optimizer hid it, which is why it survived: `emitCondTrap` allocated the
slot the ON-unit dispatch reads its context pointer from with an `alloca`
*in the trap block*:

```llvm
zd.trap.1:
  %zd.ctxslot = alloca ptr, align 8
```

An `alloca` in a block that runs more than once grows the stack without
bound — LLVM's backend does not release it until the function returns. Every
trap leaked 16 bytes, so a loop trapping 600k times asked for 9.6 MB and
overflowed the default 8 MB stack. At `-O2` mem2reg promoted the slot to a
register and the leak disappeared, which is why the bug looked like an
optimization-level quirk rather than a defect.

It was not new: `benchmarks/ir/on_conditions.pli` had been failing at `-O0`
in every benchmark run, reported as `PL/I RUN FAILED`, and nobody had read
the line.

**Decision.** The slot is allocated in the function's entry block, using the
`entryAlloca` helper the rest of IRGen already uses for the same reason.

**Consequences.** A trapping loop now behaves the same at every optimization
level, and `on_conditions` runs at `-O0` as it always should. The fix costs
nothing at runtime: the slot is still one pointer-sized stack slot per
function, and it is now allocated once instead of once per trap.

`tests/driver/on_trap_loop.sh` is the gate: it traps a million times at
`-O0`, `-O1`, `-O2` and `-O3` and requires the same answer at every level.
The million is well above the ~512k traps that overflow an 8 MB stack, and
well above the ~64k that overflow the 1 MB stack Windows gives a thread, so
the test fails on the old code on every platform.


---

## ADR-264 — Infer and export PL/I procedure memory effects

**Context.** MULTICS's PL/I compiler carried a purity bit on every symbol
(`symbol.reducible` / `symbol.irreducible`) and an `aliasable` bit beside it
(`optimizer.pl1:212-232`), and used both to decide what an optimizer had to
assume about a call. The IBM lineage reached the same place from the other
side: a procedure that raises no condition, establishes no ON unit and
escapes nowhere is safe to treat as a pure function
(`zos:23423-23445`).

LLVM has no such bit. Every call is opaque: the optimizer must assume it
reads and writes all memory, so a load cannot cross it, a store cannot sink
past it, and a local cannot be kept in a register across it. The PL/I facts
that would relax that assumption are invisible to LLVM unless they are
stamped onto the IR.

**Decision.** The compiler now infers, for every internal PL/I procedure,
what it can do to memory, and stamps the verdict on the function as an LLVM
memory attribute.

The analysis lives in `src/irgen_decisions.cpp` — outside `irgen.cpp`, per
the plan's C2 — and returns a verdict, never IR. The verdict reaches LLVM
only as a function attribute, per the plan's C1: there is no custom pass, and
a PL/I-specific notion that LLVM cannot express as an attribute is dropped
with a note in `--print-facts` rather than given a pass of its own.

The verdict is one of five promises, from strongest to weakest:

| verdict | LLVM attribute | meaning |
|---|---|---|
| `None` | `memory(none)` | touches no memory at all |
| `ArgRead` | `memory(argmem: read)` | reads only memory reachable from its pointer arguments, writes none |
| `ArgReadWrite` | `memory(argmem: readwrite)` | reads and writes only memory reachable from its pointer arguments |
| `Read` | `memory(read)` | reads any memory, writes none |
| `Unknown` | none | may read and write anything — no promise |

**How the analysis decides.** Every access the procedure's body makes is
classified by where it lands, seen from the caller:

- *Frame* — the procedure's own automatic storage. Invisible outside the
  call, so it constrains nothing. (LLVM's own attribute inference treats
  allocas the same way: the LangRef says it is "always valid to read and
  write allocas" under `memory(none)`.)
- *Arg* — reachable from one of the procedure's pointer arguments: a
  by-reference parameter, a static link, or the hidden result pointer of a
  structure-valued function.
- *Other* — everything else: a global, a `BASED` variable, a `DEFINED`
  overlay, a `CONTROLLED` generation, a locator-qualified reference, or an
  unknown call.

A procedure that establishes an ON unit is opaque: the unit may run at any
point and may write anything the establishing block can see. A procedure
whose *name* is assigned or passed as an argument is opaque for the same
reason MULTICS gave (`function.pl1:366`): it can then be called — or run as
a handler — from a context the compiler cannot see.

**Three corrections to the plan's sketch.** The plan's A1 sketch proposed
`readnone` for a procedure that "reads only its own parameters and
constants". That is unsound here, because PL/I parameters are by reference
by default: reading a parameter is a read through a pointer argument, and
`memory(none)` forbids exactly that. The ladder above is the sound version —
`memory(none)` only where no pointer is read at all.

The plan's A2 table stops at the procedure's own ON unit. It misses the
*ancestor* case: a procedure called while its caller's ON unit is active can
dispatch to that handler, and the handler may write outside its own frame.
The analysis therefore tracks which conditions a procedure can raise, per
condition key, gated on the checks the driver enabled — a check that is off
cannot raise a condition, so it cannot dispatch to a handler. The trap path
only matters when the unit establishes a handler for that key: with no
handler, `emitCondTrap` emits an abort and `unreachable`, so the path never
returns and says nothing about the function's effects when it does.

The plan's A2 table also lists "the procedure is EXTERNAL" as opaque. Read
literally that would make every top-level procedure opaque, since a
top-level procedure in PL/I is externally linked. The MULTICS and IBM rows
it cites (`symbol.external` → `aliasable`) are about *variables*: an
EXTERNAL variable is module-wide storage and may alias anything. That is
what the analysis implements — writing an EXTERNAL variable is an *Other*
write. A procedure whose body is in this unit has knowable effects,
whatever its linkage.

**Consequences.** `--print-facts` now reports each procedure's verdict and
the reason it is not stronger:

```
proc PURE
  effect: none (touches no memory)
  control: nounwind willreturn
proc READER
  effect: argmem-read (reads its arguments)
proc WRITER
  effect: argmem-readwrite (writes its arguments)
proc GUARDED
  effect: unknown (establishes an ON unit)
```

`--no-memory-effects` turns the inference off, so every call keeps LLVM's
default effects. It exists so a benchmark can measure what the inference is
worth against the same program.

`tests/ir/purity_attrs.pli` is the gate: the IR must carry
`memory(none)`, `memory(argmem: read)` and `memory(argmem: readwrite)` on
the three procedures that qualify, and the procedure that does I/O must
carry none at all. `tests/core/purity.pli` asserts that the values the
program computes do not change.

**`nounwind` and `willreturn`, and the rules that keep them honest.** The
plan's A1 sketch proposed both; they are claimed now:

- `nounwind` — the procedure makes no call whose unwinding the compiler does
  not know. A built-in counts as an unknown call, because it may lower to a
  runtime call. So does a call to an external entry, an entry variable or a
  task, and so does a conversion, which can lower to a char-to-fixed helper.
  A condition that some ON unit in the program handles counts too: the
  handler runs inside the raising procedure's frame, so its unwinding would
  be that procedure's. A trap that no handler catches does *not* disqualify
  it — the abort functions are `noreturn` runtime functions and the dispatch
  functions are in the audited table.
- `willreturn` — the procedure always returns. A `STOP` ends the program, a
  `GO TO` can jump backwards, a `DO WHILE` or `DO UNTIL` has no bound, a
  `DO` whose increment can be zero at run time never reaches its limit, and
  a procedure that can reach itself has no proven bound; each of those rules
  the promise out. A procedure that can raise a condition is excluded too:
  with no handler established the trap aborts, so the call does not return.

The analysis also has to say *which* operations can raise. Only the
arithmetic operators raise SIZE (a comparison or a logical operation emits
no trap), negation of a fixed value raises it (the most negative value
overflows), and a character assignment raises it (truncation). Being
conservative here is not free: treating every binary operator as arithmetic
would cost the promise for every procedure that contains an `if`.

Together with a memory effect, the three attributes are what let LLVM
speculate a call: `isSafeToSpeculativelyExecute` wants a call that only
reads memory, cannot unwind and always returns. That is what lets the
optimizer hoist a pure call out of a loop.

**A review pass found four holes, all closed.** The first version claimed
the two attributes from a walker that (1) ignored a procedure that calls
itself — an unbounded recursion returns no more often than an endless loop;
(2) ignored a conversion, which can lower to a runtime helper; (3) treated
every binary operator as arithmetic, so a comparison raised SIZE that no
trap backs; and (4) missed the SIZE trap that negation of a fixed value
emits. It also had no fallback for an HIR kind it did not model. The walker
now marks every procedure on a call-graph cycle as "may not return", treats
a conversion as an unknown call, raises SIZE only for the operators the
code generator traps on (and for negation), and marks any unmodelled
statement or expression opaque instead of ignoring it.
`tests/ir/purity_attrs.pli` pins each verdict, including a recursive
procedure that keeps `nounwind` but loses `willreturn`.

**The measurement, and what it says.** `benchmarks/lang/pure_call.pli` calls
a top-level helper in a hot loop, with a loop-invariant argument so that the
call is one the optimizer could hoist. The paired comparison (the same
program with and without `--no-memory-effects`) measures **1.00x** — no
difference: three isolated runs gave 60.78/60.87 ms, 60.03/60.01 ms and
59.98/59.95 ms.

That is the plan's own gate outcome, and it is worth stating plainly:
**LLVM's inliner already specializes the helper**, so the promise the
attribute makes is redundant in exactly the shape the plan proposed as the
witness. The inference is not free of value, but the value is *latent*: it
matters for a callee LLVM does not inline, and the corpus has no such case
today. The attribute is still the right thing to emit — it is correct, it is
cheap, and it is the only channel by which a PL/I fact can reach the
optimizer (C1) — but the honest verdict on the *witness* is that the
optimization it was supposed to unlock is already delivered by the inliner.

**Where the attribute would actually pay.** The reason the witness shows
nothing is sharper than "the inliner absorbs it": **LLVM infers the memory
effects of any callee whose body it can see**, from the body itself. For
such a callee the compiler's own inference is redundant, however good it is.
The inference is therefore only ever worth something for a callee whose
body the optimizer *cannot* see — a procedure in another compilation unit,
compiled separately, whose only description to the caller is the set of
attributes on its definition. That is the shape MULTICS and IBM worked in
(separately compiled modules), and it is the shape the next measurement
should use. In a single-module program the attributes are a correctness
statement and a diagnostic, not a speedup.

---

## ADR-265 — The PL/I alias taxonomy as the single source of `noalias` claims

**Context.** ADR-212 gave a plain `AUTOMATIC` local a per-function
`!alias.scope` / `!noalias` pair, so LLVM could hoist loads and vectorize
loops over disjoint locals. The decision about *which* declarations qualify
was an ad-hoc chain inside `allocaLocals`:

```cpp
if (!s->isBased() && !s->controlled && !s->isStatic &&
    !s->definedBase && s->kind == Symbol::Var) {
```

That chain is a taxonomy written in the wrong place: it is a list of PL/I
storage classes, spread across a condition that also has to be kept in step
with every future construct that can alias. IBM's list is the normative one
(`mvs:24678-24684`): an aliased variable is any variable whose value can be
modified through a name other than its own — DEFINED overlays, the bases of
DEFINED variables, parameters, arguments, based variables, and variables
whose address an external procedure knows. MULTICS's `aliasable` bit
(`optimizer.pl1:212-232`) says how the compiler detects them.

**Decision.** The taxonomy is now one function, `pli::aliasClass`, in
`src/irgen_decisions.cpp` — outside `irgen.cpp`, per the plan's C2 — and
`allocaLocals` consults it instead of carrying its own list. Every future
`noalias` claim is checked against the same function.

The three classes are:

- `Disjoint` — owns its storage; disjoint from every other declaration. Only
  these get a `!alias.scope`.
- `Shares` — may share storage with another declaration: a DEFINED overlay,
  CONTROLLED storage (the generation stack), module-wide storage (EXTERNAL,
  STATIC), a parameter (the caller's storage, or a copy), a procedure name,
  and an ENTRY VARIABLE (a procedure value that can be called from anywhere).
- `Unknown` — may point anywhere: a BASED variable, whose storage is
  wherever its locator points.

The *base* of a DEFINED variable is not marked, though IBM's list names it:
the base is a plain AUTOMATIC that owns its storage, and every access made
through the overlay carries no `!alias.scope`, so the metadata never says
anything about those accesses — an access without a scope may alias any
access, which is LLVM's default answer. Marking the base as well would cost
a scope and buy nothing.

**What changed.** One row: an ENTRY VARIABLE no longer gets a
`!alias.scope`. The plan's table lists it among the things that alias
everything, and the ad-hoc chain let it through because it is a `Symbol::Var`
that is neither based, controlled, static nor a defined overlay. The cost is
one lost scope; the gain is that the taxonomy and the code agree.

**Two rows the plan lists that this compiler does not need.** A STATIC
declaration is AUTOMATIC storage here (`sema.cpp:425` — "Explicit STATIC is
accepted and treated as AUTOMATIC for now"), so the STATIC row of the
taxonomy only ever fires for an EXTERNAL variable; `tests/core/
alias_static.pli` guards the row for when STATIC becomes real storage.
The plan also lists "the address of the variable is taken" as aliasing.
It does not, for the claim ADR-212 makes: that claim is about *storage
objects* — "this local's storage is not that local's storage" — and a
local whose address is taken still owns its storage. What the address does
is make the storage *reachable* from elsewhere, and the accesses made
through it are not annotated at all (`storeScalarTo` is called without an
alias symbol for a locator-qualified target), so LLVM keeps its default
answer for them. An earlier draft of this analysis got this wrong in the
opposite direction and claimed `memory(none)` for a procedure that read its
by-reference parameter; the IR test caught it.

**The gate, and what it found.** The plan's gate for A4 was: "a loop that
writes a local and reads a STATIC each iteration. If LLVM already keeps them
apart, close without a diff and record the result."

LLVM already keeps them apart. `opt -passes=aa-eval` on a module with an
alloca and a global reports **NoAlias** for the pair — the alloca's
storage cannot be the global's. So the *positive* direction A4 was after, a
local's `!noalias` scope covering the globals as well, buys nothing:
BasicAA already answers the question. That part of A4 closes without a
diff, and the result is recorded here.

What remains is the taxonomy itself and the guards: `tests/core/
alias_static.pli` and `tests/core/alias_entryvar.pli` are the litmus pair
for the rows this compiler can express. Neither can fail today — a plain
AUTOMATIC local really does own its storage — and that is the point: they
are the tests that fail if a future change widens the `!noalias` claim past
what the taxonomy allows.

---

## ADR-266 — An opt-in, flow-sensitive "used before set" warning

**Context.** MULTICS diagnosed a variable that no assignment anywhere in the
program stores to (error 307, `assign_storage.pl1:277-302`). Its `symbol.set`
bit is set by any store, wherever it appears, so the check is
flow-insensitive: a store on one branch silences a read after the merge, which
is exactly the mistake the diagnostic exists to catch. IBM has no equivalent
(`RULES(NOUNREF…)` reports the opposite direction, ADR-238 in the plan), so
this is a quality feature, not a performance one — the plan's WS-A5.

**Decision.** `--warn-unset` runs a definite-assignment walk over each
procedure's AST after sema, in `src/sema.cpp` next to the other whole-body
checks. A read is reported when a path can reach it with no store; the
variable is then treated as set, so one mistake gives one diagnostic. Branch
joins intersect the two branch states, and a branch that does not fall
through (a `RETURN` or `STOP`) contributes nothing to the join. A `DO` body is
walked once, so a read that is reachable on a first iteration is reported, and
a zero-trip loop leaves the entry state alone; `DO UNTIL` runs its body at
least once. A block's automatics are dropped at `END`, because they are
created on entry.

What counts as a store besides an assignment:

- a bare variable passed to a call — it may be an output parameter; MULTICS
  sets `passed_as_arg` for the same reason;
- `GET`/`READ INTO` targets, and `PUT STRING(x)` for `x`;
- `ALLOCATE` for the variable it creates.

The variables checked are AUTOMATIC locals with no initializer. Parameters,
STATIC and EXTERNAL storage, CONTROLLED, BASED, DEFINED, structures, FILE,
ENTRY VARIABLE, CONDITION, VALUE and implicit declarations are skipped, as is
a variable whose address is taken with `ADDR(x)` (a callee can write through
the pointer where the walk cannot see it). A procedure containing a `GO TO`, a
label or an alternate `ENTRY` is skipped entirely: the walk has no CFG to join
on, and a warning is better withheld than wrong.

**Consequences.** The check is off by default, because the corpus is not
warning-clean, and a warning does not fail the build (only errors do). Four
conservative answers are accepted:

- a read guarded by a first-iteration test (`if i > 1 then put list(x);` before
  `x = 1` in the same loop) is reported although no execution reaches it
  unset — the analysis is per-iteration, not a per-statement fixed point;
- a whole array is one variable, so a store to one element silences reads of
  any other element;
- a `STATIC` declaration is reported today: this compiler stores STATIC as
  AUTOMATIC (ADR-265 records the same gap), so the warning describes what the
  code actually does, and the existing filter stops it the day STATIC becomes
  real storage;
- `ADDR(x)` suppresses the diagnostic for `x` outright rather than tracking
  what the pointer is passed to.

**Test.** `tests/driver/uninit.sh` — the warning is absent without the flag,
appears with it, and stays quiet for the storage and call shapes above; the
one-branch case warns and the two-branch case does not.

**Rejected.** A flow-insensitive check (MULTICS's form — it misses the
one-branch case). Extending LLVM's `-Wuninitialized` (it sees IRGen's allocas,
not PL/I's storage classes, and the mapping is the whole problem). Reporting
every uninitialized read path separately (one diagnostic per variable is what
a programmer acts on).

---

## ADR-267 — A procedure's promise travels to the module that calls it

**Context.** ADR-264 infers what a PL/I procedure can do to memory, and
proves `nounwind` and `willreturn` beside it. The measurement in
`docs/OPTIMIZATION-BASELINE.md` §3.1 says exactly how much that is worth: in
a single module, **1.00x** — where the optimizer can see the callee's body it
infers the same facts itself — and across a compilation unit, **1.00x** again,
because the attributes sit on the *definition*, in another object file, and
the caller's declaration carries none. The same program with the callee in the
caller's own unit runs **three times faster**. So the promise is worth 3x and
reaches nobody.

PL/I has an answer for this, and it is not inference. IBM's module interface
carries a *declared* promise — `REDUCIBLE`/`IRREDUCIBLE`
(`zos:23423-23445`) — and MULTICS's compiler, which inferred the same fact
whole-program (`symbol.reducible`/`symbol.irreducible`), could afford to
because it compiled everything at once. Separate compilation needs a
channel.

**Decision.** A module publishes what its external procedures promise, and the
module that calls them consumes the publication:

- `--emit-effects=FILE` writes the verdict for every external procedure of
  the module: one line per procedure, the name, the digest of the signature
  the promise was published for, the memory-effect token (`none`,
  `argmem-read`, `argmem-readwrite`, `read`, `readwrite`), and the control
  promises (`nounwind`, `willreturn`).
- `--effects=FILE` reads such a file and attaches the promise to every
  external declaration in the unit whose name matches **and whose signature
  digest matches**. The declaration then carries
  `memory(argmem: read) nounwind willreturn` and the caller's optimizer can
  hoist the call out of a loop, exactly as it would if it could see the body.

The digest is over the *PL/I* types, not the LLVM ones, so it survives the
other module being rebuilt with a different compiler version. It is what
makes the promise safe to consume: a promise published for a different
signature is not a promise for this call, and the consumer drops it rather
than trusting it. The file carries a versioned header, and a reader that does
not know the version refuses the file instead of guessing at it.

The promise is *proved*, not declared: the file is written by the compiler
that read the callee's body, so nothing is asked of the programmer and
nothing can be promised wrongly. A malformed line is an error, never a silent
skip — a promise that is dropped must not look like one that was never made.
A caller that consumes no file keeps LLVM's default effects: no promise, no
risk.

**What changed.** One file format and two flags; the promise reaches the
caller's declarations, and the optimizer hoists the call. The third pair of
the split benchmark measures it: **189.46 ms → 62.74 ms (0.33x)**, which is
the same speed as the same-unit build (62.09 ms) — the published promise
captures the whole prize.

**Consequences.** The file is a build artifact: a caller that consumes a
stale file gets a stale promise, so the library must be rebuilt before the
caller is. The file is keyed by the PL/I name, so a caller must declare the
procedure under the name the library published — and the digest must agree,
so a caller whose declaration has drifted from the library's gets no promise
at all. Nothing is published for a procedure the compiler could not analyse,
and nothing is published for a nested procedure: only what another module
can link against.

**Test.** `tests/driver/effects_file.sh` pins the publication, the consumption,
the absence of the promise without the file, the dropping of a promise
published for another signature, the refusal of a file that is not a
published-effects file, the program's answer, and the malformed-line
diagnostic.

**Rejected.** A `REDUCIBLE` attribute on the declaration (an extension to
TR 25.084): the programmer would have to promise what the compiler already
proves, and a wrong promise is a miscompile rather than a warning. An
LTO-only answer: LTO exposes the body, which is a different mechanism, and
it needs a single LLVM instance to link. Promising through the object file:
an object file describes a definition, and what is missing here is a
description of a *declaration*.

---

## ADR-268 — One LLVM instance in the process, or the in-process LTO link crashes

**Context.** ADR-225 moved the link in-process: the compiler emits objects and
calls lld itself, with no clang subprocess. The lld driver libraries, however,
are *shared* on a package-manager installation (`liblldELF.dylib` and its
siblings, each linked against the shared `libLLVM`), while the compiler linked
LLVM's **static** component archives. The process therefore held two LLVMs.

That is usually survivable and occasionally fatal, because LLVM's weak
template instantiations coalesce across the boundary: the executable's copy of
a template and the dylib's copy are the same symbol, so lld ended up calling
the *executable's* `AnalysisManager<Module>::getResultImpl` with objects the
dylib had laid out. The analysis manager loads a proxy function pointer from
the object it was handed; the pointer came from the other instance, so it was
garbage, and the in-process LTO link died with SIGSEGV. The compiler was
crashing, not diagnosing — the worst failure mode there is.

**Decision.** The link contains exactly one LLVM, and which one is decided by
the lld the build links:

- a **shared** lld brings the shared `libLLVM` with it, so the compiler's own
  symbols come from the shared library too;
- a **static** lld (the hermetic static toolchain) keeps the static component
  archives, which are the same instance lld was built against.

The macOS exclusion that predated this is gone: brew's `libLLVM.dylib`
exports the C++ API the compiler uses, so the shared path works there too.
The build decides from the lld library it found and from `LLVM_LINK_LLVM_DYLIB`,
and `scripts/bundle_standalone.sh` (the release path) keeps using the hermetic
static toolchain, where the answer is the same by construction.

**Consequences.** The compiler binary is small again (2 MB against 120 MB),
because it no longer carries a second LLVM. The in-process LTO link works on
every supported configuration, so `tests/driver/flto.sh` runs the link+run
legs everywhere instead of skipping them unless the build was pure-static. A
build that mixes the two on purpose still crashes — the decision is the
build's, not the compiler's — so the rule is written where the choice is
made.

**A second bug, found by the first.** `LLD_INCLUDE_DIR` was found by the
configure step but never added to the include path, so `codegen.cpp` could not
find `lld/Common/Driver.h`. It compiled only because the object was older
than the last change to the lld formula; any rebuild of that file failed. The
include directory is now on the target.

**Rejected.** Running the LTO link in a clang subprocess: ADR-225 removed
the subprocess on purpose. Linking lld statically where the distribution
ships only shared lld: not possible. Checking for the mixed case at run time
and diagnosing instead of crashing: the mix is a property of the link, and the
link is under the build's control.

---

## ADR-245 — PL/I string padding invariant: the declared extent is the whole value

**Context.** MULTICS tracked *two* padding predicates (`prepare_operand.pl1:250-305`):

- `padded_ref` — "may this fetch read padding bits?" A fetch of the whole
  declared object may; a fetch of a substring may not, because there may be
  more non-zero bits to the right in the full generation of the string.
- `padded_for_store_ref` — "must this store zero the padding bits?" A store
  of a substring must not, or it would destroy the neighbouring bytes; a store
  of the whole object must.

They are different questions, and MULTICS used the same bits for both until
30 March 1980, when a variable could be stored unpadded but fetched padded.
The modern risk is LLVM's `undef`/`poison` and its freedom to widen loads: a
`load i64` from a three-byte string may read a byte the program never wrote,
and if the program later compares the whole word the result is undefined.

**Decision.** The declared extent is the whole value, and the two questions
stay apart:

- A `CHARACTER(n)` is exactly `n` bytes — `[n x i8]`, with no storage padding
  in the LLVM sense. So "may this fetch read padding bits?" answers *no*, and
  "must this store zero the padding bits?" answers *there are none*.
- A `BIT(n)` is exactly `ceil(n/8)` bytes, and the bits above `n` in the last
  byte are zero. So the fetch question answers *yes, and they are zero* — the
  value cannot depend on what sits next to it.
- The **fetch** side is an address plus a length, never a wider load
  (`IRGen::loadSym`): a string value is fetched by reference, so every read
  is bounded by the value's own length.
- The **store** side is bounded by the declared extent
  (`IRGen::storeCharTo` → `emitAssignCharLLVM`): the copy is
  `min(dstLen, srcLen)` bytes and the tail fill is `dstLen - n` bytes, so a
  store writes the target's length and not one byte more, and a neighbouring
  variable is untouched.

**Audit (the plan's gate asked for one).** The repo was already correct: the
representation is `[n x i8]`, no code path loads a string wider than its
declared extent, and every store is bounded by the declared length. A BIT
substring *assignment* is not implemented at all — it is diagnosed
("SUBSTR first argument must be a character string", rule (123)), not
silently miscompiled. So the item closes as the plan predicted: a documented
invariant plus regression tests, not a fix.

**Consequences.** The invariant is stated where it can be broken: at the type
lowering (`IRGen::llvmTy`), at the fetch (`loadSym`) and at the store
(`storeCharTo`). A future change that widens a string load, or that stores
into a buffer without a length, now contradicts a named rule rather than
silently changing what a PL/I value means.

**Test.** `tests/core/string_padding.pli` (adjacent strings, a substring, a
string inside a structure, a BIT value) and `tests/ir/string_extent.pli` +
`.check`, which pins the extent in the IR: `[3 x i8]`, a three-byte copy, a
zero-byte tail fill, and a fetch that carries the length three.

---

## ADR-246 — Lifetime markers for the string temporaries that die at the call

**Context.** MULTICS's `string_temp` reused or extended a previously
allocated stack temporary instead of allocating a new one
(`bound_pl1_.4.s.archive/string_temp.pl1`, quoted in the plan §3.5). The
modern form of that idea is `llvm.lifetime.start`/`llvm.lifetime.end`: an
alloca in the entry block owns its stack slot for the whole procedure unless
a lifetime marker says otherwise, so without markers every temporary owns a
slot even when the temporaries of different calls are never live at the same
time.

The repo had **no** lifetime marker anywhere. The plan's witness — "a loop
that builds a VARYING string each iteration" — does not apply as written: a
VARYING *variable* keeps its data inside its own alloca (`{i32, [n x i8]}`),
so there is no separate buffer to mark and the slot is already reused. The
temporary that does exist is the one a `CHAR(*) VARYING` parameter needs when
the actual is not a VARYING value: a stack copy of the string.

**Decision.** Mark the stack buffers whose live range ends at the call:

- the by-reference argument dummy (`IRGen::argAddr`),
- the character-expression argument buffer (`cbuf`),
- the `CHAR(*) VARYING` argument copy (`vstar`),
- the NUL-terminated copy a VARYINGZ argument needs (`cstrArg`).

The start marker goes in the block that *uses* the buffer, not in the entry
block: a marker in the entry block would describe a range that ends before
the loop's next iteration uses the buffer. The end marker goes after the
call and after the copy-back of a VARYING argument into the caller's variable
(`IRGen::flushVarWrites`).

**The asynchronous call is excluded.** An async call stores the *addresses* of
the arguments in a heap context and the task reads them from the caller's
frame after the call has returned, so those slots must stay reserved: the
async path drops the markers without ending them (`dropTempLifetimes`).

**Consequences.** The temporaries of different calls share one stack slot.
On the witness — three procedures called with a character expression, in a
loop — the frame shrinks from **112 bytes to 80** (measured with `llc -O2` on
the emitted IR). The PL/I-language benchmark corpus does not move: none of
those programs passes a character expression to a procedure, so there is no
dummy to share. The risk is a use-after-free, so the VARYING-string corpus
and the task programs were run under AddressSanitizer (`-c` plus
`clang -fsanitize=address`): eleven string programs and four task programs,
all clean.

**Test.** `tests/ir/lifetime.pli` + `.check` pins the marker pair around an
argument dummy; `tests/core/varying_param.pli` and
`tests/core/starchar_varying_param.pli` cover the VARYING copy-back path the
markers must not cut short.

---

## ADR-270 — A call's pending effects belong to that call

**Context.** Two mechanisms in the call path defer work to just after the
call: the lifetime markers that end a stack buffer's life (ADR-246), and the
copy-back of a VARYING argument into the caller's variable
(`IRGen::flushVarWrites`). Both were kept in one list on the compiler, and
both lists were flushed by *every* call.

That is wrong as soon as one argument is itself a call. The argument
evaluation happens between the outer call's buffer allocation and the outer
call itself, so the nested call's flush sees the outer call's pending work:
the outer buffer's lifetime ended before the outer call had even filled it,
and the outer call's VARYING copy-back ran before the outer call had run —
the callee's append never reached the caller. The review of ADR-246 found
the first; the second turned out to predate it.

**Decision.** The pending work is scoped to the call that created it. The
scope is the one the argument evaluation already needs — `IRGen::ActualScope`
saves and restores the materialized actuals around a call so that a nested
call does not clobber the outer call's entries — and it now saves and
restores the pending lifetimes and the pending copy-backs the same way. A
nested call ends only its own buffers' lifetimes and copies back only its own
arguments; the outer call's entries survive it and are flushed after the
outer call, where they belong.

**Consequences.** A buffer's lifetime bracket is now exactly the call that
owns it, which is what the markers claim. The VARYING copy-back happens
after the call that produced it, so a callee that appends to its argument
reaches the caller even when a later argument is a call.

**Test.** `tests/core/varying_nested.pli` (the copy-back) and
`tests/ir/lifetime_nested.pli` + `.check` (the bracket: the end marker must
follow the outer call). Both fail on the unscoped code and pass on the
scoped one.

---

## ADR-249 — Outline the ON dispatch into a cold function

**Context.** A raised condition is dispatched in two places. With no handler
for the condition, the trap block is already as small as it can be: a call to
a runtime entry that is declared `noreturn` and `cold`, followed by
`unreachable`. With a handler, the trap block carried the whole dispatch — the
ON stack scan, the switch over the handlers and the handler calls — inline in
the procedure, so the hot function's body carried code that runs once in a
hundred iterations.

MULTICS kept the two apart: `cg_error.pl1` puts the condition path in its own
code, separate from the normal path. The plan's F1 asks for the same shape
here, and `advanced-optimizations` item 7 asks for the trap landing pads to
be split hot from cold. The branch weights that keep the loop contiguous
(B16) were already landed; the split itself was not.

**Decision.** The dispatch of a condition key lives in a function of its own —
one per key, `cold` and `noinline` — and the hot function carries the branch
and the call, and nothing else. The function holds the ON stack scan, the
switch over the handlers, the handler calls and the abort.

One function per key is enough because the handlers of a key are all known
before any procedure body is emitted: `declareOnHandlers` declares them in
its own pass, so the dispatch can be shared by every trap site of that key.
The capture-context slot moves with the dispatch, so the caller's frame no
longer carries it.

**Consequences.** The hot function's body shrinks: on `on_dispatch.pli` (the
ON dispatch benchmark — the handler runs 1% of the time) the function goes
from **432 bytes to 244**, a 44% reduction, and the trap code leaves the hot
function entirely. The timing does not move: the paired PL/I-vs-C ratio is
**0.95x at `-O2`** before and after, which is what the plan's gate expected —
the trap path is one iteration in a hundred, and one more call on it is
invisible. What the split buys is density, not speed: the hot function's
body is the code the loop actually runs through, and it is now half the
size.

The cost is a call on the faulting path, and a `cold` function for the
backend to lay out away from the hot code.

**Test.** `tests/ir/trap_outline.pli` + `.check` pins the shape: the hot
function calls the dispatch, the dispatch holds the scan, the handler call
and the abort, and it is `cold`. `tests/ir/on_trap_weights.check` still
pins that the dispatch's empty-stack edge is weighted cold.

---

## ADR-271 — A by-ref array parameter's storage is not a compile-time-known object

**Context.** WS-G3 proposed describing a PL/I array parameter's shape to
LLVM, so that LLVM could widen the loads it makes through the parameter and
vectorize a loop over it. The repository had no `addParamAttr` call at all,
so the plan's claim was that the description was missing.

The description was implemented and measured: the base pointer of a by-ref
array parameter with a static shape was given
`dereferenceable(declared bytes)`, the parameter's own extent deciding the
size, with `--no-param-attrs` to price it.

**The measurement.** The optimized IR is *identical* with and without the
attribute, and the linked objects are byte-identical. The paired
PL/I-vs-PL/I benchmark measures 0.99x — noise. The reason is structural:
within one compilation unit LLVM sees the call site and the alloca, so it
already knows the shape; and the attribute cannot reach across a module
boundary either, because the ENTRY descriptor grammar accepts only a `*`
dimension, so a fixed-size array parameter cannot cross a compilation unit in
this stage at all. There is no shape for LLVM to be told.

**The soundness reason for the revert.** `dereferenceable` implies
non-null, and PL/I does not give the compiler the guarantee the attribute
would assert. A BASED actual may have a null locator, and the compiler checks
neither the null-ness of a BASED base nor the conformance of an actual with
its dummy: a ten-element actual passed to a four-thousand-element dummy
compiles clean. The declared extent of the dummy is a fact about the
*dummy*, not about the storage behind the pointer.

**Decision.** No shape is claimed for a by-ref array parameter. The rule to
carry forward: **a PL/I array parameter's storage is not a compile-time-known
object** — its extent belongs to the dummy, while the object behind the
pointer belongs to the actual, and the language does not make the second
conform to the first. A future implementation that wants the claim must
first check conformance (and reject a null-based actual), and then only for
the shapes it has checked.

**What this closes.** The two other WS-G items were already in the tree, and
the plan's account of them was stale:

- **G1 (contiguous-array detection)** — the compiler already lowers an
  array subscript to an affine offset: a `CHARACTER(10)` array with bounds
  `0:9` gives `%off = sub i64 %i64, 0` and a single
  `getelementptr inbounds [10 x i32], ptr %A.addr, i64 0, i64 %off`, with no
  multiply. The storage is contiguous by construction, so there was nothing
  to detect.
- **G2 (whole-array assignment as a copy)** — `Sema::expandWholeArrayAssign`
  returns early for identical static plain shapes ("Identical static plain
  shapes ride the aggregate-copy path"), and the IR is a whole-aggregate
  load and store, not a loop. IBM's four conditions are implemented by
  `Sema::wholeArrayStorageOk`, which excludes DEFINED overlays, BASED
  storage, CONTROLLED arrays and dynamic members.

**Test.** `tests/ir/array_stride.pli` + `.check` pins the affine offset and
the absence of a multiply; `tests/ir/array_memcpy.pli` + `.check` pins the
whole-aggregate copy and the absence of a loop;
`tests/core/bad_array_assign_defined.pli` pins the negative case — a
whole-array assignment into a DEFINED overlay is *diagnosed*, not compiled
into a copy that would break the aliasing.

---

## ADR-272 — A list-directed GET FILE reads its characters from a slab

**Context.** WS-H's gate is a profile: *"if the 1.38x is in the file syscall
path (not formatting), the whole matching/descriptor design is the wrong
fix."* The profile says the formatting is not the problem — the list-directed
output path measures **0.79x** against its C twin, i.e. faster than C — while
the file path measures **1.37x**. So IBM's compile-time format/data-list
match (H1), the per-call-site descriptor (H2) and format pooling (H3) would
be aimed at the wrong code.

Splitting the `file_io` benchmark into its phases locates the cost:

| phase | PL/I | C twin |
|---|---|---|
| write, 500 000 records | 40 ms | 30 ms |
| **read, 500 000 records** | **340 ms** | **20 ms** |

The read is 17x the C twin's. Its cause is visible in the runtime: a
list-directed `GET` pulls the record one character at a time
(`rt_next_char` → `pli_plat_fgetc`), and each of those is a locked stdio
call. The stdout path got a slab for exactly this reason (ADR-220); the FILE
path never did.

**Decision.** The characters of a FILE input come from a slab that one `fread`
fills, exactly as the stdout path's writes come from a slab that one `fwrite`
drains.

**The slab belongs to the file, not to the selected stream.** This is the
part that is easy to get wrong. A GET statement unselects the file when it
ends (`pli_get_unselect`), and the characters already read but not yet
consumed must survive that: two tasks reading the same file would otherwise
lose the second half of a record between them, and the record-atomicity the
input lock provides (ADR-233) would be lost with it. So the slab keeps the
FILE it was filled from, and a *different* file starts a fresh slab. Nothing
in the runtime seeks a stream, so a slab cannot go stale behind the
program's back.

**Consequences.** The read of 500 000 records falls from **340 ms to 10 ms**,
and the whole `file_io` program from about **85 ms to about 55 ms** (a clean
A/B of the same two binaries; the benchmark harness on a shared host does not
resolve the difference on its own).

The write phase is left alone: an output slab would have to drain at the
record boundary to keep ADR-233's promise that a record reaches the stream
before another task's record does, so it would buy the 10 ms between the
write phase and the C twin for a change to that promise.

The stdin path still reads a character at a time (`pli_plat_getchar`). The
same slab would serve it, and its read path is slower still (570 ms for the
same 500 000 records), but the measurement that justifies the change is the
file path's, so the change stays where the measurement is.

**Two limits, stated rather than hidden.** The runtime has one global input
stream (`rt_in_f`), so two tasks reading *different* files at once already
raced before this change; the slab inherits that limit rather than adding
one. And a slab belongs to one file, so switching between files discards the
other file's buffered characters — harmless for a conforming program, where
each GET ends on a record boundary, but it is the reason the slab is keyed by
file and not by stream.

**Test.** `tests/driver/file_slab.sh` writes 5 000 records and reads them
back, checking every record and the total — enough records to cross the
8 KiB slab several times, so a refill that lost or duplicated a character
would show. `tests/hardening/task_input.pli` is the gate for the other half:
two tasks reading one file, each record whole.

**One trap for whoever changes this next.** The runtime is linked into the
compiler as embedded bitcode, and `git checkout`/`git stash pop` can restore
a source file with an mtime *older* than the bitcode it produced — so the
build skips it and the binary does not reflect the tree. When a runtime
change appears to have no effect, `touch runtime/*.c` and rebuild.

---

## ADR-273 — A constant `TRANSLATE` folds to a table, and both paths pad the result

*(ADR number: this decision was ADR-264 on the branch that grew it; the memory-effect branch had already taken ADR-264 for a different decision, so it is renumbered here to ADR-273. ADR-232 did the same for a duplicated pair.)*

**Context.** This closes the last rule (123) built-in the plan's B3 names and
records two defects the work uncovered.

`TRANSLATE(s, out, in)` had one lowering for every argument shape: an
`O(n·m)` scan that searched `in` for each character of `s`. When `out` and
`in` are both literals the mapping is a compile-time constant — the same
observation that produced the `VERIFY`/`SEARCH` table in ADR-241 — so it
should cost one load per character.

The differential oracle then earned its keep. `--experimental-lowering=runtime`
and the inline path disagreed on `TRANSLATE('abcxyz', 'XY', 'abc')`: the inline
path produced `XY xyz`, the runtime path `XYcxyz`. The runtime function only
replaced a character when the match fell inside `out` and let it pass through
otherwise; the inline path blanked it. PL/I defines the result as a character
string of the source's length, so a match with no replacement character in
`out` yields a blank — the runtime was wrong.

Running the new `tests/core/translate_const.pli` under the runtime mode then
found a second, worse divergence: a source shorter than the result field left
the tail of the result *uninitialized*. `charTemp()` is a plain `alloca`, so
`TRANSLATE(v, 'XY', 'abc')` with `v` `CHAR(10) VARYING` wrote three characters
and copied seven bytes of stack residue into the target. The inline path only
passed because the stack happened to hold blanks; the runtime build, with a
different frame, printed `XY ` followed by residue. Both paths were wrong: a
fixed-length string result is blank-padded to its declared length, the rule
`pli_trim`, `pli_substr` and the assignment path already follow.

**Decision.** Three changes:

* `pli::translateTableBytes(out, in)` builds the 256-byte map in
  `src/irgen_decisions.cpp` — outside IRGen, so the decision stays testable
  without LLVM (C2). A match at index `j` of `in` maps to `out[j]`, or to a
  blank when `j` is past the end of `out` — that is, `out` is padded with blanks
  to `length(in)` first, which is where the rule is stated once.
  `IRGen::translateTable()`
  builds, deduplicates and caches the global; `IRGen::emitTranslateTable()`
  applies it with one indexed load per character.
* `IRGen` dispatches to the table only when both `out` and `in` are literals and
  the `translate` operation is not forced onto the runtime path by
  `--experimental-lowering`. The source may itself be `VARYING` — sema types
  the result as the fixed `CHAR(length(s))` and the copy reads only the live
  length — so the table serves more call sites than IBM's fixed-length-only
  rule asks for, never fewer.
* Both inline lowerings and `pli_translate` blank-fill the destination from the
  copied length to `dstcap`.

**Consequences.** The table path matches the scan path on every case the tests
cover — values, the blank-pad rule, first-occurrence-wins, `VARYING` and empty
sources — and the runtime mode now agrees with it, so the oracle stays honest.
The table costs a 256-byte read-only global per distinct `(out, in)` pair,
cached by the pair, and removes the inner scan from the loop.

Two B3 items the plan lists needed no code, and the ADR records why so nobody
re-opens them:

* `REPEAT(x, n)` with a *dynamic* `n` cannot reach IRGen: sema rejects it with
  *"REPEAT count must be a constant in this stage"*, rule (123). The plan's
  "constant character, dynamic count → `memset`" case therefore has no
  witness, and the constant-string fold (ADR-241) covers every reachable
  `REPEAT` of constants.
* `LENGTH('abc')` was already constant: it lowers to `trunc i64 3`, which LLVM
  folds. There is nothing for sema to do that the backend does not already do.

**Gates.** `tests/core/translate_const.pli` (table vs variable scan, the
blank-pad rule, first-occurrence, `VARYING`, empty source),
`tests/ir/translate_table.pli` (the `@pli_translate_table` global, the indexed
lookup, and no `pli_translate` call or `tr.inptr` scan left), and the
`translate` assertions in `tests/driver/experimental_lowering.sh`, which run
the same witness under `auto`, `runtime` and `llvm` and require identical
output.


---

## ADR-274 — A picture classifier, and constant P-item folding

*(ADR number: this decision was ADR-266 on the branch that grew it; the memory-effect branch had already taken ADR-266 for a different decision, so it is renumbered here to ADR-274. ADR-232 did the same for a duplicated pair.)*

**Context.** B4 is the last WS-B technique: *picture conversion folding*. The
plan gates it on the WS-K3 picture classifier, because a picture string is a
small program (digit positions, zero suppression, signs, an assumed point,
insertion characters, a scaling factor, repetition factors — rules (146)-(148))
and the compiler cannot decide whether a conversion is foldable without first
parsing that program. The classifier did not exist.

The only reachable picture conversion today is the `P('picstr')` edit item.
It always called `pli_put_edit_pic`, the runtime interpreter, even when the
data item and the picture were both constants. ADR-017 already says pictures
are compiled, not interpreted, and B4's observation is the same one B1 and B3
made: a constant conversion should not survive into the IR.

**Decision.** Three pieces.

* `pli::classifyPicture()` in `irgen_decisions.cpp` — the classifier lives
  outside IRGen, so it is readable without a backend (the plan's C2). It
  validates the picture-character set, expands rule-(147) repetition factors
  `(n)c`, separates the trailing rule-(146) scaling factor `F(±n)`, and
  records the output width, the assumed-point index, the integer and
  fractional digit counts, and whether the picture is numeric or character.
  It also marks a `foldable` subset: numeric pictures made only of `9`, `Z`,
  `V`, `.`, `+`, `-`, `S`, `X`, `A`, with no repetition, no `F(±n)`, and at
  most 127 expanded characters (the runtime's output window).
* `pli::foldPictureConversion()` — the folder reproduces the runtime
  interpreter for that subset, including zero suppression, right-alignment,
  fractional zero padding and the sign/blank positions. It returns the exact
  text the runtime would write, or `false` so the caller keeps the runtime
  path. It refuses `LLONG_MIN`, whose magnitude the runtime's signed negation
  cannot represent either.
* `IRGen`'s `P` case computes the value and scale once, then asks the folder
  only when the value is an LLVM `ConstantInt` and the lowering policy has not
  forced the runtime. A folded item is written with `pli_put_edit_char` and
  recorded as `picture -> llvm`; every other item records `picture -> runtime`
  and calls `pli_put_edit_pic` exactly as before.

The operation name `picture` was added to both lowering tables, so
`--experimental-lowering=picture:runtime` keeps the interpreter while the rest
of the pipeline stays on `auto`. That is the differential oracle: the same
source, two lowerings, one required output.

**Consequences.** The fold is a real win where the runtime is not optimized
away. 1,000,000 conversions of `123.45` through `'ZZ9.99'` on arm64 macOS
(LLVM 23.1.2) take **112.4 ms** on the runtime path and **24.6 ms** on the
folded path at `-O0` (4.6x). At `-O2` the two are inside noise (16.3 ms
runtime, 17.6 ms folded): `pli_put_edit_pic` is `alwaysinline` and LLVM folds
the constant-argument call itself. The value of B4 is therefore the *shape* of
the IR — the conversion is gone before the optimizer sees it, instead of
depending on an inliner to remove it — plus the unoptimized builds where the
interpreter is the whole cost. This is recorded in
`docs/OPTIMIZATION-BASELINE.md` §3.4.

The classifier is deliberately wider than the folder. Repetition factors and
`F(±n)` are classified and exposed for the future `PICTURE` variable type, but
they stay on the runtime path for folding: the runtime formatter does not
expand repetition, and duplicating its full picture grammar in a second
interpreter is not justified without a witness. Pictures outside the foldable
set (`,` currency, exponent, sterling, CR/DB, binary digits) keep the runtime,
so no output changes.

**Gates.** `tests/core/picture_fold.pli` formats each value twice — a literal
through the folded path and a variable through the interpreter — and requires
the texts to agree, for positive, negative, zero, explicit/blank signs, `X`
insertion, `V`, float truncation, and a non-foldable comma picture.
`tests/ir/picture_fold.pli` pins the IR: the constant item is a
`pli_put_edit_char` call, a variable item still calls `pli_put_edit_pic`, and
a non-foldable picture still calls the interpreter with its constant value.
`tests/driver/experimental_lowering.sh` runs the picture witness under `auto`,
`runtime` and `llvm` and requires identical output.
`benchmarks/lang/picture_fold.pli` is the B4 benchmark and its pair compares
`folded` with `picture:runtime`.

**Rejected.** *Specializing a runtime value through a constant picture.* That
is a lowering of the interpreter, not constant folding; it needs a code
generator per picture shape and a much larger gate. *Folding the full picture
grammar.* It would duplicate `pli_put_edit_pic` in C++ and change the output of
pictures the runtime currently handles differently (for example `,` currently
prints as `.`); keeping those on the runtime preserves behaviour and leaves
one implementation of each rule. *Folding before `emitExpr`.* The IR value is
the right input: it is already the exact `(value, scale)` pair the runtime
receives, including float truncation and wide-decimal narrowing, so the
folder cannot disagree with the call it replaces.


---

## ADR-242 — Constant-offset concatenation stores

**Context.** WS-C1 is the first of the plan's WS-C peepholes. MULTICS's code
generator had a family of peepholes that LLVM will never produce, because they
are PL/I-shape-specific; `cat_op.pl1:140-167` is the concatenation one:

```pl1
/* If p2's length was able to be inserted directly into a descriptor, try to optimize by changing the constant offset of the target */
     if p2 -> reference.length = null
     then if p2 -> reference.c_length < 4096
        then if ^ p2 -> reference.varying_ref then do;
            ...
            word_offset = divide(p2 -> reference.c_length,units_per_word(lunits),15,0)
                  + p1_address.offset;
            if word_offset < 16383
            then do;
                 p1 -> reference.c_f_offset = mod(p2 -> reference.c_length,units_per_word(lunits))
                          + p1 -> reference.c_f_offset;
                 ...
```

The insight is that `a || b`, when `b`'s length is a compile-time constant, is
*one store at a constant offset* inside the result: no length computation, no
temporary. The plan's framing is the same — "the offset is only constant if the
destination's used length is also constant", so the case is a fixed-length
`CHARACTER(n)` target whose leaves all have constant lengths.

The repo lowered every concatenation the same way: the expression built the
result into a fresh `pli_alloc` heap buffer (the length was the sum of the
leaves' *live* lengths, so it was a runtime value), copied each leaf into it,
and the assignment then copied the buffer into the target and freed it. A
`CHAR(20)` target receiving `CHAR(10) || CHAR(10)` cost a heap allocation, two
runtime-length copies into it, a third copy out of it, and a `free` — all to
move twenty bytes whose offsets were known at compile time.

**Decision.** A concatenation assigned to a fixed-length `CHARACTER(n)` target
whose leaves all have compile-time-constant lengths is stored *directly into the
target*, one constant-size store per leaf at a constant offset.

`IRGen::emitConcatConstStore` recognises the shape and emits, for a target of
capacity `n`:

* one `llvm.memcpy` of a constant size per leaf, at `dst + off` where `off` is
  the sum of the preceding leaves' constant lengths;
* the last leaf is clipped to the target's capacity, so the result is the
  leftmost `n` characters of the concatenation;
* one `llvm.memset` of blanks for the bytes past the concatenation, so a short
  result is blank-padded to `n` — the same padding the generic assign path
  produces (rule (86)).

There is no temporary buffer, no length arithmetic and no allocation.

The transformation is only sound when the leaves cannot overlap the target,
because the leaves are read while the target is written. The guard is
deliberately conservative and mirrors the existing self-append peephole
(ADR-216): a leaf is a string literal or a *whole* variable that

* is not the target itself,
* is not `BASED`, `CONTROLLED` or `DEFINED` storage (whose address another
  reference can share), and
* is not a by-reference parameter, whose storage is the caller's and could be
  the target's; a by-value parameter is a private cell (ADR-215) and is fine.

The target owns its storage for the same reason: a by-reference target keeps
the generic path. Two distinct variables of one frame have disjoint storage and
distinct frames are disjoint too, so a whole-variable leaf of any frame is
disjoint from a whole-variable target of another frame, and the symbol-identity
test covers the one frame.

Anything else — a `VARYING` target, a leaf of unknown length, a member or
array element, a call, a numeric operand (which the language converts to
`CHAR(24)` at run time) — keeps the generic path.

**Consequences.** The IR changes shape, and the change is measurable.
`benchmarks/lang/concat_const.pli` concatenates two `CHAR(10)` values into a
`CHAR(20)` target four million times; on arm64 macOS (LLVM 23.1.2), median of
five runs:

| build | PL/I | C twin | ratio |
|---|---|---|---|
| `-O0` before | 153.4 ms | 21.9 ms | 7.01x |
| `-O0` after | 46.2 ms | 22.5 ms | 2.06x |
| `-O2` before | 117.1 ms | 22.2 ms | 5.28x |
| `-O2` after | **7.5 ms** | 8.8 ms | **0.85x** |

The `-O2` build is 15.7x faster and now beats its C twin, because the
allocation per iteration is gone rather than merely cheapened. The measurement
is recorded in `docs/OPTIMIZATION-BASELINE.md` §4.1.

`tests/driver/peephole_fuzz.sh` is the differential gate both peepholes
share: it generates random programs, compiles each twice — once with the
peepholes, once with the generic lowering — and requires the two runs to print
the same thing.

The gates are `tests/ir/concat_const.pli` (two constant-offset `memcpy`s at
constant offsets, and no `pli_alloc` anywhere in the procedure),
`tests/core/concat_pad.pli` (the value the store must produce: blank padding,
truncation to the leftmost characters, literal and empty leaves, and the two
shapes the store declines — the target as a leaf and the target as the second
leaf, where the concatenation must be read whole before the store).

**Rejected.** *Writing into the target for a `VARYING` target.* The length slot
would also have to be written with a constant, and the data area's tail is
blank-filled by the generic path, so the shape is larger for a rarer case; it
is left for a follow-up. *A stack temporary instead of the heap buffer.* It
would remove the allocation but keep the double copy, and it needs the
concat-temp's ownership (`freeConcatTemp`) to change. *Merging the leaves into
one copy.* Only a single leaf may be a literal; a variable leaf's bytes are not
contiguous with the next leaf's, so there is nothing to merge.


---

## ADR-243 — Merge bit tests within one storage object

**Context.** WS-C3 is the peephole the plan calls the clearest example of one
LLVM structurally cannot do: MULTICS's `combine_tests.pl1:159-300` merges two
bit tests that read the same 36-bit word of the same top-level object into one
masked test.

```pl1
/* combine_tests.pl1:176-208 */
     if r(1) -> reference.offset = r(2) -> reference.offset
      & r(1) -> reference.qualifier = r(2) -> reference.qualifier
     then do;
    do i = 1 to 2;
         wo(i) = divide(r(i) -> reference.c_offset,units_per_word(r(i) -> reference.units),18,0);
         cfo(i) = mod(r(i) -> reference.c_offset * convert_offset(r(i) -> reference.units), bits_per_word);
         ...
         do a = r(i) -> reference.symbol repeat a -> symbol.father while (a -> symbol.father ^= null); end;
         adam(i) = a;
 end;
    if wo(1) = wo(2) & adam(1) = adam(2) then return("1"b);
```

The plan's reading is that PL/I's bit strings are bit-granular inside a word, so
the masks only exist at the PL/I level and LLVM cannot see the two tests as one.
The repo holds a `BIT(n)` value as a `[ceil(n/8) x i8]` byte array, so a bit
test is a byte-wise mask followed by a comparison of the packed value — and
`(X & M) = E` is how PL/I code expresses "the field selected by `M` has the
value `E`".

**Decision.** Two masked bit tests on the same value in one conjunction are
merged into one masked test:

```
(X & M1) = E1  &  (X & M2) = E2      ->      (X & (M1|M2)) = (E1|E2)
```

The merge is valid exactly when the two masks are **disjoint** and each
expectation lies **inside its own mask**:

* disjoint masks — otherwise one test decides a bit the other also decides, and
  the conjunction is not the merged test;
* an expectation inside its mask — otherwise that test can never hold (the
  masked value has zeroes outside the mask), and the merged expectation would
  carry a bit no mask selects.

With both conditions the equivalence is exact: every bit of the conjunction is
decided by the merged mask alone. The two tests must also read the *same*
value — the same symbol, member path and locator — which is this compiler's
form of MULTICS's `same_word` rule.

`pli::mergeBitTests` in `src/irgen_decisions.cpp` holds that rule: it takes the
two masks and the two expectations as PL/I bit strings and returns the merged
mask and expectation, or refuses. The rule is a decision, so it lives outside
`irgen.cpp` (the plan's C2) and needs no backend to read. `IRGen` matches the
expression's shape and emits: one load of the value, one mask with the merged
constant, and one comparison — against the merged expectation as a constant.

The merge is a lowering decision like any other: `bit_merge` is registered in
the lowering tables, so `--experimental-lowering=bit_merge:runtime` keeps the
two tests separate and the differential oracle can compare the two lowerings
(ADR-260).

**Consequences.** The IR changes shape: one load, one mask and one comparison
replace two of each.

**The measurement is the interesting part, and it is a negative one.** The
benchmark `benchmarks/lang/bit_merge.pli` tests two masked fields of one
32-bit word in one conjunction, 300 million times (arm64 macOS, LLVM 23.1.2):

| build | merged | separate | ratio |
|---|---|---|---|
| `-O0` | 2.63 s | 3.64 s | **1.38x** |
| `-O2` | 70.2 ms | 70.4 ms | 1.00x |

At `-O0` the merge is worth 28%: the unoptimized code does the mask, the pack
and the comparison once instead of twice. At `-O2` there is nothing left to
win — and the reason is worth recording: **LLVM's own optimizer already
performs this merge.** The two `-O2` builds' optimized IR is the same code:
`and <4 x i32> %x, splat (i32 13056)` followed by `icmp eq <4 x i32> …,
splat (i32 13056)`, once per vectorized lane. LLVM's `instcombine` sees that
`(x & a) == a && (x & b) == b` with disjoint `a` and `b` is the merged test and
rewrites it.

So the honest verdict is the plan's own: the win at `-O2` is under 1%, and the
decision is recorded either way. **The code is kept**, for two reasons. The
first is the plan's: the transformation is small, and the `-O0` build — the
build the repo's own `--experimental-lowering` oracle and the driver tests
exercise — is 1.38x faster with it. The second is that the compiler no longer
*depends* on LLVM discovering the merge: the merge is in the IR before the
optimizer runs, so it holds at every optimization level and for every shape
LLVM's heuristics happen to miss (a value in memory that LLVM cannot forward,
a mask it cannot fold, a target without the loop's vectorizable form). The
same argument decided ADR-274's picture fold, which also showed no `-O2` gain.

**A chain of tests.** PL/I's `&` is left-associative, so `A & B & C` is
`((A & B) & C)`: the merge applies to the *innermost* pair, and the rest of the
chain keeps its own tests. A chain of three masked tests therefore merges two
of them and compares the third separately — the value is unchanged either way,
and `tests/core/bit_merge.pli` pins that.

The gates are `tests/ir/combine_tests.pli` (one `icmp eq i32` against the
merged expectation, and no second comparison), `tests/core/bit_merge.pli`
(the merged conjunction must equal the two tests taken separately over eight
values, and the two shapes the merge must decline — overlapping masks, and two
different values — must keep their own value). The witness in
`tests/driver/experimental_lowering.sh` requires the merged and the separate
lowering to agree in the `auto`, `runtime` and `llvm` modes, and
`tests/driver/peephole_fuzz.sh` is the differential gate the two WS-C
peepholes share.

**Rejected.** *Merging when the masks overlap.* The two tests are then not
independent, and the merged expectation would demand bits neither test
requires: `(X & 0x0F) = 0x03 & (X & 0x03) = 0x01` is false, while the merged
form `(X & 0x0F) = 0x03` would be true. `tests/core/bit_merge.pli` pins that
case. *Merging a `^=` (not equal) test.* The negation of a conjunction is not
the conjunction of the negations, so only `=` merges. *Merging tests on two
different values.* They share no storage word, which is exactly what MULTICS's
`same_word` check refuses. *Merging tests whose masks or expectations are
variables.* The disjointness and the subset relation cannot be known at compile
time, and a runtime check would cost more than the merge saves.


---

## ADR-269 — A synthesized control-flow edge re-materializes the values it crosses

*(ADR-242, ADR-243 and ADR-244 are the plan's WS-C numbers, and ADR-244
is reserved for the deferred C5. The picture, translation, bit-comparison
and decimal-ROUND decisions that grew alongside them were renumbered to
ADR-273 to ADR-276, because the memory-effect branch had already taken
ADR-264, ADR-266, ADR-270 and ADR-271.)*

**Context.** WS-C4 is the plan's `optimize_if` peephole, and it is two things.
The transformation is MULTICS's `optimize_if.pl1:20-36`:

```
   jump_true(target,or_bits(a,b)) -> jump_true(target,a), jump_true(target,b)
   jump_true(target,and_bits(a,b)) -> jump_false(next,a), jump_true(target,b)
   jump_true(target,not_bits(a)) -> jump_false(target,a)
   jump_false(target,and_bits(a,b)) -> jump_false(target,a), jump_false(target,b)
   jump_false(target,or_bits(a,b)) -> jump_true(next,a), jump_false(target,b)
   jump_false(target,not_bits(a)) -> jump_true(target,a)
```

with a **cross-phase contract** at `optimize_if.pl1:215-218`:

```pl1
/* optimizer didn't know about this label, so make sure all temps
   are saved before anyone jumps here */
         next -> statement.save_temps = "1"b;
```

The transformation branches on the *comparison flags* and never materializes the
0/1. LLVM has no flag-only branch: `icmp` produces a value, and `InstCombine`
folds that value into the branch — the same effect, arrived at differently. So
the transformation itself is **not ported**.

The contract, though, is a real constraint on any transformation that creates a
control-flow edge the analysis did not see: the values that were live must be
re-materialized at the new edge, or the edge reads a stale value.

**Decision.** The contract is recorded as a standing invariant of the code
generator, and the one place in the compiler where a *cached* value crosses a
*synthesized* edge already honours it.

The invariant: **an IRGen transformation that creates a new basic block or a
new join point must re-materialize every value it cached across that edge.**
Two things make it cheap here. IRGen is SSA-from-the-start — a PL/I value
lives in an `alloca` that `mem2reg` promotes, so a value that crosses an edge
is re-loaded by construction, not by a spill. And the compiler has no
value cache that a jump could invalidate: the symbol addresses (`symAddr_`) are
fixed for the frame, and the CONTROLLED generation addresses are re-read
wherever the generation can change.

The one place where a cached pointer does cross a synthesized join is the
CONTROLLED generation expansion in `storeTo` (rules (15),(18)): the store may
free a too-small generation and allocate a replacement, which is a new
`mergeBB` join, and the address the store writes through changes on one arm.
The code already re-reads the address and the length *after* the join
("Always reload fresh addr+len — may have changed in expBB"), which is exactly
the contract. The comment there now says so, so the next transformation does
not have to rediscover it.

**Consequences.** The item closes as an invariant rather than as a technique:
no code changes behaviour, and the constraint is written down where a future
transformation will meet it. The plan's WS-A3 (a canonical subobject identity
with a cache) is the transformation this guards: a cached subobject pointer
would have to be invalidated at any synthesized edge, and the invariant says so
before that work starts.

**Rejected.** *Porting `optimize_if`.* LLVM's `InstCombine` already folds the
`icmp` into the branch, so the transformation would be a rewrite with no
effect — and LLVM's version is the one that also handles the phis and the
undefs. *Adding an `invalidateSubobjects()` call.* There is no subobject
cache in the compiler (WS-A3 is not implemented), so the call would have
nothing to invalidate; the invariant names the obligation instead, which is
what survives until the cache exists.


---

## ADR-248 — An exact-decimal benchmark baseline for `bcd_decimal`

**Context.** WS-E3 is the plan's most honest item. The `bcd_decimal` benchmark
measured **2.26x** against its C twin and the number was filed as an "accepted
floor" — but the recorded reason was *"i128 BCD vs C double"*. That is a
**metric artifact**: the C baseline used `double`, which cannot represent the
values exactly, so the two programs were not computing the same function. The
ratio measured the difference between two numeric models, not the compiler.

The PL/I program computes with `FIXED DECIMAL(25,4)`: every value is an exact
decimal scaled by 10^4, and each assignment rounds to that scale (ADR-006). The
old baseline computed the same arithmetic in `double` and printed `%.4f`, so
even the *text* differed:

```
PL/I (exact)   579971282735858875227.5000
C (double)     579971282735879946240.0000
```

**Decision.** The C baseline computes the same function exactly, with
`__int128` scaled arithmetic, and prints the same text.

* The PL/I statements map to the scaled integers exactly: `price = i * 1.9999`
  is `i * 19999` at scale 4 (the raw scaled integers of a scale-0 and a
  scale-4 operand multiply directly); `qty = i / 10 + 1` is an integer
  division (both operands have scale 0) that the assignment rescales by 10^4;
  `total = price * qty` is a scale-8 product that the assignment rounds back
  to scale 4; `tax = total * rate` is the same with `rate = 0.0875`.
* The rounding is PL/I's: half away from zero, which is what `rescale4()`
  does.
* The value is printed the way the PL/I program prints it — the integer part
  (which needs more than 64 bits, so `print_i128` writes it digit by digit)
  and four fractional digits.

The harness changes with it: `bcd_decimal` leaves the "decimal-vs-FP, by
design" list, so its output must now match the PL/I program's **exactly**,
and a mismatch fails the run. `decimal_ops` stays in that list — its C twin
still uses `double` ✓.

**Consequences.** The measurement is real now, and it is a different number:

| build | before | after |
|---|---|---|
| `-O1` | 2.26x | 0.86x |
| `-O2` | 2.26x | **0.79x** |
| `-O3` | 2.26x | 0.74x |

The PL/I decimal code is **faster than the exact C twin**, so the "accepted
floor" is retired — the plan's action item 4 (≤ 1.15x) is met, and WS-E1's
premise (a real gap to close) is gone. The parity check also became a gate:
the two programs print the same text, byte for byte.

This is what makes the rest of the decimal work measurable at all: a benchmark
that measures the difference between two numeric models is not measuring the
compiler.

**Rejected.** *Making the PL/I program use `double`.* That would delete the
exactness the benchmark exists to exercise (and the wide-decimal path with it).
*Keeping the `≈` parity for `bcd_decimal`.* The outputs now match exactly, so
the tolerance would hide a future divergence between the two programs — which
is precisely the signal the benchmark is for.


---

## ADR-275 — A `BIT` comparison compares every bit

*(ADR number: this decision was ADR-270 on the branch that grew it; the memory-effect branch had already taken ADR-270 for a different decision, so it is renumbered here to ADR-275. ADR-232 did the same for a duplicated pair.)*

**Context.** A `BIT(n)` value is a byte array (`[ceil(n/8) x i8]`, big-endian).
The comparison path converted both operands to a *number* before comparing
them, and the number it chose was `FIXED BINARY(31)` — 32 bits. For a `BIT`
wider than 32 bits that conversion **truncates**, so the comparison saw only
the low 32 bits:

```pli
x = '1111111111111111111111111111111111111111'b;   /* BIT(40) */
y = '0000000011111111111111111111111111111111'b;
if x = y then ...        /* TRUE — the high eight bits were dropped */
```

The `IDENTICAL` built-in (ADR-199) never had the bug: it compares wide `BIT`
scalars byte by byte.

**Decision.** A `BIT` operand is compared as a 64-bit integer, not a 32-bit
one: the packed value of a `BIT(n)` up to 64 bits fits, and the comparison is
then exact bit for bit. Above 64 bits the conversion is *diagnosed* (the
packing helper refuses it), so the case is never silently wrong.

**Consequences.** `x = y` for two `BIT(40)` values now reports the truth. The
change is one comparison's common type; the values compared for a `BIT` of 32
bits or fewer are unchanged (the same numbers, compared in a wider register).

The gate is `tests/core/bit_wide.pli`: two `BIT(40)` values that differ only
in their high eight bits must compare unequal, the same values with equal
high bits must compare equal, and the `^=` form must agree.

**Rejected.** *Comparing `BIT` values byte by byte, as `IDENTICAL` does.* It
is exact for any width, but it would be a second spelling of the same
comparison in a different place, and the 64-bit form covers every width the
compiler can pack.


---

## ADR-276 — An exact decimal `ROUND`

*(ADR number: this decision was ADR-271 on the branch that grew it; the memory-effect branch had already taken ADR-271 for a different decision, so it is renumbered here to ADR-276. ADR-232 did the same for a duplicated pair.)*

**Context.** WS-E4 is the plan's item for `ROUND` with a runtime digit count,
and the plan's premise was that "the repo already matches" MULTICS's digit
move. It does not: MULTICS's `decimal_op_.pl1:283-300` moves
`len1 = p1 - i + n + 1` digits of a *decimal*, exactly, while the repo's
`ROUND` converted its argument to **FLOAT** and called `pli_round(double, n)`.
The difference is observable:

```pli
x = 1234567890123456.7891;   /* DECIMAL(20,4) */
y = round(x, 2);
```

The exact answer is `1234567890123456.79`; the compiler printed
`1234567890123456.80`, because the value passed through a double.

**Decision.** A `FIXED DECIMAL` argument rounded to a **constant** digit count
keeps its exactness:

* **Sema** types the result as a `FIXED DECIMAL` with that scale — the
  source's precision, widened by the extra fraction digits when the count asks
  for more of them (the 31-digit maximum is the ceiling). Every other shape — a
  `FLOAT` or `FIXED BINARY` argument, a runtime digit count, a negative count
  — stays a `FLOAT`, the library rounding.
* **HIR** converts the argument to the *result's* type, so the decimal
  argument stays a decimal (the old code forced it to `FLOAT`).
* **IRGen** lowers the decimal case as the **conversion** to the result's
  type — the same rescale, and the same half-away-from-zero rounding, that an
  assignment uses (ADR-006). The wide case rides the existing i128 path.

So the exact rounding is not a new algorithm: it is the decimal conversion
the compiler already performs, aimed at the scale `ROUND` asks for.

**The three layers must agree.** The first attempt typed the result as a
decimal but left the HIR lowering converting the argument to `FLOAT` (the old
code forced it), so the float path produced a *double* for a value typed as a
decimal, and the assignment stored the double's bits raw into the decimal's
slot. The HIR now converts the argument to the *result's* type, and the float
path types its value as a `FLOAT` whatever the expression's type says — a
mismatch can now cost a conversion, never a raw store.

**Consequences.** `ROUND` on a decimal is exact for every value a `double`
cannot hold, and its result carries the requested scale (`ROUND(x, 1)` on a
scale-4 decimal prints one fraction digit). The float path is unchanged for
every other shape, and the runtime digit count still returns a `FLOAT` — the
scale of a runtime-rounded value is not known at compile time.

The gate is `tests/core/round_decimal.pli`: a wide decimal rounded to two
digits, half away from zero in both directions, the scale of the result, and
the runtime-count float path.

**Rejected.** *A runtime digit-move in the runtime library.* MULTICS's
formulation needs the decimal's descriptor (the digits and the scale) at run
time; the compiler has the scale at compile time whenever the count is
constant, and the conversion already does the rounding. *Rounding a decimal
through a double.* That is the bug. *Rounding to a negative digit count
exactly.* The count rounds to tens, hundreds and beyond, which is not a scale
the decimal type can carry; that shape keeps the float path.


---

## ADR-252 — The range fact is independent of the check decision, and the check must enforce it

**Context.** WS-I1 asks for range-based check elision with the checks **on**:
the plan's `stampFixedBinRange` early-returns when `sizeChecks()` is set, so
with the traps enabled no range metadata is emitted at all, and the plan's
design is to emit it *always* and let LLVM elide the checks it can prove dead.
M7's exit criterion is the ratio between the check-free and the checks-on
builds of `benchmarks/lang/checks_on.pli`: within 1.5x.

The plan's framing follows IBM (ADR-252's §1.6 rule): *both* halves matter —
the absence of a check is one win, and the cost of the check that must stay is
another (WS-K7, folded into this item). IBM's half is the SUBSCRIPTRANGE
check becoming "twice as fast" by replacing a library call with an inline
range check (`zos:2089-2090`).

**The measurement.** The pair, re-measured with the current compiler
(arm64 macOS, LLVM 23.1.2, median of five): **1.93x** — the criterion is *not*
met (it was 1.82x when the corpus was built).

**What the IR says.** Reading the *optimized* checks-on module settles what the
checks cost:

* The **SUBSCRIPTRANGE** check is **already gone**. The index is
  `mod(i, 1000) + 1` and LLVM proves the value lies in `[1, 1000]`, so the
  bounds comparison folds away and the array access is unconditional. IBM's
  half of the item — make the surviving check cheap — needs nothing here: the
  check is already inline, and LLVM removes it.
* The **SIZE** overflow checks are what remain: five `llvm.*.with.overflow`
  intrinsics per iteration of the hot loop (the `mod + 1`, the `* 3`, the
  `+ 1`, and the two 64-bit accumulations).

**Why the range fact cannot elide them.** The plan's design is sound only if
the range fact is an invariant. It is not, today, for `FIXED BINARY`:

* The `SIZE` check the compiler emits is the **storage width** check — an i32
  or i64 overflow — not the **declared precision** check. A `FIXED BINARY(31)`
  value may therefore hold anything in the i32 range, and the declared
  31-bit range is *not* an invariant of the storage.
* The range metadata `stampFixedBinRange` states the declared range. With the
  checks off, that is the NOSIZE convention (the program asked for wrapped
  values). With the checks on, the compiler would be asserting a range it does
  not enforce: `x = x + x` with `x` near `2^30` stores `2^31 - 2`, which is
  inside the i32 and outside the declared precision — and the next load would
  be telling LLVM the opposite.

That is exactly what the guard in `stampFixedBinRange` says ("with traps on the
trap blocks own overflow control and the range would be unsound"), and the
guard stays.

**Decision.** The range fact and the check decision are separate, and the
*ordering* is: **the check must enforce the fact before the fact is emitted.**
So:

* The precision enforcement comes first, and it is a *conformance* change in
  its own right: PL/I raises SIZE when a `FIXED BINARY(p)` value exceeds its
  declared precision (rules (60)-(63), (86)), and the repo checks the storage
  width instead. The `FIXED DECIMAL` path already checks the declared
  precision; the binary path does not.
* The range metadata follows, and then the storage-width checks become
  unreachable (the declared range is inside the storage range) and LLVM folds
  them away.

The elision this buys is bounded, and the bound is worth stating: the values in
`checks_on.pli` are bounded at run time but not at compile time, so the checks
that remain are *provably live* — `x * 3` with `x` in the declared 31-bit
range overflows the i32, and the two 64-bit accumulations overflow the i64.
The range facts can remove the *storage* checks; the *precision* checks stay,
and they cost about what the storage checks cost. The M7 ratio therefore
improves by the width of the check, not by its absence.

**Consequences.** Nothing in the compiler changes here: the guard on
`stampFixedBinRange` stays, and no metadata is emitted with the checks on. What
is recorded is the *ordering* the item needs, and the measurement that says
where the checks actually are (the bounds checks are free; the SIZE checks are
live) — so the next attempt at the ratio starts from the right place.

**Rejected.** *Emitting the range metadata with the checks on, as the plan
writes it.* It is unsound here: the compiler does not enforce the declared
precision, so the fact would be a lie in exactly the programs the checks exist
for. *Dropping the SIZE checks and trusting the range.* That is what NOSIZE
does, and it is a different mode (rules (60)-(63), ADR-110). *Making the
precision check cheap instead of eliding the storage check.* The two cost the
same, so it buys nothing.

---

## ADR-277 — A subscript must be of an integer type

**Context.** The plan's WS-S1 item — hoist a decimal subscript conversion
once per statement, IBM's `PAYTAX` example (`mvs:24251-24257`) — asked for a
measurement of that shape. Measuring it found something else first: the
compiler never checked that a subscript is of an integer type at all, and a
scaled `FIXED DECIMAL` subscript was used **unscaled** as the index.

```pli
declare a(1:3) fixed dec(5,2);
declare i fixed dec(5,2);
i = 2.00;
x = a(i);       /* a(2) holds 20.00 */
```

`i` holds 200 — a `FIXED DECIMAL(p,q)` is stored scaled by 10^q (ADR-006) —
and the compiler took that 200 as the element index:

* at `-O0`/`-O1`, where the SUBSCRIPTRANGE check is on by default, the
  program trapped with *"SUBSCRIPTRANGE: array subscript out of bounds"* on a
  legal value;
* at `-O2`/`-O3`, where the check is elided by default (`--no-subscript`), the
  access was out of bounds through an `inbounds` GEP — undefined behaviour,
  and the program printed garbage.

A `FLOAT` subscript behaved the same way: the float's bits became the index.

**Decision.** A subscript must be of an integer type (rule (126)), and the
compiler says so instead of guessing:

* **FIXED BINARY** is accepted.
* **A FIXED DECIMAL with scale 0** is accepted: its stored value *is* the
  integer, and an integer literal has that type in this compiler — so `a(1)`
  is a decimal subscript of scale 0, and rejecting it would reject every
  literal subscript.
* **Everything else** — a scaled `FIXED DECIMAL`, a `FLOAT`, a `CHARACTER`,
  a `BIT`, a `POINTER` — is diagnosed: *"a subscript must be of an integer
  type, not FIXED DECIMAL(5,2)"* (rule (126)).

**Consequences.**

* A program that used a scaled decimal subscript now fails to compile instead
  of miscompiling. No program in the repo's corpus used one: the 647
  pre-existing tests are green unchanged.
* The check is `Sema::checkSubscriptTypes`, called from the five places a
  subscript is resolved — the plain array, the member array, the
  locator-qualified array, the array-of-structures and the CONTROLLED scalar.
  It is a *type* check, so it runs before the bounds check and before
  lowering.
* A cross-section's `*` axis is a marker, not a value, and is skipped.
* This is a conformance fix, not an optimization: it closes a gap in the type
  rules. It was found while measuring the plan's WS-S1 item, and it is
  recorded here because a silent miscompile is exactly what the repo's rule
  ("gaps are diagnosed with a rule number, never silently accepted") does not
  allow. The plan's own gate for S1 — *"the IR must show the miss"* — is
  satisfied by the *absence* of the defect rather than by its presence: the
  optimizer computes a subscript once by itself, so the hoist S1 proposed is
  not needed.

---

## ADR-253 — `ORDER`-style storage pinning for ON-unit-reachable variables

**Context.** The plan's WS-K1 asks for IBM's `ORDER`/`REORDER` rule
(`zos:6440-6445`): a variable that an ON unit can read must be **in storage**
at a trap point, because the handler runs in the raiser's frame and reads it
there. The plan's sketch was volatile accesses:

```llvm
; CHECK: load volatile i64, ptr %x
; CHECK: store volatile i64, i64 %v, ptr %x
```

and the plan's worry was the cost: *"The pinned symbol is not
register-allocated across the trap point. For the common case (a handler that
does not read the block's variables), this is a pessimization. Therefore the
implementation must be **narrow**: only pin a symbol when the ON-unit's body
can actually reach it."*

**The measurement.** The repo already implements the rule, by a different
mechanism than the plan assumed. Rule (91) gives an ON unit a **capture
context**: sema collects the automatics the unit touches (`onCaps`), the
establishment stores their *addresses* in the context, and the handler loads
them. The address escapes, so the optimizer cannot promote the variable to a
register — it stays in storage, which is exactly what `ORDER` requires.

The three measurements the gate asks for:

* **The correctness.** A loop that writes a local, with a `ZERODIVIDE` handler
  that reads it: the handler sees **100, 200, 300** — the latest values, not
  stale ones (`examples/k1_order.pli`).
* **The narrowness.** The same program with a handler that does *not* touch
  the local: **zero** capture slots, and the local is promoted to a register
  at `-O2` (its `%X.addr` disappears from the optimized IR). So the
  pessimization the plan feared does not fall on the untouched symbols —
  the capture set is exactly the reachable set.
* **The cost.** A 10⁹-iteration loop with an unknown trip count and an
  unknown-value dependency, pinned against promoted: **1.08–1.11 s** pinned,
  **1.07–1.14 s** promoted — the delta is **under 1%**, inside the noise on
  this host.

**Decision.** The capture context **is** the `ORDER` implementation; no new
code path is added. What the plan asked for and the tree did not have is the
*reporting* and the *pins*, and both land now:

* **`--print-facts` reports the pinned automatics** per procedure
  (`pinned: SEEN X`), so a user can see which symbols the `ORDER` rule holds
  in storage. The data was already computed (the capture set); it was just
  not shown.
* **The behaviour is pinned by tests**: `tests/core/order_pin.pli` — the
  handler must see the latest value — and `tests/ir/order_pin.pli` — the
  capture context holds the address of the symbol the unit reads, and of that
  symbol only.

**Consequences.**

* The plan's account of this item was stale, in the same way as WS-G2's and
  WS-E1's: the mechanism was in the tree and the plan proposed to add it.
  The measurements are what turn that into a decision.
* `volatile` is **not** used: the capture context gives the same guarantee
  (the value in storage is the value the handler reads) without volatile
  semantics, which would also forbid every other optimization of the
  variable. The plan's `CHECK:` sketch is therefore not the IR this compiler
  emits, and the IR test pins the mechanism that is.
* A user-facing `ORDER`/`REORDER` attribute remains out of scope: it is a
  language extension, and the plan's §21 rejects it for this plan. The
  conservative behaviour is the default, and the analysis is now visible.

---

## ADR-254 — Inline-vs-library decisions are per-call-site predicates, and the library-call conversions are flagged

**Context.** The plan's WS-K2 asks for IBM's per-call-site decision layer
(Tables 41/42/43, `mvs:25226-26045`) instead of the repo's per-operation
boolean, and its WS-K4 asks for the cheapest performance diagnostic IBM has:
*"the compiler generates a message whenever a conversion is done by a library
routine"* (`zos:23609-23610`, `zos:2085-2086`).

The decision is worth a great deal. The pair `string_search:inline->library`
compiles the same program on both paths: the inline expansion (memchr +
memcmp) takes **110.1 ms** and the library routine (`pli_index`) takes
**2482.1 ms** — **22.55x**.

**What the repo had.** The per-operation tables (`kRuntimeDefault`,
`kLLVMLowerings`) lived in `src/irgen.cpp` — the plan's constraint **C2** says
the decision logic does not live in the LLVM-aware component ✗. Two
per-call-site refinements had already landed with the folding branch (a
constant alphabet becomes a membership table, ADR-241; a constant picture
folds to text, ADR-274), but their *decisions* were also made in
`irgen.cpp` ✗.

**Decision.**

1. **The decision layer owns the policy.** The per-operation tables and the
   per-call-site predicates move to `src/irgen_decisions.cpp` — the same
   constraint C2 that put the membership table there ✓. The lowering asks
   the layer; it does not decide.
2. **The decision is one struct**, so the facts dump and the remark quote the
   same words:

   ```cpp
   struct InlineDecision {
     InlinePath path;    // Library | LLVM | ConstantTable
     std::string reason; // why
   };
   ```

   The path is decided *per call site*: a constant alphabet becomes a
   compile-time table, and everything else follows the per-operation policy.
3. **The user's override still wins.** `--experimental-lowering=…` overrides
   the layer's verdict — it is the differential oracle (constraint C3) ✓.
4. **The remark** is a new diagnostic severity, off unless asked for:

   ```
   pli: remark: the library routine does this conversion: the picture conversion
   ```

   It fires where the compiler hands a conversion to a library routine — the
   picture conversion (ADR-274's runtime interpreter) and the list-directed
   output of a scaled decimal. The **same** `InlineDecision` produces the
   remark and the facts line, so they cannot disagree.

**Consequences.**

* The C2 violation is fixed: the tables and the predicates are in the
  decision layer ✓, and the lowering consults them.
* `--print-facts` now says *why* a path was taken, not only which:
  `builtin pli_sin -> llvm x1 (the inline expansion is the default for this
  operation)` ✓.
* The remark is quiet by default — IBM's diagnostic is a remark too — and
  `--remark-library-calls` turns it on ✓. It does not change the program's
  behaviour ✓ (`tests/driver/remarks.sh` checks that the output is the same
  with and without it ✓).
* The per-call-site refinement for the *other* built-ins is still open: the
  framework and two refinements are in place, and each remaining operation
  needs its own predicate and its own witness. The measurement that would
  promote one: a call site where the per-operation policy picks the wrong
  path.

---

## ADR-257 — A constant-extent `CONTROLLED` variable is addressed directly

**Context.** The plan's WS-K8 asks for IBM's `RULES(NOLAXCTL)`
(`zos:23039-23061`): *"when a CONTROLLED variable is declared with constant
extents, the compiler can generate much better code for any reference to that
variable."* The repo reached every reference through `pli_ctl_addr`, a
runtime call that returns the latest generation's pointer.

**The measurement.** The witness (`benchmarks/ir/controlled_stack.pli`,
1,000,000 allocate/fill/sum/free cycles) measures **31.5 ms** at `-O2`
against **36.4 ms** for its C twin. A micro-benchmark of 100,000,000
`pli_ctl_addr` calls measures the fetch at **~2 ns** — it is a call, and the
call is the cost (the runtime's own lookup is a one-entry scan). The
*optimized* code makes **two** fetches per cycle: one hoisted into the fill
loop's preheader, one fresh after it, because the `ALLOCATE` in between
changes the generation. (The `pli_ctl_len` fetch is not there: the optimizer
removed it, because a statically bounded `CONTROLLED` array's bounds check
already uses the *declared* bound.)

**Decision.** The compiler keeps the current generation's address in a slot
of its own, so a reference is a **load** rather than a call.

* **The runtime's allocation returns the new generation's address.**
  `pli_ctl_alloc` and `pli_ctl_alloc_dims` now return it, so the compiler's
  refresh after an `ALLOCATE` is free.
* **The qualification is module-wide.** A `CONTROLLED` variable qualifies
  when: its element type is numeric and its extent is static; it is not a
  package variable (ADR-109) and nothing is `BASED` on it; **every**
  `ALLOCATE` and `FREE` of it is in the procedure that declares it; and
  every `ALLOCATE` of it uses the declared extent. The third condition is
  the one that matters: a **nested procedure may `ALLOCATE` the enclosing
  procedure's `CONTROLLED` variable** (the compiler accepts that today), and
  then the compiler would not see the generation change. The scan therefore
  runs over the whole program, not over one procedure.
* **A free re-reads the generation.** The compiler does not track the
  runtime's generation stack, so after a `FREE` it asks the runtime for the
  current generation — one call per free, where the old code made one call
  per *reference*.
* **The length is the declared extent** — the generation's byte size, a
  compile-time constant.
* **Only the declaring procedure uses the slot.** An ON handler (a function
  of its own) and a nested procedure reach the variable through the frame,
  so they ask the runtime as before.

**Consequences.**

* The witness's `pli_ctl_addr` call sites go from **two to one** per cycle,
  and its time from **31.5 ms to 30.2 ms** — the ratio against its C twin
  is unchanged at 0.87x, since the program was already ahead of C.
* The length is the *declared* extent in bytes, not the element count: the
  bounds check divides the length by the element size, and getting that
  wrong made a five-element array look one-element long. The regression is
  pinned by `tests/corner_cases/controlled_edge.pli`.
* The behaviour is pinned by `tests/ir/ctl_const_extent.pli` (a constant
  extent: no runtime call) and `tests/ir/ctl_dyn_extent.pli` (a dynamic
  extent: the runtime path), and the generation stack's LIFO behaviour by
  `tests/corner_cases/controlled_edge.pli`.
* The change is a **storage-model** change, so the qualification is
  deliberately conservative: a variable that fails any condition keeps the
  runtime path.

---

## ADR-279 — ADR number 239 was used twice; the constant-subscript ADR is renumbered 278

**Context.** The tasking work and the optimization work were developed in
parallel, and each claimed ADR-239 for a different decision: the Windows
fiber stack growth on one side, the constant-subscript displacement on the
other. Merging them would leave two ADR-239 sections in this file, the
mistake ADR-232 already had to repair for the numbers 192 and 194.

**Decision.** The number stays with the decision that is already merged and
cited: ADR-239 remains the Windows fiber stack, and the constant-subscript
ADR becomes ADR-278. Its references move with it: `tests/ir/const_offset.pli`
and `tests/core/lower_bound.pli` now cite ADR-278. The optimization plan
numbers its own decisions separately, so the plan's ADR-239 is unaffected.

**Consequences.** The renumbering touches this file and two test comments;
no code changes. The next free number is 279, which this record takes.

**Rejected.** *Keeping both as ADR-239.* The file would carry two different
decisions under one number, and every citation would be ambiguous.
*Renumbering the tasking ADR instead.* It is already merged and cited by
the runtime, `docs/ARCHITECTURE.md`, `guides/programming.md` and the driver
test, so moving it would break published references.

---

## ADR-280 — Host macOS SDK probe replaces the last `xcrun`; failed stub links retry with the real libSystem

**Context.** ADR-225 left two subprocess sites: the build-time
`xcrun --show-sdk-path` (for the host runtime bitcode's `-isysroot`) and the
driver's runtime fallback for the Mach-O `-syslibroot`. ADR-226/227 then made
the vendored SDK stub the default so user links need no Xcode, but the stub is
a curated subset: a C-interop program referencing socket APIs (`_socket`,
`_connect`, `_send`, `_recv`, `_getaddrinfo`, …) or `___memcpy_chk` fails at
link with `undefined symbol`. The workaround was manual — pass the real
`libSystem.B.tbd` through `--extra` — and both `xcrun` sites remained a
host-toolchain dependency (and a subprocess ADR-225 says should not exist).

**Decision.** Probe known SDK locations instead of asking a tool:
- `findMacOSSdk()` in `src/hostcrt.cpp` checks the CLT SDK first, then
  Xcode.app; a root counts when `usr/lib` is a directory. The driver uses it
  for the `-syslibroot` fallback when no vendored/embedded stub set exists.
- `CMakeLists.txt` uses `find_path(PLI_HOST_SDK NAMES usr/lib/libSystem.B.tbd
  PATHS ... NO_DEFAULT_PATH)` for the host runtime bitcode's `-isysroot`.
- The MachO link is two-pass: the first pass keeps the vendored sysroot (so
  the common program still links with no host SDK, and the vendor-sysroot
  test's no-leak assertion holds), with its output captured. If it fails and
  a host SDK exists, lld is retried with the real `usr/lib/libSystem.B.tbd`
  appended as an explicit input — lld resolves the remaining symbols in that
  final pass, exactly what the manual `--extra` workaround did. A successful
  retry suppresses the first pass's output; a failed retry reports only the
  retry's diagnostics.
- `linkExecutable` now calls `lld::lldMain` with the canonical driver name
  (`ld.lld`, `ld64.lld`, `lld-link`; MinGW stays `ld.lld` and is selected by
  its `-m i386pep`) instead of a driver's `link` entry point. Only
  `lldMain` destroys LLD's global context after a run; a direct second call
  would reuse the first pass's loaded dylibs and carry stale state into the
  retry, which was observed as the same undefined symbol reported again.
- `popen`/`pclose` and the `<cstdio>`/`<unistd.h>`/`<process.h>` shims leave
  `src/main.cpp`: the driver has no subprocess left.

**Consequences.** C-interop links (libnet's sockets) work with no `--extra`
and no `xcrun`; a machine with no SDK keeps the old undefined-symbol
diagnostic and grows the stub by a line (ADR-226). The vendored-sysroot test
still sees only the embedded stub path (the first pass succeeds), and the
clang-shadow test now covers the whole no-subprocess claim. CMake warns when
an Apple host has no SDK, since the runtime bitcode's `<stdio.h>` needs one.

**Rejected.** Extending the vendored stub with the socket surface — the
missing set is whatever libc a user's C-interop program references, so the
curated subset cannot be complete; the real SDK is already on every machine
that needs it. Making the real SDK the default `-syslibroot` — reintroduces
the host dependency ADR-227 removed and leaks `MacOSX.sdk` into `-v` output.
Requiring `--extra` for sockets — a manual workaround is not a compiler
behaviour. Keeping `xcrun` "because it is Apple tooling" — it is still a
subprocess whose answer can be recovered by a filesystem probe.

---

## ADR-281 — Vendored Winsock import library: Windows C-interop needs no extra link flag

**Context.** ADR-227's embedded MinGW sysroot carries the CRT, GCC helpers and
the Win32 import libs the PL/I runtime needs, but not Winsock. A C-interop
program that reaches `socket`/`getaddrinfo`/`WSAPoll` therefore failed at link;
libnet's CMake worked around it with `-Wl,/DEFAULTLIB:ws2_32` — the Windows
counterpart of the macOS `--extra libSystem.B.tbd` workaround ADR-280 removed.
Linux needed no change: musl's `libc.a` already exports the POSIX socket
surface (`socket`, `connect`, `getaddrinfo`, `poll`, …), which the existing
`socket_pair` test exercises through the vendored sysroot.

**Decision.** Vendor the authentic x86_64 `libws2_32.a` from mingw-w64 11.0.1
in `platform/windows-mingw/`, embed it with the rest of the sysroot (ADR-227),
and add `-l:libws2_32.a` to the default MinGW link just before the trailing
`libkernel32.a`. Import libraries have one archive member per export, so the
linker pulls only the thunks a program actually references: a non-networking
program gains no `WS2_32.dll` dependency. `tests/driver/winsock.sh` compiles a
C bridge using `WSAStartup`/`socket`/`closesocket`, links it through pli with
no extra flags, runs it, and prints PASS (skipped off Windows).

**Consequences.** Windows C-interop links networking code with no
`/DEFAULTLIB` and no `--extra`, matching macOS (retry with the real libSystem)
and Linux (musl libc). The archive is a build input only, like the other
MinGW libs; it does not change the runtime or the embedded sysroot's set
name. Programs using a Winsock export outside the library's list still fail
loudly at link, as with any missing import.

**Rejected.** A hand-written partial `ws2_32.def` stub like the macOS `.tbd`
files — Winsock's surface is large and versioned, and an import library is a
generated artifact whose exact form the linker expects. Requiring
`-lws2_32`/`--extra` — that is the workaround being removed. Linking
`libws2_32.a` as a whole archive — it would import the DLL even for programs
that never call it.

---

## ADR-282 — `SIZE` enforces the declared precision of `FIXED BINARY(p)`

**Context.** `DEFERRED-WORK.md` A2 is the ordering ADR-252 recorded: the
compiler must enforce a type's declared range before it can emit a range fact
for it. The `FIXED DECIMAL` path already checks the declared precision at a
narrowing conversion (`magTrap`); the `FIXED BINARY` path checks the storage
width only, so a value can sit inside the i32 slot while exceeding what the
declaration promises:

```pli
dcl a fixed bin(15);
a = 40000;      /* accepted today: 40000 fits an i32 */
```

**What "declared precision" means here.** `FIXED BINARY(p)` is a signed
integer with `p` magnitude bits plus its sign, so its range is
`[-2^p, 2^p-1]`: `FIXED BINARY(31)` covers the full i32 range and
`FIXED BINARY(15)` is `[-32768, 32767]`. The repo already pins that model —
`tests/core/on_size.pli` and `tests/corner_cases/condition_edge.pli` call
`2147483647` "MAX FIXED BIN(31)". This corrects ADR-252's worked example: with
`x` a `FIXED BINARY(31)` near `2^30`, `x + x` is `2^31-2`, which is *inside*
the declared range. The gap ADR-252 names is real but narrower than its
example: it appears when `p` is smaller than the slot (`FIXED BINARY(15)` in
an i32), not at `p = 31`.

**Decision.** Every conversion into a `FIXED BINARY(p)` value checks the value
against `[-2^p, 2^p-1]` and routes an out-of-range value to the `SIZE`
condition (rules (60)-(63),(86)):

* assignment, including array elements, structure members and multiple
  assignment — each converts to the target type before storing;
* `FLOAT` to `FIXED BINARY`, after the storage-range check that keeps
  `fptosi` defined;
* `BIT` to `FIXED BINARY`;
* `FIXED` to `FIXED BINARY`, checked before a narrowing truncation.

When a `SIZE` handler resumes, the value the assignment stores is wrapped
inside the declared precision: the low `p+1` two's-complement bits,
sign-extended. That is the value the slot would have held under `(NOSIZE)` if
the slot were exactly `p+1` bits wide.

The check is elided when the `SIZE` checks are off — the global
`--no-size-checks` or a `(NOSIZE)` prefix or block (rules (60)-(63),
ADR-110). No extra check is emitted when `p` fills the slot
(`FIXED BINARY(31)` in an i32, `FIXED BINARY(63)` in an i64): there the
storage check is already exactly the declared range.

**Consequences.** The gate is `tests/driver/precision_overflow.sh`: the three
conversion paths trap unhandled, an established handler resumes with `-25536`
for `40000` in a `FIXED BINARY(15)` and `-56` for `200` in a `FIXED
BINARY(7)`, `2147483647` stays legal in a `FIXED BINARY(31)`, and
`--no-size-checks` lets the wide-slot value stand.

This narrows what D1 can win. For `FIXED BINARY(31)` and `FIXED BINARY(63)`
the storage check *is* the precision check, so a range fact cannot remove it;
only a variable whose `p` is smaller than its slot has a fact narrower than
the storage check, and the check that replaces the storage check costs about
the same. `stampFixedBinRange` still stamps a `p`-bit signed range
(`[-2^(p-1), 2^(p-1)-1]`), one bit narrower than this decision's range;
D1 owns that function and must align it with the range defined here before it
emits the fact with the checks on.

**Rejected.** *Checking only when the source and destination types differ.*
A copy from another `FIXED BINARY(15)` can carry an out-of-range value when it
was produced under `(NOSIZE)`, by `UNSPEC`, or by a foreign callee; the
assignment is the point where the declared type must hold. *Checking
arithmetic results against a narrower declared precision.* The expression
type carries the storage-class sentinel (`p = 31` or `63`; see
`arithResultType`), so there is no narrower result precision to enforce;
propagating PL/I result precisions is B11's precision tail, not this item.
*Wrapping to the storage width on resume.* That leaves an out-of-range value
in the variable and makes the range fact false again.

---

## ADR-283 — The padding bits of a `BIT(n)` are not part of the value

**Context.** A `BIT(n)` is held left-justified in `ceil(n/8)` bytes, so the
low `8*ceil(n/8) - n` bits of the last byte are storage the language does not
name. Two decisions already depend on ignoring them — the masked-test merge
(ADR-243) and the whole-value comparison (ADR-275) — but the model itself was
never written down, and `OPTIMIZATION-BASELINE.md` §9.6 (C8) deferred the
`NOT` case for that reason.

**Decision.** The padding bits are indeterminate in storage and are not part
of the value.

* Every value operation ignores them. A comparison packs from the most
  significant bit and shifts them out (ADR-275); the test-merge masks stay
  inside the declared bits (ADR-243); a BIT-to-BIT assignment of a different
  length masks the last byte.
* `NOT` is the only operation that writes them. It complements the `n`
  declared bits and sets the padding bits to zero, so its result is
  canonical: two values that are equal as `BIT(n)` cannot differ in the
  padding after a `NOT`.
* `UNSPEC` is the only way to read the padding, because it reads raw storage.
  After a `NOT` it reads zero.

**Consequences.** `^x` is exact over the declared bits by construction, and
the byte-wise lowering may work on the whole byte. The gate is
`tests/ir/bit_padding.pli`: a `BIT(5)` `NOT` must lower to `xor i8 %b, -1`
followed by `and i8 %b, -8`, and the comparison packs with `lshr i64 %v, 3`.

**Rejected.** *Complementing the padding bits too.* Then a bit of storage that
the language does not name becomes observable through a later `UNSPEC`, and
two equal values can differ in a byte-wise path. *Leaving the padding bits
unchanged.* A dirty bit written by `UNSPEC` would then survive `NOT`, with the
same effect; normalising costs one `and`.

---

## ADR-284 — `FIXED BINARY(p,q)` stores the value scaled by `2^q`

**Context.** `Type::scale` carried `q` for a binary type from the start, but
only the decimal half of ADR-006 used it: literals, assignment, arithmetic,
`FLOAT` conversion and output all treated the stored integer as the value.
`tests/core/scaled.pli` pinned that model, and `OPTIMIZATION-BASELINE.md §9.4`
deferred the `sitofp`/`2^-q` patch (C5, reserved as ADR-244) until the language
feature existed. A3 supplies the feature.

**Decision.** A `FIXED BINARY(p,q)` variable holds `value × 2^q` in its integer
slot, with `q < p` as rule (16) already requires.

* A decimal or float literal converted to the type is scaled by `2^q`;
  `INITIAL` and `VALUE` use the same rule at compile time.
* `+`, `-` and comparisons rescale both operands to `max(q)`; `*` of two
  binary operands sums the scales, so the raw integers multiply directly.
* `FIXED BINARY → FLOAT` is `sitofp` followed by a multiply by `2^-q`, not a
  divide. The factor is a power of two, so the patch is exact. This serves C5
  and releases the ADR-244 reservation (D2).
* List-directed output and `DISPLAY` print the point exactly — a dyadic
  rational terminates — and list-directed input parses a decimal token into
  `value × 2^q`. The runtime entry points are `pli_put_list_fixed_scaled`,
  `pli_get_list_fixed_scaled` and `pli_display_fixed_scaled`.
* Assignment between fixed types follows the target: a binary scale-down
  truncates toward zero, a decimal target rounds half away from zero, and
  decimal → binary truncates at the target scale. A scale-up works in i128.
* A subscript must have scale 0 (ADR-277): a scaled value is not an address,
  so `checkSubscriptTypes` rejects scaled binary as well as scaled decimal.
* `PUT EDIT F` of a scaled binary goes through `FLOAT`, so it prints the
  value. A picture (`P`) formatter works in decimal and is diagnosed under
  rule (53) instead of printing the wrong image. Wide cross-base conversions
  also go through `FLOAT`; exact rescaling for those cases is B11.

**Consequences.** `tests/core/scaled.pli` is rewritten from the unscaled model
to the conformant one as a cited conformance change (Open decision 1).
`bad_scaled_subscript.pli` and `bad_scaled_picture.pli` are the negative gates,
and `bad_array_subscript_type.pli` now covers a scaled binary subscript. The
decimal tests are unchanged: their `10^q` model is separate.

**Rejected.** *Keeping the unscaled model.* It ships wrong values and the test
suite pins them. *Sending a scaled binary through the decimal picture
formatter.* That formatter reads the stored integer against a decimal point, so
`2.5` became `0.00`. *Lowering C5 as a divide.* Multiplying by `2^-q` is exact
too and avoids a divide on the conversion path. *Rescaling wide cross-base
conversions exactly now.* It needs a wider intermediate or an arbitrary
precision path; B11 records the refinement, and the `FLOAT` fallback is
documented rather than silent.

---

## ADR-285 — A file condition is keyed by its FILE variable's runtime slot

**Context.** The ON/SIGNAL/REVERT dispatch keys a condition by an integer:
0 is ERROR, negative constants are the fixed conditions, and a programmer-named
condition (rule (99)) is a hash of its name so every object file agrees on the
key. `ENDFILE` is a *file* condition: `ON ENDFILE(f)` names the file it applies
to, and rule (97) requires the reference. A hash of "ENDFILE" alone would make
every file share one handler, and a program that reads two files sequentially
would need its two ENDFILE units to disentangle.

**Decision.** `ON ENDFILE(f)`/`REVERT ENDFILE(f)` key the handler by
`kEndfileBaseCondKey - slot`, where `slot` is the FILE variable's compile-time
runtime slot and `kEndfileBaseCondKey` is a constant (currently `-1000`) shared
as `Stmt::kEndfileBaseCondKey` in `src/ast.h` and `RT_ENDFILE_KEY_BASE` in
`runtime/rt_file.c`. The READ runtime raises ENDFILE on a short read, looks up
the topmost handler for its slot's key, runs it with its capture context, and
resumes after the READ; with no handler the condition is unhandled and raises
ERROR, as before it was served. `SIGNAL ENDFILE` is diagnosed, because the
condition is raised by READ, not by the programmer.

**Consequences.** The gate is `tests/core/record_update.pli`, whose read loop
rises on `ON ENDFILE(master)` without a trailing end test (the handler clears a
flag). A second read after the loop start, fed by the same file, would run the
same unit. `bad_endfile.pli` pins the requirement that the reference be a FILE
variable.

**Rejected.** *A hash of the condition name only.* Two ENDFILE units on one
program would collide. *A per-slot dispatch key in the runtime alone.* The
compiler must compute the same key at `ON`, `REVERT` and `SIGNAL` sites, so the
formula lives with the other condition keys in `Stmt`.

---

## ADR-286 — Sequential record update: REWRITE, DELETE and the UPDATE open mode

**Context.** ADR-101 served the sequential record slice: `READ`/`WRITE` of one
fixed-size image (FIXED 8B, FLOAT 8B, BIT(1) 1B, CHAR(n) nB) on a
`RECORD SEQUENTIAL` file opened INPUT or OUTPUT. `REWRITE`/`DELETE`, the
`UPDATE` open mode, and `ON ENDFILE` stayed diagnosed. A master-file update
program needs all three: read a record, decide, replace or remove it, and stop
at the end of file.

**Decision.** `OPEN FILE ( f ) RECORD SEQUENTIAL UPDATE TITLE ('name')` opens
the file `r+b` (mode 2) so it can be read and written in place without a second
open; `UPDATE` is diagnosed unless combined with `RECORD SEQUENTIAL`, and with
`INPUT`. `REWRITE FILE ( f ) FROM (v)` overwrites the current record; `DELETE
FILE ( f )` removes it. The visible `(113)` option lines in the damaged scan
are reassigned to this rule per the scan note, and both take no options beyond
FILE in this slice — `KEYTO`/`IGNORE`/`NOLOCK`/`SET`/`EVENT` cannot apply to
sequential *update* records anyway (they belong to the keyed/direct
organisations of B7).

The runtime tracks each slot's current record as an `(offset, size)` pair,
set by every successful READ/WRITE and cleared on EOF, close and reopen.
`REWRITE` requires a current record and an unchanged size (a size change would
rewrite the wrong image), then seeks to the offset and writes in place.
`DELETE` shifts the tail of the byte stream down over the record and truncates
the file, so the next READ sees the following record; images carry no record
marker, so a delete is `O(bytes in tail)` — fixed-size images make that
`O(n - i)`.

**Consequences.** `tests/core/record_update.pli` writes a six-record master,
`ON ENDFILE`s its update pass, rewrites record 2 to 20 and deletes record 4,
then reads back `1, 20, 3, 5, 6` and an ENDFILE. `storage_asan.sh` runs it
under the sanitized runtime. `bad_record.pli` now pins that `REWRITE` needs a
`FROM` and `DELETE` takes no data clause; `bad_open_update.pli` pins that
`UPDATE` must be `RECORD SEQUENTIAL`. New platform seams `pli_plat_fseek`/
`pli_plat_ftell`/`pli_plat_ftruncate` (POSIX, or the 64-bit CRT pair on
Windows) are added to the darwin-sdk `libSystem.tbd` stub.

**Rejected.** *A fixed 2 GiB `int` position on Windows.* `_fseeki64` keeps
positions 64-bit there, matching the LP64 POSIX pair. *Overwriting in place by
rewriting from the file start.* The offset of the current record is already
known and a per-file `ftell` is O(1); a full rewrite would move the whole tail
on every update. *A marker-per-record layout.* The fixed-size image format has
no room for a marker without changing `READ`/`WRITE` too, which would break
`driver/record`.

---

## ADR-287 — `COPY`, `LINE(n)` and `DISPLAY REPLY` reuse the line-control runtime

**Context.** Rule (105) lists `COPY` and `LINE ( expression )` among the stream
options of `GET`/`PUT`, and the attested rule (114) allows
`DISPLAY (scalar) REPLY (scalar-character-variable)`. All three were diagnosed
unimplemented; `GET` `COLUMN` positioning was already served but the coverage
table still called it diagnosed.

**Decision.** `COPY` is a `PUT`-only option: `pli_copy` reads the remainder of
the current input record through `rt_next_char` and writes it to the active
output sink, terminating the output line. Reading is done under the input lock
and writing under the output lock, never both at once, so the two locks cannot
be taken in opposite orders. `COPY` with `STRING` has no input remainder to
echo and is diagnosed, as is `COPY` on `GET`. `LINE ( n )` reuses the existing
line-control entry points (`pli_put_edit_line`/`pli_get_edit_skip`), so it
advances n lines rather than maintaining a separate page line counter — the
same approximation the `LINE` format item already uses. `DISPLAY ... REPLY`
prints the value first (the prompt), then calls `pli_get_reply`, which reads one
line into a NONVARYING scalar character variable, truncating the excess and
blank-padding the remainder. A reply target that is not such a variable is
diagnosed. Dynamic repetition counts `(expr)(group)` stay diagnosed with rule
(48), pinned by `bad_edit_iter.pli`: a runtime data cursor would require a
per-item value table for every data format, which is out of scope here.

**Consequences.** `tests/core/line_put.pli` records the `PUT LINE(3)` golden,
`tests/driver/stream_opts.sh` echoes a remainder with `COPY` and skips a line
with `GET LINE(1)`, `tests/driver/display_reply.sh` feeds a reply on stdin, and
`tests/core/get_col.pli` pins `GET` `COL(n)`; `bad_copy_get.pli` and
`bad_display_reply.pli` pin the diagnostics. The coverage rows for (104),(105),
(106)–(111) and (114) now describe the served forms.

**Rejected.** *Treating `COPY` as valid on `GET`.* There is no output to receive
the remainder and IBM defines it as a `PUT` option. *A per-call page line
counter for `LINE`.* It would diverge from the `LINE` format item and require
`PAGESIZE` state the runtime does not track. *Reading the reply without a
length.* A NONVARYING target needs the truncate/pad rule; `pli_get_reply` takes
its capacity. *Lowering dynamic counts by unrolling a maximum.* That would
evaluate data expressions the program did not supply and change side-effect
order.

---

## ADR-288 — Picture output of a scaled `FIXED BINARY` truncates at the picture's decimal positions

**Context.** ADR-284 established that a `FIXED BINARY(p,q)` variable stores
`value × 2^q`, and rejected sending its raw integer through the decimal
picture formatter: the formatter read the raw integer against a decimal point,
so a scale-2 `2.5` printed as `0.00`. The gap was diagnosed under rule (53) and
recorded as B11.

**Decision.** `P` output of a scaled `FIXED BINARY` is served. Let `d` be the
number of fractional digit positions in the picture (after `V` or `.`). The
lowering computes

```
dec = trunc(raw × 10^d / 2^q)
```

in i128 and calls `pli_put_edit_pic` with the decimal value `dec` and scale
`d`. The arithmetic is integer, so the digit positions the picture shows are
truncated exactly, not rounded; this matches the existing decimal picture path,
which drops fractional digits beyond its scale. The sign passed to the
formatter comes from `raw`, so a negative value whose fraction truncates to
zero still takes its sign position. For the same reason a scaled binary stays
on the runtime interpreter: the constant folder cannot recover that sign from
the truncated value.

A picture with more than 18 fractional positions, or a declared scale of 127
or more (the i128 rescue has no positive power of two there), keeps a rule
(53) diagnostic rather than wrapping. The converted value shares the
formatter's existing 64-bit decimal range, the same limit a decimal picture
item has.

**Consequences.** `tests/core/scaled_picture.pli` pins `2.5` through
`ZZ9.99`, `-2.5` through `SZZ9.99`, truncation (`1.25` → `1.2`, `2.75` → `2`),
a high binary scale (`bin(31,15)` at `0.75`) and zero fill;
`bad_scaled_picture.pli` now gates the over-wide picture diagnostic. The work
also exposed a formatter bug for any value below one whose digits exactly fill
its scale: `0.75` at scale 2 printed `0.00` because the runtime and the
constant folder counted the fractional digits only when the digit count
exceeded the scale. Both now use `min(digits, scale)`, and
`tests/core/picture_fold.pli` pins the decimal case on the folded and runtime
paths. The `(44)–(55)` row in `GRAMMAR-COVERAGE.md` moves from "diagnosed" to
the served form, and B11 loses this item.

**Rejected.** *Converting through `FLOAT`.* `double` rounds where the picture
truncates and loses low digits for the wider `p` values the integer path keeps.
*Rescaling to the exact decimal `raw × 5^q` at scale `q`.* The product
overflows the formatter's 64-bit value for ordinary `q`, and the formatter
would then only trim it again. *A new runtime entry point.* The i128 rescale is
three IR instructions and keeps the `pli_put_edit_pic` ABI unchanged.

---

## ADR-289 — Wide cross-base FIXED conversion rescales exactly in i256

**Context.** ADR-284 made `convert()` rescale a narrow `FIXED DECIMAL` ↔
`FIXED BINARY` pair exactly in i128. The wide (>18 digit) DECIMAL pairs still
crossed through `FLOAT`, because `raw × 2^q` or `raw × 10^s` can exceed i128
when `raw` is i128. B11 named the gap. The detour is visibly wrong: a double
keeps 53 significant bits, so `2^53+1` loses its last digit, and the
`binary → wide DECIMAL` path truncated its half-away rounding instead of
rounding.

**Decision.** A cross-base pair that involves a wide DECIMAL and a `FIXED
BINARY` is rescaled exactly in i256:

* `DECIMAL → BINARY` computes `trunc(raw × 2^q / 10^s)` with a signed divide
  (truncation toward zero, the narrow path's rule), then applies
  `fixedBinPrecTrap` at `p`.
* `BINARY → DECIMAL` computes `(raw × 10^s + sign × 2^(q-1)) / 2^q`, the same
  half-away-from-zero rounding Y33-6003 gives the narrow path, then traps at
  the target's `10^p` precision through `wideMagTrap`, which compares at the
  i256 width because `10^p` does not fit i64.
* The `10^s` and `2^q` constants are built as `APInt` at 256 bits, so the
  compiler's own arithmetic stays 128-bit/portable. No runtime entry point or
  ABI changes.

`10^s` fits an i128 only for `s <= 38`. A scale beyond that keeps the ADR-284
scaled-`FLOAT` path as the documented limit; it is already outside the digits a
128-bit DECIMAL can represent meaningfully. The narrow (i64 or non-wide i128)
pairs keep their existing i128 path.

**Consequences.** `tests/core/wide_cross_base.pli` pins the exact decode and
encode around `2^53+1`, the negative side, half-away rounding, truncation, and
both SIZE traps. The `(86)` assignment rows in `GRAMMAR-COVERAGE.md` no longer
say the wide cross-base pairs go through `FLOAT`, and B11 loses this item.

**Rejected.** *Pre-scaling in i128.* Dividing before multiplying loses the low
digits the item exists to keep. *`long double`.* Its precision is target
dependent and still rounds. *A big-integer dependency.* i256 is the smallest
width that covers an i128 `raw` times `10^38`.

---

## ADR-290 — PICTURE variables are CHARACTER storage with a format template

**Context.** The parser accepted `DECLARE p PICTURE('ZZ9.99')` and kept the
string on the declaration, but sema ignored it. The name then received the
default `FIXED BINARY` type, so `p = 12.5; PUT SKIP LIST(p);` printed `13`:
a silent wrong answer in the `B1` picture family.

**Decision.** A picture declaration is a `CHARACTER(width)` value plus a
`picture` template carried by `Type`. `classifyPicture` expands repetition
factors and computes the output width (a `V` or the trailing `F(n)` occupies no
output position). The `picture` field is deliberately not part of type
equivalence: the storage type is `CHARACTER`, so character comparisons and
`PUT LIST` see the edited text.

A numeric source assigned to a numeric picture is formatted through the same
runtime interpreter as `P` output. The formatter core moved out of
`pli_put_edit_pic` into `pic_format`, and a new `pli_pic_format` entry writes
the field into the variable's storage. One interpreter therefore backs
`PUT EDIT ... (P(...))` and picture assignment; the diagnostic is not a second
implementation. A scaled `FIXED BINARY` source keeps the `P` rule: truncate at
the picture's fractional positions in i128 and take the sign from the raw
binary value.

The first slice serves numeric pictures from numeric sources, including array
elements and structure members. It diagnoses, with a rule number, the cases it
does not serve: an invalid picture string (19), a character picture (19), the
`F(n)` scaling factor (19), more than 18 digit positions or 127 output
positions (19), a character source for a numeric picture (86), picture-directed
`GET` (53/109), a wide `FIXED DECIMAL` source (53), and `INITIAL` with a
picture (26). Picture-to-picture assignment copies only when both sides carry
the same template.

**Consequences.** `tests/core/picture_var.pli` covers leading-zero suppression,
full width, `V`, repetition, sign positions, negative and `FLOAT` sources, plus
an array element and a structure member. `bad_picture_decl`, `bad_picture_char`,
`bad_picture_get` and `bad_picture_attr` pin the diagnostics. `B1` remains open
for `GET EDIT P`, sterling data and wide picture items.

**Rejected.** *A separate `TK::Picture`.* It would duplicate every CHARACTER
storage and comparison path for no run-time difference. *Formatting in
`IRGen`.* The runtime already owns the picture interpreter, and a second
compiler-side copy would drift from `P` output.

---

## ADR-291 — Picture-directed input parses at the picture's assumed point

**Context.** ADR-290 made `DECLARE p PICTURE(...)` a real CHARACTER value with
a format template, but `GET EDIT` still rejected every `P` item. A picture
variable could be written, not read, so the `B1` round trip was one-sided.

**Decision.** A new runtime entry, `pli_get_edit_pic(w, scale)`, reads a
picture-width field and returns an integer scaled by the picture's fractional
digit count. It skips blanks, commas, currency symbols and `+`; a `-`
anywhere sets the sign. Without a `.` every digit is already in picture
positions (`9V99` field `150` is 1.50 and returns 150 at scale 2); with a `.`
the digits after it are padded or truncated to the picture's scale. The
integer result is exact, unlike a `strtod` round trip through `double`.

`IRGen` wraps that integer in a `FIXED DECIMAL(picture-digits, scale)` value
and hands it to the normal conversion path. A numeric target rescales through
the existing exact `convert`; a PICTURE target formats through
`convertToPicture`, so input and output share one picture interpreter. This
also fixes the member/defined store path, which now routes CHARACTER targets
through `storeCharTo` instead of a scalar store.

The slice supports the picture characters `9 Z V . , + - S`, at most 18 digit
positions, and numeric or PICTURE targets. Sterling, `$`/`*` positions, `CR`/
`DB`, wide pictures and `GET LIST` into a picture keep cited diagnostics.

**Consequences.** `tests/core/picture_input.pli` round-trips positive and
negative fields, `V`, numeric and PICTURE targets, and a structure member.
`bad_picture_input.pli` and `bad_picture_input_char.pli` pin the unsupported
picture character and the plain-CHARACTER target. `B1` remains open for
sterling data, wide picture items and `GET LIST` into a picture.

**Rejected.** *Parse the field as `double` and reuse `F` input.* It loses
decimal money values at the conversion boundary. *Store the raw field in a
PICTURE variable.* The variable has to hold the picture-directed result, not
the input spelling, or a later `A` output would expose the unedited text.

---

## ADR-292 — List-directed input into numeric character data

**Context.** ADR-290 made `DECLARE p PICTURE(...)` numeric character data and
ADR-291 gave it edit-directed input, but `GET LIST` still rejected it. A
numeric picture variable has arithmetic attributes (Y33-6003), so the field in
the stream is an arithmetic value, not a character token; copying the token
would store the input spelling instead of the pictured value.

**Decision.** `GET LIST` of a PICTURE variable reads the token through
`pli_get_list_decfixed(picture.fracDigits)`, wraps the exact integer in a
`FIXED DECIMAL(precision, scale)` value and stores it through the normal
conversion path. `convertToPicture` then edits it with the same runtime
interpreter as assignment and `P` output. Scalar, structure-member and array
targets all use `storeGetTarget`, so no separate picture path was needed.

The reader truncates extra fraction digits, matching the picture formatter's
own truncation. This slice leaves the general list-directed exponent gap
unchanged; it is a decimal-reader concern shared with FIXED DECIMAL targets.

**Consequences.** `tests/core/picture_list.pli` covers a negative value with a
trailing sign position, a comma-separated positive value, an integer picture,
`V`, an array and a structure member. The old `bad_picture_get.pli` gap gate is
removed because the form now conforms. `B1` remains open only for sterling data
and wide picture items.

**Rejected.** *Copy the token into the CHARACTER storage.* It bypasses the
picture and breaks the arithmetic value. *Read the token as `FLOAT`.* It loses
decimal money values at the conversion boundary.


---

## ADR-293 — Wide PICTURE items use the 128-bit formatter

**Context.** `PICTURE` declarations stopped at 18 digit positions because the
formatter core worked on a `long long`. A `FIXED DECIMAL(p)` with `p` up to 38
already exists (ADR-191), so a wide value could not be assigned to or printed
through a picture of matching width. The picture character set and layout do
not change at 19 digits; only the digit store and its conversion boundary do.

**Decision.** The runtime `pic_format` core now takes the portable `PliI128`
and extracts digits with `pli_divmod10`. Thin wrappers keep the existing i64
ABI, while new `(lo, hi)` entry points serve wide DECIMAL values:

- `pli_pic_format_wide` for `PICTURE` variable assignment,
- `pli_put_edit_pic_wide` for a `P` output item,
- `pli_get_edit_pic_wide` for `GET EDIT P`, and
- `pli_get_list_decfixed_wide` for `GET LIST` into a picture.

`irgen` routes a `FIXED DECIMAL` with an i128 slot through those entry points;
narrow values keep the existing paths. Picture width remains capped at 127
output positions, and the numeric implementation limit is 38 digit positions.

**Consequences.** `tests/core/picture_wide.pli` exercises a 27-digit decimal
through assignment, `P` output, `GET EDIT P` and `GET LIST`, plus a negative
value with a trailing sign position. `tests/core/bad_picture_wide.pli` pins the
new 38-digit diagnostic. `B1` remains open only for sterling data.

**Rejected.** *Keep the 18-digit limit.* It would make a declared wide decimal
unprintable through a matching picture. *Copy the decimal text and patch
digits.* It would bypass the picture's zero suppression, sign and insertion
characters; the shared formatter must stay the single interpretation.


---

## ADR-294 — Sterling constants are fixed-point pence

**Context.** Rule (145) defines a constant as
`pounds . shillings . pence [ . pence-fraction ] £`. The scanner stopped at the
first fraction, so the pence field and the `£` suffix were unreachable. The
1966 PL/I specification makes the value precise: multiply pounds by 240, add
12 times shillings, then add pence. The pence fraction is the constant's
decimal scale.

**Decision.** `Lexer::lexNumber` recognises the second and optional third dot
of a sterling constant and consumes the UTF-8 `£` suffix. The parser converts
the three fields to a `FIXED DECIMAL` literal whose scaled value is pence:
`(pounds * 240 + shillings * 12 + wholePence) * 10^d + penceFraction`, with
`d` fraction digits. Shillings must be below 20 and whole pence below 12; a
malformed or over-38-digit constant is diagnosed with rule (145).

The value then uses the existing decimal constant path, so arithmetic,
`INITIAL`/`VALUE`, rescaling and wide-digit support need no new code.

**Consequences.** `tests/core/sterling.pli` checks three constants, including a
fractional halfpenny; `tests/core/bad_sterling.pli` pins the shillings range.
`B1` remains open only for sterling pictures, whose `G`/`M`/`H`/`P` editing is
a separate runtime formatter.

**Rejected.** *Treat the shillings field as a decimal fraction.* That would
turn `1.10.6£` into 0.1106 rather than 366 pence. *Parse sterling in the
preprocessor.* It is a language constant, and the lexer already owns the
suffix and field boundaries.


---

## ADR-295 — Sterling pictures format fixed-point pence

**Context.** ADR-294 made sterling constants fixed-point pence, but a
`PICTURE` beginning with `G` still fell into the generic numeric formatter. It
printed the `G` and `M` markers literally and treated the whole string as
decimal digits. The 1966 specification defines the sterling form as pounds,
shillings and pence subfields, with `G` and `M` carrying no output and the
value converted to fixed-point pence for arithmetic.

**Decision.** `classifyPicture` recognizes a sterling picture and records its
output width separately. This slice accepts:

- `G` at the start and three `M` subfield markers,
- `9`/`Z` digit positions in the pounds, shillings and pence fields,
- the literal separators `.`, `B`, `/`, `H` and `P` (H writes `S`, P writes
  `D`, B writes a blank).

The runtime `sterling_format` divides pence by 240 and 12 into the three
fields, applies `Z` suppression across the whole field, and emits the
separators. `sterling_read_field` reverses the mapping for `GET EDIT P`; a
pence value assigned through `GET LIST` uses the same conversion path. The
existing numeric picture paths are untouched because the classifier sets the
`sterling` flag before the generic layout walk.

**Consequences.** `tests/core/sterling_picture.pli` covers assignment, `P`
output, `GET EDIT P`, `GET LIST`, and zero suppression.
`tests/core/money_report.pli` is the money/report golden. Whole-pence values
only: fractional pence, sign editing, `6`/`7`/`8`, `T`/`I`/`R`/`Y`, `*`, and
`CR`/`DB` keep cited diagnostics. Sterling picture input above 18 digit
positions is diagnosed rather than narrowed (`bad_sterling_picture.pli`).

**Rejected.** *Format sterling as ordinary decimal digits.* It would ignore
the 240/12 radix and produce the wrong character value. *Route through the
constant parser.* Pictures are runtime templates, not source constants; the
two paths must share the pence value but not the parser.

---

## ADR-296 — Per-ALLOCATE bounds for a 1-D BASED array

**Context.** Rules (25),(89) served a BASED heap cell sized from the
DECLARE descriptor (`ALLOCATE x SET(p)`), and ADR-184 extended that to a
runtime-`(n)` DECLARE bound. The standard IBM idiom `DCL a(*) FIXED
BASED(p); ALLOCATE a(n) SET(p);` stayed diagnosed — both because a
non-parameter `(*)` was rejected and because the parser did not accept
`SET` after a dimension.

**Decision.** The parser accepts `SET`/`IN` after a dimension-attribute
(rule (88)). Sema serves one extent on a 1-D BASED array: it types the
bound, marks that axis dynamic, and leaves the multi-axis, `lb:ub` and
`*` forms diagnosed with rule (89). A `(*)` BASED array must receive an
extent at every `ALLOCATE`. IRGen sizes the block as `extent × elemSize`
and rewrites the `dynUb_` dope slot, so subscripts, `LBOUND`/`HBOUND` and
`DIM` read the ALLOCATE-time extent, not the DECLARE placeholder. Pass 2b
seeds the slot for a BASED axis with no DECLARE bound expression. The
compile-time constant-subscript check now skips every BASED array, since
the DECLARE extent is no longer authoritative; runtime
`SUBSCRIPTRANGE` remains the check.

**Consequences.** `based_alloc_dim.pli` pins the `(*)` declare, a fixed
DECLARE overridden by `ALLOCATE`, re-allocation with a new extent, and
`IN (area)`. `bad_based_alloc_dim.pli` re-pins the rejected shapes and
`bad_based_array.pli` keeps a multi-`*` axis as its negative.

**Rejected.** *Keep the DECLARE extent authoritative for the static
subscript check.* It rejects legal programs after an override. *Store
extents in the heap block header.* ADR-184 already reads the dope slots;
a header would split the overlay and heap representations.

---

## ADR-297 — `STRINGRANGE` is IBM's opt-in condition on `SUBSTR`

**Context.** Rules (60)-(63) parse condition prefixes and (91)-(99) serve
the establish/raise/pop machinery for ERROR, SIZE, SUBSCRIPTRANGE,
ZERODIVIDE, CONVERSION and programmer-named conditions. `ON STRINGRANGE`
was rejected by `parseCondition`, and an out-of-range `SUBSTR` silently
returned the clamped value with no condition raised. IBM makes
STRINGRANGE unusual: it is **disabled by default** and enabled only
within the scope of a `(STRINGRANGE)` condition prefix. Its implicit
action is also not an abort — it prints a message and continues with the
revised substring.

**Decision.** Serve STRINGRANGE on the `SUBSTR` function with the same
fixed-key dispatch as the other served conditions (key -5). Detection is
gated by a tri-state prefix flag carried on statements: `(STRINGRANGE)`
enables it, `(NOSTRINGRANGE)` disables it, and an unset value inherits
from the enclosing statement, so a prefixed `DO`/`BEGIN`/`PROCEDURE`
covers its body. A prefix on a PROCEDURE statement (including the
file-scope form `(STRINGRANGE): MAIN: PROC ...`, rule (2)) is inherited
by every statement parsed in that procedure. The argument triple raises
when `y < 1`, `z < 0`, or the substring reaches past the source's
current length; `y = LENGTH(x)+1` with `z = 0` is explicitly not a
raise. A handler resumes with the clamped value the existing lowerings
already compute. With no handler, IRGen calls a new
`pli_stringrange` entry that flushes pending output, prints the message
and returns, so execution continues (IBM's implicit action) instead of
aborting like the other served conditions.

**Consequences.** `on_stringrange.pli` pins the disabled default, the
two-handler stack with `REVERT`, the clamped resume values, the
`LENGTH+1`/zero-length exception, `SIGNAL`, a nested `(NOSTRINGRANGE)`,
and a `SUBSTR` inside an ON-unit body reached through the enclosing
prefix. `stringrange_implicit.pli` is the golden for the procedure-level
prefix and the notify-and-continue implicit action.
`bad_on_cond_stringrange.pli` pins the `CONDITION(STRINGRANGE)`
exclusion. The `SUBSTR` pseudo-variable is not checked: IBM documents
its out-of-range store as an invalid program that writes past `x`, so
the address-style write stays untouched.

**Rejected.** *Treat STRINGRANGE as enabled by default like
SUBSCRIPTRANGE is in this compiler.* It would raise on ordinary programs
and contradict IBM's stated default. *Abort when no handler exists.* The
implicit action is defined as a message plus normal return.

---

## ADR-298 — Tasking contract freeze (C1/C2 integration)

**Status:** accepted (Band C completion)

**Context.** ADRs 233–239 delivered the fiber backend (switch, park, wake,
overflow, stdin broker, AArch64 Windows switching). DEFERRED-WORK row C1 asks
for a matrix proof across backends; row C2 asks for the remaining QR2.8
features: `PRIORITY`, external async `CALL TASK`, and file-read parking. C2 is
blocked on C1: the contract must be frozen before its semantics are built on.

**Decision.** Freeze the tasking contract as follows, effective with this row.

1. **Priority range.** `PRIORITY(t)` yields `FIXED BINARY(15,0)`.
   `CALL ... PRIORITY(n)` accepts any numeric expression and truncates its
   value to `i32`; negative priorities are permitted. No additional clamping is
   performed.

2. **Relative-value semantics.**
   - `PRIORITY(t)` **reads** the task `t` handle's priority as the difference
     *t minus current*: `prio(t) − prio(self)`. Outside a running task (the
     main program before any task, or a non-task context) `self` is 0.
   - `PRIORITY(t) = n` **sets** `t`'s priority so that a subsequent read returns
     `n`: `prio(t) := prio(self) + n`. A set on a live task updates its
     scheduling priority for the next selection; a set on a completed task is
     stored and observed by later reads, but has no scheduling effect.
   - `CALL ... TASK(...) ... PRIORITY(n)` spawns the task with absolute priority
     `prio(self) + n`.

3. **Scheduler ordering.** Higher priority is favoured: `rt_next_runnable`
   scans the owning worker's local queue and selects the highest-priority
   fiber before falling through to the LIFO/steal order. Once a nonzero
   priority is in use, the just-spawned `runnext` task is folded into the local
   queue so it cannot outrank a queued higher-priority task. Same-priority
   tasks keep LIFO order. This ordering is a *soft guarantee*: priority raises
   the probability of earlier execution, not a hard deadline, but within a
   single worker the highest-priority runnable task always runs next.

4. **TASK-handle lifetime.** Handles are sequential `int` ids allocated by
   `pli_task_note`. The id is the 1-based index into a growable registry; it is
   not recycled, so a task that completes and whose fiber is recycled for a new
   spawn gets a *different* handle. `PRIORITY(t)` on a completed handle returns
   the last stored priority minus `prio(self)`; on an unnoted handle it returns
   0.

5. **OS-thread model.** Under `PLI_TASK_MODEL=os` the priority value is stored
   in the handle's registry entry but has no scheduling effect: POSIX
   `sched_setscheduler` is not used (it would need capabilities and a priority
   range the platform may not grant). The `PRIORITY` built-in still reads and
   writes the stored value, and `CALL PRIORITY` is accepted, so programs are
   portable across models. The contract for ordering applies only to the fiber
   model.

6. **Function-async `CALL TASK`.** Not delivered with this row. A `CALL` of a
   function procedure with `TASK`/`EVENT`/`PRIORITY` is diagnosed at rule (79):
   "CALL ... TASK on a function procedure is not implemented." Only external
   *entry procedure* async calls are accepted.

7. **File-read parking.** The broker parks a task for stream `GET` from a named
   `FILE` under the fiber model. Record `READ` still performs a blocking
   `fread`; moving it to the broker requires serialising record access and is
   tracked separately (DEFERRED-WORK C4).

**Consequences.**
- `runtime/pli_rt_abi.def` gains `pli_task_spawn_p` (priority-aware spawn),
  `pli_task_priority_of`, and `pli_task_set_priority_of`. Generated CALLs use
  `pli_task_spawn_p` even without a `PRIORITY` option (priority 0, so the task
  inherits the caller's priority), which also publishes the handle's fiber for
  later `PRIORITY(t) = n` updates; `pli_task_spawn` stays in the ABI for
  compatibility.
- `rt_fiber` gains an atomic `priority` and the TASK `handle`; the scheduler
  reads the priority at selection. `rt_task_local` is unchanged (priority
  follows the fiber, not the PL/I state).
- The legacy OS model counts live tasks and `pli_rt_fini` waits for them (up to
  two seconds), so a detached task cannot outlive the process teardown.
- The tasking matrix test (`tests/driver/task_matrix.sh`) runs the same program
  on fiber/1, fiber/4, os/1, os/4. Priority *values* are checked on every
  backend; priority *ordering* is checked only on fiber/1 because the OS model
  does not schedule by priority.

---

## ADR-299 — `DECLARE` in a `BEGIN` ON-unit

**Context.** Rule (91) compiles an ON-unit to a handler function without
the establishing frame, and rules (60)-(63)/(68) make a `BEGIN` block a
scope with its own automatics. Sema rejected every `DECLARE` inside a
unit because the handler runs off the establishing frame's call chain.
Ordinary ON-units declare work variables, so these units were a common
source-rewrite blocker (B4).

**Decision.** A `BEGIN` unit is treated as the block it is: sema opens a
child scope for it during declaration collection, so its `DECLARE` items
are unit locals that shadow outer names. The symbols are automatics of
the establishing procedure's frame, so the existing capture mechanism
carries their addresses into the handler exactly like any other whole
scalar automatic the unit touches. Storage therefore persists across
repeated invocations of the same handler, which matches IBM's
establishment-time allocation, and a second ON statement gets its own
locals. A bare `DECLARE` as the unit body is not an unconditional
statement and is diagnosed.

**Consequences.** `on_unit_decl.pli` pins a unit-local counter keeping
its value across two raises, a unit-local `CHAR` shadowing an outer
variable of the same name, and a second unit with its own locals.
`bad_on_unit_decl.pli` pins the bare-`DECLARE` diagnostic. INITIAL
values are applied once at procedure entry by the existing
`emitInitials` pass, not per establishment — the same model the
compiler already uses for `BEGIN` blocks. Unit locals that are arrays,
structures, or reached by subscript/qualified name still take the
existing "reaching an automatic variable" diagnostic; `DEFINE`,
`ENTRY`, `RETURN(value)`, and `GO TO` inside a unit are unchanged.

**Rejected.** *Allocate the unit's locals in the handler function.* It
would diverge from IBM's establishment-time lifetime and need a second
capture path for nested references. *Make unit locals static.* It would
break recursion and re-entrant handlers.

---

## ADR-300 — Locator-qualified member arrays `P -> S.A(i)`

**Context.** Rule (124) locator qualification addressed a based variable
through a pointer, and ADR-164 already let a locator qualify a whole
array subscript (`P -> X(i)`). The member-array form `P -> S.A(i)` stayed
diagnosed because the member path resolved the structure symbol's own
BASED pointer (`memberAddr`), so serving it naively would have silently
addressed the wrong block whenever the locator was not that pointer.

**Decision.** Sema types the locator, requires a POINTER and a BASED
structure whose path resolves to a member array of static extent, and
reclassifies the call as a subscript carrying the structure symbol and
the resolved field path. IRGen already had `locatorMemberAddr`, so both
the load and the store paths GEP the member array from the locator value
and index it with the member's own type. The declared BASED pointer is
not consulted; `Q -> S.A(i)` therefore addresses whichever block Q
points at.

**Consequences.** `locator_member_array.pli` allocates one block through
the structure's base and a second through another structure, then checks
that reads and stores through the second pointer leave the first block
alone, including a nested minor-structure member, a runtime subscript,
fixed and varying CHAR elements, a `GET STRING ... EDIT` target, and
`PUT`/`GET STRING` on a scalar member. The same pass corrected the
VARYING sink: it GEPs through the leaf type (length at field 0, data at
field 1) instead of the enclosing structure, so a VARYING member at any
position, or behind a locator, no longer overwrites its neighbours
(`string_io_addr.pli`). `bad_locator_member_array.pli` pins the
non-BASED diagnostic. Still diagnosed: a non-POINTER locator,
a dynamic member array, a cross-section, and a locator-qualified
array-of-structures member.

**Rejected.** *Keep resolving the structure's declared base.* It would
compile and then write through the wrong pointer, which is worse than a
diagnostic. *Require the locator to be the declared BASED pointer.* It
would remove the feature's reason for existing: reaching a block through
a copy of the pointer.

---

## ADR-301 — Any reference as a `FREE` locator

**Context.** Rule (90) is `FREE ( [reference ->] identifier
[IN (reference)] )`, where `reference` is the same general reference as
rule (124)'s locator: a pointer variable, a subscripted element, a
qualified member, or a locator chain. Assignments and ordinary references
already accept all of them (ADR-167), but `parseFree` read one bare word,
an optional `->` and another word, so `FREE pool(i) -> X` and
`FREE S.NEXT -> X` were syntax errors. The same parser also treated the
rule's outer parentheses as per-item wrappers, so the grammatical
`FREE (a -> x, b -> y)` failed on the comma.

**Decision.** Parse the freed operand with the ordinary reference parser
and keep the resulting expression as the `FREE` item. Sema now requires
the trailing identifier to be a plain based-variable name (no member path,
no subscript) and the locator to be a POINTER, which is the same shape
check every other locator gets; IRGen already emitted the item's locator
with `emitExpr`, so no lowering changed. The statement's parentheses wrap
the whole item list, and the lenient unparenthesised form stays accepted.

**Consequences.** `free_locator_expr.pli` frees a linked-list middle node
through `n1 -> node.next`, a tail node through `pool(2) -> node`, a block
through a simple pointer, two blocks in one `FREE (a -> x, b -> y)`, and
an AREA block through a locator with `IN`, checking each time that the
block the locator did *not* name is still intact. `bad_free_operand.pli`
pins the subscripted-base and qualified-base diagnostics. Still diagnosed:
an OFFSET locator (general locator typing accepts POINTER only), a
CONTROLLED free with a locator, and a base that is not BASED.

**Rejected.** *Keep the hand-rolled word parse and add a subscript case.*
It would need a third copy of reference parsing, and the qualified and
nested forms would stay unsupported. *Accept any expression as the freed
identifier.* `FREE pool(1)` would free the pool array's storage rather
than the block the element points at, which is the wrong block.

---

## ADR-302 — `USES`/`SETS` as `ENTRY` interface metadata

**Context.** Rule (34) makes `{ USES | SETS } ( {,• uses-sets-item••• } )`
an entry-name-attribute, and rule (38) defines an item as an
unsubscripted reference, an integer level number, or `*`. The lists name
the variables that the entry uses or sets so an interprocedural
optimizer can reason about calls; they do not change program behaviour.
The parser only knew `ENTRY` and `RETURNS` there, so a declaration with
either attribute failed as a syntax error (rule (9)) even though the
syntax is valid.

**Decision.** Accept both attributes on a `DECLARE ... ENTRY` in any
attribute order. The parser checks the item shape — `*`, an integer
constant, or a name/qualified name without subscripts — and stores the
texts on the item; sema copies them to the entry symbol's `entryUses` /
`entrySets`. Nothing consumes them yet: this compiler performs no
interprocedural analysis, so generated code is identical with or without
the attributes. On a storage item the attribute is not silently
dropped: sema diagnoses it with rule (34).

**Consequences.** `entry_uses_sets.pli` declares entries with all three
item shapes, a qualified reference, and `USES` before `ENTRY`; neither
declaration changes the program's output. `bad_uses_sets.pli` pins the
storage-item diagnostic and `bad_uses_sets_item.pli` the subscripted and
non-integer item diagnostics. The lists are deliberately not resolved
against the current scope: on an external entry they describe the
callee's variables, which the caller cannot see.

**Rejected.** *Reject the attributes as unimplemented.* They are valid
syntax with no behavioural effect, so rejecting them blocks correct PL/I
source for no benefit. *Resolve the names in the declaring scope.* It
would report false errors for a callee's variables. *Ignore the list
without checking its shape.* A subscripted item or a non-integer level
is malformed and should cite rule (38).

---

## ADR-303 — `AREA(*)` as an adjustable area size

**Context.** Rule (20) is `area-attribute ::= AREA [ ( expression | * ) ]`.
The parser rejected the asterisk with "AREA(*) adjustable size is not
implemented", so a procedure could not declare the parameter form that
IBM defines: with `AREA(*)` the size is inherited from the argument,
while a parameter declared `AREA(n)` already shared the caller's region.
An ENTRY descriptor had a separate refusal for any `AREA(size)`.

**Decision.** `AREA(*)` sets an item flag and is accepted on a procedure
parameter (a PROCEDURE statement parameter or an ENTRY-statement
parameter); the region pointer arrives from the caller, so no region is
created and no size is stored. On a non-parameter the declaration is
diagnosed with rule (20), because the region would have no size. An
ENTRY descriptor consumes the parenthesized size, starred or not: the
size is not part of the call ABI, so it cannot change the emitted call.
The same pass made a STATIC AREA reachable by the existing rule (20)
diagnostic — the STATIC keyword is normally a warned no-op, but an
automatic region would silently lose the STATIC lifetime.

**Consequences.** `area_star_param.pli` allocates a block in a `area(*)`
parameter, proves the caller sees the value through its own based view,
and frees the block back into the caller's region (the runtime refuses a
block from another region). `bad_area_star.pli` pins the non-parameter
diagnostic. Still open: a real STATIC/EXTERNAL area (module-wide storage
created once), arrays of AREA/OFFSET, and offset arithmetic.

**Rejected.** *Give a non-parameter `AREA(*)` a default size.* It would
silently pick a lifetime and capacity the source never asked for.
*Keep refusing the descriptor form.* A caller's descriptor cannot know
the callee's region size, so the refusal blocked correct declarations
for no ABI reason.

---

## ADR-304 — arrays of AREA keep one region per element

**Context.** Rule (20) allows `AREA` as a storage attribute, and the type
system already carried `AREA` through `elementType()`, so `DCL ar(2) AREA(256)`
declared a buffer of region pointers. Sema rejected it outright and the entry
pass would in any case have created a single region and stored it over the
first element. IBM treats each element as an independent area, so an array is
the natural way to keep several pools of the same size.

**Decision.** Every element of an AUTOMATIC AREA array gets its own region,
created at entry and destroyed on exit like a scalar area. The creation and
destruction lists hold the *slot* of each region pointer (a scalar's alloca, or
a GEP to one element) instead of a `Symbol*`, so the epilogue can free them all
in one loop. `IN ( ar(i) )` accepts a subscripted AREA reference in ALLOCATE
and FREE; the general AREA predicate rejects a whole array, because the array
is a buffer of regions rather than a region, and rejects a runtime extent,
because one region per element would need a creation loop that this stage does
not emit.

**Consequences.** `area_array.pli` allocates from three elements, checks that
blocks survive independently, frees each block back into the region that owns
it, and passes an element and the whole array to `AREA(*)` parameters — the
array parameter sees the caller's regions. `bad_area_array.pli` pins the
variable-bound diagnostic and the whole-array `IN` diagnostics for rules (88)
and (90). Still open in this row: real STATIC/EXTERNAL area storage, arrays of
OFFSET, and offset arithmetic.

**Rejected.** *Flatten an array of AREA into one big region divided by the
element count.* Elements are then not independent, and a `FREE ... IN(ar(2))`
could return a block that `ar(1)` owns. *Allow the whole array in `IN`.* It was
accepted by the predicate and lowered to a load of the whole `[N x ptr]` value,
producing an invalid module; the diagnostic is the honest fix.

---

## ADR-305 — multi-axis iSUB overlays

**Context.** Rule (134) is `isub ::= integer SUB`. ADR-048 served one iSUB
dummy in one base subscript and made the item a 1-D overlay of that axis, and
the parser threw the dummy's number away. Y33-6003's own example is
`DECLARE X(10,10), Y(5) DEFINED X(2*1SUB,2*1SUB)`, where the same dummy drives
both base axes — so the number (and repeated dummies) must carry meaning, and
the 1-D restriction was too narrow.

**Decision.** `kSUB` names the k-th subscript of the item. Every base
subscript slot keeps either a compile-time constant or an item axis with its
own affine coefficients, so the base index for a slot is
`mult * item_index[k] + add`. The same item axis may drive several slots (a
diagonal overlay), and the axes may cross (`g(2SUB,1SUB)` is the transpose).
The element address evaluates every item subscript exactly once — a repeated
dummy must not run an expression twice — then maps one base index per base
axis, bounds-checking each mapped slot and clamping on a resumed
SUBSCRIPTRANGE exactly as the 1-D form did. A dummy past the item's rank, an
item axis no dummy maps, and an affine image outside its base axis are
diagnosed with rule (134).

**Consequences.** `isub_multi.pli` writes through a transpose and reads it
back through the base, proves a diagonal overlay leaves off-diagonal
neighbours alone, and checks `2*1SUB` on both axes; `bad_isub_defined.pli`
pins the three new diagnostics. `isub_defined.pli` and `isub_arith.pli` stay
green unchanged, so the 1-D path is the same code with a one-slot map. The
symbol now carries per-slot vectors instead of a single axis and coefficients;
`hasIsubOverlay()` replaces the old `definedIsubAxis >= 0` test at every
routing site.

**Rejected.** *Keep the dummy number decorative.* It would make the standard
Y33-6003 diagonal form unrepresentable. *Require every item axis to map to a
distinct base axis.* That forbids the diagonal, which is exactly the case the
cross-check in rule (134) prints.

---

## ADR-306 — `DEFINED ... POSITION(n)`: a character-positioned string overlay

**Context.** Rule (24) is `defined-attribute ::= DEFINED basic-reference
[ POSITION ( integer ) ]`. ADR-047/048 deferred `POSITION` and diagnosed it. IBM
calls the form *string-overlay defining*: the base and the defined item are
CHARACTER (or BIT/GRAPHIC) strings, `POSITION` names the element of the base at
which the item begins, and the item need not have the base's length. IBM's own
messages pin the two rules that matter here: a position below 1 is an error
(IBM1402I), and an item that runs past its base is an error (IBM1375I). IBM2130I
forbids `POSITION` with iSUB defining.

**Decision.** `POSITION(n)` positions a **scalar CHARACTER** item inside a
CHARACTER base (a scalar string or a string array, counted across elements) or
inside one constant-subscripted base element. The position is 1-based, matching
IBM; sema checks `n >= 1` and `n - 1 + N(item) <= N(base)` at compile time, so no
runtime check is emitted. A positioned overlay keeps `definedBase` and stores the
0-based byte offset in `definedPos`; `IRGen::addressOf` computes the base (or
base-element) address as before and then takes a byte GEP by `definedPos`. A
CHARACTER is one byte, so no bit-level addressing is involved and a load/store
through the overlay is an ordinary string reference, which reaches the base.
`POSITION` with a BIT base (bit-granular positions), a numeric base, an array
item, an unbounded extent, a position below 1, an overrun, and an iSUB base are
diagnosed with rule (24).

**Consequences.** `defined_pos.pli` reads three windows of one 20-character buffer
and writes through the middle one, checks a window inside an array element, and
pins that a neighbouring element is untouched; `bad_defined_pos.pli` pins the six
diagnostics. `defined.pli`, `defined_diff.pli`, `isub_defined.pli` and
`isub_arith.pli` are unchanged, so an unpositioned overlay takes exactly the old
path. B8's `POSITION` item moves to served; the row stays open for `DEFINED X(i)`
runtime bases and the descriptor tail.

**Rejected.** *A byte offset with 0 meaning the start.* IBM's grammar says
`integer`, its message says a constant below 1 is invalid, and its arity rule
`n <= N(b) - N(d) + 1` only balances at 1-based counting. *Diagnosing differing
lengths.* That is the whole point of the form — IBM2656I warns when a
different-length declaration is taken as simple defining instead. *Serving BIT
positions now.* A bit position needs bit-granular extract/insert; a separate
slice, kept diagnosed.

---

## ADR-307 — `DEFINED` with a runtime base subscript

**Context.** Rule (24) allows the base of a `DEFINED` overlay to be a
`basic-reference`, which may be subscripted. ADR-048 served constant subscripts
and the iSUB forms; a non-constant subscript was diagnosed ("DEFINED base
subscripts must be constant integers"). IBM evaluates that subscript at each
reference to the defined item, so `DCL Y FIXED BIN(31) DEFINED A(I);` makes `Y`
a live alias whose target follows `I` — the natural way to write a
subscript-dependent view without a POINTER.

**Decision.** A base subscript parses as an expression (the iSUB forms are still
recognised first, so `m*kSUB±c` keeps its meaning). Sema types the expression,
requires an integer type (the same scale-0 FIXED rule the compiler already
applies to ordinary subscripts, ADR-277), and accepts a scalar item of the base's
element type. The expression is lowered to HIR and attached to the symbol as
`definedIdx`, one entry per base axis; `IRGen::definedConstAddr` emits the index
per axis — the constant when there is no expression — so the address is rebuilt
at every reference to the item, exactly as IBM specifies. A runtime index is
bounds-checked against its base axis and clamped on a resumed SUBSCRIPTRANGE slip,
the same contract the iSUB and ordinary array paths use; `(NOSUBSCRIPTRANGE)`
still elides the check. A runtime subscript combined with iSUB defining is
diagnosed with rule (134) — the iSUB map multiplies the item's own subscripts, and
a slot that changes per reference has no place in it — and a CHARACTER or scaled
subscript keeps the ordinary (126) diagnostic.

**Consequences.** `defined_runtime.pli` points one alias at three different
elements by changing `i`, checks that the other elements keep their values, uses a
mixed constant/runtime list (`b(2,i)`) and an expression (`a(i+1)`), compares
`ADDR` with the selected element, and writes every element of an array through
the single alias in a loop. `defined_runtime_range.pli` proves both out-of-range
directions trap and resume at the nearest bound; `bad_defined_runtime.pli` pins
the four diagnostics. The `POSITION` overlay (ADR-306) composes with a runtime
subscript for free, because it adds its byte offset to whatever address the
element-overlay path computed. A base named by a runtime extent (a BASED `(*)`
array or a dynamic DECLARE) is now diagnosed with rule (126): the flat element
GEP needs the base's compile-time shape, and the old acceptance addressed past
the declared placeholder extent (an `inbounds` GEP that LLVM may treat as
poison). B8 loses its `DEFINED X(i)` line and stays open only for the descriptor
tail.

**Rejected.** *Fold constant expressions and treat them as compile-time indices.*
A folded constant would need the same evaluation the runtime path already does;
the compile-time bounds check is the only loss, and it still applies to a literal.
*Evaluate the subscript once and cache it on the symbol.* That is a stale alias —
IBM's per-reference evaluation is observable when the index changes between
references, which is the whole point of the form.

---

## ADR-308 — `ABNORMAL`/`NORMAL`: a declared return point for an entry

**Context.** Entry-name-attributes (rule (38)) include `ABNORMAL(label-name)`
and `NORMAL`. IBM defines `ABNORMAL` as: when a procedure invoked through the
entry returns, control passes to the named label instead of the statement after
the `CALL`. It is the PL/I way to give a family of subroutines one shared exit
without threading a status flag through every caller. `NORMAL` names the
ordinary return point and exists to cancel an `ABNORMAL` inherited from a group
or `LIKE` declaration. The compiler previously rejected `ABNORMAL` at parse
time, so the attribute was unusable.

**Decision.** The attribute parser accepts either form on an `ENTRY` declaration
in any attribute order. Sema accepts `ABNORMAL` only on an entry, refuses it on
a function entry (a `RETURNS` value comes back through the call itself), refuses
it together with `NORMAL`, refuses it on an `ENTRY VARIABLE` (an assignable
procedure value has no fixed label), and refuses an asynchronous `CALL` to such
an entry (a task has no caller to return to). The label is resolved after the
procedure's labels are collected: it must be a label of the declaring procedure
and must sit at that procedure's top level, so the branch can never land in an
inactive `BEGIN` block — a narrower, sound version of IBM's "same block as the
declaration" rule. Because the label lives in the declaring block, only a `CALL`
emitted in that same procedure can branch to it; a call from a nested or outer
procedure is diagnosed instead of silently returning normally. IRGen branches to the label's block right after the call, so
the statement that follows is emitted but unreachable, and it restores the ON
depth through `onExitDepth`, exactly as `GO TO` to the same label does, so the
handlers of a `BEGIN` block the call sat in are reverted. `NORMAL` is recorded
and changes nothing, which is correct because this compiler does not propagate
`ABNORMAL` through group or `LIKE` declarations yet.

**Consequences.** `abnormal_entry.pli` is a golden test: a `NORMAL` entry returns
normally, the `ABNORMAL` entry's following `PUT` never prints, and control lands
on the label. `bad_abnormal_entry.pli` pins the six diagnostics. Nothing changes
for an entry without the attribute: the branch is emitted only when the symbol
carries a resolved label. B9 loses its `ABNORMAL`/`NORMAL` item.

**Rejected.** *Accepting a label inside a nested `BEGIN`.* It needs the
declaration's own block chain to be compared with the label's, which this pass
does not carry; the conservative top-level rule rejects some legal programs with
a cited diagnostic instead of jumping into a possibly inactive block. *Making
`ABNORMAL` a property of the called procedure rather than of the entry name.* It
is an entry attribute: the same body reached through a different, `NORMAL`
entry must still return normally.

---

## ADR-309 — `UNDEFINEDFILE(f)`: a per-file condition for a failed `OPEN`

**Context.** Rule (97)'s file conditions were served one at a time. `ENDFILE(f)`
(ADR-285) established the pattern: the condition is keyed by the `FILE`
variable's runtime slot, so every file carries its own handler, and the runtime
raises it from the operation that detects the event. `UNDEFINEDFILE(f)` is the
second such condition, and the one a batch program needs most: it is the only
way to react to an input data set that is not there. The compiler diagnosed the
name, and a failing `OPEN` called `pli_signal_error` unconditionally, so the
condition could not be caught at all.

**Decision.** `UNDEFINEDFILE` joins `ENDFILE` in one parser branch (both demand
`( file )`), gets its own key base (`Stmt::kUndefinedfileBaseCondKey = -2000`,
mirrored by `RT_UNDEFINEDFILE_KEY_BASE` in `runtime/rt_file.c` so the two ranges
cannot overlap), and rides the existing `ON`/`REVERT`/`SIGNAL` statement paths.
The runtime raises it from both `pli_file_open` and `pli_file_open_record`; a
handler runs with its capture context and resumes after the `OPEN`, leaving the
file closed, and with no handler the condition takes its implicit action, ERROR,
which aborts exactly as the unconditional call did before. `SIGNAL
UNDEFINEDFILE` is diagnosed with rule (93), like `SIGNAL ENDFILE`: the condition
belongs to the runtime.

A resumed handler leaves the file unopened, so a later transfer would have
reached the *console*: `pli_put_select` fell back to SYSPRINT and
`pli_get_select` to SYSIN whenever the slot held no stream. Both now raise ERROR
(`PUT`/`GET` to a file that is not open) and, on output, discard what a resuming
ERROR handler lets through. That also closes the same hole after `CLOSE`.

**Consequences.** `undefinedfile.pli` pins per-file dispatch: a successful open
raises nothing, each failing open runs only its own file's unit, and the unit
stays established across opens. `driver/undefinedfile` covers the default
action, `REVERT`, resume, `PUT`/`GET` on the closed file, and the RECORD open
path. `bad_undefinedfile.pli` and `bad_undefinedfile_nofile.pli` pin the two
diagnostics. B4 moves `UNDEFINEDFILE` from "unserved condition kinds" to served;
the arithmetic and tasking kinds and the keyed-I/O file conditions stay open.

**Rejected.** *Making the handler's resume retry the `OPEN`.* IBM continues with
the statement after the `OPEN` and leaves the file undefined; a retry loop would
change the program's control flow. *Raising `UNDEFINEDFILE` again on the later
transfer.* The condition describes the `OPEN`, not the `PUT`/`GET`; ERROR is the
condition for using a file that is not open, and it is what the RECORD path
already raised. *Tracking the file for `FILENAME()`.* The builtin still reports
blank inside a file-condition unit because the runtime does not carry the
current file on the condition stack; that stays a recorded limitation.

## ADR-310 — `STATIC` AREA regions live for the whole program

**Context.** `AREA` was created at procedure entry and destroyed on exit (rule
(20)), so a block allocated in a callee died with the callee's activation. The
`STATIC` storage attribute was a warned no-op for every variable, and `DCL a
AREA(n) STATIC` was diagnosed with rule (20) since ADR-303, because treating it
as automatic would let a program return a pointer into a freed region. Static
areas are how PL/I code keeps a long-lived pool across calls — the caller
allocates in the callee's region and frees the block a call later — so the
diagnostic protected against a silent use-after-free but left the feature
unserved.

**Decision.** A static AREA is real static storage. Sema marks the symbol
`isStatic` when the declaration carries STATIC (a parameter is diagnosed: it has
no storage of its own), so `emitGlobals` gives it a module global slot — a
pointer, or an array of pointers for an AREA array — and the symbol stays out of
`localSyms`, which skips the per-activation create/destroy pass. The region is
created on first use instead of at program load: `pli_area_lazy(slot, n)` creates
the region when the slot is null and returns it. Every path that reads an area
value goes through it — a scalar reference (in `addressOf`) and an element of a
static AREA array (in `loadArrayElement`) — so the declaring procedure, an
internal procedure, a package body and an `AREA(*)` argument all share the same
region regardless of which runs first. A whole static AREA array passed to an
array parameter materialises every element before the call, because the callee
reads the slots directly. The region is never destroyed: it belongs to the
program, and process exit reclaims it. The parser now defers the "STATIC has no
effect" warning until the declaration's attributes are known, so an AREA
suppresses it while a plain STATIC variable still gets it.

**Consequences.** `area_static.pli` pins the lifetime (a block read after its
allocating procedure returns), reuse across activations (a second activation
FREEs a block made by the first in the same region), independent element
regions, the whole-array parameter pre-create, the `AREA(*)` hand-off, a
BEGIN-block static area and a package-level area shared by its member procedures
(`area_static_package.pli`). `bad_area_static.pli` pins the two remaining
diagnostics: an EXTERNAL area (cross-module region sharing, still open) and
STATIC on a parameter. B5 moves static areas to served; EXTERNAL areas, arrays
of OFFSET and offset arithmetic stay open. An AREA structure member is still
accepted but never creates a region; that pre-existing hole is recorded for a
follow-up rule-(20) diagnostic.

**Rejected.** *Creating the regions in `llvm.global_ctors`.* A constructor runs
before the runtime's `main` installs its state, and it would create regions for
areas a program never touches; first use is simpler and adds no new codegen
mechanism. *A per-entry guard in the declaring procedure.* An internal procedure
or an `AREA(*)` callee can reach the area before the declaring procedure's first
entry, so the guard would have to be duplicated in every procedure that can see
the symbol. *Destroying the region at program exit.* Static storage has no
per-module teardown path and the process reclaims it; a static area is
program-lifetime by definition. *Extending static storage to every variable.*
Plain STATIC variables are still automatic (warned); serving them needs
INITIAL-once, static-link and capture semantics, which is separate work.

## ADR-311 — Offset arithmetic: `OFFSETADD`, `OFFSETSUBTRACT`, `OFFSETDIFF`

**Context.** ADR-170 lowered an OFFSET to the same opaque address as a POINTER
and kept arithmetic mixing diagnosed: `p + 4` on an OFFSET is not PL/I.
Enterprise PL/I gives locator movement its own built-ins — `OFFSETADD(x,y)`
adds a byte count to an offset, `OFFSETSUBTRACT(x,y)` is `OFFSETADD(x,-y)`, and
`OFFSETDIFF(x,y)` returns the FIXED BINARY(31,0) byte distance between two
offsets — and none were served. Reaching a field inside a block therefore meant
declaring a BASED structure over the whole block. B5 still listed "offset
arithmetic" as open.

**Decision.** Sema types the three built-ins and checks their signatures:
ADD/SUBTRACT take an OFFSET and a numeric byte count, DIFF takes two OFFSETs.
The count converts through the ordinary numeric conversion to FIXED
BINARY(31,0), so a scaled decimal (`4.0`) arrives as 4 and a negative count
walks backwards. An OFFSET is an absolute address (ADR-170), so IRGen emits one
non-inbounds `i8` GEP for ADD (the count negated for SUBTRACT) and a `ptrtoint`
subtraction truncated to `i32` for DIFF. No runtime support is needed, and
there is no bounds check, exactly as IBM specifies.

**Consequences.** `offset_arith.pli` allocates one three-field block and
reaches the second and third fields through `OFFSETADD`, walks back with
`OFFSETSUBTRACT` and with a negative `OFFSETADD`, checks byte distances with
`OFFSETDIFF`, converts a scaled decimal count and confirms that the null offset
plus zero is still null. `bad_offset_arith.pli` pins arity (rule (123)), the
OFFSET operand requirement (rule (22)) and the numeric count (rule (123)). B5
moves offset arithmetic to served; EXTERNAL areas and arrays of OFFSET stay
open. A CHARACTER or BIT count is diagnosed in this stage because the general
string-to-number conversion is not served; numeric counts are. The conversion
built-ins `OFFSET` (a pointer relative to an area) and `OFFSETVALUE` (an
integer to an offset) also stay open: our offsets carry no area base, so
address arithmetic cannot serve them faithfully.

**Rejected.** *Defining `+`/`-` on OFFSET operands.* IBM spells locator
arithmetic with the built-ins, and ADR-170's rule that arithmetic mixing stays
diagnosed is unchanged. *Returning a POINTER.* The result is still a locator
into the same area, so the OFFSET type is kept and assignment to a POINTER
stays an explicit locator conversion. *An inbounds GEP.* The moved address may
point outside the allocated block (IBM does not require the result to stay
inside), so `inbounds` would promise more than the language does.

## ADR-312 — Arrays of `OFFSET`; an OFFSET is a full locator

**Context.** ADR-170 made an OFFSET an opaque locator into an AREA, but sema
diagnosed an array of OFFSET and treated OFFSET as a value only: the locator
before `->` had to be a POINTER, and the SET target of ALLOCATE had to be a
plain variable. Code that manages several blocks in one area therefore kept a
scalar offset per block, and `slots(i)` could only be read and assigned. In
IBM PL/I an OFFSET is an ordinary dimensioned attribute and a full locator: it
can qualify a BASED reference, be a SET target, and be freed through.
ALLOCATE also requires `IN ( area )` whenever the SET target is an OFFSET.

**Decision.** Arrays of OFFSET are served with the ordinary array
representation — the dimensions live on the type, and the elements are opaque
addresses. Three paths were opened:

- `SET` takes any assignable locator reference — a scalar, an array element
  `slots(i)`, or a member — and ALLOCATE shares GET's reference store, so the
  block address lands in that element or member. An OFFSET target additionally
  requires `IN ( area )` (rule (88)).
- The locator before `->` may be a POINTER or an OFFSET, so
  `slots(1) -> rec.v` addresses the block held in the element. The same rule
  guards FREE's locator (rule (90)).
- A whole array remains rejected as a locator or SET target, and the offset
  arithmetic built-ins require scalar operands.

**Consequences.** `offset_array.pli` allocates two blocks into two elements,
writes and reads through each element, moves one element with `OFFSETADD`,
frees one block by its element and checks the other survives, and nulls and
compares an element. `bad_offset_array.pli` pins the whole-array SET target
(88), a bad AREA association on an array declaration (22), the missing IN for
an OFFSET target (88), and a non-BASED `->` target (124). B5 loses arrays of
OFFSET. Still open there: EXTERNAL areas, the `OFFSET`/`OFFSETVALUE`
conversion built-ins, and the check that an OFFSET's associated AREA matches
the `IN` area it is set from (rule (22)).

**Rejected.** *Treating a whole array as a locator.* An array is not a value;
each element is. *Allowing an AREA as a `->` locator.* An AREA names a region,
not a block; the checks spell out POINTER or OFFSET rather than using
`isLocator()`, which also accepts AREA. *Keeping the POINTER-only rule.* An
OFFSET is a locator by rule (22); refusing it forced a scalar copy of every
element.

---

---

## ADR-313 — The POSIX fiber stack comes from an arena and grows in chunks (amends ADR-236, ADR-239)

**Context.** ADR-236 gave Windows a stack arena and ADR-239 made a Windows
fiber stack grow in chunks; POSIX was left with the older shape: every fiber
stack was its own `mmap` of the *whole* ceiling, read-write, plus an
`mprotect` guard and an entry in a 4096-slot guard table the signal handler
scanned linearly. Fan-out of twenty thousand live tasks therefore made
twenty thousand kernel reservations, twenty thousand guard entries (the
table overflows at 4096, after which an overflow on a later stack was a bare
crash) and twenty thousand read-write mappings, so the kernel had to build a
page-table entry per fiber's ceiling rather than per touched page. The
benchmark read 13.4 us/task, 24.8x Go.

**Decision.** POSIX now uses the Windows design: an arena of stack slots
(one `mmap`, `RT_ARENA_SLOTS` slots of `usable + page`), reserved
`PROT_NONE` and committed as the stack grows. `pli_plat_stack_alloc` takes a
slot from the arena's free list and commits only the top chunk (64 KiB);
every page below it stays uncommitted until something touches it. A fault
below the committed part of a slot makes the signal handler commit the
chunks from the top down to the faulting chunk and return, so the faulting
instruction is re-executed. The handler names the slot by arithmetic from
the arena base, so it searches no table: the arenas are one lock-free list,
and the 4096-entry guard table is gone. A fault below the slot's usable
region, or in its bottom chunk, is the stack running out, and is reported as
it was before (ADR-237). A released slot goes back to its arena with its
pages still committed, so the next task that takes it pays no fault.

**Measurements** (macOS 26 arm64, 20 000 tasks, 21 interleaved runs, median;
`benchmarks/run_tasking_bench.py` binaries):

| Workload | before (mmap per stack) | after (arena + chunks) | Go |
|---|---|---|---|
| fan-out / fan-in | 13 364 ns/task (24.8x Go) | **6 997 ns/task (13.0x Go)** | 539 ns/task |
| the task lifecycle | 495.8 ns/task (0.70x Go) | 495.8 ns/task (0.70x Go) | 707 ns/task |

The lifecycle is unchanged, as it should be: it recycles stacks from the
fiber pool, so it never paid the reservation. Fan-out is 1.9x faster, and
the ceiling no longer sets the price - an 8 MiB ceiling used to cost about
7 us more per fiber than a 128 KiB one, and now costs nothing at all.

**Consequences.** The remaining fan-out cost is memory, not scheduling: a
live fiber still has to touch one page of its own stack (16 KiB on Apple
silicon), so twenty thousand live tasks hold ~320 MiB of zero-filled stack,
where Go's 2 KiB goroutine stacks hold ~40 MiB. Closing that gap needs
stacks that start small and *move* when they grow, which needs the compiler
to emit stack maps for the fibers' frames; it is not a runtime change, and it
is not attempted here. `tests/driver/task_stack_overflow.sh` pins the
overflow report on one and on four workers, and `task_grow.pli` pins a task
whose frame skips past several chunks at once.

**Rejected.** *Map the whole ceiling read-write, as before, but from an
arena.* It was measured at 9 046 ns/task: the kernel builds page tables for
a read-write region per fiber, and that per-fiber work was most of the cost.
*Commit a page at a time instead of a chunk.* Measured at 7 268 ns/task, no
better than the chunk, and it triples the number of growth faults a
recursive task takes. *Copy the stack on growth, the way Go does.* See
above: it needs compiler support, and a half-done version silently corrupts
every pointer into a moved stack.

---

## ADR-314 — BIT logic and masked tests lower through packed integers (amends ADR-126, ADR-243)

**Context.** A `BIT(n)` value is stored as a packed big-endian byte array,
`[ceil(n/8) x i8]` (ADR-126). Logical `&`/`|` were lowered one storage byte at
a time, and a comparison packed the whole string to i64 and compared that.
LLVM then canonicalised the packed comparison back into per-byte compares, so
the loop vectorizer emitted 8- and 16-bit lanes and widened each result to
32 bits before accumulating. The C twin, using a `uint32_t`, compared in
32-bit lanes. On `benchmarks/lang/bit_fields.pli` this cost 45% (1.45x C).

**Decision.** For `BIT(n)` with `n <= 64`, logical `&`/`|` and the masked-test
peepholes work on the packed integer, not on the bytes: `pack` is a bijection
on n-bit strings, so `pack(a & b)` is `pack(a) & pack(b)`. Widths up to 32
stay in i32, the lane width a C `uint32_t` uses; widths 33..64 use i64. The
merged-conjunction peephole (ADR-243) and a new single-test peephole,
`(X & M) = E`, use the same packing. Storage layout, bit order, padding, the
`BIT(1)`-is-i1 convention and the external ABI are unchanged; strings wider
than 64 bits keep the byte-array path. The single-test peephole has a
`--experimental-lowering=bit_test:runtime` oracle that keeps the generic path.
The packed form is used above `-O0`: at `-O0` the extra pack/unpack
instructions are not folded away, so the byte-array path stays there.

The conversion path also fixes a latent defect: widening a `BIT(1)` to a wider
`BIT(n)` used to extract from the i1 scalar as if it were an aggregate,
producing invalid IR (`w = '0'b` into `BIT(32)`). It now widens through the
integer path.

**Measurements** (`benchmarks/run_benchmarks.py --only bit_fields --runs 5`,
macOS arm64): 1.45x C before, 0.87x-1.05x after. The full corpus run put
`bit_fields` at 1.05x and `bit_merge` at 0.98x, with the IR geomean at 0.75x.

**Consequences.** `BIT(n<=64)` logic is one register operation. A mask or
expectation that is a compile-time literal gets the packed peephole directly;
a mask held in a variable still reaches it after LLVM propagates the constant.
The tests are `tests/usecases/bit_mask_widths.pli`,
`tests/usecases/bit_merge_equivalence.pli` and `tests/ir/combine_tests`.

## ADR-315 — the benchmark C twin follows the PL/I target policy

**Context.** `pli` targets LLVM's generic CPU (`src/target.cpp`) and does not
contract floating-point operations. The benchmark harness compiled the C twin
with the host's native tuning (apple-m1 on macOS arm64) and Clang's default
FP contraction. A ratio therefore mixed code generation with target policy:
`alias_scope` lost 13% to C's wider native vectorisation and `mandelbrot` lost
20% to fused multiply-adds the PL/I build never emits.

**Decision.** The C twin is built for the same policy as the PL/I output:
`-march=x86-64` on x86_64, `-mcpu=generic` on arm64, and
`-ffp-contract=off`. The effective flags are recorded in the manifest
(`c_flags`) and are part of manifest compatibility, so runs under different
policies are never compared as a compiler improvement. `--c-native` builds C
for the host CPU instead, for a native-policy comparison.

**Measurements.** With the matched policy, `alias_scope` moved from 1.13x to
0.98x and `mandelbrot` from 1.17x to 1.00x; the IR corpus geomean is 0.75x
and no row is worse than 1.06x. The C twins for `on_conditions` (an ON-unit
stack and indirect dispatch) and `linked_list` (an allocation-failure check)
were also brought up to the same semantic work as their PL/I twins.

**Consequences.** A ratio now prices code generation under one target policy.
It is not a claim that PL/I is faster than a native-tuned C build; that
comparison is still available with `--c-native`, and should be reported
separately when used.

## ADR-316 — Textual rescanning preprocessor for Chapter 9 control flow

**Context.** C28-6571-3 Chapter 9 defines `%DO`/`%END`, `%GOTO`/`%GO TO`,
`%label:`, and `%PROCEDURE` macros as compile-time text control. The preprocessor
already flattens `%INCLUDE`/`%XINCLUDE` recursively (ADR-071) and handles `%IF`/
`%DECLARE`/`%ACTIVATE` with integer expressions (ADR-083). `%DO`/`%GOTO` were
previously stubs (`handleDo`/`handleGoto` returned "not implemented"), so any
program using them was rejected at the preprocessor stage.

**Decision.** Implement `%DO`/`%END` and `%GOTO`/`%GO TO`/`%label:` as a flat-
textual rescanning pass over the already-included source:

- **`scan(source, start, end, …)`** walks the source char-by-char, tracking
  strings, `/* */`, and `//` comment state so directives inside them are inert.
  Non-directive text is emitted via `emit()`, which also updates the line map
  (ADR-219) so diagnostics stay attributed to the real source file:line.
- **`collectLabels(source, start, end)`** pre-scans the file for `%label:`
  definitions, recording each label's flat position past `:` + whitespace in a
  `labels_` map. Labels are file-scoped; a `%GOTO` to an undefined label is
  diagnosed.
- **`processDirective(...)`** dispatches all `%`-directives. For `%DO`, it finds
  the matching `%END` via nest-counted `findMatchingEnd` (only `%END` counts, not
  PL/I `end`); `%DO` without a matching `%END` is diagnosed as "unterminated %DO".
- **`handleDo`** supports `%DO v=e1 TO e2 [BY e3]` iteration: for each value of
  `v`, `scan()` is called on the body with `v` set in the preprocessor variable
  table, so `%IF v = n` inside the body can emit or suppress code per iteration.
  A bare `%DO;` (no iteration spec) scans the body once.
- **`handleGoto`** looks up the label in `labels_` and sets `gotoTarget_`; `scan()`
  checks `gotoTarget_` after each directive and jumps the cursor there. Forward
  and backward jumps within the same file are supported; jumps outside the
  current `scan()` range cause the scan to stop (used by `%DO` to exit loops).
- **`%DO`/`%END`/`%GOTO`/`%label:`** are Stage 1 of the B6 work item; `%PROCEDURE`
  (Stage 2) and `%REPLACE` textual rescanning moved out of the lexer (Stage 3,
  superseding ADR-077's single-pass token model) remain deferred.

**Consequences.** The preprocessor now produces text that contains zero `%DO`,
`%END`, `%GOTO`, `%GO TO`, or `%label:` directives in its output; all control
flow and iteration are resolved at the preprocessor stage. `%PROCEDURE` and
`%REPLACE` rescanning remain in the lexer for now. The `kMaxScanDepth` guard
(256) prevents infinite `%DO`/`%GOTO` nesting from exhausting the stack.

---

## ADR-317 — An `OFFSET`'s declared `AREA` is a default, not a constraint

**Context.** ADR-312 read the optional AREA in `OFFSET(area)` as a constraint
and required `IN ( area )` on every ALLOCATE whose SET target is an OFFSET; it
also recorded a matching check as still open. IBM's semantics are the other
way around: the declaration supplies the *default* region. The language
reference says storage is allocated in an area "when the IN option is
specified or when the SET option specifies an offset variable", and "if you
use an offset variable without the IN option, you must specify an area
reference in the declaration of the offset variable." Its own example makes
`dcl X based(O), A area, O offset(A); allocate X;` equivalent to
`allocate X in(A) set(O);`. The association is "not permanent": an offset can
be associated with another area through the `POINTER` built-in, and an
explicit `IN` may name a different area (the programmer ensures the locator is
valid). FREE follows the same rule: `IN` may be omitted when the based
variable is qualified by an offset with an associated area.

Two concrete failures prompted this correction. `free s;` on a block
allocated `in(region)` aborted (exit 133) because FREE had no area expression
and fell back to `pli_free` on a region address. And an AREA declared as a
structure member was accepted, but no region was ever created for it, so
`IN (s.a)` handed the runtime a null region.

**Decision.** Sema treats the declared association as a default, not a
constraint:

- ALLOCATE with no `IN` and an OFFSET SET target, or an OFFSET-based variable
  with no SET, synthesizes the area expression from the offset's declared
  AREA. An OFFSET without an association in either position is diagnosed with
  rule (88).
- FREE with no `IN` synthesizes the AREA from an associated OFFSET locator, or
  from an associated OFFSET based base. An unassociated OFFSET in either
  position is diagnosed with rule (90); a POINTER still frees to the heap, so
  the user names `IN` when that pointer addresses an area block.
- An explicit `IN` is used as written. The old based-base check ("the IN area
  does not match the OFFSET association") is removed; no match check is added
  for the SET target or the FREE locator. The association can change at run
  time through `POINTER(offset, area)`, so a compile-time mismatch is not an
  error.
- `OFFSET(area)` rejects a whole AREA array: the association names one region,
  and an array is a buffer of regions.
- An AREA structure member is diagnosed with rule (20) instead of allocating
  from a null region.
- A member OFFSET's declared association is not recorded (members carry types,
  not Symbols), so a member SET or FREE without `IN` is diagnosed as
  unimplemented (88)/(90) rather than guessed. The explicit `IN` form works.

**Consequences.** `area_implicit.pli` covers bare `allocate rec`, `set(p0)`
without `IN`, an OFFSET array element, an explicit `IN` that overrides the
association, and SET/FREE with an explicit area different from the offset's.
`bad_area_offset.pli` pins the AREA member (20), a whole AREA array
association (22), unassociated SET/FREE (88)/(90), member SET/FREE (88)/(90),
and non-AREA `IN` targets (88)/(90). `area_offset.pli`, `offset_array.pli`,
the static-area tests and `area_offset_edge.pli` keep their matching explicit
`IN` forms and are unchanged. ADR-312's blanket requirement is superseded;
`bad_offset_array.pli` still fails because its `heap` OFFSET has no
association. B5 now has only EXTERNAL areas and the `OFFSET`/`OFFSETVALUE`
conversions open.

**Rejected.** *Keeping the blanket `IN` requirement.* It rejects valid IBM
code such as `allocate X;` with `X based(O)`, `O offset(A)`. *Diagnosing an
`IN` that differs from the declared association.* The association is a
default and can be changed with `POINTER`; IBM leaves validity to the
programmer. *Falling back to heap FREE for an unassociated OFFSET.* It crashed
on an area block and contradicts the OFFSET rule that a bare offset is used
only through `POINTER()`. *Recording member associations now.* That needs a
Symbol per member, or a new metadata field on `Member`, and is a larger
change; the diagnosed limitation is honest and the explicit `IN` form works.

---

## ADR-318 — `EXTERNAL AREA` is one region, reached through a common global slot

**Context.** Rule (42) already gives an `EXTERNAL` variable one definition shared
by every translation unit, through a common-linkage LLVM global whose name is
the external name. Rule (20) rejected `EXTERNAL AREA` with "an EXTERNAL AREA is
not implemented in this stage", because the region also has to be *created*, and
when the rejection was written an AREA had no lazy slot: only automatic regions
created at procedure entry existed. ADR-310 then made a STATIC area a module
global slot initialised on first use by `pli_area_lazy`, which is exactly the
shape an EXTERNAL area needs — the common global is one slot, so the first module
to touch it creates the region and every other module finds it non-null.

**Decision.** Drop the rejection. An `EXTERNAL AREA` is an ordinary external
variable whose type is an AREA, so it keeps rule (42)'s common-linkage slot and
rides ADR-310's lazy creation path unchanged:

- The slot is a common global named from the external name, so modules that
  declare the same AREA reach the same 8-byte slot after linking.
- `pli_area_lazy` creates the region on first use with the declaring item's size;
  the declaration that runs first sets the capacity, the way C's tentative
  definitions settle on one object. IBM requires the declarations to agree, so a
  mismatch is the programmer's error, not a compiler check.
- `STATIC` is implied, as rule (42) already does for every external variable, so
  the region lives for the whole program and needs no destroy.
- `AREA(*)`, an AREA array, and the remaining attribute combinations keep the
  diagnostics they already had; only the EXTERNAL rejection changed.

**Consequences.** `tests/multimodule/area_external.pli` and its `_lib` companion
declare one external region in both modules: the library allocates a block and
the main module reads and frees it, then the main module allocates a block the
library frees. A FREE of a block the region does not own raises the AREA
condition, so the test fails if the two modules end up with different slots.
`bad_area_static.pli` keeps only the parameter-`STATIC` diagnostic. B5 is left
with the `OFFSET`/`OFFSETVALUE` conversions.

**Rejected.** *Give an EXTERNAL area its own external pointer and a per-module
create.* Two modules would create two regions and a FREE across the boundary
would raise AREA, which is the defect the test pins. *Require one module to
declare it `STATIC` and the rest `EXTERNAL`.* IBM does not ask for that, and the
common-slot form needs no owner.

---

## ADR-319 — `OFFSET(pointer, area)` is served; `OFFSETVALUE` stays diagnosed

**Context.** B5 carried the `OFFSET`/`OFFSETVALUE` conversion built-ins as open
because "our offsets carry no area base, so address arithmetic cannot serve them
faithfully" (ADR-311). An offset in this compiler is an absolute address, the
same representation as a POINTER (ADR-170); IBM's offset is a displacement from
the start of its area. The two directions are not equally affected:

- `OFFSET(x, y)` takes a pointer and the area it addresses and yields an offset.
  Its result only has to *locate the same generation*, which an absolute address
  already does. IBM's precondition — x must identify a generation in y — is a
  check the region itself can answer, not a representation question.
- `OFFSETVALUE(n)` takes a computational value and yields an offset whose
  displacement from its area is n. With absolute addresses there is nowhere to
  put a displacement: storing `n` as an address points at byte n of the process,
  and the area that would turn it into an address is not an argument of the
  built-in.

**Decision.** Serve the pointer-to-offset direction and keep the other diagnosed:

- `OFFSET(x, y)` is typed as an OFFSET when `x` is a scalar POINTER and `y` is a
  scalar AREA reference (`isAreaRef`, so an AREA array element qualifies and a
  whole array does not). Arity and argument type errors cite (123); a non-AREA
  second argument cites (22).
- It lowers to `pli_area_offset(area, pointer)`: a null pointer returns the null
  offset, a null area raises the AREA condition, and a pointer that is not one of
  the region's live generations raises AREA, mirroring what `FREE ... IN(area)`
  already refuses. The returned value is the pointer itself, which is what the
  representation means by "the same location".
- `OFFSETVALUE` is diagnosed with rule (22) and a message that names the reason.
  It is the recorded limitation of this representation, not an unimplemented
  gap to be filled silently later.

**Consequences.** `tests/builtins/offset_convert.pli` converts a heap pointer
into an offset, dereferences the same generation through it, writes through the
converted offset and reads the write through the pointer, and converts the null
pointer. `tests/builtins/bad_offset_convert.pli` pins the arity, a non-POINTER
first argument, a non-AREA second argument and the `OFFSETVALUE` rejection.
`guides/builtins.md` and `guides/programming.md` list the served form and the
limitation. B5 is closed.

**Rejected.** *Store offsets as displacements and add the area base at every
use.* That is the faithful model, but every SET, `->`, FREE, `OFFSETADD` and
`OFFSETDIFF` site would need the base of the locator: an offset would have to
carry which area it belongs to, and a POINTER-based reference would still be
absolute. It is a representation change across sema, irgen and the ABI, not a
conversion built-in.
*Serve `OFFSETVALUE` by storing the value as an address.* The first dereference
would read process memory at byte n — a silent wrong answer, the worst class in
the priority model.

---

## ADR-320 — `CHECK`/`NOCHECK` are prefix elements that override the inherited check state

**Context.** Rule (61) puts `check-condition` and `no-check-condition` in the
prefix-element production, and rules (95)/(96) define them as a parenthesised
list of unsubscripted references (`CHECK ( SIZE, STRINGRANGE )`, `NOCHECK`
with or without a list). The compiler diagnosed both with rule (95) and kept
the plain `NO...` prefixes, which every scope OR-inherits. Two gaps followed:

- Nothing could re-enable a check, so `(NOSIZE): ... (CHECK(SIZE)): ...` was
  impossible even though it is exactly what CHECK is for.
- A prefix list on a `PROCEDURE` statement only carried STRINGRANGE. The
  `(NOSIZE)` path dropped the flag, so `(NOSIZE): p: PROCEDURE;` compiled and
  aborted on the first overflow — silently accepted, not diagnosed.

**Decision.** Serve `CHECK`/`NOCHECK` as prefix elements over the checks this
compiler implements (SIZE, SUBSCRIPTRANGE, ZERODIVIDE, CONVERSION,
STRINGRANGE):

- `CHECK(list)` force-enables every named check for the statement's scope;
  `CHECK(ALL)` enables all five. `NOCHECK(list)` disables the named ones, and
  `NOCHECK` alone disables all five (rule (96)'s optional list).
- A `NO...` form inside a `CHECK`/`NOCHECK` list still disables, so
  `(CHECK(SIZE), NOSIZE)` means what it reads: the last word wins.
- Each implemented check carries two flags on the statement: the existing
  `noX` disable and a new `chkX` enable. IRGen gives `chkX` precedence over
  the OR-inherited disable (`top.noSize = chkSize ? false : (top.noSize ||
  noSize)`), and sema copies both pairs when it splits an assignment into
  synthesized statements. STRINGRANGE rides its existing tri-state.
- A `PROCEDURE` statement's prefix list now scopes its body through a
  four-entry parser state, restored when the body ends; statements start from
  it and a nested prefix overrides it. This fixes the `(NOSIZE)` drop above
  and makes `(CHECK(SIZE)): p: PROCEDURE` meaningful.
- The whole-program switches still win: `--no-size-checks`, and `-O2`/`-O3`
  which imply it, mean "this program never overflows", so `CHECK(SIZE)` does
  not bring the traps back. `--size-checks` overrides the optimization-level
  default and then CHECK behaves as above.
- Conditions outside the implemented set keep the rule (60) unenforced
  warning in a prefix list and the rule (94) diagnosis in ON/SIGNAL/REVERT.

**Consequences.** `tests/core/check_prefix.pli` pins each behaviour: `(NOSIZE)`
suppresses a SIZE trap, `(CHECK(SIZE))` nested inside it re-raises, both
`NOCHECK` spellings suppress, `CHECK(CONVERSION)` re-enables after
`NOCHECK(CONVERSION)`, `CHECK(ALL)` turns on the opt-in STRINGRANGE check while
a plain `SUBSTR` stays clamped, and a `(NOSIZE)` prefix on a nested `PROCEDURE`
statement leaves its body untrapped until a nested `(CHECK(SIZE))`. B4 loses
the CHECK item; the arithmetic, FINISH, keyed-I/O and control-flow items stay
open.

**Rejected.** *Lower `CHECK` to an `ON condition SYSTEM` handler push.* The
checks here are compile-time code, not runtime-dispatch decisions, and the
handler is the program's real one in the same scope; pushing a second entry
would only make `REVERT` pop more often for no behavioural gain.
*Treat `CHECK` as a no-op.* It is a no-op where nothing is disabled, but the
nested case above is observable and the test pins it.

---

## ADR-321 — An ON unit reaches fixed-size automatics by subscript and by member

**Context.** Rule (91) runs a handler as a frameless function, so an ON unit
that touches an automatic of the establishing procedure goes through the
capture context: establishment stores the address of each collected automatic
and the handler binds it back. ADR-299 let a `BEGIN` unit declare its own
locals and ride that same path. The collector, however, only accepted a *whole*
plain-scalar reference (`e->kind == VarRef && path.empty() && !locPtr`), so
`a(1)` and `rec.inner.n` were diagnosed with "an ON-unit reaching an automatic
variable is not implemented in this stage" even though both resolve to the same
captured base plus constant offsets.

**Decision.** Capture a fixed-size automatic of the establishing frame by its
base address, whatever the reference shape:

- The accepted symbols are `Var`s owned by the establishing procedure that are
  not `STATIC`, `BASED`, `DEFINED`, `CONTROLLED`, `AREA` or `FILE`, whose extent
  is not dynamic. Scalars, arrays and structures all qualify. A whole scalar
  reference keeps its older path unchanged, so it still captures a
  `CONTROLLED` scalar's live generation at establishment.
- A subscripted or qualified reference uses that captured base exactly like a
  whole reference does, so `a(i) = a(i) + 1` and `rec.inner.n = ...` inside the
  unit read and write the raiser's storage. A dynamic subscript variable is
  itself captured by the same traversal, which already walks the reference's
  subscript expressions.
- Everything whose address is not the symbol's own or moves after
  establishment stays diagnosed for a subscripted or member reference:
  `BASED` storage reached through a locator, a `CONTROLLED` generation (which
  `ALLOCATE` can replace), a `DEFINED` overlay, an `AREA` slot's region, a
  `FILE` variable's slot, a parameter (the frame does not own it), a variable
  extent, and any reference from a nested unit (which runs with no establishing
  frame at all).
- The ORDER rule is unchanged: the unit reads the storage at trap time, so a
  write by the procedure before the trap is visible (ADR-253).

**Consequences.** `tests/core/on_unit_aggregate.pli` takes an array element and
a nested structure member inside a `BEGIN` unit, writes both, and checks the
writes from the procedure after the SIGNAL resumes. `bad_on_local.pli` now
pins the remaining diagnostics (BASED, CONTROLLED, variable extent, nested
unit). `GC` (91)–(99) and the programming guide say which references work. B4
loses the unit-aggregate item.

**Rejected.** *Capture the array or structure by value into the context.* The
unit must write through to the establishing frame; a copy would swallow the
writes, and the existing whole-scalar path already does the right thing with an
address. *Collect only the elements the unit mentions.* A subscript is usually
dynamic, so the set is not statically known, and `a(i)` with a captured `i`
needs the base anyway.

---

## ADR-322 — `FINISH` is raised when the task's own procedure exits

**Context.** Rule (94) lists `FINISH` among the conditions, and IBM raises it
in a task when the task's procedure — the one named on the `CALL ... TASK` /
`EVENT` — is about to complete, so a task can do its cleanup before the event
completes. The parser diagnosed it with rule (94). Three facts shape the
implementation:

- The ON stack is per task (ADR-234), so a unit established in the task is
  visible while that task runs.
- A task is started through the per-site LLVM wrapper `pli_task_wrap_N`
  (`emitAsyncSpawn`), which unpacks the context, calls the procedure, frees the
  context and completes the event.
- A procedure's epilogue pops the handlers it established *before* control
  returns to that wrapper, so the wrapper can no longer see the task's unit.

**Decision.** Raise `FINISH` from the task procedure's own exit, with the
runtime naming that procedure:

- `FINISH` gets the fixed key `Stmt::kFinishCondKey` (-6); `ON`/`SIGNAL`/
  `REVERT FINISH` type-check through the normal condition path and
  `CONDITION(FINISH)` is rejected like every other fixed condition.
- The spawn wrapper calls `pli_task_finish_target(callee)` before it calls the
  procedure, storing the callee in the per-task state.
- Every procedure exit that establishes an ON unit calls
  `pli_signal_finish(this_procedure)` *before* it pops the handler depth. The
  runtime fires only when `this_procedure` is the recorded one and a `FINISH`
  unit is still established; with no unit the task simply ends, which is the
  condition's implicit action.
- The hook is emitted on both exits: a falling-off-the-end epilogue and an
  explicit `RETURN`, including the segment epilogues of a multi-entry body.
- The raise happens before the wrapper frees the context and completes the
  event, so a `WAIT` on the event observes the unit's writes.
- The recorded procedure lives in `pli_task_local` and is cleared with the rest
  of the state when a fiber is recycled for a new task.

**Consequences.** `tests/core/on_finish.pli` runs a task whose procedure
establishes `ON FINISH`, checks that the unit ran (and that its flag was visible
through `WAIT`), then calls the same procedure normally and checks that nothing
fires, then drives an early `RETURN` and a nested procedure with its own
`FINISH` unit, which must stay silent. `bad_on_cond_finish.pli` pins the
`CONDITION(FINISH)` rejection. `GC` (91)–(99) and the programming guide list the
condition. B4 loses the `FINISH` item.

**Rejected.** *Raise it from the wrapper after the callee returns.* The
procedure has already popped the unit, so the handler lookup finds nothing and
nothing runs. *Raise it at every procedure exit in a task, without naming the
callee.* A nested procedure's own `FINISH` unit would fire early and a task
procedure that calls a helper would see the helper's unit instead; the test
pins that case. *Detect "am I a task?" and fire at procedure exit.* That is
closer than the wrapper, but it still cannot tell the task's procedure from a
nested one, and it would fire in the main task if the main procedure happened
to establish the unit.

---

## ADR-323 — The `AREA` condition is catchable, and a resumed operation has no effect

**Context.** Rule (94) lists `AREA` among the conditions; the parser diagnosed
it with rule (94). The region runtime had three failure paths — an ALLOCATE that
does not fit, a FREE through a region that does not own the block, and an
OFFSET against the wrong region — and each one called `pli_signal_error`, which
prints and exits, so a program could not recover and the region was left with no
reported state. With `ON AREA` accepted, the runtime has to answer a harder
question than "did it fail": what does the operation leave behind when a unit
resumes?

**Decision.** Raise the condition and leave the operation *undone*:

- `AREA` gets the fixed key `Stmt::kAreaCondKey` (-7); `ON`/`SIGNAL`/`REVERT
  AREA` type-check through the normal condition path, and `CONDITION(AREA)` is
  rejected like any other fixed condition.
- The three region failures call one helper that runs the topmost `AREA` unit
  when one is established. With no unit it calls `pli_signal_error` as before —
  a message and ERROR, exit 8 — so the unhandled behaviour is unchanged.
- A unit that resumes leaves the operation with no effect: `pli_area_alloc`
  returns null and the ALLOCATE stores nothing (neither the `SET(...)` locator
  nor the based variable's own locator), `pli_area_free` returns without
  unlinking the block, and `pli_area_offset` returns the pointer it was given.
  A program that resumes therefore keeps the locator and the region it had
  before the failed statement, which the test pins.
- `pli_area_free` through a null region now raises AREA instead of freeing the
  block through an unrelated header; the null-area ALLOCATE and OFFSET paths
  raise it too.
- IRGen branches on the null result only for `ALLOCATE ... IN(area)`; the heap
  path (`pli_alloc`) cannot return null, so its code is unchanged.

**Consequences.** `tests/core/on_area.pli` overflows a region with a unit
established (allocator undone, earlier block intact), frees through the wrong
region, converts through the wrong region with `OFFSET`, and drives the unit
directly with `SIGNAL AREA`. `tests/driver/area_condition.sh` pins the
unhandled path (message, exit 8) and repeats the resume case end to end.
`bad_on_cond_area.pli` pins the `CONDITION(AREA)` rejection. `GC` (20) and
(91)–(99) and the programming guide list the condition. B4 loses the AREA
condition.

**Rejected.** *Keep aborting when no unit is established but return a failure
code to the unit.* An unhandled AREA is ERROR by definition, so the abort stays;
the helper only changes what happens *with* a unit. *Let a resumed ALLOCATE
still set the locator.* The block does not exist; pointing the locator at null
(or at the previous block) is the only state the program can safely continue
from, and overwriting a live locator would lose the only handle to the region's
existing block. *Free the block when the region is null.* That is what the old
code did by accident; the block would be returned to the wrong allocator.

---

## ADR-324 — A fiber's stack starts with one committed page (amends ADR-313)

**Context.** ADR-313 commits the top 64 KiB chunk of a new POSIX fiber stack.
That chunk keeps its bottom page as the guard, so 48 KiB — three 16 KiB pages
on Apple silicon — is writable at once, although a task that has not started
touches only the 176-byte context at the top of the stack. The kernel does
page-table work for the whole writable range: a microbenchmark that mirrors
the arena (`benchmarks/tasking/stack_cost.c`) measured 3 803 ns/stack to
`mprotect` three pages and touch the top, 2 100 ns for one page, and 466 ns
for the `mprotect` alone.

**Decision.** `pli_plat_stack_alloc` commits only the top page. The chunk
stays 64 KiB: growth still commits a whole chunk at a time, so a recursive
task takes one fault per chunk, not one per page. The handler's overflow test
moves from "the fault is in the bottom chunk" to a floor at `usable + page`:
a fault at or below the floor is the overflow guard, and a fault above it —
even in the bottom chunk — commits from the faulting chunk down to the floor,
never the guard page.

**Measurements** (macOS 26 arm64, 20 000 tasks, 9 runs, median, before the
wake change of ADR-325):

| initial commit | task_spawn | PL/I / Go |
|---|---|---|
| the top chunk (48 KiB) | 6 715 ns/task (134.3 ms) | 11.85× |
| the top page (16 KiB) | **5 859 ns/task (117.2 ms)** | **9.30×** |

Go read 11.3 ms and 12.6 ms on the two runs; the PL/I absolute time is the
stable part.

**Consequences.** A task that uses more than 16 KiB of stack now takes one
growth fault where the old code had the page mapped already; the chunk is
still the growth unit, so one fault buys 48 KiB. `tests/core/task_grow.pli`
(frames that skip several chunks) and `tests/driver/task_stack_overflow.sh`
(a 128 KiB ceiling on one and four workers) pin both paths. Memory per live
task is unchanged: one touched page.

**Rejected.** *Page-sized chunks with a page commit.* ADR-313 measured that at
7 268 ns/task because every growth then costs a fault; committing one page at
allocation keeps the coarse growth. *Pre-committing 48 KiB because it looks
free.* It is not: the kernel maps the whole writable range for every fiber.

---

## ADR-325 — A fan-out wakes a peer while it is still spawning (amends ADR-235)

**Context.** `rt_sched_spawn_ex` keeps the new task in the worker's runnext
slot, which no stealer may touch, and pushes the previous task to the worker's
local queue. Nothing wakes another worker. All workers therefore sleep until
the spawner blocks in WAIT: a fan-out of 20 000 tasks allocates 20 000 stacks
and runs the whole queue on worker 0 afterwards. On macOS the 20 000-task
fan-out held 332 MiB; 200 000 tasks held 1.4 GiB in the same shape.

**Decision.** When a spawn pushes the previous runnext task to the local
queue, it wakes an idle peer, at most once per 200 µs per spawning worker.
`rt_wake_any` takes the peer's own lock and re-checks its parked flag, so the
wake cannot be lost (ADR-235). The first queued task wakes at once
(`last_wake_us` starts at 0), which keeps a two-task fan-out prompt; a
spawn-then-WAIT still uses runnext and never reaches the wake.

**Measurements** (macOS 26 arm64, 20 000 tasks, median of 9 or 15 runs;
PL/I absolute time):

| wake policy | task_spawn | ns/task |
|---|---|---|
| none (ADR-313/324) | 117.2 ms | 5 859 |
| on every spawn | 61.5 ms | 3 075 |
| at most every 50 µs | 38.2 ms | 1 909 |
| at most every 200 µs | **14.9–16.4 ms** | **744–821** |
| at most every 500 µs | 19.0 ms | 952 |

Go read 10.7–13.8 ms (537–691 ns/task) across those runs, so the PL/I/Go
ratio is now about 1.1–1.5×, against 11.85× before. A 200 000-task fan-out
peaked at 20.9 MiB instead of 1.4 GiB. 500 µs is worse because fewer peers
join and the tail drains on fewer workers.

**Consequences.** Tasks now start while the caller is still spawning. TASK is
asynchronous, so this is allowed; a program that relied on "nothing runs until
WAIT" was relying on the old scheduler. If the spawner never blocks and stops
spawning, a task in the local queue waits for the next spawn or the WAIT —
there is no timer that wakes the pool, the pre-existing runnext contract.
4 000 stress runs at two, four and eight workers completed; a single timeout
in an earlier 1 000-run batch did not reproduce.

**Rejected.** *Wake on every spawn.* 61.5 ms: an empty task finishes before
the next spawn, so nearly every spawn pays a cross-core signal. *No wake.*
117.2 ms and one stack per task. *500 µs.* 19.0 ms, worse. *A timer thread.*
It would bound the delay when spawning stops, at the cost of another thread
and its own wakeups; not needed for the measured workloads.

## ADR-326 — `UNDERFLOW` is raised on a floating-point operator result

**Context.** Rule (94) lists `UNDERFLOW` as a condition, and rule (63) gives it
a `NOUNDERFLOW` prefix. IBM raises it when the magnitude of a floating-point
result is smaller than the minimum allowed; the result becomes 0, and the
implicit action is a message followed by *continuing* from the same point
(except for IEEE on z/OS, which raises ERROR). Two details shape a faithful
implementation: an exact zero produced by subtracting equal values is a
significance error, not an underflow, and a product that loses the whole
exponent range lands on exact zero rather than on a subnormal.

**Decision.** Raise it at the floating-point operator results, and nowhere else:

- The check compares the result with the smallest *normal* double and with
  zero: a non-zero subnormal raises. For `*`, `/` and `**` the operands are
  passed too, so a zero result with two non-zero operands also raises (the
  whole exponent range was lost). Addition and subtraction get the subnormal
  test only, so `a - a` stays silent.
- The lowering resumes with 0 — IBM's result — through a phi that picks the
  computed value on the clean path and zero on every trap path, the same shape
  the ZERODIVIDE trap uses. With no unit established it calls
  `pli_underflow`, which prints the message and returns: notify and continue,
  as IBM defines it.
- Instrumented sites: the four floating-point binary operators in the
  expression emitter, the `MULTIPLY` and `DIVIDE` built-ins, and `**` (whose
  constant-exponent-square fast path is an ordinary multiply). Not
  instrumented: the complex arithmetic lowering (its results are pairs, not a
  single float), the internal scaled-conversion math, and the math library
  built-ins (`SQRT`, `EXP`, ...), whose results are values rather than operator
  results. That scope is recorded in `GC` and the programming guide.
- `UNDERFLOW` gets the fixed key `Stmt::kUnderflowCondKey` (-8);
  `CONDITION(UNDERFLOW)` is rejected; `(UNDERFLOW)`/`(NOUNDERFLOW)` join the
  prefix elements and `CHECK(...)`/`NOCHECK(...)` list it, so `CHECK(ALL)`
  covers it. Ignoring `NOUNDERFLOW` before this change was a silent acceptance
  too.
- The traps ride the existing arithmetic switch: `--no-size-checks`, and
  `-O2`/`-O3` which imply it, turn them off with the SIZE trap, so a benchmark
  build carries no extra branch. Tests run with `--size-checks`, which turns
  them on.

**Consequences.** `tests/core/on_underflow.pli` pins the flush-to-zero case,
the subnormal case, the significance-error exemption, `(nounderflow)`,
`(nounderflow): (check(underflow))`, and the unhandled notify-and-continue path.
`bad_on_cond_underflow.pli` pins the `CONDITION(UNDERFLOW)` rejection. `GC`
(60)–(63) and (91)–(99), the programming guide and `DEFERRED-WORK` carry the
change. B4 keeps `FIXEDOVERFLOW` and `OVERFLOW` open.

**Rejected.** *Treat every zero result of non-zero operands as underflow.* That
is exactly the significance error IBM excludes for subtraction, and it would
fire on ordinary `a - b` where `a = b`. *Detect only subnormals.* A product
such as `1e-300 * 1e-300` is below the subnormal range and lands on exact zero;
without the operand test it would pass silently. *Raise on library built-ins
too.* That is a later change with its own ADR: the built-ins return values
through their own ABIs, and widening the scope means deciding, per built-in,
whether a tiny result is an operator underflow or a legitimate value.

---

## ADR-327 — `%REPLACE` textual rescanning in the preprocessor (Stage 3)

**Context.** `%REPLACE name BY <tokens> ;` (ADR-077) is currently expanded in
the lexer after token boundaries are recognized, which limits it to token-level
substitution. The B6 preprocessor plan (ADR-316) calls for a fully textual
rescanning preprocessor where `%REPLACE` operates on raw source text before
lexing, consistent with `%DO`/`%GOTO`/`%PROCEDURE` control flow.

**Decision.** Move `%REPLACE` from the lexer to the preprocessor's `scan()`
loop. The preprocessor maintains a replace map (`replacements_`) of name →
token-text. At each non-directive position, `scan()` checks whether a
identifier-like token at the current position matches a `%REPLACE` name; if so,
it emits the replacement text in place and rescans it. Quoted `"..."` operands
keep their ADR-082 rescanning behavior.

**Consequences.** The lexer's `applyReplace`, `lexDqString`, `lexSnippet`, and
the `DqString` token production are removed; the parser no longer sees
`DqString` tokens. All five `%REPLACE` golden tests
(`replace.pli`, `replace_quoted.pli`, `bad_replace.pli`, `bad_replace_mixed.pli`,
`bad_dqstring.pli`) must remain byte-identical. Stage 1+2 (`%DO`/`%GOTO`/
`%PROCEDURE`/`%RETURN`) are unaffected and already pass. This is Stage 3 of
the B6 work item and is targeted independently.

---

## ADR-328 — `%PROCEDURE`/`%RETURN` compile-time macros (Stage 2)

**Context.** ADR-316 implemented the Stage 1 control flow (`%DO`, `%GOTO`,
`%label:`) of the Chapter 9 rescanning preprocessor and left `%PROCEDURE`
macros deferred. C28-6571-3 Chapter 9 defines a compile-time procedure as text
that is expanded where it is invoked, so its arguments and its result are
resolved before the parser ever sees the source.

**Decision.** A definition `%name: procedure (p1, p2) returns (fixed); … %end;`
is captured verbatim — the body is stored, not scanned — in the preprocessor's
macro table. A call `%name(a, b)` in directive position evaluates each argument
as a compile-time integer expression, binds the parameters in the preprocessor
variable table as activated `%DECLARE`-style names, scans the body at the call
site, and emits the result text back into the output for another rescan.
`%RETURN (expr) ;` evaluates the expression in the body's scope, stores the
value and stops that scan, which is how recursion (`%fib(n-1) + %fib(n-2)`)
terminates. Bindings and return state are saved and restored around every call,
so nested and recursive invocations cannot leak parameters; an arity mismatch
and a body that reaches `%END` without `%RETURN` are both diagnosed.

**Consequences.** `pp_proc.pli` — a Fibonacci macro recursing inside the
preprocessor — is the gate. Results are carried as integers: `returns (fixed)`
emits the numeral, and `returns (character)` emits it as a quoted literal,
which is the useful subset for include-parameter substitution. `%REPLACE`
stays in the lexer until Stage 3 (ADR-327), and the `kMaxScanDepth` guard
(256) still bounds the nesting a runaway macro can create.

---

## ADR-329 — The x86-64 pass fixes the platform seam, not the benchmark

**Context.** The README benchmark table is macOS arm64. On x86-64 the same
corpus missed the `< 0.90x` gate: Windows measured 1.05x and Linux 1.08x. The
largest Windows row was `math_functions` at 7.19x. The cause was not the
generated IR: `llvm.sin.f64` and friends lowered to plain calls, and the
vendored `libmingwex.a` defines `sin`/`cos`/`exp`/`log`/`sqrt`/... as
`long double` wrappers (`__sinl_internal`), while `libucrt.a` exposes only the
`__imp_*` slots. Linux was the mirror image: PL/I links static musl, whose
`memchr` is scalar, against a C twin on glibc's vector `strstr`.

**Decision.**

- **Windows math.** The runtime defines the double names MinGW shadows as
  windows-only shims that call the UCRT `__imp_*` import. The definitions win
  over `libmingwex.a`, so an intrinsic-lowered math call stays on the UCRT
  double implementation. This is a link-policy fix, not a new ABI for PL/I.
- **File output.** A per-file output slab accumulates list-directed pieces.
  Single-threaded programs drain it only when it fills; with tasks active it
  drains at the end of each PUT, while ADR-233's statement lock is held, so
  record atomicity is unchanged. `CLOSE`, a slot re-open and `pli_rt_fini`
  drain it.
- **INDEX scan.** A constant needle on x86-64 lowers to an inline 16-byte
  SSE2 scan with a bounded tail and a `memcmp` verify. AArch64 keeps the
  existing NEON/`memchr` path.
- **Smaller codegen.** `MOD(x, 2^k)` is a mask for every dividend sign, not
  only a provably non-negative one. `pli_ctl_free_addr` returns the new
  generation so a FREE is one runtime call instead of FREE +
  `pli_ctl_addr`.

**Measurements.** Fresh rebuild, five samples. Windows IR geomean 1.05x ->
**0.84x** (PASS); Linux host IR geomean 1.08x -> **0.96x** (MISS); the fair
static-musl baseline is **0.89x** (PASS, ADR-330). The rows: Windows
`math_functions` 7.19x -> 1.03x; Linux `file_io` 1.96x -> 0.65x; Linux
`string_search` 1.81x -> 0.90x; Linux `collatz` 1.11x -> 1.05x. Run files and
per-row detail are in `OPTIMIZATION-BASELINE` §14-§15.

**Consequences.** The Windows gate passes and the fair Linux baseline passes.
The host-glibc Linux gap is the libc/allocator/ABI difference between static
musl and the dynamic-glibc C twin (`linked_list`, `bcd_decimal`), not a missing
lowering. The gate was not moved and the C baseline was not weakened.
`tests/driver/windows_math.sh`, `tests/core/index_scan.pli`,
`tests/core/mod_pow2.pli` and the existing `file_slab`/IR scan tests guard the
new shapes.

**Rejected.** *Reorder the MinGW libraries so UCRT wins.* `libucrt.a` has no
plain `sin`, so the linker still takes the MinGW wrapper. *Use `_o_sin` from
the private API.* It is much slower than the public import (measured
~3x). *Define `sin` globally on every platform.* The MinGW shim is a Windows
link-policy workaround; POSIX libc already provides the double routine.
*Lower INDEX to `memmem`.* glibc's `memmem` is slower than its `strstr` for
this shape, and musl's is slower than the inline SSE2 scan.

---

## ADR-330 — Interleaved samples and a fair static-musl C baseline

**Context.** The x86-64 comparison ran all PL/I samples and then all C samples
per row. On a shared or throttled host a slow patch landed entirely on one
side; `on_conditions`, `matrix_float` and `array_sort` swung by 10-20% between
runs. Separately, Linux PL/I links the in-tree static musl while the C twin
used the host glibc, so a ratio mixed codegen with the libc.

**Decision.** The harness alternates the two processes (PL/I, C, PL/I, C, ...)
and records `"sampling": "interleaved"` in the manifest. The regression guard
compares only runs with the same sampling mode. A new Linux-only `--c-musl`
flag builds the C twin with clang's `--target=<arch>-linux-musl -static`, so
both sides use the same libc implementation; the manifest records
`"c_runtime": "musl-static"` (the default is `"host"`). The flag requires the
musl target headers and `libc.a` and is opt-in: the host-libc table stays
available and is reported separately.

**Measurements.** Interleaved, five samples. Windows host **0.84x** (PASS);
Linux host glibc **0.96x** (MISS); Linux static musl **0.89x** (PASS). On the
fair baseline `controlled_stack` moves from 1.65x to 1.03x after the
CONTROLLED alloc/free inlining and the no-task per-task-state cache.

**Consequences.** A gate result now states which C runtime it measured. The
`benchmarks/README.md` documents the flag and the interleaved contract. The
old non-interleaved result files are not comparable: the manifest's `sampling`
key makes the guard report the mismatch instead of a false regression.

**Rejected.** *Keep the host glibc twin and call the Linux miss a compiler
regression.* It is not: the fair baseline passes. *Build the C twin with
`musl-gcc`.* That changes the compiler to GCC as well as the libc; `--c-musl`
keeps clang and changes only the runtime. *Silently switch the default.* The
host table stays the default so existing platform comparisons remain legible.

---

## ADR-331 — Tasking hot path: a worker-local spare, a tagged pool, and completed-event fast paths

**Context.** QR2.8 tasking is correct but still pays for machinery the common
shapes do not need. `rt_sched_init` built mutexes and conditions for all 64
worker slots even when the run uses one. Every spawn performed an
`atomic_exchange` on the pool-start flag. Every finished fiber and every spawn
went through one global lock-free stack. Every `WAIT` took the event table's
lock, even when the task had already completed (the fan-in case). And that
global stack had an ABA bug: a popped fiber that a peer returned could make a
stale compare-and-swap succeed, handing one stack to two tasks. Fibers are
never freed, so the failure is shared stacks and corruption, not a
use-after-free, and ThreadSanitizer does not see it.

**Decision.** Four changes in `runtime/rt_sched.c`, `runtime/rt_task.c`,
`runtime/pli_rt_plat.h`, and the platform TU:

1. Initialise only `rt_worker_count` worker slots, and check the start flag
   with a plain acquire load before the exchange (and skip the call entirely
   with one worker).
2. Give each worker one private finished fiber (`rt_worker.spare`). A
   spawn/join cycle on one worker reuses that fiber with no shared atomics.
3. Replace the shared freelist with a Treiber stack whose head packs the
   pointer and a 16-bit generation tag in one `uintptr_t`; every push and pop
   advances the tag, so a stale CAS cannot succeed. A fiber whose address does
   not fit in 48 bits is not recycled. The fiber backend is 64-bit
   (x86-64/AArch64), and the pool is compiled only for it.
4. Add `pli_plat_load_i32_acquire` / `pli_plat_store_i32_release` to the
   platform seam and use them for every EVENT word access. `WAIT`, `EVENT`,
   and `pli_wait_n` return on one acquire load when the event is already
   complete; the completing task's release store is what publishes the task's
   writes. Reset remains under the table lock, and concurrent reset/wait is
   still a program error (WAIT before event reuse).

The portable TUs stay C11 plus seam calls: no OS header, no `#ifdef _WIN32`.
The default platform TU implements the pair with `__atomic_*` on every target.
That TU is built by clang for Windows, Linux, and macOS, so it lowers to a
plain acquire load / release store (a Windows `Interlocked*` RMW was measured
slower and is not used). The tagged pool needs no OS call and no 128-bit CAS.

**Measurements.** Windows x86-64, fresh rebuilds, fiber model, 9 runs,
medians. Pre-change: `task_loop` 10.687 ms, `task_spawn` 250.073 ms. After:
`task_loop` 10.521 / 11.201 / 10.413 ms and `task_spawn` 268.450 / 226.967 /
234.228 ms across three harness runs. The reused lifecycle is flat; the
fan-out stays in the baseline's range (the workload is dominated by stack
allocation and is visibly noisy). The Go toolchain was absent, so the
`task_loop <= 0.90x` gate was not checked in this run; the absolute medians are
recorded in `OPTIMIZATION-BASELINE.md`. A spin lock and a platform mutex for
the pool were tried first and are rejected below.

**Consequences.** `tests/core/task_reuse.pli` covers sequential and fan-out
fiber reuse and is stable (0/30 timeouts). `tests/driver/tasking_tsan.sh` runs
it under TSan on Unix. The `ARCHITECTURE.md` §3.7 pool description and the
`rt_sched.c` header comment are updated. The 48-bit packing is an invariant of
the supported 64-bit targets; the fallback abandons a fiber rather than
corrupting the pool. A pre-existing multi-worker fan-out task-loss hang was
confirmed during this work (it reproduces on the pre-change runtime); it is
tracked as `DEFERRED-WORK C5`, not fixed here.

**Rejected.** *Guard the pool with a spin lock.* A fan-out puts every worker
on the pool; a spin lock convoyed, and `task_spawn` doubled to ~500 ms. *Use
the platform mutex instead.* Better, but still serialised the fan-out
(339 ms). *Leave the untagged lock-free pool.* The ABA case is rare but real,
and a lost stack is not observable as an error. *Pack the head in a 128-bit
CAS.* Not portable without libatomic. *Keep the Windows `Interlocked*` event
load.* It is a full-barrier RMW on the waiter's path; the compiler atomics
lower correctly on every supported target.

---

## ADR-332 — A worker must not park once MAIN has finished

**Context.** A 200-task fan-out repeated 20 times intermittently left the
process alive with every worker parked, after MAIN had returned. The
diagnostic build (counters plus a watchdog; removed before this ADR) showed
`rt_main_done = 1`, the main fiber `PLI_FIB_DEAD`, the waited event complete,
every run queue empty, and every worker asleep, including worker 0.

MAIN is not pinned to worker 0. When it is unparked, it goes to its home
worker's `ready` list; the worker moves that list into its local run queue,
and a thief may take MAIN before the owner runs it. MAIN can therefore finish
on a peer. That peer sets `rt_main_done` and wakes every worker. But
`rt_worker_park` checked only `runnext`, `local`, `ready` and the global queue
in its re-check: a wake that arrived while worker 0 was between its check and
`parked = 1` saw `parked = 0`, skipped the signal, and worker 0 then slept
with `rt_main_done` set. Nothing else ever signals worker 0, so the process
never exits. This affected the pre-ADR-331 runtime too; it is not a pool or
event bug.

**Decision.** `rt_worker_park` re-reads `rt_main_done` (acquire) for worker 0
in the spin loop and again under the worker's own lock, and does not park when
it is set. The check is inside the same `w->mu` region that sets `parked` and
enters the wait, so the standard argument applies: a waker either sees
`parked = 1` and signals, or worker 0 sees the flag in its re-check and does
not sleep. No new lock and no new signal path.

**Evidence.** Reproducer: `do r = 1 to 20; do i = 1 to 200; call w
event(ev(i)); end; wait(ev); end;` with a no-argument `w`. Before: 8/20
timeouts on the pre-change runtime and 11/20 on ADR-331. After: 0/40 at the
default eight workers and 0/10 each at 2, 4, 6 and 8. `tests/core/
task_pool_stress.pli` is the regression test (20 rounds x 200; it also checks
every event) and is in the TSan loop.

**Consequences.** `DEFERRED-WORK C5` is closed. Only worker 0's loop returns
when MAIN ends; the peer workers are detached OS threads and die with the
process, so they do not need to be woken to exit. The rule is recorded in
`ARCHITECTURE.md` §3.7. No ABI, IRGen, or language change.

**Rejected.** *Wake worker 0 again from the finishing worker.* The race is a
missed signal, not a missing one; a second wake can be missed the same way.
*Re-check `rt_main_done` only at the top of the loop.* That is where the loop
already checks it; the gap is between that check and the park. *Disable
stealing.* It hides the migration that exposes the race and costs the fan-out
its load balance. *Let every worker exit on `rt_main_done`.* Only worker 0
holds the process lifetime; peers are detached and never joined.

---

## ADR-333 — `OVERFLOW` is raised on a floating-point result past the double range

**Context.** Rule (94) lists `OVERFLOW` as a condition and rule (63) gives it a
`NOOVERFLOW` prefix. IBM raises it when the magnitude of a floating-point
result exceeds the largest representable value; the result is *undefined*, the
implicit action is a message followed by `ERROR`, and — the part that shapes
the design — a unit that **returns normally also raises `ERROR`**. The condition
code is 300.

**Decision.** Raise it at the same operator sites `UNDERFLOW` uses, and nowhere
else:

- The four floating-point binary operators, the `MULTIPLY` and `DIVIDE`
  built-ins, and `**` (including its constant-exponent square fast path). The
  test is `|result| > DBL_MAX`, which only an infinite result satisfies on an
  IEEE host; `NaN` compares false, so an invalid operand does not raise.
- Not instrumented, for the same reasons `UNDERFLOW` skips them: the complex
  arithmetic lowering (its results are pairs, not one float) and the math
  library built-ins (`SQRT`, `EXP`, ...), whose results are values rather than
  operator results.
- The result is left as the IEEE operation produced it — `±inf` — which is IBM's
  "undefined" result made concrete and observable through an ordinary compare.
- No unit: `pli_overflow` prints `OVERFLOW: floating-point result too large`
  and calls the ERROR system action, so the program aborts with code 8.
- Unit returns: the lowering raises `ERROR` through the **runtime ON stack**
  (the same path `SIGNAL ERROR` uses) instead of the compile-time trap table,
  because the rule is about the condition, not about which function trapped;
  a unit established in another module therefore still runs. With no `ERROR`
  unit, `pli_overflow_error` aborts. `SIGNAL OVERFLOW` follows the same rule.
- `OVERFLOW` gets the fixed key `Stmt::kOverflowCondKey` (-9);
  `CONDITION(OVERFLOW)` is rejected; `(OVERFLOW)`/`(NOOVERFLOW)` join the prefix
  elements and `CHECK(...)`/`NOCHECK(...)` list it, so `CHECK(ALL)` covers it.
  It rides the arithmetic-trap switch, so `--no-size-checks` and `-O2`/`-O3`
  turn it off and a benchmark build carries no extra branch.

**Consequences.** `tests/core/on_overflow.pli` pins the raise at every operator
site, the undefined value, the normal-return `ERROR`, `(nooverflow)`,
`(nooverflow): (check(overflow))`, `SIGNAL OVERFLOW` and a finite result that
does not raise. `tests/driver/overflow_conditions.sh` covers the three implicit
actions (no unit, unit without an `ERROR` unit, unit with one) and the prefix.
`bad_on_cond_overflow.pli` pins the `CONDITION(OVERFLOW)` rejection, and
`bad_on_cond.pli` now uses `ENDPAGE` as its unserved condition because
`OVERFLOW` is served. `GC` (60)–(63), (91)–(99) and the guide carry the change.
`ONCODE()` is not extended: it keeps ADR-076's ERROR/SIGNAL code instead of
IBM's 300 for the computational conditions.

**Rejected.** *Resume with the largest finite value instead of infinity.* IBM
leaves the result undefined; infinity is what the hardware already produced, and
substituting a value would hide the overflow from the program's own arithmetic.
*Print the message from the unit path too.* The message is part of the implicit
action, which is defined only when no unit is established; the normal-return
`ERROR` brings its own action. *Route the normal-return `ERROR` through the
compile-time trap table.* That table knows only this function's units, while the
runtime stack is what makes `SIGNAL ERROR` work across modules.

---

## ADR-334 — `FIXEDOVERFLOW` marks a decimal result longer than 31 digits

**Context.** Rule (94) lists `FIXEDOVERFLOW` and rule (63) gives it a
`NOFIXEDOVERFLOW` prefix. IBM raises it when "the length of the result of a
FIXED DECIMAL arithmetic operation exceeds the maximum length allowed by the
implementation", which is 31 digits. It is **never** raised for FIXED BINARY,
the result is undefined, the implicit action is a message followed by `ERROR`,
and unlike `OVERFLOW` a unit that returns normally simply resumes. The condition
code is 310. IBM separates it from `SIZE`: `SIZE` is a value that does not fit
the *declared* size of a variable, `FIXEDOVERFLOW` is a value the *implementation*
cannot represent at all.

**Decision.** Raise it inside the checked decimal arithmetic, at the point where
the wrap flag is already computed:

- Sites: `+`, `-` and `*` on a `FIXED DECIMAL` common type (the binary operator
  path and the `MULTIPLY` built-in). A `FIXED BINARY` operand keeps the SIZE
  path and never raises this condition.
- Test: `|raw scaled result| >= 10^31`, two-sided. The stored integer carries
  the scale, so its digit count *is* the result's precision; 31 digits is the
  PL/I maximum and `10^31` itself already needs 32. A wrap of the i128 product
  is far past that, so it shares the trap instead of taking SIZE.
- Only the i128 storages can reach the limit. A decimal result held in i64 has
  at most 18 digits, so it can never need 31; its wrap stays on the SIZE path
  (recorded as a limitation in `GC` and the guide, and part of B11's exact
  decimal work).
- A unit that returns resumes after the operation with the raw value (IBM's
  undefined result); with no unit `pli_fixedoverflow` prints
  `FIXEDOVERFLOW: decimal result longer than 31 digits` and aborts through ERROR.
- `FIXEDOVERFLOW` gets the fixed key `Stmt::kFixedoverflowCondKey` (-10);
  `CONDITION(FIXEDOVERFLOW)` is rejected; the prefix and `CHECK(...)` forms work
  like the other checks, and the traps ride `--no-size-checks`/`-O2`.

**Consequences.** `tests/core/on_fixedoverflow.pli` pins 32 digits raising and
31 not raising, the `FIXED BINARY` exemption, addition, the normal-return
resume, `(nofixedoverflow)`, `(nofixedoverflow): (check(fixedoverflow))` and
`SIGNAL FIXEDOVERFLOW`. `tests/driver/overflow_conditions.sh` covers the two
implicit actions. `bad_on_cond_fixedoverflow.pli` pins the `CONDITION(...)`
rejection. `GC` (16)/(17) and (60)–(63), (91)–(99) and the guide carry the
change.

**Rejected.** *Raise from the static intermediate precision (`p1+p2 > 31`).*
`mulResultType` caps the product precision at 31 (ADR-056, ADR-191), so that
information is gone by lowering time; the value test never refuses a result that
fits and is the conservative reading. *Fold FIXEDOVERFLOW into the SIZE trap.*
They are different conditions with different resume rules and different
handlers, and a program that handles one should not swallow the other.
*Raise on a narrowing assignment.* That is exactly `SIZE`; IBM raises this one
from the arithmetic, before the store.

---

## ADR-335 — `REDUCIBLE`/`IRREDUCIBLE` are recorded entry hints

**Context.** Rule (34) lists `REDUCIBLE` and `IRREDUCIBLE` beside `ENTRY`,
`RETURNS` and `USES`/`SETS` among the entry-name attributes, and the keyword
table gives them the abbreviations `RED`/`IRRED`. IBM defines them as
*reducibility* hints: a reducible procedure may be treated as returning the same
value for the same arguments (so a repeated call may be folded or moved), while
`IRREDUCIBLE` says the opposite. Before this record the parser stopped at the
word with `expected ';'` under rule (9) — a wrong rule for a legal declaration,
and the kind of rejection that makes a real program need source edits.

**Decision.** Accept both attributes on an `ENTRY` declaration, in any attribute
order, and record the hint on the symbol:

- `DeclItem::reducible` is `1` for `REDUCIBLE` and `-1` for `IRREDUCIBLE`; the
  later attribute of a pair wins, because the declaration is a hint rather than
  a constraint, and rejecting a contradictory pair would refuse a program whose
  meaning is still clear.
- `Sema` copies it onto the entry symbol next to `entryUses`/`entrySets`, and on
  anything that is not an `ENTRY` declaration it raises rule (34) — "only valid
  on an ENTRY declaration" — clearing the flag, so a storage item never carries
  interface metadata silently.
- Nothing lowers or reads the field yet: this compiler performs no
  interprocedural value numbering, and the decision layer's call model
  (`irgen_decisions.cpp`) has no reducibility input. Ignoring a *hint* changes
  performance, never results, so the attribute is metadata in the same sense as
  ADR-302's `USES`/`SETS`. When the C3 inline-vs-library layer gains a
  predicate, this field is where it reads the declaration.
- A `PROCEDURE` statement's option list is rule (5)'s `function-attribute |
  RECURSIVE | OPTIONS(...)`, which does not include these words; that spelling
  keeps the existing "ignoring unsupported procedure option" warning rather
  than a new acceptance the scan does not describe.

**Consequences.** `tests/core/entry_reducible.pli` pins both attributes on
external entries in both positions (before and after `ENTRY`/`RETURNS`);
`tests/core/bad_reducible.pli` pins the rule (34) diagnostic on a storage item.
`GC` (34)–(38) and `DEFERRED-WORK` B9 carry the change. No ABI or IR change.

**Rejected.** *Mark the entry `readnone`/`readonly` so a repeated call folds.*
`REDUCIBLE` says the *value* repeats; it says nothing about memory, and claiming
`readnone` would let LLVM delete stores a reducible procedure still makes.
*Diagnose the contradictory pair.* IBM's hints are advisory; the last one wins
is the reading that never refuses a legal declaration. *Treat the words as
storage-class attributes somewhere else.* Rule (34) puts them on entry names
only; the lexer still never classifies keywords, so `REDUCIBLE` remains usable
as a variable or procedure name.

---

## ADR-336 — Computed `GO TO`: label constants, label arrays and initial labels

**Context.** Rule (21) declares a `LABEL` variable, rule (64) a label prefix,
rule (65) an *initial label* (an element of a label array used as a statement
prefix), and rule (77) `GO TO`. IBM's *Label data and LABEL attribute* page
shows the canonical computed jump: `Lbl_x = Lbl_a; GO TO Lbl_x;` — the bare
form, no parentheses — and adds that "a label variable can have another label
variable or a label constant assigned to it". The scan's rule (65) is damaged,
but its own ⚠ note quotes Y33-6003's `INITIAL` attribute: "an element of a label
array can appear as a statement prefix, provided that all subscripts are
optionally signed decimal integer constants", and attests the shape in practice
(`do(12):`, `do_hl(8):`). Three defects stood in the way: `L = Lbl;` compiled to
a store of literal `0` (the indirect jump then trapped), `GO TO LblVar;` was
rejected with "not a label in this procedure", and `DCL A(3) LABEL;` declared a
*scalar* because the dimension lookahead did not know `LABEL`, so rule (65) was
unreachable.

**Decision.** Serve the computed jump end to end:

- A **label constant in value position** lowers to the block address of its
  statement — the same value `ADDR(label)` already produced — so an assignment
  to a label variable or to an array element stores a real address.
- `GO TO name` is indirect when `name` is not a label constant but a `LABEL`
  variable (rule (77), IBM's bare spelling). The parenthesized form
  `GO TO (expr)` now requires a `LABEL` value: an arithmetic operand is
  diagnosed with rule (77) instead of being turned into an address.
- `LABEL` joins the attribute words that make `A(n)` a dimension, so arrays of
  labels exist and can be subscripted, assigned and jumped through.
- **Rule (65) initial labels**: a statement prefix may name an element of a
  label array with optionally signed integer constants. Sema binds the array and
  checks the rank and the declared bounds; a non-label array, a wrong rank, an
  out-of-range subscript, or a `CONTROLLED`/`BASED`/runtime-extent array (no
  fixed element address at procedure entry) is diagnosed with rule (65).
  Codegen stores the statement's block address into the element in the
  procedure's entry block, so every activation initializes it the way a label
  constant exists for the whole activation.
- An indirect jump's destination list now includes the blocks created for
  label-array prefixes, not only the named labels; LLVM's `indirectbr` must name
  every block the jump can reach, so the prefix's block is a legal destination
  (before this, `goto (ar(2))` jumped into a block with no predecessors and the
  module failed verification or trapped).

**Consequences.** `tests/core/label_computed.pli` covers a label constant
assigned to a variable and the bare jump, an element assigned a constant and
jumped through, a one- and a two-dimensional element prefix (with a name and an
element prefix on one statement), and the computed paths in one control-flow
chain. `bad_label_elem.pli`, `bad_label_elem_bounds.pli` and
`bad_goto_operand.pli` pin the three diagnostics. `GC` (21), (64), (65) and (77),
the programming guide and `DEFERRED-WORK` B4 (initial labels settled to rule
(65)'s core form) carry the change.

**Limitations recorded.** An indirect jump cannot be checked against block
activation: a label value pointing into a block that is not active is IBM's
run-time error, and this compiler's `indirectbr` will enter it. An uninitialized
label variable or array element is likewise the program's error (IBM requires a
label constant of an active block), and the jump through it is undefined.
`INITIAL(...)` on a label array (IBM's *static* label array with initial values,
then nonassignable) is still diagnosed; only the prefix form initializes
elements. A `GO TO` out of an ON-unit, and a label-array prefix inside one, stay
diagnosed (ADR-172 and rule (91)).

**Rejected.** *Initialize the element lazily when the prefix statement runs.* A
backward jump must find the element already holding the address, so the store
belongs in the entry block. *Treat the prefix as a synthetic assignment.* The
statement's address is known only to codegen, and an assignment would need a
label-constant value that does not exist as a source expression. *Keep the
indirect destination list to named labels.* The label-array element's block has
no name, and an `indirectbr` that omits it is undefined behaviour; the fix also
gave the pre-existing parenthesized form a correct destination list.

---

## ADR-337 — Dimension or precision: the attribute-word lookahead, COMPLEX arrays, and the diagnosed FILE/ENTRY/LIKE arrays

**Context.** Rule (12) writes a dimension bare after the declared name
(`DECLARE A(10) FIXED BINARY(31)`), while a numeric type writes its precision in
the same position (`DECLARE X FIXED BINARY(31)`). The parser decides which one a
parenthesized constant is by looking at the word that follows, through a
hand-maintained list in `tryParseDimension`. That list has drifted from the
attribute set the declaration parser accepts, and ADR-336 had just fixed one
entry of it (`LABEL`). Six more were missing — `FILE`, `ENTRY`, `LIKE`,
`COMPLEX`, `CPLX`, `REAL` — so a bare dimension before any of them was read as a
precision the item cannot use, and the value was silently dropped:

- `DCL F(3) FILE;` declared **one** file with one runtime slot, and nothing in
  the declaration said so. The `lb:ub` spelling (`DCL F(1:3) FILE;`) took the
  other branch of the decision, kept the extents (`DIM(F,1)` reported 3) and
  still gave every file statement that one slot — an array in the type system,
  one file at run time, which is the worst shape of silent wrong answer.
- `DCL E(3) ENTRY;` declared one entry constant. IBM's rule is the opposite:
  array bounds supply `VARIABLE` implicitly, so the name is an array of entry
  values.
- `DCL X(3) LIKE T;` declared a scalar copy of `T`. Rule (43)'s existing
  "LIKE with a dimension" diagnostic never fired, because there was no dimension.
- `DCL C(3) COMPLEX;` declared one complex value.

Checking whether COMPLEX arrays would work once the dimension parsed exposed a
second defect: a complex value is the `{double,double}` struct itself, a scalar
variable load publishes it in `Val::cpx`, but a **subscript or member load**
published the loaded struct in `Val::reg` and left `cpx` null. Every complex
consumer dereferenced `.cpx`, so `z = c(2) + c(3)`, `c(1) = c(2)`,
`real(c(2))` and `real(s.z)` all **segfaulted the compiler** (rc 139), on valid
PL/I. Scalar `real(z)` worked, which is why the suite never saw it.

**Decision.**

- The lookahead list gains `FILE`, `ENTRY`, `LIKE`, `COMPLEX`, `CPLX` and `REAL`,
  so the dimension parses wherever an attribute that can follow it appears.
- Arrays of complex values are served end to end: element load, arithmetic,
  `REAL`/`IMAG`, `CONJG`, assignment from and to an element, and a complex
  member of a structure.
- **FILE and ENTRY arrays are diagnosed** with rule (12), in both spellings:
  a file array needs one runtime slot per element and a subscripted file
  designator (`OPEN FILE(F(i))`, `PUT FILE(F(i))`) which the file statements do
  not parse today; an entry array needs a call through a subscripted designator
  (`CALL E(1)(...)`), while ADR-171's entry variables are scalar only. The
  `lb:ub` spelling (`DCL F(1:3) FILE;`) used to slip past the lookahead and
  declare an array whose operations all used one slot; it is now diagnosed the
  same way.
- `LIKE` keeps its rule (43) diagnostic, now reachable from the bare spelling.
- Complex consumers read the payload through `Val::cpxVal()` (`cpx ?: reg`), so a
  value is published by whichever load path produced it instead of every future
  path having to remember to set a second field. The `.cpx` writes are unchanged.

**Consequences.** `tests/core/complex_array.pli` covers a bare-dimension complex
array (element arithmetic, `REAL`/`IMAG`, `CONJG` on a member and on an element,
the copy through assignment). `bad_file_array.pli`, `bad_entry_array.pli` and
`bad_like_array.pli` pin the three diagnostics. `GC` (12),(13), (16),(17) and
(43) carry the change, and `DEFERRED-WORK` A6 moves to done.

**Rejected.** *Support FILE arrays now.* One slot per element plus a subscripted
file designator in `OPEN`/`CLOSE`/`PUT`/`GET`/`READ`/`WRITE`/`REWRITE`/`DELETE`
is its own slice, not a footnote on the lookahead. *Support ENTRY arrays now.*
The storage is a pointer (ADR-171), but the call grammar has no
`CALL E(1)(...)` and function references through an element are unattested here.
*Let FILE/ENTRY arrays be declared and fail later at `OPEN`/`CALL`.* That is what
the `lb:ub` spelling did, and every one of those statements would keep using the
single slot. *Set `.cpx` in each load site instead of an accessor.* The defect
already recurred (scalar loads had it, subscript and member loads did not), and
there are more load paths than consumers.

**Limitations recorded.** `REAL` without `FLOAT` is still accepted and ignored
(`REAL` is only meaningful with `FLOAT`); the attribute is not validated.
`DEFINED` with a bare dimension (`DCL X(3) DEFINED B(1)`) still reads the `(3)` as
a precision when no explicit type precedes the attribute; in the spelling that is
used in practice (`DCL X(3) FIXED BIN(31) DEFINED B(1)`) the dimension already
parses.

---

## ADR-338 — `LIKE` with a dimension is an array of the template

**Context.** Rule (43) declares an item with the shape of an already-declared
structure. ADR-337 taught the dimension lookahead the word `LIKE`, so
`DECLARE 1 TEAM(8) LIKE TEMPLATE;` finally parsed its dimension — and the LIKE
branch, which had a "LIKE with a dimension is not implemented" guard, diagnosed
it. That turned `tests/corner_cases/struct_edge.pli` red:
`declare 1 emp_copy(3) like employees;` followed by `emp_copy = employees;` and
`emp_copy(2).salary` is exactly the construct IBM documents
(`DECLARE 1 EMPLOYEE_INFO(1000) LIKE TEMPLATE;` is "equivalent to
`DECLARE 1 EMPLOYEE_INFO(1000), 2 NAME ..., ...`").

The failure also explained how that test had been passing: the LIKE branch
returned a copy of the *whole template type*, including the template's own
dimension. `employees` was an array of three structures, so `emp_copy` inherited
three elements from it, and the `(3)` the source wrote was dropped as a precision.
The extents happened to agree, so the test could not see it. The same inheritance
is wrong on its own terms: `DECLARE 1 X LIKE ARRAY_OF_3;` silently produced three
elements, and IBM says the reference's own dimensions are *not* carried over
(only its substructures' and elements' alignment and dimensions are).

**Decision.** A LIKE item's own dimension sets the array shape; the template's own
dimension is not copied. The template's members are copied deeply, so their
dimensions and alignment still come along. The extend form (LIKE combined with the
item's own members) stays diagnosed with rule (43).

**Consequences.** `tests/core/like_array.pli` pins three cases: an array of a
scalar template, an item extent over an array template (three elements, not two
times three), and a scalar item of an array template (`w.b` is valid — with the
old inheritance it would have been an array and the reference would have needed a
subscript). `struct_edge.pli` is green again. `GC` (43) and the programming
guide's LIKE section carry the change, and the A6 row's evidence is corrected
(ADR-337 listed LIKE with a dimension as diagnosed; ADR-338 serves it).

**Rejected.** *Keep the diagnostic.* The test is the source of truth and IBM
documents the construct, including its own example. *Keep inheriting the
template's dimension.* That is a silent wrong extent — the worst class — and it
made the written extent a decoration. *Read the written dimension as a precision
and let the template supply the shape.* That was the pre-ADR-337 accident: it
compiles two extents' worth of intent into one and only survives when they match.

**Limitations recorded.** LIKE of a structure with a dynamic member is still
diagnosed (rule (13)), as before. A LIKE template that is itself a TYPE-defined
structure is outside this stage (TYPE is not implemented).


---

## ADR-339 — Array overlay defining: a `DEFINED` array only has to fit its base

**Context.** Rule (24) and IBM's `DEFINED`/`POSITION` page allow the defined
variable to "have the dimension attribute", and the bounds "do not always have
to match those of the base variable. However, the defined variable must be able
to fit into the corresponding base array". The scalar overlay and `iSUB` forms
were served (ADR-018, ADR-305/307), but an array item only compiled when its
declared type was *identical* to the base's: the whole-base branch compared
scalars by storage size, while an array returned "no fixed scalar size" and fell
through to the same-size diagnostic. So the common prefix view
`DCL HEADER(4) FIXED BIN(31) DEFINED TABLE;` (TABLE(100)) was rejected, and a
different rank over the same prefix was rejected with it.

The same branch also hid a silent wrong shape. `DEFINED` and its abbreviation
`DEF` were missing from the dimension lookahead, so a bare
`DCL X(3) DEFINED B;` — no type attributes before the attribute — read `(3)` as
a precision and declared X a scalar. ADR-337 recorded that limitation; the
shape the program wrote was dropped without a diagnostic.

**Decision.** A DEFINED array with a whole-array base starts at the base's first
element. Its bounds need not match: the item may be shorter or have another
rank, and its element count must not exceed the base's. The element type must
match, or have the scalar overlay's equal storage size (the existing
different-type memory-view rule); a different element size is diagnosed. An
array item over an *element* base stays diagnosed — IBM routes that to its
string-overlay or iSUB forms, which are served separately. A runtime extent on
either side is diagnosed, because the fit cannot be checked when the block is
entered. `DEFINED`/`DEF` now ride the dimension lookahead, so the bare spelling
parses its dimension instead of reading a precision.

**Consequences.** `tests/core/defined_array.pli` pins a three-element view of a
ten-element base, a `(2,2)` view over the same prefix (row-major addressing
through the item's own shape), write-through in both directions, and the `DEF`
abbreviation. `tests/core/bad_defined_array.pli` pins the five diagnostics: an
array that does not fit, an element size mismatch, a scalar item over an array
base, an array item over an element base, and a runtime-extent array base.
`GC` (24), the programming guide's overlay section and the B8 row carry the
change. ADR-337's bare-dimension limitation is fixed here (ADR-337 itself is
left untouched).

**Rejected.** *Require identical dimensions.* IBM says the bounds need not
match; the fit rule is the whole point of the common prefix view. *Allow an
array item over an element base.* An element actual argument does not match an
array parameter, so IBM classifies it as string-overlay or iSUB defining, not
simple defining; both forms already have their own paths. *Check only the total
bytes and not the element size.* A view whose elements straddle its base's
elements is not a shape the program can index consistently.

**Limitations recorded.** A `DEFINED` array whose item or base has a runtime
extent stays diagnosed (rule (24)): the fit check needs the extents at entry and
the overlay would need a descriptor. Structure/aggregate bases (a view over part
of a structure) and `POSITION` on an array item remain diagnosed as before.

---

## ADR-340 — `GET` into `CHARACTER VARYING` keeps the input length

**Context.** Character input into a `CHARACTER(n) VARYING` target stored `n` as
the live length on all three input paths. `GET LIST` and `GET DATA` copied the
token and `GET EDIT A(w)` copied the field, but the runtime helpers returned
`void`, so IRGen always set the varying length to the declared maximum. The
value was therefore blank-padded to `n`, and concatenation exposed the padding:
`'Hello, ' || NAME || '!'` became `Hello, Alice`, 35 blanks, and `!`. Fixed
`CHARACTER(n)` targets are different: IBM defines them as blank-padded to their
declared length, so their length and content were already correct.

IBM's language reference sets a varying target's length to the number of
characters transferred, while a nonvarying target is padded to its declared
length (SC26-3114-01 §§2.4.2.2, 3.3.4, 4.2; Y33-6003 assignment semantics). `GET EDIT A(w)` transfers the field width, truncated to the target's
maximum (SC26-3113-01, GET EDIT; SC26-3114-01 §12.1).

**Decision.** `pli_get_list_char` and `pli_get_edit_char` return the number of
characters assigned: the token length for list/data input, and at most
`MIN(w, n)` for `A(w)`. IRGen stores that value as the live length only when the target is
`VARYING`; a fixed target keeps its declared length and remains blank-padded.
`GET DATA` uses the same list helper, so all three paths share one rule. The
runtime reports the count because only it knows whether the token or field was
shorter than the target, hit EOF, or was truncated; the front end cannot infer
it from the declared type.

**Consequences.** `tests/driver/get.sh` checks a varying list target (5
characters), the concatenation `'Hello, ' || V || '!'`, a fixed target's
8-character padding, and a 4-character varying target's truncation;
`tests/core/get_data.pli` checks `V=Alice;` into `CHAR(8) VARYING`;
`tests/core/edit.pli` checks `A(4)` into `CHAR(8) VARYING` (length 4) and an
`A(10)` field truncated to the 8-character maximum. The README hello-world now
declares `NAME CHAR(40) VARYING`, so its documented output is `Hello, Alice!`
rather than a padded line. Fixed targets are unchanged.

**Rejected.** *Trim fixed targets after input.* IBM defines nonvarying character
assignment as blank-padding to the declared length; trimming would change
existing semantics and break the fixed-target checks. *Have IRGen derive the
length from the input token.* The runtime consumes the stream and knows the
actual transfer count; duplicating that logic in IRGen would mishandle EOF,
truncation, and `A(w)` fields wider than the target. *Return `void` and store
the declared length for both kinds.* That is the bug this ADR fixes.

**Limitations recorded.** Quoted IBM character constants in list/data input
remain out of scope. EOF and null fields still leave the target blank (the
helpers report zero), and list/data tokens are still limited to the existing
255-character buffer. `GET EDIT A(w)` truncates a wider field to the target's
maximum, as before.

---

## ADR-341 — `-fsanitize=address` instruments the code the compiler emits

*(ADR number: this decision was ADR-340 on the branch that grew it; the GET branch had already taken ADR-340 for a different decision, so it is renumbered here to ADR-341. ADR-232 did the same for a duplicated pair.)*

**Context.** B0 put the storage, overlay and tasking paths under ASan/UBSan/TSan
by rebuilding the runtime from source and linking the self-checking programs
against the instrumented objects (`tests/driver/storage_asan.sh`). The code
`irgen` emits stayed uninstrumented: a PL/I subscript that runs past its array
reached the store unchecked at `-O2` (SUBSCRIPTRANGE is off there), and ASan
never saw it. Clang does not add sanitizer checks to IR input, and the driver
had no option to ask for them. LLVM 23's ASan pass also instruments only
functions marked `sanitize_address`, so running the pass alone is not enough.

**Decision.** `-fsanitize=address` marks every function this compilation emits
with `sanitize_address`, opts the precompiled runtime and platform blobs out
(`disable_sanitizer_instrumentation`, matched by name through
`runtimeFuncNames`), runs LLVM's `AddressSanitizerPass` on the finished module,
and links compiler-rt's runtime through the in-process lld (ADR-225). On Darwin
the dynamic runtime is linked by path plus `-rpath` (Apple clang's install name
is `@rpath`-relative); on ELF the static archive is linked with `-lpthread
-ldl -lrt`. The runtime is discovered like the profile runtime: next to `pli`
first, then `$PLI_TOOLCHAIN_PREFIX` or the baked prefix, under
`lib/clang/<major>/lib/<os>`. Recovery is off, so a finding stops the program.

The runtime's own functions stay out because B0 already measures them from
source and its fiber stacks switch away from the C stack model ASan assumes;
marking them is what keeps ASan's stack redzones out of the fiber path. A
missing runtime, `--flto`, the vendored static musl sysroot, Windows and the
other sanitizer names (`undefined`, `thread`, ...) are diagnosed rather than
half-applied; `-emit-llvm`/`-emit-mlir` stop before the pass and say so.

**Consequences.** `tests/driver/emitted_asan.sh` pins the option: a one-past
stack array and a one-past BASED allocation are reported
(`stack-buffer-overflow`, `heap-buffer-overflow`, non-zero exit), an in-bounds
run stays clean, the same overflow without the option is silent, `-c` emits an
instrumented object, and `-fsanitize=thread` / `-fsanitize=address --flto` are
refused. The test skips when the toolchain has no compiler-rt ASan runtime and
prints `SANITIZER: address`. `B13` moves to done; `B0`'s row points here for the
emitted half.

**Rejected.** *Pass `-fsanitize=address` through to a clang link.* ADR-225 made
in-process lld the only linker; the option has to work without a clang
subprocess. *Instrument the runtime blob too.* B0 covers the runtime from
source, and the fiber tests would get ASan stack reports for stacks ASan did
not create. *Serve UBSan and TSan in the same slice.* Most UBSan checks are
generated by a frontend's CodeGen (division, shifts, conversions), so they need
`irgen` work per check; a PL/I-level data race needs the tasking model, not
just TSan entry/exit hooks. Both stay diagnosed.

**Limitations recorded.** `--flto` with the option is refused: the LTO path has
no per-module pipeline to hang the pass on. Windows and the static musl sysroot
are unsupported. `-emit-llvm`/`-emit-mlir` do not run the pass. The ELF link is
best-effort: only the Darwin path is exercised by the suite.

---

## ADR-342 — Record `READ` parks through the file broker

**Context.** C2/ADR-298 item 7 moved stream `GET` from a named file onto the
file-read broker but left record `READ` doing a direct blocking `fread`
(`runtime/rt_file.c`). Under the fiber model that read holds the worker, so
every task on that worker stalls until the record arrives - the case C4
tracks. A record read is more than the `fread`: it records `ftell` before and
the record position after, and the broker has one work slot that used to be
safe only because a `GET` holds the input lock (ADR-233) around it. A record
`READ` is not bracketed by that lock, so it could overwrite a stream request
already in the slot.

**Decision.** Record reads use the same broker and add two locks around it.

1. `pli_record_read_{fixed,float,char,bit}` call `rt_fbroker_fread` instead of
   `pli_plat_fread`; under the fiber model the task parks while the broker
   thread blocks in the read. Counts are bytes (the broker's contract):
   fixed/float check `sizeof v`, char checks `len`.
2. A fiber-aware `rt_rec_read_mu` makes the `ftell` -> read -> `rt_rec_set`
   sequence one unit, so two readers cannot both read the same record and
   leave a stale position. It is initialised in `rt_out_init` and stays off
   until the first task spawn, like the stream locks. The read releases it
   before `rt_rec_endfile`, because an ENDFILE unit may do record I/O again.
3. The broker serialises its one work slot with a fiber-aware `rt_lock`: a
   record `READ` and a stream `GET` can now arrive together, and the input
   lock alone no longer guarantees one caller. A second caller parks.

**Consequences.** A record `READ` parks the task; `tests/driver/task_record.sh`
puts a reader on a FIFO and a sleeping ticker on a single worker - the ticker
only writes its mark when the read parks - then sends the record and checks
the value. The test needs a POSIX FIFO and is skipped on Windows. ADR-298 item
7 stays as the historical contract it was; this ADR supersedes its "record
READ still blocks" clause. `C4` moves to done.

**Limitations.** Record `WRITE`/`REWRITE`/`DELETE` still call the platform
`fwrite`/`fseek` directly and can hold a worker on a slow file; only `READ` was
in C4's scope. The record lock serialises readers with each other, not a reader
against a writer on the same file.

**Rejected.** *Bracket record READ with the input lock instead.* It would
serialise record reads against stream GETs for no semantic reason and still
leave the `ftell`/position update unprotected between two record reads. *Give
the broker a request queue.* One slot plus a lock covers the two callers; a
queue is machinery the runtime does not need yet.

---

## ADR-343 — `FIXEDBIN` and `FIXEDDEC` derive precision from the source

**Context.** Rule (123) and Appendix 1 define `FIXEDBIN(x[,p[,q]])` and
`FIXEDDEC(x[,p[,q]])`; the compiler had only `FIXED`, which always returns
`FIXED BINARY(31)` and takes one argument. B11's precision tail needs the
base-explicit converters, because a program can ask for `FIXED DEC(p,q)`
without a declaration target.

**Decision.** Serve both built-ins through the existing conversion path:
1. An explicit `p`/`q` must be an integer constant; `p` is 1..63 for BINARY
   and 1..31 for DECIMAL, `q` is nonnegative and fits the converter's storage
   slot (62 for BINARY; 18 for a DECIMAL slot up to 18 digits, 38 for a wider
   one). With `p` alone, `q` is zero.
2. With both omitted, use IBM's source-type table. The 3.32 factor is exact
   rational 83/25 (`CEIL(n*3.32)` = `(n*83+24)/25`), and the compiler limits
   are M=63 for FIXED BINARY and N=31 for FIXED DECIMAL. The DECIMAL -> BINARY
   and BINARY -> DECIMAL rows add the one integer digit the table specifies.
3. `FLOAT` sources are read as FLOAT DECIMAL: `Type` stores only the
   precision, not the base. `BIT` sources map to the table's maximum-precision
   row. `CHAR` sources reuse `FIXED(char)`'s integer-text scan; a decimal
   point in the text is still B11's tail.
4. A `BIT` source converted to a genuinely wide DECIMAL result now
   sign-extends into i128 instead of truncating an i64 to i128.

**Consequences.** `tests/builtins/fixedbin_dec.pli` exercises explicit p/q,
the source table for FIXED/CHAR/BIT/FLOAT, and the 63/31 wide results;
`bad_fixedbin_dec.pli` pins arity and precision diagnostics. `FIXED` keeps its
existing one-argument/default-31 behavior so current programs do not change.
B11 stays open for the exact-decimal division tail, FLOAT-base tracking, and
fractional character text.

**Rejected.** *Change `FIXED` to the IBM default (15,0)/(5,0) in the same
slice.* It would silently change an existing built-in's result type and its
call sites. *Evaluate 3.32 in floating point.* The table's ceilings are exact
integer arithmetic at the boundary values; the rational form keeps them exact.
*Track the FLOAT base by guessing from the precision.* Binary and decimal
precisions overlap; B11 needs a real `Type` field.

---

## ADR-344 — `CELL` is a synonym for `UNION`; `SECONDARY` stays diagnosed

**Context.** TR 25.084 rule (15) lists `CELL` and `SECONDARY` among the data
attributes. IBM Enterprise PL/I accepts `CELL` as a synonym for `UNION` in its
structure and union section, while it defines no `SECONDARY` data attribute;
that word appears only in secondary-entry-point terminology. The compiler
already implements `UNION` overlays (ADR-202), but the parser rejected `CELL`
with a generic rule (15) diagnostic and let `SECONDARY` fall through to a
rule (9) syntax error.

**Decision.** Treat `CELL` exactly like `UNION` in a declaration: both set the
existing `unionAttr` flag and use the ADR-202 overlay layout. Add `CELL`,
`UNION` and `SECONDARY` to the dimension lookahead, so
`DCL 1 v(n) CELL, 2 a ..., 2 b ...` is an array of unions rather than a scalar
with a precision. Diagnose `SECONDARY` during
declaration parsing with rule (15) and record it as an accepted limitation
rather than inventing storage semantics for it.

**Consequences.** `CELL` needs no new layout or codegen; `tests/core/cell_union.pli`
pins the offset-0 overlap and `tests/core/bad_secondary.pli` pins the negative.
`SECONDARY` stays unsupported and `GRAMMAR-COVERAGE.md` records that limitation.

**Rejected.** *Implement `SECONDARY` as an alias for something.* IBM gives it no
data-attribute meaning, so any mapping would invent semantics.

---

## ADR-345 — `FIXED` accepts optional precision and scale

**Context.** Rule (123) and IBM Appendix 1 define `FIXED(x[,p[,q]])`. The
compiler only accepted one argument and always returned `FIXED BINARY(31,0)`.
IBM derives the result's base and mode from `x`, with `p` the total digits and
`q` the scale (`q` defaults to zero and must be nonnegative). The compiler's
`Type` records a fixed base but not a `FLOAT` base.

**Decision.** Accept one to three arguments:
1. The one-argument form is unchanged: a character or numeric value returns
   `FIXED BINARY(31,0)`, and a complex value keeps its complex mode with both
   parts truncated. This preserves existing programs while B11 tracks IBM's
   `(15,0)`/`(5,0)` default.
2. With `p`, both `p` and `q` must be integer constants. `p` is 1..63 for a
   binary result and 1..31 for a decimal result; `q` is 0..62 for binary and
   0..18 or 0..38 for decimal, using the same storage limits as ADR-343.
3. The result keeps the base of a fixed source: `FIXED BIN` gives
   `FIXED BIN(p,q)` and `FIXED DEC` gives `FIXED DEC(p,q)`. A `FLOAT` source
   is read as `FLOAT DECIMAL`, matching ADR-343, so it gives a decimal result;
   a character source has no base and gives binary. Numeric sources lower
   through `convert()` so a float is scaled before it is truncated; a
   character source with `q = 0` reuses the integer-text scan and then
   rescales.
4. A character source with `q > 0`, a complex value with `p`/`q`, and any
   `BIT` source are diagnosed with rule (123) instead of returning a silently
   wrong value.

**Consequences.** `tests/builtins/fixed_precision.pli` covers float, decimal,
binary, and character sources plus decimal round-half-away rescaling;
`tests/builtins/bad_fixed_precision.pli` pins arity, precision/scale, source,
and character-fraction diagnostics. `FIXED`'s one-argument default and the
fractional character scan remain B11 tails, as does tracking `FLOAT`'s base.

**Rejected.** *Change the one-argument result to IBM's default now.* It would
silently change an existing built-in's type and its call sites. *Pick a float
base from its precision.* Binary and decimal precisions overlap; B11 needs a
real `Type` field. *Let character `q > 0` reuse the integer scan.* It would
turn `FIXED('1.5', 5, 2)` into `1.00` rather than the correct fractional
value.

## ADR-346 — Fractional character text for fixed-point targets

**Context.** ADR-345 added `FIXED(x[,p[,q]])` but rejected a character source
with `q > 0` because `FIXED(char)` only scanned an integer. The same
integer-only scan also made `FIXED('1.5')` return `1` and
`FIXEDDEC('1.5',5,0)` lose the fraction before the target scale could be
applied. A character source is decimal text, so the conversion needs its
decimal point and fractional digits, not a pre-truncated integer.

**Decision.** Parse character text into significant digits plus a fraction
count, then rescale once into the target type:
1. Both lowerings accept leading blanks/tabs, one optional sign, digits, and
   at most one decimal point. They keep up to 38 significant digits and up
   to 76 fractional digits in a 256-bit intermediate. `*ok` is zero when the
   text has no digits, exceeds those limits, or contains exponent text.
2. A decimal target computes `round-half-away(all * 10^q / 10^f)`; a binary
   target computes `trunc(all * 2^q / 10^f)`. The result then takes the
   normal declared-precision SIZE trap and is truncated to the storage slot.
3. The path serves `FIXED`, `FIXEDBIN`, `FIXEDDEC`, `BINARY`, and `DECIMAL`
   with a character source, including the one-argument `FIXED` form and
   `q = 0`. `FLOAT(char)` keeps the old integer-only scan.
4. The runtime parser returns the signed digits as two i64 halves because the
   ABI does not pass i128 by value; the inline lowering returns i256 directly
   and makes no `pli_*` call.
5. Exponent text such as `'1e3'` raises CONVERSION rather than returning the
   integer prefix as a silently wrong value.

**Consequences.** `tests/builtins/fixed_precision.pli` covers fractional
character text for both bases, signed decimal rounding, binary truncation,
the wide i128 path, and `BINARY`/`DECIMAL`; `tests/core/on_conversion.pli`
pins the exponent rejection; `tests/ir/w4_scalar_rt.check` pins the new
runtime symbol. Exponent parsing and `FLOAT(char)` fractional text remain
B11 tails.

**Rejected.** *Keep the integer scan and only accept `q = 0`.* It still turns
`FIXEDDEC('12.9',5,0)` into `12` instead of rounding to `13`. *Parse directly
into an i64.* A wide decimal target needs more than 64 bits. *Parse exponent
text now.* It makes a larger parser and scale-normalisation change; rejecting
it is honest until that slice lands.

## ADR-347 — Fractional character text for FLOAT

**Context.** ADR-346 gave FIXED, FIXEDBIN, FIXEDDEC, BINARY and DECIMAL a
fractional character parser but left `FLOAT(char)` on the older integer-only
scan. That scan was a silent wrong answer: `FLOAT('1.5')` returned `1` and
`FLOAT('1e3')` returned `1`, both without a condition, so a program ran with a
value the language forbids. The fixed conversions had already proved the
parser; FLOAT only needed a different final scale.

**Decision.** `FLOAT(char)` reuses the ADR-346 parse (signed significant
digits and a fraction count, CONVERSION on no digits, overflow, or exponent
text), then computes `digits / 10^frac` in double. The signed digits are
converted from the 256-bit intermediate directly, so a long significand is not
truncated through an i64 first.
1. Both lowerings share the parse through `emitCharParts`: the runtime path
   calls `pli_fixed_char_parts`, the inline path uses
   `emitFixedCharPartsLLVM`.
2. The one-argument form and the precision override (`FLOAT(x,p)`) both take
   this path; only the result type differs.
3. The old integer-only `emitFixedOfCharLLVM` and the `pli_fixed_of_char`
   runtime entry are removed, so no future caller can fall back to the
   truncating scan.
4. Exponent text still raises CONVERSION, now for both fixed and FLOAT
   character sources; exponent parsing remains a B11 tail.
5. Each double conversion rounds once, so the result is within a few ulps of
   a correctly rounded decimal parse. FLOAT is a double, so that is inside its
   precision.

**Consequences.** `tests/builtins/float_char.pli` covers signs, leading
blanks, `.5`, `5.`, and short fractions; `tests/core/on_conversion.pli` pins
exponent rejection; `tests/ir/w4_scalar_llvm.pli` and
`tests/ir/w4_scalar_rt.pli` exercise FLOAT(char) in both lowerings.

**Rejected.** *Call `strtod` in the runtime and keep the inline parser.* The
two lowerings could round differently, and `strtod` starts parsing exponent
text that the shared parser rejects. *Count the fraction by scaling the double
in a loop.* It adds error without changing the result class; the exact i256
power divided once is easier to reason about. *Keep the legacy scan for
compatibility.* It is the silent wrong answer this ADR removes.

---

## ADR-348 — Calendar time routes through the `rt_plat` seam

**Context.** ADR-222 split the runtime into a portable blob (`pli_runtime.bc`)
plus a swappable platform TU (`pli_rtplat.bc`, selected with `--rt-platform`),
and declared `time()` a direct call ("branch-free standard C, no seam needed").
That left one host call outside the seam: `rt_string.c` calls `time(NULL)` for
the `DATE`/`TIME`/`DATETIME` builtins. A custom platform (freestanding target,
alternate libc, wasm without `time()`, ...) that implements the documented
`pli_plat_*` surface still has to provide a raw `time()` symbol that is not in
the contract, which widens the porting surface beyond the seam.

**Decision.** Add a calendar-time seam entry `time_t pli_plat_time(time_t *t)`
to `runtime/pli_rt_plat.h`, implement it against host `time()` in
`runtime/rt_plat_default.c` (POSIX and Win32 both expose `time()` in
`<time.h>`, so the default body is branch-free), and route `DATE`/`TIME`/
`DATETIME` in `runtime/rt_string.c` through it. The custom platform must now
provide `pli_plat_time`; `time()` itself no longer appears in portable code.
`pli_plat_localtime` (local conversion) stays the companion seam entry it was
already.

**Consequences.** A custom `--rt-platform` TU implements 33 documented symbols
instead of 32, and `checkPlatformSeamComplete` diagnoses `pli_plat_time` by
name when it is missing. Default behavior is unchanged: the full suite,
including `tests/builtins/datetime.pli` and `tests/driver/rt_platform.sh`,
stays green. `time()` remains directly callable by a custom platform's own
code; it is only removed from the portable blob.

**Rejected.** Keep `time()` direct (ADR-222's original position): saves one
seam entry but leaves a non-contract host call in portable code, contradicting
the split-runtime goal of a single, named substitution point. Move calendar
time into `pli_plat_localtime` (make it return `time_t` too): mixes acquisition
and conversion, and callers that only need local `struct tm` would pay for a
clock read they do not use; keep them separate.

---

## ADR-349 — The link path is embedded-only: one binary, one runtime source

**Context.** ADR-227 embedded the link sysroot but kept two other sources
(resolved first): an exe-relative `musl/`/`mingw/`/`sdk/` directory next to
the binary, and a host recipe that probed `/usr/lib*`, the Xcode SDK
(`findMacOSSdk`, ADR-280) or the MSVC `LIB` directories. Release archives
still had to ship nothing, so the fallbacks only ever hid a broken build on
the developer's own machine, and a user link could silently depend on a host
CRT that a release host may not have. The driver also carried options that
contradict the single-binary goal: `--runtime`/`--no-bitcode-runtime`
(external full runtime archive), `--linker`/`-fuse-ld` (in-process lld is the
only linker, ADR-225), `-shared`/`-static-pie` (need dynamic linking), PGO
(`--fprofile-generate`/`--fprofile-use`, external `clang_rt.profile`) and
`-fsanitize=address` (external `libclang_rt.asan` plus a dynamic C runtime,
ADR-341), along with the `$PLI_SYSROOT` and `$PLI_TOOLCHAIN_PREFIX`
redirects.

**Decision.** The embedded sysroot is the only link input. The driver
materializes it, links in-process, and fails with a clear diagnostic when the
set embedded for the build arch is empty or incomplete — there is no
exe-relative override, no host-recipe probe and no environment redirect.
`--runtime`, `--no-bitcode-runtime`, `--linker`, `-shared`, `-static-pie`,
`--fprofile-generate`, `--fprofile-use` and `-fsanitize=address` are removed
from the driver and the help text; `-static` stays (the musl recipe already
links statically). The embedded runtime bitcode is merged into the MAIN unit
by IRGen, so `emitRuntimeObject`, `linkEmbeddedLibPLI` and the now-callerless
`parseEmbeddedRuntime` are deleted; `--rt-platform` and its
`loadPlatformModule` path remain. `$PLI_SYSROOT` and
`$PLI_TOOLCHAIN_PREFIX` are no longer read.

**Consequences.** A release is one self-contained binary per OS; compiling
and linking user programs needs no Xcode, MSVC, build-essential, compiler-rt
or installed LLVM. A build host whose arch-native sysroot directory is not
populated now fails user links instead of borrowing the host CRT, so the
release job must populate `platform/<os>-<abi>/<arch>/` first. Users of
`-shared`, PGO or ASan lose those opt-ins; `tests/driver/storage_asan.sh`,
`tasking_tsan.sh`, `emitted_asan.sh`, `pgo.sh`, `sanitizer_common.inc` and
`macho_sdk_retry.sh` are deleted with the mechanisms they exercised
(`lifetime_asan.sh` stays: it tests the ADR-246 lifetime markers, not the
removed flag, and B0 in `DEFERRED-WORK.md` reopens for the lost runtime-source
coverage). Default codegen is unchanged — the
link line keeps the target recipe flags (`-dead_strip` on MachO,
`--gc-sections` on ELF) — so benchmark baselines still apply.

**Rejected.** *Keep the exe-relative override for development.* It is the
exact path that lets a broken embedded set pass local testing; populate the
platform directory instead. *Keep the host recipe as a last resort.* It
reintroduces the external dependency this ADR removes and makes link success
host-dependent. *Keep `--no-bitcode-runtime` for sanitizer builds.* It
contradicts embedded-runtime-only and existed only to feed a second runtime
copy, which the removed sanitizer options no longer need.

---

## ADR-350 — ON establishment is scoped to its block activation

**Context.** Rules (91)–(94) establish an ON unit for the activation of the
block that executed the ON statement. IBM SC26-3114 §14.2.1.2 says a repeated
ON for the same condition in one activation logically nullifies the earlier
unit; units stack only when a dynamic descendant establishes one, and a
REVERT is ignored unless the same block activation armed the unit. An ON unit
is itself an activation, so a unit armed inside it ends when it returns. The
runtime instead kept one flat stack: every ON pushed, REVERT popped the
topmost entry for the key wherever it came from, and a unit armed inside an
ON-unit stayed established. Three defects followed: a loop re-arming one
condition overflowed the 64-entry stack; a REVERT in a procedure that armed
nothing popped the caller's unit; and `ON ERROR ON ZERODIVIDE ...` left the
ZERODIVIDE unit alive after its ERROR unit returned.

**Decision.** ON and REVERT carry the depth saved at the current activation's
entry. `pli_on_establish(key, id, fn, ctx, base)` removes a same-key entry at
or above `base` before pushing, so a repeat replaces rather than stacks;
`pli_on_revert(key, base)` removes the topmost same-key entry only when it is
at or above `base`, and is otherwise a no-op. IRGen saves that base at
procedure entry when the body contains an ON or a REVERT, at each BEGIN whose
body does likewise, and at ON-unit entry for the unit body. Procedure and
BEGIN exits keep restoring by depth; an ON-unit exit restores its entry depth
on every path (normal return and bare RETURN). `ON ... SYSTEM` is a real push
and now gets the same block scope it always needed.

**Consequences.** One activation holds at most one unit per condition, so 200
re-arms in one block leave one entry; a foreign REVERT leaves the caller's
unit; a direct nested ON unit dies with its unit. `tests/hardening/
on_activation.pli` gates all three. Three tests pinned the flat-stack model
and change as conformance changes under this ADR: `on_nested.pli` now re-
exposes the procedure's ZERODIVIDE unit after the direct nested unit ends,
`on_stringrange.pli` exposes its outer unit by leaving a BEGIN block instead of
REVERT-ing a same-activation duplicate, and `condition_edge.pli` drops a
SIGNAL that would take the system action. SIGNAL dispatch and the trap paths
are untouched; blocks and procedures with no ON/REVERT still pay no depth
save.

**Rejected.** *Remove every entry for the key on REVERT.* It pops an enclosing
activation's unit, the defect this ADR fixes. *Keep the flat stack and always
push.* It overflows at 64 arms and contradicts "logically nullified". *Scope
only at procedure and BEGIN exits.* A direct `ON ... ON ...` unit would still
leak, because the inner statement is not a BEGIN block.

---

## ADR-351 — Array-element call actuals pass by reference

**Context.** PL/I passes an argument by reference unless the entry is declared
by value, so a reference to a parameter is a reference to the argument: after
`CALL setv(a(1), 5)`, `a(1)` must hold 5. `argAddr` treated only a whole
`VarRef` (and a same-layout member leaf) as directly addressable. A subscripted
actual took the per-site dummy path: its value was copied into a temporary,
the callee wrote the temporary, and the caller's element never changed. The
defect was silent — the program compiled and produced the wrong array.

**Decision.** A subscripted actual of a fixed array whose element type equals
the dummy's exactly passes the element's own address, computed with the same
`arrayElementAddr` path a normal subscript read uses, including constant and
computed indexes and multiple axes. The direct path is refused when the
element needs layout conversion (a different type, length, precision or
VARYING mode), a packed member, a locator-qualified array, a `DEFINED` overlay,
a CONTROLLED variable, or a runtime-extent array; those keep the per-site
dummy and its conversion or copy. Whole variables and member leaves keep their
existing direct paths, so the common call gains no work.

**Consequences.** Synchronous and asynchronous calls share `argAddr`, so both
now write through an element actual; an async call still requires the caller
to WAIT before the frame dies, as before. `tests/core/arg_element_ref.pli`
covers numeric constant and computed subscripts, a multi-axis element, CHAR and
VARYING CHAR elements, and an asynchronous call; `tests/ir/arg_element_ref.pli`
pins in `-emit-llvm` that the element and a whole variable reach the call as
their own addresses, with no dummy copy. `DEFINED`, dynamic, CONTROLLED and
packed elements are unchanged by construction.

**Rejected.** *Pass every subscript by reference regardless of layout.* A
converted or checked dummy needs storage the callee's writes must not write
back through, and packed members cannot be addressed as their load type.
*Copy the element back after the call.* It fixes the observed value but still
gives the callee a different object, so two parameters that alias one element
disagree inside the call — the property the language actually specifies.

## ADR-352 — Async copied actuals live in the task context

**Context.** An asynchronous `CALL` (rule 79) returns before the task runs, so
the mapped arguments must outlive the caller's current statement. A whole
variable is passed by reference and the caller must WAIT before its frame dies
(C28), so sharing that storage is intended. An actual that needs a dummy — an
expression, a literal, a converted scalar, an adjustable-character temporary, a
`VARYING` wrapper — is copied into a per-site entry-block alloca. Every spawn
from one call site reused that one alloca, so three tasks started from
`CALL w(i + 0) EVENT(e(i))` in a loop all read the last value (`0 0 3`). The
spawn also ended the dummy's lifetime while the task was still reading it.

**Decision.** `argAddr` reports the type of every dummy it creates. `emitAsyncCall`
threads those types into `emitAsyncSpawn`; for each copied actual the heap
context stores the dummy's bytes inline instead of a pointer into the caller's
frame, and the caller memcpys the live dummy into the context at spawn time.
The per-site wrapper rebuilds a dummy on the task's own stack, copies the bytes
from the context, and passes that address to the callee. Arguments already
addressable in the caller's frame — whole variables, same-layout member leaves,
the fixed-array elements of ADR-351, the sret buffer, static links and hidden
extents — keep the pointer/value form. The caller-frame dummies are dead once
the context is filled, so the spawn ends their lifetime rather than dropping the
markers.

**Consequences.** Each task sees the values it was called with, and callee
writes to a copied dummy stay inside that task, exactly as on the synchronous
copy path. Whole variables and elements still gain no copy or allocation, and
the context remains a single heap allocation per spawn. Gates:
`tests/core/task_arg_dummy.pli` (three tasks from one site copy a numeric
expression, a `SUBSTR` character expression and a second numeric expression)
and the `tests/driver/task_arg_dummy.sh` matrix under fiber/os with one and four
workers.

**Rejected.** *Allocate one heap dummy per argument and store its pointer.* It
adds an allocation per copied actual and an indirection the wrapper does not
need; the inline field keeps the context a single block. *Keep the shared alloca
and require a WAIT before the next spawn.* That serialises the tasks and defeats
the point of `CALL ... EVENT`. *Copy at callee entry.* The callee cannot tell a
dummy from a genuine by-reference argument, so it cannot reconstruct the value.

## ADR-353 — FILE slots are process-wide, keyed by the variable's symbol

**Context.** A FILE variable owns no runtime storage: its compile-time slot is
its identity in the process-global `rt_pli_files` table (rules (39),(100)-(105)).
`Sema::nextFileSlot_` restarted at 0 for every translation unit, so separately
compiled units reused slot 0. In the probe, MAIN opened and wrote its own file,
the library opened, wrote and closed its own file, and MAIN's next `PUT` hit the
library's now-closed slot and aborted with "PUT to a file that is not open".

**Decision.** IRGen emits one marker global per FILE variable and uses its
address as the file's identity. An `EXTERNAL` FILE emits a common marker, so
the linker gives every unit the same address; a unit-private FILE emits an
internal marker, so same-named private files stay distinct. The runtime
`pli_file_slot` maps a marker address to one process-wide slot on first use
(initialised once, guarded by the platform mutex) and caches the mapping. Every
file statement resolves its slot through that call, and a file condition's key
becomes `base - runtime slot` computed at run time, so `ON UNDEFINEDFILE(f)` /
`ON ENDFILE(f)` match the key the runtime raises.

**Consequences.** Units can no longer collide, while `EXTERNAL` FILEs still
share. The 16-slot table is now one budget for the whole linked program instead
of 16 per unit; exceeding it raises `ERROR` ("too many FILE constants") rather
than silently misusing a slot. The lookup is a short linear scan per file
statement over the distinct files in the program, negligible beside the I/O it
guards. Gate: `tests/multimodule/mm_file_slots.pli` with its `_lib` companion
(the library opens, writes and closes its own file while MAIN keeps its file
open, and MAIN writes and reads back both records).

**Rejected.** *Per-unit compile-time ranges.* Separate compilation cannot know
which range another unit took, and a fixed linker script for slots would be a
new build requirement. *Key the registry by file name.* Two private FILE
variables with the same name in different scopes are different files, and an
`EXTERNAL` name needs its own sharing rule; the marker address already carries
exactly the right identity.

## ADR-354 — A labelled END marks its group's exit

**Context.** Rule (7) gives the end-clause a `[labellist]` before `END`. The
parser collected a statement prefix and then tried to parse `END` as the start
of a statement, so `nxt: end;` was rejected as an assignment. The label must
name the point *after* the group: a branch to it leaves an iterative DO without
running that iteration's step or test blocks, and leaves a BEGIN or SELECT at
its end.

**Decision.** The parser recognises a labellist before `END`, stores it in the
`EndInfo` end clause, and the closing group's parser places a labelled null
statement after the group in the enclosing body. A named `END` still closes
every block up to that name; the labels survive the multiple-closure
propagation and land only after the final group. SELECT carries the labels out
of a WHEN/OTHERWISE body to the exit after its IF chain, and a labelled END at
a procedure end appends the null to the procedure body (the branch then returns
through the normal epilogue). Codegen is unchanged: the label is an ordinary
statement label on a null, so `GO TO` branches past the group.

**Consequences.** `nxt: end;` works for DO, BEGIN and SELECT groups. A label
array on an END clause is diagnosed as unimplemented with rule (7), never
silently dropped, and an unknown label still cites rule (77). Gate:
`tests/core/end_label.pli` (loop exit and multiple closure through a named
`END`).

**Rejected.** *Map the label to the loop's exit block inside codegen.* Every
group emitter would have to publish an exit block, and BEGIN/SELECT have none;
the null placement works for all three. *Attach the labels to the last
statement of the group body.* An iterative DO then runs its step and test after
the branch and can re-enter the loop, which is not what the END label means.

## ADR-355 — Factored FILE declarations and FILE value diagnostics

**Context.** `DECLARE (a, b) FILE;` parses the attribute tail once and clones
the per-name fields, but the clone omitted the parser-only `fileAttr` and
`nonprint` flags. Both names became non-file variables, so `OPEN FILE(a)`
rejected them with rule (105). Separately, a FILE name in a value position had
a void type and compiled, so `f = 1` silently produced no meaningful code.

**Decision.** The factored clone copies `fileAttr` and `nonprint`, exactly like
the other per-name flags. A FILE variable reference in a value position is
diagnosed with rule (39): a FILE variable is a designator for `OPEN`, `CLOSE`
and `FILE(f)`, not a data value.

**Consequences.** Every name in a factored declaration opens, writes and reads
as its own file, and a scalar use is rejected instead of compiling. Gates:
`tests/core/factor_file.pli` and the negative `tests/core/bad_factor_file.pli`.

**Rejected.** *Give FILE a real data type.* It owns no runtime storage and has
no value; a type would invite arithmetic and assignment the language does not
provide. *Detect the factored case in sema.* The flags live only in the parse
item and are gone before sema; copying them at the clone is the narrow fix.

## ADR-356 — A recycled task fiber clears the CONTROLLED lookup cache

**Context.** The CONTROLLED table is per task. `ctlFind` keeps `ctl_last`, a
one-entry cache pointing at the last `CtlVar`. `rt_fiber_prepare` reset the
table count to zero for a new task but left the cache pointer, and `ctlFind`
trusted it before reading the count. A new task whose first lookup used the
same deterministic key as the previous task's last lookup reused the old
generation stack; a task with two CONTROLLED variables then failed on a
recycled fiber with `FREE of empty CONTROLLED stack` or SIGSEGV.

**Decision.** The fiber reset clears `ctl_last` together with `ctl_count`, and
`ctlFind` trusts the cache only while the table is non-empty. The table buffer
itself stays allocated for reuse.

**Consequences.** Two or more CONTROLLED variables start from their entry
generations on a recycled fiber. The reset adds one store and the hot lookup
one count check. Gate: `tests/hardening/task_ctl_reuse_multi.pli` (five rounds,
four tasks, two CONTROLLED variables, fiber/os with one and four workers).

**Rejected.** *Make the key comparison sufficient.* The stale entry has the
same key as the new task's variable; only the count tells the two activations
apart. *Free the whole table on reset.* It would turn reuse into an allocation
per task and still leave the pointer dangling until cleared.

## ADR-357 — The ON-unit stack grows on the heap

**Context.** A task's ON-unit stack was a fixed `pli_on_frame[64]` inside the
per-task state block. Nesting has no language limit, so 200 recursive
activations that each arm `ON ERROR` is a legal program; it aborted at 64
entries with "ON ERROR stack overflow", and the message named ERROR whatever
condition key actually overflowed.

**Decision.** The stack is a heap array with an initial capacity of 16, doubled
when a push fills it and halved when a pop drops the depth to a quarter of the
capacity. Procedure, BEGIN and GO TO exits continue to reset the depth the way
they did; the array itself stays with the recycled fiber for reuse. An
allocation failure aborts with a message that includes the condition key.

**Consequences.** Nesting is limited only by memory, and a deep unwind returns
the capacity instead of pinning it. Shallow programs (capacity 16) pay no
growth, and each push/pop adds at most one capacity check. Gate:
`tests/hardening/on_deep_recursion.pli` (200 activations, capture context read
by the innermost unit); `on_rearm_loop.pli` and the fixed-condition tests stay
green.

**Rejected.** *Raise the fixed array to, say, 1024.* It replaces one arbitrary
limit with another and still spends the array in every task's state block.
*Allocate on every push.* It turns a cheap push into an allocator call and
loses the contiguous scan the whole stack relies on. *Never shrink.* A single
deep recursion would pin the largest frame for the life of the fiber.

---

## ADR-358 — Sanitizer coverage is a test-only harness

**Context.** ADR-349 removed `--no-bitcode-runtime` and the external runtime
path, and with them the drivers that rebuilt the runtime from source under
ASan/UBSan/TSan (`storage_asan.sh`, `tasking_tsan.sh`,
`sanitizer_common.inc`). The embedded runtime is uninstrumented, and
`-fsanitize=address` at link time only adds the sanitizer runtime: clang does
not add checks to IR input, and the ASan/TSan passes instrument only functions
marked `sanitize_address` / `sanitize_thread` (ADR-341). B0 therefore
reopened.

**Decision.** Sanitizer coverage stays out of the driver and lives in test
drivers. `-emit-llvm` stops before the embedded runtime merge, so the program
IR is still a separate unit. `tests/driver/sanitizer_common.inc` builds the
runtime TUs from source with the sanitizer, rewrites the program IR's attribute
groups to add the matching sanitizer attribute, compiles that IR with the
compiler's own clang, and links the program against the instrumented runtime.
`storage_asan.sh` runs the storage and overlay programs under ASan+UBSan, and
`tasking_tsan.sh` runs the tasking programs under TSan in both the fiber and
OS models. Both skip when the toolchain has no sanitizer runtime, print
`SANITIZER: ...`, and are counted by `run_tests.py`; the runner gives them a
240s floor because they rebuild the runtime. `lifetime_asan.sh` stays as the
ADR-246 lifetime-marker smoke test.

**Consequences.** B0's matrix is measured again without a driver opt-in or a
second runtime source in the shipped binary. The runtime TUs are listed in
`SAN_RT_SRCS` and must stay in sync with `RT_PORTABLE_SRCS` /
`RT_PLATFORM_SRCS` in `CMakeLists.txt`. UBSan covers the runtime source, where
the storage and overlay code lives; the program IR is marked for ASan/TSan
only, because UBSan checks are emitted by clang's front end and cannot be
applied to existing IR. The tasking drivers run both models against a runtime
built from source at `-O1`, not against the optimized merged blob.

**Rejected.** *Restore `--no-bitcode-runtime`.* It contradicts ADR-349 and only
serves a second runtime copy. *Link `-fsanitize=...` without marking the IR.*
Clang only links the runtime; the program stays uninstrumented. *Instrument the
merged `--keep-ll` module.* It mixes the optimized embedded runtime with the
test build and instruments functions the compiler would not mark; a source
build keeps the sanitizer view identical to the old harness.

---

## ADR-359 — Mixed-return ENTRYs return through a per-entry buffer

**Context.** ADR-026 and ADR-075 gave every multi-entry procedure one shared
implementation with one result type. A void primary could coexist with valued
ENTRYs only while the primary never issued a bare `RETURN`, and valued ENTRYs
had to agree on the type, so a fixed-valued primary beside a character-valued
ENTRY (or a structure-valued primary beside a scalar ENTRY) was diagnosed.
The shared impl also could not carry a hidden result buffer for a character or
structure result, so those signatures were rejected with rule (56).

**Decision.** The shared `.impl` function now always returns `void` and takes
a trailing `ptr` result buffer. Every thunk owns the ABI of its own entry: a
scalar-valued thunk allocates a buffer of the entry's result type, passes it to
the impl, loads the value and returns it; a character- or structure-valued
thunk takes the usual hidden result pointer and passes that pointer straight
through; a void thunk passes null. The impl tracks the active segment's result
type (`curRetTy_`), and `RETURN(value)` stores the converted value into the
buffer (scalar store, character copy, or structure memcpy). A valued segment
that falls off its end zeroes the buffer before its return pad so a thunk never
loads uninitialised storage. Sema checks each `RETURN` against its own segment:
a bare `RETURN` is valid in a void segment even when another segment returns a
value, and `RETURN(value)` is valid in a valued segment even when another is
void. The old `commonRetTy` field is removed.

**Consequences.** `entry.pli` and the void-primary case in `entry_mixed.pli`
stay green; `entry_mixed.pli` now also issues a bare `RETURN` in its void
primary. `entry_mixed_types.pli` covers a structure-valued primary with a
character-valued and a fixed-valued ENTRY plus a void ENTRY, and a
character-valued primary with a fixed-valued ENTRY. `entry_mixed_widths.pli`
replaces the obsolete `bad_entry_type.pli`, covering a `FIXED BIN(63)` primary
with a `FIXED BIN(15)` ENTRY. `bad_entry_ret.pli` now pins a bare `RETURN` in a
valued primary, and `bad_entry_void_value.pli` pins `RETURN(value)` in a void
ENTRY. The memory-effect metadata for the impl and thunks widens a
`none`/`argmem-read` verdict to `argmem-readwrite`, and drops a global-read
verdict, because the result buffer is now written.

**Rejected.** A tagged union result (every thunk would decode a tag and the
ABI would still need per-entry copies); keeping the common-type fast path when
the types happen to agree (two ABIs for one mechanism, and the void-primary
bare-`RETURN` gap would remain). C structure returns stay open in B9.

---

## ADR-360 — In-memory link: zero named temporary files

**Context.** ADR-225 and ADR-227 made compile and link fully in-process with an
embedded link sysroot, but the driver still wrote two kinds of named temp files
to the OS temp dir before calling lld: each PL/I unit's relocatable object (or
LTO bitcode) via `raw_fd_ostream` to `<tmp>/<base>-<n>-%%%%%%.o`, and the whole
materialized embedded sysroot (CRT, libc, builtins, `.tbd` stubs) to
`<tmp>/pli-sysroot-XXXXXX`. Both were removed after the link, but they briefly
lived on disk as named, guessable paths.

**Decision.** Feed lld's object and sysroot data through anonymous file
descriptors so there are zero named files and zero bytes persisted to disk; the
only real file produced is the final executable (`-o`).

- New module `src/memfd.{h,cpp}` turns a byte blob into an openable path with no
  named file: `memfd_create` + `/proc/self/fd/N` on Linux, `mkstemp` + immediate
  `unlink` + `/dev/fd/N` on macOS. Windows/COFF has no `/dev/fd` equivalent, so
  `createMemBlob` returns "" there and the caller falls back to disk
  materialization (documented follow-up).
- Objects compile into an in-memory `raw_svector_ostream` buffer (both
  `emitObject` and `emitLTOObject` accept `raw_pwrite_stream`), then
  `createMemBlob` hands lld the mem path; `-c` still writes a real `.o` file.
- The embedded sysroot gains `materializeEmbeddedSysrootMem`, mapping each
  embedded blob's logical path to a mem path. The link step resolves the sysroot
  once (mem preferred, disk fallback) and passes every vendored artifact
  (objects, archives, `.tbd` stubs) as an explicit mem-path argument, dropping
  the vendored `-L`/`-syslibroot` directory flags. Only user/discovered `-L`
  dirs stay. lld-internal `--flto` temps (`lld::openLTOOutputFile`) are not
  controllable through the shipped public API and remain out of scope.
- Cleanup closes the mem fds (`closeMemBlob` / `cleanupMaterializedSysrootMem`)
  instead of `fs::remove`; all success and failure paths are symmetric.

**Consequences.** No named temp object or sysroot file is ever created on disk
for the link path; the `-v` transcript reports `using embedded link sysroot
(<name>, in-memory)`. `tests/driver/vendor_sysroot.sh`'s regex
`embedded link sysroot.*(sdk|mingw|musl)` still matches. `-c`, `-emit-llvm`,
`--keep-ll`, `--print-hir` keep writing their real requested artifacts (they are
not temps). Windows/MinGW keeps the disk sysroot behind the same seam.

**Rejected.** Keeping `createUniqueFile` temp objects plus `fs::remove` (the
status quo — named files on disk, the very thing this removes). A symlink-only
`-syslibroot` dir fallback for MachO if `.tbd` stubs are rejected as direct
inputs (zero data bytes, but still a named dir — documented fallback only).

**Known limits.** lld-internal `--flto` temp outputs remain on disk (uncontrollable
via the shipped `lld/Common` API); Windows/MinGW in-memory link is a follow-up;
no TR 25.084 syntax rule is touched (driver/codegen plumbing only), so no
GRAMMAR-COVERAGE row.

## ADR-361 — FIXED division keeps the RULES(IBM) precision and scale

**Context.** Rule (121) makes `/` a FIXED operation when both operands are
FIXED, but the front end only kept that type when both scales were 0; every
other FIXED/FIXED pair (and both scales were 0 in the common case) fell back to
FLOAT, and the integer pair was then divided by `sdiv`. The result was a silent
wrong answer: `1/3` printed `0`, `7/2` assigned to FLOAT was `3`, and
`DECIMAL(10,2)/DECIMAL(10,2)` lost its fraction. IBM's RULES(IBM) division
(Table 4 of the language reference) instead uses the implementation maximum
precision N (31 decimal digits / 63 binary bits) and the scale
`q = N - p1 + q1 - q2`. This was the remaining B11 exact-decimal tail.

**Decision.** A same-base FIXED/FIXED `/` is typed by `divResultType`: the
result is `FIXED DECIMAL(31,q)` or `FIXED BINARY(63,q)`, with a negative `q`
clamped to 0 (the quotient's integer part is wider than the raw quotient). The
lowering divides the raw integers exactly: `A_raw * base^(N - p1)` (multiplied
in i128 for DECIMAL, i64 for BINARY, where it always fits) over `B_raw` with
`sdiv`, which truncates toward zero as rule (121) requires. A negative `q`
scales the raw quotient up into the scale-0 result; DECIMAL raises
`FIXEDOVERFLOW` past 31 digits (ADR-334) and BINARY takes the SIZE path when it
leaves BIN(63). ZERODIVIDE keeps its branch-before-`sdiv` guard and resume-with-0
contract. Operands keep their own scales during lowering: rescaling them to the
result scale first would round away the digits the division exists to produce.
The existing Convert fast paths are extended, not replaced: a scale-0 FIXED
target still uses integer `sdiv`, and a FLOAT target divides the operands in
FLOAT when `q >= 0`, because converting the exact quotient back through a
non-dyadic `10^q` loses an ulp (`7/2` would not compare equal to `3.5`). Mixed-
base FIXED division stays on the old path and is recorded as the B11 tail.

**Consequences.** `tests/core/fixed_division.pli` pins the 21- and 26-digit
thirds, `7/2` in FLOAT and in a scale-0 target, negative truncation, an exact
decimal quotient, BIN(63,32) division, the negative-scale DECIMAL and BINARY
cases, `FIXEDOVERFLOW`, and ZERODIVIDE. `tests/core/expected/arith.out` now
records `7/2 into FLOAT = 3.5` (was `3`). `mod_index.pli` used
`declare i, s fixed bin(31);`, which gives `i` the default DECIMAL (the
parenthesised `(i, s)` form is the factored declaration), so its MOD identity
was silently relying on the truncated division; the declaration is now the
factored form. `GC` (16)/(17) and (115)-(122) cite this ADR.

**Rejected.** Keep converting `/` to FLOAT (rule (121) says FIXED, and the
fraction is then approximate at six digits). Introduce a correctly-rounded
DECIMAL-to-FLOAT conversion for the exact quotient (a dtoa-sized change; the
FLOAT fast path already gives the right value at the direct assignment, and the
general converter remains the D1 tail). Truncate every FIXED/FIXED division to
an integer (the old behaviour, and the source of the wrong answers).

---

## ADR-362 — Mixed-base FIXED division converts DECIMAL to BINARY

**Context.** ADR-361 gave same-base FIXED division its RULES(IBM) precision and
scale. A mixed pair (`BIN(31,0) / DEC(5,0)`) stayed on the old path: two scale-0
operands were divided with `sdiv` (`f = 7 / b` printed `3` instead of `3.5`),
and any scaled pair widened to FLOAT. IBM's rule is explicit: "If the bases of
the two operands differ, the decimal operand is converted to its binary
equivalent," so mixed FIXED division is a binary operation and its scale formula
uses the converted operand's precision and scale. This was the last B11 division
tail.

**Decision.** `divResultType` treats every FIXED/FIXED division as fixed:
same-base DECIMAL keeps `DECIMAL(31,q)`; every other pair is `BINARY(63,q)`. For
a mixed pair each DECIMAL operand is viewed as `BIN(decToBinDigits(p),
min(62, decToBinScale(q)))` (IBM Appendix 1: 3.32 = 83/25 bits per digit, plus
one integer bit), and the dividend view supplies `p1`/`q1` in the scale formula
`q = 63 - p1 + q1 - q2`. The lowering converts the DECIMAL operand through the
existing cross-base `convert` (exact wide rescaling, ADR-289), then divides the
converted raw integers exactly as ADR-361 does. A value outside the converted
binary precision raises SIZE (a DECIMAL(31) magnitude can exceed 63 bits); the
binary scale is capped at `M-1 = 62` because that is the widest representable
scale. ZERODIVIDE and the FIXEDOVERFLOW/SIZE resume rules are unchanged. The
FLOAT-target fast path stays same-base only: a binary fixed quotient converts to
FLOAT through an exact power-of-two scale, so it needs no double-division path.

**Consequences.** `fixed_division.pli` adds mixed `7/2`, `7.0/7`, negative, and
scaled `14.00/7`, `10.00/7`, `/10.00` cases. `mod_index.pli` now writes
`trunc(i / 3)` in its MOD identity: with fractional FIXED division the
untruncated identity is false for a non-zero remainder, and `trunc` keeps the
test's MOD intent. `GC` (16)/(17) and (115)-(122) cite this ADR.

**Rejected.** Keep mixed scale-0 division as integer `sdiv` (the silent wrong
answer). Widen mixed division to FLOAT (IBM says fixed, and the result then has
only six significant digits). Use the DECIMAL operand's own p/q in the binary
formula without converting first (the units do not match: digits vs bits).

---

## ADR-363 — Character exponent text in FIXED and FLOAT conversions

**Context.** ADR-346/347 served fractional character text for `FIXED`/
`FIXEDBIN`/`FIXEDDEC`/`FLOAT`, but the shared parser stopped at the mantissa and
rejected an `e`/`E` suffix with CONVERSION (and the runtime
`pli_fixed_char_parts` did the same). That was the last numeric-text tail in
B11: `fixed('1e3')` and `float('1.5e-2')` are ordinary PL/I numeric text.

**Decision.** The LLVM parser (`emitFixedCharPartsLLVM`) and the runtime parser
(`pli_fixed_char_parts`) accept an optional exponent after the mantissa: `e` or
`E`, an optional sign, and at least one digit. The exponent folds into the
fraction count as `eff = frac - exp`, so a positive exponent makes `eff`
negative; the callers then move the point the other way. The effective count is
limited to `+/-76`, the same bound as the fractional-digit and literal caps; a
zero mantissa is exempt (`0e999` is 0). Malformed text (no exponent digits, or
an out-of-range effective count) keeps the CONVERSION path.
`emitFixedFromChar` now rescales in i512 instead of i256: a 38-digit mantissa, a
76-place shift, and a 38-digit target scale can reach 152 decimal digits. Values
outside the target still take the existing SIZE paths. `emitFloatFromChar`
scales the mantissa by `10^|eff|` in double; its i256-to-double conversion is
built from four native 64-bit limbs because the runtime link has no compiler-rt
`__floattidf`, which also makes `FLOAT(char)` link in the runtime lowering mode.

**Consequences.** `tests/core/w4_scalar.pli` pins exponent text for binary and
decimal fixed targets, including a wide mantissa and `0e999`;
`tests/builtins/float_char.pli` pins `FLOAT`; `tests/core/on_conversion.pli`
pins malformed text; the `experimental_lowering` witness checks fixed and float
parity in auto/runtime/llvm. `GC` (123) cites this ADR.

**Rejected.** Keep rejecting exponent text (the old limitation). Parse with
`strtod` (platform libc, breaking the self-contained runtime). Keep i256 for the
fixed rescale (it overflows at the largest legal mantissa and shift).


## ADR-364 — IMAGINARY data attribute (IBM Enterprise PL/I extension)

**Context.** B11 (Numeric data remainder) leaves the `IMAGINARY` data attribute
unimplemented. `IMAGINARY` is an IBM Enterprise PL/I attribute: it declares an
arithmetic variable stored as COMPLEX whose real part is always zero. Assigning
a real value to an IMAGINARY variable stores `(0, value)`; `REAL`/`IMAG` extract
the parts and arithmetic rides the existing COMPLEX lowering. It is not part of
TR 25.084, so it is tracked as an extension in `GRAMMAR-COVERAGE.md`, never as
spec scope.

**Decision.** The parser recognises `IMAGINARY` (and `IMAG` is not a synonym) as
a data attribute in the same attribute loop as `COMPLEX`. It combines with the
FIXED/FLOAT and BINARY/DECIMAL base attributes but not with string, POINTER or
FILE, and conflicts with `COMPLEX`; each conflict cites rule (15). The type is
`TK::Complex` carrying a non-equivalence `imaginary` flag (like `varyingz`),
flowing through `Type::operator=`. sema permits real -> IMAGINARY conversion
through the existing complex-conversion path; irgen lowers real -> IMAGINARY as
`{0.0, value}` instead of `{value, 0.0}`. IMAGINARY -> real takes the real part
(0 for a pure imaginary value), and IMAGINARY <-> COMPLEX pass through the
{double,double} layout. `CONJG`, `REAL`, `IMAG`, `CHAR` and `FIXED` of an
IMAGINARY value use the ordinary COMPLEX paths.

**Consequences.** `tests/builtins/imaginary.pli` pins real->IMAGINARY assignment
(`imag(x)` returns the value, `real(x)` returns 0), IMAGINARY -> COMPLEX, and
COMPLEX -> IMAGINARY. `GRAMMAR-COVERAGE.md` gains an "Extensions (not in TR
25.084)" row for IMAGINARY and notes it under rules (14),(15).

**Rejected.** Make IMAGINARY a distinct `TK::Imaginary` kind (it would duplicate
the COMPLEX layout and every arithmetic/built-in path). Treat IMAGINARY as an
error everywhere (the feature is IBM Enterprise and B11 lists it as remaining
work). Infer the imaginary part from usage without the attribute (there is no
surface syntax for that in PL/I).

## ADR-365 — The declared-precision range fact is emitted only where SIZE enforces it

**Context.** `DEFERRED-WORK.md` D1 is the range-fact step ADR-252 ordered after
the declared-precision check: once `SIZE` enforces `FIXED BINARY(p)`'s range
`[-2^p, 2^p-1]` at every conversion (ADR-282, row A2), a load may promise that
range so LLVM can fold the storage-width overflow checks that remain. The tree
had a `stampFixedBinRange` from the P3b work, and it was not sound:

* it stamped a **p-bit signed** range, `[-2^(p-1), 2^(p-1)-1]` — one bit
  narrower than the range ADR-282 defines, so a legal `FIXED BINARY(31)` value
  of `2147483647` was described as `< 2^30`;
* it stamped only with the SIZE checks **off**, which is the mode where a
  `(NOSIZE)` store may leave the declared precision and make the range false;
* it stamped any load of a `FIXED BINARY(p)` symbol, including a parameter, an
  overlay base, a UNION member, and storage an escaped address lets another
  declaration write.

The consequence was a live silent wrong answer at the default `-O2` (which
implies `--no-size-checks`, ADR-111): a `FIXED BINARY(31)` array element holding
`2147483647` and compared with `> 1073741824` printed `0`, because the load
carried `!range [-2^30, 2^30)`.

**Decision.**

1. **The fact states ADR-282's range.** `[-2^p, 2^p-1]`, half-open above, so
   the emitted metadata is `[i32 -32768, i32 32768)` for `FIXED BINARY(15)`.
   When `p+1` fills the slot (`p = 31` in i32, `p = 63` in i64) the fact says
   nothing and is not emitted.
2. **The fact is emitted only where the range is an invariant.** The predicate
   moves into the decision layer (`RangeSite`/`fixedBinRangeFact`,
   `src/irgen_decisions.cpp`, the plan's C2), and it requires: the SIZE check is
   on at the load (`sizeChecks()`, so a `(NOSIZE)` build or `--no-size-checks`
   emits none), the storage is owned by the declaration (`aliasClass` is
   `Disjoint`), and the storage is on none of the unsafe lists the module walk
   collects:
   * an **address that escapes**: `ADDR`/`BYADDR`, or an actual of a user call
     (the callee — or foreign code — can write it with no check for this type);
   * a **raw byte store**: `READ ... INTO`, `UNSPEC(x) = …`, `SUBSTR(x, …) = …`;
   * a **(NOSIZE) write**: an effective `(NOSIZE)` prefix covers its subtree
     (`CHECK(SIZE)` clears it), and a `(NOSIZE)` assignment, `GET`, `INITIAL`
     or DO-control store may leave the declared precision;
   * a **UNION member**, whose sibling shares the storage, and a **DEFINED
     base**, which an overlay writes through its own type.
3. **`INITIAL` item lists run the ADR-282 check.** An array or structure
   `INITIAL` element stored an out-of-range constant without the precision
   check, which would have made a fact on it false; `initValue` now routes a
   `FIXED BINARY` initial through `fixedBinPrecTrap`.
4. **`--no-range-facts` is the differential oracle.** It emits the same program
   without the metadata, so the benchmark pair prices the fact itself.

**Measurements** (arm64 macOS, LLVM 23.1.3, median of five):

| Pair | A (ms) | B (ms) | B/A |
|---|---|---|---|
| `fixed_narrow`, check-free vs `--size-checks` | 76.51 | 139.44 | 1.82x |
| `fixed_narrow`, facts vs `--no-range-facts` (both `--size-checks`) | 139.26 | 156.10 | **1.12x** |
| `checks_on`, check-free vs `--size-checks` | 85.98 | 158.48 | 1.84x |

The fact is worth **12%** on the narrow workload: with the fact, LLVM folds the
storage-width checks that the precision check leaves behind on `x * 3 + 1`.
`checks_on` is unchanged at 1.84x, exactly as ADR-282 predicted:
its hot items are `FIXED BINARY(31)`/`(63)`, whose declared range fills the slot,
so there is no narrower fact to emit. The fact therefore cannot move the
checks-on ratio toward 1.5x; it is worth what D1's text says it is worth, and
only for a `p` narrower than its slot.

**Consequences.** The fact no longer exists in a checks-off build (the default
`-O2`), where it was the source of the wrong answer; it exists to let LLVM fold
the checks that survive with SIZE on. `tests/driver/range_facts.sh` pins seventeen
cases — the top of a narrow range, a full-slot value at the default `-O2`, a
`(NOSIZE)` write, a callee writing the caller's storage by reference, a
parameter, a UNION sibling and an `ADDR`-exposed variable — each in a checked
and a default build, plus the `--no-range-facts` oracle.
`tests/ir/range_fixedbin.pli` pins the emitted `[-32768, 32768)` and
`tests/ir/range_fixedbin_guard.pli` pins the absence of a fact for the unsafe
storage. The previous `tests/ir/range_fixedbin.flags` (`--no-size-checks -O2`)
was removed: that mode no longer emits a fact, which is the point.

**Rejected.** *Emit the fact with the checks off* — a `(NOSIZE)` store leaves
the declared precision, so the p+1 range would be a lie; the old test pinned it
and the old code miscompiled. *Keep the p-bit range* — it is one bit narrower
than the declared type, so a legal value alone is enough to fold a comparison
wrongly. *Trust `aliasClass` alone* — it classifies the declaration's storage
kind, not whether the address escaped; a plain AUTOMATIC passed by reference is
still `Disjoint`. *Wrap `(NOSIZE)` stores to `p+1` bits and keep the fact in
every mode* — a larger semantic change (ADR-282's gate pins the wide-slot value
standing), and the fact's purpose is to fold checks, which only exist with
SIZE on.


## ADR-366 — Per-call-site inline-vs-library predicates for every supported built-in

**Context.** `DEFERRED-WORK.md` C3 is the inline-vs-library decision layer's
remaining scope: ADR-254 landed the framework (`src/irgen_decisions.{h,cpp}`,
the `InlineDecision` struct, `decideInline`, `--print-facts`,
`--remark-library-calls`) and two refinements (constant-alphabet membership
tables, ADR-241; constant-picture folding, ADR-274), but each remaining
operation needed its own per-call-site predicate seeded from IBM's tables
(Tables 41/42/43, `mvs:25226-26045`). The promotion measurement named in OB
§12.2 is "a built-in whose per-call-site predicate would change the chosen
path."

**What was missing.** `decideInline` consulted only the per-operation table
(`prefersLLVMLowering`) — a single boolean per operation, no call-site
inspection. The `CallSite` struct existed but was always constructed empty,
so the `constantArg` branch (the ConstantTable path) was dead code at the
decision layer; constant folding happened inside individual LLVM lowerings
instead. And `useRuntimeCall` collapsed both inline paths (ConstantTable and
LLVM) into the single fact string `"llvm"`, so `--print-facts` could not show
a path flip between them.

**Decision.**

1. **Every built-in that has an LLVM expansion gets a per-call-site
   predicate.** `builtinPredicate(op)` in `src/irgen_decisions.cpp` returns a
   predicate for each supported operation (`index`, `verify`, `search`, `tally`,
   `substr`, `repeat`, `translate`, `trim`, the char/fixed conversions, the
   math transcendentals, …). Each predicate inspects the `CallSite` and
   returns true when the inline path should be taken, false when the library
   call should be used. A built-in with no predicate falls back to the
   per-operation default (ADR-254 constraint C2: pure data, no LLVM, no IR).
2. **`CallSite` is populated at call sites.** `IRGen::emitBuiltin` computes
   call-site facts from the `HExpr` arguments (for INDEX: whether the needle
   is a `CharLit`) and passes them through the dispatch wrapper to
   `useRuntimeCall(op, site)`. The constant-arg branch in `decideInline` is
   now live: a constant INDEX needle takes the ConstantTable path.
3. **`--print-facts` reports the actual path.** `useRuntimeCall` records
   `"table"` (ConstantTable), `"llvm"` (direct LLVM lowering), or `"runtime"`
   (library call) instead of collapsing the two inline paths into `"llvm"`.
   The same `InlineDecision` feeds the fact, the remark, and `--print-facts`,
   so they cannot disagree (ADR-254).
4. **`--remark-library-calls` flags every library-call conversion.**
   `useRuntimeCall` fires the remark for any operation whose decision is
   Library, so the user can find the hot spots IBM's diagnostic identifies
   (`zos:23609-23610`, `zos:2085-2086`).

**Consequences.**

* `index(s, 'SENTINEL')` → `builtin index -> table` ("a constant needle
  becomes a compile-time table"); `index(s, needle)` → `builtin index ->
  llvm` ("the per-call-site predicate chooses inline"). The same built-in
  takes different paths at different call sites — the path flip C3's gate
  names.
* `--experimental-lowering=llvm` preserves ConstantTable (it is an inline
  path); `--experimental-lowering=runtime` forces Library for every op.
* `tests/driver/print_facts.sh` asserts the forced-mode paths (`-> runtime`,
  `-> llvm|table`) and the flip (table for constant needle, llvm for variable
  needle). `tests/driver/remarks.sh` is unchanged: the remark is off by
  default and flags library conversions with the flag.
* `benchmarks/lang/index_flip.pli` (with C twin
  `benchmarks/lang/baseline/index_flip_c.c`) is the paired benchmark:
  50000 INDEX calls with a constant needle (table) followed by 50000 with a
  variable needle (llvm), both printing the same sum.

**Measurements** (arm64 macOS, LLVM 23.1.3): OB §12.2's pair
`string_search:inline->library` measures **110.1 ms** inline vs **2482.1 ms**
library — **22.55x**. The decision layer's value is that gap; the per-call-site
predicate chooses the inline path wherever an LLVM expansion exists.

**Rejected.** *Recording only "llvm"/"runtime" in facts* — the table and llvm
paths are different decisions and the flip between them is the measurement
C3's gate needs. *Adding a default argument to `useRuntimeCall`'s definition*
— C++ defaults belong in the declaration only. *Making every predicate return
false for some call site* — LLVM's memchr/intrinsic expansion is 22.55x faster
than the library call for every shape the repo supports, so no call site
honestly prefers the library; the predicate returns true (inline) for all
non-constant call sites and the library path remains available only through
`--experimental-lowering=runtime` or operations with no LLVM expansion.

## ADR-367 — Keyed/direct record I/O host format: `.dat` data file + `.kix` sidecar

**Context.** DEFERRED-WORK row B7 serves keyed/direct record I/O (TR 25.084
rules (100)–(105),(112),(113)): `OPEN FILE ( f ) RECORD KEYED|DIRECT`, and
`KEY( )`/`KEYTO( )`/`KEYFROM( )` on READ/WRITE/REWRITE/DELETE. IBM keyed files
are not portable across hosts (index blocks, embedded keys, ESDS/KSDS layouts),
so the implementation needs a host-defined on-disk format. Decision 3
(DEFERRED-WORK "Open decisions") was left open pending this choice.

**Decision.** A keyed file is a pair of host files:
* `<name>.dat` — fixed-size binary records, same layout as `RECORD SEQUENTIAL`
  (ADR-101/286). Records are appended on WRITE, overwritten in place on
  REWRITE, and removed by shifting the tail down on DELETE.
* `<name>.kix` — a sidecar index mapping key → (offset, length). Format:
  magic `PLIKIX` (6 bytes), entry count (i64), then per entry: keylen (i64),
  key bytes, off (i64), len (i64). The index is loaded at open, held in
  memory, and rewritten on close when dirty. Entries are sorted by offset in
  the saved sidecar; lookups use linear search in memory (MVP; a later row may
  replace it with a sorted/binary index).

**Behavior.** `WRITE ... KEY(k)` appends the record and inserts `k → (off, len)`
into the index; a duplicate key raises ERROR via `pli_signal_error` (no silent
overwrite, consistent with fixed-record uniqueness). `READ ... KEY(k)` looks up
`k`, seeks to `off`, reads `len` bytes. `REWRITE ... KEYFROM(k)` looks up `k`
and overwrites in place (size must match, else ERROR). `DELETE ... KEYFROM(k)`
looks up `k`, shifts the tail down and truncates, then removes the index entry
and adjusts the offsets of subsequent entries. `KEYTO( kv )` on READ copies the
search key into `kv`.

**Scope.** `LOCATE`/`SET`/`EVENT`/`NOLOCK` are diagnosed with rule (113) and
deferred. Variable-length records and `UPDATE` mode on keyed files are out of
scope for the MVP. Sidecar crash consistency (a crash between DELETE and CLOSE
loses the index update) is an accepted MVP limitation.

**Consequences.**
* `src/irgen.cpp` `emitOpen` branches keyed/direct to `pli_file_open_keyed`;
  READ/WRITE/REWRITE/DELETE dispatch to keyed variants that build the key
  value and call `pli_record_*_keyed`.
* `runtime/rt_file.c` keeps per-slot `rt_kix[PLI_MAX_FILES]` (in-memory sorted
  key array plus dirty flag) and implements open/read/write/rewrite/delete plus
  sidecar load/save, using only `pli_plat_*` calls (platform-agnostic).
* `tests/core/keyed_record.pli` (golden) and `bad_keyed_seq.pli`/
  `bad_keyed_type.pli` (negatives) gate the feature.

**Rejected.** A single combined file with embedded keys (variable-length records,
IBM block layout); a hashed index (no ordering guarantee); updating the sidecar
on every write instead of at close (crash window unchanged, extra I/O cost).

---

## ADR-368 — GENERIC selection (TR 25.084 rule 41)

**Context.** Rule (41) `GENERIC` lets a name denote several entry points, with a
call resolved at compile time to the entry whose `WHEN` selector matches the
argument's data-attribute class. The corpus ranking (DEFERRED-WORK "Open
decisions" 4) shows rule (41) as the largest unserved source-compatibility gap
(0 citations in the existing corpus), so B10 serves it in full rather than a
partial form.

**Decision.** `GENERIC ( entryname WHEN ( type ) [, entryname WHEN ( type ) ...] )`
is parsed in the DECLARE attribute tail (src/parser.cpp), replacing the former
"not a Subset-G attribute" rule (15) diagnosis. Each entry name is paired with a
WHEN selector type stored on the DeclItem (`genericEntries`). Sema converts the
declared name into a `Symbol::Generic` symbol carrying the dispatch matrix
(entry name → WHEN type), rejecting GENERIC on non-scalar contexts and next to a
data or storage attribute (rules (12),(15),(34)). At a call site, `typeExpr`
matches the argument's attribute class against each WHEN selector
(`Sema::matchWhenType`): precision, scale and length are wildcards, so
`WHEN(FIXED BINARY)` matches any FIXED BINARY precision and
`WHEN(CHARACTER(*))` matches any CHARACTER length. Exactly one match binds the
call expression directly to the selected entry's symbol; no match diagnoses
"(41) no GENERIC entry matches", more than one diagnoses "(41) ambiguous GENERIC
reference". Because sema binds the call to a concrete entry symbol, IRGen emits
an ordinary direct call — there is no runtime dispatch table.

**Consequences.**
* `src/ast.h` DeclItem gains `genericEntries`; `src/sema.h` Symbol gains a
  `Generic` kind and a `genericEntries` matrix.
* The four GENERIC entry points are ordinary PL/I procedures or external ENTRY
  declarations; forward references resolve at call time through normal lookup.
* `tests/core/generic.pli` (self-checking PASS), `tests/core/bad_generic.pli`
  (no match / ambiguous, cited rule (41)) and `tests/ir/generic.pli`
  (`-emit-llvm`: direct `call` to each selected entry) gate the feature.
* `docs/GRAMMAR-COVERAGE.md` row (41) moves GENERIC from M8 to served.

**Rejected.** A runtime dispatch table (KISS, and compile-time resolution is
both simpler and faster); partial silent-wrong-answer GENERIC (invariant 2:
gaps are diagnosed, never silently accepted); matching on exact precision or
length (contrary to PL/I GENERIC semantics, where selectors describe attribute
classes).

## ADR-259 — RESEXP (condition-raising opt-in; reserved number)

**Context.** Band D row D5 (DEFERRED-WORK.md) defers the extension track: `RESEXP`
and `INLIST`/`INARRAY` each need their own ADR plus an "Extensions (not in
TR 25.084)" row in GRAMMAR-COVERAGE.md, never as TR 25.084 scope. `RESEXP` is
OB §12.6 / WS-K9: an opt-in that "changes which conditions a program raises".
Rejected by plan §21 as an optimization, so it belongs to the extension track.
ADR-259 was reserved for it and left unwritten.

**Decision.** `RESEXP` is not built and no surface syntax or semantics are
accepted into the tree. It is recorded as a rejected extension in
GRAMMAR-COVERAGE.md's "Extensions (not in TR 25.084)" table. ADR-259 names this
decision; the number is not reused for anything else.

**Consequences.** GRAMMAR-COVERAGE.md gains an extensions row for `RESEXP`
marked "rejected / not built — recorded". No tests, no parser/sema/irgen code.
DEFERRED-WORK.md row D5 is served by this record.

**Rejected.** Building `RESEXP` as an optimization (it changes condition-raising,
plan §21); building it as a language feature (not TR 25.084 scope; no spec).

## ADR-369 — INLIST / INARRAY (membership operators; next free number)

**Context.** Band D row D5 (DEFERRED-WORK.md) defers the extension track.
`INLIST`/`INARRAY` is OB §12.8 / K11: membership operators `x INLIST (a, b, ...)`
and `x INARRAY arr`. Rejected by plan §21 as "a language feature, not an
optimization". The transferable optimization idea — a `CHAR(n≤4)` comparison as
one word compare — belongs to the string path and is not exposed as a PL/I
operator.

**Decision.** `INLIST` and `INARRAY` are not built and no surface syntax or
semantics are accepted into the tree. ADR-369 names this decision.

**Consequences.** GRAMMAR-COVERAGE.md gains an extensions row for `INLIST` /
`INARRAY` marked "rejected / not built — recorded". No tests, no
parser/sema/irgen code. DEFERRED-WORK.md row D5 is served by this record
(`ADR-369` is the second ADR for D5).

**Rejected.** Building `INLIST`/`INARRAY` as an optimization (it is a language
feature, not an optimization, plan §21); building it as TR 25.084 scope (it is
not in the spec; no rule number).

## ADR-371 — Format iteration (rule 47) and F scale factor (rules 50, 108)

Context. Format repetition counts were compile-time integer literals unrolled
at parse time, and the F/E scale factor `p` was evaluated for side effects only.

Decision. A repetition count is now a scalar expression evaluated at runtime
(rule 47): a nonpositive count skips the format group (the data item pairs
with the next format). Constant non-negative counts are still unrolled at
parse time as an optimization. The F/E scale factor `p` now effectively
multiplies the internal data value by 10^p before editing, for both input and
output (rules 50, 108), via runtime helpers `pli_put_edit_*_scaled` and
`pli_get_edit_num_scaled`.

Consequences. `format_repeat_live.pli`, `edit_scale.pli`, `format_scale_value.pli`
cover the new behavior; `bad_edit_iter.pli` and `bad_fixed_scale.pli` pin
diagnostics.

## ADR-372 — In-memory linking on all platforms (Windows zero-named-file extension)

**Context.** ADR-360 introduced in-memory linking for Linux/macOS using
anonymous file descriptors (`memfd_create` + `/proc/self/fd/N` on Linux,
`mkstemp`+`unlink` + `/dev/fd/N` on macOS). Windows has no anonymous-fd
mechanism that `lld` can reopen by path, so the Windows path materialized the
embedded sysroot to a real `pli-sysroot-*` directory and created named
`pli-mem-*` temp files for object blobs that `closeMemBlob` deleted on
best-effort basis. The `no_temp_files.sh` driver test skipped on Windows.

**Spike (Phase 0).** Inspected the shipped LLVM 23 `lld/Common/Driver.h`
`lldMain` API: it accepts only `argv` (paths), `stdout`, `stderr`, and the
driver table. No `vfs::FileSystem`, `MemoryBuffer`, or in-process VFS hook is
exposed for the MinGW/COFF drivers. The MinGW driver opens inputs by filesystem
path; there is no mechanism to inject anonymous handles or memory-backed files.
`FILE_FLAG_DELETE_ON_CLOSE` with `FILE_SHARE_DELETE` keeps a directory entry
visible while any handle is open, so literal "zero named files" (Option B) is
infeasible without an `lld` patch (out of scope without explicit approval).

**Decision.** Implement Fallback A (compiler-managed lifecycle, no persistent
temp artifacts):
- `src/memfd.cpp` (Windows): create temp file via `createUniqueFile`, reopen
  with `CreateFileW(GENERIC_WRITE|DELETE, FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
  FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE)`, write bytes, keep the
  `HANDLE` open in `memFdTable`. `closeMemBlob` closes the handle — the OS
  deletes the file when the last handle closes. This guarantees no leaked
  compiler-managed blobs after link; transient directory entries while `lld`
  holds the path open are acceptable and not a leak.
- `src/main.cpp`: enable `materializeEmbeddedSysrootMem()` for COFF (remove the
  `if (!isCOFF)` gate). The COFF/MinGW recipe resolves every CRT object and
  import library via `sysrootPath(...)` to explicit mem-blob paths; the vendored
  `-L` directory flag and `-l:` library args are dropped. No `pli-sysroot-*`
  directory is ever created on Windows.
- `tests/driver/no_temp_files.sh`: runs on Windows; asserts no `pli-sysroot-*`
  dirs created and no leaked `pli-mem-*` files after link (count-diff against
  pre-link snapshot). The test documents the Windows guarantee precisely:
  "no `pli-sysroot-*` dirs and no leaked compiler-managed `pli-mem-*` blobs
  (transient directory entries while lld holds handles open are acceptable)."

**Consequences.**
- Windows link path uses in-memory lifecycle for all compiler-managed blobs
  (unit objects + embedded sysroot artifacts). No persistent temp files/dirs.
- `lld`-internal `--flto` temps remain a known limitation (unchanged from
  ADR-360).
- Linux/macOS behavior unchanged (true anonymous fds).
- GRAMMAR-COVERAGE.md: no rule moves (driver-only change).

**Rejected.**
- Status quo (Windows skip in `no_temp_files.sh`, disk sysroot on Windows).
- Option B (true zero named files) — blocked by `lldMain` path-based API;
  would require an `lld` patch not approved for this scope.
- Keeping `-L` + `-l:` for MinGW sysroot when mem sysroot is available
  (defeats the no-disk-sysroot goal).

**Known limits.** `lld`-internal `--flto` temps are not controlled by `pli`;
no new leaks introduced by this change.

## ADR-373 — Accepted no-ops slice 4 (A2): file attributes and OPEN options

Context. OPEN ... IDENT/LINESIZE/PAGESIZE/ENVIRONMENT and DECLARE ...
ENVIRONMENT were accepted as silent no-ops; ON ... SNAP and RESERVED
were accepted without effect. Slice 4 resolves each with observable
behaviour, a cited diagnostic, or a documented implementation-dependent
no-op (plan 1793954779419).

Decision.
- OPEN ... LINESIZE(n) stores a per-file linesize and auto-wraps stream
  output when explicitly given; the default 0 keeps output unwrapped so
  existing goldens are unchanged.
- OPEN ... PAGESIZE(n) stores a per-file pagesize; page tracking only,
  ENDPAGE remains a condition slice.
- OPEN ... IDENT(expr) is parsed and type-checked but has no runtime
  effect on regular files (implementation-dependent user labels).
- OPEN ... ENVIRONMENT(...) is invalid in OPEN: diagnosed with rule (101)
  and its balanced parentheses are skipped.
- DECLARE ... ENVIRONMENT(...) is an implementation-defined file attribute:
  accepted, sets the file attribute, skips the option list, no runtime
  effect.
- ON ... SNAP remains accepted with a warning (rule (91)), no runtime
  effect.
- RESERVED reserves storage without initialization and is diagnosed if
  combined with INITIAL/VALUE/INITIAL(CALL ...).
- NONPRINT/NOPRINT remain operational (ADR-204).

Consequences. New runtime entry points pli_file_set_linesize and
pli_file_set_pagesize; rt_pli_linesize/rt_pli_pagesize/rt_cur_file_slot
state; rt_put_raw auto-wraps on a positive per-file linesize. Tests:
open_linesize.pli, open_pagesize.pli, bad_open_environment.pli,
bad_reserved_initial.pli. GRAMMAR-COVERAGE rows (33), (39)-(40),
(100)-(103) updated.

## ADR-374 — Rule (148) picture character classes round-trip (Wave 4 Slice 1)

**Context.** TR 25.084 rules (146)–(148) define the full set of numeric picture
characters. The prior implementation served only a small subset (`9 Z V . , + - S X A`
output, `9 Z V . , + - S` input) through the single runtime interpreter
`pic_format128` / `pli_get_edit_pic`. This slice widens the character-class coverage
to all numeric classes while keeping character pictures (`A`/`X` only) as a
separate copy case (rule (19)) and diagnosing binary pictures (`1`/`2`/`3`) with (148).

**Decisions.**
- Binary pictures (`1`/`2`/`3`): diagnosed with rule (148); no base-2 formatting path.
- Floating currency (`$`): a leading run of `$` (not `$$`) floats to the first
  significant digit; the symbol is placed at the last suppressed digit position.
  `$$` at the start is fixed: first `$` prints, remaining `$` act as `Z` positions.
- CR/DB: two-character field; emits `CR` or `DB` for negative, two blanks for
  non-negative. Lone `C`/`R`/`D`/`B` are fixed literals.
- Overpunched signs (`T`/`I`/`R`): treated as digit positions (`9`/`Z`-like
  suppression). For negative values with no explicit sign char (`+ - S CR DB`),
  a trailing `-` is appended after the formatted field.
- Exponent (`E`/`K`): emits `E±dd` where `dd` is `scale - pic_frac_total`
  (source decimal scale minus picture fractional digit count).
- Zero suppression `Y` and `*`: `Y` suppresses like `Z` (blank fill); `*`
  suppresses with `*` fill.
- Comma insertion: `,` emits `,` literally (was incorrectly emitting `.`).
- `B` insertion: emits a blank.
- All classes share the single `pic_format128` core; a two-pass (pre-measure
  for floating `$`, then emit) keeps assignment and output in sync (ADR-290).
- Picture-aware input (`pli_get_edit_pic_picture`, `pli_get_edit_pic_picture_wide`)
  skips insertion characters (`B / , . $ CR DB`) without consuming value digits,
  treats `*`/`Y` like `Z`, and parses digits/point/sign. Exponent on input is
  parsed and combined with the picture scale.

**Consequences.** `isNumericPictureChar` widened; `PictureSpec` gains `binary` and
`badChar` fields; sema diagnoses off-class and binary pictures with (148);
`rt_edit.c` `pic_format128` rewritten with per-class branches and post-passes;
new runtime entry points added to `pli_rt_abi.def`; IRGen P input switched to
picture-aware functions. GRAMMAR-COVERAGE.md row (146)–(148) updated to "served".
Tests: existing picture tests pass; binary input rejected with (148).

**Rejected.** Serving binary pictures (`1`/`2`/`3`) without Y33 Appendix 2
evidence for a base-2 formatting path; adding a second formatting engine (single
interpreter invariant ADR-290); character pictures for numeric sources (stay
diagnosed per rule (19) row).

## ADR-375 — Mixed C(real,picture) in complex format items (Wave 4 Slice 2)

**Context.** TR 25.084 rule (51) allows a complex format item `C(real[,real])` where each
real part is an `F`, `E`, or `P` real format. The prior implementation restricted the
inner real formats to `F` and `E` only. This slice widens the inner format to also accept
`P` picture items, enabling:

```
put edit(z) (c(p('999V.99'), p('999V.99')));
get edit(w) (c(p('999V.99'), p('999V.99')));
```

A single inner format still serves both real and imaginary parts when only one is given
(rule (51) with rule (108) edit pairing).

**Decisions.**
- Output: a complex part is a `double`. The part is truncated to `i64` with scale 0
  (`FPToSI`) and passed to the existing `pli_put_edit_pic` / `pli_put_edit_pic_sterling`
  runtime, mirroring the standalone `P(FLOAT)` output path. The picture's `V` and
  fractional positions pad with zeros; no float-specific scaling is introduced (same
  limitation as plain `P(FLOAT)`).
- Sterling pictures in output: the truncated integer is sent to
  `pli_put_edit_pic_sterling`, mirroring the P-output sterling branch.
- Input: for a non-wide numeric picture, call `pli_get_edit_pic_picture(w, pic, piclen,
  fracDigits)` (returns `i64` at scale `fracDigits`), then convert to `double` with
  `SIToFP` + `FDiv` by `10^fracDigits`. For sterling/wide pictures inside `C` input,
  diagnose with (53) (complex parts are doubles; wide/sterling conversions are not
  meaningful there and the existing C input is double-based).
- Width: for a `P` inner, `sub.w` is normally null; use `spec.width` (plus the T/I/R
  sign column) as the field width, exactly as the standalone P path does. If `sub.w`
  is present it overrides, matching current F/E behavior.
- Mixed parts: the two halves may independently be F/E or P; the real and imaginary
  parts are read/written independently and combined into the `{double,double}` pair
  at the end.
- Sema validation is factored into `validatePictureFormat` helper to avoid drift
  between top-level `P` and `C`-inner `P`.

**Consequences.** Parser accepts `P` in `C` inner formats; sema validates inner `P`
pictures for both output and input; IRGen emits `pli_put_edit_pic` / `pli_get_edit_pic_picture`
calls for P inner parts; no runtime changes (reuses existing entries). GRAMMAR-COVERAGE.md
row (51) updated. Tests: `c_picture.pli` (golden PUT EDIT), `c_picture_input.pli`
(self-checking round-trip), `bad_c_picture.pli` (diagnostics for non-complex item,
sterling/wide in GET EDIT, binary picture char), `ir/c_picture.pli` (IR check for
runtime calls).

## ADR-376 — Format iteration: a negative count is an error

**Context.** ADR-371 (remote main) made a runtime-evaluated format iteration
count skip the group for any nonpositive value. The local branch diagnosed a
constant negative count (rule (47) as (48)). TR 25.084 rule (47) allows an
expression, and the repository carries no Y33-6003 text fixing the negative
case; the local reading treats a negative count as a program error.

**Decision.** A negative iteration count is an error (user decision on the
merge). A literal negative count is diagnosed at compile time with rule (47);
a count that evaluates negative at run time raises ERROR through
`pli_signal_error` and skips the group when a unit resumes. Zero still skips
the group, and constant non-negative counts keep the parse-time unroll.

**Consequences.** `tests/core/bad_edit_iter.pli` pins the literal diagnostic
(rule (47)); `tests/core/bad_edit_iter_type.pli` pins the non-numeric count;
`tests/core/format_repeat_live.pli` covers variable, zero, nested and
call-count repeats. GRAMMAR-COVERAGE rows (44)-(55) and (106)-(111) state the
negative rule. This is a deviation from remote ADR-371's nonpositive skip and
is recorded as such.

## ADR-377 — BIT comparison is value-width-independent

**Context.** `BIT(n)` comparison previously packed each operand into an
`i64` and so was limited to `n <= 64`; wider operands trapped in
`packBitValue` with rule (86). Padding bits are indeterminate and
unobservable (ADR-283), and `NOT` normalises them to zero, so a comparison
must not let padding decide the answer.

**Decision.** Comparison of two `BIT` operands of any width lowers as a
compile-time-unrolled byte loop over the packed big-endian storage, with no
integer wider than `i64`. Each operand is normalised to the wider width by
right-justifying its n-bit value (zero-padding on the left), masking the
original padding bits first, so operands of differing widths compare by numeric
value and two values differing only in padding compare equal. Ordered
comparison uses unsigned byte order, most-significant first; `NGT`/`NLT` are
`<=`/`>=`. `BIT` vs. numeric comparison for `n > 64` stays diagnosed with
rule (86), because converting a wide bit value to a number is not implemented.
The `<= 64` packed-integer path and `emitMaskedBitTest` peephole are
preserved.

**Consequences.** `tests/core/bit_wide_cmp.pli` covers equality, inequality,
all four ordered operators, negated comparisons, and differing-width pairs.
`tests/ir/bit_wide_cmp.pli` (if added) pins the absence of `packBitValue`.
GRAMMAR-COVERAGE row (18) records the width-independent comparison and the
wide-bit-to-numeric boundary.

## ADR-378 — Wide BIT(n>64) to/from numeric conversion

**Context.** `BIT(n)` conversion to and from arithmetic previously packed the bit string into an `i64` in `packBitValue`/`unpackBitValue`, so `n > 64` was diagnosed with rule (86) (ADR-275/ADR-377). A `BIT(n)` value is an unsigned binary magnitude whose width can exceed 64 bits, and PL/I permits assigning it to a numeric variable (and vice versa) whenever the target can represent it.

**Decision.** Conversion of a `BIT(n)` value to an arithmetic type packs the big-endian byte storage into an `i128` for `64 < n <= 128` (via `packBitValueWide`), treating the bit string as an unsigned magnitude (`UIToFP` for FLOAT targets, zero-extension/truncation for integer targets). Conversion of an arithmetic value to a `BIT(n)` with `64 < n <= 128` converts the source to `i128` (float via `FPToSI`, integer via zero-extension) and unpacks it big-endian (`unpackBitValueWide`). Widths above 128 bits remain diagnosed with rule (86), since no numeric type in this compiler holds more than 128 bits. The `<= 64` paths are unchanged. `BIT(1)` widens through the `i128` path when the destination is wider than 64 bits.

**Consequences.** `BIT(n>64)` round-trips through `FIXED DECIMAL`/`FLOAT`/`FIXED BINARY` within the representable range; the byte order is the same big-endian order used for `BIT` comparison (ADR-377). `tests/core/bit_wide_conv.pli` (added) exercises conversion and round-trip. GRAMMAR-COVERAGE row (18) and DEFERRED-WORK row A10 are updated.

## ADR-379 — DISPLAY ... EVENT option (rule 114, Wave 5 Slice 1)

**Context.** `DISPLAY` (rule 114) already supported the `REPLY (reference)` option (ADR-287). The `EVENT (reference)` option, which completes a named event when the display (and any reply read) finishes, was unimplemented.

**Decision.** Parse `REPLY` and `EVENT` in an order-independent loop so both orders (and a lone `EVENT`) work. Validate the event operand with the same predicate as `CALL ... EVENT`: a scalar `EVENT` variable, an array element, or a structure member. In IRGen, resolve the event address with `taskEventAddr`, call `pli_event_reset` before any output is produced, run the existing display and reply logic unchanged, then call `pli_event_complete`. No runtime or ABI change: reuse the existing `pli_event_reset`/`pli_event_complete` exports (ADR-234). `DISPLAY` remains synchronous (ADR-233); the event is a completion notification only.

**Consequences.** `display_event.pli`, `display_event_reply.pli` (self-checking) and `display_event` (IR) pass; `bad_display_event.pli` is rejected with (114). GRAMMAR-COVERAGE row (114) updated.

## ADR-380 — Record I/O options (rule 113, Wave 5 Slice 2)

**Context.** TR 25.084 rule (113) defines record I/O options: `IGNORE`, `SET`, `LOCATE`, `NOLOCK`, `UNLOCK`, `EVENT`. Prior implementation served only `KEY`/`KEYTO`/`KEYFROM` for keyed/direct files via `.dat` + `.kix` sidecar (ADR-367).

**Decision.** Implement evidenced options per Gate 0 (Y33-6003 evidence):
- `IGNORE(n)` on READ: skip n records. Sequential uses `fseek` by `n * record_size`; keyed advances `current_idx` in the in-memory index. Works for sequential (all types) and keyed (CHAR only; FIXED BIN keyed read has pre-existing bug).
- `SET(p)` on READ: stores internal record buffer address into POINTER p. Valid only until next I/O on same file (documented limitation).
- `LOCATE(v)` on WRITE: writes from BASED variable's buffer. Scalar works; structure LOCATE diagnosed (deferred to Wave 3).
- `NOLOCK`/`UNLOCK`: accepted syntactically; `UNLOCK` is a no-op for single-threaded sidecar model.
- `EVENT(ev)`: reuses task EVENT ABI (ADR-234); `pli_event_reset` before I/O, `pli_event_complete` after.

**Limitations.** Keyed `IGNORE` works for CHAR records; FIXED BIN keyed read has a pre-existing bug (not introduced here). Structure `LOCATE` diagnosed. `SET` pointer lifetime is until next I/O. `NOLOCK`/`UNLOCK` are no-ops without threading.

**Consequences.** New runtime entry points in `rt_file.c`: `pli_record_skip_keyed`, `pli_record_position_keyed`, `pli_record_read_keyed_next_{fixed,float,char,bit}`. Added to `pli_rt_abi.def`. IRGen `emitRecordReadKeyed` updated for IGNORE with/without KEY. Tests: `record_ignore.pli`, `record_ignore_keyed_char.pli`, `record_set.pli`, `record_locate_simple.pli`, `bad_record_*.pli`. GRAMMAR-COVERAGE.md row (112),(113) updated.

## ADR-381 (originally remote ADR-381) — BIT(n>64) value-width-independent, padding-safe comparison

**Context.** `BIT(n)` for n > 64 could not be compared except by truncation to
the low 64 bits (ADR-275). `bitLitToU64` rejected widths above 64, so wider
values either failed to compile or compared only their low 64 bits. Padding bits
in the final storage byte are indeterminate (ADR-283) and must not affect
equality or ordering.

**Decision.** Retain the packed byte-buffer representation `[ceil(n/8) x i8]`
with no i128 shortcut and no big-number type. For `BIT` comparisons of any
width, when either operand exceeds 64 bits, emit addresses of both packed
buffers and call the platform-agnostic runtime helper `pli_bit_cmp(ptr a, ptr b,
i64 nbits) -> i32`, which compares full bytes except the last and masks the
padding bits of the final byte with `0xFF << (8 - (n mod 8))` (or `0xFF` when
n is a multiple of 8). The n <= 64 path is unchanged. `BIT` comparison in sema
requires matching widths; mismatched widths are diagnosed with (117). `BIT(0)`
and `BIT(-1)` are diagnosed with (18).

Numeric precision evaluation (no representation change): `FIXED DECIMAL` remains
a scaled i128 (ADR-284, ADR-289); values beyond that range are outside
applicable scope for this dialect and keep existing diagnostic behaviour. No
big-number type is introduced. Output width keeps the existing cap (ADR-293).


## ADR-382 (originally remote ADR-382) — DISPLAY ... EVENT completes the named event on finish (rule 114)

**Status.** Accepted.

**Context.** Rule (114) permits `DISPLAY ( expression ) [ REPLY ( reference ) ]
[ EVENT ( reference ) ] ;`. The compiler already served scalar DISPLAY and
DISPLAY ... REPLY, but the EVENT option was not parsed, so a program that
signals a waiting task from a DISPLAY statement could not be written. The
shared event-completion ABI (`pli_event_complete`) already existed for
asynchronous CALL.

**Decision.** `parseDisplay` now accepts `REPLY (...)` and `EVENT (...)` in
either order, at most once each, sharing the existing `Stmt::eventRef` /
`HStmt::eventRef` fields (already lowered by `hir.cpp` and traversed by
`sema.cpp`). Sema type-checks `eventRef` as an EVENT variable or element,
citing (114). IRGen calls `pli_event_complete(taskEventAddr(...))` after the
value is written and any REPLY read, so a waiting task observes the fully
completed display. No runtime change. Rule (113) record-I/O EVENT stays
diagnosed; only the (114) DISPLAY EVENT option is served.

**Consequences.** `tests/core/display_event.pli`, `tests/core/bad_display_event.pli`,
`tests/driver/display_event.sh`, and `tests/ir/display_event.pli` pin the
behaviour and lowering. GRAMMAR-COVERAGE row (114) updated.


## ADR-383 (originally remote ADR-383) — DEFINED structure overlays (rule 24): storage-size and alignedness model

**Context.** TR 25.084 rule (24) defines the `DEFINED` attribute for whole-base
overlays (`Y DEFINED X`), subscripted bases (`Y DEFINED X(...)`), and `POSITION`
string overlays. The prior implementation accepted scalar and array overlays
when the item and base had the same storage size, but diagnosed any structure
overlay as "not implemented in this stage" even when the types were identical.
IBM Enterprise PL/I (Y33-6003-0:7936-8075) requires that a structure overlay
(redefining a record layout over another variable's storage) is valid when:
1. The item and base agree in ALIGNED/UNALIGNED.
2. The item's storage size fits within the base's storage size (containment).
3. The base is in the same or an enclosing scope (cross-procedure DEFINED
   stays diagnosed per ADR-048).

**Decision.** Extend the whole-base overlay branch in sema to accept structure
overlays under the above constraints:

1. If the item has no explicit structure members (e.g., `DECLARE 1 VIEW DEFINED BASE;`)
   it inherits the base's structure type (same-type view).
2. If the item declares its own structure, the two structures may differ in
   shape provided:
   - `item.ty.unaligned == base->ty.unaligned` (alignedness agreement).
   - `typeStorageBytes(item.ty) <= typeStorageBytes(base->ty)` (size containment).
3. A scalar or array item over a structure base (or vice versa) is still
   diagnosed — POSITION string overlay remains CHARACTER-only.
4. The cross-procedure restriction (`DEFINED across an enclosing procedure`)
   remains.

A new helper `typeStorageBytes(Type)` computes the storage size in bytes for
scalars, arrays, structures (aligned and packed), and unions, mirroring the
LLVM layout emitted by `IRGen::llvmTy` (ADR-037, ADR-169). An `aligned`
structure pads each member to its natural alignment and adds tail padding to
the struct alignment; an `UNALIGNED` structure is packed with no padding; a
`UNION` is a byte array sized to the largest member (ADR-202). The helper
returns -1 when the size cannot be determined at compile time (runtime extent,
VARYING, POINTER/OFFSET/AREA/ENTRY/VOID leaf), causing the overlay to be
diagnosed.

The existing IRGen paths (`addressOf` for `definedBase` symbols, member
access via `structMemberGEP` through the item's type) already work for
structure overlays without allocation changes — verification confirmed that
`view.x` lowers to a GEP off the base's address with no `alloca` for `view`.

**Consequences.** New tests: `tests/core/defined_struct_view.pli` (same-type
overlay), `tests/core/defined_struct_view_diff.pli` (different shapes, same
size, packed), `tests/core/bad_defined_struct.pli` (negatives: size mismatch,
alignedness mismatch, scalar base too small), `tests/ir/defined_struct_view.pli`
+ `.check` (IR pin). GRAMMAR-COVERAGE.md row (24) updated to "M2" (served)
with the new tests and ADR-383 cited. `guides/programming.md` example added.
Cross-procedure DEFINED stays diagnosed; lifting it requires frame-lifetime
work ("parent frame", Wave 3 group 3).


## ADR-384 (originally remote ADR-384) — STATIC INITIAL requires compile-time constants (rules (23),(26))

**Context.** TR 25.084 rule (23) gives `STATIC` variables program-lifetime
storage: allocated once, retained across procedure activations, recursion, and
nested-block re-entries. Y33-6003 (init semantics) initialises such storage as
part of program preparation, so an `INITIAL` itemlist for a STATIC variable
must be computable before the program runs. Until this change, `STATIC
INITIAL` itemlists were folded wherever the existing sides happened to be
constant, but a side with a runtime expression silently produced a wrong or
possibly non-restartable initialization — the compiler accepted it and could
not build a valid global initializer.

The same audit found two adjacent gaps:

1. `STATIC` declared *inside* a `BEGIN` block or an `ON` unit (a nested
   activating scope) — its storage must outlive block activations, which the
   stage's global-per-declaration model does not tie to, so it was accepted
   with procedure-level scope falling out by accident.
2. `VALUE` on a `STATIC` variable — the VALUE machinery (ADR-108) treats the
   constant as an autonomous name; grafting it onto program-lifetime storage
   conflicts with how the write checker binds targets.

**Decision.** Enforce the compile-time-constant requirement in sema, at each
place an `INITIAL` itemlist is expanded and stored (`initElems`, `initExpr`):

1. A new helper `Sema::isConstantExpr(Expr*)` classifies what a STATIC
   initializer may contain: numeric, character, and BIT literals plus signed
   unary forms. Anything else is diagnosed within that scope's typing.
   `Sema::checkStaticConstants` runs it over each expanded `INITIAL` list so
   every call site shares one message and one rule citation.
2. Every `INITIAL` expansion for a variable with static storage (`STATIC`, or
   `EXTERNAL`, whose storage is program-lifetime too) runs the helper per
   element and per scalar; a non-constant side is diagnosed
   "STATIC INITIAL requires constant expressions" with rule citation
   `(23),(26)`. `VALUE` on a variable carrying the explicit `STATIC`
   attribute is diagnosed with rule `(23)`; a plain `EXTERNAL` variable with
   `VALUE` keeps the homogeneous ADR-108 path it had before this decision.
3. `STATIC` in a nested block (`BEGIN` body, `ON` unit body) is
   diagnosed — not warned — "STATIC in a nested block is not implemented in
   this stage" with rule citation `(23)`. A warning would leave a declaration
   whose storage silently becomes a procedure-level global; the semantics the
   source asked for (per-block lifetime) cannot be served, and declining
   loudly is the only honest answer. A `STATIC` `AREA` (rule (20)) is exempt:
   its region is whole-program static storage regardless of declaring scope,
   which `emitGlobals` already serves, so `tests/core/area_static.pli` keeps
   working unchanged.
4. Folded constant expressions keep working and are the accepted form:
   `INITIAL(5+3)` on a scalar STATIC arrives already folded (ADR-240) and
   stays accepted; the check runs after folding.
5. `CLOSE FILE(f) IDENT(expr)` (rule (103), implementation-dependent) is
   parsed and discarded with no AST or HIR field: the option has no shape
   anywhere in the tree, so later stages cannot accidentally observe it.

**Consequences.** New and updated tests: `tests/core/static_folded_const.pli`
(scalar STATIC with folded expression initializers runs PASS),
`tests/core/bad_static_initial.pli`, `tests/core/bad_struct_static.pli`,
`tests/core/bad_array_static.pli` (all rejected), and
`tests/core/bad_static_nested.pli` rejected for STATIC inside a `BEGIN`
block. `STATIC` in a nested block, a `VALUE` on `STATIC`, and non-constant
`STATIC INITIAL` now all fail compilation instead of producing storage the
runtime cannot honour. GRAMMAR-COVERAGE.md rows (23), (26), (42), (91),
(100)-(103) updated accordingly. Lifting the nested-block restriction needs
program-lifetime storage keyed on declaring scope, not procedure (same bullet
as the "parent frame" work planned in Wave 3 group 3); supporting
expression-valued `INITIAL` on STATIC arrays is a later fold-user extension.

---

## ADR-385 — F(w,d,s) scale factor in edit-directed I/O (rules (50),(108))

**Context.** The third operand of the `F` format item (`F(w,d,s)`) is a scale
factor `s`: the value is multiplied by `10^s` before formatting on output, and
divided by `10^s` after parsing on input (Y33-6003-0 §15748–15754). The
implementation already served `F(w,d)` without the scale factor; the scale
factor was accepted in the parser but not applied in the runtime formatters.

**Decision.** Apply the scale factor in both PUT EDIT and GET EDIT paths:

1. Parser: `parseFormatItemInto` already parses the optional third operand
   `s` into `HFormatItem::s` (an `HExprP`). No change needed.
2. IRGen (`emitPutEditItem` / `emitGetEditItem`): when `f.s` is present,
   evaluate it at runtime and pass the scale factor to the runtime
   formatters via new entry points:
   - `pli_put_edit_float_scaled` / `pli_put_edit_fixed_scaled` for output
   - `pli_get_edit_num_scaled` for input
3. Runtime (`rt_edit.c`): implement the scaled variants:
   - `pli_put_edit_float_scaled`: multiply the value by `10^fscale` before
     calling the unscaled formatter.
   - `pli_put_edit_fixed_scaled`: adjust the declared scale by `fscale`
     (positive `fscale` multiplies the value; negative `fscale` increases
     the declared scale) then call the unscaled formatter.
   - `pli_get_edit_num_scaled`: parse the field, multiply by `10^fscale`,
     return the scaled `double` for the caller to convert.

**Consequences.** Tests `edit_scale.pli` and `format_scale_value.pli` pass
with positive and negative scale factors. GRAMMAR-COVERAGE.md row (44)–(55)
updated. The `E(w,d,s)` scale factor uses the same mechanism via
`pli_put_edit_float_e_scaled`.

---

## ADR-386 — OPEN options classification (rules (100),(101))

**Context.** TR 25.084 rule (101) lists the valid OPEN options. The compiler
must classify each as operational (affects runtime behavior), implementation-
dependent (accepted but no specified effect), or excluded (diagnosed).

**Decision.** Classification of OPEN options in this compiler:

| Option | Classification | Implementation |
|--------|----------------|----------------|
| `FILE(f)` | Required | Slot lookup, passed to runtime |
| `TITLE('name')` | Operational | File path for `fopen`/`open` |
| `INPUT` / `OUTPUT` / `UPDATE` | Operational | Mode for `fopen` (`r`, `w`, `r+`) |
| `STREAM` / `PRINT` | Operational | Selects stream I/O path |
| `RECORD` / `SEQUENTIAL` | Operational | Selects record I/O path |
| `KEYED` / `DIRECT` | Operational | Keyed record I/O via `.dat` + `.kix` |
| `IDENT(expr)` | Implementation-dependent | Expression evaluated for side effects, result discarded |
| `LINESIZE(expr)` | Operational | Stored per-file, auto-wraps stream output at column |
| `PAGESIZE(expr)` | Operational (partial) | Stored per-file, page counter tracked; ENDPAGE condition not implemented |
| `ENVIRONMENT(...)` | Excluded (diagnosed) | Not a valid OPEN option per TR 25.084; valid only on `DECLARE FILE` (rule 39) |

The `IDENT` option evaluates its argument expression at runtime (so side
effects like function calls occur) but discards the result. This matches the
"implementation-dependent user label" semantics: the standard imposes no
requirement on what the implementation does with the value.

**Consequences.** Tests `open_ident.pli`, `open_linesize.pli`,
`open_pagesize.pli`, `open_linesize_pagesize.pli`, `close_ident.pli`,
`bad_open_environment.pli` pass. GRAMMAR-COVERAGE.md row (100)–(103) updated.

---

## ADR-387 — RESERVED attribute as IBM Enterprise extension

**Context.** TR 25.084 rule (15) lists the valid data attributes. `RESERVED`
is not among them. IBM Enterprise PL/I supports `RESERVED` to reserve storage
without initialization (similar to omitting `INITIAL` but explicitly marking
the intent). The parser currently accepts it and diagnoses combination with
`INITIAL`/`VALUE`/`INITIAL(CALL)`.

**Decision.** Accept `RESERVED` as a documented IBM Enterprise extension.
Record it in the Extensions table in GRAMMAR-COVERAGE.md. It has no codegen
effect (storage is already uninitialized by default in this implementation).

**Consequences.** Added to GRAMMAR-COVERAGE.md extensions table with test
references `reserved_test.pli`, `bad_reserved_initial.pli`. No TR 25.084
conformance claim for this feature.

## ADR-388 — A nonpositive format iteration count skips the group (supersedes ADR-376)

**Context.** ADR-376 decided that a negative format iteration count is an
error: a literal negative count was diagnosed at compile time with rule (47)
and a runtime negative count raised ERROR. That decision rested on the
repository carrying no Y33-6003 text for the negative case — the text was
found later, in `docs/WAVE1-FORMAT-ITERATION-ISSUES.md`, which quotes
Y33-6003-0 §4.7 (lines 15675-15690): "a repetition factor ... the expression
is evaluated once ... if the value is zero or negative, the format item is
skipped". GRAMMAR-COVERAGE row (44)-(55) already states the rule this way
("a nonpositive count (≤0) skips the group per Y33-6003-0 §15675-15690")
and names `format_repeat_negative.pli` and `format_repeat_zero_neg.pli` as
the covering tests.

The implementation had drifted from that: the negative count was diagnosed
at compile time and raised ERROR at run time, so the two covering tests
could not pass. The test that pinned ADR-376's behaviour,
`bad_edit_iter.pli`, had also been renamed to
`bad_format_repeat_nonint.pli` with its body changed to a non-integer
count, so the negative case lost its coverage.

**Decision.** A nonpositive repetition count skips the group, per
Y33-6003-0 §4.7. A literal negative count is no longer diagnosed at compile
time, and a runtime negative count no longer raises ERROR — it skips, like a
zero count. Only a non-integer count is diagnosed, with rule (47). This
supersedes ADR-376.

**Consequences.** `tests/core/format_repeat_negative.pli` and
`tests/core/format_repeat_zero_neg.pli` cover the negative and zero skip
cases; `tests/core/bad_format_repeat_nonint.pli` pins the non-integer
diagnostic; `tests/core/format_repeat_live.pli` covers the variable, nested
and call-count repeats. GRAMMAR-COVERAGE row (44)-(55) already states this
rule and needs no change.

---

## ADR-389 — Hidden extents ride only `*` axes; dynamic parameter bounds evaluate at entry

**Context.** Extending `*` parameters to dynamic later axes (row (12),(13),
`dynamic_later_axis.pli`) initially threaded a hidden i64 for every axis with
a runtime bound, not just the `*` axis. Caller and callee disagreed about how
many hidden arguments a parameter carried: `emitCall` pushed one per
adjustable/dynamic axis while the callee signature was built from a different
set, and `dyn_param_lower.pli` crashed in `getArg() out of range`. The
convention also contradicted ADR-117's "one hidden value per `*` extent".

**Decision.** A hidden i64 extent exists only for an `adj` (`*`) axis — one
per such axis. Axes whose bounds are runtime expressions (dynamic or dynamic
lower bound) carry no hidden argument; the callee evaluates the declared
bound expressions once at entry (`recordDynParamUbs`), exactly like a local
AUTOMATIC array. Multi-entry thunks forward one hidden extent per `*` axis
and synthesize `undef` only for a union parameter the thunk does not own.

**Consequences.** Caller and callee signatures are built from one rule
(`isAdjustable` checks `d.adj`), so the crash is gone; `dyn_param_lower.pli`,
`dynamic_later_axis.pli`, and `dynamic_later_axis2.pli` pin single-axis and
multi-axis lowering, including forwarding through a thunk. ADR-185's
"Rejected" note about per-axis hidden extents still holds: `*` stays
first-axis-only, and later axes remain dynamic-bound, not `*`.

---
## ADR-390 — Character PICTURE variables stay diagnosed (rule 19)

**Context.** TR 25.084 rule (19) covers the PICTURE attribute. Row (19) in
GRAMMAR-COVERAGE.md serves numeric PICTURE variables via ADR-290 (the
declaration is a `CHARACTER(width)` value with the template, formatted
through the shared runtime picture interpreter). Character PICTURE
variables (`PICTURE 'A...'`, `PICTURE 'X...'`) are diagnosed at
`sema.cpp:1831` with rule (19): "character PICTURE variables are not
implemented in this stage". The numeric picture formatter does not cover
character classes, so serving them would require a separate character
picture interpretation path in IRGen — that is an extension, not TR
25.084 rule-19 scope.

**Decision.** Keep character PICTURE variables diagnosed with rule (19)
at `sema.cpp:1831`. No codegen path is added. `tests/core/bad_picture_char.pli`
pins the diagnostic.

**Consequences.** No GRAMMAR-COVERAGE.md extensions row (this is not a
served feature). Serving character pictures later requires a new ADR,
a character-picture interpretation path in the runtime picture
formatter, and IRGen lowering; it is out of TR 25.084 scope until then.

---
## ADR-391 — PICTURE scaling factor F(n) stays diagnosed (rule 19)

**Context.** TR 25.084 rule (19) covers the PICTURE attribute. Row (19)
in GRAMMAR-COVERAGE.md serves numeric pictures including digit/point,
suppression, insertion, sign, credit/debit, overpunched, exponent and
sterling classes via ADR-209/274/288/293. The `F(n)` scaling factor is
diagnosed at `sema.cpp:1836` with rule (19): "the PICTURE scaling factor
F(n) is not implemented in this stage". Serving it would require the
picture interpreter to apply a 10^n scale to the formatted value on both
input and output paths, plus scale handling in arithmetic conversion —
an extension beyond the served numeric-picture subset.

**Decision.** Keep `F(n)` diagnosed with rule (19) at `sema.cpp:1836`.
No codegen path is added. `tests/core/bad_scaled_picture_scale.pli` pins the diagnostic.

**Consequences.** No GRAMMAR-COVERAGE.md extensions row. Serving `F(n)`
later requires a new ADR, scale handling in the picture formatter and in
FIXED/PICTURE conversion (`convert()`), and is out of TR 25.084 scope
until then.

---
## ADR-392 — Gate 0 closure: scan-attested acceptance and unrecoverable-report-text policy

**Context.** The wave 6 audit left six *print-source gates* open because the
1968 Vienna OCR scan (`references/TR25.md`) is damaged at exactly those
points, and the printed report is not available: rule (65) alternatives,
rule (113) option inventory, rule (115) middle alternative, the
`compoundend [procedure-optionslist]` placement (§2.3.2.2), rule (150)
comment repetition, and the §2.3.1 delimiter-quote ambiguity. The audit
refused a full-conformance claim while they stayed open.

**Decision.** Close each gate by its recoverable evidence:

- §2.3.2.2 — the scan itself prints `END [ procedure-optionslist ] ;`, and
  the alternative reading (bracket moved to the procedure clause) is the
  conjecture. Serve the scanned form: an END clause accepts the compoundhead
  option set (`OPTIONS(...)` / `RECURSIVE` / other words warned with rule (5))
  as metadata with no runtime effect (`end_options.pli`,
  `bad_end_options.pli`). If the printed report is ever recovered and
  disagrees, this acceptance is reverted — it is a single, contained change
  at `parser.cpp:parseEndOptions`.
- Rule (65), rule (115) — the remaining bracketing/alternative cannot be
  settled by any available source (the report's own cross-check for (115) is
  negative). Every recovered form is served; nothing is conjectured. This is
  a source-availability limitation of the report text, not a compiler
  behavior gap.
- Rule (113) — Y33-6003 (the semantics specification the report validates
  against) is the authority for the option matrix; all evidenced forms are
  implemented and tested.
- Rule (150), §2.3.1 — the comment and quote behavior is fully served and
  attested; what was lost is notation detail in the printed production, not
  behavior.

**Consequences.** GRAMMAR-COVERAGE.md's Gate 0 table records these as
resolutions; the compiler serves every recoverable TR 25.084 form and
diagnoses (never silently accepts) what cannot be recovered. A
full-conformance claim now rests on the scanned report text, with the
§2.3.2.2 placement the one judgement call, recorded here.
---

## ADR-393 — Lowercase identifier-derived symbol names in bitcode/object code

**Context.** The lexer folds every identifier to upper case at tokenization
(`src/lexer.cpp:146`), so all PL/I names (procedures, variables, ENTRY
names) reach sema and IRGen in upper case. Consequently the LLVM symbol
names emitted for external linkage (`@NAME`), globals (`@pli_g_NAME`),
stack slots (`%NAME.addr`, `%NAME.ptr`), and entry aliases
(`@PLI_PARENT$NAME$entry$ENTRY`) all carried upper-cased identifier
segments. C codebases conventionally use lowercase for external symbols, so
the default upper-cased convention made interoperating with C require
explicit `EXTERNAL('lowercase')` on every declaration (ADR-021's rejected
option "blindly lower-casing every imported symbol" was rejected because it
would make upper-case C functions unreachable).

**Decision.** Keep the lexer's upper-case fold (it is load-bearing for
case-insensitive PL/I identifier matching, keyword literals, built-in
comparisons, and PUT DATA name labels). At the ~10 choke points where a
user identifier is embedded into an LLVM-facing symbol, fold only the
identifier segment to lowercase via a new helper `pli::extSymbol()`:

- `sema.cpp:472-478` — variable `irName` bases (`%x.ptr`, `@pli_g_x`,
  `%x.addr`)
- `sema.cpp:579-588` — procedure `irName` (`@x` external, `@PLI_parent$x`
  internal); warn if the folded name starts with `pli_` or `rt_pli_`
  (runtime namespace collision)
- `sema.cpp:1787` — ENTRY `irName` (`@x` default, `@exact` via `EXTERNAL`)
- `sema.cpp:2077` — EXTERNAL variable `irName` (`@pli_g_x`, always prefixed)
- `irgen.cpp:6025` — entry alias `aliasFor` (`PLI_parent$x`)
- `irgen.cpp:6673` — `entryIrName` (`@PLI_parent$x$entry$e`)
- `irgen.cpp:6412` — return-value cell (`%x.bv`)

`EXTERNAL('ExactSymbol')` continues to spell the exact C symbol (uppercase
C functions stay reachable). PUT DATA output names and diagnostic messages
keep the upper-cased internal fold. The preprocessor has its own independent
`upper()` fold and is unaffected.

**Consequences.** Bitcode/object symbols are lowercase (`@add_one`,
`@pli_g_counter`, `%x.addr`, `%v.bv`, `@PLI_test$add_one`) matching the
usual C convention; no keyword/builtin sweep needed; ~40 IR `.check` files
regenerated; `tests/core/c_call_pli_abi.c` updated to lowercase externs;
`tests/driver/struct_mirror.sh` updated; new ADR supersedes ADR-021's
rationale for the default-name convention. Rule (42) coverage updated.
Reserved-prefix warning test added (`tests/driver/bad_pli_prefix.sh`).

**Rejected.** Flipping the lexer to `tolower` (would break ~620 keyword
and builtin comparison sites, change PUT DATA output, regenerate all
goldens); removing the fold entirely (breaks case-insensitive matching).

---
## ADR-394 — Remove the unused `--clang` driver escape hatch

**Context.** ADR-225's decision kept `--clang` parsed into `clangPath` but
undocumented and uninvoked — a hidden escape hatch reserved for debugging,
while compile and link run fully in-process (`src/main.cpp:602`, parse arm
`src/main.cpp:669-670`). The variable was set in the parse branch and never
read anywhere; no test, usage text, or code path referenced it. It survived
only as dead, debug-only state.

**Decision.** Remove `--clang` and its backing `clangPath` variable from the
driver CLI. `--clang` now falls into the unknown-option error path
(`src/main.cpp:795-798`), so `pli --clang` exits nonzero with
"unknown option --clang". `--clang` was never part of `usage()` help text,
so help output is unchanged.

**Consequences.** `clangPath` declaration, parse arm, and the escape-hatch
comment block are deleted from `src/main.cpp`. ADR-224 and ADR-225 are not
edited (immutable ADRs); this ADR supersedes ADR-225's `--clang` statement
(lines 6874-6875). All other CLI variables remain read; the tested,
ADR-backed debug options (`-v`, `--keep-ll`, `--print-hir`, `--print-facts`,
`--no-range-facts`, `--warn-unset`, `--remark-library-calls`,
`--no-memory-effects`) are untouched.
## ADR-395 — True cross compiler: embed all three OS sysroots, --sysroot, -target

**Context.** pli previously embedded only the host OS's link sysroot, so a
single binary could not target other OS families. Cross-compilation needed
host toolchains and sidecar sysroots.

**Decision.** Embed musl (multi-arch: x86_64 + aarch64), mingw, and macOS
.tbd stubs in every build under arch-prefixed logical paths
(`x86_64/libc.a`, `aarch64/libc.a`, bare paths for mingw/sdk). Add
`-target`/`--target` as aliases for `--triple`, and `--sysroot <dir>` to
override the embedded set with a user-provided directory using the same
logical layout. User sysroots are never deleted; embedded temp dirs only
when owned. Missing files under a sysroot fail the link with "incomplete
sysroot". `embeddedSysrootName()` reports the combined set as "multi".
Runtime blob selection matches by arch + OS family so musl targets reuse
the linux runtime blob.

**Consequences.** ELF link recipe uses `arch + "/..."` logical paths. All
three sysroot sets travel inside pli(.exe). `--sysroot` replaces the
embedded set entirely and validates directory existence and required files.


## ADR-396 — Vendored Darwin runtime bitcode + lldMachO on Windows (macOS cross-output)

**Context.** macOS cross-compilation (--triple arm64/x86_64-apple-macosx...) was
unreachable from non-macOS hosts because the Darwin runtime blob was absent;
PLI_CROSS_BITCODE cannot compile it for Apple without the SDK; IRGen forced
rm64-apple-macosx15.0; ld64.lld rejects -arch aarch64; the embedded-blob
selector could silently fall back to the host blob; lldMachO was omitted on
Windows despite shipping in the pinned static LLVM.

**Decision.** Vendor prebuilt Darwin blobs under
platform/darwin-runtime/{arm64,x86_64}/ (built on macOS with the pinned LLVM
23.1.3 + Xcode SDK, checked in as release data), embed them in every build like
the sysroots (ADR-395), add a source-hash freshness gate (over 
untime/
sources, not .bc bytes) with an escape hatch (PLI_ALLOW_STALE_DARWIN_RUNTIME),
enable lldMachO where the LLVM ships it (Windows included) without breaking
builds that lack the Mach-O driver (PLI_HAVE_LLD_MACHO capability gate), preserve
the user's Apple triple, normalize -arch aarch64 -> rm64, and make the blob
selectors refuse to fall back to a host blob for Darwin.

**Consequences.** macOS user programs link on any host with no Apple SDK; future

untime/ changes require regenerating the Darwin blobs on macOS (gate enforces);
builds whose LLVM ships the Mach-O driver link lldMachO (Windows included),
builds that lack it keep today's state with a clearer diagnostic; binary size grows
## ADR-397 — Platform-independent portable runtime blob

**Context.** RT_PORTABLE_SRCS contained rt_fiber_asm.c (per-arch inline
module assembly), so the "portable" blob was compiled once per target triple
and embedded N times, and IRGen triple-checked it against the target, blocking
reuse of a host-compiled blob for cross targets. RT_SPIN_PAUSE used
__builtin_ia32_pause() directly in rt_sched.c/rt_sync.c, and rt_math.c carried
a _WIN32 __imp_* override block, so the portable TUs were not actually
target-independent.

**Decision.** Move rt_fiber_asm.c, the spin-pause hint (as pli_plat_pause())
and the MinGW __imp_* overrides into the platform TU set (RT_PLATFORM_SRCS).
Compile and embed the portable blob exactly once (default host target). Override
both data layout and target triple on the parsed portable module in
IRGen::linkRuntimeBitcode and drop the arch/OS mismatch check. Make cross
bitcode generation unconditional (remove PLI_CROSS_BITCODE), embedding all four
platform blobs by default. Vendor only pli_rtplat.bc for Darwin (drop
pli_runtime.bc, since the portable blob is now universal).

**Consequences.** One universal portable blob; pli stays hermetic (no external
runtime files, OS libs only); pli emits for any supported target from any
supported host. Custom platforms gain four seam symbols (pli_fiber_switch,
pli_fiber_start, rt_fiber_unsupported, pli_plat_pause). Binary size grows by
always embedding all four platform blobs, offset by embedding the portable blob
once instead of N times. rt_fiber_unsupported moves to the platform TU.

**Rejected.** SPIR-V/universal IR: cannot represent pli_plat_* seam calls or
fiber context-switch assembly; deferred to a future ADR-gated extension. Keeping
per-target portable blobs: defeats the goal. Keeping PLI_CROSS_BITCODE opt-in:
would leave some hosts unable to emit for all targets.

## ADR-398 — Compiler platform seam under src/platform/

**Context.** Host-specific compiler code lived in portable TUs: `src/memfd.cpp`
branched on `__APPLE__`/`__linux__`/`_WIN32`; `src/main.cpp` carried the
`pathListSeparator()` `_WIN32` branch and a `#if !defined(_WIN32)` static
system-dir block; Windows-only stubs lived in `src/win/`. Adding a host meant
editing portable files.

**Decision.** Move host-specific compiler code behind
`src/platform/pli_platform.h`; select exactly one host TU by
`CMAKE_SYSTEM_NAME` (`windows/`, `posix/` for Darwin+Linux, `unsupported/`).
Move `src/win/*.c` to `src/platform/windows/`. Portable compiler TUs contain
no host preprocessor branches; `src/platform/` is the only place host code
lives. The seam takes `std::string_view` and stays free of LLVM types.

**Consequences.** A new host adds a folder and a CMake branch; portable TUs
stay untouched. The seam surface is small: path-list separator, static system
dirs, and anonymous-fd blobs for the in-process lld link. `memfd.{h,cpp}` are
deleted. The runtime seam (`runtime/platform/`) is unchanged; this is the
compiler-side counterpart. ADR-372's Windows blob decision still holds; only
its file location moved.

**Rejected.** Keeping `#ifdef` branches in portable TUs; per-OS folders for
Darwin/Linux (the `posix/` family matches `runtime/platform/posix` and keeps
the shared separator/dir logic in one file); a compile-time macro for the
separator (a function keeps host detection out of portable TUs).

## ADR-399 — No cross-OS platform-blob fallback

**Context.** `selectPlatformForTarget` matched the host blob by arch alone
when no per-target blob was embedded. A Windows build with no Linux blob (the
normal state when the host has no Linux headers) therefore merged the Win32
platform TU into an ELF target: lld then failed on `GetSystemInfo`,
`InitializeCriticalSection`, `_popen`, and the rest of the Win32 CRT instead
of reporting the missing runtime. The Darwin path already refused this
fallback (ADR-396), but Linux/Windows did not. The same class of bug affects
the two Windows CRT environments: an MSVC blob cannot satisfy a MinGW link.

**Decision.** The platform selector matches arch + OS family, and for Windows
also the environment (MSVC vs MinGW; an unspecified environment accepts
either). If nothing matches it returns null and IRGen reports "no embedded
platform runtime for target ..."; it never falls back to the host blob from a
different OS. Cross-compiling to a target whose platform blob was skipped is a
build-configuration gap, not a reason to link the wrong ABI.

**Consequences.** A host that skipped a target's platform TU now gets a clear
diagnostic, and the cross tests SKIP that target instead of failing in lld or
producing a binary with host-only symbols. Building the target's blob still
requires its headers (or a Linux/Docker build for the cross blobs); this ADR
does not make a headerless build a cross compiler. `platform_blob_select.sh`
guards the selector.

## ADR-400 — Vendored prebuilt Linux x86_64 platform blob for cross-compilation

**Context.** ADR-399 made cross-compilation to Linux fail cleanly with
"no embedded platform runtime" on hosts without Linux system headers (e.g.
Windows, where `clang -target x86_64-linux-gnu -c` cannot find `<stdio.h>`).
The fix was correct but incomplete: cross-compilation still did not produce a
working binary. Users needed Docker, a Linux host, or committed prebuilt
bitcode to actually cross-compile.

**Decision.** Commit a prebuilt `x86_64-unknown-linux-gnu` platform blob at
`runtime/platform/posix/vendored/x86_64-unknown-linux-gnu/pli_rtplat.bc` (built
on Linux with the same LLVM version as the host build). CMake always embeds it:
when the cross-compile probe for `x86_64-unknown-linux-gnu` fails, the vendored
blob is copied into place instead of skipped. `embedded_runtime.cpp` includes
the corresponding `.inc` unconditionally, and IRGen overrides the platform
module's target triple to the link-time target so the gnu-triple blob links into
musl/gnu/etc. targets.

**Consequences.** `pli -target x86_64-unknown-linux-gnu|musl` now compiles and
links correctly from Windows (and any host without Linux headers). Other
skipped targets (aarch64 Linux, Windows ARM, macOS on non-Apple hosts) still
get the ADR-399 diagnostic. The vendored blob is a per-target platform blob
(ADR-397): it adds binary data to the repository but no external dependency,
and it is rebuilt from source whenever the target's headers are available. The
no-cross-OS-fallback rule of ADR-399 is unchanged: `selectPlatformForTarget`
never reuses a host blob from a different OS.

## ADR-401 — Fixed-size boxes for the platform lock types

**Context.** ADR-397 embeds one portable runtime blob, built once on the host,
and links it with the platform blob of any target. The portable TUs embed the
platform's mutex, condvar, and once types by value (`rt_worker.mu`/`cv`,
`rt_lock`, `rt_cond`, `pli_rt_once`), but those native types differ in size:
a Windows `CONDITION_VARIABLE` is 8 bytes and a `CRITICAL_SECTION` 40, while a
POSIX `pthread_cond_t` is 48 and a `pthread_mutex_t` 40. The portable blob was
compiled with host headers; the platform blob calls into the same fields using
target headers. Cross-compiling from Windows to Linux therefore made
`pthread_cond_init` write 48 bytes into an 8-byte field: it overwrote
`parked`, `ran_recently`, `last_wake_us`, and `id`, then the next worker's
`local`/`ready` queue heads. Fiber task programs segfaulted in
`rt_worker_loop` with a queue pointer of `0xffffffffffff` (a musl condvar
internal). The legacy OS-thread model never touches those fields, so it passed.

**Decision.** `runtime/platform/pli_rt_plat.h` defines `pli_mutex`,
`pli_cond`, and `pli_once` as 64-byte, 16-byte-aligned unions with the native
type as member `native` at offset 0 and a byte array that fixes the size. The
platform TUs take `&x->native`; `PLI_ONCE_INIT` is a braced initializer for the
box. Static asserts enforce `sizeof(box) == 64` in the shared header and
`sizeof(native) <= 64` in each platform TU, so an oversized native type fails
the build instead of corrupting memory. The box size is the ABI shared by host
and target; the native object is always at offset 0, which also keeps the
vendored ADR-400 blob compatible (its functions receive the box address).

**Consequences.** A host-built portable blob can be linked with any target's
platform blob without layout surprises, including the prebuilt Linux blob. The
cost is 64 bytes per embedded lock/cond/once instead of the native size, which
grows `rt_worker` and the task runtime state but not per-task data. Portable
TUs still name only the seam types and contain no host branches.

**Rejected.** Building the portable blob per target: defeats ADR-397 and
multiplies the embedded blobs. Storing pointers to heap-allocated native
objects: adds allocation and failure paths, and changes the static
`rt_worker` array's initialization. Avoiding locks by value in `rt_lock`/
`rt_cond`: those types are the fiber scheduler's own state and must stay
embeddable.

## ADR-402 — EXTCASE option: external symbol casing

**Context.** z/OS 6.2 `ENTRY ... OPTIONS(EXTCASE(LOWER|ASIS|UPPER))` (and the
`EXTCASE` attribute on external names) controls the casing of the generated
external symbol. The compiler's default external spelling folds to lowercase
(ADR-393); EXTCASE(UPPER)/ASIS fold to uppercase, EXTCASE(LOWER) keeps
lowercase. EXTERNAL('exact') still wins and ignores EXTCASE.

**Decision.** Store an `extCase` (0 default, 1 LOWER, 2 ASIS, 3 UPPER) on
`DeclItem`/`ast`; parse it both as a standalone attribute and inside the
ENTRY OPTIONS list; apply it in sema when computing `sym->irName` and
`extName` is empty. No changes to runtime or target ABI.

**Consequences.** Existing lowercase-default tests keep passing; EXTCASE only
affects symbol spelling. ASIS is treated as uppercase because the lexer folds
identifiers to uppercase (CASE(ASIS) compiler option not implemented).

## ADR-403 — FIXED BINARY precision extended to 127 (16-byte integers)

**Context.** z/OS 6.2 permits `FIXED BINARY(p)` with `p` up to 127, stored
in 16 bytes. The compiler already used i128 storage for wide DECIMAL, so the
storage width, type promotion, arithmetic, conversion, overflow traps, and
list-directed/DISPLAY I/O are extended to serve `FIXED BINARY(64..127)`.

**Decision.** Raise the declared precision limit for `FIXED BINARY` from 63 to
127; `Type::intBits()` maps precision 64..127 to 128. Sema result types and
division use 127 for wide binary operands. IRGen lowers arithmetic in i128
with the existing `checkedArith` overflow path, conversions use i128/i256 as
needed, and list-directed/DISPLAY I/O use new `pli_*_fixed128` runtime
routines passing the value as (lo, hi) halves. `FIXED BINARY` scale limits
remain 0..62.

## ADR-404 — DEFINE ORDINAL extension

**Context.** z/OS 6.2 permits `DEFINE ORDINAL name (member [VALUE(expr)], ...)`,
with optional `PRECISION(n)` and `SIGNED`/`UNSIGNED`, and declarations of the
form `DECLARE x ORDINAL(name)` (or `TYPE name`). An ordinal is a named
ordered value set over `FIXED BINARY`.

**Decision.** Implement `DEFINE ORDINAL` as an extension (ADR-404). The ordinal
type is represented internally as a `FIXED BINARY` type carrying an ordinal
name, so storage, arithmetic-free conversion, and I/O reuse the existing
binary path. Member names are registered as value constants of that ordinal
type. Values must be strictly increasing integer constants; precision defaults
to the range when omitted. Ordinals compare and assign only with members or
variables of the same ordinal type.

## ADR-405 — DEFINE STRUCTURE / typed structures

**Context.** z/OS 6.2 permits `DEFINE STRUCTURE name` with a level-numbered
member list, and declarations of the form `DECLARE x TYPE name` (or
`STRUCTURE(name)`), giving a named "strong" structure type.

**Decision.** Implement `DEFINE STRUCTURE` by reusing the existing DECLARE
structure parser and hierarchy builder; each level-1 name is registered as an
alias to the built structure type, so `TYPE name` and member qualification
reuse the existing structure path. File-scope and procedure-scope definitions
are both supported.

## ADR-406 — Non-negative FIXED scale factors (z/OS 6.2)

**Context.** z/OS 6.2 requires all FIXED BIN and FIXED DEC scale factors to be
non-negative. TR 25.084 rule (16)/(17) and Y33-6003-0 §4.5 permit signed
scale factors, but z/OS 6.2 narrows this to `q >= 0`.

**Decision.** Sema rejects a negative scale factor on a FIXED BIN/DEC
declaration with rule (16). Scale greater than precision remains accepted.

## ADR-407 — RISC-V 64 cross-compile target

**Context.** The cross-compile target set stopped at x86_64 and AArch64:
the static LLVM stash built only those codegen backends, the embedded link
sysroot carried only those musl arches, and the runtime had no RISC-V fiber
context switch. RISC-V 64 Linux is a supported QEMU test arch (package tables,
`qemu_cross.sh`), so leaving it out made the cross-test list and the shipped
target list disagree. `x86_64-pc-windows-msvc` cannot be used as a Windows
cross target from Linux (no embedded MSVC platform runtime); the GNU triple is
the supported Windows cross target.

**Decision.** Add `riscv64-unknown-linux-gnu` as a first-class cross target:

- Build the stash with `LLVM_TARGETS_TO_BUILD="X86;AArch64;RISCV"` and map
  `RISCVCodeGen`/`RISCVAsmParser`/`RISCVDisassembler`/`RISCVDesc`/`RISCVInfo`
  into the static link. Without the mapped components `InitializeAllTargets`
  cannot register RISC-V even when the archive is present.
- Vendor a real platform blob at
  `runtime/platform/posix/vendored/riscv64-unknown-linux-gnu/pli_rtplat.bc`,
  built by `scripts/build_riscv_runtime.sh` (clang `-target
  riscv64-unknown-linux-gnu`, glibc cross headers) and linked with the RISC-V
  fiber assembly. The blob matches the requested arch+OS (ADR-397), so it also
  serves `riscv64-unknown-linux-musl`.
- Embed a RISC-V musl link sysroot under `platform/linux-musl/riscv64/`
  (musl 1.2.4 built with `riscv64-linux-gnu-gcc`, plus `libgcc.a` +
  `libatomic.a` as `libpli_builtins-riscv64.a`). CMake embeds all three musl
  arches in every build.
- Create the RISC-V TargetMachine with `generic-rv64` and
  `+m,+a,+f,+d,+c,+zicsr,+zifencei`. The bare `generic` CPU has no FPU, which
  produced soft-float calls (`__adddf3`, `__ltdf2`) against an lp64d userland
  and an ELF object whose ABI flag disagreed with its code.

**Consequences.** A Windows or Linux `pli` can compile, link, and run
`riscv64-unknown-linux-{gnu,musl}` programs; QEMU executes them in
`qemu_cross.sh`/`cross_smoke.sh`. The repository grows by the vendored bitcode
plus the musl sysroot (~5 MB). Hosts with RISC-V system headers still build the
platform blob from source; hosts without them use the vendored blob (ADR-400).
The static stash must be republished and `scripts/llvm_static.pins` updated
before consumers can fetch the RISC-V-enabled archives.

**Rejected.** Using `x86_64-pc-windows-msvc` as the Windows cross target:
there is no embedded MSVC platform runtime, so MinGW (`x86_64-pc-windows-gnu`)
remains the supported Windows cross triple. Building RISC-V runtime bitcode
with the host clang baseline (soft-float): incompatible with the lp64d sysroot
and libc ABI.


## ADR-408 — Linux RISC-V64 and Windows ARM64 host compilers; OS-thread task model deprecated

**Context.** The `pli` compiler itself built natively only on Linux
x86_64/aarch64, macOS, and Windows x86_64. RISC-V64 was already a cross
target (ADR-407) with a POSIX fiber backend, and AArch64 Windows was a cross
target that reused the POSIX AArch64 fiber assembly. Two gaps blocked native
host support: the CMake host logic had no riscv64 branches (default target
triple, musl arch), the Windows link logic hardcoded `x64` library paths,
and Windows ARM64 had no fiber backend of its own.

**Decision.**

- Add `riscv64-unknown-linux-musl` as the default target triple and `riscv64`
  as the musl arch when the host processor is riscv64, and add the
  `Linux-riscv64` platform to `scripts/fetch_llvm_static.sh`. The musl
  auto-detect loop already probed `/usr/lib/riscv64-linux-musl/libc.a`.
- Make the Windows VC/SDK library paths architecture-aware
  (`_pli_win_lib_arch`: `arm64` vs `x64`) in CMake and `build.ps1`; the MSVC
  toolset version is globbed instead of hardcoded.
- Windows ARM64 gets a dedicated fiber backend,
  `runtime/platform/windows/aarch64/rt_fiber_asm.c`, used for both the
  Windows ARM64 host and the `aarch64-pc-windows-*` cross target. The
  register frame is the POSIX AArch64 one (the integer calling conventions
  match), but x18 is never touched (it is reserved and points to the TEB),
  and the switch maintains the TEB `StackBase`/`StackLimit` from
  `pli_fiber.stack_base`/`stack_size` so `__chkstk` probes against the
  running fiber's stack. A context with `stack_base == NULL` is an
  OS-thread context: the first switch away captures the thread's real
  limits into it. A >4 KB-frame tasking test is the validation gate.
- Enable the fiber model on RISC-V64 (`RT_HAVE_FIBER` gains
  `__riscv && __riscv_xlen == 64`).
- Deprecate `PLI_TASK_MODEL=os`: it stays functional everywhere, but the
  runtime prints a deprecation warning when it is selected, and new
  platforms are fiber-only.
- LLVM stashes for `linux-riscv64` and `windows-arm64` build in CI
  (`llvm-deps.yml`), natively on `ubuntu-24.04-riscv` (RISE runner) and
  `windows-11-arm`; `release.yml` gains the matching release legs. On
  riscv64 Ubuntu the release leg uses the distro clang as host compiler
  (apt.llvm.org publishes no riscv64 packages); the pinned stash still
  supplies the LLVM libraries and bitcode tools.

**Consequences.** `pli` builds and runs natively on the two new hosts once
the stash pins land; the existing targets are unchanged. The fiber struct's
`stack_base`/`stack_size` are now part of the Windows switch contract
(documented in `rt_fiber.h`). The x86_64 Windows backend does not maintain
the TEB limits; whether it needs the same treatment is a deferred question
(tracked with the ARM64 validation), not changed here.

**Rejected.** Reusing the POSIX AArch64 assembly for Windows ARM64: the
integer convention matches, but the TEB stack-limit maintenance has no POSIX
counterpart, and the divergence would have been invisible until a deep fiber
frame hit `__chkstk` against a stale limit. Cross-building the LLVM stash
for riscv64 from x86_64: workable via `LLVM_NATIVE_TOOL_DIR`, but brittle
(`llvm-min-tblgen` exec-format failures); the native RISE runner is simpler.

## ADR-409 — Arch-prefixed MinGW link sysroots; Windows ARM64 user links

**Context.** ADR-227/ADR-395 embed one MinGW sysroot in `pli`, so user
programs link with nothing installed except the OS. That sysroot (and the
COFF recipe in `src/main.cpp`) was x86_64-only: `-m i386pep` was hardcoded
and every vendored CRT/import library was COFF-x86-64. A native Windows
ARM64 `pli` emits COFF-ARM64 objects; linking them against the x86_64 CRT
fails, and Debian/Ubuntu's `mingw-w64` packages build no aarch64 target.
This blocked the `windows-11-arm` release smoke test (ADR-408).

**Decision.**

- Store MinGW inputs per architecture, mirroring the musl layout:
  `platform/windows-mingw/x86_64/` (unchanged Debian mingw-w64 11.0.1 set)
  and `platform/windows-mingw/aarch64/` (llvm-mingw 20261202 ucrt sysroot).
  The logical paths embedded in `pli` are `x86_64/<file>` and
  `aarch64/<file>`; the driver picks the prefix from the target triple's
  architecture.
- The aarch64 `libgcc.a` slot holds llvm-mingw's
  `libclang_rt.builtins-aarch64.a` (the MinGW link recipe's helper-archive
  name is fixed). It provides `__chkstk`, so aarch64 needs no vendored
  `chkstk.o`; x86_64 keeps its GNU-named thunk. `gs_stubs.o` is generated
  for both arches from `gs_stubs.c`, and aarch64's `fltused.o` from
  `fltused.c`, by the pinned clang targeting `windows-gnu` (no system
  headers required) instead of the host's clang-cl, so a build on either
  Windows arch still embeds both.
- The COFF link selects lld's machine type from the triple: `arm64pe` for
  aarch64, `i386pep` otherwise, and passes the arch-prefixed sysroot files.
- Because no hosted RISC-V64 runner is available, ADR-408's preferred native
  RISE runner is not used: the `linux-riscv64` LLVM stash and release leg
  are cross/native builds on the existing Ubuntu runners (the release matrix
  keeps only hosts GitHub provides).

**Consequences.** One `pli` build embeds both Windows architectures' link
inputs and picks the matching set from the target triple; the embedded
sysroot grows by about 12 MB. A Windows host still embeds only its native
platform runtime blob (the cross target's headers are absent), so cross-arch
user links remain a Linux/CI-host capability, as before. A user-provided
`-sysroot` directory now needs the same `x86_64/`/`aarch64/` subdirectories
as the embedded set. Existing x86_64 Windows output is unchanged (same
files, different logical prefix).

**Rejected.** An MSVC `link.exe` path for the ARM64 host: it would need the
Visual Studio/SDK libraries on every user machine and break the
single-binary invariant (ADR-227). Using llvm-mingw's clang driver as the
linker: ADR-225 requires the in-process lld link.


## ADR-410 — Split host tools from target libraries for RISC-V releases

**Context.** GitHub provides no hosted RISC-V64 runner. A RISC-V LLVM stash contains libraries and headers needed by `pli`, but its clang, llvm-link, and TableGen executables cannot run on the x86_64 build host. The first cross-stash attempt also assumed the installed x86_64 stash contained TableGen utilities; utility installation is disabled, so LLVM fell back to a target `llvm-min-tblgen` and failed with `Exec format error`.

**Decision.**

- Build `llvm-min-tblgen`, `llvm-tblgen`, and `clang-tblgen` from the same pinned LLVM sources with the native host compiler before cross-building the RISC-V stash. Point `LLVM_NATIVE_TOOL_DIR` at these tools, never at target executables or optional stash utilities.
- Keep `PLI_LLVM_STATIC_PREFIX` as the target library/header prefix and add `PLI_HOST_LLVM_TOOLS_DIR` for native build-time clang and llvm-link. `PLI_TEST_CLANG` independently selects the target-aware clang wrapper used by tests; `PLI_GCC_TOOLCHAIN` selects the cross GCC installation.
- Build the RISC-V release on `ubuntu-latest` against a checksum-pinned musl 1.2.4 sysroot and the RISC-V static LLVM stash. Use the existing x86_64 stash for build-time tools.
- Enable QEMU user-mode binfmt for the unmodified CTest runner, which must execute both `pli` and emitted programs. Package with native llvm-strip and run the release smoke checks explicitly through `qemu-riscv64-static`.

**Consequences.** The release matrix produces all six planned executables without a RISC-V runner. Native builds retain their existing defaults, and no portable source gains host-specific preprocessor branches.

**Rejected.** Executing target TableGen through an ad hoc alias: the required executable is absent from the installed stash and does not solve the other host-tool mismatches. Replacing the release suite with emit-only checks: it would not validate the RISC-V compiler, runtime, or emitted executables.

## ADR-411 — Automatic Windows ARM64 LLVM compiler workarounds

**Context.** Building the Windows ARM64 LLVM dependency stash repeatedly failed after hours of compilation. MSVC 14.52 ARM64 first reported C1001 in `xmemory` while building `clangSerialization`, which made PCH look like the cause. The initial attempts used `LLVM_ENABLE_PCH` and `CLANG_ENABLE_PCH`, but LLVM 23 does not consume those switches. CMake's supported `CMAKE_DISABLE_PRECOMPILE_HEADERS=ON` removed PCH, yet the compiler still crashed while optimizing `ASTWriterDecl.cpp` under `/O2`. PCH was therefore an aggravating build condition, not the complete root cause; the remaining blocker was the MSVC optimizer failure in that translation unit. Keeping the workarounds in workflow-only environment variables also left manual builds and future entry points free to repeat the same expensive failures.

**Decision.**

- Make `scripts/build_llvm_static.sh` the single owner of the Windows ARM64 workaround. When the MSVC environment reports `VSCMD_ARG_TGT_ARCH=arm64`, the script enables both mitigations before patching or configuring LLVM and logs `VCToolsVersion` for diagnosis.
- Disable PCH only with `-DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON`. Do not reintroduce the unused LLVM-specific PCH switches.
- Apply `scripts/patch_llvm_msvc_arm64.py` to add a trailing `/O1` only to `ASTWriterDecl.cpp`. The rest of LLVM remains a Release `/O2` build. The patcher stays idempotent and rejects an unexpected upstream CMake shape before compilation starts.
- Keep `.github/workflows/llvm-deps.yml` responsible for selecting the ARM64 MSVC environment, not for duplicating workaround flags. Manual builds and CI therefore take the same path.
- Guard the contract with `tests/driver/llvm_deps_pch.sh` and `tests/driver/llvm_deps_msvc_o1.sh`, including automatic detection, the supported PCH switch, patch idempotence, and rejection of workflow-only activation.

**Consequences.** Every Windows ARM64 dependency build gets the complete workaround without relying on a caller to remember two environment variables. Other architectures and other LLVM translation units keep their existing optimization settings. Future MSVC or LLVM upgrades must run a real cold ARM64 dependency build before removing either mitigation; a successful `pli` build using an old stash does not validate removal.

**Rejected.** Reducing the entire LLVM build to `/O1`: it hides the scope of the compiler defect and slows all generated code. Treating PCH disablement as sufficient: the crash reproduced without PCH. Pinning an older MSVC toolset indefinitely: hosted runners move forward, and the narrow source workaround is more maintainable. Leaving activation in CI variables: it preserves the manual-build failure path and makes future workflow changes likely to repeat the bottleneck.

## ADR-412 — Coherent musl toolchain and LLVM dependencies for RISC-V releases

**Context.** ADR-410 separated native build tools from target libraries, but the RISC-V release still combined a locally built musl sysroot with Ubuntu's `riscv64-linux-gnu` GCC installation through a `riscv64-linux-musl` symlink. Static compiler checks succeeded once linked with LLD, but C++ compilation then failed immediately: the GNU libstdc++ configuration headers require glibc facilities such as `__GLIBC_PREREQ`, `__locale_t`, and glibc ctype constants that musl does not provide. The symlink changed only the directory name; it did not make the GNU C++ headers or runtime compatible with musl. After adopting a real musl toolchain, a second issue became visible: CMake appended the generic `riscv64-linux-musl` target after the configured Bootlin triple, so the final link lost the GCC runtime paths and could not find `crtbeginT.o`, `libgcc`, or `libgcc_eh`.

The next link exposed two more instances of the same target-propagation error. The separate zstd configure in `build_llvm_static.sh` omitted `CMAKE_EXTRA_FLAGS`, so the RISC-V dependency stash contained an x86-64 `libzstd.a` (rejected at `huf_decompress_amd64.S.o`). Replacing it with a RISC-V musl archive then revealed that the stashed LLVM and lld archives themselves had been built against glibc: musl does not provide references such as `__libc_single_threaded`, `__isoc23_strtol`, `mallinfo2`, `arc4random`, and `__sched_cpualloc`. Selecting a RISC-V instruction set is therefore insufficient; every static dependency must use the same C library ABI.

**Decision.**

- Fetch Bootlin's `riscv64-lp64d--musl--stable-2024.05-1` toolchain and require SHA256 `481c9353467f42d02edf9080954b3c14a75ff7c19ed9e8fbf9cfa67d028587d3`. This supplies GCC 13.3, libstdc++, binutils, and a coherent musl sysroot.
- Pass that toolchain through `PLI_GCC_TOOLCHAIN` and both CMake external-toolchain settings, and pass its target sysroot through `PLI_MUSL_ROOT`, `CMAKE_SYSROOT`, and the test-clang wrapper. Use `riscv64-buildroot-linux-musl` as the compiler target so Clang selects Bootlin's GCC installation instead of searching for a nonexistent generic-triple installation, and preserve that explicit target in CMake's musl compile and link options. Do not install or alias Ubuntu's RISC-V GNU C/C++ cross-compiler for the release or its dependency build.
- Build the complete RISC-V LLVM/zlib/zstd stash with that same Bootlin toolchain in `llvm-deps.yml`. Propagate `CMAKE_EXTRA_FLAGS` to zstd's independent configure as well as LLVM's, and verify the pinned zstd source archive with `ZSTD_SRC_SHA256`.
- Select LLD for executable, shared-library, and loadable-module links. Requesting static archives does not suppress `libLTO.so` or Clang's analyzer plugins; without the shared and module settings, those late links fall back to Bootlin's GNU ld, which rejects LLVM's `--color-diagnostics` option.
- Publish the corrected RISC-V stash under `DEPS_TAG_LINUX_RISCV64=llvm-deps-23.1.3-riscv64-musl`; `fetch_llvm_static.sh` selects that platform-specific tag while all other platforms retain their existing stash and checksums. Update the RISC-V archive checksum only after the musl stash has been built and validated.
- Keep native LLVM build tools, target LLVM libraries, static LLD links, and the embedded musl 1.2.4 user-program link sysroot unchanged. The cross toolchain builds the compiler and its dependencies; it does not replace the runtime inputs embedded for programs emitted by `pli`.
- Guard the archives, checksums, target propagation, platform-specific stash tag, consistent toolchain/sysroot settings, LLD selection for every link kind, correct `pli --version` smoke invocation, and absence of the GNU-to-musl symlink in `tests/driver/release_cross.sh` and `tests/driver/llvm_deps_cross.sh`.

**Consequences.** C++ headers, compiler runtime, zstd, LLVM, and lld now come from one musl toolchain, eliminating the incompatible-header, wrong-architecture-archive, and glibc-symbol failures. The release consumes the validated stash directly instead of maintaining a second dependency recipe. Upgrading the toolchain requires updating the archive name, checksum, and validated sysroot layout together. Other release hosts and their pinned dependency archives are unaffected; publishing a RISC-V release now requires promoting the musl stash first.

**Rejected.** Defining glibc compatibility macros, patching GNU headers, or adding musl symbol shims for the glibc-built LLVM archives: these would conceal rather than resolve the C/C++ ABI mismatch. Mixing a different C++ standard library with those archives would likewise require an avoidable ABI audit. Continuing to assemble a cross toolchain through target-name symlinks reproduces the original failure without detecting it at setup time. Rebuilding every host platform's unchanged stash to correct only RISC-V would add hours of unrelated work and risk.

## ADR-413 — Preserve the RISC-V target through LTO and cross-release tests

**Context.** The RISC-V musl compiler built and passed its smoke tests, but multi-unit Thin-LTO failed because library-only bitcode had no `target-abi` while the MAIN unit inherited `lp64d` from the linked platform runtime. LLD therefore produced objects with different floating-point ABIs. Single-unit links also warned that `lp64d` was selected without the D extension: LLD creates a fresh TargetMachine for LTO from its global CPU/feature options, which the driver had not initialized. Stamping function attributes alone does not set those backend options. The full cross suite exposed four independent test-harness assumptions as well: Ubuntu has `python3` rather than `python`, the test Clang can be a wrapper rather than a sibling of `llvm-readobj`, the custom platform fixture omitted the existing RISC-V fiber assembly, and an expected `mkfifo` diagnostic prevented the runner from recognizing a clean SKIP.

**Decision.**

- Stamp every RISC-V LTO unit with the selected `lp64d` module flag and the TargetMachine's CPU and feature attributes. Do not hardcode a versioned ISA string; the TargetMachine remains the source of target configuration.
- Forward that CPU and feature string to ELF LLD through `-plugin-opt=mcpu=` and `-mllvm=-mattr=` for RISC-V LTO links. Extend `flto.sh` to reject floating-point ABI warnings as well as the original multi-unit link failure.
- Select Python portably in the MSVC dependency guard, resolve `llvm-readobj` with Clang's `--print-prog-name`, select the RISC-V fiber fixture on `__riscv_xlen == 64`, and suppress only the expected FIFO-creation diagnostic so the runner sees SKIP as its first output line.
- Run the full RISC-V suite with bounded inner test-runner parallelism. Keep the existing per-test timeout ceilings; a slow QEMU run must be distinguished from a genuine test hang rather than hidden by increasing every timeout.

**Consequences.** Thin-LTO and full-LTO use the same hard-float ABI as ordinary RISC-V code generation, including modules that do not embed the runtime. The corrected driver tests run through the release's cross-tool wrapper and fail only on real compiler or runtime defects. Other targets and non-LTO links are unchanged.

**Rejected.** Adding only the ABI module flag: it fixes the final ELF mismatch but leaves the LTO backend free to lower functions with a soft-float TargetMachine. Removing the runtime's target metadata or suppressing the linker diagnostic: either would hide the ABI loss instead of preserving it. Hardcoding Clang's expanded ISA-version metadata duplicates target knowledge that LLVM already owns. Disabling FIFO-dependent tests on every Unix host would discard useful native coverage; the skip is limited to filesystems where `mkfifo` is actually unsupported.

## ADR-414 — Bound the range-facts driver by its measured cross-test cost

**Context.** The first complete RISC-V run finished with 1024 passes, seven skips, and one failure: `driver/range_facts.sh` exceeded its dynamically calculated 167-second budget. This was not an optimizer or runtime failure. Run alone, all 17 differential checks passed in 268 seconds. The script performs 17 separate optimized compile/link/run cycles, so its cost under QEMU is inherently much larger than that of an ordinary driver; bounding outer parallelism alone cannot make that sequential work fit the generic budget.

**Decision.** Give only `range_facts` a 420-second runner floor, based on the measured 268-second isolated run with headroom for one neighboring test job. Keep the generic driver floor, load scaling, and 300-second ceiling unchanged for every other test. Guard both the per-test constant and its narrow selection in `release_cross.sh`.

**Consequences.** The complete differential range-facts coverage remains enabled on RISC-V, while a genuine hang is still bounded and every unrelated driver retains its existing timeout behavior. Native runs normally finish well before the floor and require no target detection in the runner.

**Rejected.** Increasing every driver timeout would hide unrelated hangs. Removing differential cases or skipping them under emulation would discard the coverage that exposed the original range-fact defects. Parallelizing the script internally would undo the release's deliberate QEMU concurrency bound and make the runtime less predictable.

## ADR-415 — Use the configured target toolchain in sanitizer drivers

**Context.** The GitHub RISC-V run advanced through 1025 passing tests but failed all three sanitizer drivers. Their shared helper ignored the configured host-Clang wrapper because its filename did not end in `clang`, then found the target-side Clang through CMake's cache. Executing that RISC-V binary failed under binfmt because the host had no RISC-V dynamic loader. Preferring the wrapper exposed a second host assumption: runtime sanitizer builds selected fiber assembly with `uname`, so an x86-64 host supplied x86-64 assembly to the RISC-V compiler.

**Decision.** Treat an executable `CLANG` supplied by CTest as authoritative, including wrapper filenames, before searching CMake's cache. In the shared runtime builder, select the RISC-V fiber implementation when the chosen compiler's `-dumpmachine` reports a RISC-V target; retain host selection for other targets. Guard the wrapper and target-selection behavior in `release_cross.sh`.

**Consequences.** Sanitizer drivers compile with the same host tools, target sysroot, and architecture as the rest of the cross suite. Where the target compiler-rt sanitizer runtime is absent, they report their existing explicit SKIP instead of failing on an unrelated loader or assembler error. Native sanitizer selection is unchanged.

**Rejected.** Installing a RISC-V dynamic loader on the host would merely allow the wrong target Clang to execute and would not repair the host-architecture assembly selection. Disabling every sanitizer driver for cross builds would discard configurations that do have target sanitizer runtimes. Keying wrapper support to a particular filename would preserve the original ambiguity.

## ADR-416 — Make release retries targeted and cross-test feedback early

**Context.** The RISC-V release fixes required new commits and tag updates. Every tag update launched all five platform builds, including four platforms that had already passed, and a QEMU CTest run hid individual results until the entire suite finished. Consequently, a small cross-harness error could take more than an hour to surface, and correcting it forced unrelated successful builds to run again. Manual artifact publication avoided another rebuild for v1.0a but is not a repeatable default release path.

**Decision.**

- Add a `workflow_dispatch` platform choice covering `all` and the five release platform directories. Default it to `all`; a manual selection filters the matrix to that platform, while tag pushes always retain the complete five-platform release. A selected publish uploads that run's selected artifacts to the existing release without rebuilding unrelated platforms.
- Run a RISC-V-only preflight before CTest. It invokes the release/dependency guards, Thin-LTO, macOS tool discovery, platform assembly, FIFO handling, sanitizer setup, and the 17-case range-facts differential through the real test runner, stopping at the first failure. The complete suite still runs afterward and remains mandatory.
- Use verbose CTest for RISC-V with `JOBS=2`, so completed test results and failures appear during the run rather than only at its end. Other platforms retain their existing CTest behavior.
- Guard the selector, preflight, and verbose RISC-V invocation in `release_cross.sh`.

**Consequences.** A future RISC-V-only correction can be dispatched without rebuilding the other four targets. The fragile paths exercised during v1.0a now fail within minutes instead of after the full suite, and logs show live progress. The release gate does not lose coverage: a selected platform must still pass its complete suite and smoke tests before its artifacts can publish.

**Rejected.** Reusing binaries across source commits would detach artifacts from the reviewed source and require a new provenance model. Weakening or skipping the full suite would trade correctness for speed. Solving the problem with manual uploads leaves the same repetitive failure cycle in place and bypasses the workflow's normal artifact path.

## ADR-417 — Use the Aggressive backend at `-O2`

**Context.** `createTargetMachine` mirrored clang's mapping (`-O2` → `Default`, `-O3` → `Aggressive`). On AArch64, LLVM schedules `select-optimize` only at `Aggressive`; without it a loop-carried `select` chain in the top-k scan of `llm_sample` stays as `csel`, and the next iteration's load waits on the previous select. The middle-end level made no difference: `-O2` and `-O3` produce the same IR, so the gap was entirely the backend level.

**Decision.** Map `-O2` to `CodeGenOptLevel::Aggressive` as well as `-O3` and `-Os` in `src/target.cpp`. This deliberately diverges from clang's `-O2` mapping for every target; it is a scheduler choice, not a PL/I semantic change.

**Consequences.** On the arm64 corpus at `-O2`, `llm_sample` drops from about 178 ms (1.31x C) to about 52 ms (0.39x C) and `llm_expert_tier` from about 283 ms (1.26x C) to about 136 ms (0.62x C); `llm_lookup` and `llm_kvcache` also edge closer to C. Benchmarks with data-dependent selects (`array_sort`, `select_chain`, `bit_ops`, `condition_ops`) stay within noise. `on_dispatch` regresses from 44.5 ms to 48.8 ms (1.02x to 1.13x C, confirmed interleaved) — the old `-O3` behavior arriving at `-O2` — but that 4.4 ms loss is far smaller than the two LLM wins, so the stop rule did not call for a fallback. Compile time on the largest benchmarks and tests is unchanged within noise (roughly 1 s per file). x86-64 was not measured: Docker was unavailable and the host has no embedded x86-64 runtime, so the AArch64-only fallback stays open if an x86-64 regression is reported. Full results are in `OPTIMIZATION-BASELINE.md` §18.1.

**Rejected.** Leaving `-O2` unchanged and documenting `-O3` as the recommendation costs nothing in the compiler but makes the default `-O2` benchmark result depend on users knowing to change a flag. Applying `Aggressive` only on AArch64 was kept as the fallback, not the default, because the backend mapping is target-independent and LLVM's `select-optimize` is generic machinery; if an x86-64 regression appears, restricting the mapping is the smallest safe retreat. Scheduling `select-optimize` by hand in the legacy codegen pipeline was rejected because `TargetMachine` owns that scheduling and the flag is inert below `Aggressive`.

## ADR-418 — Fold constant lower bounds into a biased array base

**Context.** Static row-major array addressing subtracted each constant lower bound per access (`idx - lb`), which InstCombine turned into a trailing constant offset on the GEP. AArch64 has no addressing mode that combines a scaled register with an immediate, so `logits(best)` and the DFA `trans(st, pool(j))` walk each had an extra `add` on a loop-carried critical path. Pre-computing a per-symbol biased base as an LLVM prototype matched C's address sequence.

**Decision.** In `IRGen`, for a local, non-dynamic fixed array with constant bounds and a nonzero total bias, emit one biased base pointer at the alloca: a plain (no `inbounds`) `i8` GEP offset by `-Σ lb_k·stride_k·element_size` and cache it per symbol in `biasedBase_`. In `arrayElementAddr`, when the cached base matches the unbiased base passed by the caller, accumulate `Σ idx_k·stride_k` with the raw index (no per-access `idx - lb`) and build a plain element GEP from the biased base. A zero total bias keeps the old path; `STATIC`/`EXTERNAL`, `BASED`, locator-qualified, `CONTROLLED`, `DEFINED` and dynamic arrays are excluded. `addressOf(sym)` remains the unbiased base, so by-reference calls pass the object start. SUBSCRIPTRANGE checks and `clampIndex` still run on the raw index before addressing, and `inbounds` is deliberately absent from both biased GEPs because the biased pointer may lie outside the object. The cache is cleared with `symAddr_` at procedure entry and in ON handlers.

**Consequences.** Assembly for the `llm_sample` top-k load and the `llm_grammar` DFA step now uses a single scaled-register load with no extra `add`. On top of ADR-417, `llm_grammar` improves from 218.5 ms to 195.9 ms (0.897x) and `llm_kvcache` from 233.7 ms to 229.3 ms (0.981x); `llm_sample` and `llm_expert_tier` stay at their §5 levels, which is enough for the bias to justify itself on grammar and KV-cache. Vectorization remarks for `array_matmul`, `matrix_float`, `array_sort`, `bit_ops`, `string_ops` and `alias_scope` are unchanged and their timings stay within noise, so dropping `inbounds` did not weaken the analyzed loops. `tests/usecases/array_lower_bound_bias.pli` covers one-based, zero-based, negative, 2-D, read/write, by-reference and handled SUBSCRIPTRANGE clamping; `tests/driver/array_bound_bias.sh` covers the unhandled trap. This is pure codegen, so no GRAMMAR-COVERAGE row was added. Measurements are in `OPTIMIZATION-BASELINE.md` §18.2.

**Rejected.** Using `inbounds` on the biased GEP or the element GEP is invalid because the biased pointer may precede the object and would become poison. Biasing globals, parameters, `BASED`/`CONTROLLED` arrays or locator-qualified accesses was left for later because the object identity or base is not a single local alloca. Restricting the bias to loop-carried indices was unnecessary: the cached base is free for every access and preserves the old path for zero bounds.

## ADR-419 — Make LLVM loop fusion opt-in behind `--experimental-loop-fusion`

**Context.** LLVM's loop fusion pass is disabled by default in `PipelineTuningOptions`, and its profitability check always reports a benefit, so legality is the only filter. The lengthened fusion witness shows a real win, but the corpus has not shown a general one, and LTO pre-link pipelines and the lld backend construct their own pass builders.

**Decision.** Add a `--experimental-loop-fusion` driver flag (default off) and thread it to both `optimizeModule` call sites. `optimizeModule` takes an `enableLoopFusion` parameter and sets `PipelineTuningOptions::LoopFusion` before constructing the `PassBuilder`; when off, the pipeline is unchanged. The flag is documented in `--help` and rejected with exit status 2 when combined with `--flto`, since the LTO pre-link and final link pipelines do not receive the setting.

**Consequences.** Default-off optimized IR is byte-identical to the pre-ADR compiler. With the flag on, the driver build fuses both producer loop pairs in the witness (`a`/`b` and `b`/`c`), leaving one producer vector body and the separate reduction loop; the reduction is rejected for different trip counts. The witness (outer iteration raised to 4000, so the unfused driver build stays above 50 ms) improves from about 111.7 ms to 75.9 ms. Across the 44-benchmark corpus at `-O2`, all outputs match, geometric-mean on/off time is 0.989x, and machine code (`__text`) changes by at most 144 bytes; only the witness and `proc_calls` improve beyond noise. `tests/driver/loop_fusion.sh` covers LTO rejection, a changed optimized IR with the flag, output parity with and without forced SIZE/SUBSCRIPTRANGE checks, and matching trap status. Results are in `OPTIMIZATION-BASELINE.md` §18.3.

**Rejected.** Enabling fusion by default was rejected because the corpus shows no general win and LLVM's profitability filter is not a cost model. Threading the flag through `emitLTOObject` and independently verifying that the final lld-linked binary fuses loops was not done; rejecting the combination keeps the experimental flag honest.
## ADR-420 — Ut compiler-issues condition semantics and prefix-check fixes

**Context.** Ut regression tests exposed disabled-condition SIGNAL, unhandled user
CONDITION, SUBRG/ERROR normal-return, ZDIV/CONV implicit actions, STRZ prefix
trapping, RESIGNAL, non-based locator access, and SIZE/STG/STORAGE sizing gaps.

**Decision.** Implement the documented semantics: disabled SIZE/SUBRG SIGNAL is a
null statement; unhandled user CONDITION prints and continues; ZDIV/CONV implicit
actions print then raise ERROR; SUBRG/ERROR normal return raises ERROR; IBM
ONCODE codes are used and ONCODE() returns 0 outside an ON unit; RESIGNAL
delegates to the outer ON-unit; (SIZE)/(SUBRG)/(STRZ) prefixes explicitly
enable checks; STRZ raises STRINGSIZE on overflow; SIZE/STG/STORAGE/CURRENTSIZE
use LLVM DataLayout store sizes; non-based variables may be accessed through
locators and ALLOCATE/FREE may use locators.

**Consequences.** All 20 Ut regression tests and smoke pass. Existing smoke
expectations updated to IBM reference behavior.

## ADR-421 — ON context builtins and cross-procedure GO TO escape

**Context.** CF-10b requires ONPROC/ONPROCEDURE/ONLOC to return the raiser
procedure name inside an ON unit (blanks outside), ONCONDCOND to return the
condition name for user conditions, ONCONDID/ONCODE to return the runtime
ONCODE, and ONCHAR/ONSOURCE pseudovariables to allow correction of CONVERSION
source text. CF-14 requires cross-procedure (non-local) GO TO from an ON unit
to unwind to a label in an ancestor procedure.

**Decision.** Implement a task-local ON context frame stack
(`pli_on_ctx_push`/`pli_on_ctx_pop`) separate from the condition handler stack.
The frame stores: condition key, ONCODE, raiser procedure name (CHAR(64)
blank-padded), condition name (CHAR(64), blank for fixed conditions). Push on
every handler invocation (emitCondTrap, emitSignal, emitErrorRaise, CONVERSION
retry loop), pop on return. ONPROC/ONLOC read the raiser name; ONCONDCOND
reads the condition name for user conditions (key>0 or key<=-2000000); ONCHAR
returns ' ' (32) outside conversion context.

For cross-procedure GO TO: each procedure gets a unique proc-id at emit time;
each label gets a globally-unique label-id. A GO TO from an ON unit sets
`@onEscapeCode`=2 (or 6 for cross-proc), `@onEscapeOwner`=target proc-id,
`@onEscapeLabelId`=target label-id. The handler return checks these globals;
if the current procedure owns the target, branch to the label; else return to
propagate. Call sites after synchronous CALLs check for cross-proc escape via
`maybeEmitCallEscapeCheck` when `hasCrossProcGoto_` is set. On owner consume,
clear the three escape globals to prevent double-consumption.

**Consequences.** ON context builtins report correct state in all handler
invocations (verified by Ut `on_context_builtins.pli`). Cross-procedure GO TO
from ON units works (verified by Ut `nest_goto.pli`, `on_goto_enclosing_proc.pli`).
All smoke and targeted regression tests pass.
