// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// pli_platform.cpp — fallback for hosts without a compiler platform backend.
#include "platform/pli_platform.h"

namespace pli::platform {

char pathListSeparator() { return ':'; }

std::vector<std::string> defaultIncludeDirs() { return {}; }
std::vector<std::string> defaultLibDirs() { return {}; }

std::string createMemBlob(std::string_view, std::string& err) {
  err = "in-memory blob not supported on this platform";
  return "";
}

void closeMemBlob(const std::string&) {}

} // namespace pli::platform
