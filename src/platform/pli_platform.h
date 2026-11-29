// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// pli_platform.h — the compiler's platform seam: host services the portable
// driver may not name directly. One host TU implements this surface.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace pli::platform {

// The host path-list separator: ';' on Windows, ':' elsewhere.
char pathListSeparator();

// Static system include/library fallback dirs (empty on Windows).
std::vector<std::string> defaultIncludeDirs();
std::vector<std::string> defaultLibDirs();

// Materialize `bytes` as an openable path for lld (anonymous fd where
// available). Returns "" and sets `err` on failure; the path is valid until
// closeMemBlob(path).
std::string createMemBlob(std::string_view bytes, std::string& err);
void closeMemBlob(const std::string& path);

} // namespace pli::platform
