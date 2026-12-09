#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
"""Apply the narrowly scoped MSVC ARM64 optimizer workaround to LLVM."""

from pathlib import Path
import sys

MARKER = "add_clang_library(clangSerialization"
PATCH = """# MSVC 14.52 ARM64 /O2 crashes while vectorizing this translation unit.
# A trailing /O1 overrides Release /O2 for this file only.
set_source_files_properties(ASTWriterDecl.cpp PROPERTIES COMPILE_OPTIONS /O1)

"""


def patch(cmake_file: Path) -> None:
    text = cmake_file.read_text(encoding="utf-8")
    if PATCH in text:
        return
    if text.count(MARKER) != 1:
        raise ValueError(f"unexpected clangSerialization CMake shape: {cmake_file}")
    with cmake_file.open("w", encoding="utf-8", newline="\n") as stream:
        stream.write(text.replace(MARKER, PATCH + MARKER, 1))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {sys.argv[0]} <clang/lib/Serialization/CMakeLists.txt>")
    try:
        patch(Path(sys.argv[1]))
    except (OSError, ValueError) as error:
        raise SystemExit(f"patch_llvm_msvc_arm64.py: {error}") from error
