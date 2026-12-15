#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# Source and output paths are data, even when they contain shell syntax.
set -u
PLI=${PLI:-./build/cmake/pli}
OUT=$(pwd)/tests/security/out/argument_injection
case "$PLI" in
  /*|[A-Za-z]:[\\/]*) ;;
  *) PLI=$(CDPATH= cd -- "$(dirname "$PLI")" && pwd)/$(basename "$PLI") ;;
esac
mkdir -p "$OUT"
cd "$OUT" || exit 1

EXE=
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) EXE=.exe ;;
esac

src='input; touch source_injected; #.pli'
exe='./result; touch output_injected; #'"$EXE"
rm -f "$OUT/source_injected" "$OUT/output_injected"

cat > "$src" <<'EOF'
 /* A hostile path must not change the compiler command line. */
 argument_injection: procedure options(main);
    put skip list('PASS argument_injection');
 end argument_injection;
EOF

if ! "$PLI" "$src" -o "$exe" >"$OUT/compile.log" 2>&1; then
  echo "FAIL argument_injection: compilation rejected a valid quoted path"
  cat "$OUT/compile.log"
  exit 1
fi

for marker in "$OUT/source_injected" "$OUT/output_injected"; do
  if [ -e "$marker" ]; then
    echo "FAIL argument_injection: a path was evaluated as shell syntax"
    exit 1
  fi
done

out=$("$exe" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
  echo "FAIL argument_injection: compiled program exited $rc"
  echo "$out"
  exit 1
fi
case "$out" in
  *PASS*argument_injection*) ;;
  *)
    echo "FAIL argument_injection: unexpected program output"
    echo "$out"
    exit 1
    ;;
esac

echo "PASS argument_injection"
exit 0
