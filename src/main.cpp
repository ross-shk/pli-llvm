// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// main.cpp — pli driver.
//
// Pipeline: source -> preprocessor -> lexer -> parser -> sema -> LLVM IR ->
// in-process object (integrated assembler) -> in-process lld link with the
// embedded runtime. No subprocesses (ADR-225). See docs/ARCHITECTURE.md.
#include <cstdlib>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "diag.h"
#include "explain.h"
#include "hir.h"
#include "irgen.h"
#include "lexer.h"
#include "parser.h"
#include "preprocessor.h"
#if defined(PLI_ENABLE_MLIR)
#include "mlir/PliDialect.h"
#endif
#include "sema.h"
#include "llvm/Config/llvm-config.h"
#include "llvm/TargetParser/Host.h"
#include "llvm/TargetParser/Triple.h"

#include "codegen.h"
#include "embedded_runtime.h"
#include "embedded_sysroot.h"
#include "hostcrt.h"
#include "platform/pli_platform.h"
#include "target.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Target/TargetMachine.h"

#include "llvm/Config/llvm-config.h"
// Host.h moved from Support to TargetParser in LLVM 19; support both.
#if __has_include("llvm/TargetParser/Host.h")
#include "llvm/TargetParser/Host.h"
#else
#include "llvm/Support/Host.h"
#endif

// Bitcode runtime source (OPTIMIZATION.md §10, P3): always the embedded
// blob. IRGen merges the pli_* definitions from it into the MAIN unit.

// Version and LLVM identity baked in at build time (self-contained milestone:
// `pli --version` / `pli -V` reports the toolchain without invoking sub-tools).
#ifndef PLI_VERSION
#define PLI_VERSION "unknown"
#endif

#ifndef PLI_LLVM_VERSION
#define PLI_LLVM_VERSION LLVM_VERSION_STRING
#endif


#ifndef PLI_VERSION
#define PLI_VERSION "unknown"
#endif

#ifndef PLI_LLVM_VERSION
#define PLI_LLVM_VERSION LLVM_VERSION_STRING
#endif

// In-process lld link gate (review S1): 1 when the build linked lld
// (CMake defines it); the Makefile build leaves it 0 and uses clang.
#ifndef PLI_HAVE_LLD
#define PLI_HAVE_LLD 0
#endif

namespace fs = std::filesystem;

// Target-aware output naming policy (platform-aware outputs, option A):
// naming follows the effective target triple's object format, not host OS.
static bool isCOFFTargetTriple(const std::string& triple) {
  llvm::Triple t(triple.empty() ? llvm::sys::getDefaultTargetTriple() : triple);
  return t.getObjectFormat() == llvm::Triple::COFF;
}

static std::string defaultExecutableName(const std::string& triple) {
  return isCOFFTargetTriple(triple) ? "a.exe" : "a.out";
}

static std::string defaultSharedLibName(const std::string& triple) {
  llvm::Triple t(triple.empty() ? llvm::sys::getDefaultTargetTriple() : triple);
  if (t.getObjectFormat() == llvm::Triple::COFF)
    return "a.dll";
  if (t.getObjectFormat() == llvm::Triple::MachO)
    return "a.dylib";
  return "a.so";
}

static std::string normalizeExecutableOutput(const std::string& name,
                                             const std::string& triple,
                                             bool shared = false) {
  if (shared || !isCOFFTargetTriple(triple))
    return name;
  fs::path p(name);
  if (p.filename().empty() || !p.filename().extension().empty())
    return name;
  return (p.string() + ".exe");
}

static std::string defaultObjectExtension(const std::string& triple) {
  return isCOFFTargetTriple(triple) ? ".obj" : ".o";
}

static void usage() {
  std::cout
      << "pli — PL/I compiler (LLVM backend)\n"
         "\n"
         "usage: pli [options] file.pli...\n"
         "\n"
         "Multiple inputs compile like cc: each file becomes an independent\n"
         "relocatable object and they are linked together with the embedded\n"
         "runtime into one\n"
          "output (-o names it). -c writes <base>.o per input (or <base>.obj on\n"
          "Windows/COFF targets) and does not link.\n"
         "\n"
         "options:\n"
          "  -o <file>        output file (default: a.out on Unix, a.exe on Windows/COFF;\n"
          "                   or <base>.ll with -emit-llvm). On COFF targets an\n"
          "                   extensionless -o name gets .exe appended.\n"
          "                   (single input only with --emit-llvm/--print-hir/--fsyntax-only,\n"
         "                   and with -c when more than one input is given)\n"
         "  -c               compile each input to a relocatable object (no linking)\n"
          "  --emit-llvm (-emit-llvm)   write LLVM IR per input and stop\n"
         "  --print-hir      lower to HIR and print it per input, then stop\n"
         "  --print-facts    print the compiler's PL/I-specific decisions\n"
         "                   (lowering policy, check state, built-in paths)\n"
         "                   and stop (ADR-260)\n"
          "  --fsyntax-only (-fsyntax-only)  parse and analyse each input only\n"
         "  -O0 -O1 -O2 -O3  optimization level passed to the LLVM pipeline (default -O2)\n"
         "  --no-memory-effects  do not infer procedure memory effects (ADR-264);\n"
         "                   every call keeps LLVM's default effects\n"
         "  --experimental-loop-fusion  enable LLVM loop fusion (default off;\n"
         "                   incompatible with --flto)\n"
         "  --warn-unset     warn when an AUTOMATIC variable may be used before\n"
         "                   it is set (ADR-266; off by default)\n"
         "  --remark-library-calls  remark when a built-in hands a conversion to\n"
         "                   the library routine (ADR-254; off by default)\n"
         "  --no-range-facts  suppress the declared-precision !range facts\n"
         "                   (ADR-365; the differential oracle for a benchmark)\n"
         "  --emit-effects=FILE  publish the effects this module's external\n"
         "                   procedures promise, for another module to use\n"
         "  --effects=FILE  use the effects another module published (ADR-267)\n"
         "  --no-size-checks elide FIXED overflow traps (default at -O2/-O3;\n"
         "                   cf. (NOSIZE), ADR-111)\n"
         "  --size-checks    force FIXED overflow traps (overrides -O2/-O3 default)\n"
         "  --no-zero-divide elide ZERODIVIDE traps program-wide (cf. (NOZERODIVIDE), ADR-112)\n"
         "  --no-conversion   elide CONVERSION traps program-wide (cf. (NOCONVERSION), ADR-170)\n"
         "  --no-subscript    elide SUBSCRIPTRANGE checks (default at -O2/-O3;\n"
         "                   cf. (NOSUBSCRIPTRANGE), ADR-111)\n"
         "  --subscript-checks  force SUBSCRIPTRANGE checks (overrides -O2/-O3 default)\n"
         "  --release        maximum optimization + stripped binary (minimal size)\n"
         "  --debug          no optimization (-O0; no DWARF emitted yet)\n"
         "  --keep-ll        keep the intermediate .ll next to the output\n"
         "  --rt-platform <f>\n"
         "                   path to a custom platform bitcode file implementing\n"
         "                   runtime/platform/pli_rt_plat.h (default: none; the embedded\n"
         "                   pli_rtplat.bc is merged instead)\n"
         "  --flto=thin|full   whole-program optimization at link (in-process lld)\n"
         "  --triple <t>     target triple (default: host triple, in-process;\n"
         "                   cross: linux-musl, windows-gnu,\n"
         "                   arm64-apple-macosx)\n"
         "  --target <t>     alias for --triple\n"
         "  -target <t>      alias for --triple\n"
         "  --sysroot <dir>  use a user-provided link sysroot (arch-prefixed layout)\n"
         "  --march=native   opt-in: use host CPU features (default: generic;\n"
         "                   CI/baselines always use generic; local hot runs only)\n"
         "  --sysparm <s>    value returned by the SYSPARM builtin (rule (123))\n"
         "  -L <dir>         add a library search path to the link step\n"
         "  -I <dir>         add a %INCLUDE search directory (repeatable; -I<dir> too)\n"
         "  -l<lib>          link a library (e.g. -lm) on the link step\n"
         "  -Wl,<flag>       pass a raw flag to the linker (repeatable)\n"
         "  -static          produce a statically linked binary\n"
          "  --shared (-shared)    produce a shared library (.so/.dylib/.dll) instead of an\n"
         "                   executable; exports all defined external symbols\n"
         "  --subsystem <s>  Windows PE subsystem: console (default) or windows\n"
         "  --extra <a,b,c>  comma-separated extra backend args appended to the link\n"
         "  --explain <n>    print TR 25.084 rule (n)'s production and exit\n"
         "  --version        print pli + LLVM versions and the host triple, then exit\n"
         "  -v               show the sub-commands being run\n"
         "  -h, --help       this message\n"
         "\n"
         "  experimental (design-docs/mlir-runtime-migration-plan.md):\n"
         "  --experimental-lowering=<mode>\n"
         "                   select lowering strategy for pli_* operations:\n"
         "                   auto (default), runtime, llvm, or mlir\n"
         "  --experimental-lowering=<op>:<mode>\n"
         "                   override one operation, leave others on auto\n"
          "  --emit-mlir (-emit-mlir) emit the pli MLIR helper module (MLIR-enabled builds only)\n"
         "\n"
         "  environment:\n"
         "  $PLI_INCLUDE_PATH  path-list separated %INCLUDE search dirs (after -I)\n"
         "  $PLI_LIB_PATH      path-list separated library search dirs (after -L)\n"
         "  $PLI_SYSPARM       value returned by the SYSPARM builtin ((123))\n"
         "\n"
         "  library/include discovery:\n"
         "  pli walks upward from the source root (cwd) and the pli executable\n"
         "  directory, adding lib/ and lib/pli/ to library search paths and\n"
         "  include/ and inc/ to %INCLUDE search paths at each ancestor. On\n"
         "  Linux/macOS, /usr/include, /usr/local/include and the matching lib\n"
         "  dirs are added as static search fallbacks (linking never needs them:\n"
          "  the link sysroot is embedded).\n";
}

// Toolchain report: no subprocess, all baked in or in-process.
static void printVersion() {
  // Version/build info embedded at build time.
  std::cout << "pli " << PLI_VERSION << " (LLVM " << PLI_LLVM_VERSION << ", "
            << llvm::sys::getDefaultTargetTriple() << ", runtime " << pli::embeddedLibPLISize()
            << " bytes, sysroot " << pli::embeddedSysrootSize() << " bytes)\n";
}

static fs::path executablePath(const char* arg0) {
  fs::path p(arg0);
  if (p.has_parent_path())
    return fs::absolute(p);
  const char* path = std::getenv("PATH");
  if (!path)
    return p;
  std::stringstream dirs(path);
  std::string dir;
  const char sep = pli::platform::pathListSeparator();
  while (std::getline(dirs, dir, sep)) {
    fs::path candidate = fs::path(dir.empty() ? "." : dir) / p;
    if (fs::exists(candidate))
      return fs::absolute(candidate);
  }
  return p;
}

// Zig-style upward filesystem walk: starting from `start`, walk to each ancestor
// (including start), and at each level check for `subdirs`. Directories that
// exist are added (deduped by weakly-canonical path via `seen`). Stops at the
// filesystem root where parent_path() == self.
static std::vector<fs::path> searchUpwards(const fs::path& start,
                                           const std::vector<std::string>& subdirs,
                                           std::set<std::string>& seen) {
  std::vector<fs::path> results;
  fs::path cur = fs::absolute(start);
  while (true) {
    for (const std::string& sub : subdirs) {
      fs::path candidate = cur / sub;
      std::error_code ec;
      if (fs::is_directory(candidate, ec)) {
        ec.clear();
        fs::path canon = fs::weakly_canonical(candidate, ec);
        if (ec)
          continue;
        std::string key = canon.string();
        if (seen.insert(key).second)
          results.push_back(canon);
      }
    }
    fs::path parent = cur.parent_path();
    if (cur == parent)
      break;
    cur = parent;
  }
  return results;
}

// --- WS-A2 (ADR-267): the published-effects file ---------------------------
//
// A module publishes what its external procedures promise, so a module that
// calls them can attach that promise to its declarations: the caller's
// optimizer cannot see the callee's body, so this description is all it has.

// Read the effects another module published. A malformed line is an error, not
// a silent skip: a promise that is dropped must not look like one that was
// never made. The header names the format version; a reader that does not
// know it refuses the file rather than guess at it.
static bool readPublishedEffects(const std::string& path,
                                 std::map<std::string, pli::PublishedEffect>& out) {
  std::ifstream in(path);
  if (!in) {
    std::cerr << "pli: cannot read " << path << "\n";
    return false;
  }
  std::string line;
  int lineno = 0;
  bool sawHeader = false;
  while (std::getline(in, line)) {
    ++lineno;
    size_t start = line.find_first_not_of(" \t\r");
    if (start == std::string::npos)
      continue; // blank
    if (!sawHeader) {
      sawHeader = true;
      if (line.compare(0, std::string(pli::kPublishedEffectsHeader).size(),
                       pli::kPublishedEffectsHeader) != 0) {
        std::cerr << "pli: " << path << ": not a published-effects file (expected the header \""
                  << pli::kPublishedEffectsHeader << "\")\n";
        return false;
      }
      continue;
    }
    if (line[start] == '#')
      continue; // comment
    std::string name, digest;
    pli::ProcEffects e;
    if (!pli::parseEffectLine(line, name, e, digest)) {
      std::cerr << "pli: " << path << ":" << lineno << ": malformed effect line\n";
      return false;
    }
    pli::PublishedEffect pub;
    pub.effects = e;
    pub.digest = digest;
    out[name] = pub;
  }
  if (!sawHeader) {
    std::cerr << "pli: " << path << ": empty published-effects file\n";
    return false;
  }
  return true;
}

// Write what this module's external procedures promise.
static bool writePublishedEffects(const std::string& path, const HProgram& hir,
                                  const std::map<const HProc*, pli::ProcEffects>& effects,
                                  const IRGen& irgen) {
  std::ofstream os(path);
  if (!os) {
    std::cerr << "pli: cannot write " << path << "\n";
    return false;
  }
  os << pli::kPublishedEffectsHeader << "\n";
  for (const auto& p : hir.procs) {
    if (!p || !p->isExternal)
      continue; // only what another module can call
    auto it = effects.find(p.get());
    if (it == effects.end())
      continue;
    os << pli::formatEffectLine(p->name, it->second, irgen.definitionDigest(p.get())) << "\n";
  }
  return true;
}

// Compile one translation unit through the full pipeline (preprocessor ->
// lexer -> parser -> sema -> HIR -> IRGen) and assemble it to a relocatable
// object with the backend clang. Multi-input drivers call this once per file.
// Per-file terminal modes (-emit-llvm, --print-hir, -fsyntax-only) apply to
// this unit and return without linking. In link mode `outObj` receives the
// object path for the caller to link. Returns false on any failure.
static bool compileOne(Preprocessor& preprocessor, const std::string& input, std::string& output,
                       std::string& triple, const std::string& sysparm, bool sysparmExplicit,
                       bool compileOnly, bool semaCompileOnly, bool emitLLVM, bool emitMlir,
                       bool syntaxOnly, bool print_hir, bool print_facts, bool keepLL, bool verbose,
                       bool noSizeChecks, bool noZdivChecks, bool noConvChecks, bool noSubChecks,
                       const std::string& optLevel, const fs::path& keepLLDir, int fileIndex,
                       std::string* outObj, bool linkBitcode, LowerMode lowerMode = LowerMode::Auto,
                       const std::map<std::string, LowerMode>& perOpOverrides = {},
                       const std::string& ltoKind = "", bool marchNative = false,
                       const std::string& platformBc = "", bool noMemoryEffects = false,
                       bool warnUnset = false, const std::string& effectsFile = "",
                       const std::string& emitEffectsFile = "", bool remarkLibraryCalls = false,
                       bool noRangeFacts = false, bool loopFusion = false) {
  (void)fileIndex;
  // Default triple comes from LLVM itself, in-process (no `clang -dumpmachine`
  // subprocess since the self-contained milestone).
  // Use macosx15.0 for bitcode compatibility; SME features disabled in IRGen.
  if (triple.empty())
    triple = llvm::sys::getDefaultTargetTriple();
  std::string src;
  if (!preprocessor.run(input, src))
    return false;

  Diags diags(input);
  diags.setSource(&src);
  // Map flat (post-preprocessor) lines back to the original source file:line so
  // diagnostics stay accurate across %include (ADR-219).
  diags.setLineMap(&preprocessor.lineMap());
  diags.setFileSources(&preprocessor.fileSrc());
  diags.setRootPath(preprocessor.rootCanonical());

  // --- front end ---------------------------------------------------------
  Lexer lexer(src, diags);
  std::vector<Token> toks = lexer.run();
  if (!diags.ok())
    return false;

  Parser parser(std::move(toks), diags);
  std::unique_ptr<Program> prog = parser.parse();
  if (!diags.ok())
    return false;

  Sema sema(diags);
  // SYSPARM: explicit --sysparm wins over $PLI_SYSPARM (rule (123)).
  std::string effSysparm = sysparm;
  if (!sysparmExplicit)
    if (const char* env = std::getenv("PLI_SYSPARM"))
      effSysparm = env;
  sema.setSysparm(effSysparm);
  sema.setWarnUnset(warnUnset);
  // WS-A2 (ADR-267): the effects another module published for the external
  // procedures this unit calls.
  std::map<std::string, pli::PublishedEffect> published;
  if (!effectsFile.empty() && !readPublishedEffects(effectsFile, published))
    return false;
  // In multi-input link mode every unit is a relocatable object like `-c`:
  // no MAIN fallback promotion, so a library module with no OPTIONS(MAIN)
  // compiles cleanly and only its external procedures are emitted.
  sema.run(*prog, semaCompileOnly);
  if (!diags.ok())
    return false;

  if (syntaxOnly)
    return true;

  // Lower the typed AST to HIR (ADR-005). `--print-hir` shows it and stops.
  HProgram hir = lower(*prog);
  if (print_hir) {
    printHIR(hir, std::cout);
    return true;
  }

  // ADR-314: the packed BIT lowering relies on the optimizer, so -O0 keeps
  // the byte-array path; every optimized level uses the packed form.
  const bool optimizing = optLevel != "-O0";

  // `--print-facts` lowers once and reports the decisions the compiler made
  // (ADR-260), then stops — no object, no link.
  if (print_facts) {
    IRGen irgen(diags, sema, triple, noSizeChecks, noZdivChecks, noConvChecks, noSubChecks, false,
                lowerMode, perOpOverrides, "", noMemoryEffects, optimizing);
    irgen.setPublishedEffects(published);
    irgen.setRemarkLibraryCalls(remarkLibraryCalls);
    irgen.setNoRangeFacts(noRangeFacts);
    irgen.run(hir);
    if (!diags.ok())
      return false;
    std::cout << irgen.facts().report();
    return true;
  }

  // --- code generation ---------------------------------------------------
  // (triple defaulted above: LLVM itself, in-process.)

  fs::path inPath(input);
  std::string base = inPath.stem().string();

  if (emitLLVM || emitMlir) {
    IRGen irgen(diags, sema, triple, noSizeChecks, noZdivChecks, noConvChecks, noSubChecks, false,
                lowerMode, perOpOverrides, "", noMemoryEffects, optimizing);
    irgen.setPublishedEffects(published);
    irgen.setRemarkLibraryCalls(remarkLibraryCalls);
    irgen.setNoRangeFacts(noRangeFacts);
    std::string ir = irgen.run(hir);
    if (!diags.ok())
      return false;
    // -o is restricted to a single input (checked in main); otherwise each
    // input writes its own <base>.ll.
    std::string dest = output.empty() ? base + ".ll" : output;
    if (emitMlir) {
#if defined(PLI_ENABLE_MLIR)
      // P2: -emit-mlir prints the canary MLIR helper module, not PL/I IR.
      // The canary exercises the full MLIR pipeline without lowering W1-W5 ops.
      if (!mlir::pli::runMlirCanary(llvm::outs()))
        return false;
      if (verbose)
        std::cerr << "pli: -emit-mlir emitted canary module (synthetic)\n";
      return true;
#else
      std::cerr << "pli: -emit-mlir requires an MLIR-enabled build (-DPLI_ENABLE_MLIR=ON)\n";
      return false;
#endif
    }
    std::ofstream os(dest, std::ios::binary);
    if (!os) {
      std::cerr << "pli: cannot write " << dest << "\n";
      return false;
    }
    os << ir;
    return true;
  }

  // Object destination, mirroring cc: -c single with -o names the object, -c
  // without -o writes <base>.o (or <base>.obj on COFF targets) in the cwd; link mode uses an in-memory object
  // (anonymous fd, no named temp) created after codegen below.
  fs::path objPath;
  if (compileOnly && !output.empty())
    objPath = output;
  else if (compileOnly)
    objPath = fs::path(base) += defaultObjectExtension(triple);

  // In-process codegen only (no subprocess, ADR-225): owned module ->
  // TargetMachine -> relocatable object, or LTO bitcode with --flto (in-process
  {
    IRGen ipg(diags, sema, triple, noSizeChecks, noZdivChecks, noConvChecks, noSubChecks,
              linkBitcode, lowerMode, perOpOverrides, platformBc, noMemoryEffects, optimizing);
    ipg.setPublishedEffects(published);
    ipg.setRemarkLibraryCalls(remarkLibraryCalls);
    ipg.setNoRangeFacts(noRangeFacts);
    auto om = ipg.takeModule(hir);
    if (!om) {
      if (diags.ok())
        std::cerr << "pli: codegen failed for " << input << "\n";
      return false;
    }
    // WS-A2 (ADR-267): publish what this module's external procedures promise,
    // so a module that calls them can attach the promise to its declarations.
    if (!emitEffectsFile.empty() &&
        !writePublishedEffects(emitEffectsFile, hir, ipg.procEffects(), ipg))
      return false;
    // Single-module fast path: runtime linked at BC level (never `-c`).
    std::string tmErr;
    auto tm = pli::createTargetMachine(triple, optLevel, tmErr, marchNative);
    if (!tm) {
      std::cerr << "pli: no target (" << tmErr << ")\n";
      return false;
    }
    // The IRGen layout is approximate; the TargetMachine owns the truth.
    om->mod->setDataLayout(tm->createDataLayout());
    // Also set module target triple to ensure consistent
    // feature handling during codegen (module triple affects some defaults).
    om->mod->setTargetTriple(llvm::Triple(triple));
    // Link mode: emit into an in-memory buffer and hand lld an anonymous-fd
    // path — no named temp object on disk. -c keeps a real .o file.
    std::string emErr;
    bool emitted = false;
    std::error_code ec;
    if (!compileOnly) {
      llvm::SmallVector<char, 0> objBuf;
      llvm::raw_svector_ostream objOS(objBuf);
      if (!ltoKind.empty()) {
        emitted = pli::emitLTOObject(*om->mod, *tm, objOS, ltoKind == "thin", optLevel, emErr);
      } else {
        pli::optimizeModule(*om->mod, *tm, optLevel, std::nullopt, loopFusion);
        emitted = pli::emitObject(*om->mod, *tm, objOS, emErr);
      }
      if (!emitted) {
        std::cerr << "pli: emit failed (" << emErr << ")\n";
        return false;
      }
      std::string memErr;
      std::string memPath = pli::platform::createMemBlob(
          std::string_view(objBuf.data(), objBuf.size()), memErr);
      if (memPath.empty()) {
        std::cerr << "pli: cannot create in-memory object (" << memErr << ")\n";
        return false;
      }
      *outObj = memPath;
    } else {
      // -c: real object file next to the source (or named by -o).
      llvm::raw_fd_ostream os(objPath.string(), ec, llvm::sys::fs::OF_None);
      if (ec) {
        std::cerr << "pli: cannot write " << objPath.string() << "\n";
        return false;
      }
      if (!ltoKind.empty()) {
        emitted = pli::emitLTOObject(*om->mod, *tm, os, ltoKind == "thin", optLevel, emErr);
      } else {
        pli::optimizeModule(*om->mod, *tm, optLevel, std::nullopt, loopFusion);
        emitted = pli::emitObject(*om->mod, *tm, os, emErr);
      }
      os.close();
      if (!emitted) {
        std::cerr << "pli: emit failed (" << emErr << ")\n";
        return false;
      }
    }
    if (keepLL) {
      llvm::raw_fd_ostream llOs((keepLLDir / (base + ".ll")).string(), ec, llvm::sys::fs::OF_None);
      if (!ec) {
        llOs << "; Generated by pli (PL/I -> LLVM)\n";
        om->mod->print(llOs, nullptr);
      }
    }
    return true;
  }
}

int main(int argc, char** argv) {
  std::vector<std::string> inputs;
  std::string output, triple;
  std::string sysrootDir;
  // Split runtime: custom platform TU (--rt-platform); empty selects the
  // embedded pli_rtplat.bc. Always explicit (no baked-in default path).
  std::string platformBc;
  std::string sysparm;
  bool sysparmExplicit = false;
  std::string optLevel = "-O2";
  // Windows PE subsystem: console keeps stdout/stderr for exec tests; windows
  // builds a GUI application. Ignored by non-COFF linkers.
  std::string subsystem = "console";
  bool subsystemExplicit = false;
  std::vector<std::string> linkArgs;    // extra args appended to the link step
  std::vector<std::string> includeDirs; // %INCLUDE search dirs (-I, repeatable)
  bool emitLLVM = false, syntaxOnly = false, keepLL = false, verbose = false, compileOnly = false,
       buildSharedLib = false;
  bool print_hir = false, print_facts = false, release = false, debug = false;
  bool marchNative = false;
  bool noSizeChecks = false, noSizeChecksExplicit = false, noZdivChecks = false,
       noConvChecks = false, noSubChecks = false, noSubChecksExplicit = false, wantVersion = false;
  bool noMemoryEffects = false;
  bool warnUnset = false; // --warn-unset: WS-A5 "used before set" (ADR-266)
  // --remark-library-calls: WS-K4, the library-call conversion remark (ADR-254).
  bool remarkLibraryCalls = false;
  // --no-range-facts: D1's oracle, the same program without !range (ADR-365).
  bool noRangeFacts = false;
  // --experimental-loop-fusion: opt-in LLVM loop fusion (ADR-419).
  bool loopFusion = false;
  // WS-A2 (ADR-267): the published-effects file, in both directions.
  std::string effectsFile, emitEffectsFile;
  std::string ltoKind;
  int explain = 0;
  // Experimental lowering mode (design-docs/mlir-runtime-migration-plan.md §5.2).
  LowerMode lowerMode = LowerMode::Auto;
  std::map<std::string, LowerMode> perOpOverrides;
  bool emitMlir = false;

  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    auto next = [&](const char* what) -> std::string {
      if (i + 1 >= argc) {
        std::cerr << "pli: missing argument for " << what << "\n";
        exit(2);
      }
      return argv[++i];
    };
    if (a == "-h" || a == "--help") {
      usage();
      return 0;
    } else if (a == "-o")
      output = next("-o");
    else if (a == "-c")
      compileOnly = true;
    else if (a == "-emit-llvm" || a == "--emit-llvm")
      emitLLVM = true;
    else if (a == "--print-hir")
      print_hir = true;
    else if (a == "--print-facts")
      print_facts = true;
    else if (a == "--remark-library-calls")
      remarkLibraryCalls = true;
    else if (a == "--no-range-facts")
      noRangeFacts = true;
    else if (a == "-fsyntax-only" || a == "--fsyntax-only")
      syntaxOnly = true;
    else if (a == "--keep-ll")
      keepLL = true;
    else if (a == "--rt-platform") {
      platformBc = next("--rt-platform");
    } else if (a.rfind("--rt-platform=", 0) == 0) {
      platformBc = a.substr(14);
    } else if (a == "--flto=thin" || a == "--flto=full")
      ltoKind = a.substr(7);
    else if (a == "--triple")
      triple = next("--triple");
    else if (a == "--target")
      triple = next("--target");
    else if (a == "-target")
      triple = next("-target");
    else if (a == "--sysroot")
      sysrootDir = next("--sysroot");
    else if (a == "--march=native")
      marchNative = true;
    else if (a == "--sysparm") {
      sysparm = next("--sysparm");
      sysparmExplicit = true;
    } else if (a.rfind("--sysparm=", 0) == 0) {
      sysparm = a.substr(10);
      sysparmExplicit = true;
    } else if (a == "-L")
      linkArgs.push_back("-L" + next("-L"));
    else if (a == "-I")
      includeDirs.push_back(next("-I"));
    else if (a.rfind("-I", 0) == 0)
      includeDirs.push_back(a.substr(2));
    else if (a.rfind("-l", 0) == 0)
      linkArgs.push_back(a);
    else if (a.rfind("-Wl,", 0) == 0)
      linkArgs.push_back(a);
    else if (a == "-static")
      linkArgs.push_back(a);
    else if (a == "-shared" || a == "--shared")
      buildSharedLib = true;
    else if (a == "--subsystem") {
      subsystem = next("--subsystem");
      subsystemExplicit = true;
    } else if (a.rfind("--subsystem=", 0) == 0) {
      subsystem = a.substr(12);
      subsystemExplicit = true;
    } else if (a == "--extra") {
      // Comma-separated extra backend args, e.g. --extra -mllvm,-print-after-all.
      std::stringstream ss(next("--extra"));
      std::string tok;
      while (std::getline(ss, tok, ','))
        if (!tok.empty())
          linkArgs.push_back(tok);
    } else if (a == "--explain") {
      const std::string n = next("--explain");
      char* end = nullptr;
      long v = strtol(n.c_str(), &end, 10);
      if (end == n.c_str() || *end != '\0' || v < 1 || v > 151) {
        std::cerr << "pli: --explain needs a rule number 1..151\n";
        return 2;
      }
      explain = (int)v;
    } else if (a.rfind("--experimental-lowering=", 0) == 0) {
      std::string val = a.substr(24);
      std::string opName;
      std::string modeStr;
      auto colon = val.find(':');
      if (colon != std::string::npos) {
        opName = val.substr(0, colon);
        modeStr = val.substr(colon + 1);
      } else {
        modeStr = val;
      }
      LowerMode parsed;
      if (modeStr == "auto")
        parsed = LowerMode::Auto;
      else if (modeStr == "runtime")
        parsed = LowerMode::Runtime;
      else if (modeStr == "llvm")
        parsed = LowerMode::LLVM;
      else if (modeStr == "mlir")
        parsed = LowerMode::MLIR;
      else {
        std::cerr << "pli: --experimental-lowering expects auto|runtime|llvm|mlir, or op:mode\n";
        return 2;
      }
#ifndef PLI_ENABLE_MLIR
      if (parsed == LowerMode::MLIR) {
        std::cerr << "pli: --experimental-lowering=mlir requires an MLIR-enabled build "
                     "(-DPLI_ENABLE_MLIR=ON)\n";
        return 2;
      }
#endif
      if (colon != std::string::npos)
        perOpOverrides[opName] = parsed;
      else
        lowerMode = parsed;
    } else if (a == "-emit-mlir" || a == "--emit-mlir") {
      emitMlir = true;
    } else if (a == "-v")
      verbose = true;
    else if (a == "-O0" || a == "-O1" || a == "-O2" || a == "-O3" || a == "-Os")
      optLevel = a;
    else if (a == "--release")
      release = true;
    else if (a == "--no-size-checks") {
      noSizeChecks = true;
      noSizeChecksExplicit = true;
      noSubChecks = true;
      noSubChecksExplicit = true;
    } else if (a == "--size-checks") {
      noSizeChecks = false;
      noSizeChecksExplicit = true;
      // Safety checks imply each other (ADR-111): forcing SIZE traps back on
      // at -O2/-O3 brings SUBSCRIPTRANGE checks too, so condition-handling
      // tests that use --size-checks get the checks they expect.
      noSubChecks = false;
      noSubChecksExplicit = true;
    } else if (a == "--no-memory-effects") {
      noMemoryEffects = true;
    } else if (a == "--experimental-loop-fusion") {
      loopFusion = true;
    } else if (a.rfind("--emit-effects=", 0) == 0) {
      emitEffectsFile = a.substr(15);
    } else if (a.rfind("--effects=", 0) == 0) {
      effectsFile = a.substr(10);
    } else if (a == "--warn-unset") {
      warnUnset = true;
    } else if (a == "--no-zero-divide")
      noZdivChecks = true;
    else if (a == "--no-conversion")
      noConvChecks = true;
    else if (a == "--no-subscript") {
      noSubChecks = true;
      noSubChecksExplicit = true;
    } else if (a == "--subscript-checks") {
      noSubChecks = false;
      noSubChecksExplicit = true;
    } else if (a == "--debug")
      debug = true;
    else if (a == "--version" || a == "-V")
      wantVersion = true;
    else if (!a.empty() && a[0] == '-') {
      std::cerr << "pli: unknown option " << a << "\n";
      return 2;
    } else
      inputs.push_back(a);
  }

  // --subsystem names a PE subsystem; anything else is a typo, not a fallback.

  if (!sysrootDir.empty()) {
    if (!fs::exists(sysrootDir) || !fs::is_directory(sysrootDir)) {
      std::cerr << "pli: --sysroot directory does not exist: " << sysrootDir << "\n";
      return 2;
    }
  }
  if (subsystem != "console" && subsystem != "windows") {
    std::cerr << "pli: --subsystem expects console or windows\n";
    return 2;
  }

  // `--explain` needs no input file: print the production and exit.
  if (explain) {
    if (!explainRule(explain)) {
      std::cerr << "pli: no TR 25.084 rule (" << explain << ")\n";
      return 1;
    }
    return 0;
  }

  // `--version`: no input file needed.
  if (wantVersion) {
    printVersion();
    return 0;
  }

  if (inputs.empty()) {
    usage();
    return 2;
  }

  // The option only has a meaning for PE images: reject it on other targets
  // rather than silently dropping it.
  if (subsystemExplicit) {
    llvm::Triple t(triple.empty() ? llvm::sys::getDefaultTargetTriple() : triple);
    if (t.getObjectFormat() != llvm::Triple::COFF) {
      std::cerr << "pli: --subsystem is only supported for Windows (COFF) targets\n";
      return 2;
    }
  }

  // Foreign object/archive inputs (C-interop): passed straight to the link
  // step, never preprocessed. Only .pli/.inc are PL/I sources.
  auto isPLISource = [](const std::string& f) {
    return (f.size() >= 4 &&
            (f.compare(f.size() - 4, 4, ".pli") == 0 || f.compare(f.size() - 4, 4, ".inc") == 0));
  };
  std::vector<std::string> pliInputs, foreignObjs;
  for (const std::string& in : inputs)
    (isPLISource(in) ? pliInputs : foreignObjs).push_back(in);
  if (!foreignObjs.empty() &&
      (compileOnly || emitLLVM || emitMlir || syntaxOnly || print_hir || print_facts)) {
    std::cerr << "pli: object inputs cannot be used with "
                 "-c/--emit-llvm/--emit-mlir/--fsyntax-only/--print-hir/--print-facts\n";
    return 2;
  }
  const bool linkOnly = pliInputs.empty();

  // Upward filesystem walks (Zig-style) for include and library directories.
  // Start from the source root (cwd) and the pli executable directory; at each
  // ancestor check for lib/, lib/pli/ (libraries) and include/, inc/ (headers).
  fs::path exeDir = executablePath(argv[0]).parent_path();
  fs::path srcRoot = fs::current_path();
  std::set<std::string> seenPaths;
  std::vector<fs::path> srcIncDirs = searchUpwards(srcRoot, {"include", "inc"}, seenPaths);
  std::vector<fs::path> exeIncDirs = searchUpwards(exeDir, {"include", "inc"}, seenPaths);
  std::vector<fs::path> srcLibDirs = searchUpwards(srcRoot, {"lib", "lib/pli"}, seenPaths);
  std::vector<fs::path> exeLibDirs = searchUpwards(exeDir, {"lib", "lib/pli"}, seenPaths);
  // Discovered include dirs: source-root walk first, then exe walk.
  std::vector<fs::path> discoveredIncDirs = srcIncDirs;
  discoveredIncDirs.insert(discoveredIncDirs.end(), exeIncDirs.begin(), exeIncDirs.end());
  // Discovered library dirs (for -L): source-root walk first, then exe walk.
  std::vector<fs::path> discoveredLibDirs = srcLibDirs;
  discoveredLibDirs.insert(discoveredLibDirs.end(), exeLibDirs.begin(), exeLibDirs.end());
  // Static system paths: empty on Windows, /usr/... on Linux/macOS.
  for (const std::string& d : pli::platform::defaultIncludeDirs()) {
    std::error_code ec;
    fs::path p = fs::weakly_canonical(d, ec);
    if (ec)
      continue;
    if (fs::is_directory(p, ec) && seenPaths.insert(p.string()).second)
      discoveredIncDirs.push_back(p);
  }
  for (const std::string& d : pli::platform::defaultLibDirs()) {
    std::error_code ec;
    fs::path p = fs::weakly_canonical(d, ec);
    if (ec)
      continue;
    if (fs::is_directory(p, ec) && seenPaths.insert(p.string()).second)
      discoveredLibDirs.push_back(p);
  }
  // PLI_LIB_PATH (path-list separated, like LIBRARY_PATH): searched after
  // user -L, before the upward-walk and static system library dirs.
  if (const char* env = std::getenv("PLI_LIB_PATH")) {
    std::stringstream ss(env);
    std::string dir;
    while (std::getline(ss, dir, pli::platform::pathListSeparator()))
      if (!dir.empty())
        linkArgs.push_back("-L" + dir);
  }
  // Append discovered library dirs as -L entries for the in-process lld link.
  for (const fs::path& d : discoveredLibDirs)
    linkArgs.push_back("-L" + d.string());

  // Single-binary distribution: the runtime ships embedded in the binary,
  // so there is no installed-runtime lookup. IRGen merges the pli_*
  // definitions out of the embedded blob into the MAIN unit (lib units
  // keep external references resolved by that one shared copy).
  // Split runtime: a custom platform file must exist; there is no baked-in
  // default, so a missing --rt-platform path is a user error. The embedded
  // pli_rtplat.bc covers the empty case.
  if (!platformBc.empty() && !fs::exists(platformBc)) {
    std::cerr << "pli: no such platform runtime: " << platformBc << "\n";
    return 2;
  }

  Preprocessor preprocessor;
  for (const std::string& d : includeDirs)
    preprocessor.addIncludeDir(d);
  // Path-list separated like CPATH: searched after -I, before the default dir.
  bool hasEnvPath = false;
  if (const char* env = std::getenv("PLI_INCLUDE_PATH")) {
    std::stringstream ss(env);
    std::string dir;
    while (std::getline(ss, dir, pli::platform::pathListSeparator()))
      if (!dir.empty()) {
        preprocessor.addIncludeDir(dir);
        hasEnvPath = true;
      }
  }
  // Discovered include dirs from the upward walks and static system paths,
  // searched before the executable-relative default.
  for (const fs::path& d : discoveredIncDirs)
    preprocessor.addIncludeDir(d);
  // Executable-relative default (mirrors the runtime-lib fallback below).
  std::string defaultInc =
      (executablePath(argv[0]).parent_path().parent_path() / "share/pli/include").string();
  preprocessor.addIncludeDir(defaultInc);
  if (verbose) {
    std::cerr << "pli: include search dirs:\n";
    for (const std::string& d : includeDirs)
      std::cerr << "pli:   " << d << "\n";
    if (hasEnvPath)
      std::cerr << "pli:   $PLI_INCLUDE_PATH\n";
    for (const fs::path& d : discoveredIncDirs)
      std::cerr << "pli:   " << d << "\n";
    std::cerr << "pli:   " << defaultInc << "\n";
    std::cerr << "pli: library search dirs:\n";
    for (const std::string& la : linkArgs)
      if (la.rfind("-L", 0) == 0)
        std::cerr << "pli:   " << la << "\n";
  }

  // clang-matching guards: a single -o cannot name more than one output.
  const bool multi = pliInputs.size() > 1;
  if (compileOnly && multi && !output.empty()) {
    std::cerr << "pli: cannot specify -o when generating multiple output files\n";
    return 2;
  }
  if (multi && !output.empty() &&
      (emitLLVM || emitMlir || syntaxOnly || print_hir || print_facts)) {
    std::cerr << "pli: -o is ambiguous with a per-file mode and multiple inputs\n";
    return 2;
  }
  // Loop fusion is not threaded into the LTO pre-link or lld backend pipelines.
  if (loopFusion && !ltoKind.empty()) {
    std::cerr << "pli: --experimental-loop-fusion cannot be combined with --flto\n";
    return 2;
  }

  // --release / --debug are overarching presets that select the underlying
  // optimization knobs: release = -O3 + minimal size (dead-strip + strip
  // symbol table, threaded into the in-process lld link as -Wl, flags);
  // debug = -O0 (no DWARF is emitted yet, so there is no -g to thread).
  if (release) {
    optLevel = "-O3";
    linkArgs.push_back("-Wl,-dead_strip");
    linkArgs.push_back("-Wl,-S");
  } else if (debug) {
    optLevel = "-O0";
  }
  // P1, Task 7: at -O2/-O3, FIXED overflow traps add a branch+trap per
  // arithmetic op, blocking the optimizer's overflow-narrowing in tight loops.
  // Disable them by default unless the user explicitly set --no-size-checks.
  if (!noSizeChecksExplicit && (optLevel == "-O2" || optLevel == "-O3"))
    noSizeChecks = true;
  // SUBSCRIPTRANGE bounds checks add branch + clamp + offset per array access;
  // disable by default at -O2/-O3 for performance (ADR-111).
  if (!noSubChecksExplicit && (optLevel == "-O2" || optLevel == "-O3"))
    noSubChecks = true;

  // Compile each input to its own object; per-file modes (-c, -emit-llvm,
  // --print-hir, -fsyntax-only) stop after all inputs are handled.
  const bool terminalMode =
      compileOnly || emitLLVM || emitMlir || syntaxOnly || print_hir || print_facts;
  // -shared produces a linked shared library, so it conflicts with terminal
  // output modes that stop before linking.
  if (buildSharedLib && terminalMode) {
    std::cerr << "pli: --shared is incompatible with -c, --emit-llvm, --emit-mlir,\n"
                 "                   --fsyntax-only, --print-hir, or --print-facts\n";
    return 2;
  }
  // -emit-mlir conflicts with explicit runtime/llvm modes and is a terminal
  // output mode (design-docs/mlir-runtime-migration-plan.md §5.2). It requires
  // an MLIR-enabled build (P2); in a normal build it is a driver-level error.
  if (emitMlir && (lowerMode == LowerMode::Runtime || lowerMode == LowerMode::LLVM)) {
    std::cerr << "pli: --emit-mlir conflicts with --experimental-lowering=runtime/llvm\n";
    return 2;
  }
  if (emitMlir)
    emitLLVM = true; // -emit-mlir also stops after emission
  // Every unit of a multi-input link is a relocatable object (like -c): only
  // units that actually declare OPTIONS(MAIN) emit a `main` shim.
  const bool semaCompileOnly = compileOnly || (pliInputs.size() + foreignObjs.size() > 1);
  // --keep-ll places each .ll next to the output (or the cwd with no -o).
  fs::path keepLLDir = output.empty() ? fs::path(".") : fs::path(output).parent_path();
  if (keepLLDir.empty())
    keepLLDir = ".";
  // Bitcode runtime (OPTIMIZATION.md §10, P3): the MAIN unit embeds the
  // pli_* definitions from the embedded blob; non-MAIN units keep external
  // references resolved by that one shared copy. --rt-platform names a
  // custom platform TU instead of the embedded pli_rtplat.bc.
  const bool linkBitcode = !emitLLVM;
  std::vector<std::string> objs = foreignObjs;
  for (size_t i = 0; i < pliInputs.size(); ++i) {
    std::string outObj;
    if (!compileOne(preprocessor, pliInputs[i], output, triple, sysparm, sysparmExplicit,
                    compileOnly, semaCompileOnly, emitLLVM, emitMlir, syntaxOnly, print_hir,
                    print_facts, keepLL, verbose, noSizeChecks, noZdivChecks, noConvChecks,
                    noSubChecks, optLevel, keepLLDir, (int)i, &outObj, linkBitcode, lowerMode,
                    perOpOverrides, ltoKind,
                    false /* marchNative: compileOne keeps its default (unchanged) */, platformBc,
                    noMemoryEffects, warnUnset, effectsFile, emitEffectsFile, remarkLibraryCalls,
                    noRangeFacts, loopFusion))
      return 1;
    if (!compileOnly)
      objs.push_back(outObj);
  }
  if (terminalMode)
    return 0;
  if (linkOnly && objs.empty()) {
    std::cerr << "pli: no input objects to link\n";
    return 2;
  }

  // --- link step ----------------------------------------------------------
  // In-process lld link only (no subprocess, ADR-225). The link sysroot is
  // EMBEDDED in pli — release archives hold only the binary. Materialize it,
  // fail loudly if the embedded set is incomplete for this build arch.
  // Close the per-input mem fds this invocation created (never user ones).
  auto removeTempObjects = [&]() {
    for (size_t i = foreignObjs.size(); i < objs.size(); ++i)
      pli::platform::closeMemBlob(objs[i]);
  };
  if (triple.empty())
    triple = llvm::sys::getDefaultTargetTriple();
  if (output.empty())
    output = buildSharedLib ? defaultSharedLibName(triple) : defaultExecutableName(triple);
  else
    output = normalizeExecutableOutput(output, triple, buildSharedLib);

  {
    llvm::Triple llt(triple);
    const pli::TargetDesc& desc = pli::getTargetDesc(llt);
    const llvm::Triple::ObjectFormatType objFmt = llt.getObjectFormat();
    const bool isMachO = objFmt == llvm::Triple::MachO;
    const bool isCOFF = objFmt == llvm::Triple::COFF;
    std::string tmErr;
    if (auto tm = pli::createTargetMachine(triple, optLevel, tmErr, marchNative)) {
      // Resolve the embedded sysroot once: in-memory (anonymous fds, no named
      // file) on all platforms; disk materialization as fallback if mem fails.
      // The recipe below passes every vendored sysroot artifact as an explicit
      // path argument and drops the vendored -L/-syslibroot directory flags.
      const bool useUserSysroot = !sysrootDir.empty();
      bool ownsSysrootDir = false;
      pli::EmbeddedSysrootMem embMem;
      bool useMemSysroot = false;
      pli::EmbeddedSysroot emb;
      if (useUserSysroot) {
        if (verbose)
          std::cerr << "pli: using user link sysroot (" << sysrootDir << ")\n";
      } else {
        embMem = pli::materializeEmbeddedSysrootMem();
        useMemSysroot = !embMem.name.empty() && !embMem.files.empty();
        ownsSysrootDir = !useMemSysroot;
        if (!useMemSysroot) {
          emb = pli::materializeEmbeddedSysroot();
          if (emb.dir.empty()) {
            std::cerr << "pli: no embedded link sysroot for this platform "
                         "("
                      << emb.name << ") — cannot link without a sysroot\n";
            removeTempObjects();
            return 1;
          }
        }
        if (verbose) {
          if (useMemSysroot)
            std::cerr << "pli: using embedded link sysroot (" << embMem.name << ", in-memory)\n";
          else
            std::cerr << "pli: using embedded link sysroot (" << emb.name << ": " << emb.dir << ")\n";
        }
      }

      // Resolve a sysroot logical path to its link argument: user-provided
      // path, anonymous-fd mem path in-memory mode, or materialized dir path
      // on disk. An empty result means the file is missing and the link is
      // fatal.
      auto sysrootPath = [&](const std::string& logical) -> std::string {
        if (useUserSysroot) {
          std::string p = sysrootDir + "/" + logical;
          if (!fs::exists(p))
            return std::string();
          return p;
        }
        if (useMemSysroot) {
          auto it = embMem.files.find(logical);
          return it == embMem.files.end() ? std::string() : it->second;
        }
        return emb.dir + "/" + logical;
      };

      // Link-mode scan: PIE unless -static/-no-pie. Shared libs are not PIE
      // executables, so force wantPIE off when -shared is in effect.
      bool wantPIE = true;
      for (const std::string& la : linkArgs) {
        std::string f = la.rfind("-Wl,", 0) == 0 ? la.substr(4) : la;
        if (f == "-static" || f == "-no-pie" || f == "-nopie" || f == "-no-pic")
          wantPIE = false;
      }
      if (buildSharedLib)
        wantPIE = false;

      std::vector<std::string> argStore = {"ld.lld"};
      // LTO creates a fresh TargetMachine in the backend. Forward the selected
      // RISC-V configuration explicitly; module/function attributes alone do
      // not initialize LLD's global LTO code-generation options.
      if (!ltoKind.empty() && objFmt == llvm::Triple::ELF &&
          llt.getArch() == llvm::Triple::riscv64) {
        argStore.push_back("-plugin-opt=mcpu=" + tm->getTargetCPU().str());
        argStore.push_back("-mllvm=-mattr=" + tm->getTargetFeatureString().str());
      }
      if (isMachO) {
        // macOS: .tbd stubs passed as direct file args (no -syslibroot dir).
        argStore.push_back("-arch");
        // ld64.lld spells the Apple-silicon arch "arm64", never "aarch64"
        // (ADR-396); normalize both spellings onto the accepted one.
        std::string machoArch = std::string(llt.getArchName());
        if (machoArch == "aarch64")
          machoArch = "arm64";
        argStore.push_back(machoArch);
        for (const std::string& o : objs)
          argStore.push_back(o);
        // systemLibs: -lSystem, -lm -> direct .tbd file args.
        std::string libSystem = sysrootPath("usr/lib/libSystem.tbd");
        std::string libm = sysrootPath("usr/lib/libm.tbd");
        if (libSystem.empty() || libm.empty()) {
          std::cerr << "pli: incomplete sysroot — cannot link\n";
          removeTempObjects();
          if (ownsSysrootDir)
            pli::cleanupMaterializedSysroot(emb.dir);
          return 1;
        }
        for (const std::string& s : desc.systemLibs) {
          if (s == "-lSystem")
            argStore.push_back(libSystem);
          else if (s == "-lm")
            argStore.push_back(libm);
          else
            argStore.push_back(s);
        }
        // ld64.lld spells the flag -dylib (clang translates -dynamiclib).
        if (buildSharedLib)
          argStore.push_back("-dylib");
      } else if (objFmt == llvm::Triple::ELF) {
        // Linux/musl: every sysroot artifact an explicit path arg; no -L<sysroot>,
        // no -lc (libc.a already explicit). Shared libs drop CRT objects and
        // -static/-pie, and add -shared instead of -pie.
        const std::string arch = llt.getArchName().str();
        std::string libc = sysrootPath(arch + "/libc.a");
        std::string builtins = sysrootPath(arch + "/libpli_builtins-" + arch + ".a");
        std::string libm = sysrootPath(arch + "/libm.a");
        if (libc.empty() || builtins.empty() || libm.empty()) {
          std::cerr << "pli: incomplete sysroot — cannot link\n";
          removeTempObjects();
          if (ownsSysrootDir)
            pli::cleanupMaterializedSysroot(emb.dir);
          return 1;
        }
        if (!buildSharedLib) {
          std::string crt1 = sysrootPath(arch + "/crt1.o");
          std::string crti = sysrootPath(arch + "/crti.o");
          std::string crtn = sysrootPath(arch + "/crtn.o");
          if (crt1.empty() || crti.empty() || crtn.empty()) {
            std::cerr << "pli: incomplete sysroot — cannot link\n";
            removeTempObjects();
            if (ownsSysrootDir)
              pli::cleanupMaterializedSysroot(emb.dir);
            return 1;
          }
          argStore.push_back("-static");
          wantPIE = false;
          argStore.push_back(crt1);
          argStore.push_back(crti);
          for (const std::string& o : objs)
            argStore.push_back(o);
          argStore.push_back(crtn);
        } else {
          for (const std::string& o : objs)
            argStore.push_back(o);
        }
        argStore.push_back(libc);
        argStore.push_back(builtins);
        // systemLibs: -lm -> libm.a; -lc covered by explicit libc.a.
        for (const std::string& s : desc.systemLibs) {
          if (s == "-lm")
            argStore.push_back(libm);
          else if (s == "-lc")
            continue;
          else
            argStore.push_back(s);
        }
        if (buildSharedLib) {
          argStore.push_back("-shared");
        } else if (wantPIE) {
          argStore.push_back("-pie");
          argStore.push_back("--eh-frame-hdr");
          argStore.push_back("--hash-style=gnu");
          argStore.push_back("--build-id");
        }
      } else if (isCOFF) {
        // Windows/mingw: MinGW driver (GNU-ld-compatible). Arch-prefixed
        // sysroot logical paths (x86_64/, aarch64/) and the matching -m
        // machine type (ADR-409). Use explicit mem blob paths for all
        // sysroot artifacts; no -L sysroot dir. Shared libs drop CRT objects
        // and --subsystem, and add /DLL + --export-all-symbols.
        const std::string arch = llt.getArchName().str();
        const bool isAArch64 = llt.getArch() == llvm::Triple::aarch64;
        auto coffPath = [&](const char* f) {
          return sysrootPath(arch + "/" + f);
        };
        argStore.push_back("-m");
        argStore.push_back(isAArch64 ? "arm64pe" : "i386pep");
        if (!buildSharedLib) {
          std::string crt2 = coffPath("crt2.o");
          std::string crtbegin = coffPath("crtbegin.o");
          std::string fltused = coffPath("fltused.o");
          // x86_64 needs the GNU-named __chkstk thunk; aarch64 gets __chkstk
          // from the vendored compiler-rt builtins (libgcc.a).
          std::string chkstk = isAArch64 ? std::string() : coffPath("chkstk.o");
          std::string gsStubs = coffPath("gs_stubs.o");
          std::string crtend = coffPath("crtend.o");
          if (crt2.empty() || crtbegin.empty() || fltused.empty() ||
              (!isAArch64 && chkstk.empty()) || gsStubs.empty() || crtend.empty()) {
            std::cerr << "pli: incomplete sysroot — cannot link\n";
            removeTempObjects();
            if (ownsSysrootDir)
              pli::cleanupMaterializedSysroot(emb.dir);
            return 1;
          }
          argStore.push_back(crt2);
          argStore.push_back(crtbegin);
          for (const std::string& o : objs)
            argStore.push_back(o);
          argStore.push_back(fltused);
          if (!chkstk.empty())
            argStore.push_back(chkstk);
          argStore.push_back(gsStubs);
          argStore.push_back(crtend);
        } else {
          for (const std::string& o : objs)
            argStore.push_back(o);
          // The PL/I runtime references __chkstk (stack probes) and _fltused;
          // keep those objects but drop the entry/CRT objects (crt2, crtbegin,
          // crtend, gsStubs) and --subsystem. A shared DLL has no entry point,
          // so pass /NOENTRY so lld-link does not require DllMainCRTStartup.
          std::string fltused = coffPath("fltused.o");
          std::string chkstk = isAArch64 ? std::string() : coffPath("chkstk.o");
          if (fltused.empty() || (!isAArch64 && chkstk.empty())) {
            std::cerr << "pli: incomplete sysroot — cannot link\n";
            removeTempObjects();
            if (ownsSysrootDir)
              pli::cleanupMaterializedSysroot(emb.dir);
            return 1;
          }
          argStore.push_back(fltused);
          if (!chkstk.empty())
            argStore.push_back(chkstk);
        }
        // Import libs + GCC helpers: pass as explicit file paths.
        for (const char* lib : {"libmingw32.a", "libgcc.a", "libmoldname.a", "libmingwex.a",
                                "libucrt.a", "libmsvcrt.a", "libkernel32.a", "libadvapi32.a",
                                "libshell32.a", "libuser32.a", "libws2_32.a"}) {
          std::string p = coffPath(lib);
          if (p.empty()) {
            std::cerr << "pli: incomplete sysroot (missing " << lib << ") — cannot link\n";
            removeTempObjects();
            if (ownsSysrootDir)
              pli::cleanupMaterializedSysroot(emb.dir);
            return 1;
          }
          argStore.push_back(p);
        }
        if (!buildSharedLib) {
          argStore.push_back("--subsystem=" + subsystem);
          // COFF dead-stripping: drop unreferenced sections. Mirrors ELF
          // --gc-sections and MachO -dead_strip; requires FunctionSections
          // (set in createTargetMachine) so each function lives in its own
          // section and the linker can discard the unused ones.
          argStore.push_back("--gc-sections");
        } else {
          argStore.push_back("/DLL");
          argStore.push_back("--export-all-symbols");
          argStore.push_back("/NOENTRY");
        }
      } else {
        std::cerr << "pli: unsupported object format for link\n";
        removeTempObjects();
        if (ownsSysrootDir)
          pli::cleanupMaterializedSysroot(emb.dir);
        return 1;
      }

      // Target link recipe: function-level dead-stripping (MachO
      // -dead_strip, ELF --gc-sections, COFF --gc-sections) and the MachO
      // -platform_version.
      // The MinGW driver takes crt2.o's entry/subsystem instead.
      // --gc-sections + -static fails on lld-23.1.3 ("cannot open version"),
      // so skip dead-stripping when the user requests a static link.
      bool staticLink = false;
      for (const std::string& la : linkArgs)
        if (la == "-static" || la == "-Wl,-static") { staticLink = true; break; }
      if (!isCOFF)
        for (const std::string& f : desc.linkerFlags) {
          if (staticLink && objFmt == llvm::Triple::ELF && f == "--gc-sections")
            continue;
          argStore.push_back(f);
        }

      // User-supplied link flags (-Wl, and -l).
      for (const std::string& la : linkArgs) {
        if (la.rfind("-Wl,", 0) == 0) {
          std::string f = la.substr(4);
          if (objFmt == llvm::Triple::ELF && f == "-no_pie")
            f = "-no-pie";
          argStore.push_back(f);
        } else {
          argStore.push_back(la);
        }
      }
      argStore.push_back("-o");
      argStore.push_back(output);

      std::vector<const char*> argv;
      for (const std::string& a : argStore)
        argv.push_back(a.c_str());
      std::string linkErr;
      if (verbose) {
        std::cerr << "+";
        for (const std::string& a : argStore)
          std::cerr << " " << a;
        std::cerr << "\n";
      }
      bool linkOk = false;
      std::string firstOut, firstErr;
      if (isMachO) {
#if !PLI_HAVE_LLD_MACHO
        // Value-based (not #ifdef): CMake always defines PLI_HAVE_LLD_MACHO to
        // 0 or 1. A host whose LLVM lacks lldMachO gets this clean diagnostic
        // instead of an opaque lld "could not open" error (ADR-396 capability
        // gate, mirrors codegen.cpp).
        std::cerr
            << "pli: this LLVM has no Mach-O driver (lldMachO) — rebuild pli "
               "against an LLVM that ships it to cross-link macOS (ADR-396)\n";
        removeTempObjects();
        if (ownsSysrootDir)
          pli::cleanupMaterializedSysroot(emb.dir);
        return 1;
#else
        llvm::raw_string_ostream out(firstOut), err(firstErr);
        linkOk = pli::linkExecutable(argv, (int)llt.getObjectFormat(), linkErr, &out, &err);
        out.flush();
        err.flush();
#endif
      } else if (isCOFF) {
        linkOk = pli::linkMinGWExecutable(argv, linkErr);
      } else {
        linkOk = pli::linkExecutable(argv, (int)llt.getObjectFormat(), linkErr);
      }
      if (isMachO)
        std::cerr << firstOut << firstErr;

      if (linkOk) {
        removeTempObjects();
        if (useMemSysroot)
          pli::cleanupMaterializedSysrootMem(embMem);
        else
          pli::cleanupMaterializedSysroot(emb.dir);
        return 0;
      }
      std::cerr << "pli: in-process link failed";
      if (!linkErr.empty())
        std::cerr << " (" << linkErr << ")";
      std::cerr << "\n";
      removeTempObjects();
      if (useMemSysroot)
        pli::cleanupMaterializedSysrootMem(embMem);
      else
        pli::cleanupMaterializedSysroot(emb.dir);
      return 1;
    } else {
      std::cerr << "pli: no target (" << tmErr << ")\n";
      removeTempObjects();
      return 1;
    }
  }
  // Unreachable: createTargetMachine either links above (return 0) or returns
  // nonzero. No clang fallback remains (ADR-225).
}
