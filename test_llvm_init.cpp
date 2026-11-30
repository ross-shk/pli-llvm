#include <cstdio>
#include "llvm/Support/TargetSelect.h"

int main() {
    std::printf("Before LLVMInitializeX86TargetInfo\n");
    fflush(stdout);
    LLVMInitializeX86TargetInfo();
    std::printf("After LLVMInitializeX86TargetInfo\n");
    fflush(stdout);
    LLVMInitializeX86Target();
    std::printf("After LLVMInitializeX86Target\n");
    fflush(stdout);
    LLVMInitializeX86TargetMC();
    std::printf("After LLVMInitializeX86TargetMC\n");
    fflush(stdout);
    LLVMInitializeX86AsmPrinter();
    std::printf("After LLVMInitializeX86AsmPrinter\n");
    fflush(stdout);
    return 0;
}