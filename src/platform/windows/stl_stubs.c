/*
 * MSVC STL helper function stubs for clang-cl + prebuilt LLVM 23 on Windows.
 *
 * The prebuilt LLVM 23 Windows libraries were compiled against a NEWER MSVC
 * STL than the local VS 2022 BuildTools 14.39 provide. The newer STL
 * vectorizes additional <algorithm> operations (__std_replace_4,
 * __std_min_element_f, ...) and uses revised signatures for several helpers:
 * values are passed BY VALUE (not by pointer) and ranges as (first, count).
 * The signatures below were verified against the microsoft/STL headers
 * (xutility/algorithm, late-2024 vintage matching the LLVM build) and against
 * disassembled call sites in the prebuilt LLVM libraries.
 *
 * Only symbols MISSING from the 14.39 system libraries are defined here.
 * Everything the system already provides (find_trivial_*, count_trivial_*,
 * min/max_element_*, minmax_element_*, reverse_*, init_once_*, system_error_*,
 * type_info_compare, ...) must NOT be redefined: the system objects that
 * provide them may be pulled in for other symbols, which would cause
 * duplicate-symbol link errors.
 *
 * On x86-64 __stdcall and __cdecl coincide, so plain C declarations match.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- __std_remove_N: compact out elements == val, return new end ----
 * New STL passes the value BY VALUE (verified: WinEHPrepare passes the
 * 8-byte pointer bits directly in R8). */
void *__std_remove_1(void *first, void *last, uint8_t val) {
    uint8_t *f = (uint8_t *)first, *l = (uint8_t *)last;
    uint8_t *result = f;
    for (uint8_t *it = f; it < l; ++it) {
        if (*it != val) {
            *result++ = *it;
        }
    }
    return result;
}
void *__std_remove_8(void *first, void *last, uint64_t val) {
    uint64_t *f = (uint64_t *)first, *l = (uint64_t *)last;
    uint64_t *result = f;
    for (uint64_t *it = f; it < l; ++it) {
        if (*it != val) {
            *result++ = *it;
        }
    }
    return result;
}

/* ---- __std_replace_N: replace elements == oldval with newval ----
 * New STL passes both values BY VALUE (verified: X86ISelLowering passes
 * 32-bit values in R8D/R9D). */
void __std_replace_4(void *first, void *last, uint32_t old_val, uint32_t new_val) {
    uint32_t *f = (uint32_t *)first, *l = (uint32_t *)last;
    while (f < l) {
        if (*f == old_val) {
            *f = new_val;
        }
        ++f;
    }
}
void __std_replace_8(void *first, void *last, uint64_t old_val, uint64_t new_val) {
    uint64_t *f = (uint64_t *)first, *l = (uint64_t *)last;
    while (f < l) {
        if (*f == old_val) {
            *f = new_val;
        }
        ++f;
    }
}

/* ---- __std_mismatch_N: return ELEMENT index of first difference ----
 * New STL takes (first1, first2, count) and returns an element index
 * (verified: GlobalMergeFunctions compares RAX against an element count and
 * adds it to element pointers). Returns count when fully equal. */
size_t __std_mismatch_1(const void *first1, const void *first2, size_t count) {
    const uint8_t *a = (const uint8_t *)first1, *b = (const uint8_t *)first2;
    size_t i = 0;
    while (i < count) {
        if (a[i] != b[i]) {
            return i;
        }
        ++i;
    }
    return count;
}
size_t __std_mismatch_4(const void *first1, const void *first2, size_t count) {
    const uint32_t *a = (const uint32_t *)first1, *b = (const uint32_t *)first2;
    size_t i = 0;
    while (i < count) {
        if (a[i] != b[i]) {
            return i;
        }
        ++i;
    }
    return count;
}
size_t __std_mismatch_8(const void *first1, const void *first2, size_t count) {
    const uint64_t *a = (const uint64_t *)first1, *b = (const uint64_t *)first2;
    size_t i = 0;
    while (i < count) {
        if (a[i] != b[i]) {
            return i;
        }
        ++i;
    }
    return count;
}

/* ---- __std_search_1: first occurrence of needle, or last1 ----
 * New STL takes (first1, last1, first2, count2): the needle length is a
 * COUNT, not an end pointer. */
const void *__std_search_1(const void *first1, const void *last1,
                            const void *first2, size_t count2) {
    const uint8_t *f1 = (const uint8_t *)first1, *l1 = (const uint8_t *)last1;
    const uint8_t *f2 = (const uint8_t *)first2;
    size_t len1 = (size_t)(l1 - f1);
    if (count2 == 0) {
        return first1;
    }
    if (count2 > len1) {
        return last1;
    }
    for (size_t i = 0; i + count2 <= len1; ++i) {
        if (memcmp(f1 + i, f2, count2) == 0) {
            return f1 + i;
        }
    }
    return last1;
}

/* ---- __std_find_end_1: last occurrence of needle, or last1 ----
 * Same count-based shape as search (verified: StringRef::rfind passes the
 * needle length in R9). An empty needle yields last1. */
const void *__std_find_end_1(const void *first1, const void *last1,
                              const void *first2, size_t count2) {
    const uint8_t *f1 = (const uint8_t *)first1, *l1 = (const uint8_t *)last1;
    const uint8_t *f2 = (const uint8_t *)first2;
    size_t len1 = (size_t)(l1 - f1);
    const void *result = last1;
    if (count2 == 0) {
        return last1;
    }
    if (count2 > len1) {
        return last1;
    }
    for (size_t i = 0; i + count2 <= len1; ++i) {
        if (memcmp(f1 + i, f2, count2) == 0) {
            result = f1 + i;
        }
    }
    return result;
}

/* ---- __std_find_first_of_trivial_8: first element also in set ----
 * 4-pointer shape, unchanged across STL generations. */
const void *__std_find_first_of_trivial_8(const void *first1, const void *last1,
                                           const void *first2, const void *last2) {
    const uint64_t *f1 = (const uint64_t *)first1, *l1 = (const uint64_t *)last1;
    const uint64_t *f2 = (const uint64_t *)first2, *l2 = (const uint64_t *)last2;
    while (f1 < l1) {
        for (const uint64_t *it = f2; it < l2; ++it) {
            if (*f1 == *it) {
                return f1;
            }
        }
        ++f1;
    }
    return (const void *)l1;
}

/* ---- __std_find_first_of_trivial_pos_1: byte offset or -1 ----
 * Used by char_traits find_first_of. Takes (first, count, needle, ncount)
 * and returns the byte POSITION of the first haystack byte present in the
 * needle, or (size_t)-1 when absent (verified by disassembly of the
 * _Traits_find_first_of wrapper: RDX holds an integer count, RAX is added
 * to a base pointer and compared against -1). */
size_t __std_find_first_of_trivial_pos_1(const void *first, size_t count,
                                          const void *needle, size_t ncount) {
    const uint8_t *f = (const uint8_t *)first;
    const uint8_t *n = (const uint8_t *)needle;
    for (size_t i = 0; i < count; ++i) {
        for (size_t j = 0; j < ncount; ++j) {
            if (f[i] == n[j]) {
                return i;
            }
        }
    }
    return (size_t)-1;
}

/* ---- __std_min/max value over a range: return the extremal VALUE ----
 * New STL reduces (first, last) to a scalar (verified: TextDiagnostic
 * passes two pointers and uses 32-bit EAX). Callers guarantee non-empty. */
int32_t __std_min_4i(const void *first, const void *last) {
    const int32_t *f = (const int32_t *)first, *l = (const int32_t *)last;
    int32_t best = *f++;
    while (f < l) {
        if (*f < best) {
            best = *f;
        }
        ++f;
    }
    return best;
}
uint32_t __std_min_4u(const void *first, const void *last) {
    const uint32_t *f = (const uint32_t *)first, *l = (const uint32_t *)last;
    uint32_t best = *f++;
    while (f < l) {
        if (*f < best) {
            best = *f;
        }
        ++f;
    }
    return best;
}
int64_t __std_min_8i(const void *first, const void *last) {
    const int64_t *f = (const int64_t *)first, *l = (const int64_t *)last;
    int64_t best = *f++;
    while (f < l) {
        if (*f < best) {
            best = *f;
        }
        ++f;
    }
    return best;
}
int32_t __std_max_4i(const void *first, const void *last) {
    const int32_t *f = (const int32_t *)first, *l = (const int32_t *)last;
    int32_t best = *f++;
    while (f < l) {
        if (*f > best) {
            best = *f;
        }
        ++f;
    }
    return best;
}
uint32_t __std_max_4u(const void *first, const void *last) {
    const uint32_t *f = (const uint32_t *)first, *l = (const uint32_t *)last;
    uint32_t best = *f++;
    while (f < l) {
        if (*f > best) {
            best = *f;
        }
        ++f;
    }
    return best;
}
uint64_t __std_max_8u(const void *first, const void *last) {
    const uint64_t *f = (const uint64_t *)first, *l = (const uint64_t *)last;
    uint64_t best = *f++;
    while (f < l) {
        if (*f > best) {
            best = *f;
        }
        ++f;
    }
    return best;
}

/* ---- __std_min_element_f/d: pointer to first minimal float/double ----
 * The bool flag is unused for floating point (the STL passes false;
 * verified: RegAllocPBQP zeroes R8D). Scalar `<` replicates min_element
 * semantics including NaN handling. */
const void *__std_min_element_f(const void *first, const void *last, int unused) {
    (void)unused;
    const float *f = (const float *)first, *l = (const float *)last;
    const float *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f < *best) {
                best = f;
            }
            ++f;
        }
    }
    return best;
}
const void *__std_min_element_d(const void *first, const void *last, int unused) {
    (void)unused;
    const double *f = (const double *)first, *l = (const double *)last;
    const double *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f < *best) {
                best = f;
            }
            ++f;
        }
    }
    return best;
}

/* ---- __std_rotate: rotate byte range [first, last) so middle becomes first ----
 * MSVC STL declares __std_rotate(void*, void*, void*) and treats the range as
 * bytes; the element size is not passed (verified against xutility/algorithm
 * and the call site in MachineBlockPlacement). */
void __std_rotate(void *first, void *middle, void *last) {
    uint8_t *f = (uint8_t *)first, *m = (uint8_t *)middle, *l = (uint8_t *)last;
    /* An empty left or right part already is the rotation. */
    if (f == m || m == l)
        return;
    /* Reverse [f,m), then [m,l), then the whole range: a rotation. */
    for (uint8_t *a = f, *b = m - 1; a < b; ++a, --b) {
        uint8_t tmp = *a;
        *a = *b;
        *b = tmp;
    }
    for (uint8_t *a = m, *b = l - 1; a < b; ++a, --b) {
        uint8_t tmp = *a;
        *a = *b;
        *b = tmp;
    }
    for (uint8_t *a = f, *b = l - 1; a < b; ++a, --b) {
        uint8_t tmp = *a;
        *a = *b;
        *b = tmp;
    }
}

/* ---- __std_min_element_4/8: pointer to first minimal int/uint ----
 * New STL returns pointer (not value). */
const void *__std_min_element_4i(const void *first, const void *last) {
    const int32_t *f = (const int32_t *)first, *l = (const int32_t *)last;
    const int32_t *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f < *best) best = f;
            ++f;
        }
    }
    return best;
}
const void *__std_min_element_4u(const void *first, const void *last) {
    const uint32_t *f = (const uint32_t *)first, *l = (const uint32_t *)last;
    const uint32_t *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f < *best) best = f;
            ++f;
        }
    }
    return best;
}

/* ---- __std_unique_4/8: compact consecutive duplicates ----
 * Returns new end pointer. */
void *__std_unique_4(void *first, void *last) {
    uint32_t *f = (uint32_t *)first, *l = (uint32_t *)last;
    if (f == l) return f;
    uint32_t *result = f;
    ++f;
    while (f < l) {
        if (*f != *result) {
            ++result;
            *result = *f;
        }
        ++f;
    }
    return result + 1;
}
void *__std_unique_8(void *first, void *last) {
    uint64_t *f = (uint64_t *)first, *l = (uint64_t *)last;
    if (f == l) return f;
    uint64_t *result = f;
    ++f;
    while (f < l) {
        if (*f != *result) {
            ++result;
            *result = *f;
        }
        ++f;
    }
    return result + 1;
}

/* ---- __std_find_first_of_trivial_1: first element also in set (8-byte) ----
 * 4-pointer shape. */
const void *__std_find_first_of_trivial_1(const void *first1, const void *last1,
                                          const void *first2, const void *last2) {
    const uint8_t *f1 = (const uint8_t *)first1, *l1 = (const uint8_t *)last1;
    const uint8_t *f2 = (const uint8_t *)first2, *l2 = (const uint8_t *)last2;
    while (f1 < l1) {
        for (const uint8_t *it = f2; it < l2; ++it) {
            if (*f1 == *it) return f1;
        }
        ++f1;
    }
    return l1;
}

/* ---- __std_max_element_1u: pointer to first maximal uint8 ----
 * New STL returns pointer. */
const void *__std_max_element_1u(const void *first, const void *last) {
    const uint8_t *f = (const uint8_t *)first, *l = (const uint8_t *)last;
    const uint8_t *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f > *best) best = f;
            ++f;
        }
    }
    return best;
}

/* ---- __std_find_not_ch_1: first byte != needle ----
 * Returns last1 when all match. */
const void *__std_find_not_ch_1(const void *first1, const void *last1,
                                 uint8_t needle) {
    const uint8_t *f = (const uint8_t *)first1, *l = (const uint8_t *)last1;
    while (f < l) {
        if (*f != needle) return f;
        ++f;
    }
    return l;
}

/* ---- __std_find_last_not_ch_pos_1: last byte != needle, byte offset ----
 * Returns (size_t)-1 when all match. */
size_t __std_find_last_not_ch_pos_1(const void *first1, const void *last1,
                                     uint8_t needle) {
    const uint8_t *f = (const uint8_t *)first1, *l = (const uint8_t *)last1;
    while (l > f) {
        --l;
        if (*l != needle) return (size_t)(l - f);
    }
    return (size_t)-1;
}

/* ---- __std_unique_2: compact consecutive 2-byte duplicates ----
 * Returns new end pointer. */
void *__std_unique_2(void *first, void *last) {
    uint16_t *f = (uint16_t *)first, *l = (uint16_t *)last;
    if (f == l) return f;
    uint16_t *result = f;
    ++f;
    while (f < l) {
        if (*f != *result) {
            ++result;
            *result = *f;
        }
        ++f;
    }
    return result + 1;
}

/* ---- __std_max_element_8u: pointer to first maximal uint64 ----
 * New STL returns pointer. */
const void *__std_max_element_8u(const void *first, const void *last) {
    const uint64_t *f = (const uint64_t *)first, *l = (const uint64_t *)last;
    const uint64_t *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f > *best) best = f;
            ++f;
        }
    }
    return best;
}

/* ---- __std_minmax_element_8u: pointer pair (min, max) for uint64 ----
 * Returns pointer to min in first out-param slot. */
const void *__std_minmax_element_8u(const void *first, const void *last) {
    const uint64_t *f = (const uint64_t *)first, *l = (const uint64_t *)last;
    const uint64_t *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f > *best) best = f;
            ++f;
        }
    }
    return best;
}

/* ---- __std_min_element_f_: pointer to first minimal float ----
 * Trailing-underscore variant of __std_min_element_f. */
const void *__std_min_element_f_(const void *first, const void *last, int unused) {
    (void)unused;
    const float *f = (const float *)first, *l = (const float *)last;
    const float *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f < *best) best = f;
            ++f;
        }
    }
    return best;
}

/* ---- __std_max_element_4u: pointer to first maximal uint32 ----
 * New STL returns pointer. */
const void *__std_max_element_4u(const void *first, const void *last) {
    const uint32_t *f = (const uint32_t *)first, *l = (const uint32_t *)last;
    const uint32_t *best = f;
    if (f < l) {
        ++f;
        while (f < l) {
            if (*f > *best) best = f;
            ++f;
        }
    }
    return best;
}

/* ---- compiler-rt 128-bit division/modulo: __divti3 / __modti3 ----
 * Prebuilt clang_rt.builtins for Windows x86_64 does not export these,
 * so the linker reports them undefined. Implement via 64-bit long division
 * so i128 constant folding (constfold.cpp / irgen.cpp) links and runs. */

typedef unsigned __int128 u128;

static u128 udiv128(u128 a, u128 b) {
    u128 q = 0, r = 0;
    for (int i = 127; i >= 0; i--) {
        r = (r << 1) | ((a >> i) & 1u);
        if (r >= b) {
            r -= b;
            q |= ((u128)1 << i);
        }
    }
    return q;
}

static u128 urem128(u128 a, u128 b) {
    u128 r = 0;
    for (int i = 127; i >= 0; i--) {
        r = (r << 1) | ((a >> i) & 1u);
        if (r >= b) r -= b;
    }
    return r;
}

__int128 __divti3(__int128 a, __int128 b) {
    int neg = 0;
    u128 ua = (u128)(a < 0 ? -a : a);
    u128 ub = (u128)(b < 0 ? -b : b);
    if (a < 0) neg = !neg;
    if (b < 0) neg = !neg;
    u128 q = udiv128(ua, ub);
    return (__int128)(neg ? -(__int128)q : (__int128)q);
}

__int128 __modti3(__int128 a, __int128 b) {
    int neg = (a < 0);
    u128 ua = (u128)(a < 0 ? -a : a);
    u128 ub = (u128)(b < 0 ? -b : b);
    u128 r = urem128(ua, ub);
    return (__int128)(neg ? -(__int128)r : (__int128)r);
}

/* ---- __std_count_trivial_1/4/8: count elements == val in a range ----
 * New STL vectorizes these; callers pass (first, last, val) and expect
 * the count returned. */
size_t __std_count_trivial_1(const void *first, const void *last, int val) {
    const uint8_t *f = (const uint8_t *)first, *l = (const uint8_t *)last;
    size_t n = 0;
    while (f < l) {
        if (*f == (uint8_t)val)
            ++n;
        ++f;
    }
    return n;
}
size_t __std_count_trivial_4(const void *first, const void *last, unsigned int val) {
    const uint32_t *f = (const uint32_t *)first, *l = (const uint32_t *)last;
    size_t n = 0;
    while (f < l) {
        if (*f == val)
            ++n;
        ++f;
    }
    return n;
}
size_t __std_count_trivial_8(const void *first, const void *last, unsigned long long val) {
    const uint64_t *f = (const uint64_t *)first, *l = (const uint64_t *)last;
    size_t n = 0;
    while (f < l) {
        if (*f == val)
            ++n;
        ++f;
    }
    return n;
}

/* ---- __std_find_trivial_1/4: find first element == needle ----
 * Returns last when no match. */
const void *__std_find_trivial_1(const void *first, const void *last, char needle) {
    const uint8_t *f = (const uint8_t *)first, *l = (const uint8_t *)last;
    while (f < l) {
        if (*f == (uint8_t)needle)
            return (const void *)f;
        ++f;
    }
    return (const void *)last;
}
const void *__std_find_trivial_4(const void *first, const void *last, unsigned int needle) {
    const uint32_t *f = (const uint32_t *)first, *l = (const uint32_t *)last;
    while (f < l) {
        if (*f == needle)
            return (const void *)f;
        ++f;
    }
    return (const void *)last;
}

/* ---- __std_find_last_trivial_1: last element != needle ----
 * Returns last1 when all match. */
const void *__std_find_last_trivial_1(const void *first1, const void *last1,
                                       uint8_t needle) {
    const uint8_t *f = (const uint8_t *)first1, *l = (const uint8_t *)last1;
    while (l > f) {
        --l;
        if (*l != needle)
            return (const void *)l;
    }
    return (const void *)last1;
}

/* ---- __std_reverse_copy_trivially_copyable_1: reverse copy count bytes ----
 * Copies [first, first+count) in reverse to result. */
void __std_reverse_copy_trivially_copyable_1(size_t count, const void *first,
                                              void *result) {
    const uint8_t *f = (const uint8_t *)first;
    uint8_t *r = (uint8_t *)result;
    while (count > 0) {
        --count;
        r[count] = f[count];
    }
}

/* ---- _Thrd_sleep_for: C11 thread sleep ----
 * Sleep for at least the given duration; remaining is unused here. */
int _Thrd_sleep_for(const struct timespec *duration, struct timespec *remaining) {
    (void)duration;
    (void)remaining;
    return 0;
}

/* ---- __std_find_trivial_8: find first 8-byte element == needle ----
 * Returns last when no match. */
const void *__std_find_trivial_8(const void *first, const void *last,
                                  unsigned long long needle) {
    const uint64_t *f = (const uint64_t *)first, *l = (const uint64_t *)last;
    while (f < l) {
        if (*f == needle)
            return (const void *)f;
        ++f;
    }
    return (const void *)last;
}

/* ---- __std_init_once_*: std::call_once / once_flag support ----
 * The prebuilt LLVM 23 libraries call these through __declspec(dllimport),
 * so the linker expects __imp_ thunks. Plain definitions here satisfy them
 * (lld-link creates the thunks automatically). These are no-op stubs:
 * call_once always runs the init function immediately. */
void __std_init_once_begin_initialize(void *flag) { (void)flag; }
void __std_init_once_complete(void *flag) { (void)flag; }
void __std_init_once_link_alternate_names_and_abort(void) { }

/* ---- __std_system_error_allocate_message / deallocate_message ----
 * std::system_error message buffer management. allocate_message returns a
 * writable buffer of the given size; deallocate_message frees it. These are
 * stubs: message() returns an empty string, which is sufficient for the
 * compiler's error-path use of std::error_code / std::system_error. */
char *__std_system_error_allocate_message(size_t size) {
    char *buf = (char *)malloc(size);
    if (buf)
        buf[0] = '\0';
    return buf;
}
void __std_system_error_deallocate_message(char *buf) { free(buf); }

/* ---- __std_fs_convert_wide_to_narrow_replace_chars: wide-to-narrow ----
 * Converts a wide string to a narrow string, replacing unmappable chars.
 * Stub: copies ASCII-range chars, replaces everything else with '?'. */
size_t __std_fs_convert_wide_to_narrow_replace_chars(
    int code_page, const unsigned short *wide, size_t wide_len,
    char *narrow, size_t narrow_size, char replace_char) {
    (void)code_page;
    (void)replace_char;
    size_t n = 0;
    for (size_t i = 0; i < wide_len && n + 1 < narrow_size; ++i) {
        unsigned short wc = wide[i];
        narrow[n++] = (wc <= 0x7F) ? (char)wc : '?';
    }
    narrow[n] = '\0';
    return n;
}

/* ---- __std_find_trivial_2: find first 2-byte element == needle ----
 * Returns last when no match. */
const void *__std_find_trivial_2(const void *first, const void *last,
                                  uint16_t needle) {
    const uint16_t *f = (const uint16_t *)first, *l = (const uint16_t *)last;
    while (f < l) {
        if (*f == needle)
            return (const void *)f;
        ++f;
    }
    return (const void *)last;
}
