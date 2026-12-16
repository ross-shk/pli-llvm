#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# tests/driver/loop_fusion.sh — opt-in LLVM loop fusion (ADR-419). The flag is
# experimental, default off, refused with --flto, and must preserve program
# results with checks forced on.
set -u
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) EXE=.exe ;;
  *) EXE= ;;
esac
PLI=${PLI:-./build/cmake/pli}
OUT=tests/driver/out/loop_fusion
mkdir -p tests/driver/out

cat > "$OUT.pli" <<'EOF'
 lf_demo: procedure options(main);
    declare a(1000) fixed bin(31);
    declare b(1000) fixed bin(31);
    declare c(1000) fixed bin(31);
    declare (i, k) fixed bin(31);
    declare s fixed bin(63);
    s = 0;
    do k = 1 to 5;
       do i = 1 to 1000; a(i) = i; end;
       do i = 1 to 1000; b(i) = a(i) * 2; end;
       do i = 1 to 1000; c(i) = b(i) + 1; end;
    end;
    do i = 1 to 1000; s = s + c(i); end;
    put skip list(s);
 end lf_demo;
EOF

# Fusion is refused with LTO instead of silently doing nothing at link time.
msg=$($PLI "$OUT.pli" --experimental-loop-fusion --flto=thin -o "$OUT.lto$EXE" 2>&1)
rc=$?
if [ "$rc" -eq 0 ]; then
  echo "FAIL loop_fusion: --flto accepted with loop fusion"
  exit 1
fi
case "$msg" in
  *"cannot be combined with --flto"*) ;;
  *) echo "FAIL loop_fusion: unexpected LTO rejection: $msg"; exit 1 ;;
esac

# Default and fusion builds must agree, both checked and unchecked.
for flags in "" "--size-checks --subscript-checks"; do
  $PLI "$OUT.pli" $flags -o "$OUT.off$EXE" \
    || { echo "FAIL loop_fusion: default build $flags"; exit 1; }
  $PLI "$OUT.pli" $flags --experimental-loop-fusion -o "$OUT.on$EXE" \
    || { echo "FAIL loop_fusion: fusion build $flags"; exit 1; }
  off=$("$OUT.off$EXE" | tr -d '\r')
  on=$("$OUT.on$EXE" | tr -d '\r')
  if [ "$off" != "$on" ]; then
    echo "FAIL loop_fusion: output differs $flags: '$off' vs '$on'"
    exit 1
  fi
  if [ "$off" != "1002000" ]; then
    echo "FAIL loop_fusion: unexpected output '$off'"
    exit 1
  fi
done

# The flag must change the optimized pipeline, not be silently ignored.
$PLI "$OUT.pli" -c --keep-ll -o "$OUT.off.o" \
  || { echo "FAIL loop_fusion: default keep-ll build"; exit 1; }
mv "$OUT.ll" "$OUT.off.ll" \
  || { echo "FAIL loop_fusion: missing default kept IR"; exit 1; }
$PLI "$OUT.pli" -c --keep-ll --experimental-loop-fusion -o "$OUT.on.o" \
  || { echo "FAIL loop_fusion: fused keep-ll build"; exit 1; }
mv "$OUT.ll" "$OUT.on.ll" \
  || { echo "FAIL loop_fusion: missing fused kept IR"; exit 1; }
if cmp -s "$OUT.off.ll" "$OUT.on.ll"; then
  echo "FAIL loop_fusion: flag did not change optimized IR"
  exit 1
fi

# Forced checks must still trap identically with fusion enabled.
cat > "$OUT.sub.pli" <<'EOF'
 trap_sub: procedure options(main);
    declare a(3) fixed bin(31) init(11, 22, 33);
    declare i fixed bin(31);
    i = 4;
    put skip list(a(i));
 end trap_sub;
EOF
cat > "$OUT.size.pli" <<'EOF'
 trap_size: procedure options(main);
    declare x fixed bin(31);
    x = 2147483647;
    x = x + 1;
    put skip list(x);
 end trap_size;
EOF
for t in sub size; do
  $PLI "$OUT.$t.pli" --size-checks --subscript-checks -o "$OUT.t${t}off$EXE" \
    || { echo "FAIL loop_fusion: $t trap off build"; exit 1; }
  $PLI "$OUT.$t.pli" --size-checks --subscript-checks \
    --experimental-loop-fusion -o "$OUT.t${t}on$EXE" \
    || { echo "FAIL loop_fusion: $t trap on build"; exit 1; }
  "$OUT.t${t}off$EXE" >/dev/null 2>&1; off_rc=$?
  "$OUT.t${t}on$EXE" >/dev/null 2>&1; on_rc=$?
  if [ "$off_rc" -eq 0 ] || [ "$off_rc" -ne "$on_rc" ]; then
    echo "FAIL loop_fusion: $t trap differs ($off_rc vs $on_rc)"
    exit 1
  fi
done

echo "PASS loop_fusion"
exit 0
