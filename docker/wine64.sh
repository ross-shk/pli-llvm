#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
# docker/wine64.sh - transparent wrapper around Wine's wine64.
#
# Wine's exception dispatcher runs off its stack (virtual_setup_exception
# stack overflow) when a PE is executed straight off a Docker Windows-host
# bind mount (/work), so the program dies with no output. Copying the PE onto
# the container's own filesystem first sidesteps that. This wrapper does that
# copy transparently, so `wine64 prog.exe` works directly without any helper.
set -eu

REAL_WINE64=/usr/lib/wine/wine64
RUN_DIR=${WRUN_DIR:-/tmp/wrun}

out=""
for a in "$@"; do
  case "$a" in
    Z:*|z:*) ta=$(printf '%s' "$a" | sed 's,^[Zz]:,,; s,\\,/,g'); ta="/${ta#/}" ;;
    *) ta="$a" ;;
  esac
  if [ -f "$ta" ]; then
    mkdir -p "$RUN_DIR"
    copy="$RUN_DIR/wine64-$$-$(basename "$ta")"
    cp -f "$ta" "$copy"
    out="$out $(printf '%q' "$copy")"
  else
    out="$out $(printf '%q' "$a")"
  fi
done

# shellcheck disable=SC2086
exec "$REAL_WINE64" $out
