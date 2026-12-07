/* Stub implementations for symbols missing from prebuilt LLVM/compiler-rt libs
 * on this Windows dev host. These are referenced by the compiler sources but
 * not present in the static libraries provided in pli-deps. */

#include "llvm/ADT/SmallVector.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wlanguage-extension-token"
#pragma clang diagnostic ignored "-Wnewline-eof"

extern "C" {
unsigned __int128 __udivti3(unsigned __int128 a, unsigned __int128 b) {
  return b != 0 ? a / b : 0;
}
unsigned __int128 __umodti3(unsigned __int128 a, unsigned __int128 b) {
  return b != 0 ? a % b : 0;
}

namespace llvm {
template class SmallVectorBase<unsigned __int64>;
template class SmallVectorBase<unsigned int>;
template class SmallVectorTemplateBase<char, 1>;
}
}

#pragma clang diagnostic pop
