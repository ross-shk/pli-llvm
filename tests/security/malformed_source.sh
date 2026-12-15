#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# Malformed and non-text input must be diagnosed, never crash or hang.
set -u
PLI=${PLI:-./build/cmake/pli}
OUT=tests/security/out/malformed_source
mkdir -p "$OUT"
PY=python3
command -v "$PY" >/dev/null 2>&1 || PY=python

"$PY" - "$PLI" "$OUT" <<'PYEOF'
import subprocess
import sys
from pathlib import Path

pli, out = sys.argv[1], Path(sys.argv[2])
cases = {
    "nul_byte": ((
        b" main: proc options(main);\n"
        b" dcl x fixed bin(31);\x00\n"
        b" end main;\n"
    ), "error:"),
    "invalid_utf8": ((
        b" main: proc options(main);\n"
        b" dcl \xff fixed bin(31);\n"
        b" end main;\n"
    ), "invalid character (0xff)"),
    "unterminated_comment": ((
        b" main: proc options(main);\n"
        b" /* this comment never ends\n"
        b" end main;\n"
    ), "unterminated comment"),
    "unterminated_string": ((
        b" main: proc options(main);\n"
        b" put list('this string never ends);\n"
        b" end main;\n"
    ), "unterminated string constant"),
    # A large valid constant may be accepted, but must not exhaust the parser.
    "oversized_number": ((
        b" main: proc options(main);\n"
        b" dcl x fixed bin(31);\n"
        b" x = " + b"9" * 10000 + b";\n"
        b" end main;\n"
    ), None),
}
crash_markers = (
    "assertion failed",
    "segmentation fault",
    "stack overflow",
    "llvm error",
    "please submit",
)
failures = 0

for name, (source, diagnostic) in cases.items():
    path = out / (name + ".pli")
    path.write_bytes(source)
    try:
        result = subprocess.run(
            [pli, "--fsyntax-only", str(path)],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=15,
        )
    except subprocess.TimeoutExpired:
        print("FAIL malformed_source: %s timed out" % name)
        failures += 1
        continue

    text = result.stdout.decode("utf-8", errors="replace")
    lower = text.lower()
    if result.returncode < 0 or result.returncode >= 128:
        print("FAIL malformed_source: %s exited abnormally (%d)" %
              (name, result.returncode))
        print(text[:2000])
        failures += 1
    elif any(marker in lower for marker in crash_markers):
        print("FAIL malformed_source: %s reported a compiler crash" % name)
        print(text[:2000])
        failures += 1
    elif diagnostic and result.returncode == 0:
        print("FAIL malformed_source: %s was accepted" % name)
        failures += 1
    elif result.returncode != 0 and not text.strip():
        print("FAIL malformed_source: %s had no diagnostic" % name)
        failures += 1
    elif diagnostic and diagnostic not in lower:
        print("FAIL malformed_source: %s had the wrong diagnostic" % name)
        print(text[:2000])
        failures += 1
    elif diagnostic and (name + ".pli:") not in text:
        print("FAIL malformed_source: %s had no source location" % name)
        failures += 1

if failures:
    print("FAIL malformed_source: %d unsafe input paths" % failures)
    sys.exit(1)
print("PASS malformed_source")
PYEOF
