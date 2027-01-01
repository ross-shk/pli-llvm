# pli — PL/I -> LLVM compiler (CMake + Ninja build, ADR-002: LLVM C++ API).
#
# CMake + Ninja is the canonical build. The Makefile is a thin convenience
# wrapper that delegates to this CMake build. Requires an LLVM installation
# with development libraries, e.g.:
#   brew install llvm lld cmake ninja
#   cmake -G Ninja -S . -B build/cmake -DCMAKE_PREFIX_PATH=$(brew --prefix llvm)
#   cmake --build build/cmake -j$(nproc)
# Quality gate: cmake --build build/cmake --target check
cmake_minimum_required(VERSION 3.20)
project(pli CXX C)

include(GNUInstallDirs)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

option(PLI_WERROR "Treat compiler warnings as errors" OFF)

# Hermetic static toolchain (scripts/fetch_llvm_static.sh + llvm_static.pins):
# a source-built LLVM/clang/lld install with static archives only. Empty keeps
# the distro LLVM (fast dev iteration); standalone releases always set it.
set(PLI_LLVM_STATIC_PREFIX "" CACHE PATH "Source-built static LLVM install prefix")
if(PLI_LLVM_STATIC_PREFIX)
  list(PREPEND CMAKE_PREFIX_PATH "${PLI_LLVM_STATIC_PREFIX}")
endif()

# Stub for DIASDK::Diaguids when the DIA SDK is not installed (PDB support
# unavailable). LLVM's LLVMDebugInfoPDB imported target references it; a stub
# lets configure+link proceed on dev machines without the DIA SDK.
if(NOT TARGET DIASDK::Diaguids)
  add_library(DIASDK::Diaguids INTERFACE IMPORTED)
endif()

find_package(LLVM REQUIRED CONFIG)
# Prebuilt LLVM 23 on Windows was compiled with ZLIB, zstd, and LibXml2 support
# but doesn't ship those libraries. Provide them as linkable targets.
# Point the *_ROOT hints below at a local zlib/zstd build or a vcpkg install:
# real static libraries are REQUIRED at link time. The static lld/LLVM
# archives reference zlib/zstd symbols directly (adler32, compress2,
# ZSTD_compress2, ...), so the empty INTERFACE fallbacks below only satisfy
# configure — without real libs the link fails with undefined symbols.
# LibXml2 is the exception: manifest merging is covered by in-tree stubs
# (src/platform/windows/libxml2_stubs.c, added to pli sources below).
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  # Drop the old dev-machine hint var (replaced by the *_ROOT vars below).
  unset(PLI_LLVM_DEPS_DIR CACHE)
  set(PLI_ZLIB_ROOT "" CACHE PATH "Optional zlib install prefix (contains lib/)")
  set(PLI_ZSTD_ROOT "" CACHE PATH "Optional zstd install prefix (contains lib/)")
  set(PLI_VCPKG_ROOT "" CACHE PATH "Optional vcpkg triplet root")
  # ZLIB (prefer static: the import lib would add a zlib.dll startup dependency)
  if(NOT TARGET ZLIB::ZLIB)
    find_file(ZLIB_LIB NAMES zlibstatic.lib zlib.lib
      HINTS ${PLI_ZLIB_ROOT}/lib ${PLI_LLVM_STATIC_PREFIX}/lib ${PLI_VCPKG_ROOT}/lib
      NO_DEFAULT_PATH)
    if(ZLIB_LIB)
      add_library(ZLIB::ZLIB STATIC IMPORTED)
      set_target_properties(ZLIB::ZLIB PROPERTIES IMPORTED_LOCATION "${ZLIB_LIB}")
      message(STATUS "ZLIB: ${ZLIB_LIB}")
    else()
      add_library(ZLIB::ZLIB INTERFACE IMPORTED)
      message(WARNING "ZLIB not found (set PLI_ZLIB_ROOT or install via vcpkg) — link will fail with undefined zlib symbols")
    endif()
  endif()
  # zstd
  if(NOT TARGET zstd::libzstd_static)
    find_file(ZSTD_LIB NAMES libzstd_static.lib zstd_static.lib zstd.lib
      HINTS ${PLI_ZSTD_ROOT}/lib ${PLI_VCPKG_ROOT}/lib
      NO_DEFAULT_PATH)
    if(ZSTD_LIB)
      add_library(zstd::libzstd_static STATIC IMPORTED)
      set_target_properties(zstd::libzstd_static PROPERTIES IMPORTED_LOCATION "${ZSTD_LIB}")
      message(STATUS "zstd: ${ZSTD_LIB}")
    else()
      add_library(zstd::libzstd_static INTERFACE IMPORTED)
      message(WARNING "zstd not found (set PLI_ZSTD_ROOT or install via vcpkg) — link will fail with undefined zstd symbols")
    endif()
  endif()
  # LibXml2: the prebuilt LLVM expects libxml2 (WindowsManifest merging) but
  # ships no binaries, and the old import-lib stub only covered 8 of the 16
  # symbols LLVM 23 needs (besides requiring a nonexistent libxml2.dll at
  # startup). Use an empty target and provide static abort-stubs in-tree
  # (src/platform/windows/libxml2_stubs.c, added to pli sources below) instead.
  if(NOT TARGET LibXml2::LibXml2)
    add_library(LibXml2::LibXml2 INTERFACE IMPORTED)
    message(STATUS "LibXml2: in-tree stubs (src/platform/windows/libxml2_stubs.c)")
  endif()
endif()
if(LLVM_PACKAGE_VERSION VERSION_LESS 23)
  message(FATAL_ERROR "pli requires LLVM 23 or newer (found ${LLVM_PACKAGE_VERSION})")
endif()
if(PLI_LLVM_STATIC_PREFIX)
  # Refuse a malformed value such as -DPLI_LLVM_STATIC_PREFIX=ON: the path is
  # prepended to the search path below, and silently ignoring it mixes a shared
  # lld with static LLVM archives (the in-process LTO crash, ADR-268).
  if(NOT IS_DIRECTORY "${PLI_LLVM_STATIC_PREFIX}")
    message(FATAL_ERROR "PLI_LLVM_STATIC_PREFIX must name the source-built LLVM install "
                        "prefix (got '${PLI_LLVM_STATIC_PREFIX}')")
  endif()
  # The stash pins one LLVM per release; a stale prefix fails loudly here
  # instead of mixing headers/libs across versions.
  file(STRINGS "${CMAKE_SOURCE_DIR}/scripts/llvm_static.pins" _pins_line REGEX "^LLVM_VER=")
  string(REGEX MATCH "[0-9.]+" _pins_ver "${_pins_line}")
  if(NOT LLVM_PACKAGE_VERSION VERSION_EQUAL _pins_ver)
    message(FATAL_ERROR "static LLVM is ${LLVM_PACKAGE_VERSION} but llvm_static.pins requires ${_pins_ver} — re-run fetch_llvm_static.sh")
  endif()
  # Pure-static guard: never mix shared libLLVM with static component
  # archives (duplicated LLVM globals crash flakily at exit on ARM64).
  if(LLVM_LINK_LLVM_DYLIB)
    message(FATAL_ERROR "PLI_LLVM_STATIC_PREFIX points at a shared-LLVM build — refusing to mix")
  endif()
endif()
find_package(Clang REQUIRED CONFIG)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
# Target libraries and build-time tools differ when cross-compiling. Native
# builds keep LLVM's tools; cross builds select an executable host tool prefix.
set(PLI_HOST_LLVM_TOOLS_DIR "${LLVM_TOOLS_BINARY_DIR}" CACHE PATH
  "Directory containing native clang and llvm-link executables")
set(PLI_TEST_CLANG "${PLI_HOST_LLVM_TOOLS_DIR}/clang${CMAKE_HOST_EXECUTABLE_SUFFIX}" CACHE FILEPATH
  "C compiler used by the test suite (a target wrapper when cross-compiling)")
message(STATUS "Using LLVM ${LLVM_PACKAGE_VERSION} from ${LLVM_DIR}")
message(STATUS "Host LLVM tools: ${PLI_HOST_LLVM_TOOLS_DIR}")

if(PLI_ENABLE_MLIR)
  find_package(MLIR REQUIRED CONFIG)
  message(STATUS "Using MLIR from ${MLIR_DIR}")
  # Verify LLVM and MLIR share the same installation prefix and version.
  get_filename_component(_mlir_lib_prefix "${MLIR_DIR}" DIRECTORY)
  get_filename_component(_llvm_lib_prefix "${LLVM_DIR}" DIRECTORY)
  if(NOT "${_mlir_lib_prefix}" STREQUAL "${_llvm_lib_prefix}")
    message(WARNING "MLIR (${MLIR_DIR}) does not match LLVM (${LLVM_DIR}) — versions or prefixes differ")
  endif()
  list(APPEND CMAKE_MODULE_PATH "${MLIR_CMAKE_DIR}")
  include(AddMLIR)
  include(TableGen)
  add_definitions(${MLIR_DEFINITIONS})
endif()

add_definitions(${LLVM_DEFINITIONS})
# Expose implicit C/C++ std-lib include paths in compile_commands.json so that
# clang-tidy (from the LLVM install) can resolve <cstdio>, <vector>, etc.
# when CMAKE_CXX_COMPILER is a different clang (e.g. Apple clang on macOS).
set(CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES ${CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES})
set(CMAKE_C_STANDARD_INCLUDE_DIRECTORIES ${CMAKE_C_IMPLICIT_INCLUDE_DIRECTORIES})

set(PLI_SOURCES
  src/main.cpp
  src/constfold.cpp
  src/diag.cpp
  src/explain.cpp
  src/hir.cpp
  src/lexer.cpp
  src/parser.cpp
  src/preprocessor.cpp
  src/sema.cpp
  src/irgen.cpp
  src/irgen_decisions.cpp
  src/target.cpp
  src/codegen.cpp
  src/embedded_runtime.cpp
  src/hostcrt.cpp
)

# Compiler platform seam: exactly one host TU implements src/platform/pli_platform.h.
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(PLI_PLATFORM_SRC src/platform/windows/pli_platform.cpp)
  list(APPEND PLI_SOURCES src/platform/windows/stubs.cpp)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin" OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(PLI_PLATFORM_SRC src/platform/posix/pli_platform.cpp)
else()
  set(PLI_PLATFORM_SRC src/platform/unsupported/pli_platform.cpp)
endif()
list(APPEND PLI_SOURCES ${PLI_PLATFORM_SRC})

# Format every platform TU, not only the host-selected one.
set(PLI_PLATFORM_ALL_SRCS
  src/platform/windows/pli_platform.cpp
  src/platform/posix/pli_platform.cpp
  src/platform/unsupported/pli_platform.cpp
  src/platform/windows/stubs.cpp)

# P2: MLIR canary dialect sources (compiled only with PLI_ENABLE_MLIR=ON).
# The canary is a synthetic operation that exercises the full MLIR pipeline
# without lowering any W1-W5 PL/I operation.
if(PLI_ENABLE_MLIR)
  set(LLVM_TARGET_DEFINITIONS src/mlir/pli_dialect.td)
  mlir_tablegen(PliDialect.h.inc -gen-dialect-decls -dialect=pli
    EXTRA_INCLUDES ${MLIR_INCLUDE_DIRS} ${LLVM_INCLUDE_DIRS})
  mlir_tablegen(PliDialect.cpp.inc -gen-dialect-defs -dialect=pli
    EXTRA_INCLUDES ${MLIR_INCLUDE_DIRS} ${LLVM_INCLUDE_DIRS})
  mlir_tablegen(PliOps.h.inc -gen-op-decls -dialect=pli
    EXTRA_INCLUDES ${MLIR_INCLUDE_DIRS} ${LLVM_INCLUDE_DIRS})
  mlir_tablegen(PliOps.cpp.inc -gen-op-defs -dialect=pli
    EXTRA_INCLUDES ${MLIR_INCLUDE_DIRS} ${LLVM_INCLUDE_DIRS})
  add_library(pli_mlir STATIC
    src/mlir/PliDialect.cpp
    src/mlir/PliLowering.cpp
    src/mlir/PliMlirCanary.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/PliDialect.h.inc
    ${CMAKE_CURRENT_BINARY_DIR}/PliOps.h.inc
    ${CMAKE_CURRENT_BINARY_DIR}/PliDialect.cpp.inc
    ${CMAKE_CURRENT_BINARY_DIR}/PliOps.cpp.inc)
   target_include_directories(pli_mlir PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${MLIR_INCLUDE_DIRS})
  # MLIR shared library provides all needed MLIR symbols (MLIR_LINK_MLIR_DYLIB=1).
  target_link_libraries(pli_mlir PUBLIC MLIR)
  target_compile_features(pli_mlir PRIVATE cxx_std_20)
endif()

# Split runtime: portable TUs (pure standard C, no platform branches) embed as
# pli_runtime.bc; the platform TU (host calls behind pli_rt_plat.h) embeds as
# pli_rtplat.bc and is swappable via --rt-platform. RT_SRCS stays the union
# for the quality-gate source lists below.
set(RT_PORTABLE_SRCS
  runtime/rt_core.c runtime/rt_stream.c runtime/rt_string.c
  runtime/rt_math.c runtime/rt_mathport.c runtime/rt_cond.c
  runtime/rt_storage.c runtime/rt_get.c runtime/rt_file.c
  runtime/rt_edit.c runtime/rt_task.c runtime/rt_sync.c
  runtime/rt_input.c runtime/rt_fbroker.c
  runtime/rt_sched.c
  runtime/rt_crypto.c runtime/rt_encoding.c runtime/rt_datetime.c)
# Platform TU + fiber backend are selected below from PLI_TARGET_TRIPLE, after
# the toolchain has reported it: the bitcode is compiled for that triple, so
# the assembly must match the triple, not a host guess (on Windows ARM64 an
# x64 clang stash reports x86_64 while CMAKE_SYSTEM_PROCESSOR says ARM64).
# Bitcode embeds must rebuild when any runtime header changes (the .c TUs
# all include pli_rt.h -> pli_rt_state.h -> pli_rt_plat.h; without this a
# header-only fix leaves stale .bc embedded in the binary).
set(RT_HEADERS
  ${CMAKE_SOURCE_DIR}/runtime/pli_rt.h
  ${CMAKE_SOURCE_DIR}/runtime/pli_rt_state.h
  ${CMAKE_SOURCE_DIR}/runtime/platform/pli_rt_plat.h
  ${CMAKE_SOURCE_DIR}/runtime/platform/windows/pli_rt_plat.h
  ${CMAKE_SOURCE_DIR}/runtime/platform/posix/pli_rt_plat.h
  ${CMAKE_SOURCE_DIR}/runtime/pli_rt_abi.def
  ${CMAKE_SOURCE_DIR}/runtime/rt_sync.h
  ${CMAKE_SOURCE_DIR}/runtime/rt_sched.h
  ${CMAKE_SOURCE_DIR}/runtime/rt_fiber.h
  ${CMAKE_SOURCE_DIR}/runtime/pli_wide128.h)

# lld detection (ADR-225): in-process lld is the only link; missing lld is a
# hard configure error. Prerequisite: stock brew `llvm` ships no lld; fail
# configure with install hint.
# Check both the LLVM prefix and the separate lld formula (brew install lld).
find_path(LLD_INCLUDE_DIR lld/Common/Driver.h
  PATHS ${LLVM_INCLUDE_DIRS} /opt/homebrew/opt/lld/include
  NO_DEFAULT_PATH)
if(NOT LLD_INCLUDE_DIR)
  # Try to find lld cmake config to get its include dir
  # (LLDConfig.cmake sets LLD_INCLUDE_DIRS, uppercase).
  find_package(lld QUIET)
  if(LLD_INCLUDE_DIRS)
    set(LLD_INCLUDE_DIR ${LLD_INCLUDE_DIRS})
  elseif(lld_INCLUDE_DIRS)
    set(LLD_INCLUDE_DIR ${lld_INCLUDE_DIRS})
  endif()
endif()
if(NOT LLD_INCLUDE_DIR)
  message(FATAL_ERROR "lld headers not found. Install lld (e.g., 'brew install lld') and ensure LLVM_DIR points to an LLVM with lld.")
endif()
message(STATUS "lld headers found: ${LLD_INCLUDE_DIR}")

# Find lld library directory (Homebrew puts dylibs in /opt/homebrew/opt/lld/lib)
# Link directly against the dynamic libraries using full paths
set(LLD_ROOT "" CACHE PATH "Path to lld installation root")
if(LLD_ROOT)
  list(APPEND CMAKE_PREFIX_PATH ${LLD_ROOT})
endif()
# A static toolchain must find its own static lld archives, not a previously
# cached shared lld from another prefix (mixing crashes the LTO link).
if(PLI_LLVM_STATIC_PREFIX)
  unset(LLD_ELF_LIB CACHE)
  unset(LLD_MACHO_LIB CACHE)
  unset(LLD_COFF_LIB CACHE)
  unset(LLD_MINGW_LIB CACHE)
  unset(LLD_COMMON_LIB CACHE)
endif()
find_library(LLD_ELF_LIB NAMES lldELF
  HINTS ${PLI_LLVM_STATIC_PREFIX}/lib ${LLVM_LIBRARY_DIRS} ${LLD_DIR}
  PATHS ${LLVM_INCLUDE_DIRS} /opt/homebrew/opt/lld/lib)
find_library(LLD_MACHO_LIB NAMES lldMachO
  HINTS ${PLI_LLVM_STATIC_PREFIX}/lib ${LLVM_LIBRARY_DIRS} ${LLD_DIR}
  PATHS ${LLVM_INCLUDE_DIRS} /opt/homebrew/opt/lld/lib)
find_library(LLD_COFF_LIB NAMES lldCOFF
  HINTS ${PLI_LLVM_STATIC_PREFIX}/lib ${LLVM_LIBRARY_DIRS} ${LLD_DIR}
  PATHS ${LLVM_INCLUDE_DIRS} /opt/homebrew/opt/lld/lib)
find_library(LLD_MINGW_LIB NAMES lldMinGW
  HINTS ${PLI_LLVM_STATIC_PREFIX}/lib ${LLVM_LIBRARY_DIRS} ${LLD_DIR}
  PATHS ${LLVM_INCLUDE_DIRS} /opt/homebrew/opt/lld/lib)
find_library(LLD_COMMON_LIB NAMES lldCommon
  HINTS ${PLI_LLVM_STATIC_PREFIX}/lib ${LLVM_LIBRARY_DIRS} ${LLD_DIR}
  PATHS ${LLVM_INCLUDE_DIRS} /opt/homebrew/opt/lld/lib)
# ADR-225: in-process lld is the ONLY link — every lld driver library is a
# hard requirement (the old soft gate + clang fallback are gone).
# ADR-227 adds the MinGW driver (vendored-mingw sysroot links need it).
# ADR-396: the Mach-O driver was assumed macOS-only, but the pinned static LLVM
# ships lldMachO on every host (Windows included). It is therefore a build
# capability, not a per-OS constant: enable it where present so any host can
# cross-link macOS, and keep working (without the driver) where absent.
foreach(_lld_lib LLD_ELF_LIB LLD_COFF_LIB LLD_MINGW_LIB LLD_COMMON_LIB)
  if(NOT ${_lld_lib} OR "${${_lld_lib}}" MATCHES "-NOTFOUND$")
    message(FATAL_ERROR "in-process link requires ${_lld_lib} (install lld for your LLVM)")
  endif()
endforeach()
set(PLI_HAVE_LLD 1)
set(LLD_LIBRARIES ${LLD_ELF_LIB} ${LLD_COFF_LIB} ${LLD_MINGW_LIB} ${LLD_COMMON_LIB})
set(PLI_HAVE_LLD_MACHO 0)
if(LLD_MACHO_LIB AND NOT "${LLD_MACHO_LIB}" MATCHES "-NOTFOUND$")
  set(PLI_HAVE_LLD_MACHO 1)
  list(APPEND LLD_LIBRARIES ${LLD_MACHO_LIB})
endif()
message(STATUS "lld libraries: ${LLD_LIBRARIES}")

add_library(pli_rules STATIC ${CMAKE_BINARY_DIR}/rules.cpp)
target_include_directories(pli_rules PUBLIC ${CMAKE_SOURCE_DIR}/src)

# Embedded version for `pli version` (Go/Zig style build info).
execute_process(COMMAND git describe --tags --always --dirty
  OUTPUT_VARIABLE PLI_VERSION OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT PLI_VERSION)
  set(PLI_VERSION "unknown")
endif()

add_executable(pli ${PLI_SOURCES})
if(MSVC)
  target_link_options(pli PRIVATE /STACK:16777216)
endif()
target_include_directories(pli PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_BINARY_DIR})
# LLVM/Clang/lld headers as SYSTEM to suppress their warnings under -Werror.
# LLD_INCLUDE_DIR is found above but is not part of LLVM_INCLUDE_DIRS: brew
# ships the lld headers in the separate lld formula, so without it codegen.cpp
# cannot find lld/Common/Driver.h.
target_include_directories(pli SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS}
                           ${LLD_INCLUDE_DIR})

# On Windows, clang (for bitcode gen) and clang-cl (for the driver) both need
# explicit -isystem/-imsvc flags for VC and Windows SDK include dirs, since
# neither reads the INCLUDE environment variable like cl.exe does.
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  # Probe VC include dir, preferring VCToolsInstallDir env var, then
  # scanning installed MSVC versions for xutility.
  set(_pli_vc_include "")
  if(DEFINED ENV{VCToolsInstallDir})
    set(_pli_vc_env_include "$ENV{VCToolsInstallDir}/include")
    if(EXISTS "${_pli_vc_env_include}/xutility")
      set(_pli_vc_include "${_pli_vc_env_include}")
    endif()
  endif()
  if(NOT _pli_vc_include)
    # Scan installed MSVC versions (directories like 14.39.33519) and pick
    # the newest one that has xutility.
    file(GLOB _pli_vc_dirs
      "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/*/include"
      "C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/MSVC/*/include")
    set(_pli_vc_best "")
    foreach(_dir ${_pli_vc_dirs})
      if(EXISTS "${_dir}/xutility")
        # Version string is the parent dir name; lexicographic compare works
        # because MSVC versions are zero-padded (14.39.33519 > 14.36.32532).
        get_filename_component(_dir_ver "${_dir}" DIRECTORY)
        get_filename_component(_dir_ver "${_dir_ver}" NAME)
        if(NOT _pli_vc_best OR _dir_ver VERSION_GREATER _pli_vc_best_ver)
          set(_pli_vc_best "${_dir}")
          set(_pli_vc_best_ver "${_dir_ver}")
        endif()
      endif()
    endforeach()
    if(_pli_vc_best)
      set(_pli_vc_include "${_pli_vc_best}")
    endif()
  endif()
  find_path(_pli_windows_sdk_um NAMES windows.h
    HINTS "C:/Program Files (x86)/Windows Kits/10/include/*/um"
    NO_DEFAULT_PATH)
  find_path(_pli_windows_sdk_shared NAMES winapifamily.h
    HINTS "C:/Program Files (x86)/Windows Kits/10/include/*/shared"
    NO_DEFAULT_PATH)
  find_path(_pli_windows_sdk_ucrt NAMES stdio.h
    HINTS "C:/Program Files (x86)/Windows Kits/10/include/*/ucrt"
    NO_DEFAULT_PATH)
  set(_pli_include_dirs "")
  set(_pli_isystem_flags "")
  if(_pli_vc_include)
    list(APPEND _pli_include_dirs "${_pli_vc_include}")
    list(APPEND _pli_isystem_flags -isystem "${_pli_vc_include}")
    # The matching link libraries must come from the same toolset. Pairing a
    # newer MSVC STL header set with older CRT libs breaks constexpr mutexes
    # during static init (pli.exe access violation at startup).
    get_filename_component(_pli_vc_toolset_dir "${_pli_vc_include}" DIRECTORY)
  endif()
  if(_pli_windows_sdk_um)
    list(APPEND _pli_include_dirs "${_pli_windows_sdk_um}")
    list(APPEND _pli_isystem_flags -isystem "${_pli_windows_sdk_um}")
  endif()
  if(_pli_windows_sdk_shared)
    list(APPEND _pli_include_dirs "${_pli_windows_sdk_shared}")
    list(APPEND _pli_isystem_flags -isystem "${_pli_windows_sdk_shared}")
  endif()
  if(_pli_windows_sdk_ucrt)
    list(APPEND _pli_include_dirs "${_pli_windows_sdk_ucrt}")
    list(APPEND _pli_isystem_flags -isystem "${_pli_windows_sdk_ucrt}")
  endif()
  if(_pli_include_dirs)
    set(PLI_WINDOWS_INCLUDE_DIRS ${_pli_include_dirs})
    set(PLI_HOST_SYSROOT_FLAG ${_pli_isystem_flags})
    target_include_directories(pli SYSTEM PRIVATE ${_pli_include_dirs})
    message(STATUS "Windows SDK include dirs: ${_pli_include_dirs}")
  else()
    message(WARNING "No Windows SDK include dirs found; compilation may fail")
  endif()
endif()

# Get the default target triple from LLVM for consistent bitcode generation.
# Use clang (not CMAKE_C_COMPILER) for triple detection and bitcode generation
# since GCC doesn't support -print-effective-triple or -emit-llvm -target.
set(PLI_TARGET_TRIPLE "" CACHE STRING "Target triple for runtime bitcode generation")
if(NOT PLI_TARGET_TRIPLE)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Static-musl default: target musl so runtime bitcode and user programs
    # link against the embedded musl sysroot (no glibc dependency).
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
      set(PLI_TARGET_TRIPLE "aarch64-unknown-linux-musl")
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "riscv64")
      set(PLI_TARGET_TRIPLE "riscv64-unknown-linux-musl")
    else()
      set(PLI_TARGET_TRIPLE "x86_64-unknown-linux-musl")
    endif()
  else()
    execute_process(
      COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -print-effective-triple
      OUTPUT_VARIABLE PLI_HOST_TRIPLE
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(PLI_TARGET_TRIPLE ${PLI_HOST_TRIPLE})
  endif()
endif()
message(STATUS "Target triple for bitcode: ${PLI_TARGET_TRIPLE}")

# Platform runtime sources follow the target triple (see note above).
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(RT_PLAT_C "runtime/platform/windows/rt_plat.c")
  if(PLI_TARGET_TRIPLE MATCHES "^x86_64|^amd64")
    set(RT_FIBER_ASM_C "runtime/platform/windows/x86_64/rt_fiber_asm.c")
  elseif(PLI_TARGET_TRIPLE MATCHES "^aarch64|^arm64")
    set(RT_FIBER_ASM_C "runtime/platform/windows/aarch64/rt_fiber_asm.c")
  else()
    message(WARNING "pli: no fiber backend for Windows/${PLI_TARGET_TRIPLE}; tasking falls back to the OS-thread model")
    set(RT_FIBER_ASM_C "runtime/platform/unsupported/rt_fiber_asm.c")
  endif()
else()
  set(RT_PLAT_C "runtime/platform/posix/rt_plat.c")
  if(PLI_TARGET_TRIPLE MATCHES "^aarch64|^arm64")
    set(RT_FIBER_ASM_C "runtime/platform/posix/aarch64/rt_fiber_asm.c")
  elseif(PLI_TARGET_TRIPLE MATCHES "^x86_64|^amd64")
    set(RT_FIBER_ASM_C "runtime/platform/posix/x86_64/rt_fiber_asm.c")
  elseif(PLI_TARGET_TRIPLE MATCHES "^riscv64")
    set(RT_FIBER_ASM_C "runtime/platform/posix/riscv64/rt_fiber_asm.c")
  else()
    message(WARNING "pli: no fiber backend for ${CMAKE_SYSTEM_NAME}/${PLI_TARGET_TRIPLE}; tasking falls back to the OS-thread model")
    set(RT_FIBER_ASM_C "runtime/platform/unsupported/rt_fiber_asm.c")
  endif()
endif()
set(RT_PLATFORM_SRCS
  ${RT_PLAT_C}
  ${RT_FIBER_ASM_C})
set(RT_SRCS ${RT_PORTABLE_SRCS} ${RT_PLATFORM_SRCS})

# Build-time sysroot for macOS: the host-triple runtime compile needs
# -isysroot to find system headers (clang has no baked-in SDK). Probe stable
# locations; empty on other platforms.
if(APPLE)
  # Keep the first candidate this toolchain can actually link against, not
  # merely the first directory that exists: a Command Line Tools package newer
  # than the selected Xcode ships stubs naming architectures (arm64e.x1) the
  # linker rejects, which breaks every C-interop link the test suite runs.
  # Xcode first (xcode-select points there by default), CLT as the fallback.
  set(_pli_sdk "")
  set(_pli_sdk_fallback "")
  file(WRITE "${CMAKE_BINARY_DIR}/_pli_sdk_probe.c" "int main(void) { return 0; }\n")
  foreach(_sdk
      /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk
      /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk)
    if(NOT EXISTS "${_sdk}/usr/lib/libSystem.tbd")
      continue()
    endif()
    if(NOT _pli_sdk_fallback)
      set(_pli_sdk_fallback "${_sdk}")
    endif()
    # A trivial link is the property the tests need from the SDK.
    execute_process(
      COMMAND "${PLI_HOST_LLVM_TOOLS_DIR}/clang" -isysroot "${_sdk}"
              "${CMAKE_BINARY_DIR}/_pli_sdk_probe.c"
              -o "${CMAKE_BINARY_DIR}/_pli_sdk_probe"
      RESULT_VARIABLE _pli_sdk_rc OUTPUT_QUIET ERROR_QUIET)
    if(_pli_sdk_rc EQUAL 0)
      set(_pli_sdk "${_sdk}")
      break()
    endif()
  endforeach()
  if(NOT _pli_sdk)
    set(_pli_sdk "${_pli_sdk_fallback}")
  endif()
  if(_pli_sdk)
    set(PLI_HOST_SYSROOT_FLAG -isysroot ${_pli_sdk})
    # Tests shell out to the compiler's own clang for C helpers; on Darwin it
    # needs the SDK too, and reads it from SDKROOT.
    set(PLI_HOST_SDKROOT "${_pli_sdk}")
    message(STATUS "Host bitcode sysroot: ${_pli_sdk}")
  else()
    message(WARNING "No macOS SDK found; the host runtime bitcode may fail to compile")
    set(PLI_HOST_SYSROOT_FLAG "")
  endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  # clang (not clang-cl) is used for bitcode generation; reuse the same
  # Windows SDK include dirs found above via PLI_HOST_SYSROOT_FLAG.
  # PLI_HOST_SYSROOT_FLAG was already set by the Windows block above.
  if(NOT PLI_HOST_SYSROOT_FLAG)
    set(PLI_HOST_SYSROOT_FLAG "")
  endif()
else()
  set(PLI_HOST_SYSROOT_FLAG "")
endif()

# Cross-target platform blobs are optional: they only get embedded into `pli`
# when the target's system headers are available. Decide at configure time from
# the same clang cross-compile probe the build loop runs (whether <stdio.h>
# compiles for that target), so the blobs embed on the first build pass instead
# of requiring a bootstrap follow-up configure.
set(PLI_HAVE_LINUX_X86_64_RUNTIME 0)
set(PLI_HAVE_LINUX_AARCH64_RUNTIME 0)
set(PLI_HAVE_LINUX_RISCV64_RUNTIME 0)
set(PLI_HAVE_WINDOWS_X86_64_RUNTIME 0)
set(PLI_HAVE_WINDOWS_AARCH64_RUNTIME 0)
set(PLI_WINDOWS_MINGW_INCLUDE_DIR "" CACHE PATH "MinGW headers for Windows runtime bitcode")
# Default to the pinned headers fetched by build.sh on manual reconfigures.
if(NOT PLI_WINDOWS_MINGW_INCLUDE_DIR AND EXISTS "$ENV{HOME}/pli-mingw/generic-w64-mingw32/include/stdio.h")
  set(PLI_WINDOWS_MINGW_INCLUDE_DIR "$ENV{HOME}/pli-mingw/generic-w64-mingw32/include" CACHE PATH "MinGW headers for Windows runtime bitcode" FORCE)
endif()
option(PLI_REQUIRE_WINDOWS_RUNTIME "Require embedded Windows platform runtimes" OFF)

# Add explicit MinGW headers when a release host does not have native sysroots.
set(_cross_include_flags "")
set(_cross_probe_src ${CMAKE_BINARY_DIR}/_cross_probe.c)
file(WRITE ${_cross_probe_src} "#include <stdio.h>\nint main(void){return 0;}\n")
foreach(_cross_target IN ITEMS
        x86_64-unknown-linux-gnu aarch64-unknown-linux-gnu riscv64-unknown-linux-gnu
        x86_64-pc-windows-gnu aarch64-pc-windows-gnu)
  set(_cross_include_flags "")
  if(_cross_target MATCHES "windows" AND PLI_WINDOWS_MINGW_INCLUDE_DIR)
    list(APPEND _cross_include_flags -isystem "${PLI_WINDOWS_MINGW_INCLUDE_DIR}")
  endif()
  execute_process(
    COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -target ${_cross_target} -c ${_cross_probe_src}
            ${_cross_include_flags}
            -o ${CMAKE_BINARY_DIR}/_cross_probe_${_cross_target}.o
    RESULT_VARIABLE _cross_rc OUTPUT_QUIET ERROR_QUIET)
  if(_cross_rc EQUAL 0)
    if(_cross_target STREQUAL "x86_64-unknown-linux-gnu")
      set(PLI_HAVE_LINUX_X86_64_RUNTIME 1)
    elseif(_cross_target STREQUAL "aarch64-unknown-linux-gnu")
      set(PLI_HAVE_LINUX_AARCH64_RUNTIME 1)
    elseif(_cross_target STREQUAL "riscv64-unknown-linux-gnu")
      set(PLI_HAVE_LINUX_RISCV64_RUNTIME 1)
    elseif(_cross_target STREQUAL "x86_64-pc-windows-gnu")
      set(PLI_HAVE_WINDOWS_X86_64_RUNTIME 1)
    elseif(_cross_target STREQUAL "aarch64-pc-windows-gnu")
      set(PLI_HAVE_WINDOWS_AARCH64_RUNTIME 1)
    endif()
  endif()
endforeach()
if(PLI_REQUIRE_WINDOWS_RUNTIME AND
   (NOT PLI_HAVE_WINDOWS_X86_64_RUNTIME OR NOT PLI_HAVE_WINDOWS_AARCH64_RUNTIME))
  message(FATAL_ERROR
    "Windows platform runtimes are required; supply a valid PLI_WINDOWS_MINGW_INCLUDE_DIR")
endif()
# Vendored fallback: always embed the Linux x86_64 platform blob so
# cross-compilation to Linux works from hosts without Linux system headers
# (e.g. Windows, where clang -target x86_64-linux-gnu cannot find <stdio.h>).
# The prebuilt bitcode lives at
# runtime/platform/posix/vendored/x86_64-unknown-linux-gnu/pli_rtplat.bc.
if(NOT PLI_HAVE_LINUX_X86_64_RUNTIME)
  set(PLI_HAVE_LINUX_X86_64_RUNTIME 1)
  set(PLI_USE_VENDORED_LINUX_X86_64_RUNTIME 1)
endif()
# Vendored fallback for AArch64 Linux: same rationale as x86_64.
# The prebuilt bitcode lives at
# runtime/platform/posix/vendored/aarch64-unknown-linux-gnu/pli_rtplat.bc.
if(NOT PLI_HAVE_LINUX_AARCH64_RUNTIME)
  set(PLI_HAVE_LINUX_AARCH64_RUNTIME 1)
  set(PLI_USE_VENDORED_LINUX_AARCH64_RUNTIME 1)
endif()
# Vendored fallback for RISC-V64 Linux: same rationale as x86_64.
# The prebuilt bitcode lives at
# runtime/platform/posix/vendored/riscv64-unknown-linux-gnu/pli_rtplat.bc.
if(NOT PLI_HAVE_LINUX_RISCV64_RUNTIME)
  set(PLI_HAVE_LINUX_RISCV64_RUNTIME 1)
  set(PLI_USE_VENDORED_LINUX_RISCV64_RUNTIME 1)
endif()

target_compile_definitions(pli PRIVATE
  PLI_VERSION="${PLI_VERSION}"
  PLI_LLVM_VERSION="${LLVM_PACKAGE_VERSION}"
  PLI_HAVE_LLD=${PLI_HAVE_LLD}
  PLI_TARGETS_TO_BUILD="host"
  PLI_TARGET_TRIPLE="${PLI_TARGET_TRIPLE}"
  PLI_HAVE_LINUX_X86_64_RUNTIME=${PLI_HAVE_LINUX_X86_64_RUNTIME}
  PLI_HAVE_LINUX_AARCH64_RUNTIME=${PLI_HAVE_LINUX_AARCH64_RUNTIME}
  PLI_HAVE_LINUX_RISCV64_RUNTIME=${PLI_HAVE_LINUX_RISCV64_RUNTIME}
  PLI_HAVE_WINDOWS_X86_64_RUNTIME=${PLI_HAVE_WINDOWS_X86_64_RUNTIME}
  PLI_HAVE_WINDOWS_AARCH64_RUNTIME=${PLI_HAVE_WINDOWS_AARCH64_RUNTIME}
  PLI_HAVE_LLD_MACHO=${PLI_HAVE_LLD_MACHO})

# P2: wire MLIR canary library into pli when MLIR is enabled.
if(PLI_ENABLE_MLIR)
  target_compile_definitions(pli PRIVATE PLI_ENABLE_MLIR)
  target_link_libraries(pli PRIVATE pli_mlir)
  # pli_mlir is PUBLIC-linked, so MLIR_INCLUDE_DIRS propagates transitively.
endif()

# Link LLVM components needed for in-process codegen + linking.
#
# ONE LLVM instance, or the in-process LTO link crashes. A shared lld brings
# the shared libLLVM with it, and the compiler's own symbols must come from
# that same instance: LLVM's weak template instantiations coalesce across the
# two, so lld ends up calling the executable's copy of
# AnalysisManager<Module>::getResultImpl with the dylib's objects, and the
# proxy pointer it loads is garbage (SIGSEGV in the LTO link). The hermetic
# static toolchain has a static lld and a static LLVM, so it keeps the
# component archives; everything else links the shared libLLVM, which exports
# the C++ API the compiler uses.
set(PLI_SHARED_LLVM_LINK OFF)
if(LLVM_LINK_LLVM_DYLIB)
  set(PLI_SHARED_LLVM_LINK ON)
endif()
if(LLD_ELF_LIB)
  get_filename_component(_lld_ext "${LLD_ELF_LIB}" EXT)
  if(_lld_ext MATCHES "\\.(so|dylib)")
    set(PLI_SHARED_LLVM_LINK ON) # a shared lld drags the shared libLLVM in
  endif()
endif()
if(PLI_LLVM_STATIC_PREFIX)
  # Pure-static by construction: no libLLVM.so exists there, and mixing the
  # shared lib with static component archives is the crash this guards.
  set(PLI_SHARED_LLVM_LINK OFF)
endif()

# Linux default: fully static musl — pli needs only the kernel at runtime.
# Requires PLI_LLVM_STATIC_PREFIX (static LLVM archives) and a musl sysroot.
# Windows (/MT static CRT) and macOS are untouched by this block.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  if(PLI_SHARED_LLVM_LINK)
    message(FATAL_ERROR "pli on Linux links fully static against musl; static LLVM archives are required (set PLI_LLVM_STATIC_PREFIX). Distro shared libLLVM cannot be part of a -static final link.")
  endif()
  if(NOT PLI_LLVM_STATIC_PREFIX)
    message(FATAL_ERROR "PLI_LLVM_STATIC_PREFIX is required for static-musl Linux builds (source-built LLVM 23, X86+AArch64+RISCV archives)")
  endif()
  # PLI_MUSL_ROOT: optional override for a non-standard musl sysroot prefix
  # (must contain lib/libc.a and include/). Auto-detect Debian/Ubuntu layout.
  set(PLI_MUSL_ROOT "" CACHE PATH "musl sysroot prefix for static-musl Linux builds")
  set(PLI_GCC_TOOLCHAIN "" CACHE PATH "Optional GCC installation prefix for cross builds")
  set(_pli_gcc_toolchain_flag "")
  if(PLI_GCC_TOOLCHAIN)
    set(_pli_gcc_toolchain_flag "--gcc-toolchain=${PLI_GCC_TOOLCHAIN}")
  endif()
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
    set(_musl_arch "aarch64")
  elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "riscv64")
    set(_musl_arch "riscv64")
  else()
    set(_musl_arch "x86_64")
  endif()
  # Preserve an explicit cross triple so its GCC installation remains selected.
  set(_pli_musl_target "${_musl_arch}-linux-musl")
  if(CMAKE_CXX_COMPILER_TARGET)
    set(_pli_musl_target "${CMAKE_CXX_COMPILER_TARGET}")
  endif()
  set(_musl_libc "")
  if(PLI_MUSL_ROOT)
    if(EXISTS "${PLI_MUSL_ROOT}/lib/libc.a")
      set(_musl_libc "${PLI_MUSL_ROOT}/lib/libc.a")
    endif()
  else()
    # Debian/Ubuntu musl-dev: /usr/lib/x86_64-linux-musl/libc.a
    foreach(_arch x86_64 aarch64 riscv64)
      if(EXISTS "/usr/lib/${_arch}-linux-musl/libc.a")
        set(_musl_libc "/usr/lib/${_arch}-linux-musl/libc.a")
        set(_musl_arch "${_arch}")
        break()
      endif()
    endforeach()
  endif()
  if(NOT _musl_libc)
    message(FATAL_ERROR "No musl libc.a found. Install musl-dev (provides /usr/lib/x86_64-linux-musl/libc.a) or set PLI_MUSL_ROOT.")
  endif()
  if(PLI_MUSL_ROOT)
    target_compile_options(pli PRIVATE --target=${_pli_musl_target} ${_pli_gcc_toolchain_flag} --sysroot=${PLI_MUSL_ROOT})
    target_link_options(pli PRIVATE --target=${_pli_musl_target} ${_pli_gcc_toolchain_flag} --sysroot=${PLI_MUSL_ROOT} -static)
    # Propagate sysroot to runtime bitcode compilation so musl headers are found.
    set(PLI_HOST_SYSROOT_FLAG "--sysroot=${PLI_MUSL_ROOT}")
  else()
    target_compile_options(pli PRIVATE --target=${_pli_musl_target} ${_pli_gcc_toolchain_flag})
    target_link_options(pli PRIVATE --target=${_pli_musl_target} ${_pli_gcc_toolchain_flag} -static)
  endif()
  message(STATUS "pli: static-musl Linux build (musl libc: ${_musl_libc})")
endif()

if(PLI_SHARED_LLVM_LINK AND TARGET LLVM)
  # The dylib carries its own zlib/zstd; naming them here would need a
  # keg-only path on macOS. A *static* lld, though, is an archive with its own
  # zlib references (deflate), which the shared dylib does not export: name
  # zlib and zstd when the lld libraries are the static ones. Apple keeps its
  # keg-only zlib out of the default search path, so it is left alone.
  set(llvm_libs_core LLVM)
  set(llvm_libs_mc "")
  if(LLD_ELF_LIB AND NOT APPLE)
    get_filename_component(_lld_elf_ext "${LLD_ELF_LIB}" EXT)
    if(NOT _lld_elf_ext MATCHES "\\.(so|dylib)")
      list(APPEND llvm_libs_core z zstd)
    endif()
  endif()
else()
  # Core/IR (superset of the old `core irreader support linker` set).
  # ProfileData: profile reader used by the in-process LTO link pipeline.
  llvm_map_components_to_libnames(llvm_libs_core
    Core IRReader Support BitReader BitWriter Linker ProfileData)
  # MC/Target: the distro prefix builds all targets (initializeAllTargets()
  # needs them all); the hermetic static prefix builds X86+AArch64 (plus RISCV
  # on Linux), so map only what LLVM_TARGETS_TO_BUILD provides — other --triple
  # values already diagnose "no target" at TargetMachine creation.
  if(PLI_LLVM_STATIC_PREFIX)
    set(_pli_static_riscv_comps "")
    if("RISCV" IN_LIST LLVM_TARGETS_TO_BUILD)
      list(APPEND _pli_static_riscv_comps
        RISCVCodeGen RISCVAsmParser RISCVDisassembler RISCVDesc RISCVInfo)
    endif()
    llvm_map_components_to_libnames(llvm_libs_mc
      MC MCParser MCDisassembler Object BinaryFormat TargetParser AsmParser AsmPrinter
      CodeGen SelectionDAG GlobalISel Option
      X86CodeGen X86AsmParser X86Disassembler X86Desc X86Info
      AArch64CodeGen AArch64AsmParser AArch64Disassembler AArch64Desc AArch64Info
      ${_pli_static_riscv_comps}
      WindowsManifest WindowsDriver LibDriver
      Passes LTO DTLTO)
  else()
    llvm_map_components_to_libnames(llvm_libs_mc
      MC MCParser MCDisassembler Object BinaryFormat TargetParser AsmParser AsmPrinter
      CodeGen SelectionDAG GlobalISel Option
      X86CodeGen X86AsmParser X86Disassembler X86Desc X86Info
      AArch64CodeGen AArch64AsmParser AArch64Disassembler AArch64Desc AArch64Info
      ARM ARMAsmParser ARMCodeGen ARMDesc ARMDisassembler ARMInfo
      BPF BPFAsmParser BPFCodeGen BPFDesc BPFDisassembler BPFInfo
      WebAssembly WebAssemblyAsmParser WebAssemblyCodeGen WebAssemblyDesc
      WebAssemblyDisassembler WebAssemblyInfo
      NVPTX NVPTXCodeGen NVPTXDesc NVPTXInfo
      RISCV RISCVAsmParser RISCVCodeGen RISCVDesc RISCVInfo
      WindowsManifest WindowsDriver LibDriver
      Passes LTO DTLTO)
  endif()
endif()
# lld
llvm_map_components_to_libnames(llvm_libs_lld
  lldELF lldMachO lldCOFF lldMinGW lldCommon)

# Use dynamically found lld libraries if available
if(LLD_LIBRARIES AND NOT "${LLD_LIBRARIES}" STREQUAL "lldELF lldMachO lldCOFF lldMinGW lldCommon lldDriver")
  set(llvm_libs_lld ${LLD_LIBRARIES})
endif()

# Static-prefix CRT audit (Windows). The hermetic stash is built MultiThreaded
# (CMAKE_MSVC_RUNTIME_LIBRARY=/MT in build_llvm_static.sh); the Windows flow
# requires it (CMakeLists MSVC_RUNTIME_LIBRARY, lines ~550). A single /MD
# archive dropped into the prefix (installed e.g. by a hand-rolled LLVM build
# with CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL over the same prefix) makes
# the link fail with ~30 unresolved __std_* vectorized-algorithm symbols plus
# __imp_* dynamic-CRT thunks — hours to diagnose the first time. Refusing at
# configure time costs seconds; fail with the offending files and the remedy.
if(CMAKE_SYSTEM_NAME STREQUAL "Windows" AND PLI_LLVM_STATIC_PREFIX)
  set(_pli_crt_bad "")
  foreach(_pli_lib ${llvm_libs_core} ${llvm_libs_mc} ${llvm_libs_lld}
      clangFrontend clangParse clangLex clangBasic clangAST)
    set(_pli_crt_path "")
    if(TARGET "${_pli_lib}")
      get_target_property(_pli_crt_path "${_pli_lib}" IMPORTED_LOCATION)
      if(_pli_crt_path MATCHES ".*-NOTFOUND$")
        set(_pli_crt_path "")
      endif()
    endif()
    if(NOT _pli_crt_path AND EXISTS "${_pli_lib}")
      set(_pli_crt_path "${_pli_lib}")
    endif()
    if(NOT _pli_crt_path)
      set(_pli_crt_candidate "${PLI_LLVM_STATIC_PREFIX}/lib/${_pli_lib}.lib")
      if(EXISTS "${_pli_crt_candidate}")
        set(_pli_crt_path "${_pli_crt_candidate}")
      endif()
    endif()
    if(NOT _pli_crt_path)
      continue() # external extras (z, compiler-rt builtins) carry a different contract
    endif()
    # Archive directives live in later member headers behind NUL bytes, where
    # file(READ) truncates (it stops at the first NUL). file(STRINGS) ignores
    # the binary payload and extracts the directive strings reliably.
    file(STRINGS "${_pli_crt_path}" _pli_crt_directives REGEX "/DEFAULTLIB:")
    # cl emits /DEFAULTLIB:"LIBCMT" (quoted, mixed case: libcpmt survives as
    # /DEFAULTLIB:"libcpmt"), while clang-cl+lld archives carry the .lib
    # spelled form (/DEFAULTLIB:msvcrt.lib). Normalize case, then scan both
    # spellings for the static (LIBCMT/LIBCPMT) and dynamic (MSVCRT/MSVCPRT)
    # CRT names.
    string(TOUPPER "${_pli_crt_directives}" _pli_crt_directives)
    set(_pli_crt_static FALSE)
    set(_pli_crt_dynamic FALSE)
    foreach(_pli_needle
        "/DEFAULTLIB:\"LIBCMT\"" "/DEFAULTLIB:\"LIBCPMT\""
        "/DEFAULTLIB:LIBCMT.LIB" "/DEFAULTLIB:LIBCPMT.LIB")
      string(FIND "${_pli_crt_directives}" "${_pli_needle}" _pli_idx)
      if(NOT _pli_idx EQUAL -1)
        set(_pli_crt_static TRUE)
        break()
      endif()
    endforeach()
    foreach(_pli_needle
        "/DEFAULTLIB:\"MSVCRT\"" "/DEFAULTLIB:\"MSVCPRT\""
        "/DEFAULTLIB:MSVCRT.LIB" "/DEFAULTLIB:MSVCPRT.LIB")
      string(FIND "${_pli_crt_directives}" "${_pli_needle}" _pli_idx)
      if(NOT _pli_idx EQUAL -1)
        set(_pli_crt_dynamic TRUE)
        break()
      endif()
    endforeach()
    unset(_pli_crt_directives)
    if(_pli_crt_dynamic AND NOT _pli_crt_static)
      list(APPEND _pli_crt_bad "${_pli_crt_path}")
    endif()
  endforeach()
  if(_pli_crt_bad)
    list(JOIN _pli_crt_bad "\n    " _pli_crt_bad_txt)
    message(FATAL_ERROR
      "Mixed-CRT libraries inside the static LLVM prefix:\n"
      "    ${_pli_crt_bad_txt}\n"
      "The Windows link needs every library MultiThreaded (LIBCMT/libcpmt); "
      "these only reference the dynamic CRT (MSVCRT/msvcprt). The link will "
      "fail with unresolved __std_* vectorized-<algorithm> symbols and __imp_* "
      "CRT thunks.\n"
      "Remedy: re-extract the pinned toolchain "
      "(scripts/fetch_llvm_static.ps1 -Prefix <prefix>); if you rebuild LLVM "
      "by hand, pass -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded.")
  endif()
endif()

# Use Clang imported targets directly
target_link_libraries(pli PRIVATE pli_rules
  ${llvm_libs_lld} ${llvm_libs_mc} ${llvm_libs_core}
  clangFrontend clangParse clangLex clangBasic clangAST)

# P2: link MLIR targets when MLIR is enabled.
if(PLI_ENABLE_MLIR)
  target_link_libraries(pli PRIVATE pli_mlir)
endif()

# compiler-rt provides __divti3 (128-bit division) needed for i128 arithmetic
# on Windows where the CRT doesn't include it.
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  string(REGEX REPLACE "^([0-9]+)\\..*" "\\1" _LLVM_MAJOR "${LLVM_PACKAGE_VERSION}")
  # Prebuilt LLVM installs builtins under lib/clang/<ver>/lib/windows; the
  # standalone compiler-rt build in the hermetic stash installs under lib/windows.
  find_file(CLANG_RT_BUILTINS
    NAMES clang_rt.builtins-x86_64.lib clang_rt.builtins-aarch64.lib
    HINTS ${CMAKE_PREFIX_PATH}/lib/clang/${_LLVM_MAJOR}/lib/windows
          ${CMAKE_PREFIX_PATH}/lib/windows)
  if(CLANG_RT_BUILTINS)
    message(STATUS "compiler-rt builtins: ${CLANG_RT_BUILTINS}")
    # Pass as a bare library name; resolved via /LIBPATH
    # (pli-deps/lib/windows added to target_link_directories above).
    get_filename_component(_pli_clang_rt_name "${CLANG_RT_BUILTINS}" NAME)
    target_link_libraries(pli PRIVATE "${_pli_clang_rt_name}")
  else()
    message(WARNING "compiler-rt builtins not found (clang_rt.builtins) — 128-bit division may fail to link")
  endif()
endif()

# clang-cl + lld-link: CMake doesn't auto-detect MSVC C++ stdlib (IMPLICIT_LINK_LIBRARIES is empty).
# The prebuilt LLVM 23 libraries use /MT (static CRT), so pli must use /MT too to avoid
# RuntimeLibrary mismatch (MT_StaticRelease vs MD_DynamicRelease).
if(CMAKE_SYSTEM_NAME STREQUAL "Windows" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  set_property(TARGET pli PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
  # CMake already invokes lld-link.exe directly for the clang-cl+Ninja link
  # (see CMAKE_LINKER); passing -fuse-ld=lld here would forward a driver-only
  # flag to lld-link ("ignoring unknown argument"). User programs link
  # in-process through lld (ADR-225), never through a clang driver.
  # /DEFAULTLIB:libcmt.lib pulls in the MT-variant CRT (provides ___chkstk_ms, etc.)
  # without a RuntimeLibrary mismatch. libcpmt.lib provides the C++ stdlib
  # __std_* algorithm symbols expected by the prebuilt LLVM/lld libs. MSVC libs
  # must come after LLVM/lld libs on the link line.
  target_link_options(pli PRIVATE /DEFAULTLIB:libcmt.lib)
  # lld-link (COFF) doesn't read the LIB env var; pass the VC and Windows SDK
  # lib dirs explicitly so libcpmt.lib and kernel32.lib etc. are found. The
  # library subtree is per-architecture: arm64 on an ARM64 host, x64 else.
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64|arm64")
    set(_pli_win_lib_arch "arm64")
  else()
    set(_pli_win_lib_arch "x64")
  endif()
  if(_pli_vc_toolset_dir AND EXISTS "${_pli_vc_toolset_dir}/lib/${_pli_win_lib_arch}")
    # Use the libs from the same toolset as the selected headers.
    target_link_directories(pli PRIVATE "${_pli_vc_toolset_dir}/lib/${_pli_win_lib_arch}")
  elseif(DEFINED ENV{VCToolsInstallDir} AND EXISTS "$ENV{VCToolsInstallDir}/lib/${_pli_win_lib_arch}")
    target_link_directories(pli PRIVATE "$ENV{VCToolsInstallDir}/lib/${_pli_win_lib_arch}")
  else()
    # Fallback: pick the newest installed toolset, not the first glob result.
    file(GLOB _vc_toolset_dirs
      "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/*/lib/${_pli_win_lib_arch}"
      "C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/MSVC/*/lib/${_pli_win_lib_arch}")
    set(_vc_best "")
    foreach(_vc_lib_dir ${_vc_toolset_dirs})
      # .../<version>/lib/<arch> -> <version>
      get_filename_component(_vc_ver "${_vc_lib_dir}" DIRECTORY)
      get_filename_component(_vc_ver "${_vc_ver}" DIRECTORY)
      get_filename_component(_vc_ver "${_vc_ver}" NAME)
      if(NOT _vc_best OR _vc_ver VERSION_GREATER _vc_best_ver)
        set(_vc_best "${_vc_lib_dir}")
        set(_vc_best_ver "${_vc_ver}")
      endif()
    endforeach()
    if(_vc_best)
      target_link_directories(pli PRIVATE "${_vc_best}")
    endif()
  endif()
  # Force inclusion of embedded runtime symbols (otherwise lld-link drops them
  # as they are only referenced within the same object file).
target_link_options(pli PRIVATE
    /INCLUDE:pli_embedded_runtime_bc
    /INCLUDE:pli_embedded_runtime_bc_len
    /INCLUDE:pli_embedded_rtplat_bc
    /INCLUDE:pli_embedded_rtplat_bc_len)
if(PLI_HAVE_LINUX_X86_64_RUNTIME)
  target_link_options(pli PRIVATE
    /INCLUDE:pli_embedded_rtplat_bc_x86_64_unknown_linux_gnu
    /INCLUDE:pli_embedded_rtplat_bc_x86_64_unknown_linux_gnu_len)
endif()
if(PLI_HAVE_LINUX_AARCH64_RUNTIME)
  target_link_options(pli PRIVATE
    /INCLUDE:pli_embedded_rtplat_bc_aarch64_unknown_linux_gnu
    /INCLUDE:pli_embedded_rtplat_bc_aarch64_unknown_linux_gnu_len)
endif()
if(PLI_HAVE_LINUX_RISCV64_RUNTIME)
  target_link_options(pli PRIVATE
    /INCLUDE:pli_embedded_rtplat_bc_riscv64_unknown_linux_gnu
    /INCLUDE:pli_embedded_rtplat_bc_riscv64_unknown_linux_gnu_len)
endif()
if(PLI_HAVE_WINDOWS_X86_64_RUNTIME)
  target_link_options(pli PRIVATE
    /INCLUDE:pli_embedded_rtplat_bc_x86_64_pc_windows_gnu
    /INCLUDE:pli_embedded_rtplat_bc_x86_64_pc_windows_gnu_len)
endif()
if(PLI_HAVE_WINDOWS_AARCH64_RUNTIME)
  target_link_options(pli PRIVATE
    /INCLUDE:pli_embedded_rtplat_bc_aarch64_pc_windows_gnu
    /INCLUDE:pli_embedded_rtplat_bc_aarch64_pc_windows_gnu_len)
endif()
  # compiler-rt builtins (clang_rt.builtins-*.lib) are referenced as bare
  # library names on Windows; make sure lld-link finds them via /LIBPATH.
  if(PLI_LLVM_STATIC_PREFIX)
    target_link_directories(pli PRIVATE
      "${PLI_LLVM_STATIC_PREFIX}/lib"
      "${PLI_LLVM_STATIC_PREFIX}/lib/windows")
  endif()
  # zlib/zstd static libs (PLI_ZLIB_ROOT / PLI_ZSTD_ROOT) are referenced as
  # bare library names (z, zstd) in llvm_libs_core on Windows; make sure
  # lld-link finds them via /LIBPATH. Also search the static LLVM prefix
  # (pli-deps ships zstd_static.lib) as a fallback.
  if(PLI_ZLIB_ROOT)
    target_link_directories(pli PRIVATE "${PLI_ZLIB_ROOT}/lib")
  endif()
  if(PLI_ZSTD_ROOT)
    target_link_directories(pli PRIVATE "${PLI_ZSTD_ROOT}/lib")
  endif()
  if(PLI_LLVM_STATIC_PREFIX)
    target_link_directories(pli PRIVATE "${PLI_LLVM_STATIC_PREFIX}/lib")
  endif()
  foreach(_sdk_lib
      "C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22000.0/um/${_pli_win_lib_arch}"
      "C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22000.0/ucrt/${_pli_win_lib_arch}"
      "C:/Program Files (x86)/Windows Kits/NETFXSDK/4.8/lib/um/x64")
    if(EXISTS "${_sdk_lib}/kernel32.lib" OR EXISTS "${_sdk_lib}/ucrt.lib")
      target_link_directories(pli PRIVATE "${_sdk_lib}")
    endif()
  endforeach()
  target_link_libraries(pli PRIVATE
    kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib
    advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib)
  # Link the zlib/zstd imported targets so CMake passes their full paths to
  # lld-link (bare names z/zstd in llvm_libs_core would look for z.lib/zstd.lib,
  # but the actual files are zlibstatic.lib/zstd_static.lib).
  if(TARGET ZLIB::ZLIB)
    target_link_libraries(pli PRIVATE ZLIB::ZLIB)
  endif()
  if(TARGET zstd::libzstd_static)
    target_link_libraries(pli PRIVATE zstd::libzstd_static)
  endif()
  # MSVC STL helper stubs for symbols missing from VS 2022 14.39 local install
  # but expected by the prebuilt LLVM 23 Windows libraries (__std_remove_8, etc.)
  # Compiled from src/platform/windows/stl_stubs.c as part of the build. On CI runners,
  # libcpmt.lib also exports the __std_* helpers, causing duplicate symbols.
  # /FORCE:MULTIPLE keeps
  # the first definition (stl_stubs.c.obj comes before libcpmt.lib on the link
  # line), so the verified-compatible stubs win. libxml2_stubs.c is always
  # included (its symbols are never in libcpmt.lib).
  target_sources(pli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/windows/libxml2_stubs.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/windows/stl_stubs.c)
  set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/windows/stl_stubs.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/windows/libxml2_stubs.c PROPERTIES
    COMPILE_OPTIONS "-Wno-reserved-identifier;-Wno-missing-prototypes;-Wno-unsafe-buffer-usage;-Wno-unreachable-code-return;-Wno-declaration-after-statement;-Wno-unused-parameter")
  # /FORCE:MULTIPLE: allow duplicate __std_* symbols between stl_stubs.c and
  # libcpmt.lib; first definition (stubs) wins.
  target_link_options(pli PRIVATE /FORCE:MULTIPLE)
  message(STATUS "MSVC STL helper stubs: src/platform/windows/stl_stubs.c")
endif()

# Force-include lld + host target so their symbols survive static dead-stripping.
# Homebrew lld only provides dynamic libraries, so use those directly.
# (No whole-archive for lldMinGW: its static initializers crash pli at
# startup; the direct lld::mingw::link reference pulls what the link needs.
# Same for lldELF/lldCOFF on Windows — their static initializers crash too.)
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  target_link_options(pli PRIVATE
    -Wl,-force_load,${LLD_ELF_LIB}
    -Wl,-force_load,${LLD_MACHO_LIB}
    -Wl,-force_load,${LLD_COFF_LIB})
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  # No whole-archive: lldELF/lldCOFF static initializers crash on Windows
  target_link_options(pli PRIVATE)
else()
  target_link_options(pli PRIVATE
    -Wl,--whole-archive
    ${LLD_ELF_LIB}
    ${LLD_MACHO_LIB}
    ${LLD_COFF_LIB}
    -Wl,--no-whole-archive)
endif()

# Static C++ runtime for portability.
# Windows: pli itself uses /MT (MSVC_RUNTIME_LIBRARY=MultiThreaded, set above)
# to match the prebuilt LLVM 23 libs; user programs link against the dynamic
# CRT (see src/main.cpp linkCrtFlag).
# CRT selection is a per-target compile property, not a link option
# (passing /MD//MT to lld-link warns LNK4044), so no link options here.
if(APPLE)
  # Nothing additional needed on macOS.
elseif(WIN32)
  # libcpmt.lib is also on the link line via target_link_libraries (line ~825),
  # but lld-link processes static archives left-to-right: some LLVM libraries
  # that reference __std_count_trivial_* / _Thrd_sleep_for come AFTER it, so
  # those symbols stay undefined. Repeat it here so it is scanned last.
  target_link_libraries(pli PRIVATE libcpmt.lib)
else()
  target_link_options(pli PRIVATE -static-libstdc++ -static-libgcc)
endif()

# P2: optional MLIR support for the canary dialect spike. Off by default;
# an MLIR-enabled build must link against the matching LLVM/MLIR package.
option(PLI_ENABLE_MLIR "Build the experimental MLIR canary dialect (P2)" OFF)

# pli runtime (C11). One source per section so the link drops unused pieces
# (ADR-079); the sources feed only the embedded bitcode below — no archive or
# runtime.bc file is built or installed (single-binary distribution).

# Warnings: -Wall -Wextra on the C++ driver (pli_runtime is C11 with its own style).
# Use Clang compiler ID check FIRST: clang-cl defines the Clang ID but also
# sets MSVC=TRUE in CMake. We want -Wall -Wextra for clang-cl, not /W3.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_options(pli PRIVATE -Wall -Wextra -g)
  # Suppress stylistic warnings that are inherent to the codebase's LLVM-interop
  # style and would require massive refactoring to eliminate.
  target_compile_options(pli PRIVATE
    -Wno-c++98-compat -Wno-c++98-compat-pedantic
    -Wno-pre-c++14-compat -Wno-pre-c++17-compat
    -Wno-pre-c++20-compat-pedantic
    -Wno-padded
    -Wno-switch-enum -Wno-switch-default
    -Wno-missing-variable-declarations
    -Wno-unsafe-buffer-usage -Wno-unsafe-buffer-usage-in-libc-call
    -Wno-old-style-cast
    -Wno-zero-as-null-pointer-constant
    -Wno-sign-conversion -Wno-sign-compare
    -Wno-float-equal
    -Wno-shadow -Wno-shadow-field-in-constructor
    -Wno-shadow-uncaptured-local
    -Wno-unused-parameter -Wno-unused-variable
    -Wno-missing-field-initializers
    -Wno-nrvo
    -Wno-global-constructors -Wno-exit-time-destructors
    -Wno-comma
    -Wno-lifetime-safety-invalidation
    -Wno-lifetime-safety-cross-tu-suggestions
    -Wno-lifetime-safety-intra-tu-suggestions
    -Wno-lifetime-safety-intra-tu-constructor-suggestions
    -Wno-lifetime-safety-return-stack-addr-moved
    -Wno-deprecated-declarations
    -Wno-nonportable-system-include-path
    -Wno-unknown-argument
  )
  if(PLI_WERROR)
    target_compile_options(pli PRIVATE -Werror)
  endif()
elseif(MSVC)
  target_compile_options(pli PRIVATE /W3)
  if(PLI_WERROR)
    target_compile_options(pli PRIVATE /WX)
  endif()
endif()

# Match LLVM's RTTI setting. The hermetic static prefix is built with
# LLVM_ENABLE_RTTI=OFF, so those archives carry no typeinfo for LLVM's
# polymorphic classes; compiling the driver with RTTI on makes the linker
# demand symbols that were never emitted.
if(DEFINED LLVM_ENABLE_RTTI AND NOT LLVM_ENABLE_RTTI)
  if(MSVC)
    target_compile_options(pli PRIVATE /GR-)
  else()
    target_compile_options(pli PRIVATE -fno-rtti)
  endif()
endif()

# Cross-target platform blobs: the portable blob is now universal (single host
# build), so only the per-target platform TUs (fiber asm + seam + MinGW
# overrides) are built per target. Always generated (PLI_CROSS_BITCODE removed).
set(PLI_TARGETS "x86_64-unknown-linux-gnu;aarch64-unknown-linux-gnu;riscv64-unknown-linux-gnu;x86_64-pc-windows-gnu;aarch64-pc-windows-gnu")

foreach(target ${PLI_TARGETS})
  string(REPLACE "-" "_" target_suffix "_${target}")
  set(TARGET_BC_DIR ${CMAKE_BINARY_DIR}/bc/${target})
  set(TARGET_PLAT_BCS "")
  set(_cross_include_flags "")
  if(target MATCHES "windows" AND PLI_WINDOWS_MINGW_INCLUDE_DIR)
    list(APPEND _cross_include_flags -isystem "${PLI_WINDOWS_MINGW_INCLUDE_DIR}")
  endif()
  # Cross-target bitcode requires the target's system headers (stdio.h, ...).
  # On hosts without them (e.g. Windows dev machines), fall back to the
  # vendored prebuilt Linux x86_64 platform blob so cross-compilation works.
  set(_use_vendored 0)
  set(_cross_test_src ${CMAKE_BINARY_DIR}/_cross_test_${target}.c)
  file(WRITE ${_cross_test_src} "#include <stdio.h>\nint main(void){return 0;}\n")
  execute_process(
    COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -target ${target} -c ${_cross_test_src}
            ${_cross_include_flags}
            -o ${CMAKE_BINARY_DIR}/_cross_test_${target}.o
    RESULT_VARIABLE _cross_rc
    OUTPUT_QUIET ERROR_QUIET)
  if(NOT _cross_rc EQUAL 0)
    if(target STREQUAL "x86_64-unknown-linux-gnu" AND PLI_USE_VENDORED_LINUX_X86_64_RUNTIME)
      set(_use_vendored 1)
    elseif(target STREQUAL "aarch64-unknown-linux-gnu" AND PLI_USE_VENDORED_LINUX_AARCH64_RUNTIME)
      set(_use_vendored 1)
    elseif(target STREQUAL "riscv64-unknown-linux-gnu" AND PLI_USE_VENDORED_LINUX_RISCV64_RUNTIME)
      set(_use_vendored 1)
    else()
      continue()
    endif()
  endif()

  if(_use_vendored)
    # Vendored prebuilt bitcode (already linked): just copy into place.
    set(_vendored_src "")
    if(target STREQUAL "x86_64-unknown-linux-gnu")
      set(_vendored_src "${CMAKE_SOURCE_DIR}/runtime/platform/posix/vendored/x86_64-unknown-linux-gnu/pli_rtplat.bc")
    elseif(target STREQUAL "aarch64-unknown-linux-gnu")
      set(_vendored_src "${CMAKE_SOURCE_DIR}/runtime/platform/posix/vendored/aarch64-unknown-linux-gnu/pli_rtplat.bc")
    elseif(target STREQUAL "riscv64-unknown-linux-gnu")
      set(_vendored_src "${CMAKE_SOURCE_DIR}/runtime/platform/posix/vendored/riscv64-unknown-linux-gnu/pli_rtplat.bc")
    endif()
    add_custom_command(
      OUTPUT ${TARGET_BC_DIR}/pli_rtplat.bc
      COMMAND ${CMAKE_COMMAND} -E make_directory ${TARGET_BC_DIR}
      COMMAND ${CMAKE_COMMAND} -E copy "${_vendored_src}" ${TARGET_BC_DIR}/pli_rtplat.bc
      DEPENDS "${_vendored_src}"
      COMMENT "vendored pli_rtplat.bc for ${target}")
  else()
    # Per-target platform TU selection (OS + arch).
    set(TARGET_PLAT_SRCS "")
    if(target MATCHES "windows")
      list(APPEND TARGET_PLAT_SRCS "runtime/platform/windows/rt_plat.c")
      if(target MATCHES "^x86_64")
        list(APPEND TARGET_PLAT_SRCS "runtime/platform/windows/x86_64/rt_fiber_asm.c")
      elseif(target MATCHES "^aarch64")
        list(APPEND TARGET_PLAT_SRCS "runtime/platform/windows/aarch64/rt_fiber_asm.c")
      else()
        list(APPEND TARGET_PLAT_SRCS "runtime/platform/unsupported/rt_fiber_asm.c")
      endif()
    else()
      list(APPEND TARGET_PLAT_SRCS "runtime/platform/posix/rt_plat.c")
      if(target MATCHES "^aarch64")
        list(APPEND TARGET_PLAT_SRCS "runtime/platform/posix/aarch64/rt_fiber_asm.c")
      elseif(target MATCHES "^x86_64")
        list(APPEND TARGET_PLAT_SRCS "runtime/platform/posix/x86_64/rt_fiber_asm.c")
      elseif(target MATCHES "^riscv64")
        list(APPEND TARGET_PLAT_SRCS "runtime/platform/posix/riscv64/rt_fiber_asm.c")
      else()
        list(APPEND TARGET_PLAT_SRCS "runtime/platform/unsupported/rt_fiber_asm.c")
      endif()
    endif()
    foreach(src ${TARGET_PLAT_SRCS})
      get_filename_component(base ${src} NAME_WE)
      add_custom_command(
        OUTPUT ${TARGET_BC_DIR}/${base}.bc
        COMMAND ${CMAKE_COMMAND} -E make_directory ${TARGET_BC_DIR}
        COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -emit-llvm -c ${CMAKE_SOURCE_DIR}/${src}
                -DPLI_LLVM_VERSION="${LLVM_PACKAGE_VERSION}"
                -I${CMAKE_SOURCE_DIR}/runtime
                -O2
                -ffunction-sections -fdata-sections
                $<$<OR:$<STREQUAL:${target},x86_64-unknown-linux-gnu>,$<STREQUAL:${target},aarch64-unknown-linux-gnu>,$<STREQUAL:${target},riscv64-unknown-linux-gnu>>:-fPIC>
                -target ${target}
                ${_cross_include_flags}
                -o ${TARGET_BC_DIR}/${base}.bc
        DEPENDS ${CMAKE_SOURCE_DIR}/${src}
        COMMENT "bitcode: ${base} for ${target}"
        VERBATIM)
      list(APPEND TARGET_PLAT_BCS ${TARGET_BC_DIR}/${base}.bc)
    endforeach()
    add_custom_command(
      OUTPUT ${TARGET_BC_DIR}/pli_rtplat.bc
      COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/llvm-link ${TARGET_PLAT_BCS} -o ${TARGET_BC_DIR}/pli_rtplat.bc
      DEPENDS ${TARGET_PLAT_BCS})
  endif()
  add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/embedded_rtplat${target_suffix}.inc
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
            ${TARGET_BC_DIR}/pli_rtplat.bc ${CMAKE_BINARY_DIR}/embedded_rtplat${target_suffix}.inc
            pli_embedded_rtplat_bc ${target_suffix}
    DEPENDS ${TARGET_BC_DIR}/pli_rtplat.bc ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
    COMMENT "embedding pli_rtplat.bc for ${target}")
  add_custom_target(embedded_rtplat_inc${target_suffix}
    DEPENDS ${CMAKE_BINARY_DIR}/embedded_rtplat${target_suffix}.inc)
  add_dependencies(pli embedded_rtplat_inc${target_suffix})
endforeach()

# Default target (host) bitcode for backward compatibility: portable sources
# link into pli_runtime.bc, the platform TU into pli_rtplat.bc.
set(DEFAULT_BC_DIR ${CMAKE_BINARY_DIR}/bc/${PLI_TARGET_TRIPLE})
set(DEFAULT_RT_BCS "")
foreach(src ${RT_PORTABLE_SRCS})
  get_filename_component(base ${src} NAME_WE)
  add_custom_command(
    OUTPUT ${DEFAULT_BC_DIR}/${base}.bc
      COMMAND ${CMAKE_COMMAND} -E make_directory ${DEFAULT_BC_DIR}
        COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -emit-llvm -c ${CMAKE_SOURCE_DIR}/${src}
            -DPLI_LLVM_VERSION="${LLVM_PACKAGE_VERSION}"
            -I${CMAKE_SOURCE_DIR}/runtime
            -O2
            -ffunction-sections -fdata-sections
            ${PLI_HOST_SYSROOT_FLAG}
            $<$<PLATFORM_ID:Linux>:-fPIC>
            -target ${PLI_TARGET_TRIPLE}
            -o ${DEFAULT_BC_DIR}/${base}.bc
    DEPENDS ${CMAKE_SOURCE_DIR}/${src} ${RT_HEADERS}
    COMMENT "bitcode: ${base} for ${PLI_TARGET_TRIPLE}"
    VERBATIM)
  list(APPEND DEFAULT_RT_BCS ${DEFAULT_BC_DIR}/${base}.bc)
endforeach()
set(DEFAULT_PLAT_BCS "")
foreach(src ${RT_PLATFORM_SRCS})
  get_filename_component(base ${src} NAME_WE)
  add_custom_command(
    OUTPUT ${DEFAULT_BC_DIR}/${base}.bc
      COMMAND ${CMAKE_COMMAND} -E make_directory ${DEFAULT_BC_DIR}
        COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -emit-llvm -c ${CMAKE_SOURCE_DIR}/${src}
            -DPLI_LLVM_VERSION="${LLVM_PACKAGE_VERSION}"
            -I${CMAKE_SOURCE_DIR}/runtime
            -O2
            -ffunction-sections -fdata-sections
            ${PLI_HOST_SYSROOT_FLAG}
            $<$<PLATFORM_ID:Linux>:-fPIC>
            -target ${PLI_TARGET_TRIPLE}
            -o ${DEFAULT_BC_DIR}/${base}.bc
    DEPENDS ${CMAKE_SOURCE_DIR}/${src} ${RT_HEADERS}
    COMMENT "bitcode: ${base} for ${PLI_TARGET_TRIPLE}"
    VERBATIM)
  list(APPEND DEFAULT_PLAT_BCS ${DEFAULT_BC_DIR}/${base}.bc)
endforeach()
add_custom_command(
  OUTPUT ${DEFAULT_BC_DIR}/pli_runtime.bc
  COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/llvm-link ${DEFAULT_RT_BCS} -o ${DEFAULT_BC_DIR}/pli_runtime.bc
  DEPENDS ${DEFAULT_RT_BCS})
add_custom_command(
  OUTPUT ${DEFAULT_BC_DIR}/pli_rtplat.bc
  COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/llvm-link ${DEFAULT_PLAT_BCS} -o ${DEFAULT_BC_DIR}/pli_rtplat.bc
  DEPENDS ${DEFAULT_PLAT_BCS})
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/embedded_runtime.inc
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
          ${DEFAULT_BC_DIR}/pli_runtime.bc ${CMAKE_BINARY_DIR}/embedded_runtime.inc
  DEPENDS ${DEFAULT_BC_DIR}/pli_runtime.bc ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
  COMMENT "embedding pli_runtime.bc for default target ${PLI_TARGET_TRIPLE}")
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/embedded_rtplat.inc
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
          ${DEFAULT_BC_DIR}/pli_rtplat.bc ${CMAKE_BINARY_DIR}/embedded_rtplat.inc
          pli_embedded_rtplat_bc
  DEPENDS ${DEFAULT_BC_DIR}/pli_rtplat.bc ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
  COMMENT "embedding pli_rtplat.bc for default target ${PLI_TARGET_TRIPLE}")
add_custom_target(embedded_runtime_inc_default DEPENDS ${CMAKE_BINARY_DIR}/embedded_runtime.inc ${CMAKE_BINARY_DIR}/embedded_rtplat.inc)
add_dependencies(pli embedded_runtime_inc_default)

# MinGW link stubs for each embedded COFF arch (ADR-409). `gs_stubs.c`
# satisfies compiler-rt's __security_cookie references; `fltused.c` provides
# the _fltused word MSVC-ABI objects expect. Both are cross-compiled from the
# vendored sources with the pinned clang targeting windows-gnu (no system
# headers needed), so every host can produce them. x86_64 keeps the vendored
# fltused.o built with mingw-w64 GCC; aarch64's fltused.o is generated here.
set(PLI_MINGW_STUB_OUTPUTS "")
foreach(_arch IN ITEMS x86_64 aarch64)
  foreach(_stub IN ITEMS fltused gs_stubs)
    if(_arch STREQUAL "x86_64" AND _stub STREQUAL "fltused")
      continue()
    endif()
    set(_out "${CMAKE_BINARY_DIR}/mingw-stubs/${_arch}/${_stub}.o")
    add_custom_command(
      OUTPUT ${_out}
      COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/mingw-stubs/${_arch}"
      COMMAND ${PLI_HOST_LLVM_TOOLS_DIR}/clang -target ${_arch}-w64-windows-gnu -c
              ${CMAKE_SOURCE_DIR}/platform/windows-mingw/${_stub}.c -o ${_out}
      DEPENDS ${CMAKE_SOURCE_DIR}/platform/windows-mingw/${_stub}.c
      COMMENT "Compiling ${_stub}.o for ${_arch}-w64-windows-gnu")
    list(APPEND PLI_MINGW_STUB_OUTPUTS ${_out})
  endforeach()
endforeach()
add_custom_target(mingw_stubs_target DEPENDS ${PLI_MINGW_STUB_OUTPUTS})
add_dependencies(pli mingw_stubs_target)

# Embedded link sysroots (ADR-227/ADR-395: single-binary cross compiler).
# All three OS families' link sysroots are embedded in every build:
#   musl (ELF, multi-arch: x86_64 + aarch64 + riscv64) under platform/linux-musl/<arch>/
#   mingw (COFF) under platform/windows-mingw/
#   .tbd stubs (MachO) under platform/darwin-sdk/
# Musl logical paths are arch-prefixed (x86_64/crt1.o, aarch64/crt1.o, ...);
# mingw is arch-prefixed the same way; sdk uses bare logical paths. Missing
# files are skipped with a warning; user links then fail with a clear
# diagnostic.
set(PLI_SYSROOT_EMBED_ARGS "")
set(PLI_SYSROOT_GEN_CPPS "")
set(PLI_SYSROOT_ABS "")
set(PLI_SYSROOT_MISSING "")

# Musl: every embedded arch.
foreach(_arch IN ITEMS x86_64 aarch64 riscv64)
  set(_musl_dir "${CMAKE_SOURCE_DIR}/platform/linux-musl/${_arch}")
  set(_musl_files crt1.o crti.o crtn.o libc.a libdl.a libm.a libpthread.a librt.a "libpli_builtins-${_arch}.a")
  foreach(f ${_musl_files})
    set(_src "${_musl_dir}/${f}")
    set(_logical "${_arch}/${f}")
    if(EXISTS "${_src}")
      list(APPEND PLI_SYSROOT_EMBED_ARGS "${_logical}=${_src}")
      list(APPEND PLI_SYSROOT_ABS "${_src}")
      string(REGEX REPLACE "[^0-9A-Za-z]+" "_" _stem "${_logical}")
      string(REGEX REPLACE "^_+|_+$" "" _stem "${_stem}")
      list(APPEND PLI_SYSROOT_GEN_CPPS "${CMAKE_BINARY_DIR}/sysroot_embed/${_stem}.cpp")
    else()
      list(APPEND PLI_SYSROOT_MISSING "musl/${_arch}/${f}")
    endif()
  endforeach()
endforeach()

# Mingw: one arch-prefixed set per embedded COFF target (mirrors musl).
# x86_64 comes from Debian mingw-w64 11.0.1; aarch64 from llvm-mingw
# 20261202's ucrt sysroot (ADR-409), whose compiler-rt builtins archive is
# vendored as libgcc.a and provides __chkstk, so aarch64 has no chkstk.o.
foreach(_arch IN ITEMS x86_64 aarch64)
  set(_mingw_dir "${CMAKE_SOURCE_DIR}/platform/windows-mingw/${_arch}")
  set(_mingw_files crt2.o crtbegin.o crtend.o fltused.o
      libgcc.a libkernel32.a libmsvcrt.a libmingw32.a libmingwex.a
      libmoldname.a libucrt.a libadvapi32.a libshell32.a libuser32.a
      libws2_32.a gs_stubs.o)
  if(_arch STREQUAL "x86_64")
    list(APPEND _mingw_files chkstk.o)
  endif()
  foreach(f ${_mingw_files})
    # Generated stubs (aarch64 fltused, both gs_stubs) live in the build tree.
    if(f STREQUAL "gs_stubs.o" OR (f STREQUAL "fltused.o" AND _arch STREQUAL "aarch64"))
      set(_src "${CMAKE_BINARY_DIR}/mingw-stubs/${_arch}/${f}")
    else()
      set(_src "${_mingw_dir}/${f}")
    endif()
    set(_logical "${_arch}/${f}")
    if(EXISTS "${_src}" OR f STREQUAL "gs_stubs.o" OR f STREQUAL "fltused.o")
      list(APPEND PLI_SYSROOT_EMBED_ARGS "${_logical}=${_src}")
      list(APPEND PLI_SYSROOT_ABS "${_src}")
      string(REGEX REPLACE "[^0-9A-Za-z]+" "_" _stem "${_logical}")
      string(REGEX REPLACE "^_+|_+$" "" _stem "${_stem}")
      list(APPEND PLI_SYSROOT_GEN_CPPS "${CMAKE_BINARY_DIR}/sysroot_embed/${_stem}.cpp")
    else()
      list(APPEND PLI_SYSROOT_MISSING "mingw/${_logical}")
    endif()
  endforeach()
endforeach()

# MachO .tbd stubs.
set(_sdk_dir "${CMAKE_SOURCE_DIR}/platform/darwin-sdk")
foreach(f usr/lib/libm.tbd usr/lib/libSystem.tbd)
  set(_src "${_sdk_dir}/${f}")
  if(EXISTS "${_src}")
    list(APPEND PLI_SYSROOT_EMBED_ARGS "${f}=${_src}")
    list(APPEND PLI_SYSROOT_ABS "${_src}")
    string(REGEX REPLACE "[^0-9A-Za-z]+" "_" _stem "${f}")
    string(REGEX REPLACE "^_+|_+$" "" _stem "${_stem}")
    list(APPEND PLI_SYSROOT_GEN_CPPS "${CMAKE_BINARY_DIR}/sysroot_embed/${_stem}.cpp")
  else()
    list(APPEND PLI_SYSROOT_MISSING "sdk/${f}")
  endif()
endforeach()

if(NOT "${PLI_SYSROOT_MISSING}" STREQUAL "")
  message(WARNING "link sysroot incomplete (missing: ${PLI_SYSROOT_MISSING})")
endif()

add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/embedded_sysroot.inc ${PLI_SYSROOT_GEN_CPPS}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/gen_sysroot_embed.py
          "${CMAKE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/sysroot_embed" pli_sysroot_
          ${CMAKE_BINARY_DIR}/embedded_sysroot.inc multi ${PLI_SYSROOT_EMBED_ARGS}
  DEPENDS ${PLI_SYSROOT_ABS} ${CMAKE_SOURCE_DIR}/scripts/gen_sysroot_embed.py
  COMMENT "embedding link sysroots (multi)"
  VERBATIM)
add_custom_target(embedded_sysroot_inc
  DEPENDS ${CMAKE_BINARY_DIR}/embedded_sysroot.inc ${PLI_SYSROOT_GEN_CPPS})
add_dependencies(pli embedded_sysroot_inc)
# Generated stubs are inputs to the sysroot embed command; ensure they exist
# before gen_sysroot_embed.py reads them at generation time.
add_dependencies(embedded_sysroot_inc mingw_stubs_target)
target_sources(pli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/embedded_sysroot.cpp
                 ${PLI_SYSROOT_GEN_CPPS})

# Vendored Darwin cross runtime (ADR-396): prebuilt on macOS with the pinned
# LLVM 23 + Apple SDK (scripts/gen_darwin_runtime.py) and checked in under
# platform/darwin-runtime — a Windows/Linux host cannot compile Apple-targeted
# runtime because the SDK headers are absent. Embedded in EVERY build (like the
# sysroots, ADR-395) so macOS cross-linking works with no Apple SDK on the host.
# Skips gracefully when the blobs are absent (pre-bootstrap state): Darwin link
# then fails with the "no embedded runtime" diagnostic via the strict selector.
set(PLI_HAVE_MACOS_ARM64_RUNTIME 0)
set(PLI_DARWIN_RUNTIME_DIR "${CMAKE_SOURCE_DIR}/platform/darwin-runtime")
foreach(_arch_triple IN ITEMS "arm64;arm64-apple-macosx15.0")
  list(GET _arch_triple 0 _arch)
  list(GET _arch_triple 1 _triple)
  set(_rdir "${PLI_DARWIN_RUNTIME_DIR}/${_arch}")
  if(EXISTS "${_rdir}/pli_rtplat.bc")
    string(REPLACE "-" "_" _suf "_${_triple}")
    string(REPLACE "." "_" _suf "${_suf}")
    add_custom_command(
      OUTPUT ${CMAKE_BINARY_DIR}/embedded_rtplat${_suf}.inc
      COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
              ${_rdir}/pli_rtplat.bc ${CMAKE_BINARY_DIR}/embedded_rtplat${_suf}.inc
              pli_embedded_rtplat_bc ${_suf}
      DEPENDS ${_rdir}/pli_rtplat.bc ${CMAKE_SOURCE_DIR}/scripts/gen_embed.py
      COMMENT "embedding Darwin rtplat for ${_triple}")
    add_custom_target(embedded_darwin_${_arch}
      DEPENDS ${CMAKE_BINARY_DIR}/embedded_rtplat${_suf}.inc)
    add_dependencies(pli embedded_darwin_${_arch})
    set(PLI_HAVE_MACOS_ARM64_RUNTIME 1)
  endif()
endforeach()

# Darwin blob source-hash gate (ADR-396): the checked-in .bc pairs must match
# the runtime/ sources they were built from. The hash is over the SOURCES, not
# the .bc bytes — bitcode is not byte-reproducible across LLVM patch versions,
# so a byte hash would false-positive on any toolchain bump. regenerated on
# macOS; PLI_ALLOW_STALE_DARWIN_RUNTIME=ON embeds possibly-stale blobs.
if(NOT PLI_ALLOW_STALE_DARWIN_RUNTIME)
  if(PLI_HAVE_MACOS_ARM64_RUNTIME)
    execute_process(
      COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/runtime_source_hash.py ${CMAKE_SOURCE_DIR}/runtime
      OUTPUT_VARIABLE PLI_DARWIN_RT_HASH OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(EXISTS "${PLI_DARWIN_RUNTIME_DIR}/SHA256SUMS")
      file(READ "${PLI_DARWIN_RUNTIME_DIR}/SHA256SUMS" PLI_DARWIN_RT_EXPECT)
      string(STRIP "${PLI_DARWIN_RT_EXPECT}" PLI_DARWIN_RT_EXPECT)
      if(NOT "${PLI_DARWIN_RT_HASH}" STREQUAL "${PLI_DARWIN_RT_EXPECT}")
        message(FATAL_ERROR
          "Darwin runtime blobs are stale: platform/darwin-runtime was built from an "
          "older runtime/. Regenerate on macOS with scripts/gen_darwin_runtime.py "
          "(or pass -DPLI_ALLOW_STALE_DARWIN_RUNTIME=ON to embed stale blobs).")
      endif()
    endif()
  endif()
endif()
target_compile_definitions(pli PRIVATE
  PLI_HAVE_MACOS_ARM64_RUNTIME=${PLI_HAVE_MACOS_ARM64_RUNTIME})

# Generated rules table for --explain (see scripts/gen_rules.py); the spec and
# the generator are the source of truth, so regenerate on every build.
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/rules.cpp
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/gen_rules.py
          ${CMAKE_SOURCE_DIR}/TR25.084-concrete-syntax.md ${CMAKE_BINARY_DIR}/rules.cpp
  DEPENDS ${CMAKE_SOURCE_DIR}/TR25.084-concrete-syntax.md
          ${CMAKE_SOURCE_DIR}/scripts/gen_rules.py
  COMMENT "Generating rules table for --explain"
  VERBATIM
)

enable_testing()
add_test(NAME pli-tests COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_SOURCE_DIR}/tests/run_tests.py)
set(PLI_TEST_ENV "PLI=$<TARGET_FILE:pli>;CLANG=${PLI_TEST_CLANG}")
# The C-interop tests link with clang, which looks for compiler-rt builtins
# in its resource dir; the hermetic stash keeps them under lib/windows, so
# hand the file CMake resolved to the tests.
if(CLANG_RT_BUILTINS)
  list(APPEND PLI_TEST_ENV "CLANG_RT_BUILTINS=${CLANG_RT_BUILTINS}")
endif()
if(PLI_HOST_SDKROOT)
  list(APPEND PLI_TEST_ENV "SDKROOT=${PLI_HOST_SDKROOT}")
endif()
set_tests_properties(pli-tests PROPERTIES
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  ENVIRONMENT "${PLI_TEST_ENV}")

# Single-binary distribution: only the pli driver ships. The runtime travels
# embedded (embedded_runtime.inc), so no libpli_runtime.a / runtime.bc is
# installed or looked up.
install(TARGETS pli
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# --- Quality gate: formatting, static analysis, warnings-as-errors ---------------
# The clang tooling is sought from the same LLVM installation as the compiler.
find_program(CLANG_FORMAT_BIN NAMES clang-format clang-format-${LLVM_VERSION_MAJOR}
  HINTS ${PLI_HOST_LLVM_TOOLS_DIR})
find_program(CLANG_TIDY_BIN NAMES clang-tidy clang-tidy-${LLVM_VERSION_MAJOR}
  HINTS ${PLI_HOST_LLVM_TOOLS_DIR})
find_program(SCAN_BUILD_BIN NAMES scan-build scan-build-py
  HINTS ${PLI_HOST_LLVM_TOOLS_DIR})

# All project sources managed by clang-format / clang-tidy.
  set(ALL_CPP_SOURCES ${PLI_SOURCES} src/embedded_sysroot.cpp)
  set(ALL_CPP_HEADERS
    src/ast.h src/codegen.h src/diag.h src/embedded_runtime.h src/embedded_sysroot.h src/explain.h
    src/hir.h src/irgen.h src/lexer.h src/parser.h src/platform/pli_platform.h
    src/preprocessor.h src/sema.h src/target.h src/token.h src/types.h)
  if(PLI_ENABLE_MLIR)
    list(APPEND ALL_CPP_SOURCES src/mlir/PliDialect.cpp src/mlir/PliLowering.cpp)
    list(APPEND ALL_CPP_HEADERS src/mlir/PliDialect.h)
  endif()
set(ALL_C_SOURCES ${RT_SRCS})
set(ALL_C_HEADERS
  runtime/pli_rt.h runtime/pli_rt_state.h runtime/pli_rt_abi.def
  runtime/platform/pli_rt_plat.h runtime/pli_wide128.h)
# clang-format scope: src/ only (ADR-042: src/ is clang-format-normalized).
# The C runtime follows its own brace-less style; clang-tidy covers C++ only.
set(ALL_FORMAT_SOURCES ${ALL_CPP_SOURCES} ${ALL_CPP_HEADERS} ${PLI_PLATFORM_ALL_SRCS})
list(REMOVE_DUPLICATES ALL_FORMAT_SOURCES)

# fmt: format all sources in place.
add_custom_target(fmt
  COMMAND ${CLANG_FORMAT_BIN} -i ${ALL_FORMAT_SOURCES}
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  COMMENT "clang-format: formatting sources"
  VERBATIM)

# fmt-check: verify formatting without modifying files.
add_custom_target(fmt-check
  COMMAND ${CLANG_FORMAT_BIN} --dry-run --Werror ${ALL_FORMAT_SOURCES}
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  COMMENT "clang-format: checking formatting"
  VERBATIM)

# tidy: run clang-tidy over the C++ sources (needs compile_commands.json from a build).
add_custom_target(tidy
  COMMAND ${CLANG_TIDY_BIN} -p ${CMAKE_BINARY_DIR} --quiet ${ALL_CPP_SOURCES}
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  COMMENT "clang-tidy: analyzing C++ sources"
  VERBATIM)
add_dependencies(tidy pli)

# werror: rebuild with -DPLI_WERROR=ON to enforce warnings-as-errors.
add_custom_target(werror
  COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DPLI_WERROR=ON
  COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target pli
  COMMENT "Building pli with -Werror (PLI_WERROR=ON)"
  VERBATIM)

# scan: run the clang static analyzer (scan-build) over the pli build.
add_custom_target(scan
  COMMAND ${SCAN_BUILD_BIN}
    --use-c++=${CMAKE_CXX_COMPILER}
    --use-cc=${CMAKE_C_COMPILER}
    ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target pli
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  COMMENT "scan-build: static analyzer over pli"
  VERBATIM)

# check: full analysis gate — format check + static analysis + warnings-as-errors.
# Runs each sub-target in order via cmake --build so the sequence is deterministic.
add_custom_target(check
  COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target fmt-check
  COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target tidy
  COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target werror
  COMMENT "Running analysis gate (fmt-check + tidy + werror)"
  VERBATIM)

# size-report: report the stripped size of the pli binary.
# Use a portable CMake script for size reporting — stat/sh cannot be used
# in CMake custom targets on Windows (cmd.exe context with Ninja).
file(WRITE ${CMAKE_BINARY_DIR}/size_report.cmake
  "if(NOT EXISTS \"${CMAKE_BINARY_DIR}/pli.strip\")\n"
  "  message(FATAL_ERROR \"Stripped binary not found: ${CMAKE_BINARY_DIR}/pli.strip\")\n"
  "endif()\n"
  "file(SIZE \"${CMAKE_BINARY_DIR}/pli.strip\" pli_size)\n"
  "message(STATUS \"Stripped size of pli: \${pli_size} bytes (target: < 100 MB, hard cap 150 MB)\")\n"
  "if(\${pli_size} GREATER 157286400)\n"
  "  message(FATAL_ERROR \"Binary exceeds 150 MB limit\")\n"
  "endif()\n")
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  find_program(LLVM_OBJCOPY_BIN NAMES llvm-objcopy
    HINTS ${CMAKE_PREFIX_PATH}/bin ${PLI_HOST_LLVM_TOOLS_DIR})
  if(LLVM_OBJCOPY_BIN)
    add_custom_target(size-report
      COMMAND ${LLVM_OBJCOPY_BIN} --strip-all -o ${CMAKE_BINARY_DIR}/pli.strip $<TARGET_FILE:pli>
      COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/size_report.cmake
      COMMENT "Stripped size of pli (target: < 100 MB, hard cap 150 MB)")
  else()
    # No llvm-objcopy: report the raw binary size portably (same 150 MB gate).
    file(WRITE ${CMAKE_BINARY_DIR}/size_report_raw.cmake
      "file(SIZE \"\${PLI_BIN}\" pli_size)\n"
      "message(STATUS \"Raw size of pli (no llvm-objcopy): \${pli_size} bytes (target: < 100 MB, hard cap 150 MB)\")\n"
      "if(\${pli_size} GREATER 157286400)\n"
      "  message(FATAL_ERROR \"Binary exceeds 150 MB limit\")\n"
      "endif()\n")
    add_custom_target(size-report
      COMMAND ${CMAKE_COMMAND} -DPLI_BIN=$<TARGET_FILE:pli> -P ${CMAKE_BINARY_DIR}/size_report_raw.cmake
      COMMENT "Raw pli size (target: < 100 MB, hard cap 150 MB)")
  endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  add_custom_target(size-report
    COMMAND strip -o ${CMAKE_BINARY_DIR}/pli.strip $<TARGET_FILE:pli>
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/size_report.cmake
    COMMENT "Stripped size of pli (target: < 100 MB, hard cap 150 MB)")
else()
  add_custom_target(size-report
    COMMAND strip $<TARGET_FILE:pli> -o ${CMAKE_BINARY_DIR}/pli.strip
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/size_report.cmake
    COMMENT "Stripped size of pli (target: < 100 MB, hard cap 150 MB)")
endif()
