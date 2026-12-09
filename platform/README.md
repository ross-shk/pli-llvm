# Vendored link sysroots (ADR-226, ADR-227)

Embed sources for the link sysroot, so user programs build with nothing
except the OS installed — no Xcode, no build-essential, no MSVC. These dirs
are COMPILED INTO `pli(.exe)` at build time
(`scripts/gen_sysroot_embed.py`, one TU per file) and materialized to a temp
dir at link time — release archives hold only the binary, never these dirs.
An exe-relative `musl/`/`mingw/`/`sdk/` dir next to the binary overrides the
embedded set (dev use: iterate on sysroot files without rebuilding).

| Dir | OS | Embedded contents | Provenance |
| --- | -- | -------- | ---------- |
| `darwin-sdk/` | macOS | hand-written `.tbd` stubs (linker symbol names only): `usr/lib/libm.tbd`, `usr/lib/libSystem.tbd` | ADR-226 |
| `linux-musl/x86_64/`, `linux-musl/aarch64/`, `linux-musl/riscv64/` | Linux | musl static sysroot: `crt1.o`, `crti.o`, `crtn.o`, `libc.a`, `libpli_builtins-<arch>.a` (compiler-rt/libgcc helpers renamed — see below), empty `libm.a`/`libpthread.a`/`libdl.a`/`librt.a` stubs so user `-l` flags resolve | x86_64: Debian `musl-tools` 1.2.4 (`/usr/lib/x86_64-linux-musl/`) + LLVM 23 resource dir (`lib/clang/23/lib/linux/libclang_rt.builtins-<arch>.a`, renamed); aarch64: Ubuntu `musl-dev` 1.2.4-2 (`/usr/lib/aarch64-linux-musl/`) + Ubuntu `libclang-rt-22-dev` 22.1.8-1ubuntu1 (`/usr/lib/llvm-22/lib/clang/22/lib/linux/libclang_rt.builtins-aarch64.a`, renamed); riscv64: musl 1.2.4 built with `riscv64-linux-gnu-gcc` + `libgcc.a`/`libatomic.a` from GCC 13 (`/usr/lib/gcc-cross/riscv64-linux-gnu/13/`, merged as `libpli_builtins-riscv64.a`) |
| `windows-mingw/x86_64/` | Windows x86_64 | mingw-w64 sysroot: `crt2.o`, `crtbegin.o`, `crtend.o`, `fltused.o` (built from `fltused.c` in this dir), `chkstk.o` (built from `chkstk.s`: `__chkstk` → `___chkstk_ms` tail-call for dynamic-alloca stack probes), `libgcc.a`, `libkernel32.a`, `libmsvcrt.a`, `libmingw32.a`, `libmingwex.a`, `libmoldname.a`, `libucrt.a`, `libadvapi32.a`, `libshell32.a`, `libuser32.a` (`fltused.c`/`chkstk.s` are rebuild sources, not link inputs), `libws2_32.a` (Winsock import library, ADR-281) | Debian `mingw-w64` 11.0.1 + `g++-mingw-w64` 13-win32 (`/usr/x86_64-w64-mingw32/lib/`, `/usr/lib/gcc/x86_64-w64-mingw32/13-win32/libgcc.a`); `libws2_32.a` from Ubuntu 24.04 `mingw-w64-x86-64-dev` 11.0.1-3build1 (same mingw-w64 release), `/usr/x86_64-w64-mingw32/lib/libws2_32.a`, sha256 `8c0969e00a269ed65439619cfe76892c74a81e95f00eae0f366ffdc9c07c0e2f` |
| `windows-mingw/aarch64/` | Windows ARM64 | mingw-w64 ucrt sysroot: `crt2.o`, `crtbegin.o`, `crtend.o`, `libgcc.a` (llvm-mingw's `libclang_rt.builtins-aarch64.a`, renamed; provides `__chkstk`), `libmingw32.a`, `libmingwex.a`, `libmoldname.a`, `libucrt.a`, `libmsvcrt.a`, `libkernel32.a`, `libadvapi32.a`, `libshell32.a`, `libuser32.a`, `libws2_32.a` | llvm-mingw 20261202 (`aarch64-w64-mingw32/lib/`; `libgcc.a` from `lib/clang/23/lib/windows/libclang_rt.builtins-aarch64.a`) |

`libgcc.a` ships under the GCC Runtime Library Exception (redistributable
with programs); musl is MIT; mingw-w64 runtime is public domain/Zope;
llvm-mingw's compiler-rt builtins are Apache-2.0 WITH LLVM-exception.
`gs_stubs.o` (both arches) and aarch64's `fltused.o` are generated at build
time from the `.c` sources here by the pinned clang (ADR-409), not vendored.
Per-arch releases carry the matching arch's files from
`platform/linux-musl/<arch>/`; both musl and mingw sysroots are embedded for
every supported arch, and the build warns when one is missing.

## QEMU cross-compile testing

Cross-compiled PL/I programs for non-host musl/gnu triples are executed under
QEMU user-mode emulation (`qemu-<arch>-static`) so CI can run binaries built
for arches the host cannot run natively.

| Image | Distro | QEMU package | Arches (Phase 1) | How to run |
|---|---|---|---|---|
| `docker/Dockerfile.qemu-test` | Alpine | `qemu-user-static` | `x86_64`, `aarch64`, `arm`, `riscv64` (musl + gnu) | `docker/run-cross-test.sh qemu-cross` |

The static-musl `pli` itself, including the Linux and Windows platform blobs,
is built in `docker/Dockerfile.linux-build` (Ubuntu with musl and MinGW
headers). The build output persists on the host:

```bash
sh docker/run-cross-test.sh linux-build                  # build/linux/pli
PLI_BIN=build/linux/pli sh docker/run-cross-test.sh smoke-cross
```

`smoke-cross` links `examples/smoke_test.pli` for every embedded triple, runs
the Linux binaries natively or under QEMU, and SKIPs triples whose blob is not
in the build. Run a Windows `.exe` with `docker/run-cross-test.sh wine-run <exe>`.

CI runs `tests/driver/qemu_cross.sh` directly on ubuntu-latest (`apt-get install qemu-user-static`), not in Docker. The test covers every runtime-supported platform from `src/embedded_runtime.cpp`:

- **Linux musl** (`x86_64-unknown-linux-musl`, `aarch64-unknown-linux-musl`): `-emit-llvm` triple preservation + link+run (native for host arch, QEMU for cross arch; musl reuses the gnu Linux platform blob per arch+OS, embedded on the first build when target headers are present).
- **Linux gnu** (`x86_64-unknown-linux-gnu`, `aarch64-unknown-linux-gnu`): same as musl — link+run gated on embedded runtime bitcode (embedded on the first build when target headers are present).
- **Windows gnu** (`x86_64-pc-windows-gnu`, `aarch64-pc-windows-gnu`): `-emit-llvm` triple preservation only (cannot execute under QEMU on Linux CI).
- **macOS** (`arm64-apple-macosx15.0`): `-emit-llvm` triple preservation only (cannot execute under QEMU on Linux CI).

Non-Linux triples and cross arches without embedded runtime bitcode SKIP link+run with an informative message; `-emit-llvm` triple preservation is always checked.

