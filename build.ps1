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

$env:PATH = "C:\Users\Nick\AppData\Roaming\Python\Python314\Scripts;C:\Program Files (x86)\Windows Kits\10\bin\10.0.22000.0\x64;" + $env:PATH
$env:LIB = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22000.0\um\x64;C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22000.0\ucrt\x64;C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.39.33519\lib\x64;"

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
