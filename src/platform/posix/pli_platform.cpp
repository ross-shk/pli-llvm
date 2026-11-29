// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// pli_platform.cpp — POSIX (Linux/macOS) implementation of the compiler
// platform seam.
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE // memfd_create/MFD_CLOEXEC
#endif
#include "platform/pli_platform.h"

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <string>
#include <system_error>

#include <sys/mman.h>
#include <unistd.h>

namespace fs = std::filesystem;

namespace pli::platform {

namespace {
// path -> open fd for blobs awaiting close.
std::map<std::string, intptr_t>& memBlobTable() {
  static std::map<std::string, intptr_t> table;
  return table;
}
} // namespace

char pathListSeparator() { return ':'; }

std::vector<std::string> defaultIncludeDirs() {
  return {"/usr/include", "/usr/include/pli", "/usr/local/include", "/usr/local/include/pli"};
}

std::vector<std::string> defaultLibDirs() {
  return {"/usr/lib", "/usr/lib/pli", "/usr/local/lib", "/usr/local/lib/pli"};
}

std::string createMemBlob(std::string_view bytes, std::string& err) {
#if defined(__APPLE__)
  // macOS: no memfd_create. mkstemp + immediate unlink leaves an unlinked
  // inode held open by the fd; /dev/fd/N re-opens it for lld's MemoryBuffer.
  std::string tmpl = fs::temp_directory_path().string() + "/pli-mem-XXXXXX";
  int fd = mkstemp(&tmpl[0]);
  if (fd < 0) {
    err = "mkstemp failed";
    return "";
  }
  ssize_t written = write(fd, bytes.data(), bytes.size());
  if (written < 0 || static_cast<size_t>(written) != bytes.size()) {
    close(fd);
    err = "write to mem blob failed";
    return "";
  }
  if (unlink(tmpl.c_str()) != 0) {
    close(fd);
    err = "unlink mem blob failed";
    return "";
  }
  std::string path = "/dev/fd/" + std::to_string(fd);
  memBlobTable()[path] = fd;
  return path;
#elif defined(__linux__)
  // Linux: memfd_create gives a truly anonymous, unnamed fd; /proc/self/fd/N
  // is the openable path lld reads through.
  int fd = memfd_create("pli-mem-blob", MFD_CLOEXEC);
  if (fd < 0) {
    err = "memfd_create failed";
    return "";
  }
  ssize_t written = write(fd, bytes.data(), bytes.size());
  if (written < 0 || static_cast<size_t>(written) != bytes.size()) {
    close(fd);
    err = "write to mem blob failed";
    return "";
  }
  if (lseek(fd, 0, SEEK_SET) < 0) {
    close(fd);
    err = "lseek mem blob failed";
    return "";
  }
  std::string path = "/proc/self/fd/" + std::to_string(fd);
  memBlobTable()[path] = fd;
  return path;
#else
#error "src/platform/posix/pli_platform.cpp: expected __APPLE__ or __linux__"
#endif
}

void closeMemBlob(const std::string& path) {
  auto it = memBlobTable().find(path);
  if (it == memBlobTable().end())
    return;
  int fd = static_cast<int>(it->second);
  memBlobTable().erase(it);
  if (fd >= 0)
    ::close(fd);
}

} // namespace pli::platform
