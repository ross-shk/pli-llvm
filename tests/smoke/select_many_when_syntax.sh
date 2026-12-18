#!/bin/sh
# Deep SELECT syntax checking must not exhaust the compiler stack.
set -eu
PLI=${PLI:-./build/cmake/pli}
"$PLI" --fsyntax-only tests/smoke/inputs/select_many_when_syntax.pli
echo "PASS select_many_when_syntax"
