#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# Signed overflow and zero divisors must trap, including at optimization.
set -u
PLI=${PLI:-./build/cmake/pli}
OUT=tests/security/out/arithmetic_guards
mkdir -p "$OUT"

EXE=
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) EXE=.exe ;;
esac

cat > "$OUT.pli" <<'EOF'
 /* CWE-190 and CWE-369 equivalents: arithmetic failures are conditions. */
 arithmetic_guards: procedure options(main);
    declare x fixed bin(31);
    declare zero fixed bin(31);
    declare hits fixed bin(31);
    hits = 0;
    zero = 0;

    on size hits = hits + 1;
    x = 2147483647;
    x = x + 1;
    if hits ^= 1 | x ^= -2147483648 then do;
       put skip list('FAIL signed overflow', hits, x);
       stop;
    end;

    on zerodivide hits = hits + 10;
    x = 7 / zero;
    if hits ^= 11 | x ^= 0 then do;
       put skip list('FAIL zero divide', hits, x);
       stop;
    end;
    x = mod(7, zero);
    if hits ^= 21 | x ^= 0 then do;
       put skip list('FAIL zero modulo', hits, x);
       stop;
    end;

    put skip list('PASS arithmetic_guards');
 end arithmetic_guards;
EOF

for opt in O0 O2; do
  if ! "$PLI" "-$opt" --size-checks "$OUT.pli" \
       -o "$OUT.$opt$EXE" >"$OUT.$opt.compile" 2>&1; then
    echo "FAIL arithmetic_guards: $opt compilation failed"
    cat "$OUT.$opt.compile"
    exit 1
  fi
  out=$("$OUT.$opt$EXE" 2>&1)
  rc=$?
  case "$out" in
    *PASS*arithmetic_guards*) ;;
    *)
      echo "FAIL arithmetic_guards: $opt execution failed"
      echo "$out"
      exit 1
      ;;
  esac
  if [ "$rc" -ne 0 ]; then
    echo "FAIL arithmetic_guards: $opt exited $rc"
    exit 1
  fi
done

echo "PASS arithmetic_guards"
exit 0
