#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# Deliberately unsafe programs must produce precise ASan/UBSan findings.
set -u
PLI=${PLI:-./build/cmake/pli}
OUT=tests/security/out/sanitizer_detection
mkdir -p "$OUT"
. tests/driver/sanitizer_common.inc

case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*)
    echo "SKIP: the sanitizer runtime setup is Unix-only"
    exit 0
    ;;
esac

CC=$(san_cc)
if [ -z "$CC" ]; then
  echo "SKIP: no clang from the compiler's own LLVM (set LLVM_BINDIR)"
  exit 0
fi
SAN="-fsanitize=address,undefined -fno-sanitize-recover=all"
if ! san_build_runtime "$CC" "$SAN" "$OUT/rt"; then
  echo "FAIL sanitizer_detection: the runtime did not compile"
  tail -5 "$OUT/rt/"*.log 2>/dev/null
  exit 1
fi

cat > "$OUT/stack_buffer_overflow.pli" <<'EOF'
 /* CWE-121: a disabled subscript check permits an invalid stack write. */
 stack_buffer_overflow: procedure options(main);
    declare a(4) fixed bin(31);
    declare i fixed bin(31);
    i = 5;
    a(i) = 42;
 end stack_buffer_overflow;
EOF

cat > "$OUT/heap_buffer_overflow.pli" <<'EOF'
 /* CWE-122: a disabled subscript check permits an invalid heap write. */
 heap_buffer_overflow: procedure options(main);
    declare p pointer;
    declare a(4) fixed bin(31) based(p);
    declare i fixed bin(31);
    allocate a set(p);
    i = 5;
    a(i) = 42;
 end heap_buffer_overflow;
EOF

cat > "$OUT/use_after_free.pli" <<'EOF'
 /* CWE-416: a based locator accesses its released heap generation. */
 use_after_free: procedure options(main);
    declare p pointer;
    declare 1 rec based(p),
            2 value fixed bin(31);
    allocate rec set(p);
    rec.value = 42;
    free rec;
    rec.value = 99;
 end use_after_free;
EOF

cat > "$OUT/double_free.pli" <<'EOF'
 /* CWE-415: the same based heap generation is released twice. */
 double_free: procedure options(main);
    declare p pointer;
    declare 1 rec based(p),
            2 value fixed bin(31);
    allocate rec set(p);
    free rec;
    free rec;
 end double_free;
EOF

cat > "$OUT/null_pointer.pli" <<'EOF'
 /* CWE-476: a based access dereferences a null locator. */
 null_pointer: procedure options(main);
    declare p pointer;
    declare 1 rec based(p),
            2 value fixed bin(31);
    p = null();
    rec.value = 42;
 end null_pointer;
EOF

ASAN_OPTIONS=abort_on_error=1:detect_leaks=0
UBSAN_OPTIONS=halt_on_error=1
export ASAN_OPTIONS UBSAN_OPTIONS

for t in stack_buffer_overflow heap_buffer_overflow use_after_free \
         double_free null_pointer; do
  case "$t" in
    stack_buffer_overflow) expected=stack-buffer-overflow ;;
    heap_buffer_overflow) expected=heap-buffer-overflow ;;
    use_after_free) expected=heap-use-after-free ;;
    double_free) expected=double-free ;;
    null_pointer) expected=SEGV ;;
  esac

  if ! "$PLI" --no-subscript "$OUT/$t.pli" -emit-llvm \
       -o "$OUT/$t.ll" >"$OUT/$t.compile" 2>&1; then
    echo "FAIL sanitizer_detection: $t did not compile"
    cat "$OUT/$t.compile"
    exit 1
  fi
  if ! san_instrument_ir "$OUT/$t.ll" "$OUT/$t.san.ll" sanitize_address; then
    echo "FAIL sanitizer_detection: $t left no function to instrument"
    exit 1
  fi
  if ! san_compile_program "$CC" "$SAN" "$OUT/$t.san.ll" "$OUT/$t.o" \
       >"$OUT/$t.clang" 2>&1; then
    echo "FAIL sanitizer_detection: $t instrumented IR did not compile"
    cat "$OUT/$t.clang"
    exit 1
  fi
  if ! san_link "$CC" "$SAN" "$OUT/$t.o" "$OUT/rt" "$OUT/$t" \
       2>"$OUT/$t.link"; then
    if san_missing_runtime "$OUT/$t.link"; then
      echo "SKIP: no AddressSanitizer/UndefinedBehaviorSanitizer runtime"
      exit 0
    fi
    echo "FAIL sanitizer_detection: $t did not link"
    cat "$OUT/$t.link"
    exit 1
  fi

  out=$("$OUT/$t" 2>&1)
  rc=$?
  printf '%s\n' "$out" > "$OUT/$t.run"
  if [ "$rc" -eq 0 ]; then
    echo "FAIL sanitizer_detection: $t completed without a finding"
    exit 1
  fi
  # Some ASan/runtime combinations report a zero-page fault only as SIGSEGV.
  if [ "$t" = null_pointer ] && [ "$rc" -eq 139 ]; then
    case "$out" in
      ""|*AddressSanitizer*SEGV*) continue ;;
      *)
        echo "FAIL sanitizer_detection: null_pointer failed unexpectedly"
        echo "$out"
        exit 1
        ;;
    esac
  fi
  case "$out" in
    *AddressSanitizer*|*UndefinedBehaviorSanitizer*) ;;
    *)
      echo "FAIL sanitizer_detection: $t had no sanitizer report"
      echo "$out"
      exit 1
      ;;
  esac
  case "$out" in
    *"$expected"*) ;;
    *)
      echo "FAIL sanitizer_detection: $t did not report $expected"
      echo "$out"
      exit 1
      ;;
  esac
done

echo "SANITIZER: address,undefined"
echo "PASS sanitizer_detection"
exit 0
