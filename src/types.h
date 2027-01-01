// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// types.h — PL/I data attributes reduced to a compiler type.
//
// The full attribute lattice of TR 25.084 rules (14)-(43) is much larger than
// this; M0 models the scalar computational types only. Aggregates, PICTURE,
// ENTRY/FILE/LABEL variables are M2-M4 (see IMPLEMENTATION-PLAN). AREA/OFFSET
// (rules (20),(22)) serve automatic regions and their locators (ADR-170).
#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct HExpr;
struct Symbol;

// IBM's base-conversion factor is 3.32 = 83/25. These keep the FIXEDBIN/
// FIXEDDEC precision tables (rule (123)) and mixed-base arithmetic exact.
inline int ceilMulDiv(int n, int mul, int div) { return (n * mul + div - 1) / div; }
// FIXED DEC(p,q) -> FIXED BIN(r,s), adding one integer digit for the base
// change (IBM Appendix 1).
inline int decToBinDigits(int p) { return std::min(63, 1 + ceilMulDiv(p, 83, 25)); }
inline int decToBinScale(int q) {
  if (q == 0)
    return 0;
  int s = ceilMulDiv(q < 0 ? -q : q, 83, 25);
  return q > 0 ? s : -s;
}
// FIXED BIN(p,q) -> FIXED DEC(r,s), again adding one integer digit.
inline int binToDecDigits(int p) { return std::min(31, 1 + ceilMulDiv(p, 25, 83)); }
inline int binToDecScale(int q) {
  if (q == 0)
    return 0;
  int s = ceilMulDiv(q < 0 ? -q : q, 25, 83);
  return q > 0 ? s : -s;
}

enum class TK {
  FixedBin, // FIXED BINARY(p,q)
  FixedDec, // FIXED DECIMAL(p,q)
  Float,    // FLOAT DECIMAL(p) / FLOAT BINARY(p)
  Char,     // CHARACTER(n) [VARYING]
  Bit,      // BIT(n) [VARYING]
  Struct,   // structure with level-numbered members (rule 11)
  Pointer,  // POINTER: an address value (rules (15),(25))
  Entry,    // ENTRY: a procedure value — a function pointer (ADR-171)
  Area,     // AREA: a region from which BASED storage is allocated (rule (20))
  Offset,   // OFFSET: a locator into an AREA (rule (22))
  Complex,  // COMPLEX: a pair of FLOAT real/imaginary parts (QR2.2/CM5)
  Task,     // TASK: a task name for async CALL (rules (15),(79), QR2.8)
  Event,    // EVENT: an event name for CALL/WAIT sync (rules (15),(79),(82), QR2.8)
  Label,    // LABEL: a label variable (rule (21)) — holds a block address
  Void,
};

// One level-numbered structure member (rule 11). Defined after Type: a member's
// `ty` can itself be a Struct, so the mutual reference is broken by storing
// members in Type as unique_ptr. Type stays copyable through a deep-copy
// constructor (see the out-of-line definitions below Member).
struct Member;

// One array axis (rules (12),(13)): a lower and upper bound. A dynamic (runtime)
// upper bound — a general expression, or a `*` adjustable extent — is marked by
// `dyn`; `ub` is then unused and the extent is only known at run time. A dynamic
// (runtime) lower bound is marked by `lbDyn`; `lb` is then a placeholder and the
// live lower bound is evaluated at entry from the symbol's lower-bound
// expression (`dynLb`, the mirror of `dynUb`).
struct Dim {
  int lb = 1;
  int ub = 1;
  bool dyn = false;   // the upper bound is a runtime value (rule (13))
  bool lbDyn = false; // the lower bound is a runtime value (rule (13))
  bool adj = false;   // '*' adjustable extent: the bound comes from the caller (rule (13))
  bool operator==(const Dim& o) const {
    return lb == o.lb && ub == o.ub && dyn == o.dyn && lbDyn == o.lbDyn && adj == o.adj;
  }
};

// Checked arithmetic for extent/stride/byte calculations.
struct CheckedMath {
  // Returns {result, overflowed}
  static inline std::pair<int64_t, bool> mul(int64_t a, int64_t b) {
    __int128 r = (__int128)a * (__int128)b;
    return {(int64_t)r, r > INT64_MAX || r < INT64_MIN};
  }
  static inline std::pair<int64_t, bool> add(int64_t a, int64_t b) {
    __int128 r = (__int128)a + (__int128)b;
    return {(int64_t)r, r > INT64_MAX || r < INT64_MIN};
  }
  static inline std::pair<int64_t, bool> sub(int64_t a, int64_t b) {
    __int128 r = (__int128)a - (__int128)b;
    return {(int64_t)r, r > INT64_MAX || r < INT64_MIN};
  }
};

// One axis descriptor — fully self-describing at runtime.
// Mirrors the information needed for: address calc, bounds checks, LBOUND/HBOUND/DIM,
// cross-section slicing, and callee-side reconstruction.
struct AxisDesc {
  // Provenance: where did this bound come from?
  enum class Provenance {
    DeclConstant,  // compile-time constant from declaration
    CallerExtent,  // '*' adjustable extent — bound passed by caller
    AllocExtent,   // ALLOCATE/FREE or CONTROLLED — bound from allocation
    BasedExtent,   // BASED variable — bound from locator target
    DefinedExtent, // DEFINED overlay — bound from base
    ParamExtent    // parameter array — bound from actual argument
  } provenance = Provenance::DeclConstant;

  // Lifetime scope of this axis descriptor.
  enum class Lifetime {
    Static,        // program lifetime (STATIC storage)
    Automatic,     // procedure/block activation lifetime
    ControlledGen, // CONTROLLED generation lifetime
    BasedAlloc,    // BASED allocation lifetime (explicit ALLOCATE/FREE)
    AreaAlloc      // AREA allocation lifetime
  } lifetime = Lifetime::Automatic;

  // Lower bound (1-origin in PL/I semantics). For dynamic lower bounds,
  // this holds the evaluated value at the provenance point.
  int64_t lower = 1;

  // Upper bound (inclusive). For dynamic extents, this holds the evaluated
  // value at the provenance point. extent = upper - lower + 1.
  int64_t upper = 1;

  // Row-major stride in **elements** (not bytes). Computed as product of
  // extents of all later axes. For the last axis, stride = 1.
  // For dynamic later axes, stride is computed at the provenance point
  // using the live extents of later axes.
  int64_t stride = 1;

  // Byte stride = stride * element_byte_size. Cached for codegen.
  // Element byte size comes from the element type (Type::elementByteSize()).
  int64_t byteStride = 0;

  // Flags
  bool isDynamic = false;       // true if upper/lower/stride evaluated at runtime
  bool isAdjustable = false;    // '*' adjustable extent (rule 13)
  bool isSubscriptRange = true; // false under (NOSUBSCRIPTRANGE)

  // For debugging / diagnostics
  SourceLoc declLoc{};

  // Convenience
  int64_t extent() const { return upper - lower + 1; }
  bool isValid() const { return extent() > 0; }

  bool operator==(const AxisDesc& o) const {
    return provenance == o.provenance && lifetime == o.lifetime && lower == o.lower &&
           upper == o.upper && stride == o.stride && byteStride == o.byteStride &&
           isDynamic == o.isDynamic && isAdjustable == o.isAdjustable &&
           isSubscriptRange == o.isSubscriptRange;
  }
};

struct Type {
  TK k = TK::FixedBin;
  int prec = 15;        // precision: digits (DECIMAL) or bits (BINARY)
  int scale = 0;        // FIXED scale factor q
  int len = 1;          // CHARACTER/BIT length
  bool wideDec = false; // (ADR-191): wide (>18 digit) FIXED DECIMAL held in i128
  bool varying = false; // VARYING (rule 15)
  // VARYINGZ (IBM Enterprise PL/I extension, ADR-168): a varying-length
  // character string whose C-ABI form is NUL-terminated. Internally it reuses
  // the VARYING storage/operations; only the by-value C-entry boundary
  // NUL-terminates. Deliberately not part of type equivalence.
  bool varyingz = false;
  bool varying4 = false; // VARYING4 (z/OS 6.2); storage alias of VARYING in this compiler
  bool ordinal = false;  // ORDINAL (extension, ADR-404): named ordered value set over FIXED BINARY
  std::string ordinalName; // DEFINE ORDINAL type name; part of type equivalence
  // Adjustable CHARACTER length (rule (18)): `CHAR(*)` on a parameter whose
  // length comes from the caller's actual argument at call time, passed as a
  // hidden i64 length argument (mirrors the `*` adjustable array extent).
  bool starLen = false;
  // CONTROLLED dummy association (rule (15)): an ENTRY descriptor parameter
  // marked CONTROLLED; a controlled actual shares its generation stack with
  // the dummy through the hidden i64 slot-key argument (rules (18),(89)).
  // Deliberately not part of type equivalence.
  bool controlled = false;
  // UNALIGNED structure (IBM Enterprise PL/I extension, ADR-169): members are
  // packed with no inter-member padding, matching a C `__attribute__((packed))`
  // struct. Only meaningful when k == TK::Struct; nested members inherit it
  // unless they carry an explicit ALIGNED. Part of type equivalence because a
  // packed and an aligned structure with the same members have different layout.
   bool unaligned = false;
   // ALIGNED(n) explicit alignment override (z/OS 6.2); 0 = natural/default.
   int align = 0;
  // IMAGINARY (IBM Enterprise PL/I extension, ADR-364): a COMPLEX-typed variable
  // whose real part is always zero; a real value assigned to it is stored as
  // (0, value). Deliberately not part of type equivalence.
  bool imaginary = false;
  // Union overlay (ADR-202, Subset-G extension): all members start at offset 0,
  // sharing storage. Part of layout but not type equivalence — a union and a
  // non-union struct with the same members have different layout.
  bool isUnion = false;
  // PICTURE('...') (rules (19),(146)-(148), ADR-290): storage is a fixed
  // CHARACTER(len); the template is what a numeric assignment formats
  // through. Deliberately not part of type equivalence: the value's storage
  // type is CHARACTER, so picture and plain character values compare as
  // strings. Only a numeric source is accepted for a numeric picture.
  std::string picture;
  // Array dimension bounds per axis — rules (12),(13). Empty for a scalar.
  // `len`/`prec`/... describe the element type.
  std::vector<Dim> dims;
  // Structure members (rule 11), in declaration order. Only meaningful when
  // k == TK::Struct.
  std::vector<std::unique_ptr<Member>> members;

  // For parameter arrays: descriptor ABI shape.
  // If non-empty, describes the expected ArrayDesc layout at call sites.
  std::vector<AxisDesc> paramAxes;

  // ENTRY signature descriptor carried on TK::Entry types so entry variables,
  // arrays of entries and structure-member entries are self-describing.
  std::vector<Type> entryParams;
  bool entryIsFunction = false;
  std::shared_ptr<Type> entryRetTy;
  // Per-parameter passing attributes (ENTRY descriptor or parameter decl).
  bool paramByVal = false;
  bool paramByAddr = false;
  int paramDir = 0;           // 0 default, 1 INONLY, 2 INOUT, 3 OUTONLY
  bool limitedEntry = false;  // LIMITED ENTRY value or parameter
  // Unresolved descriptor references (TYPE name / LIKE ref), resolved by sema.
  std::string typeRef;
  std::string likeRef;
  bool wildcardDescr = false; // entry(*) descriptor wildcard parameter
  // Strong DEFINE STRUCTURE type identity (non-zero on a strong struct type)
  // and typed HANDLE target strong type id (handleId != 0 means HANDLE).
  int strongId = 0;
  int handleId = 0;

  // Copy/move/destroy are custom (deep-copy members) and defined below Member.
  Type() = default;
  Type(const Type& o);
  Type& operator=(const Type& o);
  Type(Type&& o) noexcept;
  Type& operator=(Type&& o) noexcept;
  ~Type() = default;

  bool operator==(const Type&) const; // defined below Member
  bool operator!=(const Type&) const;

  bool isArray() const { return !dims.empty(); }
  bool isStruct() const { return k == TK::Struct; }
  // True when any axis has a runtime (dynamic) extent (rule (13)).
  bool isDynamic() const {
    for (const auto& d : dims)
      if (d.dyn || d.lbDyn)
        return true;
    return false;
  }
  // The scalar type of one element (dims cleared).
  Type elementType() const {
    Type t = *this;
    t.dims.clear();
    return t;
  }

  static Type fixedBin(int p = 15, int q = 0) {
    Type t;
    t.k = TK::FixedBin;
    t.prec = p;
    t.scale = q;
    return t;
  }
  static Type fixedDec(int p = 5, int q = 0) {
    Type t;
    t.k = TK::FixedDec;
    t.prec = p;
    t.scale = q;
    t.wideDec = p > 18; // ADR-191: genuinely wide declared DECIMAL -> i128
    return t;
  }
  static Type flt(int p = 6) {
    Type t;
    t.k = TK::Float;
    t.prec = p;
    return t;
  }
  static Type chr(int n, bool vary = false) {
    Type t;
    t.k = TK::Char;
    t.len = n;
    t.varying = vary;
    return t;
  }
  static Type bit(int n = 1, bool vary = false) {
    Type t;
    t.k = TK::Bit;
    t.len = n;
    t.varying = vary;
    return t;
  }
  static Type voidTy() {
    Type t;
    t.k = TK::Void;
    return t;
  }
  static Type ptr() {
    Type t;
    t.k = TK::Pointer;
    return t;
  }
  // An ENTRY value (IBM Enterprise PL/I ENTRY VARIABLE extension, ADR-171): a
  // procedure pointer. Self-describing overload also records the parameter
  // descriptors and result type directly on the Type.
  static Type entryTy(const std::vector<Type>& params, bool isFn = false,
                      const Type& ret = Type::voidTy()) {
    Type t;
    t.k = TK::Entry;
    t.entryParams = params;
    t.entryIsFunction = isFn;
    if (isFn)
      t.entryRetTy = std::make_shared<Type>(ret);
    return t;
  }
  static Type entryTy() {
    Type t;
    t.k = TK::Entry;
    return t;
  }
  // A complex value (QR2.2/CM5): a pair of FLOAT real/imaginary parts.
  static Type complexTy() {
    Type t;
    t.k = TK::Complex;
    t.prec = 6;
    return t;
  }
  // An AREA (rule (20)): a region of storage from which BASED allocations are
  // made and to which they are freed. Lowered to a pointer to a runtime region.
  static Type areaTy() {
    Type t;
    t.k = TK::Area;
    return t;
  }
  // An OFFSET (rule (22)): a locator into an AREA. Lowered internally to an
  // opaque address (the same LLVM representation as POINTER); the type stays
  // distinct so the area options of ALLOCATE/FREE and BASED are checked.
  static Type offsetTy() {
    Type t;
    t.k = TK::Offset;
    return t;
  }
  // A task name (QR2.8): an opaque handle set by CALL TASK, read by PRIORITY.
  static Type taskTy() {
    Type t;
    t.k = TK::Task;
    return t;
  }
  // An event name (QR2.8): a completion flag (0 incomplete, 1 complete).
  static Type eventTy() {
    Type t;
    t.k = TK::Event;
    return t;
  }
  // A label variable (rule (21)): holds a block address for indirect GO TO.
  static Type labelTy() {
    Type t;
    t.k = TK::Label;
    return t;
  }
  // Build a structure type from its level-numbered members (rule 11).
  static Type structTy(std::vector<Member> m);

  bool isFixed() const { return k == TK::FixedBin || k == TK::FixedDec; }
  bool isNumeric() const { return isFixed() || k == TK::Float; }
  bool isChar() const { return k == TK::Char; }
  bool isBit() const { return k == TK::Bit; }
  bool isPointer() const { return k == TK::Pointer; }
  bool isEntry() const { return k == TK::Entry; }
  bool isArea() const { return k == TK::Area; }
  bool isOffset() const { return k == TK::Offset; }
  // A locator value: POINTER or OFFSET (rules (15),(22)). Both are opaque
  // addresses at run time; the distinction is enforced in sema.
  bool isLocator() const { return k == TK::Pointer || k == TK::Offset || k == TK::Area; }
  bool isVoid() const { return k == TK::Void; }
  bool isComplex() const { return k == TK::Complex; }
  bool isImaginary() const { return k == TK::Complex && imaginary; }
  bool isTask() const { return k == TK::Task; }
  bool isEvent() const { return k == TK::Event; }
  bool isLabel() const { return k == TK::Label; }

  // Element byte size (target-independent, for stride/byteStride calc).
  int64_t elementByteSize() const;

  // Integer width chosen for FIXED values (M0 keeps FIXED scale 0 only).
  // FixedDec: <=9 digits fit an i32, <=18 fit an i64; a genuinely wide
  // (>18 digit) DECIMAL — flagged by `wideDec`, not the inflated prec sentinel
  // of an arithmetic-result type — is held in an i128 (~38 digits, covering the
  // PL/I maximum of 31 digits) so accumulators like grand DECIMAL(25,2) over
  // 30M iterations don't overflow (ADR-191).
  int intBits() const {
     if (k == TK::FixedBin)
       return prec <= 31 ? 32 : (prec <= 63 ? 64 : 128);
    if (k == TK::FixedDec) {
      if (wideDec)
        return 128;
      return prec <= 9 ? 32 : 64;
    }
    return 32;
  }

  // Human readable attribute list, used in diagnostics.
  std::string desc() const {
    switch (k) {
    case TK::FixedBin:
      if (ordinal) return "ORDINAL(" + ordinalName + ")";
      return "FIXED BINARY(" + std::to_string(prec) + "," + std::to_string(scale) + ")";
    case TK::FixedDec:
      return "FIXED DECIMAL(" + std::to_string(prec) + "," + std::to_string(scale) + ")";
    case TK::Float:
      return "FLOAT DECIMAL(" + std::to_string(prec) + ")";
    case TK::Char:
      if (!picture.empty())
        return "PICTURE('" + picture + "')";
      return "CHARACTER(" + std::to_string(len) + ")" +
             (varyingz  ? " VARYINGZ"
              : varying ? " VARYING"
                        : "");
    case TK::Bit:
      return "BIT(" + std::to_string(len) + ")";
    case TK::Struct:
      return "STRUCT";
    case TK::Pointer:
      return "POINTER";
    case TK::Entry:
      return "ENTRY";
    case TK::Area:
      return "AREA";
    case TK::Offset:
      return "OFFSET";
    case TK::Complex:
      return "COMPLEX";
    case TK::Task:
      return "TASK";
    case TK::Event:
      return "EVENT";
    case TK::Label:
      return "LABEL";
    case TK::Void:
      return "VOID";
    }
    return "?";
  }
};

// Complete array descriptor passed to callees and used for runtime ops.
// One per array variable/parameter. Owned by the activation/generation that
// allocates the array storage.
struct ArrayDesc {
  // Per-axis descriptors (rank = axes.size())
  std::vector<AxisDesc> axes;

  // Total element count (product of extents). Cached.
  int64_t totalElements = 0;

  // Total byte size = totalElements * elementByteSize.
  int64_t totalBytes = 0;

  // Element type (without dimensions) — for byte-size calc and type checks.
  Type elementTy;

  // Base address of the array data (set at allocation/entry).
  // For automatic arrays: stack address from alloca.
  // For CONTROLLED: current generation buffer.
  // For BASED: locator address.
  // For parameters: caller's base address (by reference).
  void* baseAddr = nullptr;

  // Ownership: who frees this descriptor's storage?
  enum class Owner { Caller, Callee, Automatic, Controlled, Based, Area } owner = Owner::Automatic;

  // For CONTROLLED: generation stack index (ctlSlot).
  int ctlSlot = -1;

  // For BASED: the locator Symbol (POINTER/OFFSET) that addresses it.
  Symbol* basedLocator = nullptr;

  // For AREA: the AREA Symbol this allocation lives in.
  Symbol* areaSymbol = nullptr;

  // Constructor from Type + runtime bounds (used at declaration site).
  static ArrayDesc fromType(const Type& ty, const std::vector<HExpr*>& dynBounds,
                            const std::vector<HExpr*>& dynLbBounds, Symbol* sym);
};

// One level-numbered structure member (rule 11). Structures may nest: a
// member's `ty` can itself be a Struct.
struct Member {
  std::string name;
  Type ty{};
};

inline Type::Type(const Type& o) { *this = o; }

inline Type& Type::operator=(const Type& o) {
  if (this == &o)
    return *this;
  k = o.k;
  prec = o.prec;
  scale = o.scale;
  len = o.len;
  wideDec = o.wideDec;
  varying = o.varying;
  varyingz = o.varyingz;
  varying4 = o.varying4;
  ordinal = o.ordinal;
  ordinalName = o.ordinalName;
  starLen = o.starLen;
  controlled = o.controlled;
  unaligned = o.unaligned;
  align = o.align; // ALIGNED(n) explicit alignment override (z/OS 6.2)
  imaginary = o.imaginary; // IMAGINARY flag (ADR-364)
  isUnion = o.isUnion;     // Union overlay layout (ADR-202)
  picture = o.picture;
  dims = o.dims;
  paramAxes = o.paramAxes;
  entryParams = o.entryParams;
  entryIsFunction = o.entryIsFunction;
  entryRetTy = o.entryRetTy ? std::make_shared<Type>(*o.entryRetTy) : nullptr;
  paramByVal = o.paramByVal;
  paramByAddr = o.paramByAddr;
  paramDir = o.paramDir;
  limitedEntry = o.limitedEntry;
  typeRef = o.typeRef;
  likeRef = o.likeRef;
  wildcardDescr = o.wildcardDescr;
  strongId = o.strongId;
  handleId = o.handleId;
  members.clear();
  members.reserve(o.members.size());
  for (const auto& m : o.members)
    members.push_back(std::make_unique<Member>(*m));
  return *this;
}

inline Type::Type(Type&& o) noexcept = default;
inline Type& Type::operator=(Type&& o) noexcept = default;

inline bool Type::operator==(const Type& o) const {
  if (k != o.k || prec != o.prec || scale != o.scale || len != o.len || varying != o.varying ||
      starLen != o.starLen || unaligned != o.unaligned || isUnion != o.isUnion ||
      wideDec != o.wideDec || ordinal != o.ordinal || ordinalName != o.ordinalName || dims != o.dims || paramAxes != o.paramAxes)
    return false;
  if (members.size() != o.members.size())
    return false;
  for (size_t i = 0; i < members.size(); ++i)
    if (members[i]->name != o.members[i]->name || !(members[i]->ty == o.members[i]->ty))
      return false;
  return true;
}
inline bool Type::operator!=(const Type& o) const { return !(*this == o); }

inline Type Type::structTy(std::vector<Member> m) {
  Type t;
  t.k = TK::Struct;
  t.members.reserve(m.size());
  for (auto& mm : m)
    t.members.push_back(std::make_unique<Member>(std::move(mm)));
  return t;
}
