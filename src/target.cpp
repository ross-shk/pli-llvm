// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// target.cpp — multi-target target rows (cross rows added later).
#include "target.h"

#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/CodeGen.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/Target/TargetOptions.h"
#include "llvm/TargetParser/Host.h"
#include <unordered_map>

namespace pli {
// Initialize all LLVM targets for cross-compilation support.
void initializeAllTargets() {
  static const bool inited = [] {
    llvm::InitializeAllTargetInfos();
    llvm::InitializeAllAsmParsers();
    llvm::InitializeAllAsmPrinters();
    llvm::InitializeAllTargets();
    llvm::InitializeAllTargetMCs();
    llvm::InitializeAllDisassemblers();
    llvm::InitializeNativeTarget();
    return true;
  }();
  (void)inited;
}

// Per-target descriptor cache keyed by triple string.
const TargetDesc& getTargetDesc(const llvm::Triple& t) {
  static std::unordered_map<std::string, TargetDesc> cache;
  const std::string key = t.getTriple();
  auto it = cache.find(key);
  if (it != cache.end())
    return it->second;

  TargetDesc d;
  d.defaultTriple = key;
  d.objFmt = t.getObjectFormat();
  switch (d.objFmt) {
  case llvm::Triple::ELF:
    d.lldDriver = "elf";
    d.systemLibs = {"-lm", "-lc"};
    d.linkerFlags = {"--gc-sections"};
    break;
  case llvm::Triple::COFF:
    d.lldDriver = "coff";
    d.systemLibs = {"kernel32.lib", "ucrt.lib",     "vcruntime.lib",
                    "msvcrt.lib",   "oldnames.lib", "legacy_stdio_definitions.lib"};
    // NOTE: /MD is a compiler flag, not a linker flag — lld-link rejects it.
    d.linkerFlags = {"/entry:mainCRTStartup", "/subsystem:console"};
    break;
  case llvm::Triple::MachO: {
    d.lldDriver = "macho";
    d.systemLibs = {"-lSystem", "-lm"};
    // Derive the macOS version from the triple (translates Darwin N -> macOS)
    // so the -platform_version matches the object files' minos instead of
    // hardcoded value that mismatches the host OS.
    std::string macosMinVer = "13.0";
    llvm::VersionTuple vt;
    if (t.getMacOSXVersion(vt) && !vt.empty())
      macosMinVer = vt.getAsString();
    d.linkerFlags = {"-dead_strip", "-platform_version", "macos", macosMinVer, macosMinVer};
    break;
  }
  default:
    break;
  }
  cache[key] = d;
  return cache[key];
}

std::unique_ptr<llvm::TargetMachine> createTargetMachine(const std::string& triple,
                                                         const std::string& optLevel,
                                                         std::string& err, bool marchNative) {
  initializeAllTargets();

  std::string lookupErr;
  llvm::Triple ttm(triple);
  const llvm::Target* target = llvm::TargetRegistry::lookupTarget(ttm, lookupErr);
  if (!target) {
    err = "cannot find target for triple '" + triple + "': " + lookupErr;
    return nullptr;
  }
  llvm::CodeGenOptLevel lvl = llvm::CodeGenOptLevel::Default;
  if (optLevel == "-O0")
    lvl = llvm::CodeGenOptLevel::None;
  else if (optLevel == "-O1")
    lvl = llvm::CodeGenOptLevel::Less;
  // -O2 also gets the Aggressive backend: select-optimize breaks loop-carried
  // csel chains (measured: llm_sample 175 -> 51 ms on AArch64, ADR-417).
  else if (optLevel == "-O2" || optLevel == "-O3" || optLevel == "-Os")
    lvl = llvm::CodeGenOptLevel::Aggressive;
  llvm::TargetOptions opts;
  opts.FunctionSections = true;
  // --march=native: use host CPU's feature set (opt-in; default stays generic).
  std::string cpu = marchNative ? llvm::sys::getHostCPUName().str() : "generic";
  std::string features;
  // RISC-V's "generic" CPU carries no FPU, but Linux userland (musl/glibc,
  // crt objects) is lp64d. Be explicit so codegen uses double-float hardware
  // instead of __adddf3-style soft-float calls that cannot match that ABI.
  if (ttm.getArch() == llvm::Triple::riscv64) {
    if (!marchNative)
      cpu = "generic-rv64";
    features = "+m,+a,+f,+d,+c,+zicsr,+zifencei";
  }
  return std::unique_ptr<llvm::TargetMachine>(target->createTargetMachine(
      ttm, cpu, features, opts, llvm::Reloc::PIC_, llvm::CodeModel::Small, lvl));
}
} // namespace pli
