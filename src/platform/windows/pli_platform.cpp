// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// pli_platform.cpp — Windows implementation of the compiler platform seam.
#include "platform/pli_platform.h"

#include "llvm/ADT/SmallString.h"
#include "llvm/Support/FileSystem.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <system_error>

#include <windows.h>

namespace fs = std::filesystem;

namespace pli::platform {

namespace {
  // path -> open HANDLE (as intptr_t) for blobs awaiting close.
  // Use pointer to avoid static initialization issues.
  std::map<std::string, intptr_t>* memBlobTable() {
    static std::map<std::string, intptr_t>* table = nullptr;
    if (!table) {
      table = new std::map<std::string, intptr_t>();
    }
    return table;
  }
} // namespace

char pathListSeparator() { return ';'; }

std::vector<std::string> defaultIncludeDirs() { return {}; }
std::vector<std::string> defaultLibDirs() { return {}; }

std::string createMemBlob(std::string_view bytes, std::string& err) {
  // Windows: no anonymous-fd path lld can reopen. Use a temp file with
  // FILE_FLAG_DELETE_ON_CLOSE and share modes that allow lld to open it by
  // path while we hold the handle. The file is deleted when our handle closes.
  std::error_code ec;
  fs::path dir = fs::temp_directory_path(ec);
  if (ec) {
    err = "temp_directory_path failed";
    return "";
  }
  llvm::SmallString<128> path;
  std::string model = (dir / "pli-mem-%%%%%%").string();
  ec = llvm::sys::fs::createUniqueFile(model, path);
  if (ec) {
    err = "create temp blob failed: " + ec.message();
    return "";
  }
  // Reopen with DELETE_ON_CLOSE and full sharing so lld can open the path.
  fs::path nativePath(path.c_str());
  HANDLE h =
      CreateFileW(nativePath.wstring().c_str(), GENERIC_WRITE | DELETE,
                  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                  FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
  if (h == INVALID_HANDLE_VALUE) {
    llvm::sys::fs::remove(path);
    err = "CreateFileW DELETE_ON_CLOSE failed: " + std::to_string(GetLastError());
    return "";
  }
  DWORD written = 0;
  if (!WriteFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) ||
      written != bytes.size()) {
    CloseHandle(h);
    err = "write to mem blob failed";
    return "";
  }
  // Keep the handle open in the table; closeMemBlob closes it (triggering delete).
  std::string p(path.c_str());
(*memBlobTable())[p] = reinterpret_cast<intptr_t>(h);
   return p;
 }

 void closeMemBlob(const std::string& path) {
  auto it = (*memBlobTable()).find(path);
  if (it == (*memBlobTable()).end())
    return;
  intptr_t handle = it->second;
  (*memBlobTable()).erase(it);
  // Close the handle; FILE_FLAG_DELETE_ON_CLOSE deletes the file.
  HANDLE h = reinterpret_cast<HANDLE>(handle);
  if (h != INVALID_HANDLE_VALUE)
    CloseHandle(h);
}

} // namespace pli::platform
