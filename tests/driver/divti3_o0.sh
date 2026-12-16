#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/divti3_o0.sh — a signed 128-bit division at -O0 must link and
# run. FIXED BINARY division scaling emits `sdiv i128`; before the fix the
# Darwin sysroot stub listed only ___udivti3 and the link failed.
set -u
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) EXE=.exe ;;
  *) EXE= ;;
esac
PLI=${PLI:-./build/cmake/pli}
OUT=tests/driver/out/divti3_o0
mkdir -p tests/driver/out

cat > "$OUT.pli" <<'EOF'
 div128: procedure options(main);
    declare i fixed bin(31);
    declare y fixed bin(31);
    i = 37;
    y = i / 16 + 1;
    put skip list(y);
 end div128;
EOF

for opt in -O0 -O1 -O2; do
  $PLI "$OUT.pli" "$opt" -o "$OUT$EXE" || { echo "FAIL divti3_o0: compile $opt"; exit 1; }
  out=$("$OUT$EXE" | tr -d '\r')
  if [ "$out" != "3" ]; then
    echo "FAIL divti3_o0: $opt output '$out', expected 3"
    exit 1
  fi
done

echo "PASS divti3_o0"
exit 0
