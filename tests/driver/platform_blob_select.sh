#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/platform_blob_select.sh - a target must never reuse the host's
# platform blob across OS families (ADR-399). Before the fix, a Windows build
# targeting Linux merged the Win32 platform TU and failed in lld with undefined
# GetSystemInfo/InitializeCriticalSection; a Linux build targeting Windows did
# the mirror image. The test compiles to an object (no link) so it can inspect
# the merged platform symbols: either the target's blob is embedded and its
# symbols are present, or the compile fails with the strict no-embedded
# diagnostic. The host's symbols must never appear in the cross object.
set -u
PLI=${PLI:-./build/cmake/pli}
OUT=tests/driver/out/platform_blob_select
mkdir -p tests/driver/out
ok=1

cat > "$OUT.pli" <<'EOF'
  blobsel: procedure options(main);
     put skip list('ok');
  end blobsel;
EOF

# Pick a target whose platform blob is a different OS family from the host.
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*)
    cross=x86_64-unknown-linux-gnu
    want=pthread_mutex_init
    ;;
  Linux*|Darwin*)
    cross=x86_64-pc-windows-gnu
    want=InitializeCriticalSection
    ;;
  *)
    echo "SKIP: platform_blob_select (unknown host OS)"
    exit 0
    ;;
esac

if $PLI --triple "$cross" "$OUT.pli" -c -o "$OUT.o" 2>"$OUT.err"; then
  # The cross blob is embedded: the object must carry its platform symbols.
  # grep -a reads the symbol/string table; no llvm-nm needed on any host.
  if ! grep -aq "$want" "$OUT.o"; then
    echo "FAIL: $cross object is missing $want (host platform blob reused?)"
    ok=0
  fi
else
  # The blob is absent: the only acceptable failure is the strict diagnostic.
  if ! grep -qi "no embedded platform runtime" "$OUT.err"; then
    echo "FAIL: $cross failed without the strict no-embedded diagnostic"
    cat "$OUT.err"
    ok=0
  fi
fi

[ "$ok" = 1 ] && echo "PASS platform_blob_select"
exit $([ "$ok" = 1 ] && echo 0 || echo 1)
