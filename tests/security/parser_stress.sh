#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# Excessive nesting must hit parser guards without a crash or hang.
set -u
PLI=${PLI:-./build/cmake/pli}
OUT=tests/security/out/parser_stress
mkdir -p "$OUT"
PY=python3
command -v "$PY" >/dev/null 2>&1 || PY=python

"$PY" - "$PLI" "$OUT" <<'PYEOF'
import subprocess
import sys
from pathlib import Path

pli, out = sys.argv[1], Path(sys.argv[2])
expression_depth = 256
block_depth = 128
cases = {
    "expression": [
        " main: proc options(main);",
        " dcl x fixed bin(31);",
        " x = " + "(" * expression_depth + "42" +
            ")" * expression_depth + ";",
        " end main;",
    ],
    "block": (
        [" main: proc options(main);"] +
        [" begin;"] * block_depth +
        [" end;"] * block_depth +
        [" end main;"]
    ),
}
crash_markers = (
    "assertion failed",
    "segmentation fault",
    "stack overflow",
    "llvm error",
    "please submit",
)
failures = 0

for name, lines in cases.items():
    source = out / (name + ".pli")
    source.write_text("\n".join(lines) + "\n")
    try:
        result = subprocess.run(
            [pli, "--fsyntax-only", str(source)],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=15,
        )
    except subprocess.TimeoutExpired:
        print("FAIL parser_stress: %s nesting timed out" % name)
        failures += 1
        continue

    text = result.stdout.decode("utf-8", errors="replace")
    lower = text.lower()
    if result.returncode == 0:
        print("FAIL parser_stress: %s nesting had no limit" % name)
        failures += 1
    elif result.returncode < 0 or result.returncode >= 128:
        print("FAIL parser_stress: %s nesting exited abnormally (%d)" %
              (name, result.returncode))
        failures += 1
    elif any(marker in lower for marker in crash_markers):
        print("FAIL parser_stress: %s nesting caused a compiler crash" % name)
        failures += 1
    elif "nesting is too deep" not in lower:
        print("FAIL parser_stress: %s nesting missed its guard" % name)
        print(text[:2000])
        failures += 1

if failures:
    print("FAIL parser_stress: %d unsafe nesting paths" % failures)
    sys.exit(1)
print("PASS parser_stress")
PYEOF
