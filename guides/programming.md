# PL/I Programming Guide — pli

Welcome! This is a friendly tour of what `pli` can do today. You don't need to know 1960s mainframes — if you've written a little Python or Go, you already know most of the ideas. We'll point out the similarities as we go.

Each section has a short explanation plus a runnable snippet. Copy any snippet into a `.pli` file and run it with:

```bash
pli name.pli -o name && ./name
```

> Style note: `.pli` examples below use one leading space and modern lowercase. Text starts in column 2 and stops before column 72 (the old card margins). `pli` enforces this, so just copy the style you see here.

- [Quick reference](#quick-reference)
- [Getting started](#getting-started)
- [Data types](#data-types)
- [Declarations & structures](#declarations--structures)
- [Names for types & constants](#names-for-types--constants)
- [Arrays](#arrays)
- [Operators & expressions](#operators--expressions)
- [Control flow](#control-flow)
- [Procedures & functions](#procedures--functions)
- [Packages: grouping code](#packages-grouping-code)
- [First-class procedures](#first-class-procedures)
- [Storage: BASED, CONTROLLED, ALLOCATE/FREE](#storage-based-controlled-allocatefree)
- [AREA & OFFSET regions](#area--offset-regions)
- [DEFINED & iSUB overlays](#defined--isub-overlays)
- [Conditions: ON / SIGNAL / REVERT](#conditions-on--signal--revert)
- [Concurrency: TASK, EVENT, WAIT, DELAY](#concurrency-task-event-wait-delay)
- [Preprocessor](#preprocessor)
- [Input & output](#input--output)
- [A tour of built-ins](#a-tour-of-built-ins)
- [C interoperability](#c-interoperability)

---

## Quick reference

| Topic      | What works                                                       | What doesn't yet                 |
| ---------- | ---------------------------------------------------------------- | -------------------------------- |
| Program    | `procedure options(main)` entry point                            | —                                |
| Types      | FIXED BIN (up to 127 bits), FIXED DEC, FLOAT, COMPLEX, BIT, CHAR/VARYING/VARYING4, POINTER | STERLING constants, PICTURE type |
| Arrays     | fixed & dynamic bounds, slices `a(i,*)`, whole-array math        | `BIT(n>1)` arrays in some spots  |
| Storage    | BASED, CONTROLLED, DEFINED with iSUB, AREA/OFFSET                | multi-axis dynamic BASED extents |
| Conditions | ON/SIGNAL/REVERT: ERROR, SIZE, SUBSCRIPTRANGE, ZERODIVIDE, CONVERSION, STRINGRANGE (prefix-gated), FINISH (tasks), AREA, UNDERFLOW, OVERFLOW, FIXEDOVERFLOW, named; `CHECK`/`NOCHECK` prefixes | KEYED/DIRECT file conditions |
| I/O        | PUT/GET LIST, EDIT, DATA, STRING, FILE, OPEN/CLOSE, RECORD       | KEYED/DIRECT record; OPEN options IDENT (no-op), LINESIZE (auto-wrap), PAGESIZE (stored) |
| Built-ins  | strings, math, arrays, misc (see `builtins.md`)                  | —                                |
| Extensions | SELECT, LEAVE/ITERATE, DO UNTIL, DO FOREVER, TRIM, PACKAGE, OPTIONAL, EXTCASE, ALIGNED(n), INITACROSS, JSONNULL, VARYING4, ORDINAL, typed structures, ENTRY options, 16-byte FIXED BIN | — |

If a feature is missing, `pli` tells you the rule number (like `(24)` or `(91)`) instead of silently accepting it. That's a feature: gaps are always diagnosed.

> **Run the full example:** [`examples/quick_reference.pli`](../examples/quick_reference.pli) — `pli quick_reference.pli -o quickref && ./quickref`.

---

## Getting started

A PL/I program is one or more procedures. The one marked `options(main)` is where execution starts — think `func main()` in Go or `if __name__ == "__main__"` in Python.

```pli
 hello: procedure options(main);
   put skip list('Hello, world!');
 end;
```

That's it. No imports, no headers. Save as `hello.pli`, then:

```bash
pli hello.pli -o hello
./hello
```

`put skip list(...)` is your `print()`. It prints each item and `skip` starts a new line first. We'll meet `get list(...)` soon — that's your `input()`.

> **Short-hand notation:** you can shorten `procedure` to `proc`, `initialize` to `init`, `varying` to `var`, `pointer` to `ptr` and so on for your convinience.

> **No reserved words:** `if`, `put`, `return` and friends are ordinary names; the parser figures out from position whether you mean the keyword or your own variable, so you don't have to worry about stumbling on reserved words when naming your functions and variables.

> **Python friends:** `put skip list('hi', x)` is `print('hi', x)`.  
> **Go friends:** `hello: procedure options(main); ... end hello;` is `func main() { ... }` with a name tag on both ends.

> **Run the full example:** [`examples/getting_started.pli`](../examples/getting_started.pli) — `pli getting_started.pli -o getting_started && ./getting_started`, make sure  
> to `cd` into `examples/ `first.

---

## Data types

If you've used `int`, `float`, `str`, `bool` — you're covered. PL/I just has more precise names.

```pli
 dcl count fixed bin(31);     /* an integer, like int */
 dcl price fixed dec(7,2);    /* money: 7 digits, 2 after the point */
 dcl temp float dec(6);       /* a float, like float */
 dcl name char(20) varying;   /* a string that knows its length, like str */
 dcl flag bit(1);             /* one bit: '1'b or '0'b, like True/False */
 dcl addr pointer;            /* an address, like a Go pointer */
```

A few beginner notes:

- `dcl` is short for `declare`. Use either.
- `/* ... */` is a multi-line comment. `// ...` to end-of-line also works.
- `fixed bin(31)` means "31-bit signed integer", actually maps to the regular 32-bit integer. That's the everyday integer — just use it.
- `char(10)` is a fixed 10-byte buffer, blank-padded. `char(10) varying` is the friendly one: it remembers how long your text actually is, while 10 sets the maximum number of character it can hold. **When in doubt, use **`varying`**.** It behaves like a Python string.
- `dcl z char(20) varyingz;` is a NUL-terminated string for talking to C (more in [C interoperability](#c-interoperability)).

If you skip the type, PL/I guesses: names starting with I–N become `fixed bin(31)`, everything else becomes `float dec(6)`. This is a 1960s habit. Explicit is better — always write your type.

### Money needs decimals, not floats

Floats can't represent 0.1 exactly (try `0.1 + 0.2` in Python!). For money or measurements, use `fixed dec(p,q)`: `p` digits total, `q` after the point. The value is stored as a scaled integer.

```pli
 dcl price fixed dec(5,2);
 price = 12.34;   /* stored as 1234 with scale 100 */
```

> **Python friends:** `fixed dec` is `decimal.Decimal` built into the language.  
> **Go friends:** think of it as an integer of cents with the compiler remembering where the point goes.

### Wide integers, strings and alignment

- `fixed bin(127)` (and `fixed bin(p)` with `p` up to 127) is a 16-byte signed integer with the usual arithmetic, conversions and overflow traps.
- `varying4` strings use a 4-byte length prefix: `dcl name char(100) varying4;`.
- `aligned(n)` overrides a variable's (or structure member's) alignment; `n` must be a power of two. `aligned` on its own keeps the natural alignment.
- `jsonnull` records a boolean metadata flag on a declaration.
- Scale factors on `fixed bin`/`fixed dec` must be non-negative (z/OS 6.2). Scale larger than precision is still allowed and stores a fraction.

Overflow of `+ - *` on fixed types can raise the `size` condition (see [Conditions](#conditions-on--signal--revert)) when you have a handler.

**Not yet**

- Division of two `fixed` operands keeps PL/I's maximum precision and scale, so
  `7/2` is `3.5` and truncates only when assigned to a fixed integer
  (ADR-361/362); a mixed decimal/binary pair converts the decimal side to binary
  first, and `**` still goes through floating point.
- `label` variables are served (ADR-192): `declare l label;` plus an indirect
  `goto (l)` through `addr`, a label constant, or a label-array element
  (ADR-336). `picture` data and picture variables are also served (ADR-290/291):
  a `picture` variable formats a numeric assignment and `get edit` reads it back.

> **Run the full example:** [`examples/data_types.pli`](../examples/data_types.pli) — `pli data_types.pli -o data_types && ./data_types`.

---

## Declarations & structures

`declare` introduces a name. Structures group related fields with level numbers: `1` is the top, `2` a member, `3` a sub-member. Think of a Python dataclass or a Go struct.

```pli
 dcl 1 employee,
       2 name   char(30) varying,
       2 id     fixed bin(31),
       2 salary fixed dec(7,2);

 employee.name = 'Alice';
 employee.salary = 75000.00;
```

Nesting goes as deep as you like:

```pli
 dcl 1 employee,
       2 name char(30) varying,
       2 address,
         3 street char(40) varying,
         3 city   char(25) varying;
 employee.address.city = 'Trenton';
```

### LIKE: copy a shape

`like` copies another structure's shape so you don't repeat yourself — like reusing a dataclass definition.

```pli
 dcl 1 template,
       2 id  fixed bin(31),
       2 tag char(8) varying;

 dcl 1 copy like template;
 copy.id = 7;
```

You can also narrow to a sub-structure with `like s.a.b` (a deep copy of that branch).

A dimension on the `like` item makes an array of that shape:

```pli
 dcl 1 team(8) like template;   /* eight copies of template's members */
 team(3).id = 42;
```

The template's *own* dimension is not copied with the shape — write the extent you want on the item. The dimensions of the template's members are kept.

### INITACROSS: fill an array of structures

`initacross` expands one initializer across the elements of an array of structures, so you don't repeat the same values.

```pli
 dcl 1 t(2) initacross((1, 2), (3, 4)),
       2 x fixed bin(31),
       2 y fixed bin(31);
```

### Typed structures

`define structure` names a structure shape; `type name` (or `structure(name)`) reuses it.

```pli
 define structure 1 point,
   2 x fixed bin(31),
   2 y fixed bin(31);

 dcl p type point;
 p.x = 10;
```

### Alignment on members

A structure member can carry its own `aligned(n)`; the compiler inserts the needed padding. `unaligned` still packs members for C interop.

```pli
 dcl 1 rec,
       2 flag bit(1),
       2 value fixed bin(31) aligned(16);
```

**Not yet**

- `like` of a non-structure, or `like` combined with its own members, is an error the compiler reports.

> **Run the full example:** [`examples/declarations_structures.pli`](../examples/declarations_structures.pli) — `pli declarations_structures.pli -o decls && ./decls`.

---

## Names for types & constants

Two small helpers keep code tidy.

`value` makes a named constant that can't be reassigned — like `const` in Go or an ALL_CAPS name in Python (but enforced!).

```pli
 dcl max fixed bin(31) value(100);
 dcl greeting char(20) varying value('hello');
 /* max = 5;  -- the compiler says no */
```

`define constant` names a constant without writing any attributes — the type comes from the value itself. Same no-reassignment enforcement as `value`.

```pli
 define constant max 100;
 define constant pi 3.14;
 /* max = 5;  -- the compiler says no */
```

`define alias` names a reusable attribute set — like `type MyInt = int` in Go.

```pli
 define alias scores fixed bin(31);
 dcl midterm type scores;
 dcl final type scores;

 midterm = 88;
```

`define ordinal` names an ordered set of values over `fixed bin`:

```pli
 define ordinal color (red, green, blue);
 dcl c ordinal(color);
 c = green;
```

> **Beginner tip:** start with `value` for magic numbers (`max_retries`, `line_width`). Reach for `define alias` when three declarations share the same long attribute list.

> **Run the full example:** [`examples/names_types_constants.pli`](../examples/names_types_constants.pli) — `pli names_types_constants.pli -o names && ./names`.

---

## Arrays

Arrays look like most languages: declare a size, index from 1 by default (yes, 1 — you'll get used to it!).

### Fixed-size arrays

```pli
 dcl scores(5) fixed bin(31);
 dcl board(3,4) fixed bin(31);  /* 3 rows, 4 cols, row-major */

 scores(1) = 10;
 board(2,3) = 99;
```

Bounds can be explicit: `dcl temps(-10:40) fixed bin(31);` gives you index `-10` to `40`. Negative lower bounds work fine.

### Dynamic arrays: size decided at runtime

Here's the Python/Go-like part. A procedure can take its array size from a parameter — like a slice whose length you only know when the function is called.

```pli
 check: proc(n);
   dcl n fixed bin(31);
   dcl a(n) fixed bin(31);  /* sized when check is entered */

   dcl i fixed bin(31);
   do i = 1 to n;
     a(i) = i * 2;
   end;
 end check;  /* optionally, repeat the name of the procedure for readability */
```

The size is frozen when the procedure (or `begin` block) is entered. Ask about it with `lbound` / `hbound` / `dim` — that's PL/I's `len()`:

```pli
 put skip list(lbound(a));       /* first index, usually 1 */
 put skip list(hbound(a));       /* last index */
 put skip list(dim(a));          /* total element count */
```

> **Python friends:** `hbound(a)` is `len(a)` (minus the 0-vs-1 shift). `dim(a)` of a 2-D array is `rows * cols`.  
> **Go friends:** a dynamic array param is like receiving a slice with a known `len`.

Want a dynamic array in `main`? Read the size first, then enter a `begin` block — the block entry freezes the size:

```pli
 main: proc options(main);
   dcl n fixed bin(31);
   get list(n);

   begin;
     dcl values(n) fixed bin(31);
     /* ... use values here ... */
   end;
 end;
```

### Slices: cross-sections with `*`

An asterisk means "the whole axis" — like `:` in NumPy or Go slices.

```pli
 dcl a(3,5) fixed bin(31);
 a(2,*) = 0;        /* whole row 2, like a[1,:] = 0 in NumPy */

 dcl b(5) fixed bin(31);
 b = a(1,*);        /* copy row 1 into b */
```

A slice on the left writes element-by-element. A scalar on the right broadcasts:

```pli
 a(1,*) = 42;       /* fill row 1 with 42 */
```

**Dynamic later axes.** Any axis of an array may have a runtime extent (not just the first). The bounds are evaluated at block entry, and subscripting uses the live per-axis extents. `LBOUND`, `HBOUND`, and `DIM` read the live bounds. Cross-sections over a dynamic later axis use the live extent for that axis.

```pli
 dcl n fixed bin(31);
 dcl m fixed bin(31);
 dcl a(n, m) fixed bin(31);  /* both axes dynamic */
 a(2, 3) = 42;               /* row-major access with live bounds */
```

### Whole-array math: leave the loop behind

This is the NumPy moment. `a + 1` means "every element plus 1":

```pli
 dcl a(100) fixed bin(31);

 dcl i fixed bin(31);
 do i = 1 to 100;
   a(i) = i;
 end;
 a = a * 2;         /* double every element, no loop */
```

Collapse an array with reductions — `sum` and `prod` are the builtin `sum()`:

```pli
 put skip list(sum(a));    /* 1+2+...+100 */
```

Reductions also accept array expressions in assignments and `return`. Fixed
arrays, local runtime-sized arrays, and `(*)` parameters all use their live
shape. A dot product needs no explicit loop:

```pli
 dot: procedure(a, b) returns(fixed bin(31));
   dcl a(*) fixed bin(31);
   dcl b(*) fixed bin(31);
   return(sum(a * b));
 end dot;
```

For `bit(1)` masks there are `any` and `all` (like Python's `any()` / `all()`).

**Not yet**

- Slices only on plain (non-based, non-defined) arrays for now.
- Both sides of an array assignment must have the same shape.
- Dynamic arrays may now have a runtime bound on any axis (first or later),
  evaluated at block entry; a dynamic multi-axis array lays out as a flat
  row-major buffer of the live extents.

> **Run the full example:** [`examples/arrays.pli`](../examples/arrays.pli) — `pli arrays.pli -o arrays && ./arrays`.

### Factored declarations: share attributes, own initializers

A factored `declare` lets you give several names the same attributes at once — like a tuple destructuring in reverse. Each name still gets its own initializer:

```pli
  dcl (a, b, c) fixed bin(31) initial((1), (2), (3));
  /* a=1, b=2, c=3 */

  dcl (x, y)(5) fixed bin(31) initial((1,2,3,4,5), (5,4,3,2,1));
  /* x = [1,2,3,4,5], y = [5,4,3,2,1] */

  /* iteration factor: (count)(values...) */
  dcl (p, q)(6) fixed bin(31) initial((3)(0), (2)(1,2));
  /* p = [0,0,0,0,0,0] ; q = [1,2,1,2,1,2] */
```

Each name in the parentheses gets its own copy of the dimension and the attribute tail. INITIAL itemlists are **per-name** — `a` initializes `a`, `b` initializes `b`.

You can also share dynamic bounds:

```pli
  dcl n fixed bin(31) init(3);
  dcl (a, b)(n) fixed bin(31);        /* both size n, independent */
  dcl (x, y)(n) fixed bin(31) initial((1,2,3), (4,5,6));
  /* x and y each have their own copy of (1,2,3) and (4,5,6) */
```

Each name evaluates its bounds at block entry and owns its own element buffer. `lbound(a)`, `hbound(b)`, `dim(x)` all work per-name.

---

## Operators & expressions

Precedence, lowest to highest: `||`, then `+ -`, then `* /`, then `**`, then prefix `+ - ^`. `^`, `~` and `¬` all mean "not". The words `and`/`or` spell `&`/`|` if you prefer reading them.

```pli
 dcl r fixed bin(31);
 r = -3 ** 2;      /* -(3**2) = -9, ** binds tightest */

 dcl s char(20) varying;
 s = 'a' || 'b' || 'c';   /* 'abc', || glues strings */

 if r < 0 then put skip list('negative');
```

### Gluing strings with `||`

`||` concatenates — that's `+` for strings in Python or Go. `!!` is an accepted alias; a lone `!` is an error.

```pli
 dcl tag char(20) varying;

 tag = 'user-' || '42';    /* 'user-42' */
 tag = 'user-' !! '42';    /* same thing */
```

Non-strings convert automatically (`char(42)` gives `'42'`), so `'n=' || 42` just works.

### Multiple assignment

A comma-separated target list assigns the same value to several variables. Each
destination applies its own normal assignment conversion; the value is not first
forced into the type of the leftmost target.

```pli
 dcl count fixed bin(31);
 dcl ratio float bin(53);

 count, ratio = 1;       /* count = 1, ratio = 1.0 */
```

### Comparisons

The usual `> >= = < <=` plus `^=` / `¬=` for "not equal". Complex values only support `=` / `^=` part-wise — ordering complex numbers is an error, same as in Python.

**Not yet**

- `**` with complex exponents is served (complex_pow.pli, ADR-182); a few
  remaining edge cases are future work.

> **Run the full example:** [`examples/operators_expressions.pli`](../examples/operators_expressions.pli) — `pli operators_expressions.pli -o ops && ./ops`.

---

## Control flow

### IF / THEN / ELSE

Exactly what you expect:

```pli
 dcl score fixed bin(31);

 get list(score);

 if score >= 90 then 
   put skip list('A');
 else if score >= 80 then 
   put skip list('B');
 else if score >= 70 then 
   put skip list('C');
 else 
   put skip list('needs work');
```

For `bit(1)` conditions, `&` and `|` short-circuit. `&` skips its right
operand when the left is false; `|` skips it when the left is true. This also
applies under `^` (not) and in `do while`, `do until`, and iterative `while`
clauses. A skipped function call has no side effects:

```pli
 if '0'b & validate(score) then
   put skip list('not reached; validate was not called');
```

### DO loops

```pli
 dcl total fixed bin(31);
 dcl i fixed bin(31);

 total = 0;
 do i = 1 to 10;
   total = total + i;
 end;

 do while (total < 1000);
   total = total * 2;
 end;
```

A plain specification without `to`, `by`, `while`, or `repeat` supplies one
value. Separate several such specifications with commas to run the body once
for each value, from left to right. The control variable can be numeric or a
string:

```pli
 dcl item char(5);

 do i = 1, 3, 5;
   put skip list(i);             /* 1, then 3, then 5 */
 end;

 do item = 'TRAIN', 'CAR', 'PLANE';
   put skip list(trim(item));
 end;
```

After the loop, the control variable retains its last value. `leave` exits the
whole loop and `iterate` advances to the next value. A comma-separated list
currently supports these single-value specifications only; iterative `to`,
`by`, `while`, and `repeat` forms cannot be mixed into the list.

> Always declare your loop counter (`dcl i ...`). Undeclared names get an implicit type, which surprises beginners.

### BEGIN blocks are scopes

A `begin ... end` block is a real lexical scope — declarations inside don't leak out. Think `{ ... }` in Go.

```pli
 dcl total fixed bin(31);

 total = 0;
 begin;
   dcl subtotal fixed bin(31);

   subtotal = 10;
   total = total + subtotal;
 end;
 /* subtotal is gone here */
```

### SELECT: the friendly switch

`select` picks the first matching branch — like `match` in Python or `switch` in Go, but simpler (it lowers to an if-chain).

```pli
 dcl status char(10) varying value('pending');
 select (status);
   when ('pending') put skip list('waiting');
   when ('active')  put skip list('working');
   when ('done')    put skip list('finished');
   otherwise        put skip list('huh?');
 end;
```

Without an expression, each `when` is just a condition:

```pli
 select;
   when (score >= 90) put skip list('A');
   when (score >= 80) put skip list('B');
   otherwise put skip list('keep trying');
 end;
```

Rules: at least one `when`, `otherwise` (if present) goes last and only once.

### LEAVE / ITERATE and DO UNTIL

`leave` is `break`, `iterate` is `continue`. `do until` is a post-test loop — the body always runs once, like `do ... while` in C or a `while True: ... if cond: break` in Python.

```pli
 dcl i fixed bin(31);
 do i = 1 to 100;
   if i > 10 then leave;        /* break */
   if mod(i, 2) = 0 then iterate; /* continue: skip evens */

   put skip list(i);
 end;

 dcl step fixed bin(31) init(0);
 dcl done bit(1) init('0'b);

  do until (done);
    step = step + 1;
    if step >= 10 then done = '1'b;
  end;
```

### DO FOREVER

`do forever` is an infinite loop (extension, ADR-370): the body runs at least once and never exits by condition. Use `leave` to exit and `iterate` to re-enter the body — they share the same machinery as `DO WHILE`/`DO UNTIL`. `forever` stays usable as an identifier.

```pli
 dcl i fixed bin(31);
 dcl s fixed bin(31);
 i = 0;
 s = 0;
 do forever;
   s = s + 1;
   i = i + 1;
   if i = 5 then leave;   /* break out of the infinite loop */
   if mod(i, 2) = 0 then iterate; /* re-enter the body */
   s = s + 10;
 end;
 put skip list(s, i);     /* prints 35 5 */
```

### GO TO (use sparingly)

Local `go to` jumps to a label. You'll rarely need it now that `leave`/`iterate`/`select` exist, but it's there.

```pli
 dcl state fixed bin(31);
 state = 1;

 again: state = state + 1;
 if state < 10 then go to again;
```

Jumping *into* an inactive block is an error. Jumping to an enclosing procedure is future work.

A label is a value: it can be kept in a `label` variable or an array of labels, and `go to` through it is the computed jump. An array element can also label a statement as a prefix, which stores that statement's address in the element:

```pli
 dcl l label;
 dcl steps(3) label;

 l = second;
 go to l;                 /* indirect through the variable */
 second:
 steps(1) = third;
 go to (steps(1));        /* and through an array element */

 third:
 steps(1): put skip list('one');    /* an element labels a statement */
 steps(2): put skip list('two');
 steps(3): put skip list('three');

 go to (steps(2));        /* computed: prints 'two', then 'three' */
```

An element prefix takes constant subscripts only, and the array must have a fixed extent (not `controlled`, `based` or a runtime-size array). `initial` values for label arrays are not implemented yet.

> **Run the full example:** [`examples/control_flow.pli`](../examples/control_flow.pli) — `pli control_flow.pli -o flow && ./flow`.

---

## Procedures & functions

Top-level procedures link externally (lower-cased name; ADR-393). Nested procedures see the enclosing procedure's variables through a static link — like a closure that captures its surroundings.

```pli
 main: proc options(main);
   call helper(5);

   helper: procedure(n);
     dcl n fixed bin(31);
     put skip list('n =', n);
   end;
 end;
```

Nesting is for helpers that shouldn't pollute the global namespace.

### Functions with RETURNS

```pli
 add: procedure(a, b) returns(fixed bin(31));
   dcl (a, b) fixed bin(31);
   return(a + b);
 end;

 dcl r fixed bin(31);
 r = add(3, 4);     /* 7 */
```

A `return` with a value in a void procedure (or a bare `return` in a valued function) is an error — the compiler catches the mix-up.

### RECURSIVE: opt in

Every procedure in a call cycle must say `recursive`. Python and Go recurse by default; PL/I asks you to declare it so the compiler can set up fresh storage.

```pli
 fact: procedure(n) recursive returns(fixed bin(31));
   dcl n fixed bin(31);
   if n <= 1 then return(1);
   return(n * fact(n - 1));
 end fact;
```

Forget `recursive` and you'll get a clear diagnostic — add the word and move on.

### OPTIONAL parameters: like default args

Mark a trailing parameter `optional`. Callers can pass `*` or just leave it out, and the callee asks `omitted(p)` / `present(p)`. Think Python default arguments.

```pli
 greet: procedure(name, punct);
   dcl name char(20) varying;
   dcl punct char(5) varying optional;

   if omitted(punct) then 
     put skip list('hi ' || name);
   else 
     put skip list('hi ' || name || punct);
 end greet;

 call greet('sam', '!');
 call greet('sam', *);
 call greet('sam');       /* all fine */
```

### Multiple entry points

One body, several names, via `entry` — handy for related calculations that share state:

```pli
 area: procedure(d) returns(fixed bin(31));
   dcl d fixed bin(31);
   dcl r fixed bin(31);

   r = d * d;
   return(r);

   cube: entry(d) returns(fixed bin(31));
     r = d * d * d;
     return(r);
 end area;
```

`area(5)` is 25, `cube(5)` is 125.

### External names and entry options

`extcase` controls how an external entry or variable name is spelled: `lower`, `asis` or `upper`.

```pli
 declare extname entry options(extcase(asis));
```

Entries and procedures can also carry `cmpat`, `amode31`/`amode64`, `rent` and `suppress` options; these are recorded as metadata and do not change the generated ABI.

### Where a call returns

An `entry` declaration can move the return point of its calls with `abnormal`:
control goes to the named label instead of the statement after the `call`. Old
report writers use this to keep one error path for a family of subroutines.
`normal` is the default and cancels it.

```pli
 dcl step entry abnormal(bail);
 call step;              /* if step returns at all, control lands at bail */
 put skip list('this runs only if the entry is not abnormal');
 bail:
 put skip list('cleanup path');
```

The label must be a top-level label of the procedure that declares the entry,
and `abnormal` cannot be combined with `returns`.

> **Run the full example:** [`examples/procedures_functions.pli`](../examples/procedures_functions.pli) — `pli procedures_functions.pli -o procs && ./procs`.

---

## Packages: grouping code

A `package` groups procedures under one scope — like a Go package or a Python module. `exports(...)` picks what's visible outside; the rest stays private. Package-level data is shared by member procedures.

```pli
 mathlib: package exports(doubleit);
   doubleit: procedure(x) returns(fixed bin(31));
     dcl x fixed bin(31);
     return(helper(x) + x);
   end;

   helper: procedure(x) returns(fixed bin(31));
     dcl x fixed bin(31);
     return(x + 1);
   end;
 end;
```

> **Go friends:** `package ... exports(...)` is `package mathlib` plus capitalised (exported) names.  
> **Python friends:** it's a module where `exports` is your `__all__`.

> **Run the full example:** [`examples/packages.pli`](../examples/packages.pli) — `pli packages.pli -o pkgs && ./pkgs`.

---

## First-class procedures

An `entry ... variable` holds a procedure value — like a function variable in Go or a Python callable. Assign different procedures, pass them to dispatchers as callbacks.

```pli
 dcl on_get entry(fixed bin(31))
   returns(fixed bin(31)) variable;

 on_get = add1;             /* point at a function */
 put skip list(on_get(41)); /* call through it: 42 */

 on_get = dbl;              /* re-point, now 82 */
 put skip list(on_get(41));
```

Callbacks are just parameters with the same shape:

```pli
 dispatch: procedure(cb) returns(fixed bin(31));
   dcl cb entry(fixed bin(31))
     returns(fixed bin(31)) variable;

   return(cb(41));
 end;

 put skip list(dispatch(add1));  /* 42 */
```

> **Python friends:** `on_get = add1` is `on_get = add1` — then `on_get(41)` calls it. Same idea.  
> **Go friends:** think `var onGet func(int) int`.

> **Run the full example:** [`examples/first_class_procedures.pli`](../examples/first_class_procedures.pli) — `pli first_class_procedures.pli -o firstcls && ./firstcls`.

---

## Storage: BASED, CONTROLLED, ALLOCATE/FREE

> Beginner tip: you can skip this on first read. Automatic storage (plain `dcl`) covers most programs. Come back when you want linked lists, pools, or manual lifetimes.

### Static: values that outlive calls

`static` gives a variable program-lifetime storage: it is born once and keeps
its value across calls, recursions, and block re-entries — like a static local
in C, but initialised once at program start, not on every first use.

```pli
 counter: procedure options(main);
    call bump;
    call bump;      /* prints 1, then 2 */
    bump: procedure;
       dcl n fixed bin(31) static initial(0);
       n = n + 1;
       put skip list(n);
    end bump;
 end counter;
```

`static initial(...)` values are set when the program starts, so they must be
compile-time constants — a folded constant expression like `initial(5+3)` is
fine; anything that needs runtime work is diagnosed. `static` cannot combine
with `based`, `defined`, `controlled` (outside a package), `file`, or
`parameter`, and a `static` inside a `begin` block is diagnosed in this
stage, since program-lifetime storage must not come and go with block
activations. `external static` shares
one storage cell across separately compiled units.

### BASED: data behind a pointer

A `based(p)` structure has no storage of its own — it borrows it through pointer `p`. That's how you build lists, trees, graphs. `p -> rec.field` is the explicit "through this pointer" form.

```pli
 dcl 1 target,
       2 value fixed bin(31);

 dcl p pointer;
 dcl 1 view based(p),
       2 value fixed bin(31);

 p = addr(target);       /* p points at target */
 view.value = 42;        /* writes target.value */

 put skip list(target.value);    /* 42 */
 put skip list(p -> view.value); /* same, explicit form */
```

> **Go friends:** `based(p)` is like a struct accessed through a pointer, and `addr(x)` is `&x`.

The locator can reach an array member too: `q -> view.items(i)` indexes `items` through `q`, even when `view` is declared `based(p)`. Store and load both follow the locator, so several pointers can address the same layout. In a `byaddr` procedure, assigning through a locator-qualified member updates the caller's storage as expected.

### CONTROLLED: a stack of generations

`controlled` keeps a last-in-first-out stack of values. `allocate` pushes a fresh one, plain references see the newest, `free` pops. The declaration pushes a default generation on entry so first use just works.

```pli
 dcl c fixed bin(31) controlled;

 allocate c;    /* generation 1 */
 c = 11;

 allocate c;    /* generation 2 */
 c = 22;

 free c;        /* back to 11 */
```

### ALLOCATE / FREE on the heap

With `set`, `allocate` hands you a fresh heap block in a pointer:

```pli
 dcl p pointer;
 dcl 1 rec based(p),
       2 data fixed bin(31);

 allocate rec set(p);   /* fresh block, p points at it */
 p -> rec.data = 99;

 free rec;              /* release it */
```

Any locator-valued reference (a pointer or an offset) can be the locator: `free pool(i) -> rec;` and `free head -> node.next -> rec;` release the block that reference points at, and `free (a -> rec, b -> rec);` frees several in one statement.

**Not yet**

- `set` on a controlled allocate warns and is ignored (it's stack-managed, not heap).
- A few exotic combinations (dynamic-extent character members mid-structure, `bit(n>1)` controlled arrays in spots) are diagnosed.

> **Run the full example:** [`examples/storage_based_controlled.pli`](../examples/storage_based_controlled.pli) — `pli storage_based_controlled.pli -o storage && ./storage`.

---

## AREA & OFFSET regions

An `area` is a memory pool for `based` allocation; an `offset` is an opaque locator into one. Blocks come out of the pool and free in any order with reuse — like an arena allocator in Go or a quick scratch buffer you bulk-free.

```pli
 dcl region area(4096);
 dcl pa offset(region);
 dcl 1 slot based(pa),
       2 v fixed bin(31);

 allocate slot in(region) set(pa);
 slot.v = 11;

 free slot in(region);
 pa = null();
```

When an offset names its area (`offset(region)`), `allocate ... set(...)` without `in(...)` takes the block from that area, and `free` without `in(...)` returns it there. An explicit `in(...)` wins; an offset declared without an area needs `in(...)`.

An `area` parameter can take any size: `dcl a area(*)` inherits the size from the argument, so the callee allocates in the caller's region.

An array of areas gives every element its own region — handy for a fixed set of pools:

```pli
 dcl pools(2) area(4096);

 allocate slot in(pools(1)) set(pa);   /* pool 1 */
```

A `static` area keeps one region for the whole program instead of one per call.
A block allocated in a procedure is still valid after the procedure returns, and
a later activation can free it:

```pli
 dcl a area(4096) static;

 allocate slot in(a) set(pa);   /* the region outlives this activation */
```

An `external` area is one region shared by every module that declares it. The
first module to use it creates it, and a block one module allocates another can
free:

```pli
 dcl region area(4096) external;   /* same region in every module */
```

An offset can move by a byte count, and two offsets can be measured against each other — the way to walk a variable-length block when a structure does not describe every byte:

```pli
 dcl q offset(region);
 q = offsetadd(pa, 4);          /* four bytes past the block */
 if offsetdiff(q, pa) ^= 4 then put skip list('bad walk');
```

`offsetsubtract(q, n)` is `offsetadd(q, -n)`, and the count accepts a scaled decimal or a negative value. There is no bounds check.

An array of offsets holds several blocks from one region. Each element is a full locator — set it with `allocate`, qualify a based reference with it, free through it, or move it with `offsetadd`:

```pli
 dcl slots(2) offset(region);

 allocate slot in(region) set(slots(1));
 allocate slot in(region) set(slots(2));
 slots(1) -> slot.v = 11;
 free slots(1) -> slot in(region);
```

**Not yet**

- `OFFSETVALUE` (an integer displacement to an offset) is not served: an
  offset here holds an absolute address. An area declared as a structure member
  is diagnosed with rule (20). A member OFFSET's declared area is not recorded,
  so a member `set(...)` or `free` needs an explicit `in(...)`.

> **Run the full example:** [`examples/area_offset.pli`](../examples/area_offset.pli) — `pli area_offset.pli -o arena && ./arena`.

---

## DEFINED & iSUB overlays

`defined` makes one variable share another's storage — a zero-cost view, no copy. Like a `union` in C or `memoryview` in Python.

```pli
 dcl x fixed bin(31);
 dcl y fixed bin(31) defined x;  /* same memory as x */

 x = 7;
 put skip list(y);               /* 7 */
```

A defined array starts at its base's first element and only has to fit, so a
shorter or differently shaped view of the same storage works:

```pli
 dcl table(100) fixed bin(31);
 dcl header(4) fixed bin(31) defined table;   /* table(1:4) */
 dcl grid(2,2) fixed bin(31) defined table;   /* the same four */
```

The element type and size must match the base element's.

Overlay a different type of the same size to reinterpret bytes — a memory view,
like a C union member:

```pli
 dcl word fixed bin(31);
 dcl cents fixed dec(9) defined word;   /* the same four bytes */

 word = 7;
 put skip list(cents);                  /* 7, viewed as FIXED DECIMAL(9) */
```

iSUB builds a sliding view into one axis of an array without copying — like a slice that stays linked to the original:

```pli
 dcl x(10,10) fixed bin(31);
 dcl r(10) fixed bin(31) defined x(1, 1sub);

 x(1,1) = 5;
 put skip list(r(1));            /* 5, tracks x */
```

Affine forms like `x(m*1sub + c)` are served too.

`kSUB` names the item's k-th subscript, so an overlay of any rank works. The
axes may cross — a transposed view — and one dummy may drive several base axes:

```pli
 dcl g(3,4) fixed bin(31);
 dcl t(4,3) fixed bin(31) defined g(2sub, 1sub);   /* t(i,j) = g(j,i) */

 dcl sq(5,5) fixed bin(31);
 dcl diag(5) fixed bin(31) defined sq(1sub, 1sub); /* sq(i,i) */
```

`position` slices a character string in place — the item is a window that starts
at the n-th character of the base (counting from 1) and must fit inside it:

```pli
 dcl buf char(20) initial('0123456789ABCDEFGHIJ');
 dcl mid char(5) defined buf position(6);  /* '56789' */

 mid = 'vwxyz';                            /* buf(6:10) is now 'vwxyz' */
```

A base subscript may be an expression; it is re-evaluated at every reference, so
the alias follows the index — like a pointer you can retarget by changing a variable:

```pli
 dcl a(10) fixed bin(31);
 dcl i fixed bin(31);
 dcl y fixed bin(31) defined a(i);   /* y is a(i), for the current i */

 i = 3;
 y = 30;                             /* a(3) = 30 */
 i = 7;
 put skip list(y);                   /* a(7), re-evaluated here */
```

**Not yet**

- every item subscript must be mapped by a dummy; a runtime base subscript keeps the item a scalar of the base's element type; `position` needs a scalar character item over a character base (a bit-string position is an error); the base must be in the same or an enclosing scope.
- a defined *structure* (a record layout over another variable's storage) is now supported when the item and base agree in ALIGNED/UNALIGNED and the item's storage size fits within the base's. Example:

```pli
  declare 1 base,
           2 x fixed bin(31),
           2 y fixed bin(31);
  declare 1 view defined base;     /* same-type overlay */
  view.x = 42;                     /* writes to base.x */
```

For different shapes with the same total size and compatible alignedness:

```pli
  declare 1 rec unaligned,
           2 a fixed bin(31),
           2 b fixed bin(31),
           2 c fixed bin(31);
  declare 1 view defined rec unaligned,
           2 lo fixed bin(15),
           2 hi fixed bin(15),
           2 rest fixed bin(31);   /* 12-byte packed overlay */
  view.lo = 7; view.hi = 42;       /* rec.a and rec.b change */
```

An alignedness mismatch (e.g., `ALIGNED` item over `UNALIGNED` base) or a size mismatch is diagnosed.

> **Run the full example:** [`examples/defined_isub.pli`](../examples/defined_isub.pli) — `pli defined_isub.pli -o overlays && ./overlays`.

---

## Conditions: ON / SIGNAL / REVERT

PL/I has resumable conditions with dynamic scope — think `try/except` in Python, except the handler can fix things and *resume* right after the faulting statement.

```pli
 on error begin;
   put skip list('caught an error');
 end;

 signal error;          /* run the handler, then resume */

 put skip list('resumed');
 revert error;          /* pop the handler */
```

Supported: `error`, `size`, `subscriptrange`, `zerodivide`, `conversion`, `stringrange` (opt-in with a `(stringrange):` prefix, as IBM defines it), `finish` in a task, `area` for regions, `underflow` and `overflow` for floating-point results, `fixedoverflow` for decimal arithmetic, plus your own named conditions.

`on underflow` catches a floating-point result below the smallest normal value
(including a `*`, `/` or `**` that loses the whole exponent range). The result
becomes zero, and with no unit the runtime prints a message and continues:

```pli
 on underflow put skip list('tiny result');

 x = small * small;   /* x is 0 */
```

`on overflow` catches a floating-point result too large for the double range.
IBM's implicit action is a message followed by `error`, and a unit that
*returns* raises `error` too — so a handler that wants to continue needs an
`on error` unit, otherwise the program aborts:

```pli
 on overflow begin;
   put skip list('result out of range');
 end;
 on error begin;
   put skip list('continuing after the overflow');
 end;

 x = huge * 10.0;    /* the overflow unit runs, then the error unit */
```

`on fixedoverflow` catches a `FIXED DECIMAL` `+`, `-` or `*` whose result
needs more than the 31 digits PL/I allows. It is never raised for
`FIXED BINARY`, and a unit that returns just resumes (the value is
undefined):

```pli
 on fixedoverflow put skip list('decimal result too long');

 big = 1000000000000000;
 c = big * 10000000000000000;   /* 1e31: 32 digits */
```

`on area` catches a region that cannot satisfy an `allocate`, and a pointer
that does not belong to the region in `free`/`offset`. A unit that resumes
leaves the operation undone — the locator is not changed and the block stays
live:

```pli
 on area put skip list('region full');

 allocate rec in(region) set(p);   /* refused: p keeps its old value */
```

`on finish` runs inside a task when the procedure the task was created for
returns — before its event completes, so a `wait` sees the cleanup:

```pli
 call worker event(done);
 wait(done);

 worker: procedure;
    on finish put skip list('task done');
 end worker;
```

A `begin` ON-unit is a block, so it can declare its own work variables. They shadow outer names and keep their value for as long as the handler stays established:

```pli
 on error begin;
   dcl tries fixed bin(31) init(0);
   tries = tries + 1;
   put skip list('caught', tries);
 end;
```

A unit can also read and write the establishing procedure's fixed-size arrays
and structures by subscript or by qualified member name — it captures their
storage, not a copy. `BASED`, `CONTROLLED` and variable-extent storage still
cannot be reached from a unit.

Bounds-checking example — the handler runs, then execution resumes with the index clamped:

```pli
 dcl a(5) fixed bin(31);
 dcl i fixed bin(31);

 on subscriptrange put skip list('bad index');

 i = 0;
 put skip list(a(i));   /* traps, prints, resumes as a(1) */
```

`size` catches arithmetic overflow (binary, decimal wrap, float-to-fixed). Great for money code where silent wrap would be a bug:

```pli
 dcl total fixed dec(7,2);
 dcl bump fixed dec(7,2);

 bump = 99999.99;

 on size begin;
   put skip list('would overflow, capping');
   total = 99999.99;
 end;

 total = total + bump;
 revert size;
```

### One-statement opt-outs

Prefixes like `(nosize)` / `(nosubscriptrange)` / `(nozerodivide)` / `(noconversion)` / `(nounderflow)` / `(nooverflow)` / `(nofixedoverflow)` skip the check for one statement when you've already validated it:

```pli
 (nosubscriptrange): a(i) = 0;  /* trust me, i is fine */
```

`check` puts a check back on for one statement, and `nocheck` turns checks off. Both take a list of conditions, or `all`; `nocheck` on its own turns every check off:

```pli
 (nosize):
    do;
       total = total + bump;
       (check(size)): total = total + bump;   /* this one traps */
    end;

 (check(all)): y = substr(s, 5, 10);   /* raises stringrange */
 (nocheck): x = fixed(text);           /* no conversion trap */
```

`check` also works on a `procedure` statement, where it scopes the whole body (nested procedures included):

```pli
 (nosize): fast_path: procedure;
   /* every statement here runs without overflow traps */
 end fast_path;
```

The command-line `--no-size-checks` (and `-O2`/`-O3`, which imply it) wins over `check`: that switch means "this program never overflows", so the traps stay out.

> **Python friends:** `on ... / signal ...` is `try: ... except: ...` that resumes instead of jumping to the except's end. `revert` is leaving the `with` block.

**Not yet**

- Keyed-I/O conditions are diagnosed. `go to` inside an `on`-unit to a label
  in the same procedure (ADR-350) and `return(value)` from an establishing
  procedure (ADR-076) are served. The underflow and overflow checks cover the
  arithmetic operators; complex arithmetic and the math built-ins are not
  instrumented. `fixedoverflow` is raised from `FIXED DECIMAL` `+ - *`; a
  decimal intermediate that wraps the 64-bit storage still takes the `size`
  path (exact 19-31 digit arithmetic is still open).

> **Run the full example:** [`examples/conditions.pli`](../examples/conditions.pli) — `pli conditions.pli -o conds && ./conds`.

---

## Concurrency: TASK, EVENT, WAIT, DELAY

`call ... event(e)` runs a procedure as a *task*: a lightweight execution
context (a fiber) that the runtime multiplexes on a small pool of OS
threads, the way Go runs a goroutine. `wait(e)` blocks until it's done;
`event(e)` polls it. Think goroutines + `WaitGroup`, or Python threads +
`join()`.

```pli
 dcl done event;
 dcl counter fixed bin(31) init(0);

 call worker event(done);
 wait(done);                       /* join the worker */

 if counter = 1 then put skip list('PASS');

 worker: procedure;
   counter = counter + 1;
 end worker;
```

Overlap work while the background task runs, then join:

```pli
 dcl done event;
 dcl total fixed bin(31);

 call background_sum event(done);
 /* ... do other work here ... */
 wait(done);

 put skip list('sum =', total);

 background_sum: procedure;
   dcl i fixed bin(31);

   do i = 1 to 1000000;
     total = total + i;
   end;
 end background_sum;
```

Poll instead of blocking with the `event()` built-in (`'1'b` means done):

```pli
 do while (^event(done));
   put skip list('still working...');
   delay(50);       /* sleep 50 ms */
 end;
```

Also: `call ... task[(t)]` requests an async task; `call ... priority(p)` sets the
spawned task's absolute priority to the caller's priority plus `p` (default 0)
(ADR-298); `priority(tk)` reads it back relative to the caller, and
`priority(tk) = n` changes it for a live task; task/event arrays, elements
`ev(i)`, and members `s.ev` work.

> **Go friends:** `call f event(e); ... wait(e);` is `go f(); ... wg.Wait()`. `event(e)` polling is a non-blocking channel check.

### The knobs

The runtime reads three environment variables, all optional:

| Variable | Default | Meaning |
|---|---|---|
| `PLI_TASK_MODEL` | `fiber` | `fiber` (the default) or `os` — the legacy model, one OS thread per task (**deprecated**, ADR-408) |
| `PLI_TASK_WORKERS` | `min(cores, 8)` | how many OS threads run the tasks |
| `PLI_TASK_STACK` | `8388608` | the task stack ceiling in bytes (the pages are committed on demand) |

`PLI_TASK_MODEL=os` is the deprecated escape hatch (ADR-408): it restores the
old behaviour (one OS thread per task) for A/B runs. It still works on every
platform, but new platforms are fiber-only and the runtime prints a deprecation
warning when it is selected.

**Not yet**

- You must `wait` before the block exits, or the event's storage may vanish while the task still runs. External `CALL TASK` of entry procedures is supported; function-async tasks remain diagnosed.
- The fiber backend exists for x86-64, AArch64 and RISC-V64 and runs in CI on
  Linux, macOS and Windows; Windows has a dedicated backend per architecture
  (x86-64: ADR-239; ARM64: ADR-408, which also maintains the TEB stack limits
  across a switch). The tasking matrix per backend is tracked in
  `docs/DEFERRED-WORK.md` (C1).
- Under the fiber model, a stream `get` from a file and a record `read` both
  park the task (and free its worker) until the read completes, using the same
  helper-thread mechanism as standard input (ADR-238, ADR-298, ADR-342).
  Reading *standard input* likewise parks rather than blocking.

A task that runs out of stack is reported, not left to die quietly:
`TASK: stack overflow (the task's stack ran out)`, and the program stops
with exit code 134 (ADR-239).

> **Run the full example:** [`examples/concurrency.pli`](../examples/concurrency.pli) — `pli concurrency.pli -o conc && ./conc`.

---

## Preprocessor

`%include` pulls in another file; `%xinclude` is the include-once form for shared headers.

```pli
 %xinclude common, io;  /* includes files common.inc, io.inc */
```

Centralise widths and layouts in an include:

```pli
 /* config.inc */
 %declare max_records value(1000);
 %activate max_records;

 %include 'config.inc';

 dcl table(%max_records) char(80) varying;
```

`%if / %then / %else` with `%declare` / `%activate` selects code — like build tags or feature flags for debug vs. release:

```pli
 %declare debug value(1);
 %activate debug;
 %if debug = 1 %then put skip list('debug is on');
 %else put skip list('debug is off');
```

`%replace name by <tokens>;` substitutes an identifier with source text before parsing.

### Where includes are found

1. The including file's directory.
2. Repeatable `-I` flags (first match wins).
3. `PLI_INCLUDE_PATH` (path-list separated: `;` on Windows, `:` elsewhere, like `CPATH`).
4. `include/` and `inc/` found by walking up from the source and from the `pli` executable.
5. Static system paths (`/usr/include`, `/usr/local/include`) on Linux/macOS.
6. Executable-relative `share/pli/include`.

Use `-v` to list the configured paths.

**Not yet**

- `%do`, `%go to`, and preprocessor procedures are now served (ADR-316):
  `%DO [v=e1 TO e2 [BY e3]]`, `%GOTO label`/`%GO TO label`, and
  `%PROCEDURE`/`%PROC` with `%RETURN`. Remaining gaps, if any, are logged
  per-batch.

> **Run the full example:** [`examples/preprocessor.pli`](../examples/preprocessor.pli) (with `preprocessor_defs.inc` next to it) — `pli preprocessor.pli -o pp && ./pp`.

---

## Input & output

### List-directed: the easy path

`put list(...)` prints, `get list(...)` reads. `skip` starts a new line. This is `print` / `input().split()` — order matters, formatting is automatic.

```pli
 dcl name char(20) varying;
 dcl count fixed bin(31);

 put skip list('Enter name:');
 get list(name);

 put skip list('Hello,', name);
```

`get` reads stdin (`sysin`), `put` writes stdout (`sysout`). Redirect from a file and it just works. Whole arrays transmit element-by-element in row-major order.

`string(ref)` routes output into (or input from) a character variable instead of the terminal — like `io.StringIO` in Python:

```pli
 dcl buf char(100) varying;
 put string(buf) list('n=', 42);
```

### Edit-directed: precise columns

`put edit ... (...)` pairs each value with a format item — like `printf` / `format()`. Use it for reports and fixed-width files.

```pli
 dcl a fixed bin(31);
 dcl b char(4) varying;

 a = 123;

 put edit(a) (f(6));      /* right-justified, 6 wide */
 get edit(b) (a(4));      /* 4-char field */
```

Served items: `f(w,d)`, `e(w,d)`, `a(w)`, `x(w)`, `skip(n)`, `page`, `line(n)`, `b(n)`, `c(re,im)`, `col(n)`, and `(n)(...)` repetition groups. Labelled `format` statements plus remote `r(label)` splicing work too.

The `c(re,im)` complex format accepts `F`, `E`, or `P` (picture) for each real part:
```pli
  dcl z complex;
  z = 12 + 7i;

  /* both parts as picture */
  put edit(z) (c(p('999V.99'), p('999V.99')));

  /* mixed: real as F, imag as picture */
  put edit(z) (c(f(8,2), p('999V.99')));

  /* single inner serves both parts */
  put edit(z) (c(p('999V.99')));
```

`line(n)` also works as a stream option on `get`/`put` and advances to line n
(a newline-count approximation, not a tracked page counter). `put ... copy`
echoes the rest of the current input line to the output, which is handy for
keeping a transcript while reading a field.

### DATA-directed: self-describing dumps

`put data(x, y)` prints `name=value` pairs; `get data` reads them in any order and skips unknown names. Great for configs and debugging — like `repr()` of your variables. A scalar `complex` value uses the list-directed `re+imI` image, so `put data(z)` writes `Z=7-3I` and `get data(z)` reads it back.

```pli
 dcl 1 config,
       2 host char(20) varying,
       2 port fixed bin(31);

 get data(config);   /* reads host='...', port=8080 */
 put data(config);   /* echoes it back */
```

### Files & records

A file is a scalar name, not data: `dcl f file;` declares one file, and a
dimension (`dcl f(3) file;`) would be an array of file variables, which this
compiler diagnoses. Declare one name per file.

```pli
 dcl f file;

 open file(f) title('data.txt') output;
 put file(f) list('hello');
 close file(f);

 open file(f) record sequential input
   title('rec.dat');

 read file(f) into(a);
 write file(f) from(a);
 close file(f);
```

A sequential record file can be opened `update` to rewrite or delete records on
the way through, with `on endfile` telling the loop to stop:

```pli
 dcl f file;
 on endfile(f) eof = '1'b;
 do while(^eof);
    read file(f) into(rec);
    if ^eof then do;
       if rec = 2 then rewrite file(f) from(20);
       else if rec = 4 then delete file(f);
    end;
 end;
```

`open file(f) ... linesize(n)` sets a per-file line width; list-directed output
to that file wraps to a new line when the next item would exceed it. The
default (no `linesize`) never wraps, preserving existing output.
`pagesize(n)` records a page size for the file (page tracking only).
`ident(expr)` is accepted and type-checked but has no runtime effect on
regular files. The same applies to `close file(f) ident(expr)` — the option
is parsed and discarded (rule (103)), keeping hand-written source portable.
`environment(...)` is not a valid `open` option and is
diagnosed; it may appear on `declare f environment(...)` as an
implementation-defined file attribute.

`buffered`, `unbuffered`, and `exclusive` are accepted as file modifiers on
both `declare file ...` and `open file(...) ...` (rules 39, 40, 100, 101).
They are implementation-dependent attributes with no runtime effect in this
compiler — the options are parsed, type-checked, and silently ignored, so
hand-written source using them compiles and runs portably.

An `open` that cannot open its file raises `undefinedfile(f)`. Without a
handler the program stops with an error; a handler runs, and control resumes
after the `open` with the file still closed:

```pli
 dcl in file;
 on undefinedfile(in) put skip list('input file is missing');
 open file(in) input title('missing.dat');
 /* the open failed: reading from IN now raises error */
```

`display(x)` prints one value plus a newline (handy for quick debugging).
`display(x) reply(v)` prints `x` and then reads the next input line into the
character variable `v` — a prompt and its answer in one statement.
`display(x) event(e)` completes the event `e` once the display (and any reply)
finishes; `reply` and `event` may appear in either order.

**Partially served**

- Sequential record `read`/`write`/`rewrite`/`delete` (update), `ignore(n)`,
  `set(p)`, `locate(v)`, `nolock`, `unlock`, `event(ev)` are served, plus
  `keyed`/`direct` organisations with `key`/`keyto`/`keyfrom` via a `.dat`+`.kix`
  sidecar (`keyed_record.pli`). `locate`/`unlock`/`ignore` on keyed `char` are
  served; other keyed forms follow the same evidence. Record I/O is fixed-size
  binary only (FIXED 8B, FLOAT 8B, CHAR(n) nB, BIT(1) 1B).

> **Run the full example:** [`examples/input_output.pli`](../examples/input_output.pli) — `pli input_output.pli -o io && ./io` (writes `io_demo.txt` in the current directory).

---

## A tour of built-ins

Built-ins are ordinary names (case-insensitive) recognised after parsing — see the [Built-ins guide](./guides/builtins.md) for the full reference. If you know Python's `str` methods and `math` module, you know most of these.

Strings (think `str` methods):

```pli
 dcl email char(40) varying;

 email = 'user@example.com';

 if index(email, '@') > 0 then  /* '@' in email */
   put skip list('valid');

 put skip list(length(email));     /* len(email) */
 put skip list(substr(email, 1, 4));  /* email[0:4] */
 put skip list(trim('  hi  '));    /* 'hi'.strip() */
 put skip list(uppercase(email));  /* .upper() */
```

`uppercase` uses the current length of adjustable character arguments,
including varying strings. You can also declare a built-in explicitly:

```pli
 dcl uppercase builtin;
 put skip list(uppercase(email));
```

The declaration reserves the name for the built-in; calls otherwise work as
usual.

`length(x)` returns the current length of a varying string and the declared
length of a nonvarying one. `maxlength(x)` returns its maximum capacity. Both
character and bit strings can be varying; bit-string lengths are counted in
bits. Use `copy` with `maxlength` to fill a value to its capacity:

```pli
 dcl bits bit(9) varying;

 bits = copy('1'b, maxlength(bits));  /* 111111111'b */
 email = copy('-', maxlength(email)); /* 40 dashes */
```

For a one-dimensional character array, `index` and `substr` operate on every
element. Scalar arguments are reused for each element, and another array can
supply positions or lengths. `string` joins the array elements in order:

```pli
 dcl words(3) char(8) varying initial('CAT', 'DOG', 'FOX');
 dcl where(3) fixed bin(31);

 where = index('CAT DOG FOX', words);
 words = substr(words, 1, 2);
 put skip list(string(words));       /* CADOFO */
```

`string` currently supports static one-dimensional character arrays, not
structures or general aggregates.

Numbers and math (think `math` + `sum`):

```pli
 put skip list(abs(-7));        /* 7 */
 put skip list(mod(17, 5));     /* 2, like % */
 put skip list(min(3, 8, 1));   /* 1 */
 put skip list(sqrt(9.0));      /* 3.0 */
 put skip list(sum(a));         /* sum(a) */
```

Conversions (think `str()` / `int()`):

```pli
 dcl s char(24) varying;
 s = char(42);          /* '42' */

 dcl n fixed bin(31);
 n = fixed('1234');     /* 1234 */
 n = fixed(trim(input));/* parse after stripping blanks */
```

Dates, addresses, and friends: `date()` gives `YYYYMMDD`, `time()` gives `HHMMSS`; `addr(x)` is `&x` and `null()` is `None`/`nil` for pointers.

> **Run the full example:** [`examples/builtins_tour.pli`](../examples/builtins_tour.pli) — `pli builtins_tour.pli -o bitour && ./bitour`.

---

## C interoperability

Call C like `ctypes` (Python) or `cgo` (Go). Declare the C function as an `entry` with `options(linkage(system))` (or `byvalue`), then call it. PL/I passes scalars by reference by default; the linkage option marshals them as C values.

The default external symbol name is the lower-cased PL/I identifier (ADR-393); an upper-case C function requires EXTERNAL('ExactName').

```pli
 dcl c_add entry(fixed bin(31), fixed bin(31))
   returns(fixed bin(31))
   options(linkage(system)) external('c_byval_add');

 dcl r fixed bin(31);
 r = c_add(3, 4);      /* calls the C function */
```

```c
 int c_byval_add(int a, int b) { return a + b; }
```

`byaddr(x)` passes one structure argument by address so the callee's writes are visible (otherwise structures copy by value):

```pli
 call proc(byaddr(mysize));
```

`char(n) varyingz` arrives at a by-value C entry as a bare NUL-terminated `char *` — no length juggling.

**Not yet**

- Only scalar and pointer C parameters by value for now; structure-valued C returns via the hidden-buffer convention are diagnosed.

> **Run the full example:** [`examples/c_interop.pli`](../examples/c_interop.pli) with [`examples/c_interop_helper.c`](../examples/c_interop_helper.c) — `clang -c c_interop_helper.c && pli c_interop.pli c_interop_helper.o -o cinterop && ./cinterop`.

---

`BIT` values of any width may be compared with `=`, `^=`, `<`, `<=`, `>`, `>=`, `¬>` and `¬<`; padding bits do not participate in the result (ADR-283/ADR-377). Converting a `BIT(n)` value to a number is served for `n <= 128` via i128 packing/unpacking (bit_wide_conv.pli, ADR-378); `n > 128` is diagnosed.

*Next steps: [grammar coverage*](./docs/GRAMMAR-COVERAGE.md) f*or rule-by-rule status and *`tests/`* for runnable examples behind each feature.*
