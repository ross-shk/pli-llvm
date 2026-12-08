# build.ps1 — thin wrapper around the CMake/Ninja build.
# Usage: .\build.ps1          # configure + build
#        .\build.ps1 run     # build and show version
#        .\build.ps1 clean   # remove build dir
#        .\build.ps1 test    # build and run tests

param(
    [string]$Action = "build",
    [string]$BuildDir = "build/cmake",
    [string]$LlvmPrefix = "C:/Users/Nick/pli-deps"
)

# Architecture-specific tool paths: arm64 on an ARM64 host, x64 elsewhere.
# PROCESSOR_ARCHITECTURE can be scrubbed by some launchers (e.g. MSYS2
# shells), so fall back to the OS architecture from .NET.
$arch = $env:PROCESSOR_ARCHITECTURE
if (-not $arch) {
    switch ([System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture) {
        "X64"   { $arch = "AMD64" }
        "Arm64" { $arch = "ARM64" }
        default { $arch = "" }
    }
}
switch ($arch) {
    "AMD64" { $sdkArch = "x64" }
    "ARM64" { $sdkArch = "arm64" }
    default { throw "Unsupported Windows architecture: $arch" }
}

# The newest installed MSVC toolset for this architecture, not a hardcoded
# version: the CI runner images carry a different toolset than a dev box.
$msvcLib = Get-ChildItem "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\*\lib\$sdkArch" -Directory -ErrorAction SilentlyContinue |
    Sort-Object { [version]($_.Parent.Parent.Name) } | Select-Object -Last 1
if (-not $msvcLib) { throw "No MSVC toolset lib directory found for $sdkArch" }

$env:PATH = "C:\Users\Nick\AppData\Roaming\Python\Python314\Scripts;C:\Program Files (x86)\Windows Kits\10\bin\10.0.22000.0\$sdkArch;" + $env:PATH
$env:LIB = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22000.0\um\$sdkArch;C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22000.0\ucrt\$sdkArch;$($msvcLib.FullName);"

$clangCl = "$LlvmPrefix/bin/clang-cl.exe"
$pliExe = Join-Path $BuildDir "pli.exe"

switch ($Action) {
    "build" {
        cmake -S . -B $BuildDir -G Ninja `
            -DCMAKE_C_COMPILER="$clangCl" `
            -DCMAKE_CXX_COMPILER="$clangCl" `
            -DPLI_LLVM_STATIC_PREFIX="$LlvmPrefix"
        cmake --build $BuildDir -j
    }
    "run" {
        & cmake -S . -B $BuildDir -G Ninja `
            -DCMAKE_C_COMPILER="$clangCl" `
            -DCMAKE_CXX_COMPILER="$clangCl" `
            -DPLI_LLVM_STATIC_PREFIX="$LlvmPrefix"
        cmake --build $BuildDir -j
        & $pliExe --version
    }
    "clean" {
        if (Test-Path $BuildDir) {
            try { cmake --build $BuildDir --target clean 2>$null } catch {}
            Remove-Item -Recurse -Force $BuildDir -ErrorAction SilentlyContinue
        }
    }
    "test" {
        & cmake -S . -B $BuildDir -G Ninja `
            -DCMAKE_C_COMPILER="$clangCl" `
            -DCMAKE_CXX_COMPILER="$clangCl" `
            -DPLI_LLVM_STATIC_PREFIX="$LlvmPrefix"
        cmake --build $BuildDir -j
        ctest --test-dir $BuildDir
    }
    default {
        Write-Error "Unknown action: $Action. Use: build, run, clean, test"
        exit 1
    }
}
