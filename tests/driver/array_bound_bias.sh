#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/array_bound_bias.sh — an unhandled out-of-range subscript into
# a negatively bounded array must still trap when checks are enabled (ADR-418).
set -u
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) EXE=.exe ;;
  *) EXE= ;;
esac
PLI=${PLI:-./build/cmake/pli}
OUT=tests/driver/out/array_bound_bias
mkdir -p tests/driver/out

cat > "$OUT.pli" <<'EOF'
 bias_oob: procedure options(main);
    declare a(-3:2) fixed bin(31);
    declare i fixed bin(31);
    a(-3) = 11;
    a(2) = 22;
    i = -4;
    put skip list(a(i));
 end bias_oob;
EOF

$PLI "$OUT.pli" --subscript-checks -o "$OUT$EXE" \
  || { echo "FAIL array_bound_bias: compile"; exit 1; }
"$OUT$EXE" >/dev/null 2>&1
rc=$?
if [ "$rc" -eq 0 ]; then
  echo "FAIL array_bound_bias: out-of-range read did not trap"
  exit 1
fi

echo "PASS array_bound_bias"
exit 0
