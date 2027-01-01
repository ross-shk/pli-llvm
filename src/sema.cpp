// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
#include "sema.h"
#include "constfold.h"
#include "irgen_decisions.h" // pli::classifyPicture: the picture digit layout (ADR-288)
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <functional>
#include <set>
#include <unordered_map>
#include <unordered_set>

// Empty ALLOCATE bound list for items beyond the vector (defensive; every
// pushed item carries its own list, empty = bare ALLOCATE).
static const std::vector<Stmt::AllocBound> emptyAllocBounds;

// An INITIAL iteration factor expands into one vector slot per repetition:
// cap it so a short source line cannot ask for gigabytes of memory. The
// declared element count bounds it further where it is known.
static const long long kMaxInitElems = 1LL << 20;

// True when a structure type contains a dynamic (runtime-extent) array member
// (rule 13); forward-declared here because resolveStructReturn (rule 127) and
// LIKE/assignment (rules 43,127) both use it.
static bool hasDynamicMember(const Type& ty);

// Collect field paths of every dynamic-array member in a structure type (rule 13),
// relative to the structure root; nested structures recurse. Mirrors irgen's
// collectDynMemberPaths.
static void collectDynMemberPaths(const Type& ty, std::vector<unsigned>& prefix,
                                  std::vector<std::vector<unsigned>>& out) {
  for (unsigned i = 0; i < ty.members.size(); ++i) {
    const Type& m = ty.members[i]->ty;
    prefix.push_back(i);
    if (m.isArray() && m.isDynamic())
      out.push_back(prefix);
    else if (m.isStruct())
      collectDynMemberPaths(m, prefix, out);
    prefix.pop_back();
  }
}

// An AREA reference (rule (20)): a scalar AREA variable or one element of an
// AREA array. A whole AREA array is a buffer of regions, not a region.
static bool isAreaRef(const Expr* e) {
  return e && (e->kind == Expr::VarRef || e->kind == Expr::Subscript) && e->ty.isArea() &&
         !e->ty.isArray();
}

// True when an expression is a POINTER or OFFSET variable/element (a sink for SET/ALLOCATE).
static bool isPointerSink(const Expr* e) {
  return e && (e->kind == Expr::VarRef || e->kind == Expr::Subscript) && e->sym &&
         (e->sym->ty.isPointer() || e->sym->ty.isOffset());
}

// True when an expression is a BASED variable or element (target for LOCATE).
static bool isBased(const Expr* e) {
  return e && (e->kind == Expr::VarRef || e->kind == Expr::Subscript) && e->sym &&
         e->sym->isBased();
}

// True when an expression is an EVENT variable or element (target for EVENT).
static bool isEventSink(const Expr* e) {
  return e && (e->kind == Expr::VarRef || e->kind == Expr::Subscript) && e->sym &&
         e->sym->ty.isEvent();
}

// Synthesize a VarRef to an AREA symbol for an implicit IN option (ADR-317).
static ExprP makeAreaRef(Symbol* area, SourceLoc loc) {
  auto e = std::make_unique<Expr>();
  e->kind = Expr::VarRef;
  e->loc = loc;
  e->name = area->name;
  e->sym = area;
  e->ty = area->ty;
  return e;
}

// Record an implicit IN ( area ) expression on an ALLOCATE or FREE item.
static Expr* setImplicitArea(std::vector<ExprP>& areas, size_t i, Symbol* area, SourceLoc loc) {
  if (i >= areas.size())
    areas.resize(i + 1);
  areas[i] = makeAreaRef(area, loc);
  return areas[i].get();
}

// FNV-1a 32-bit hash — deterministic per-name so all compilation units agree
// on the integer key for a given name (cross-object SIGNAL and CONTROLLED slot
// assignment). Defined below; forward-declared for the earlier DECLARE pass.
static unsigned fnv1a(const char* s, size_t len);

// Split a ': ... :' designator's raw text on blanks (ADR-206/207/208).
// Defined below; forward-declared for the Call pre-pass in typeExpr.
static std::vector<std::string> splitDesignator(const std::string& raw);

// True when a value can address an element: a scale-0 FIXED (rule 126,
// ADR-277). Defined below; forward-declared for the DEFINED subscript check.
static bool isIntegerSubscriptType(const Type& t);

// Element count of a fixed-extent array (rule (12)); -1 for an empty or
// runtime (dynamic/adjustable) axis.
static long long fixedElemCount(const Type& t);

// Natural alignment in bytes of a type (for struct layout padding).
static unsigned typeAlignBytes(const Type& t);

// Storage size in bytes of one scalar for a DEFINED whole-base overlay
// (rule 24): two scalars with equal size share the base's address, each
// reference loading/storing through its own declared type. Returns -1 when
// the type has no fixed scalar size (arrays, structs, varying strings and
// opaque handles stay same-type-only).
static long long definedScalarBytes(const Type& t) {
  if (t.isArray() || t.isStruct() || t.varying || t.starLen)
    return -1;
  switch (t.k) {
  case TK::FixedBin:
  case TK::FixedDec:
    return t.intBits() / 8;
  case TK::Float:
    return 8; // lowered to double
  case TK::Complex:
    return 16; // lowered to a pair of doubles
  case TK::Char:
    return t.len;
  case TK::Bit:
    return (t.len + 7) / 8;
  case TK::Task:
  case TK::Event:
    return 4; // lowered to an i32 handle/flag
  default:
    return -1; // POINTER/OFFSET/AREA/ENTRY/VOID stay same-type-only
  }
}

// Natural alignment in bytes of a type (for struct layout padding).
// Mirrors LLVM's ABI alignment for the given type.
static unsigned typeAlignBytes(const Type& t) {
  if (t.isArray())
    return typeAlignBytes(t.elementType());
  if (t.isStruct()) {
    if (t.isUnion)
      return 1; // union is byte array (ADR-202)
    if (t.unaligned)
      return 1; // packed struct
    unsigned maxAlign = 1;
    for (const auto& m : t.members) {
      maxAlign = std::max(maxAlign, typeAlignBytes(m->ty));
    }
    return maxAlign;
  }
  switch (t.k) {
  case TK::FixedBin:
  case TK::FixedDec: {
    int bits = t.intBits();
    if (bits == 128)
      return 16;
    if (bits >= 64)
      return 8;
    if (bits >= 32)
      return 4;
    if (bits >= 16)
      return 2;
    return 1;
  }
  case TK::Float:
    return 8;
  case TK::Complex:
    return 8; // pair of doubles
  case TK::Char:
    return t.varying ? 4 : 1; // varying: i32 + data; non-varying: byte array
  case TK::Bit:
    return 1; // byte array
  case TK::Task:
  case TK::Event:
    return 4;
  case TK::Pointer:
  case TK::Offset:
  case TK::Area:
  case TK::Entry:
  case TK::Label:
    return 8; // 64-bit pointers
  default:
    return 1;
  }
}

// Total storage size in bytes of a (possibly aggregate) type for a DEFINED
// overlay (rule 24). Returns -1 when the size cannot be determined at compile
// time (runtime extent, VARYING, POINTER/OFFSET/AREA/ENTRY/VOID leaf, or
// dynamic array member). For an aligned structure each member is padded up to
// its natural alignment; an UNALIGNED structure is packed with no inter-member
// padding. A UNION is a byte array sized to the largest member (ADR-202).
static long long typeStorageBytes(const Type& t) {
  if (t.isArray()) {
    long long n = fixedElemCount(t);
    if (n < 0)
      return -1;
    long long e = typeStorageBytes(t.elementType());
    if (e < 0)
      return -1;
    return n * e;
  }
  if (t.isStruct()) {
    if (t.isUnion) {
      // UNION: size of largest member
      long long maxSize = 0;
      for (const auto& m : t.members) {
        long long ms = typeStorageBytes(m->ty);
        if (ms < 0)
          return -1;
        if (ms > maxSize)
          maxSize = ms;
      }
      return maxSize > 0 ? maxSize : -1;
    }
    long long total = 0;
    for (const auto& m : t.members) {
      long long ms = typeStorageBytes(m->ty);
      if (ms < 0)
        return -1;
      if (!t.unaligned) {
        unsigned align = typeAlignBytes(m->ty);
        if (align > 1) {
          long long pad = (align - (total % align)) % align;
          total += pad;
        }
      }
      total += ms;
    }
    // Tail padding to the structure's own alignment (aligned structs only).
    if (!t.unaligned && total > 0) {
      unsigned align = typeAlignBytes(t);
      if (align > 1) {
        long long pad = (align - (total % align)) % align;
        total += pad;
      }
    }
    return total > 0 ? total : -1;
  }
  return definedScalarBytes(t);
}

// Characters in one CHARACTER string or CHARACTER array for a POSITION overlay
// (rule 24): IBM's string-overlay defining counts characters from the base's
// first character across every element. Returns -1 for a non-CHARACTER, varying
// or runtime-extent type.
static long long definedCharUnits(const Type& t) {
  if (!t.isChar() || t.varying || t.starLen)
    return -1;
  long long n = 1;
  for (const Dim& d : t.dims) {
    if (d.dyn || d.lbDyn || d.adj || d.ub < d.lb)
      return -1;
    n *= d.ub - d.lb + 1;
  }
  return n * t.len;
}

// Element count of a fixed-extent array (rule (12)); -1 for an empty or
// runtime (dynamic/adjustable) axis, which a DEFINED overlay cannot check at
// compile time.
static long long fixedElemCount(const Type& t) {
  long long n = 1;
  for (const Dim& d : t.dims) {
    if (d.dyn || d.lbDyn || d.adj || d.ub < d.lb)
      return -1;
    n *= d.ub - d.lb + 1;
  }
  return n;
}

// True when an array axis has a runtime extent (rule (13)): a dynamic DECLARE
// bound or an adjustable `*` axis. A DEFINED element overlay needs the base's
// compile-time shape to compute its flat offset, so such a base is diagnosed.
static bool hasRuntimeExtent(const Type& t) {
  for (const Dim& d : t.dims)
    if (d.dyn || d.lbDyn || d.adj)
      return true;
  return false;
}

// POSITION fit check shared by both overlay forms (rule 24): the item starts at
// character `pos` (1-based) and must end inside a base of `baseUnits`
// characters.
static bool definedPosFits(Diags& d_, SourceLoc loc, long long pos, long long itemUnits,
                           long long baseUnits, const char* what) {
  if (pos < 1) {
    d_.error(loc, "POSITION must be 1 or greater", "(24)");
    return false;
  }
  if (pos - 1 + itemUnits > baseUnits) {
    d_.error(loc,
             std::string("the DEFINED item does not fit into its ") + what + " at POSITION(" +
                 std::to_string(pos) + ")",
             "(24)");
    return false;
  }
  return true;
}

// FIXED op FIXED -> FIXED with the wider precision and the larger scale;
// anything involving FLOAT is FLOAT. This is the *common* result type for
// +,-,comparison (and MIN/MAX/MOD), where a mixed-scale operand is rescaled
// up to the common scale (ADR-006). The product (`*`, MULTIPLY) uses
// mulResultType instead, whose scale is the sum of the operand scales.
Type arithResultType(const Type& a, const Type& b) {
  if (a.k == TK::Float || b.k == TK::Float)
    return Type::flt(std::max(a.k == TK::Float ? a.prec : 6, b.k == TK::Float ? b.prec : 6));
  int bits = std::max(a.intBits(), b.intBits());
  int p;
  if (a.k == TK::FixedBin && b.k == TK::FixedBin)
    p = bits >= 128 ? 127 : (bits >= 64 ? 63 : 31);
  else if (a.k == TK::FixedBin || b.k == TK::FixedBin) {
    int bp = a.k == TK::FixedBin ? a.prec : b.prec;
    if (bp < 31) bp = 31;
    if (bp > 127) bp = 127;
    p = bp;
  } else
    p = bits == 64 ? 63 : 31;
  // A common DECIMAL type only when both operands are DECIMAL: FIXED BINARY
  // scale is 2-based (2^q) and must not be rescaled by powers of ten.
  bool dec = a.k == TK::FixedDec && b.k == TK::FixedDec;
  Type t = dec ? Type::fixedDec(p, std::max(a.scale, b.scale))
               : Type::fixedBin(p, std::max(a.scale, b.scale));
  if (dec) {
    // The sentinel prec (31/63) is a storage-class hint, not a declared
    // precision, so the factory's wideDec (prec>18) must not take it: a wide
    // result is wide only when an operand is genuinely wide (ADR-191), and
    // propagates i128 storage from it.
    t.wideDec = a.wideDec || b.wideDec;
  }
  return t;
}

// Product of two FIXED operands: the scale of the result is the sum of the
// operand scales, since the stored integers multiply directly (ADR-006).
static Type mulResultType(const Type& a, const Type& b) {
  if (a.k == TK::Float || b.k == TK::Float)
    return arithResultType(a, b);
  // FLOAT only for a genuine cross-base product: a fractional FIXED BINARY
  // operand (base-2 scale > 0) times a DECIMAL operand. A binary scale (2^q)
  // cannot represent a non-dyadic decimal fraction, so the product is lossy in
  // FLOAT only when the BINARY operand is itself fractional. An integer BINARY
  // (scale 0) times a DECIMAL(scale>0) is an exact fixed product: the raw
  // scaled integers multiply directly (product scale = sum of scales,
  // ADR-006/056), so i*1.99 lowers to a single imul with no FLOAT conversion.
  // DECIMAL*DECIMAL and BINARY*BINARY are unchanged.
  if ((a.k == TK::FixedBin && b.k == TK::FixedDec && a.scale > 0) ||
      (a.k == TK::FixedDec && b.k == TK::FixedBin && b.scale > 0))
    return Type::flt(std::max(6, std::max(a.prec, b.prec)));
  Type t = arithResultType(a, b);
  // A BINARY * fractional DECIMAL product is decimal-scaled: the stored
  // integers multiply directly (ADR-006/056), so the result kind is DECIMAL
  // even though arithResultType returned BINARY (it only yields DECIMAL when
  // both operands are DECIMAL). Binary * integer DECIMAL (scale 0) keeps the
  // existing BINARY kind — no widening for the common 3*n case.
  if (t.k != TK::FixedDec && ((a.k == TK::FixedBin && b.k == TK::FixedDec && b.scale > 0) ||
                              (a.k == TK::FixedDec && b.k == TK::FixedBin && a.scale > 0)))
    t.k = TK::FixedDec;
  // ADR-191: widen storage to i128 when a FIXED DECIMAL product can outgrow
  // an i64. Multiplication grows digit-count by the sum of operand precisions
  // (ADR-056); a DECIMAL*DECIMAL product with a.prec+b.prec > 18 needs i128 so
  // `total*rate` (DEC18*DEC5 = 23 digits, ~1.6e19 > i64 max) stays exact. The
  // size trap (magTrap) checks the rescaled *target* value, not the raw product,
  // so widening the product does not over-trap on assignment.
  if (t.k == TK::FixedDec) {
    if (a.k == TK::FixedDec && b.k == TK::FixedDec)
      t.prec = std::min(a.prec + b.prec, 31);
    t.wideDec = a.wideDec || b.wideDec || t.prec > 18;
  }
  t.scale = a.scale + b.scale;
  return t;
}

// FIXED/FIXED division (rule 121, ADR-361/362): RULES(IBM) gives the result the
// implementation maximum precision and the scale maxP - p1 + q1 - q2, so a
// quotient keeps its fraction instead of widening to FLOAT. Same-base DECIMAL
// stays decimal; every other FIXED pair is binary, after converting a DECIMAL
// operand to its binary view (IBM Appendix 1, ADR-362). A negative scale (the
// integer part is wider than the raw quotient) is allowed per Y33-6003-0 §4.5;
// the lowering then scales the raw quotient up and raises FIXEDOVERFLOW past
// the maximum.
static Type divResultType(const Type& a, const Type& b) {
  const bool bothDec = a.k == TK::FixedDec && b.k == TK::FixedDec;
  const bool bothBin = a.k == TK::FixedBin && b.k == TK::FixedBin;
  int maxP;
  if (bothDec) maxP = 31;
  else if (bothBin) maxP = std::max(a.intBits(), b.intBits()) >= 128 ? 127 : 63;
  else {
    int bp = a.k == TK::FixedBin ? a.prec : b.prec;
    maxP = bp >= 64 ? 127 : 63;
  }
  int p1 = a.prec, q1 = a.scale, q2 = b.scale;
  if (!bothDec && a.k != b.k) {
    // Mixed bases: IBM converts the DECIMAL operand to binary before the
    // operation, and the formula uses the converted precision and scale. The
    // binary scale maximum is M-1; a wider decimal scale is capped there.
    if (a.k == TK::FixedDec) {
      p1 = decToBinDigits(a.prec);
      q1 = std::min(62, decToBinScale(a.scale));
    }
    if (b.k == TK::FixedDec)
      q2 = std::min(62, decToBinScale(b.scale));
  }
  int q = maxP - p1 + q1 - q2;
  // A negative result scale is clamped to 0 (ADR-361): the lowering scales the
  // raw quotient up into the scale-0 result, so a negative scale here would
  // rescale that value a second time. The quotient's value is unchanged - the
  // scale-0 raw is the quotient - but a negative-scale result type would
  // carry a raw too small to represent it (1 / 2**-62 needs 124 raw bits).
  if (q < 0)
    q = 0;
  return bothDec ? Type::fixedDec(31, q) : Type::fixedBin(maxP, q);
}

// Cross-section (rule 126): a subscript list containing at least one '*'. The
// result is an array whose rank and bounds are those of the '*' axes, in axis
// order; each non-'*' axis is collapsed by its fixed index. Returns true and
// fills `reduced` (the reduced-dim array type) and `nStar` when `e` is a
// cross-section, else returns false.
static bool crossSectionType(const Expr* e, const Type& full, Type& reduced, int& nStar) {
  bool isCross = false;
  nStar = 0;
  Type r = full.elementType();
  r.dims.clear();
  for (size_t k = 0; k < e->args.size() && k < full.dims.size(); ++k) {
    if (e->args[k]->kind == Expr::Star) {
      isCross = true;
      ++nStar;
      r.dims.push_back(full.dims[k]);
    }
  }
  if (!isCross)
    return false;
  reduced = r;
  return true;
}

// Complex arithmetic (QR2.2/CM5): an operator serves complex operands when
// both sides are complex or numeric with at least one side complex; the
// result is always a complex value.
static bool complexArith(const Type& a, const Type& b) {
  bool ac = a.isComplex() || a.isNumeric();
  bool bc = b.isComplex() || b.isNumeric();
  return ac && bc && (a.isComplex() || b.isComplex());
}

Scope* Sema::scopeFor(Proc* p) {
  auto it = procScopes_.find(p);
  if (it != procScopes_.end())
    return it->second;
  auto sc = std::make_unique<Scope>();
  sc->parent = p->parent ? scopeFor(p->parent) : rootScope_;
  Scope* raw = sc.get();
  raw->procScope = raw; // an implicit declaration lands in the procedure's scope
  scopes_.push_back(std::move(sc));
  procScopes_[p] = raw;
  return raw;
}

Symbol* Sema::lookup(Scope* sc, const std::string& n) {
  for (Scope* s = sc; s; s = s->parent) {
    auto it = s->tab.find(n);
    if (it != s->tab.end())
      return it->second;
  }
  return nullptr;
}

Symbol* Sema::declare(Scope* sc, const std::string& n, Type t, SourceLoc l, Symbol::Kind k,
                      bool isStatic) {
  auto it = sc->tab.find(n);
  if (it != sc->tab.end()) {
    d_.error(l, "'" + n + "' is already declared in this block", "(9)");
    d_.note(it->second->loc, "previous declaration was here");
    return it->second;
  }
  auto sym = std::make_unique<Symbol>();
  sym->name = n;
  sym->ty = t;
  sym->loc = l;
  sym->kind = k;
  sym->isStatic = isStatic;
  // The irName must be unique module-wide: a name declared in a nested
  // BEGIN block shadows an outer one of the same spelling (rule (68)), and the
  // two symbols still need distinct storage. Disambiguate with a numeric suffix.
  // ADR-393: the LLVM-facing name spells the identifier lowercase; the lookup
  // key `n` keeps the internal upper-cased fold.
  std::string base = (k == Symbol::Param) ? "%" + pli::extSymbol(n) + ".ptr"
                     : isStatic           ? "@pli_g_" + pli::extSymbol(n)
                                          : "%" + pli::extSymbol(n) + ".addr";
  std::string ir = base;
  for (int d = 1; !irNames_.insert(ir).second; ++d)
    ir = base + "$" + std::to_string(d);
  sym->irName = ir;
  Symbol* raw = sym.get();
  owned_.push_back(std::move(sym));
  sc->tab[n] = raw;
  sc->order.push_back(raw);
  if (k != Symbol::ProcName)
    storage_.push_back(raw);
  return raw;
}

// Implicit declaration (Y33-6003: an identifier beginning with I through N is
// FIXED BINARY REAL with default precision; any other initial letter gives
// FLOAT DECIMAL REAL). TR 25.084 defines only the syntax, not these defaults.
Symbol* Sema::implicitDeclare(Scope* sc, const std::string& n, SourceLoc l, bool isStatic) {
  char c = n.empty() ? 'X' : n[0];
  Type t = (c >= 'I' && c <= 'N') ? Type::fixedBin(15, 0) : Type::flt(6);
  // An implicit declaration (rule (130)) is established in the procedure's
  // scope, not in the block that first used the name: a BEGIN block opens a
  // child scope (rule (68)), but the implicitly declared variable belongs to
  // the procedure and stays visible after the block ends. Declaring it in the
  // procedure's scope also keeps one name to one variable, so a later use
  // outside the block reaches the same storage.
  Scope* target = sc->procScope ? sc->procScope : sc;
  if (Symbol* existing = lookup(target, n))
    return existing;
  Symbol* s = declare(target, n, t, l, Symbol::Var, isStatic);
  s->implicit = true;
  d_.warn(l, "'" + n + "' is not declared; implicitly " + t.desc(), "(130)");
  return s;
}

// Extension (ADR-109): resolve PACKAGE EXPORTS against hoisted members,
// marking listed member procedures external. Runs before pass 1 assigns
// linkage, so exports keep their upper-cased external names.
void Sema::resolvePackageExports() {
  for (auto& p : prog_->procs) {
    if (!p->isPackage)
      continue;
    for (const auto& en : p->exports) {
      Proc* m = nullptr;
      for (auto& q : prog_->procs)
        if (q->parent == p.get() && q->name == en) {
          m = q.get();
          break;
        }
      if (!m) {
        d_.error(p->loc,
                 "EXPORTS name '" + en + "' is not a procedure of package '" + p->name +
                     "' (ADR-109)",
                 "");
        continue;
      }
      if (m->isMain) {
        d_.error(p->loc, "cannot EXPORT the MAIN procedure '" + en + "' (ADR-109)", "");
        continue;
      }
      m->isExternal = true;
    }
  }
}

static const Type* lookupAlias(Scope* sc, const std::string& name);

// Extension (ADR-109): a package contributes scope and linkage only; DECLARE
// statements inside a PACKAGE body are collected into rootScope_ during pass
// 1b so they become module-scope globals accessible by member procedures.
void Sema::processPackage(Proc* p) {
  for (auto& b : p->body) {
    if (!b || b->kind == Stmt::Null || b->kind == Stmt::Declare ||
        b->kind == Stmt::DefineAlias || b->kind == Stmt::DefineOrdinal ||
        b->kind == Stmt::DefineStructure)
      continue; // DECLAREs and DEFINEs handled in pass 1b; bodies hoisted
    d_.error(b->loc,
             "only DECLARE, DEFINE and PROCEDURE may appear in a PACKAGE body (ADR-109)", "");
  }
}

bool Sema::run(Program& prog, bool compileOnly) {
  prog_ = &prog;

  // Pass 1: every procedure name is visible in its parent's scope, so that
  // CALL can be resolved regardless of textual order. External procedures
  // share a program-level scope, so siblings can call each other.
  rootScope_ = new Scope();
  scopes_.push_back(std::unique_ptr<Scope>(rootScope_));

  // Extension (ADR-109): resolve PACKAGE EXPORTS before pass 1 assigns
  // linkage, so listed members keep their upper-cased external names.
  resolvePackageExports();
  // Extension (ADR-114): file-scope DEFINE ALIAS registers in the root
  // scope before any procedure resolves TYPE references against it.
  for (auto& d : prog.defines) {
    if (d && d->kind == Stmt::DefineAlias) {
      Type aty = d->aliasTy;
      if (!d->aliasTypeRef.empty()) {
        const Type* rt = lookupAlias(rootScope_, d->aliasTypeRef);
        if (rt) {
          aty = *rt;
          if (!d->aliasTy.dims.empty())
            aty.dims = d->aliasTy.dims;
        }
      }
      aty = resolveDescrType(aty, rootScope_, d->loc);
      defineAlias(rootScope_, d->name, aty, d->loc);
    }
    if (d && d->kind == Stmt::DefineOrdinal)
      defineOrdinal(rootScope_, d.get(), d->loc, nullptr);
    if (d && d->kind == Stmt::DefineStructure) {
      std::vector<StmtP> body;
      body.push_back(std::move(d));
      collectDecls(body, rootScope_, nullptr, true);
      d = std::move(body[0]);
    }
  }

  for (auto& p : prog.procs) {
    if (p->isPackage)
      continue; // packages declare no symbol and need no irName
    // Rule (42): a top-level non-MAIN procedure is externally linked under
    // its lower-cased name (ADR-393: the identifier's external spelling; the
    // internal fold stays upper-cased), so another translation unit's ENTRY
    // reference resolves at link time. The MAIN procedure keeps its
    // module-private name: only its own `main` shim invokes it. Nested
    // procedures stay module-private unless exported.
    p->isExternal = p->isExternal || (!p->parent && !p->isMain);
    if (p->isExternal) {
      p->irName = "@" + pli::extSymbol(p->name);
      // A default-named external proc spelled into the runtime namespace
      // collides at link time (ADR-393); EXTERNAL('...') avoids the fold.
      if (pli::reservedPrefix(pli::extSymbol(p->name)))
        d_.error(p->loc, "'" + p->name + "' is a default-named external entry spelling a runtime-reserved symbol (" +
                            p->irName + "); rename it or use EXTERNAL('...')", "");
    } else {
      p->irName = "@PLI_" + (p->parent ? pli::extSymbol(p->parent->name) + "$" : std::string()) + pli::extSymbol(p->name);
    }
    // A function procedure's symbol carries its result type so that a
    // function reference (rule (123)) types as the returned value.
    Scope* outer = p->parent ? scopeFor(p->parent) : rootScope_;
    Type symTy = p->isFunction ? p->retTy : Type::voidTy();
    Symbol* s = declare(outer, p->name, symTy, p->loc, Symbol::ProcName, false);
    s->proc = p.get();
    // rule (3) entry-namelist: every extra name is another entry point to
    // the same procedure body, so each resolves to this Proc.
    for (const auto& en : p->entryNames) {
      Symbol* es = declare(outer, en, symTy, p->loc, Symbol::ProcName, false);
      es->proc = p.get();
    }
    // rule (56) ENTRY statements: each labelled entry is callable by name.
    for (auto& st : p->body) {
      if (st && st->kind == Stmt::Entry) {
        Type et = st->entryIsFunction ? st->entryRetTy : Type::voidTy();
        Symbol* es = declare(outer, st->name, et, st->loc, Symbol::ProcName, false);
        es->proc = p.get();
        es->entry = st.get();
      }
    }
  }

  // Extension (ADR-109): collect package-level data BEFORE member proc processing
  // so LIKE references to module-level structures (e.g. CONN_REC) resolve from
  // member procedures. Package-level symbols are registered in rootScope_ as
  // static storage (module-scope globals).
  for (auto& p : prog.procs) {
    if (!p->isPackage)
      continue;
    beginScopes_.clear();
    collectDecls(p->body, scopeFor(p.get()), p.get(), true);
    resolvePendingBased(p.get());
  }

  // Pass 1b: collect every procedure's declarations into its own scope before
  // typing any body, so that a structure-valued function's RETURNS name (rule
  // 127) resolves against an already-declared enclosing template. Runs after
  // pass 1 (procedure names are declared), so INITIAL CALL (rule 27) can resolve
  // its function. processProc (pass 2) skips re-collecting (declsCollected_).
  // Parameters resolve here too, so a caller's argument checks (rules (34),
  // (78)) see every callee's descriptors regardless of procedure order
  // (ADR-094); processProc skips re-resolving them.
  // beginScopes_ is keyed by unique Stmt*, so one clear before the whole
  // collection pass suffices — clearing per procedure would erase the previous
  // procedure's BEGIN scopes before pass 2 checks them (rule (68)).
  beginScopes_.clear();
  for (auto& p : prog.procs) {
    if (p->isPackage)
      continue;
    collectDecls(p->body, scopeFor(p.get()), p.get(), false);
    // BASED bases resolve before params so a bare parameter base becomes a
    // POINTER parameter (rule 25), not an implicit arithmetic parameter.
    resolvePendingBased(p.get());
    resolveProcParams(p.get());
  }
  flushPendingBased();
  declsCollected_ = true;
  for (auto& p : prog.procs)
    resolveStructReturn(p.get());

  // Pass 2: declarations, resolution and typing, procedure by procedure.
  for (auto& p : prog.procs) {
    if (p->isPackage) {
      processPackage(p.get());
      continue;
    }
    processProc(p.get());
  }

  // Rule (5): every procedure in a static call cycle must carry RECURSIVE.
  // Runs here so CALL and function-reference callees are already resolved.
  checkRecursion();

  // Pass 3: bottom-up static-link environments (rule (8)); a proc's env is the
  // set of enclosing variables its whole subtree accesses.
  for (auto& p : prog.procs)
    if (!p->parent)
      computeEnv(p.get());

  // Iterative output emits runtime control flow. The task-safe stream path
  // currently queues a static call list, which cannot represent that loop.
  bool asynchronous = false;
  std::vector<Expr*> iterativeOutput;
  std::function<void(Stmt*)> inspectOutput = [&](Stmt* s) {
    if (!s)
      return;
    if (s->kind == Stmt::CallS && (s->hasTaskOpt || s->eventRef))
      asynchronous = true;
    if (s->kind == Stmt::Put)
      for (auto& item : s->items)
        if (item && item->kind == Expr::PutIter)
          iterativeOutput.push_back(item.get());
    for (auto& child : s->body)
      inspectOutput(child.get());
    inspectOutput(s->thenS.get());
    inspectOutput(s->elseS.get());
    inspectOutput(s->unit.get());
  };
  for (auto& proc : prog.procs)
    for (auto& stmt : proc->body)
      inspectOutput(stmt.get());
  if (asynchronous)
    for (Expr* item : iterativeOutput)
      d_.error(item->loc, "iterative PUT datalists in a program with tasks are not implemented",
               "(111)");

  if (!prog.mainProc) {
    // A package block is scope and linkage only, never an entry point.
    Proc* entry = nullptr;
    for (auto& p : prog.procs)
      if (!p->isPackage) {
        entry = p.get();
        break;
      }
    if (entry) {
      // A relocatable object (`-c`) may be a library with no entry point; the
      // caller links it against its own `main` (e.g. a C driver).
      if (!compileOnly) {
        d_.warn(entry->loc,
                "no procedure has OPTIONS(MAIN); using '" + entry->name +
                    "' as the program entry point",
                "(5)");
        prog.mainProc = entry;
        prog.mainProc->isMain = true;
      }
    } else if (prog.procs.empty()) {
      d_.error({}, "translation unit contains no procedure", "(1)");
    } else if (!compileOnly) {
      // Packages only: a library needs `-c`; an executable has no entry point.
      d_.error({}, "translation unit holds only PACKAGE blocks and no entry point (ADR-109)",
               "(1)");
    }
  }
  // WS-K8 (ADR-257): the CONTROLLED qualification runs after every procedure
  // is checked, because it needs to see every ALLOCATE and FREE of a
  // variable — including the ones in a nested procedure.
  markDirectCtl();
  // WS-A5 (ADR-266): the opt-in "used before set" walk. It runs last because
  // it needs every reference resolved to its Symbol.
  if (warnUnset_)
    checkUnset(prog);
  return d_.ok();
}

// --- WS-A5 (ADR-266): "used before set", flow-sensitive --------------------
//
// MULTICS reported a variable that no assignment anywhere in the program stores
// to (error 307, `assign_storage.pl1:277`). That check is flow-insensitive, so
// it misses the common mistake: a store on one branch and a read after the
// merge. This walk is a definite-assignment analysis over the AST: a read is
// reported when a path can reach it with no store. It is opt-in because the
// corpus is not warning-clean, and it is conservative: a procedure with a GO TO,
// a label or an alternate ENTRY is skipped, since the walk has no CFG to join on
// and a warning is better withheld than wrong.

// The expressions one statement names directly. Nested bodies are walked by the
// caller so that a block's locals stay scoped to the block.
template <class Fn> static void eachStmtExpr(const Stmt* s, Fn&& f) {
  auto e = [&](const ExprP& p) {
    if (p)
      f(p.get());
  };
  e(s->target);
  e(s->value);
  e(s->cond);
  e(s->from);
  for (const auto& p : s->doValues)
    e(p);
  e(s->to);
  e(s->by);
  for (const auto& p : s->extraTargets)
    e(p);
  for (const auto& p : s->items)
    e(p);
  e(s->stringTarget);
  for (const auto& p : s->args)
    e(p);
  e(s->gotoTarget);
  e(s->replyTarget);
  e(s->recordEventTarget);
  e(s->setTarget);
  e(s->ignoreCount);
  e(s->locateVar);
  e(s->keyOpt);
  e(s->keyToOpt);
  e(s->keyFromOpt);
  for (const auto& p : s->waitEvents)
    e(p);
  e(s->waitCount);
  e(s->taskRef);
  e(s->eventRef);
  e(s->priorityExpr);
  e(s->oncodeExpr);
  e(s->skipCount);
  for (const auto& p : s->allocBase)
    e(p);
  for (const auto& p : s->allocSet)
    e(p);
  for (const auto& p : s->allocArea)
    e(p);
  for (const auto& v : s->allocBounds)
    for (const auto& b : v) {
      e(b.lb);
      e(b.ub);
    }
  for (const auto& p : s->allocCharLen)
    e(p);
  for (const auto& p : s->freeBase)
    e(p);
  for (const auto& p : s->freeArea)
    e(p);
}

// A GO TO, a label or an alternate ENTRY breaks the linear walk: such a
// procedure is skipped rather than guessed at.
static bool hasJump(const Stmt* s) {
  if (!s)
    return false;
  if (!s->labels.empty() || s->kind == Stmt::Goto || s->kind == Stmt::Entry)
    return true;
  for (const auto& b : s->body)
    if (hasJump(b.get()))
      return true;
  return hasJump(s->thenS.get()) || hasJump(s->elseS.get()) || hasJump(s->unit.get());
}

static bool hasJump(const std::vector<StmtP>& body) {
  for (const auto& s : body)
    if (hasJump(s.get()))
      return true;
  return false;
}

// ADDR(x) hands x's address to code the walk cannot see — a callee may store
// through it — so x is never reported.
static void collectAddrTaken(const Expr* e, std::set<const Symbol*>& out) {
  if (!e)
    return;
  if (e->kind == Expr::Call && e->name == "ADDR")
    for (const auto& a : e->args)
      if (a->kind == Expr::VarRef && a->sym)
        out.insert(a->sym);
  for (const auto& a : e->args)
    collectAddrTaken(a.get(), out);
  collectAddrTaken(e->a.get(), out);
  collectAddrTaken(e->b.get(), out);
}

static void collectAddrTaken(const Stmt* s, std::set<const Symbol*>& out) {
  if (!s)
    return;
  eachStmtExpr(s, [&](const Expr* e) { collectAddrTaken(e, out); });
  for (const auto& b : s->body)
    collectAddrTaken(b.get(), out);
  collectAddrTaken(s->thenS.get(), out);
  collectAddrTaken(s->elseS.get(), out);
}

static void collectAddrTaken(const std::vector<StmtP>& body, std::set<const Symbol*>& out) {
  for (const auto& s : body)
    collectAddrTaken(s.get(), out);
}

// One procedure's definite-assignment walk.
class UnsetWalk {
public:
  UnsetWalk(Diags& d, std::set<const Symbol*> cand) : d_(d), cand_(std::move(cand)) {}

  void run(const std::vector<StmtP>& body) { list(body); }

private:
  // A reference the walk can track: a whole variable, not a member of one and
  // not a based access through a locator.
  bool tracked(const Expr* e) const {
    return e && (e->kind == Expr::VarRef || e->kind == Expr::Subscript) && e->path.empty() &&
           !e->locPtr && e->sym && cand_.count(e->sym) != 0;
  }

  // A read: report it when this path has not stored the variable yet, then
  // count it as set so one mistake gives one diagnostic.
  void use(const Symbol* s, SourceLoc loc) {
    if (set_.count(s))
      return;
    if (warned_.insert(s).second)
      d_.warn(loc, "variable '" + s->name + "' may be used before it is set");
    set_.insert(s);
  }

  void store(const Expr* e) {
    if (tracked(e))
      set_.insert(e->sym);
  }

  void read(const Expr* e) {
    if (!e)
      return;
    if (tracked(e))
      use(e->sym, e->loc);
    if (e->kind == Expr::Call) {
      // A by-reference argument may be written by the callee, so a bare
      // variable argument is a store, not a read (MULTICS `passed_as_arg`).
      for (const auto& a : e->args)
        argument(a.get());
      return;
    }
    for (const auto& a : e->args)
      read(a.get());
    read(e->a.get());
    read(e->b.get());
  }

  // One call argument: a variable may be an output parameter, so passing it
  // counts as initializing it; anything else is read normally.
  void argument(const Expr* e) {
    if (!e)
      return;
    if (tracked(e)) {
      for (const auto& a : e->args)
        read(a.get());
      set_.insert(e->sym);
      return;
    }
    read(e);
  }

  // The subscripts of an assignment target are read, the target is stored.
  void assign(const Expr* e) {
    if (!e)
      return;
    for (const auto& a : e->args)
      read(a.get());
    store(e);
  }

  bool list(const std::vector<StmtP>& b) {
    for (const auto& st : b)
      if (st && !stmt(st.get()))
        return false;
    return true;
  }

  // Returns false when the path ends here (RETURN, STOP, GO TO).
  bool stmt(const Stmt* s) {
    switch (s->kind) {
    case Stmt::Null:
    case Stmt::Declare:
    case Stmt::Format:
    case Stmt::DefineAlias:
    case Stmt::DefineConstant:
    case Stmt::DefineOrdinal:
    case Stmt::DefineStructure:
    case Stmt::Revert:
    case Stmt::Leave:
    case Stmt::Iterate:
    case Stmt::Entry:
    case Stmt::Open:
    case Stmt::Close:
    case Stmt::On: // the unit runs later; it cannot reach an AUTOMATIC (rule 91)
      return true;
    case Stmt::Assign:
      read(s->value.get());
      assign(s->target.get());
      for (const auto& t : s->extraTargets)
        assign(t.get());
      return true;
    case Stmt::If: {
      read(s->cond.get());
      const std::set<const Symbol*> entry = set_;
      const bool thenFalls = s->thenS ? stmt(s->thenS.get()) : true;
      const std::set<const Symbol*> thenSet = set_;
      set_ = entry;
      const bool elseFalls = s->elseS ? stmt(s->elseS.get()) : true;
      const std::set<const Symbol*> elseSet = set_;
      // A branch that does not fall through contributes no facts to the join.
      if (!elseFalls)
        set_ = thenSet;
      else if (!thenFalls)
        set_ = elseSet;
      else {
        // Only what both paths set is definitely set after the merge.
        set_ = thenSet;
        for (auto it = set_.begin(); it != set_.end();)
          it = elseSet.count(*it) ? std::next(it) : set_.erase(it);
      }
      return thenFalls || elseFalls;
    }
    case Stmt::Group:
      return list(s->body);
    case Stmt::Begin: {
      // A block's AUTOMATIC is created on entry and dies at END: its facts must
      // not leak into the enclosing path, and a re-entry starts unset again.
      const bool falls = list(s->body);
      for (const auto& d : s->decls)
        if (d.sym)
          set_.erase(d.sym);
      return falls;
    }
    case Stmt::DoWhile:
    case Stmt::DoIter: {
      // The head reads the test and a DO's bounds; the control variable is
      // assigned before the first test. The body is walked once: a read it
      // reports is reachable on a first iteration, which is the point.
      read(s->cond.get());
      read(s->from.get());
      for (const auto& v : s->doValues)
        read(v.get());
      read(s->to.get());
      read(s->by.get());
      const std::set<const Symbol*> entry = set_;
      if (s->sym)
        set_.insert(s->sym);
      list(s->body);
      // A zero-trip loop stores nothing; DO UNTIL and DO FOREVER run their
      // body at least once (FOREVER has no exit condition at all).
      if (!s->until && !s->forever) {
        set_ = entry;
        if (s->sym)
          set_.insert(s->sym);
      }
      return true;
    }
    case Stmt::Put:
      read(s->skipCount.get());
      for (const auto& it : s->items)
        read(it.get());
      if (s->stringTarget)
        store(s->stringTarget.get());
      return true;
    case Stmt::Get:
      if (s->stringTarget)
        read(s->stringTarget.get());
      for (const auto& it : s->items)
        assign(it.get());
      return true;
    case Stmt::CallS:
      for (const auto& a : s->args)
        argument(a.get());
      return true;
    case Stmt::Return:
      read(s->value.get());
      return false;
    case Stmt::Stop:
      read(s->value.get());
      return false;
    case Stmt::Goto:
      return false;
    case Stmt::Read:
      assign(s->target.get());
      return true;
    case Stmt::Write:
    case Stmt::Rewrite:
    case Stmt::Display:
    case Stmt::Delay:
      read(s->value.get());
      return true;
    case Stmt::Delete:
      return true;
    case Stmt::Signal:
      read(s->oncodeExpr.get());
      return true;
    case Stmt::Wait:
      for (const auto& e : s->waitEvents)
        read(e.get());
      read(s->waitCount.get());
      return true;
    case Stmt::Allocate:
      for (const auto& b : s->allocBase) {
        read(b.get());
        store(b.get());
      }
      for (const auto& p : s->allocSet)
        store(p.get());
      for (const auto& p : s->allocArea)
        read(p.get());
      for (const auto& v : s->allocBounds)
        for (const auto& b : v) {
          read(b.lb.get());
          read(b.ub.get());
        }
      for (const auto& p : s->allocCharLen)
        read(p.get());
      return true;
    case Stmt::Free:
      for (const auto& p : s->freeBase)
        read(p.get());
      for (const auto& p : s->freeArea)
        read(p.get());
      return true;
    }
    // An unmodelled statement: assume everything it names is stored, so the
    // check never warns on a construct it does not understand.
    eachStmtExpr(s, [&](const Expr* e) {
      if (e->sym && (e->kind == Expr::VarRef || e->kind == Expr::Subscript))
        set_.insert(e->sym);
    });
    return true;
  }

  Diags& d_;
  std::set<const Symbol*> cand_;   // the variables worth tracking
  std::set<const Symbol*> set_;    // definitely assigned on this path
  std::set<const Symbol*> warned_; // one diagnostic per variable
};

void Sema::checkUnset(Program& prog) {
  for (const auto& p : prog.procs) {
    if (!p || p->isPackage || hasJump(p->body))
      continue;
    std::set<const Symbol*> escaped;
    collectAddrTaken(p->body, escaped);
    std::set<const Symbol*> cand;
    for (const Symbol* s : p->localSyms) {
      if (!s || s->kind != Symbol::Var)
        continue;
      // Storage that is not an uninitialized AUTOMATIC of this procedure, or
      // that the language initializes, is not a candidate.
      if (s->isStatic || s->external || s->controlled || s->isBased() || s->definedBase)
        continue;
      if (s->initExpr || s->initCall || !s->initElems.empty())
        continue;
      if (s->isValue || s->fileAttr || s->isEntryVar || s->isCond || s->implicit)
        continue;
      // A structure is diagnosed member by member by no one (MULTICS skips
      // them too), and an escaped address defeats the walk.
      if (s->ty.isStruct() || escaped.count(s))
        continue;
      cand.insert(s);
    }
    if (cand.empty())
      continue;
    UnsetWalk walk(d_, std::move(cand));
    walk.run(p->body);
  }
}

// True when a declaration subtree carries a per-member INITIAL (rule (26)):
// any descendant with its own init/initItems/initCall/valueInit.
static bool structHasMemberInit(const std::vector<DeclItem*>& items,
                                const std::vector<std::vector<int>>& children, int idx);

// Extension (ADR-114): find a DEFINE ALIAS type by lexical scope chain.
static const Type* lookupAlias(Scope* sc, const std::string& name) {
  for (Scope* s = sc; s; s = s->parent) {
    auto it = s->aliases.find(name);
    if (it != s->aliases.end())
      return &it->second;
  }
  return nullptr;
}

// Extension (ADR-404): find a DEFINE ORDINAL type by lexical scope chain.
static const Type* lookupOrdinal(Scope* sc, const std::string& name) {
  for (Scope* s = sc; s; s = s->parent) {
    auto it = s->ordinals.find(name);
    if (it != s->ordinals.end())
      return &it->second;
  }
  return nullptr;
}

void Sema::processProc(Proc* p) {
  Scope* sc = scopeFor(p);

  // STORAGE (M1): every procedure's variables are AUTOMATIC (stack), so each
  // activation gets its own copy — this makes external procedures reentrant.
  // Internal procedures reach enclosing automatic storage through a static
  // link (ADR-027); the M0 ADR-010 deviation (external vars as globals) is
  // removed. Explicit STATIC is accepted and treated as AUTOMATIC for now.
  bool isStatic = false;

  if (!declsCollected_) {
    beginScopes_.clear();
    collectDecls(p->body, sc, p, isStatic);
    resolvePendingBased(p);
  }

  // Parameters: a DECLARE inside the procedure supplies their attributes;
  // otherwise the implicit rule applies. Parameters are always by reference.
  // Already resolved in pass 1b when coming through run() (ADR-094).
  resolveProcParams(p);
  if (!declsCollected_)
    flushPendingBased();

  // Every function-valued entry point keeps its own result type (rule (56)):
  // the shared implementation returns through a hidden result pointer, so a
  // void primary may coexist with valued ENTRYs and the valued ENTRYs need not
  // agree with each other (ADR-359).

  procLabels_.clear();
  labelBeginChains_.clear();
  curBeginChain_.clear();
  curEntry_ = nullptr;
  formatMap_.clear();
  collectFormats(p->body);
  {
    std::vector<const Stmt*> beginChain;
    for (auto& s : p->body)
      collectLabels(s.get(), beginChain);
  }
  // ABNORMAL(label) (rule (38)): now that this procedure's labels are known,
  // bind each entry's return label. The label must be in this procedure and at
  // its top level, so the branch never enters an inactive block.
  for (auto it = pendingAbnormal_.begin(); it != pendingAbnormal_.end();) {
    if (it->owner != p) {
      ++it;
      continue;
    }
    auto lc = labelBeginChains_.find(it->label);
    if (lc == labelBeginChains_.end())
      d_.error(it->loc, "'" + it->label + "' is not a label in this procedure", "(38)");
    else if (!lc->second.empty())
      d_.error(it->loc, "an ABNORMAL label must be at the procedure's top level in this stage",
               "(38)");
    else {
      it->sym->abnormalLabel = it->label;
      it->sym->abnormalOwner = p;
    }
    it = pendingAbnormal_.erase(it);
  }
  for (auto& s : p->body) {
    if (s && s->kind == Stmt::Entry)
      curEntry_ = s.get(); // later statements belong to this segment
    checkStmt(s.get(), sc, p);
  }
  curEntry_ = nullptr;
  // Reductions over array expressions only expand in assignment or RETURN;
  // anything left pending was never expanded and stays diagnosed (123).
  drainPendingReduces(p);
}

// Resolve a structure-valued function's RETURNS name (rule 127). The parser
// recorded the bare name of an enclosing structure variable; resolve it to a
// deep copy of that structure's type (mirroring a LIKE template, rule 43). A
// missing or non-structure reference is diagnosed. A structure with a dynamic
// member (rule 13) is accepted; its dynamic member paths are recorded for HIR
// lowering so the caller can allocate buffers and the callee can deep-copy.
void Sema::resolveStructReturn(Proc* p) {
  if (p->returnsStructName.empty())
    return;
  Symbol* tpl = lookup(scopeFor(p), p->returnsStructName);
  if (!tpl || tpl->kind != Symbol::Var || !tpl->ty.isStruct()) {
    d_.error(p->loc,
             "RETURNS reference '" + p->returnsStructName + "' is not a structure in this scope",
             "(127)");
    p->retTy = Type::voidTy();
    return;
  }
  // Record dynamic member paths for HIR lowering (rule 13).
  std::vector<unsigned> prefix;
  collectDynMemberPaths(tpl->ty, prefix, p->retDynMemberPaths);
  p->retTy = tpl->ty; // deep copy via Type's copy constructor
}

// Parameters are always by reference; a DECLARE supplies their attributes,
// otherwise the implicit rule applies. A name already resolved as a parameter
// (e.g. an ENTRY parameter reusing a procedure parameter) is reused, so the
// two spellings refer to one variable.
// Resolve one procedure's own parameters and its ENTRY statements' parameters
// (rules (34),(56)); resolving twice is a no-op so pass 1b can run ahead of
// pass 2 (ADR-094).
void Sema::resolveProcParams(Proc* p) {
  Scope* sc = scopeFor(p);
  if (p->paramSyms.empty())
    resolveParams(sc, p, p->params, p->paramSyms);
  // rule (56) ENTRY statements: each entry point declares its own parameters,
  // by reference, in the same scope (so a name shared with the procedure's own
  // parameter list refers to the same variable).
  for (auto& st : p->body)
    if (st && st->kind == Stmt::Entry && st->entryParamSyms.empty())
      resolveParams(sc, p, st->params, st->entryParamSyms);
}

void Sema::resolveParams(Scope* sc, Proc* p, const std::vector<std::string>& names,
                         std::vector<Symbol*>& out) {
  if (!out.empty())
    return; // already resolved (pass 1b ran ahead of pass 2)
  for (const std::string& pname : names) {
    Symbol* s = nullptr;
    auto it = sc->tab.find(pname);
    if (it != sc->tab.end()) {
      s = it->second;
      s->kind = Symbol::Param;
      s->isStatic = false;
      s->irName = "%" + pli::extSymbol(pname) + ".ptr";
      storage_.erase(std::remove(storage_.begin(), storage_.end(), s), storage_.end());
    } else {
      char c = pname.empty() ? 'X' : pname[0];
      Type t = (c >= 'I' && c <= 'N') ? Type::fixedBin(15, 0) : Type::flt(6);
      s = declare(sc, pname, t, p->loc, Symbol::Param, false);
      storage_.erase(std::remove(storage_.begin(), storage_.end(), s), storage_.end());
      d_.warn(p->loc, "parameter '" + pname + "' has no DECLARE; implicitly " + t.desc(), "(4)");
    }
    s->owner = p;
    out.push_back(s);
  }
}

// A name is a procedure-pointer-parameter base when it names the procedure's
// own parameter or one of its ENTRY statements' parameters (rules (34),(56)).
static bool isProcParamName(Proc* p, const std::string& n) {
  if (std::find(p->params.begin(), p->params.end(), n) != p->params.end())
    return true;
  for (auto& st : p->body)
    if (st && st->kind == Stmt::Entry &&
        std::find(st->params.begin(), st->params.end(), n) != st->params.end())
      return true;
  return false;
}

bool Sema::tryResolveBased(PendingBased& pb) {
  DeclItem* item = pb.item;
  if (!item || item->basedBase.empty() || item->sym->basedBase)
    return true; // nothing to do (already resolved)
  Symbol* base = lookup(pb.sc, item->basedBase);
  // A BASED base is a locator: a POINTER or an OFFSET (rules (22),(25)).
  if (base && (base->kind == Symbol::Var || base->kind == Symbol::Param) && base->ty.isLocator()) {
    item->sym->basedBase = base;
    return true;
  }
  if (!base && isProcParamName(pb.proc, item->basedBase)) {
    // BASED(P) directly on a procedure POINTER parameter (rule 25): the
    // parameter needs no separate DECLARE; it becomes a POINTER parameter.
    // Declared in the procedure scope (not the use-site BEGIN scope) so a
    // later explicit DECLARE and param resolution share one symbol.
    Scope* psc = scopeFor(pb.proc);
    Symbol* s = declare(psc, item->basedBase, Type::ptr(), item->loc, Symbol::Var, false);
    s->owner = pb.proc;
    item->sym->basedBase = s;
    return true;
  }
  return false;
}

void Sema::resolvePendingBased(Proc* p) {
  for (auto& pb : pendingBased_) {
    if (pb.proc != p)
      continue;
    tryResolveBased(pb);
  }
}

void Sema::flushPendingBased() {
  for (auto& pb : pendingBased_) {
    if (pb.item->sym->basedBase)
      continue;
    if (tryResolveBased(pb))
      continue;
    // A second lookup catches a POINTER declared in an enclosing procedure
    // whose DECLAREs were collected after this procedure's own pass.
    Symbol* base = lookup(pb.sc, pb.item->basedBase);
    if (base && (base->kind == Symbol::Var || base->kind == Symbol::Param) &&
        base->ty.isLocator()) {
      pb.item->sym->basedBase = base;
      continue;
    }
    d_.error(pb.item->loc,
             "BASED base '" + pb.item->basedBase +
                 "' is not a POINTER or OFFSET variable in this scope",
             "(25)");
    // Mark as resolved (null stays) so one diagnostic is emitted even if
    // flush runs again from processProc's fallback path.
    pb.item->basedBase.clear();
  }
}

bool Sema::isDescendantOf(Proc* p, Proc* anc) {
  for (Proc* c = p; c; c = c->parent)
    if (c == anc)
      return true;
  return false;
}

void Sema::addEnv(std::vector<Symbol*>& env, Symbol* s) {
  if (std::find(env.begin(), env.end(), s) == env.end())
    env.push_back(s);
}

// Rule (8): a BASED/DEFINED reference needs its base storage too.
void Sema::noteStaticUse(Proc* p, Symbol* s) {
  if (!s || !p)
    return;
  // Package-level variables live in module scope and are addressed as globals;
  // they do not require static-link parameters even when accessed by members.
  if ((s->kind == Symbol::Var || s->kind == Symbol::Param) && s->owner && s->owner != p &&
      isDescendantOf(p, s->owner) && !s->owner->isPackage)
    addEnv(p->directUses, s);
  if (s->basedBase)
    noteStaticUse(p, s->basedBase);
  if (s->definedBase)
    noteStaticUse(p, s->definedBase);
}

// Bottom-up over the procedure tree. `p->env` is the ordered list of variables
// owned by a strict ancestor of `p` that `p` or any of its internal procedures
// accesses; codegen makes each a static-link parameter. A variable owned by
// `p` itself is not in the list — the caller passes its address directly.
void Sema::computeEnv(Proc* p) {
  for (auto& q : prog_->procs)
    if (q->parent == p)
      computeEnv(q.get());

  std::vector<Symbol*> env;
  for (Symbol* s : p->directUses)
    addEnv(env, s);
  for (auto& q : prog_->procs) {
    if (q->parent != p)
      continue;
    for (Symbol* s : q->env)
      if (s->owner != p)
        addEnv(env, s); // owned higher up: thread it through
  }
  p->env = env;
}

// Rule (5): collect the static call edges out of one expression. A Call whose
// symbol resolves to a PL/I procedure (including an alias or ENTRY name that
// maps to the same Proc) is an edge; builtin and C ENTRY calls have no body.
void Sema::collectExprCallees(const Expr* e, std::vector<Proc*>& out) {
  if (!e)
    return;
  if (e->locPtr)
    collectExprCallees(e->locPtr.get(), out);
  switch (e->kind) {
  case Expr::Call:
    if (e->sym && e->sym->proc && std::find(out.begin(), out.end(), e->sym->proc) == out.end())
      out.push_back(e->sym->proc);
    for (auto& a : e->args)
      collectExprCallees(a.get(), out);
    break;
  case Expr::Binary:
    collectExprCallees(e->a.get(), out);
    collectExprCallees(e->b.get(), out);
    break;
  case Expr::Unary:
    collectExprCallees(e->a.get(), out);
    break;
  case Expr::Subscript:
    for (auto& a : e->args)
      collectExprCallees(a.get(), out);
    break;
  default:
    break;
  }
}

// Rule (5): collect the static call edges out of one INITIAL item.
void Sema::collectInitItemCallees(const InitItem& item, std::vector<Proc*>& out) {
  collectExprCallees(item.value.get(), out);
  for (auto& sub : item.items)
    collectInitItemCallees(sub, out);
}

// Rule (5): collect the static call edges out of one statement, including the
// ON-unit body (conservative: a unit that re-enters its procedure needs
// RECURSIVE too) and INITIAL CALL / bound expressions in declarations.
void Sema::collectStmtCallees(const Stmt* s, std::vector<Proc*>& out) {
  if (!s)
    return;
  collectExprCallees(s->target.get(), out);
  collectExprCallees(s->value.get(), out);
  collectExprCallees(s->cond.get(), out);
  collectExprCallees(s->from.get(), out);
  for (const auto& v : s->doValues)
    collectExprCallees(v.get(), out);
  collectExprCallees(s->to.get(), out);
  collectExprCallees(s->by.get(), out);
  collectExprCallees(s->skipCount.get(), out);
  collectExprCallees(s->stringTarget.get(), out);
  for (auto& it : s->items)
    collectExprCallees(it.get(), out);
  for (auto& t : s->extraTargets)
    collectExprCallees(t.get(), out);
  for (auto& a : s->args)
    collectExprCallees(a.get(), out);
  // Task options, WAIT/DELAY operands (rules (79),(82),(83)): may contain
  // function references in PRIORITY/DELAY/count expressions.
  collectExprCallees(s->taskRef.get(), out);
  collectExprCallees(s->eventRef.get(), out);
  collectExprCallees(s->priorityExpr.get(), out);
  collectExprCallees(s->value.get(), out);
  for (auto& e : s->waitEvents)
    collectExprCallees(e.get(), out);
  collectExprCallees(s->waitCount.get(), out);
  for (auto& f : s->formats) {
    collectExprCallees(f.w.get(), out);
    collectExprCallees(f.d.get(), out);
  }
  for (auto& b : s->allocBase)
    collectExprCallees(b.get(), out);
  for (auto& b : s->allocSet)
    collectExprCallees(b.get(), out);
  for (auto& b : s->freeBase)
    collectExprCallees(b.get(), out);
  if (s->kind == Stmt::CallS && s->sym && s->sym->proc &&
      std::find(out.begin(), out.end(), s->sym->proc) == out.end())
    out.push_back(s->sym->proc);
  if (s->kind == Stmt::Declare)
    for (auto& d : s->decls) {
      collectExprCallees(d.init.get(), out);
      collectExprCallees(d.initCall.get(), out);
      for (auto& b : d.dynBounds)
        collectExprCallees(b.get(), out);
      for (auto& b : d.dynLbBounds)
        collectExprCallees(b.get(), out);
      for (auto& item : d.initItems)
        collectInitItemCallees(item, out);
    }
  collectStmtCallees(s->thenS.get(), out);
  collectStmtCallees(s->elseS.get(), out);
  collectStmtCallees(s->unit.get(), out);
  for (auto& b : s->body)
    collectStmtCallees(b.get(), out);
}

// Rule (5): collect the static call edges out of one procedure body.
void Sema::collectCallees(const std::vector<StmtP>& body, std::vector<Proc*>& out) {
  for (auto& s : body)
    collectStmtCallees(s.get(), out);
}

// Rule (5): every procedure in a static call cycle must carry RECURSIVE.
// A self-edge through an entry-namelist alias or ENTRY name still maps to
// the same Proc, so it is direct recursion. One error per non-recursive
// cycle member, at the procedure definition where the fix goes. Calls
// across translation units cannot be seen and stay unchecked.
void Sema::checkRecursion() {
  std::unordered_map<Proc*, std::vector<Proc*>> adj;
  for (auto& p : prog_->procs) {
    std::vector<Proc*> out;
    collectCallees(p->body, out);
    adj[p.get()] = out;
  }
  for (auto& p : prog_->procs) {
    Proc* start = p.get();
    std::vector<Proc*> stack = adj[start];
    std::unordered_set<Proc*> seen;
    bool cycle = false;
    while (!stack.empty()) {
      Proc* q = stack.back();
      stack.pop_back();
      if (q == start) {
        cycle = true;
        break;
      }
      if (!seen.insert(q).second)
        continue;
      auto it = adj.find(q);
      if (it != adj.end())
        for (Proc* r : it->second)
          stack.push_back(r);
    }
    if (cycle && !start->isRecursive)
      d_.error(start->loc,
               "procedure '" + start->name +
                   "' is invoked recursively but lacks the RECURSIVE attribute; add "
                   "RECURSIVE to its PROCEDURE statement",
               "(5)");
  }
}

// True when a structure type contains a dynamic (runtime-extent) array member,
// at any nesting depth (rule (13)).
static bool hasDynamicMember(const Type& ty) {
  for (const auto& m : ty.members) {
    if (m->ty.isArray() && m->ty.isDynamic())
      return true;
    if (m->ty.isStruct() && hasDynamicMember(m->ty))
      return true;
  }
  return false;
}

Type Sema::resolveDescrType(const Type& in, Scope* sc, SourceLoc loc) {
  bool pBv = in.paramByVal, pBa = in.paramByAddr, pLim = in.limitedEntry;
  int pDir = in.paramDir;
  bool wild = in.wildcardDescr;
  auto dims = in.dims;
  Type t = in;
  if (!in.typeRef.empty()) {
    const Type* aty = lookupOrdinal(sc, in.typeRef);
    if (!aty)
      aty = lookupAlias(sc, in.typeRef);
    if (!aty)
      d_.error(loc, "unknown TYPE alias '" + in.typeRef + "' in ENTRY descriptor", "(38)");
    else
      t = *aty;
    t.typeRef.clear();
  } else if (!in.likeRef.empty()) {
    std::vector<std::string> parts;
    size_t b = 0, dot;
    while ((dot = in.likeRef.find('.', b)) != std::string::npos) {
      parts.push_back(in.likeRef.substr(b, dot - b));
      b = dot + 1;
    }
    parts.push_back(in.likeRef.substr(b));
    Symbol* sym = lookup(sc, parts[0]);
    if (!sym) {
      d_.error(loc, "unknown LIKE reference '" + in.likeRef + "' in ENTRY descriptor", "(38)");
    } else {
      const Type* cur = &sym->ty;
      bool ok = true;
      for (size_t i = 1; i < parts.size(); ++i) {
        if (!cur->isStruct()) { ok = false; break; }
        const Type* next = nullptr;
        for (const auto& m : cur->members)
          if (m->name == parts[i]) { next = &m->ty; break; }
        if (!next) { ok = false; break; }
        cur = next;
      }
      if (!ok)
        d_.error(loc, "LIKE reference '" + in.likeRef + "' does not name a member", "(43)");
      else
        t = *cur;
    }
    t.likeRef.clear();
  }
  if (!dims.empty())
    t.dims = dims;
  for (auto& m : t.members)
    m->ty = resolveDescrType(m->ty, sc, loc);
  for (auto& d : t.entryParams)
    d = resolveDescrType(d, sc, loc);
  if (t.entryRetTy)
    t.entryRetTy = std::make_shared<Type>(resolveDescrType(*t.entryRetTy, sc, loc));
  t.paramByVal = t.paramByVal || pBv;
  t.paramByAddr = t.paramByAddr || pBa;
  t.limitedEntry = t.limitedEntry || pLim;
  if (pDir)
    t.paramDir = pDir;
  t.wildcardDescr = t.wildcardDescr || wild;
  return t;
}

void Sema::checkParamTypes(const std::vector<Type>& dps, const std::vector<ExprP>& args,
                           SourceLoc loc) {
  size_t n = dps.size() < args.size() ? dps.size() : args.size();
  for (size_t i = 0; i < n; ++i) {
    const Type& pty = dps[i];
    const Expr* a = args[i].get();
    if (!a || pty.wildcardDescr || a->kind == Expr::Star)
      continue;
    if (pty.isEntry()) {
      // Program-control parameters require an ENTRY argument (IBM 8796).
      if (!a->ty.isEntry()) {
        d_.error(a->loc, "argument: ENTRY parameter requires an ENTRY argument, found " +
                             a->ty.desc(),
                 "(38)");
        continue;
      }
      if (pty.limitedEntry && !a->ty.limitedEntry) {
        // LIMITED is accepted where ENTRY is permitted; non-limited into
        // LIMITED is restricted to procedure constants (IBM 8666, 9420).
        if (!(a->sym && a->sym->kind == Symbol::ProcName))
          d_.error(a->loc, "argument: a LIMITED ENTRY parameter requires a LIMITED entry",
                   "(38)");
      }
      continue;
    }
    if (pty.isVoid())
      continue;
    checkAssignable(pty, a->ty, a->loc, "argument");
  }
  (void)loc;
}

void Sema::collectDecls(std::vector<StmtP>& body, Scope* sc, Proc* p, bool isStatic) {
  for (auto& s : body) {
    if (!s)
      continue;
    if (s->kind == Stmt::DefineAlias) {
      // DEFINE ALIAS (extension, ADR-114): TYPE alias-of-alias and ENTRY
      // descriptors resolve their referenced types before registration.
      Type aty = s->aliasTy;
      if (!s->aliasTypeRef.empty()) {
        const Type* rt = lookupOrdinal(sc, s->aliasTypeRef);
        if (!rt)
          rt = lookupAlias(sc, s->aliasTypeRef);
        if (!rt) {
          d_.error(s->loc, "unknown TYPE alias '" + s->aliasTypeRef + "'", "(114)");
          continue;
        }
        aty = *rt;
        if (!s->aliasTy.dims.empty())
          aty.dims = s->aliasTy.dims;
      }
      aty = resolveDescrType(aty, sc, s->loc);
      defineAlias(sc, s->name, aty, s->loc);
      continue;
    }
    if (s->kind == Stmt::DefineOrdinal) {
      // DEFINE ORDINAL (extension, ADR-404): register the ordinal type and
      // its member constants in this scope.
      defineOrdinal(sc, s.get(), s->loc, p);
      continue;
    }
    if (s->kind == Stmt::DefineConstant) {
      // DEFINE CONSTANT (extension, ADR-205): a textual named constant that
      // rides the VALUE machinery (ADR-108) — ordinary storage initialized
      // once from the folded literal, with every write position diagnosed by
      // the shared checker. The type is the literal's own expression type.
      Expr* v = s->value.get();
      Expr* lit = v;
      bool neg = false;
      if (lit && lit->kind == Expr::Unary && lit->a &&
          (lit->op == Tok::Minus || lit->op == Tok::Plus)) {
        neg = lit->op == Tok::Minus;
        lit = lit->a.get();
      }
      if (!lit ||
          (lit->kind != Expr::IntLit && lit->kind != Expr::DecLit && lit->kind != Expr::FltLit &&
           lit->kind != Expr::CharLit && lit->kind != Expr::BitLit)) {
        d_.error(s->loc, "DEFINE CONSTANT requires a constant value (ADR-205)", "");
        continue;
      }
      typeExpr(lit, sc, p);
      if (neg) { // apply the leading unary minus once (as in VALUE's fold)
        lit->ival = -lit->ival;
        lit->wideIval = -lit->wideIval;
        lit->fval = -lit->fval;
      }
      // A same-scope duplicate is diagnosed by declare(); only arm a fresh
      // symbol so the first value survives, never silently overwritten.
      bool dup = sc->tab.find(s->name) != sc->tab.end();
      Symbol* sym = declare(sc, s->name, lit->ty, s->loc, Symbol::Var, isStatic);
      sym->owner = p; // which procedure's frame holds this constant
      if (!dup) {
        sym->initExpr = lit; // consumed by code generation
        sym->isValue = true;
        // Record AUTOMATIC constants so codegen allocates them (STATIC ones
        // become LLVM globals via emitGlobals, as with DECLARE).
        if (!isStatic)
          p->localSyms.push_back(sym);
        // Carried to HIR so emitInitials stores the constant (Char/Bit
        // inits only emit from a declaration item, never from localSyms).
        s->sym = sym;
      }
      continue;
    }
    if (s->kind == Stmt::Declare || s->kind == Stmt::DefineStructure) {
      // Build the level-numbered structure hierarchy (rule 11): a member item
      // belongs to the nearest preceding item with a strictly smaller level.
      // Indices below address s->decls directly (items[i] aliases s->decls[i]).
      std::vector<DeclItem*> items;
      std::vector<int> parentOf;
      std::vector<std::vector<int>> children;
      for (auto& item : s->decls) {
        // RESERVED reserves storage without initialization (ADR-203/ADR-373).
        if (item.reserved &&
            (item.init || !item.initItems.empty() || item.initCall || item.valueInit))
          d_.error(item.loc, "RESERVED and INITIAL cannot be combined", "(15)");
        if (item.entryIsFunction && !item.isEntry) {
          // RETURNS is an entry-name-attribute (rule (34)): it types an ENTRY
          // declaration, never a storage item. Never silently accepted.
          d_.error(item.loc, "RETURNS is only valid on an ENTRY declaration", "(34)");
          item.entryIsFunction = false;
        }
        if (item.entryIsFunction && item.entryRetTy.varyingz) {
          // VARYINGZ return values (ADR-168) would ride the hidden varying
          // result buffer, not a C `char*`; stay diagnosed rather than emit a
          // mismatched ABI.
          d_.error(item.loc, "RETURNS of VARYINGZ is not implemented in this stage (ADR-168)",
                   "(34)");
          item.entryRetTy.varyingz = false;
        }
        if (item.entryByValue && !item.isEntry) {
          // OPTIONS(BYVALUE/LINKAGE) selects C-ABI marshalling on an ENTRY
          // declaration only; elsewhere it has no meaning. Never silently
          // accepted.
          d_.error(item.loc, "OPTIONS(BYVALUE/LINKAGE) is only valid on an ENTRY declaration",
                   "(34)");
          item.entryByValue = false;
        }
        if (!item.isEntry && (!item.uses.empty() || !item.sets.empty())) {
          // USES/SETS is an entry-name-attribute (rule (34)): it describes a
          // procedure's interface, so on a storage item it names nothing.
          d_.error(item.loc, "USES/SETS is only valid on an ENTRY declaration", "(34)");
          item.uses.clear();
          item.sets.clear();
        }
        if (item.reducible != 0 && !item.isEntry && !item.entryVariable) {
          // REDUCIBLE/IRREDUCIBLE is an entry-name-attribute (rule (34)): it
          // says how calls through the entry may be repeated, so a storage
          // item cannot carry it.
          d_.error(item.loc, "REDUCIBLE/IRREDUCIBLE is only valid on an ENTRY declaration", "(34)");
          item.reducible = 0;
        }
        if ((!item.abnormalLabel.empty() || item.normal) && !item.isEntry) {
          // ABNORMAL/NORMAL is an entry-name-attribute (rule (38)): it decides
          // where a CALL through the entry returns to.
          d_.error(item.loc, "ABNORMAL/NORMAL is only valid on an ENTRY declaration", "(38)");
          item.abnormalLabel.clear();
          item.normal = false;
        }
        if (!item.abnormalLabel.empty() && item.normal) {
          d_.error(item.loc, "ABNORMAL and NORMAL are mutually exclusive", "(38)");
          item.normal = false;
        }
        if (!item.abnormalLabel.empty() && item.entryIsFunction) {
          // A function's value comes back through the call expression, so it
          // cannot also change the return point.
          d_.error(item.loc, "ABNORMAL cannot be specified on a function entry", "(38)");
          item.abnormalLabel.clear();
        }
        if (!item.genericEntries.empty()) {
          // GENERIC (rule 41): an entry-name attribute. The name becomes a
          // generic entry point whose argument dispatches one of the listed
          // entries. Reject it on non-scalar contexts and next to a data
          // attribute (rule (15)) or an explicit ENTRY declaration (rule (34)).
          if (item.level != 0 || !item.ty.dims.empty())
            d_.error(item.loc, "GENERIC is only valid on a scalar entry name", "(12)");
          if (item.dataAttr || item.fileAttr || item.labelAttr || !item.picture.empty() ||
              item.area || item.offset || item.isCondition || item.controlled ||
              !item.basedBase.empty() || item.basedNoPtr || !item.like.empty() ||
              !item.typeRef.empty())
            d_.error(item.loc, "GENERIC cannot be combined with a data or storage attribute",
                     "(15)");
          if (item.isEntry)
            d_.error(item.loc, "GENERIC is not valid on an explicit ENTRY declaration", "(34)");
          Symbol* sym = declare(sc, item.name, Type::voidTy(), item.loc, Symbol::Generic, false);
          sym->genericEntries = item.genericEntries;
          item.sym = sym;
          continue;
        }
        if (item.internalAttr && !item.isCondition)
          d_.warn(item.loc, "attribute INTERNAL is accepted but has no effect in this stage", "(15)");
        if (item.isCondition) {
          // DECLARE name CONDITION; (rule 9): register the programmer-named
          // condition so subsequent SIGNAL/ON CONDITION(name) resolve it. Use
          // a ProcName kind symbol so lookup rejects it as a variable later,
          // mirroring how built-in conditions are checked at signal sites.
          prog_->condNames.push_back(item.name);
          Symbol* sym = declare(sc, item.name, Type::voidTy(), item.loc, Symbol::ProcName, false);
          sym->isCond = true;
          sym->hasCondKey = true;
          // IBM 22885: a condition is EXTERNAL by default (shared by name
          // across packages/objects); INTERNAL gets a module-local key.
          if (item.internalAttr)
            sym->condKey = -2000000 - (++condSerial_);
          else
            sym->condKey = (int)(unsigned)((fnv1a(item.name.data(), item.name.size()) & 0x7FFFFFFFU) + 1);
          item.sym = sym;
          continue;
        }
        if (item.isEntry || item.entryVariable) {
          for (auto& d : item.entryParams)
            d = resolveDescrType(d, sc, item.loc);
          item.entryRetTy = resolveDescrType(item.entryRetTy, sc, item.loc);
        }
        bool memberEntryVar = false;
        if (item.isEntry && !item.entryVariable && !item.ty.dims.empty())
          item.entryVariable = true; // IBM: ENTRY bounds imply VARIABLE
        if (item.entryVariable) {
          // ENTRY ... VARIABLE (ADR-171, extended per IBM 8928-8978): scalar,
          // array, structure member, LIMITED, BASED, INITIAL and TYPE alias
          // forms all denote an assignable procedure-pointer value.
          const Type* aty = item.typeRef.empty() ? nullptr : lookupOrdinal(sc, item.typeRef);
          if (!aty && !item.typeRef.empty())
            aty = lookupAlias(sc, item.typeRef);
          bool typeAliasEntry = aty && aty->isEntry();
          if (!item.isEntry && !typeAliasEntry)
            d_.error(item.loc, "VARIABLE is only valid on an ENTRY declaration", "(15)");
          else if (item.external)
            d_.error(item.loc, "an EXTERNAL ENTRY variable is not implemented (ADR-171)", "");
          else if (!typeAliasEntry && item.entryIsFunction &&
                   (item.entryRetTy.isStruct() || item.entryRetTy.isChar()))
            d_.error(item.loc,
                     "an ENTRY variable returning a STRUCTURE or CHARACTER is not supported",
                     "(38)");
          else if (!item.abnormalLabel.empty())
            d_.error(item.loc, "ABNORMAL on an ENTRY variable is not implemented (ADR-171)", "");
          else {
            Type et = typeAliasEntry
                          ? *aty
                          : Type::entryTy(item.entryParams, item.entryIsFunction, item.entryRetTy);
            if (!typeAliasEntry)
              et.entryParams = item.entryParams;
            if (!item.ty.dims.empty())
              et.dims = item.ty.dims;
            et.limitedEntry = et.limitedEntry || item.limited || item.ty.limitedEntry;
            item.ty = et;
            if (item.level > 0) {
              // Structure-member ENTRY (IBM 8978): part of the group tree.
              memberEntryVar = true;
            } else {
              Symbol* sym = declare(sc, item.name, et, item.loc, Symbol::Var, isStatic);
              sym->owner = p;
              sym->isEntryVar = true;
              sym->entryParams = et.entryParams;
              sym->entryIsFunction = et.entryIsFunction;
              if (et.entryRetTy)
                sym->entryRetTy = *et.entryRetTy;
              sym->entryByValue = item.entryByValue;
              sym->entryUses = item.uses;
              sym->entrySets = item.sets;
              sym->reducible = item.reducible;
              sym->limitedEntry = et.limitedEntry;
              if (item.init) {
                if (item.init->kind == Expr::IntLit)
                  d_.error(item.init->loc,
                           "INITIAL on an ENTRY variable requires an ENTRY value", "(26)");
                sym->initExpr = item.init.get();
              }
              if (!isStatic)
                p->localSyms.push_back(sym);
              item.sym = sym;
            }
          }
          if (!memberEntryVar)
            continue;
        }
        if (item.isEntry && !item.entryVariable) {
          if (p && item.level == 0 && isProcParamName(p, item.name)) {
            // ENTRY declaration of a procedure parameter: the parameter is an
            // entry value passed by reference, not an external entry of this
            // module (IBM 8796, 8978).
            Type et = Type::entryTy(item.entryParams, item.entryIsFunction, item.entryRetTy);
            et.limitedEntry = item.limited || item.ty.limitedEntry;
            Symbol* sym = declare(sc, item.name, et, item.loc, Symbol::Param, false);
            sym->owner = p;
            sym->isEntryVar = true;
            sym->entryParams = et.entryParams;
            sym->entryIsFunction = item.entryIsFunction;
            if (et.entryRetTy)
              sym->entryRetTy = *et.entryRetTy;
            sym->entryByValue = item.entryByValue;
            sym->limitedEntry = et.limitedEntry;
            item.sym = sym;
            continue;
          }
          if (!item.ty.dims.empty())
            d_.error(item.loc, "an array of ENTRY values is not implemented in this stage", "(12)");
          if (item.valueInit)
            d_.error(item.loc,
                     "VALUE on an ENTRY declaration is not implemented in this stage (ADR-108)",
                     "");
          // External C entry: a ProcName symbol with no PL/I body. The C
          // symbol is the EXTERNAL('name') override when given, else the
          // upper-cased PL/I identifier (rules (34),(38); z/OS ILC naming).
          // Not storage. A RETURNS(...) entry-name-attribute (rule (34))
          // makes it a function entry whose result type types a call.
          // Resolve a structure-valued RETURNS name (rule 127): the parser
          // recorded a bare structure name; resolve it to a deep copy of that
          // structure's type, mirroring resolveStructReturn for ENTRY
          // statements. A missing or non-structure reference is diagnosed.
          // A structure with a dynamic member (rule 13) is accepted; its
          // dynamic member paths are recorded for HIR lowering.
          if (!item.returnsStructName.empty()) {
            Symbol* tpl = lookup(sc, item.returnsStructName);
            if (!tpl || tpl->kind != Symbol::Var || !tpl->ty.isStruct()) {
              d_.error(item.loc,
                       "RETURNS reference '" + item.returnsStructName +
                           "' is not a structure in this scope",
                       "(127)");
              item.entryRetTy = Type::voidTy();
            } else {
              // Record dynamic member paths for HIR lowering (rule 13).
              std::vector<unsigned> prefix;
              collectDynMemberPaths(tpl->ty, prefix, item.entryRetDynMemberPaths);
              item.entryRetTy = tpl->ty; // deep copy via Type's copy constructor
            }
          }
          Type symTy = item.entryIsFunction ? item.entryRetTy : Type::voidTy();
          Symbol* sym = declare(sc, item.name, symTy, item.loc, Symbol::ProcName, false);
          sym->isEntry = true;
          sym->entryParams = item.entryParams;
          sym->entryIsFunction = item.entryIsFunction;
          sym->entryRetTy = item.entryRetTy;
          sym->entryRetDynMemberPaths = item.entryRetDynMemberPaths;
          sym->entryByValue = item.entryByValue;
          sym->entryUses = item.uses;
          sym->entrySets = item.sets;
          sym->reducible = item.reducible;
          // ADR-393: the default external spelling folds to lowercase;
          // EXTERNAL('exact') keeps the exact C symbol.
           std::string baseSym = item.extName.empty() ? pli::extSymbol(item.name) : item.extName;
           if (item.extName.empty() && (item.extCase == 2 || item.extCase == 3)) {
             std::string s = pli::extSymbol(item.name);
             for (char& c : s) c = (char)std::toupper((unsigned char)c);
             baseSym = s;
           } else if (item.extName.empty() && item.extCase == 1) {
             baseSym = pli::extSymbol(item.name); // already lower
           }
           sym->irName = "@" + baseSym;
          if (item.extName.empty() && pli::reservedPrefix(pli::extSymbol(item.name)))
            d_.error(item.loc, "'" + item.name + "' is a default-named external entry spelling a runtime-reserved symbol (" +
                                    sym->irName + "); rename it or use EXTERNAL('...')", "");
          item.sym = sym;
          entries_.push_back(sym);
          if (!item.abnormalLabel.empty())
            pendingAbnormal_.push_back({sym, p, item.loc, item.abnormalLabel});
          continue;
        }
        // Group the remaining (storage) items into a tree by level.
        int idx = (int)items.size();
        int parent = -1;
        for (int k = (int)items.size(); k-- > 0;)
          if (items[k]->level > 0 && items[k]->level < item.level) {
            parent = k;
            break;
          }
        items.push_back(&item);
        parentOf.push_back(parent);
        children.push_back({});
        if (parent >= 0)
          children[parent].push_back(idx);
      }
      // Construct the struct Type for an item from its (recursively built)
      // children; a leaf keeps its parsed scalar/array type. A dynamic array
      // member (rule 13) has its runtime bound exprs type-checked and captured
      // (with its field path) so codegen can size and address it.
      std::function<Type(int, std::vector<unsigned>, std::vector<DeclItem::DynMemberInfo>&, bool)>
          buildType = [&](int idx, std::vector<unsigned> path,
                          std::vector<DeclItem::DynMemberInfo>& dynMs,
                          bool inheritUnaligned) -> Type {
        const DeclItem& it = *items[idx];
        // z/OS 6.2: FIXED BIN/DEC scale factors must be non-negative.
        if (it.ty.isFixed() && it.ty.scale < 0) {
          d_.error(it.loc, "a FIXED scale factor must be non-negative", "(16)");
        }
        // PICTURE (rules (19),(146)-(148), ADR-290): the declared value is a
        // fixed CHARACTER string sized by the picture's output positions. The
        // runtime formatter handles numeric pictures; character pictures and
        // the F(n) scaling factor stay diagnosed for now.
        if (!it.picture.empty()) {
          const pli::PictureSpec spec = pli::classifyPicture(it.picture);
          // Rule (148): an off-class character or a binary digit specifier is
          // diagnosed before the generic picture checks.
          if (spec.badChar) {
            d_.error(it.loc,
                     "picture character '" + std::string(1, spec.badChar) +
                         "' is not in a picture class",
                     "(148)");
            return Type::chr(1);
          }
          if (spec.binary) {
            d_.error(it.loc,
                     "binary PICTURE digit elements 1, 2 and 3 are not implemented in "
                     "this stage",
                     "(148)");
            return Type::chr(1);
          }
          if (!spec.valid || spec.width <= 0) {
            d_.error(it.loc, "invalid PICTURE string", "(19)");
            return Type::chr(1);
          }
          if (!spec.numeric) {
            d_.error(it.loc, "character PICTURE variables are not implemented in this stage",
                     "(19)");
            return Type::chr(1);
          }
          if (spec.hasScale) {
            d_.error(it.loc, "the PICTURE scaling factor F(n) is not implemented in this stage",
                     "(19)");
            return Type::chr(1);
          }
          if (spec.width > 127) {
            d_.error(it.loc, "a PICTURE wider than 127 output positions is not implemented",
                     "(19)");
            return Type::chr(1);
          }
          if (spec.intDigits + spec.fracDigits > 38) {
            d_.error(it.loc,
                     "a PICTURE with more than 38 digit positions is not implemented in this "
                     "stage",
                     "(19)");
            return Type::chr(1);
          }
          Type t = Type::chr(spec.width);
          t.picture = it.picture;
          t.dims = it.ty.dims;
          return t;
        }
        // UNALIGNED packs the members of this structure with no inter-member
        // padding (ADR-169). A member inherits an enclosing UNALIGNED unless it
        // carries an explicit ALIGNED; an explicit UNALIGNED always wins.
        bool unaligned = it.unaligned || (inheritUnaligned && !it.aligned);
        // LIKE template (rule 43): the item takes the structure shape of an
        // already-declared structure variable (a deep copy of its type). A LIKE
        // item combined with its own members (the extend form) is diagnosed,
        // never silently dropped.
        if (!it.like.empty()) {
          if (!children[idx].empty())
            d_.error(
                it.loc,
                "LIKE combined with members is not implemented in this stage; use a plain LIKE",
                "(43)");
          Symbol* tpl = nullptr;
          const Type* tplTy = nullptr;
          // A qualified template LIKE S.A.B (rule 43) narrows to a minor
          // structure: the head names an already-declared structure variable
          // and each further segment names a member of it.
          size_t dot = it.like.find('.');
          if (dot == std::string::npos) {
            tpl = lookup(sc, it.like);
            if (!tpl || tpl->kind != Symbol::Var || !tpl->ty.isStruct()) {
              d_.error(it.loc, "LIKE reference '" + it.like + "' is not a structure in this scope",
                       "(43)");
              return Type::voidTy();
            }
            tplTy = &tpl->ty;
          } else {
            tpl = lookup(sc, it.like.substr(0, dot));
            if (!tpl || tpl->kind != Symbol::Var || !tpl->ty.isStruct()) {
              d_.error(it.loc, "LIKE reference '" + it.like + "' is not a structure in this scope",
                       "(43)");
              return Type::voidTy();
            }
            tplTy = &tpl->ty;
            size_t pos = dot + 1;
            while (pos <= it.like.size()) {
              size_t next = it.like.find('.', pos);
              std::string seg =
                  it.like.substr(pos, next == std::string::npos ? std::string::npos : next - pos);
              const Member* found = nullptr;
              if (!tplTy->isStruct()) {
                d_.error(it.loc,
                         "LIKE reference '" + it.like.substr(0, pos - 1) + "' is not a structure" +
                             ", so it cannot be qualified by '" + seg + "'",
                         "(43)");
                return Type::voidTy();
              }
              for (const auto& m : tplTy->members)
                if (m->name == seg) {
                  found = m.get();
                  break;
                }
              if (!found) {
                d_.error(it.loc, "LIKE reference '" + it.like + "' has no member '" + seg + "'",
                         "(43)");
                return Type::voidTy();
              }
              tplTy = &found->ty;
              if (next == std::string::npos)
                break;
              pos = next + 1;
            }
            if (!tplTy->isStruct()) {
              d_.error(it.loc, "LIKE reference '" + it.like + "' is not a structure", "(43)");
              return Type::voidTy();
            }
          }
          // LIKE of a structure with dynamic members (rule 13) is supported:
          // the dynamic member descriptors are copied as part of the type.
          // A LIKE copy keeps the template's members — with their own
          // alignment and dimensions — but not the template's storage class,
          // alignment or own dimension: `DECLARE 1 E(1000) LIKE T;` is an array
          // of 1000 copies of T's members. IBM's LIKE attribute is explicit:
          // the reference's own dimensions are not carried over, while its
          // substructures' and elements' dimensions are.
          Type t = *tplTy; // deep copy via Type's copy constructor
          t.dims = it.ty.dims;
          // An explicit ALIGNED or UNALIGNED on the item wins, and an enclosing
          // UNALIGNED packs it.
          t.unaligned = it.unaligned || (!it.aligned && (inheritUnaligned || t.unaligned));
          // Copy sema-time dynamic member info from template for LIKE inheritance.
          // Look up the template symbol here to avoid captured pointer invalidation.
          // TEMPORARILY DISABLED due to crash
          // Symbol* likeTpl = lookup(sc, it.like);
          // if (likeTpl && !likeTpl->semaDynMembers.empty()) {
          //   for (const auto& sdm : likeTpl->semaDynMembers) {
          //     DeclItem::DynMemberInfo dm;
          //     dm.path = sdm.path;
          //     dm.ub = sdm.ub;
          //     dm.lb = sdm.lb;
          //     dynMs.push_back(std::move(dm));
          //   }
          // }
          return t;
        }
        if (children[idx].empty())
          return it.ty;
        std::vector<Member> ms;
        unsigned fi = 0;
        for (int c : children[idx]) {
          std::vector<unsigned> cp = path;
          cp.push_back(fi);
          // An AREA member has no region of its own in this stage; accepting it
          // would allocate from a null region (rule (20)).
          if (items[c]->area)
            d_.error(items[c]->loc, "an AREA structure member is not implemented in this stage",
                     "(20)");
          Type ct = buildType(c, cp, dynMs, unaligned);
          if (ct.isArray() && ct.isDynamic()) {
            // A dynamic array member (rule 13): resolve its bound expressions so
            // codegen can evaluate them at entry to size the member buffer.
            for (auto& b : items[c]->dynBounds)
              if (b)
                typeExpr(b.get(), sc, p);
            for (auto& b : items[c]->dynLbBounds)
              if (b)
                typeExpr(b.get(), sc, p);
            DeclItem::DynMemberInfo dm;
            dm.path = cp;
            dm.ub = items[c]->dynBounds.empty() ? nullptr : items[c]->dynBounds[0].get();
            dm.lb = items[c]->dynLbBounds.empty() ? nullptr : items[c]->dynLbBounds[0].get();
            dynMs.push_back(std::move(dm));
          }
          if (items[c]->handleAttr)
            ct.handleId =
                (int)((fnv1a(items[c]->handleRef.data(), items[c]->handleRef.size()) & 0x3FFFFFFFu) + 1);
          ms.push_back({items[c]->name, ct});
          ++fi;
        }
        Type st = Type::structTy(std::move(ms));
        st.unaligned = unaligned;
        st.isUnion = it.unionAttr; // UNION overlay (ADR-202): members share offset 0
        st.dims = it.ty.dims;      // an array of structures: keep the level item's dimension
        // ALIGNED(n) on a member propagates as the containing struct's natural
        // alignment, so an automatic/global of this struct type is aligned.
        int maxAlign = 0;
        for (const auto& m : st.members)
          if (m->ty.align > maxAlign)
            maxAlign = m->ty.align;
        if (maxAlign > 0)
          st.align = maxAlign;
        return st;
      };
      // Declare each top-level item (no parent) as a variable; members are
      // reached by qualification and get no standalone symbol or storage.
      for (int idx = 0; idx < (int)items.size(); ++idx) {
        if (parentOf[idx] != -1)
          continue;
        DeclItem& item = *items[idx];
        std::vector<DeclItem::DynMemberInfo> dynMs;
        item.ty = buildType(idx, {}, dynMs, false);
        if (item.aligned && item.alignN > 0 && item.ty.isStruct() && item.ty.align < item.alignN)
          item.ty.align = item.alignN;
        if (!item.typeRef.empty()) {
          // TYPE <alias> (extension, ADR-114): the element type comes from
          // the alias, dimensions (if any) from this declaration.
          const Type* aty = lookupOrdinal(sc, item.typeRef);
          if (!aty)
            aty = lookupAlias(sc, item.typeRef);
          if (!aty) {
            if (item.ordinalAttr)
              d_.error(item.loc, "unknown ORDINAL type '" + item.typeRef + "' (ADR-404)", "");
            else
              d_.error(item.loc, "unknown TYPE alias '" + item.typeRef + "' (ADR-114)", "");
          }
          else {
            Type t = *aty;
            t.dims = item.ty.dims;
            item.ty = t;
          }
        }
        if (item.handleAttr) {
          if (!lookupAlias(sc, item.handleRef))
            d_.error(item.loc,
                     "HANDLE target '" + item.handleRef + "' is not a defined structure type",
                     "(15)");
          item.ty.handleId =
              (int)((fnv1a(item.handleRef.data(), item.handleRef.size()) & 0x3FFFFFFFu) + 1);
        }
        item.dynMembers = std::move(dynMs);
        if (s->kind == Stmt::DefineStructure) {
          // DEFINE STRUCTURE (extension, ADR-405): typed structures are strong
          // types — two separately defined structures never share identity,
          // while aliases of one keep its strongId (IBM 10654-10656).
          unsigned h = (unsigned)(fnv1a(item.name.data(), item.name.size()) & 0x3FFFFFFFu);
          item.ty.strongId = (int)h + 1;
          defineAlias(sc, item.name, item.ty, item.loc);
          continue;
        }
        // Copy sema-time dynamic member info to the Symbol for LIKE inheritance.
        // TEMPORARILY DISABLED due to crash
        // item.sym->semaDynMembers.reserve(item.dynMembers.size());
        // for (const auto& dm : item.dynMembers) {
        //   Symbol::SemaDynMemberInfo sdm;
        //   sdm.path = dm.path;
        //   sdm.ub = dm.ub;
        //   sdm.lb = dm.lb;
        //   item.sym->semaDynMembers.push_back(std::move(sdm));
        // }
        // A STATIC AREA (rule (20)) is real static storage: its region lives for
        // the whole program. AREA(*) inherits the argument's region, so the
        // storage attribute cannot apply to it.
        // STATIC storage class (rule 23): applies to any variable, not just AREA.
        // Non-AREA STATIC variables get true static storage (LLVM global).
        // AREA STATIC already handled; EXTERNAL handled separately below.
        // Package-level variables (isStatic) have program lifetime (ADR-109),
        // but BASED/DEFINED/CONTROLLED/FILE variables cannot be STATIC (rule 23).
        if (isStatic && !item.sawStatic && item.basedBase.empty() && item.definedBase.empty() &&
            !item.controlled && !item.fileAttr && !item.areaStar) {
          item.sawStatic = true;
        }
        bool staticItem = item.sawStatic && !item.areaStar;
        item.sym = declare(sc, item.name, item.ty, item.loc, Symbol::Var, staticItem);
        item.sym->owner = p; // which procedure's frame holds this variable
        item.sym->paramByVal = item.paramByVal;
        item.sym->paramByAddr = item.paramByAddr;
        item.sym->paramDir = item.paramDir;
        item.sym->limitedEntry = item.limited;
        // STATIC on invalid targets (rule 23)
        if (item.sawStatic) {
          if (!item.basedBase.empty()) {
            d_.error(item.loc, "STATIC attribute not allowed on BASED variable", "(23)");
          }
          if (!item.definedBase.empty()) {
            d_.error(item.loc, "STATIC attribute not allowed on DEFINED variable", "(23)");
          }
          if (item.controlled && !(p && p->isPackage)) {
            d_.error(item.loc, "STATIC attribute not allowed on CONTROLLED variable", "(23)");
          }
          if (item.fileAttr) {
            d_.error(item.loc, "STATIC attribute not allowed on FILE variable", "(23)");
          }
          // STATIC in a nested block (BEGIN or an ON unit) has program lifetime
          // (rule 23): the variable is emitted as a module global by emitGlobals
          // and INITIAL runs once at program start. A STATIC AREA (rule (20))
          // is handled identically — its region is whole-program static.
        }
        if (item.external) {
          // EXTERNAL (rule (42)): shared across translation units via a
          // common global, so every module resolves the same symbol.
          item.sym->external = true;
          item.sym->isStatic = true;
          item.sym->irName = "@" + (item.extName.empty() ? "pli_g_" + pli::extSymbol(item.name) : item.extName);
        }
        if (item.fileAttr) {
          // A FILE variable carries no runtime storage of its own: its identity
          // is the compile-time slot that OPEN/CLOSE/FILE( f ) pass to pli_runtime.
          // A dimension makes it an array of file variables, which needs one slot
          // per element and a subscripted designator in every file statement
          // (OPEN FILE(F(i)) is not parsed yet), so it is diagnosed (rule (12)).
          if (!item.ty.dims.empty())
            d_.error(item.loc, "an array of FILE variables is not implemented in this stage",
                     "(12)");
          item.sym->fileAttr = true;
          item.sym->fileNonprint = item.nonprint;
          item.sym->filePrint = item.printAttr;
          item.sym->fileSlot = nextFileSlot_++;
          storage_.pop_back();
        }
        // TASK/EVENT names (rules (15),(79),(82), QR2.8): scalars or
        // constant-bound arrays of handles; dynamic extents, INITIAL/VALUE,
        // LIKE/DEFINED/BASED stay diagnosed.
         if (item.ty.isTask() || item.ty.isEvent()) {
           const char* what = item.ty.isTask() ? "TASK" : "EVENT";
           if (item.ty.isTask() && item.ty.isDynamic())
             d_.error(item.loc,
                      std::string("dynamic ") + what +
                          " array bounds are not implemented in this stage",
                      "(15)");
           if (item.init || !item.initItems.empty() || item.initCall || item.valueInit)
            d_.error(item.loc,
                     std::string("INITIAL/VALUE on a ") + what +
                         " variable is not implemented in this stage",
                     "(26)");
          if (!item.like.empty() || !item.definedBase.empty() || !item.basedBase.empty() ||
              item.basedNoPtr)
            d_.error(item.loc,
                     std::string("LIKE/DEFINED/BASED on a ") + what +
                         " variable is not implemented in this stage",
                     "(15)");
        }
        // DEFINED (rule 24): the item overlays the storage of an already-
        // declared variable in this scope, so it needs no storage of its
        // own — references resolve to the base's address (ADR-018).
        // Unsupported forms are diagnosed, never silently dropped.
        bool isDefined = false;
        if (!item.definedBase.empty()) {
          Symbol* base = lookup(sc, item.definedBase);
          if (!base || base->kind != Symbol::Var) {
            d_.error(item.loc,
                     "DEFINED base '" + item.definedBase + "' is not a variable in this scope",
                     "(24)");
          } else if (base->owner != p && !(base->external || base->isStatic)) {
            d_.error(item.loc,
                     "DEFINED across an enclosing procedure is not implemented in this stage",
                     "(24)");
          } else if (item.definedSubs.empty() && item.hasPos) {
            // String-overlay defining (rule 24): POSITION starts a CHARACTER
            // view at the n-th character of the base, so the item may be a
            // different length than the base as long as it fits. Arrays and
            // BIT (bit-granular positions) stay diagnosed.
            long long itemUnits = item.ty.isArray() ? -1 : definedCharUnits(item.ty);
            long long baseUnits = definedCharUnits(base->ty);
            if (itemUnits < 0 || baseUnits < 0) {
              d_.error(item.loc,
                       "POSITION requires a scalar CHARACTER item and base (string-overlay "
                       "defining)",
                       "(24)");
            } else if (definedPosFits(d_, item.loc, item.pos, itemUnits, baseUnits, "base")) {
              item.sym->definedBase = base;
              item.sym->definedPos = item.pos - 1;
              isDefined = true;
            }
          } else if (item.definedSubs.empty()) {
            // Whole-base overlay (rule 24): the item shares the base's storage.
            // For a structure base with no explicit structure on the item, inherit
            // the base's structure type (same-type view).
            if (base->ty.isStruct() && !item.ty.isStruct()) {
              item.ty = base->ty; // deep copy via Type's copy constructor
              // Apply item's explicit ALIGNED/UNALIGNED if present.
              item.ty.unaligned = item.unaligned || (!item.aligned && item.ty.unaligned);
              // Keep the symbol's type in sync for codegen.
              item.sym->ty = item.ty;
            }
            // Use typeStorageBytes (not definedScalarBytes) so aggregates participate
            // in the memory-view size check.
            long long itemBytes = typeStorageBytes(item.ty);
            long long baseBytes = typeStorageBytes(base->ty);
            bool sameView = item.ty == base->ty || (itemBytes > 0 && itemBytes == baseBytes);
            bool alignedAgree = (item.ty.unaligned == base->ty.unaligned);
            if (item.ty.isStruct() || base->ty.isStruct()) {
              if (!alignedAgree) {
                d_.error(item.loc,
                         "DEFINED requires the item and its base to agree in ALIGNED/UNALIGNED "
                         "(rule 24)",
                         "(24)");
              } else if (itemBytes <= 0 || baseBytes <= 0 || itemBytes > baseBytes) {
                d_.error(item.loc,
                         "DEFINED overlay does not fit into its base (" +
                             std::to_string(itemBytes) + " byte(s) vs " +
                             std::to_string(baseBytes) + ")",
                         "(24)");
              } else {
                item.sym->definedBase = base;
                isDefined = true;
              }
            } else if (item.ty.isArray() || base->ty.isArray()) {
              // Array overlay (rule 24; IBM simple defining): the item starts at
              // the base's first element. The bounds need not match — the item
              // only has to fit — but the element types must (same type, or the
              // same element storage size, which is the scalar overlay rule).
              long long itemN = fixedElemCount(item.ty);
              long long baseN = fixedElemCount(base->ty);
              long long itemElem =
                  item.ty.isArray() ? definedScalarBytes(item.ty.elementType()) : itemBytes;
              long long baseElem =
                  base->ty.isArray() ? definedScalarBytes(base->ty.elementType()) : baseBytes;
              if (!item.ty.isArray() || !base->ty.isArray()) {
                d_.error(item.loc,
                         "DEFINED requires the item and its base to be both arrays or both "
                         "scalars",
                         "(24)");
              } else if (itemN < 0 || baseN < 0) {
                d_.error(item.loc,
                         "DEFINED over an array with a runtime extent is not implemented in this "
                         "stage",
                         "(24)");
              } else if (itemElem <= 0 || baseElem <= 0 || itemElem != baseElem) {
                d_.error(item.loc,
                         "a DEFINED array needs its base's element type and size (" +
                             item.ty.elementType().desc() + " vs " + base->ty.elementType().desc() +
                             ")",
                         "(24)");
              } else if (itemN > baseN) {
                d_.error(item.loc,
                         "a DEFINED array must fit into its base (" + std::to_string(itemN) +
                             " element(s), base has " + std::to_string(baseN) + ")",
                         "(24)");
              } else if (!alignedAgree) {
                d_.error(item.loc,
                         "DEFINED requires the item and its base to agree in ALIGNED/UNALIGNED "
                         "(rule 24)",
                         "(24)");
              } else {
                item.sym->definedBase = base;
                isDefined = true;
              }
            } else if (!alignedAgree || !sameView) {
              d_.error(item.loc,
                       "DEFINED requires the item and base to have the same storage size (" +
                           item.ty.desc() + " vs " + base->ty.desc() + ")",
                       "(24)");
            } else {
              item.sym->definedBase = base;
              isDefined = true;
            }
          } else {
            // Subscripted base DEFINED X(...) (rules 126,134): each base
            // subscript is a constant index or an iSUB dummy. A kSUB dummy
            // names the item's k-th subscript; the same dummy may drive
            // several base axes (X(1SUB,1SUB) overlays a diagonal). With only
            // constants, the item is a scalar overlay of one element.
            if (!base->ty.isArray()) {
              d_.error(item.loc,
                       "DEFINED base '" + item.definedBase +
                           "' is not an array and cannot be subscripted",
                       "(126)");
            } else if (hasRuntimeExtent(base->ty)) {
              // A flat element GEP needs the base's compile-time shape; a
              // runtime extent would address past the declared placeholder.
              d_.error(item.loc,
                       "DEFINED over an array with a runtime extent is not implemented in this "
                       "stage",
                       "(126)");
            } else if (item.definedSubs.size() != base->ty.dims.size()) {
              d_.error(item.loc,
                       "DEFINED base '" + item.definedBase + "' has " +
                           std::to_string(base->ty.dims.size()) + " dimension(s) but takes " +
                           std::to_string(item.definedSubs.size()) + " subscript(s)",
                       "(126)");
            } else {
              const size_t nAx = base->ty.dims.size();
              std::vector<long long> cst(nAx, 0);
              std::vector<int> slotAxis(nAx, -1);
              std::vector<long long> slotMult(nAx, 1), slotAdd(nAx, 0);
              std::vector<bool> axisUsed(item.ty.dims.size(), false);
              int nIsub = 0;
              bool ok = true;
              bool runtimeSub = false;
              for (size_t k = 0; k < item.definedSubs.size(); ++k) {
                const DefinedSub& ds = item.definedSubs[k];
                if (ds.isub) {
                  // The dummy names one subscript of the item; out-of-range
                  // numbers would leave the item's axes unmapped.
                  if (ds.axis < 0 || (size_t)ds.axis >= item.ty.dims.size()) {
                    d_.error(item.loc,
                             "iSUB dummy " + std::to_string(ds.axis + 1) +
                                 "SUB names a subscript the item does not have",
                             "(134)");
                    ok = false;
                    continue;
                  }
                  slotAxis[k] = ds.axis;
                  slotMult[k] = ds.mult;
                  slotAdd[k] = ds.add;
                  axisUsed[ds.axis] = true;
                  ++nIsub;
                } else if (ds.expr && ds.expr->kind == Expr::IntLit) {
                  cst[k] = ds.expr->ival;
                  const Dim& d = base->ty.dims[k];
                  if (cst[k] < d.lb || cst[k] > d.ub)
                    d_.error(ds.expr->loc,
                             "DEFINED base subscript " + std::to_string(cst[k]) +
                                 " is out of bounds " + std::to_string(d.lb) + ":" +
                                 std::to_string(d.ub),
                             "(126)");
                } else if (ds.expr) {
                  // A runtime base subscript: it is re-evaluated at each
                  // reference to the defined item and checked when it runs
                  // (rule 126), so only its type is checked here.
                  typeExpr(ds.expr.get(), sc, p);
                  runtimeSub = true;
                  if (!ds.expr->ty.isVoid() && !isIntegerSubscriptType(ds.expr->ty)) {
                    d_.error(ds.expr->loc,
                             "a DEFINED base subscript must be of an integer type, not " +
                                 ds.expr->ty.desc(),
                             "(126)");
                    ok = false;
                  }
                } else {
                  d_.error(item.loc, "expected a DEFINED base subscript", "(24)");
                  ok = false;
                }
              }
              if (ok && nIsub > 0 && runtimeSub) {
                // An iSUB overlay maps item axes onto base axes; a runtime
                // base index would need a per-reference map, so keep the
                // other base subscripts constant (rule 134).
                d_.error(item.loc,
                         "DEFINED iSUB defining requires the other base subscripts to be "
                         "constant",
                         "(134)");
                ok = false;
              }
              if (ok && nIsub > 0 && item.hasPos) {
                // IBM2130I: POSITION is string-overlay defining and cannot be
                // combined with iSUB defining.
                d_.error(item.loc, "POSITION cannot be used with iSUB defining", "(24)");
                ok = false;
              }
              if (ok && nIsub > 0) {
                // iSUB overlay: Y overlays the base element selected by its
                // subscripts. With index arithmetic Y(i) -> X(m*i + c), the
                // affine image of each mapped item axis must stay within its
                // base axis bounds, and every item axis must be mapped so the
                // per-axis bounds check covers the whole item.
                bool match = item.ty.isArray() && item.ty.elementType() == base->ty.elementType();
                for (size_t j = 0; match && j < axisUsed.size(); ++j)
                  if (!axisUsed[j])
                    match = false;
                if (!match)
                  d_.error(item.loc,
                           "DEFINED iSUB base requires an array of the base's element type "
                           "whose every subscript appears as an iSUB dummy",
                           "(134)");
                bool fits = true;
                for (size_t k = 0; ok && match && k < nAx; ++k) {
                  if (slotAxis[k] < 0)
                    continue;
                  const Dim& dd = base->ty.dims[k];
                  const Dim& yd = item.ty.dims[slotAxis[k]];
                  long long lo = slotMult[k] * yd.lb + slotAdd[k];
                  long long hi = slotMult[k] * yd.ub + slotAdd[k];
                  if (lo > hi)
                    std::swap(lo, hi);
                  if (lo < dd.lb || hi > dd.ub) {
                    fits = false;
                    d_.error(item.loc,
                             "DEFINED iSUB axis " + std::to_string(slotAxis[k] + 1) +
                                 " maps to base subscript " + std::to_string(k + 1) +
                                 " outside its bounds " + std::to_string(dd.lb) + ":" +
                                 std::to_string(dd.ub),
                             "(134)");
                  }
                }
                if (ok && match && fits) {
                  item.sym->definedBase = base;
                  item.sym->definedConst = cst;
                  item.sym->definedSlotAxis = slotAxis;
                  item.sym->definedSlotMult = slotMult;
                  item.sym->definedSlotAdd = slotAdd;
                  isDefined = true;
                }
              } else if (ok && item.hasPos) {
                // POSITION inside a base element (rule 24): a CHARACTER view of
                // that element starting at the n-th character. The item is a
                // scalar, so no element addressing follows.
                long long itemUnits = item.ty.isArray() ? -1 : definedCharUnits(item.ty);
                long long elUnits = definedCharUnits(base->ty.elementType());
                if (itemUnits < 0 || elUnits < 0) {
                  d_.error(item.loc, "POSITION requires a scalar CHARACTER item and base element",
                           "(24)");
                } else if (definedPosFits(d_, item.loc, item.pos, itemUnits, elUnits,
                                          "base element")) {
                  item.sym->definedBase = base;
                  item.sym->definedConst = cst;
                  item.sym->definedPos = item.pos - 1;
                  isDefined = true;
                }
              } else if (ok) {
                // All-constant element overlay: Y is a scalar of X's element type.
                if (item.ty == base->ty.elementType()) {
                  item.sym->definedBase = base;
                  item.sym->definedConst = cst;
                  isDefined = true;
                } else {
                  d_.error(item.loc,
                           item.ty.isArray()
                               ? "DEFINED element base requires a scalar item, not an array"
                               : "DEFINED element base requires a scalar item of the base's "
                                 "element type (" +
                                     item.ty.desc() + " vs " + base->ty.elementType().desc() + ")",
                           "(24)");
                }
              }
            }
          }
        }
        // BASED (rule 25): the declared item overlays the storage addressed by
        // a POINTER variable, so it has no storage of its own. The base must be
        // a POINTER variable/parameter in scope; a based structure member is
        // addressed through the pointer value at every reference. Resolution
        // defers to after all DECLAREs are collected, so a POINTER declared
        // later in the same procedure (or a bare POINTER parameter) resolves.
        if (!item.basedBase.empty()) {
          Symbol* base = lookup(sc, item.basedBase);
          if (base && (base->kind == Symbol::Var || base->kind == Symbol::Param) &&
              base->ty.isPointer())
            item.sym->basedBase = base;
          else
            pendingBased_.push_back({&item, sc, p});
        } else if (item.basedNoPtr) {
          // Bare BASED (rule 25): unconnected storage; references must carry an
          // explicit locator (rule (124)). No implicit locator is declared.
          item.sym->basedNoPtr = true;
        }
        // CONTROLLED (rule (15), ADR-140): storage managed by an explicit
        // generation stack. This slice accepts the attribute and diagnoses
        // invalid combinations; allocation itself stays out (rules 87-90).
        if (item.controlled) {
          item.sym->controlled = true;
          // CONTROLLED has generation-stack storage (rule (15), SC26-3114),
          // never STATIC — even at package scope (ADR-109 collects package
          // data as static). A package CONTROLLED keeps controlled storage
          // so INITIAL assigns per allocation, not once as a global.
          if (!item.external)
            item.sym->isStatic = false;
          // Cross-object CONTROLLED storage: a per-module counter would reuse
          // the same slot index for unrelated variables in separate object
          // files (e.g. net's conn_rec and a program's body). Assign a
          // deterministic key from the variable's qualified name instead, so
          // every compilation unit agrees and slots never collide.
          std::string qname = (p->parent ? p->parent->name + "$" : "") + p->name + "$" + item.name;
          item.sym->ctlSlot = (int)(fnv1a(qname.data(), qname.size()) & 0x7FFFFFFF);
          auto ctlErr = [&](const char* what, const char* rule) {
            d_.error(item.loc, std::string("CONTROLLED+") + what + " is not implemented", rule);
          };
          // A scalar CONTROLLED initial value (rule (26)) is assigned with each
          // allocation (implicit entry generation and every ALLOCATE), like a
          // CONTROLLED structure's per-member INITIAL (ADR-175). A top-level
          // INITIAL itemlist on a CONTROLLED structure is also served: the
          // structure path below populates initElems and emitCtlInit assigns it
          // into each fresh generation. INITIAL(CALL), a single initial
          // expression on an aggregate, and any top-level itemlist on a
          // CONTROLLED array stay diagnosed.
          if (item.initCall ||
              (item.ty.isArray() && (item.init || !item.initItems.empty())) ||
              (item.ty.isStruct() && item.init))
            ctlErr("INITIAL", "(26)");
          if (item.valueInit)
            ctlErr("VALUE", "(ADR-108)");
          if (!item.like.empty())
            ctlErr("LIKE", "(15)");
          if (!item.definedBase.empty())
            ctlErr("DEFINED", "(24)");
          if (!item.basedBase.empty() || item.basedNoPtr)
            ctlErr("BASED", "(25)");
          // CONTROLLED dynamic arrays (rules (13),(89), IBM asterisk notation):
          // each dynamic axis must be `*` (an adjustable extent supplied by
          // each ALLOCATE), of any rank: `DCL G(*)`, `DCL X(*,*)`,
          // `DCL Y(10,*)`. A scalar `DCL FDS FIXED CONTROLLED` with
          // `ALLOCATE FDS(n)` is the same idiom with the dimension deferred
          // to ALLOCATE. Non-`*` runtime bounds stay diagnosed (declare the
          // axis `*` and size it at each ALLOCATE instead).
          if (item.ty.isDynamic()) {
            const Type& el = item.ty.elementType();
            bool numEl = !el.isChar() && !el.isStruct() && !el.isPointer() && !el.isVoid() &&
                         (el.isNumeric() || el.isBit());
            // Fixed axes keep their DECLARE bounds, `*` (adj) axes take each
            // ALLOCATE's extent, and a non-`*` runtime upper bound `A(n)` is
            // evaluated once at block entry to size the implicit generation
            // (rules (13),(89)). A dynamic lower bound stays diagnosed: the
            // controlled element path assumes a static lower bound.
            if (!numEl)
              d_.error(item.loc,
                       "a CONTROLLED array of CHARACTER, structures, or pointers is not "
                       "implemented in this stage",
                       "(12)");
            else {
              bool lbDyn = false;
              for (const auto& d : item.ty.dims)
                if (d.lbDyn)
                  lbDyn = true;
              if (lbDyn)
                d_.error(item.loc,
                         "a CONTROLLED array with a dynamic lower bound is not implemented in "
                         "this stage",
                         "(13)");
            }
          }
        }
        // AREA (rule (20)): a region for out-of-order BASED allocation. The
        // optional size is a compile-time constant in bytes (default 1000, the
        // IBM default); the region is created at procedure entry.
        if (item.area) {
          // An array of AREA (rule (20)) gives each element its own region,
          // created and destroyed with the block. A runtime extent would need
          // one region per element created in a loop, so it stays diagnosed.
          if (item.ty.isDynamic())
            d_.error(item.loc,
                     "an AREA array with a variable bound is not implemented in "
                     "this stage",
                     "(20)");
          // A STATIC area is served by irgen (a module global slot created on
          // first use); an EXTERNAL area (ADR-318) reuses that path, because
          // the slot is a common global, so every module reaches one region.
          auto areaErr = [&](const char* what, const char* rule) {
            d_.error(item.loc, std::string("AREA+") + what + " is not implemented", rule);
          };
          if (item.init || !item.initItems.empty() || item.initCall)
            areaErr("INITIAL", "(26)");
          if (item.valueInit)
            areaErr("VALUE", "(ADR-108)");
          if (!item.like.empty())
            areaErr("LIKE", "(15)");
          if (!item.definedBase.empty())
            areaErr("DEFINED", "(24)");
          if (!item.basedBase.empty() || item.basedNoPtr)
            areaErr("BASED", "(25)");
          if (item.controlled)
            areaErr("CONTROLLED", "(15)");
          // AREA(*) (rule (20)) takes its size from the argument, so it is
          // meaningful only on a procedure parameter; a parameter has no
          // storage of its own, so STATIC cannot apply to either AREA form.
          bool isParam =
              std::find(p->params.begin(), p->params.end(), item.name) != p->params.end();
          if (!isParam)
            for (auto& st : p->body)
              if (st && st->kind == Stmt::Entry &&
                  std::find(st->params.begin(), st->params.end(), item.name) != st->params.end())
                isParam = true;
          if (item.areaStar) {
            if (!isParam)
              d_.error(item.loc,
                       "AREA(*) requires a parameter: the size is inherited from the argument",
                       "(20)");
          } else if (item.areaSize) {
            typeExpr(item.areaSize.get(), sc, p);
            if (item.areaSize->kind == Expr::IntLit && item.areaSize->ival > 0)
              item.sym->areaSize = item.areaSize->ival;
            else
              d_.error(item.areaSize->loc, "an AREA size must be a positive constant in this stage",
                       "(20)");
          }
          if (isParam && item.sawStatic)
            d_.error(item.loc, "a parameter has no storage of its own, so STATIC cannot apply",
                     "(20)");
        }
        // STATIC on any parameter is invalid (rule 23)
        // Recompute isParam for non-AREA items
        if (item.sawStatic) {
          bool isParam =
              std::find(p->params.begin(), p->params.end(), item.name) != p->params.end();
          if (!isParam)
            for (auto& st : p->body)
              if (st && st->kind == Stmt::Entry &&
                  std::find(st->params.begin(), st->params.end(), item.name) != st->params.end())
                isParam = true;
          if (isParam)
            d_.error(item.loc, "STATIC attribute not allowed on parameter", "(23)");
        }
        // OFFSET (rule (22)): an opaque locator into an AREA. The optional
        // reference names the associated AREA; it is validated here and used to
        // check the ALLOCATE/FREE ... IN(area) option.
        if (item.offset) {
          if (!item.offsetRef.empty()) {
            Symbol* ar = lookup(sc, item.offsetRef);
            if (ar && ar->ty.isArea() && !ar->ty.isArray())
              item.sym->offsetArea = ar;
            else if (ar && ar->ty.isArea())
              d_.error(item.loc,
                       "OFFSET(" + item.offsetRef +
                           ") requires a scalar AREA variable, not a whole array",
                       "(22)");
            else
              d_.error(item.loc, "OFFSET(" + item.offsetRef + ") requires an AREA variable",
                       "(22)");
          }
        }
        // OPTIONAL (extension, ADR-119): only valid on a procedure parameter;
        // the flag rides the symbol into call checking. ENTRY-statement
        // parameters resolve by name as well (rule 56).
        if (item.optional) {
          bool isParam =
              std::find(p->params.begin(), p->params.end(), item.name) != p->params.end();
          if (!isParam)
            for (auto& st : p->body)
              if (st && st->kind == Stmt::Entry &&
                  std::find(st->params.begin(), st->params.end(), item.name) != st->params.end())
                isParam = true;
          if (!isParam)
            d_.error(item.loc, "OPTIONAL is only valid on a procedure parameter (ADR-119)", "");
          else
            item.sym->isOptional = true;
        }
        // Fixed CHARACTER arrays (rule (12)) and numeric/BIT element arrays are
        // served; a VARYING, adjustable-length, CONTROLLED, or dynamic-extent
        // CHARACTER array stays diagnosed, never silently miscompiled
        // (invariant 2). INITIAL on an array (rule 26) expands its
        // itemlist (with iteration factors and '*') into one value per element.
        if (item.ty.isArray() && !isDefined) {
          // adjustable/CONTROLLED/dynamic-extent CHARACTER element arrays served (rule 12).
          // VARYING element arrays are now supported (rule 12)
          if (item.ty.isDynamic()) {
            // Dynamic (runtime-extent) arrays (rules (12),(13)): this stage
            // serves only a single-axis AUTOMATIC array whose lower and upper
            // bounds may be runtime expressions. A `*` adjustable extent is a
            // parameter-only form whose bound is supplied by the caller at call
            // time. Resolve the runtime bound expressions' symbols so codegen
            // can evaluate them at entry to size the buffer.
            bool hasStar = false;
            for (const auto& d : item.ty.dims)
              if (d.adj)
                hasStar = true;
            bool isParam =
                std::find(p->params.begin(), p->params.end(), item.name) != p->params.end();
            // A `(*)` CONTROLLED array is not a parameter adjustable: its
            // extents come from each ALLOCATE (rules (13),(89)), like CHAR(*).
            // Any rank is served (fixed axes keep DECLARE bounds unless an
            // ALLOCATE bound overrides them); the element must be numeric/BIT.
            bool ctlStar = item.controlled && hasStar && !item.ty.elementType().isChar() &&
                           (item.ty.elementType().isNumeric() || item.ty.elementType().isBit());
            // A `(*)` BASED array takes its extent from each ALLOCATE
            // (rules (13),(25),(89)), like a CONTROLLED `(*)` axis.
            // Served: leading '*' with constant later axes. Multiple '*' diagnosed.
            bool basedStar =
                hasStar && (!item.basedBase.empty() || item.basedNoPtr || item.sym->isBased());
            bool basedMultiStar = false;
            if (basedStar) {
              for (size_t k = 1; k < item.ty.dims.size(); ++k)
                if (item.ty.dims[k].adj)
                  basedMultiStar = true;
              if (!item.ty.dims.empty() && !item.ty.dims[0].adj)
                basedMultiStar = true;
            }
            if (hasStar && !isParam && !ctlStar && !basedStar)
              d_.error(item.loc, "a '*' adjustable extent is only valid on a parameter", "(13)");
            if (basedMultiStar)
              d_.error(item.loc, "a BASED '*' extent needs a leading '*' with constant later axes",
                       "(13)");
            if (hasStar && isParam) {
              // A multi-axis '*' parameter is served when any axis is adjustable.
              // Each dynamic axis gets a hidden extent argument at the call site.
              // The leading '*' must be on the first axis for the call ABI.
              if (!item.ty.dims.empty() && !item.ty.dims[0].adj) {
                d_.error(item.loc,
                         "a '*' extent parameter requires a leading '*' on the first axis",
                         "(13)");
              }
            }
            for (auto& b : item.dynBounds)
              if (b)
                typeExpr(b.get(), sc, p);
            for (auto& b : item.dynLbBounds)
              if (b)
                typeExpr(b.get(), sc, p);
            // Dynamic later axes are served (rules (12),(13)): every axis may
            // carry a runtime extent; later axes are evaluated at block entry and
            // fold into the flat row-major index (Wave 2 contract).
            // A single-axis dynamic lower bound on a parameter is served:
            // the bound exprs name caller-supplied params read at entry.
            if (item.sym->isStatic)
              d_.error(item.loc, "a dynamic array must be AUTOMATIC in this stage", "(13)");
            if (!item.initItems.empty()) {
              // INITIAL on a dynamic array (rule (26)): the extent is runtime, so
              // the itemlist cannot be count-checked here; expand it into the flat
              // element list and store it into the runtime buffer at block entry.
              std::vector<Expr*> elems;
              expandInitItems(item.initItems, item.ty.elementType(), item.loc, elems);
              item.sym->initElems = std::move(elems);
              // STATIC INITIAL requires constant expressions (rules (23),(26)).
              if (item.sym->isStatic)
                checkStaticConstants(item.sym->initElems);
            }
          } else if (!item.initItems.empty()) {
            std::vector<Expr*> elems;
            long long n = elementCount(item.ty);
            expandInitItems(item.initItems, item.ty.elementType(), item.loc, elems, n);
            if ((long long)elems.size() != n)
              d_.error(item.loc,
                       "INITIAL supplies " + std::to_string(elems.size()) +
                           " value(s) for an array of " + std::to_string(n) + " element(s)",
                       "(26)");
            else {
              item.sym->initElems = std::move(elems);
              // STATIC INITIAL requires constant expressions (rules (23),(26)).
              if (item.sym->isStatic)
                checkStaticConstants(item.sym->initElems);
            }
          }
        }
        // Adjustable CHARACTER length (rule (18)): `CHAR(*)` or `CHAR(expr)`
        // on a scalar character variable. On a parameter the length is
        // caller-supplied at call time; on a CONTROLLED variable it is the
        // ALLOCATE size (rule (15)): either the `CHAR(expr)` descriptor or,
        // for `CHAR(*)`, the dimension-attribute `(expr)` / `CHAR(expr)` at
        // each ALLOCATE (rule (89)). VARYING STAR on CONTROLLED is served
        // deferred; other VARYING STAR uses stay diagnosed.
        if (item.ty.isChar() && (item.ty.starLen || item.slenExpr)) {
          bool isParam =
              std::find(p->params.begin(), p->params.end(), item.name) != p->params.end();
          if (!isParam)
            for (auto& st : p->body)
              if (st && st->kind == Stmt::Entry &&
                  std::find(st->params.begin(), st->params.end(), item.name) != st->params.end())
                isParam = true;
          bool isControlled = item.controlled;
          if (item.slenExpr && item.sym)
            item.sym->declHasLen = true;
          if (!isParam && !isControlled && !item.slenExpr)
            d_.error(item.loc,
                     "an adjustable CHARACTER length is only valid on a parameter or CONTROLLED "
                     "variable",
                     "(18)");
          // adjustable CHARACTER length on an array served (rule 12).
          else if (isControlled && !isParam && !item.slenExpr && !item.ty.starLen)
            d_.error(item.loc,
                     "a CONTROLLED adjustable CHARACTER length needs CHAR(expr) for the ALLOCATE "
                     "size",
                     "(18)");
          else if (item.slenExpr) {
            // CHAR(expr): type the runtime length expression (on a parameter
            // it usually names a caller parameter read at entry, mirroring a
            // dynamic array bound; on CONTROLLED it is evaluated at each
            // ALLOCATE).
            typeExpr(item.slenExpr.get(), sc, p);
            if (!item.slenExpr->ty.isNumeric())
              d_.error(item.slenExpr->loc, "CHARACTER length must be numeric", "(18)");
          }
        }
        if (item.initAcross) {
          // INITACROSS (z/OS 6.2): each row is one array element; its values
          // fill the structure members in declaration order.
          if (!item.ty.isArray() || item.ty.dims.size() != 1 || !item.ty.isStruct())
            d_.error(item.loc, "INITACROSS requires a one-dimensional array of structures", "(26)");
          else if (item.init || !item.initItems.empty() || item.initCall || item.valueInit)
            d_.error(item.loc, "INITACROSS cannot be combined with INITIAL or VALUE", "(26)");
          else {
            long long n = elementCount(item.ty);
            if ((long long)item.initAcrossRows.size() != n)
              d_.error(item.loc, "INITACROSS supplies " + std::to_string(item.initAcrossRows.size()) +
                                     " element(s) for an array of " + std::to_string(n) + " element(s)",
                       "(26)");
            else {
              size_t nMembers = item.ty.members.size();
              bool ok = true;
              std::vector<Expr*> elems;
              for (auto& row : item.initAcrossRows) {
                if (row.kind != InitItem::Group) {
                  ok = false;
                  break;
                }
                if (row.items.size() != nMembers) {
                  d_.error(item.loc, "INITACROSS element count does not match the structure members", "(26)");
                  ok = false;
                  break;
                }
                for (size_t j = 0; j < nMembers; ++j) {
                  const Type& mt = item.ty.members[j]->ty;
                  if (mt.isStruct() || mt.isArray()) {
                    d_.error(item.loc, "INITACROSS members must be scalars", "(26)");
                    ok = false;
                    break;
                  }
                  if (row.items[j].kind != InitItem::Value || !row.items[j].value) {
                    d_.error(item.loc, "INITACROSS values must be constants", "(26)");
                    ok = false;
                    break;
                  }
                  if (Expr* f = foldInitialConstant(row.items[j].value.get(), mt, item.loc)) {
                    elems.push_back(f);
                  } else {
                    d_.error(item.loc, "INITACROSS value is not compatible with member", "(26)");
                    ok = false;
                    break;
                  }
                }
                if (!ok) break;
              }
              if (ok) {
                item.sym->initElems = std::move(elems);
                if (item.sym->isStatic)
                  checkStaticConstants(item.sym->initElems);
              }
            }
          }
          item.initAcross = false;
          // keep initAcrossRows alive: initElems stores non-owning pointers into it
        }
        if (item.ty.isStruct() &&
            (!item.initItems.empty() || structHasMemberInit(items, children, idx))) {
          // INITIAL on a structure (rule (26)): flatten the itemlist (iteration
          // factors, '*' and groups) and fold each value against its member's
          // type in declaration order. The count must match the scalar leaves.
          // CONTROLLED keeps generation-stack storage even at package scope,
          // so its member INITIAL assigns per allocation (SC26-3114), never
          // as a static global initializer.
          // STATIC structures with INITIAL are now supported (rule 26): they
          // get constant-folded global initializers in emitGlobals().
          if (item.sym->controlled && hasDynamicMember(item.ty)) {
            d_.error(item.loc,
                     "INITIAL on a CONTROLLED structure with a dynamic member is "
                     "not implemented in this stage",
                     "(26)");
          } else if (hasDynamicMember(item.ty)) {
            // INITIAL covering a dynamic member (rules (13),(26), ADR-092):
            // only a trailing top-level dynamic array member is served — the
            // itemlist fills the static leaves first, then one buffer element
            // per remaining value (no compile-time count check: the extent is
            // runtime). Any other dynamic layout is diagnosed, never silently
            // misfilled.
            // A member counts when it is itself a dynamic array or holds one
            // deeper: hasDynamicMember only sees dynamics nested inside its
            // argument, never a dynamic array passed directly.
            std::vector<unsigned> dynTops;
            for (unsigned i = 0; i < item.ty.members.size(); ++i) {
              const Type& mt = item.ty.members[i]->ty;
              if ((mt.isArray() && mt.isDynamic()) || hasDynamicMember(mt))
                dynTops.push_back(i);
            }
            const unsigned last = (unsigned)item.ty.members.size() - 1;
            const Type& tail = item.ty.members[last]->ty;
            if (dynTops.size() != 1 || dynTops[0] != last || !tail.isArray() ||
                tail.elementType().isStruct() || tail.elementType().isChar()) {
              d_.error(item.loc,
                       "INITIAL on a structure with a non-trailing or nested dynamic member is "
                       "not implemented in this stage",
                       "(26)");
            } else {
              std::vector<Expr*> raw;
              flattenInitItems(item.initItems, item.loc, raw);
              long long statics = 0;
              for (unsigned i = 0; i < last; ++i)
                statics += structureLeafCount(item.ty.members[i]->ty);
              if ((long long)raw.size() < statics)
                d_.error(item.loc,
                         "INITIAL supplies " + std::to_string(raw.size()) +
                             " value(s) for a structure needing " + std::to_string(statics) +
                             " static value(s) first",
                         "(26)");
              else {
                std::vector<Expr*> folded;
                size_t foldIdx = 0;
                for (unsigned i = 0; i < last; ++i)
                  foldStructInit(item.ty.members[i]->ty, raw, foldIdx, item.loc, folded);
                const Type& el = tail.elementType();
                while (idx < (int)raw.size())
                  if (Expr* f = foldInitialConstant(raw[idx++], el, item.loc))
                    folded.push_back(f);
                item.sym->initElems = std::move(folded);
                // STATIC INITIAL requires constant expressions (rules (23),(26)).
                if (item.sym->isStatic)
                  checkStaticConstants(item.sym->initElems);
              }
            }
          } else {
            // Per-member INITIAL (rule (26)): each member's own itemlist (or
            // scalar init) fills its own leaves in member order; a member
            // without one contributes no values. A structure-level itemlist
            // combined with member INITIALs stays diagnosed (single source).
            std::vector<Expr*> raw;
            if (!item.initItems.empty() || item.init || item.initCall || item.valueInit) {
              if (structHasMemberInit(items, children, idx))
                d_.error(item.loc,
                         "INITIAL on a structure combined with a member INITIAL is not "
                         "implemented in this stage",
                         "(26)");
              else if (!item.initItems.empty())
                flattenInitItems(item.initItems, item.loc, raw);
              else if (item.init)
                raw.push_back(item.init.get());
              else if (item.valueInit)
                raw.push_back(item.valueInit.get());
              else
                typeExpr(item.initCall.get(), sc, p); // diagnosed below like scalars
            } else {
              // Walk the declaration subtree in member order, expanding each
              // member's own INITIAL (recursing into nested structures). A
              // member without one contributes its zero-fill slot: the raw
              // list always covers every scalar leaf, so per-member INITIAL
              // never shifts its siblings (invariant 2).
              std::function<void(const Type&)> gatherEmpty = [&](const Type& mt) {
                if (mt.isStruct()) {
                  for (const auto& m : mt.members)
                    gatherEmpty(m->ty);
                  return;
                }
                if (mt.isArray()) {
                  long long cnt = elementCount(mt);
                  const Type& el = mt.elementType();
                  for (long long k = 0; k < cnt; ++k) {
                    if (el.isStruct())
                      gatherEmpty(el);
                    else
                      raw.push_back(nullptr); // zero-fill slot
                  }
                  return;
                }
                raw.push_back(nullptr); // zero-fill slot
              };
              std::function<void(int)> gather = [&](int c) {
                const DeclItem* mi = items[c];
                if (!children[c].empty()) {
                  for (int g : children[c])
                    gather(g);
                  return;
                }
                // The member's own type comes from the built parent type
                // (dimensions live there, not on the raw DeclItem).
                const Type* mt = nullptr;
                for (const auto& m : item.ty.members)
                  if (m->name == mi->name) {
                    mt = &m->ty;
                    break;
                  }
                if (!mi->initItems.empty()) {
                  std::vector<Expr*> sub;
                  flattenInitItems(mi->initItems, mi->loc, sub);
                  // A member array INITIAL fills its own elements (rule (26)):
                  // pad short lists with zero-fill slots so the member always
                  // contributes its full element count.
                  long long need = mt && mt->isArray() ? elementCount(*mt) : 1;
                  for (Expr* se : sub)
                    raw.push_back(se);
                  for (long long k = (long long)sub.size(); k < need; ++k)
                    raw.push_back(nullptr); // zero-fill slot
                } else if (mi->init) {
                  raw.push_back(mi->init.get());
                } else if (mi->valueInit) {
                  raw.push_back(mi->valueInit.get());
                } else if (mt) {
                  gatherEmpty(*mt);
                }
              };
              for (int c : children[idx])
                gather(c);
            }
            long long leaves = structureLeafCount(item.ty);
            if ((long long)raw.size() != leaves)
              d_.error(item.loc,
                       "INITIAL supplies " + std::to_string(raw.size()) +
                           " value(s) for a structure of " + std::to_string(leaves) + " member(s)",
                       "(26)");
            else {
              std::vector<Expr*> folded;
              size_t foldIdx = 0;
              foldStructInit(item.ty, raw, foldIdx, item.loc, folded);
              item.sym->initElems = std::move(folded);
              // STATIC INITIAL requires constant expressions (rules (23),(26)).
              if (item.sym->isStatic)
                checkStaticConstants(item.sym->initElems);
            }
          }
        }
        // Record AUTOMATIC variables so codegen allocates them (STATIC ones
        // become LLVM globals via emitGlobals). This must cover variables of
        // BEGIN blocks too, hence the Proc* here. A DEFINED or BASED variable
        // has no storage of its own, so it is never allocated; neither is a
        // CONTROLLED variable, whose generations live on the runtime stack.
        // A BASED item is excluded by its syntactic attribute: its base
        // resolves after all DECLAREs are collected (deferred, rule 25).
        if (item.sym->kind == Symbol::Var && !item.sym->isStatic && !item.sym->definedBase &&
            item.basedBase.empty() && !item.sym->isBased() && !item.sym->fileAttr &&
            !item.sym->controlled)
          p->localSyms.push_back(item.sym);
        // Handle scalar INITIAL from initItems (e.g., parenthesized values like ('1010'B)).
        // Only for scalars; arrays/structures use initItems differently.
        Expr* initExpr = item.init.get();
        if (!initExpr && !item.initItems.empty() && !item.ty.isArray() && !item.ty.isStruct()) {
          std::vector<Expr*> elems;
          expandInitItems(item.initItems, item.ty, item.loc, elems);
          if (!elems.empty())
            initExpr = elems[0];
        }
        if (initExpr) {
          // M0 accepts a literal (optionally signed) as INITIAL value.
          if (Expr* folded = foldInitialConstant(initExpr, item.ty, item.loc)) {
            // Rule (26)/(31): the value of an INITIAL is an initial-constant,
            // so it must name a constant. A value that is still not a constant
            // after folding is a reference to another variable, which rule
            // (26) does not allow. A STATIC INITIAL is diagnosed by
            // checkStaticConstants below with its own message.
            if (!item.sym->isStatic && !isInitialConstant(folded))
              d_.error(initExpr->loc, "INITIAL requires a constant expression", "(26)");
            item.sym->initExpr = folded; // consumed by code generation
            // STATIC INITIAL requires constant expressions (rules (23),(26)).
            if (item.sym->isStatic)
              checkStaticConstants(folded);
          }
        }
        if (item.initCall) {
          // INITIAL(CALL f(...)) (rule 27): not allowed on STATIC variables.
          if (item.sawStatic) {
            d_.error(item.loc, "INITIAL CALL not allowed on STATIC variable", "(27)");
          } else {
            // INITIAL(CALL f(...)) (rule 27): type-check the call — this resolves
            // the function, its arguments, and its return type. Store the call on
            // the symbol only when it returns a value; a non-function (void) call
            // was already diagnosed in typeExpr.
            typeExpr(item.initCall.get(), sc, p);
            if (!item.initCall->ty.isVoid())
              item.sym->initCall = item.initCall.get(); // consumed by codegen
          }
        }
        if (item.valueInit) {
          // VALUE(const) (extension, ADR-108): a scalar named constant. It
          // keeps AUTOMATIC storage initialized once from the folded
          // constant; every write position is diagnosed via checkValueTarget.
          if (item.sym->fileAttr)
            d_.error(item.loc,
                     "VALUE on a FILE variable is not implemented in this stage (ADR-108)", "");
          else if (!item.definedBase.empty() || !item.basedBase.empty() || item.basedNoPtr)
            d_.error(item.loc,
                     "VALUE on a DEFINED/BASED variable is not implemented in this stage "
                     "(ADR-108)",
                     "");
          else if (item.ty.isArray() || item.ty.isStruct() || item.ty.isPointer() ||
                   item.ty.isComplex())
            d_.error(item.loc,
                     "VALUE on arrays, structures, pointers, and complex data is not implemented "
                     "in this stage (ADR-108)",
                     "");
          // VALUE on an explicitly STATIC variable (rule 23): a VALUE name
          // rides the same constant-initializer rule; an EXTERNAL variable
          // without STATIC keeps its own (pre-existing) homogeneous path.
          else if (item.sawStatic)
            d_.error(item.loc, "VALUE not allowed on STATIC variable", "(23)");
          else {
            if (Expr* folded = foldInitialConstant(item.valueInit.get(), item.ty, item.loc))
              item.sym->initExpr = folded; // consumed by code generation
            item.sym->isValue = true;
          }
        }
      }
      continue;
    }
    if (s->kind == Stmt::Begin) {
      // A BEGIN block (rule (68)) opens a child scope: names declared inside
      // shadow outer ones and do not leak out.
      auto child = std::make_unique<Scope>();
      child->parent = sc;
      Scope* raw = child.get();
      raw->procScope = sc->procScope ? sc->procScope : sc;
      scopes_.push_back(std::move(child));
      beginScopes_[s.get()] = raw;
      collectDecls(s->body, raw, p, isStatic);
      continue;
    }
    if (s->kind == Stmt::On && s->unit) {
      // A BEGIN unit is a block of its own (rule (91)): its declarations are
      // locals of that block, scoped inside the unit and captured by address
      // like any automatic of the establishing frame.
      if (s->unit->kind == Stmt::Begin) {
        auto child = std::make_unique<Scope>();
        child->parent = sc;
        Scope* raw = child.get();
        raw->procScope = sc->procScope ? sc->procScope : sc;
        scopes_.push_back(std::move(child));
        beginScopes_[s->unit.get()] = raw;
        collectDecls(s->unit->body, raw, p, isStatic);
      }
      // A bare DECLARE/DEFINE unit is diagnosed by checkOnUnit, never
      // registered into the enclosing scope.
      continue;
    }
    // Declarations in DO/IF bodies contribute to the enclosing scope.
    if (!s->body.empty())
      collectDecls(s->body, sc, p, isStatic);
    // THEN/ELSE branches also need BEGIN scope creation (rule (68)) and
    // the bare-DECLARE diagnostic (rule (74)).
    if (s->thenS) {
      if (s->thenS->kind == Stmt::Begin) {
        auto child = std::make_unique<Scope>();
        child->parent = sc;
        Scope* raw = child.get();
        raw->procScope = sc->procScope ? sc->procScope : sc;
        scopes_.push_back(std::move(child));
        beginScopes_[s->thenS.get()] = raw;
        collectDecls(s->thenS->body, raw, p, isStatic);
      } else if (s->thenS->kind == Stmt::Declare || s->thenS->kind == Stmt::DefineAlias ||
                 s->thenS->kind == Stmt::DefineConstant) {
        d_.error(s->thenS->loc, "DECLARE/DEFINE cannot be the body of an IF statement", "(74)");
      }
    }
    if (s->elseS) {
      if (s->elseS->kind == Stmt::Begin) {
        auto child = std::make_unique<Scope>();
        child->parent = sc;
        Scope* raw = child.get();
        raw->procScope = sc->procScope ? sc->procScope : sc;
        scopes_.push_back(std::move(child));
        beginScopes_[s->elseS.get()] = raw;
        collectDecls(s->elseS->body, raw, p, isStatic);
      } else if (s->elseS->kind == Stmt::Declare || s->elseS->kind == Stmt::DefineAlias ||
                 s->elseS->kind == Stmt::DefineConstant) {
        d_.error(s->elseS->loc, "DECLARE/DEFINE cannot be the body of an IF statement", "(74)");
      }
    }
  }
}

// Gather the labels (rule (64)) defined anywhere in this procedure so that a
// GO TO target (rule (77)) can be resolved. M1 treats every label of the
// procedure body as visible; non-local GO TO to an enclosing procedure is M5.
// `chain` is the stack of enclosing BEGIN blocks, recorded per label so a GO TO
// into an inactive block can be rejected (Y33 block activation).
void Sema::collectLabels(Stmt* s, std::vector<const Stmt*>& chain) {
  if (!s)
    return;
  for (const std::string& l : s->labels) {
    procLabels_.insert(l);
    labelBeginChains_[l] = chain;
  }
  bool isBegin = s->kind == Stmt::Begin;
  if (isBegin)
    chain.push_back(s);
  if (s->thenS)
    collectLabels(s->thenS.get(), chain);
  if (s->elseS)
    collectLabels(s->elseS.get(), chain);
  for (auto& b : s->body)
    collectLabels(b.get(), chain);
  if (isBegin)
    chain.pop_back();
}

// FORMAT statements (rule (44)) collected per procedure: every label on a
// FORMAT statement names its list for R(label) splicing (rule (55)).
void Sema::collectFormats(const std::vector<StmtP>& body) {
  for (auto& sp : body)
    collectFormatsFromStmt(sp.get());
}

// SELECT desugars to a nested IF/ELSE chain (ADR-104); walk that tail
// iteratively so FORMAT collection does not consume the compiler stack.
void Sema::collectFormatsFromStmt(Stmt* s) {
  while (s) {
    if (s->kind == Stmt::Format) {
      for (const std::string& l : s->labels) {
        if (formatMap_.count(l))
          d_.error(s->loc, "duplicate FORMAT label '" + l + "'", "(44)");
        else
          formatMap_[l] = s;
      }
    }
    if (s->thenS)
      collectFormatsFromStmt(s->thenS.get());
    for (auto& b : s->body)
      collectFormatsFromStmt(b.get());
    s = s->elseS.get();
  }
}

// True when a declaration subtree carries a per-member INITIAL (rule (26)):
// any descendant with its own init/initItems/initCall/valueInit.
static bool structHasMemberInit(const std::vector<DeclItem*>& items,
                                const std::vector<std::vector<int>>& children, int idx) {
  for (int c : children[idx]) {
    const DeclItem* it = items[c];
    if (it->init || it->initCall || it->valueInit || !it->initItems.empty())
      return true;
    if (structHasMemberInit(items, children, c))
      return true;
  }
  return false;
}

bool Sema::checkAssignable(const Type& dst, const Type& src, SourceLoc loc, const char* what) {
  if (dst.ordinal || src.ordinal) {
    if (!(dst.ordinal && src.ordinal && dst.ordinalName == src.ordinalName)) {
      d_.error(loc, std::string(what) + ": assignment requires the same ORDINAL type", "(86)");
      return false;
    }
    return true;
  }
  if (dst.handleId || src.handleId) {
    if (dst.handleId && dst.handleId == src.handleId)
      return true;
    d_.error(loc, std::string(what) + ": HANDLE assignment requires matching handle types", "(15)");
    return false;
  }
  if (dst.isStruct() || src.isStruct()) {
    if (dst.isStruct() && src.isStruct() && (dst.strongId || src.strongId) &&
        dst.strongId != src.strongId) {
      d_.error(loc, std::string(what) + ": strong structure types do not match", "(127)");
      return false;
    }
    // Whole-structure assignment (rule 127): a copy between two structures of
    // identical shape (same members, recursively). Anything else — a shape
    // mismatch, or mixing a structure with a non-structure — is diagnosed.
    if (dst.isStruct() && src.isStruct() && dst == src) {
      // A struct with a dynamic-array member holds a pointer to a runtime
      // buffer: plain assignment deep-copies each buffer (rule (13),
      // ADR-091). Function results (RETURN value) also deep-copy (rule 13).
      // By-value arguments (C ABI) are still diagnosed since they would be
      // silently pointer-copied without deep-copy support.
      if (hasDynamicMember(dst) && std::string(what) != "assignment" &&
          std::string(what) != "RETURN value")
        d_.error(loc,
                 std::string(what) +
                     ": a whole-structure value with a dynamic member is not implemented here",
                 "(13)");
      return true;
    }
    if (dst.isStruct() && src.isStruct())
      d_.error(loc,
               std::string(what) +
                   ": whole-structure assignment requires identical structure shapes",
               "(127)");
    else
      d_.error(loc,
               std::string(what) +
                   ": a whole structure cannot be mixed with a non-structure in this position",
               "(127)");
    return false;
  }
  if (dst.isNumeric() && (src.isNumeric() || src.isBit()))
    return true;
  // TASK/EVENT assignment (rules (15),(79),(82), QR2.8): same-type copies
  // (e.g. passing a TASK/EVENT by reference) are plain handle copies.
  if (dst.isTask() && src.isTask())
    return true;
  if (dst.isEvent() && src.isEvent())
    return true;
  if (dst.isLabel() && src.isLabel())
    return true;
  // Locator assignment (rules (15),(22)): copy the address; a POINTER/OFFSET
  // target takes a POINTER/OFFSET source (NULL, ADDR, another locator). The
  // two locator kinds are interchangeable at run time (both are opaque
  // addresses); sema keeps them distinct enough to check the AREA options.
  if (dst.isLocator() && src.isLocator())
    return true;
  // ENTRY value assignment (IBM extension, ADR-171): a procedure name, an
  // external entry, or another entry variable may be stored into an entry
  // variable. Signature compatibility is the programmer's contract here.
  if (dst.isEntry() && src.isEntry())
    return true;
  if (dst.isBit() && (src.isBit() || src.isNumeric()))
    return true;
  // PICTURE (rules (19),(146)-(148), ADR-290): a numeric source is formatted
  // through the picture; a character source is only a straight copy when it
  // is the very same picture. A plain character string is never silently
  // reinterpreted as a number.
  if (dst.isChar() && !dst.picture.empty()) {
    if (src.isNumeric())
      return true;
    if (src.isChar() && src.picture == dst.picture)
      return true;
    d_.error(loc,
             std::string(what) + ": assignment from " + src.desc() + " to " + dst.desc() +
                 " is not implemented in this stage; write a numeric value or the same PICTURE",
             "(86)");
    return false;
  }
  if (dst.isChar() && src.isChar())
    return true;
  // Complex conversions (QR2.2/CM5): complex <-> complex passes through; a real
  // (numeric) value converts to complex with a zero imaginary part, and a
  // complex value converts to a real by taking the real part.
  if (dst.isComplex() || src.isComplex()) {
    if (dst.isComplex() && (src.isComplex() || src.isNumeric()))
      return true;
    if (dst.isNumeric() && src.isComplex())
      return true;
  }
  d_.error(loc,
           std::string(what) + ": conversion from " + src.desc() + " to " + dst.desc() +
               " is not implemented in this stage",
           "(86)");
  return false;
}

void Sema::checkStarLaterAxes(const Type& pty, const Type& aty, SourceLoc loc) {
  if (!pty.isArray() || pty.dims.size() < 2 || !pty.dims[0].adj)
    return;
  if (!aty.isArray() || aty.dims.size() != pty.dims.size()) {
    d_.error(loc, "an argument to a multi-axis '*' parameter must be an array of the same rank",
             "(13)");
    return;
  }
  for (size_t k = 1; k < pty.dims.size(); ++k) {
    const Dim& pd = pty.dims[k];
    const Dim& ad = aty.dims[k];
    // Later axes must have the same lower bound and extent.
    // They may be dynamic (dyn/lbDyn) as long as the actual matches the parameter's
    // dynamic bounds at runtime. The callee will reconstruct live bounds from hidden args.
    if (ad.lb != pd.lb) {
      d_.error(loc, "an argument to a multi-axis '*' parameter must match its lower bounds on later axes",
               "(13)");
      return;
    }
    // If the parameter's axis is not adjustable, the actual's extent must match exactly.
    if (!pd.adj && !pd.dyn && !pd.lbDyn) {
      if (ad.ub != pd.ub) {
        d_.error(loc, "an argument to a multi-axis '*' parameter must match its fixed later axes",
                 "(13)");
        return;
      }
    }
    // If the parameter's axis IS adjustable/dynamic, the actual can have dynamic bounds too.
    // The hidden extent args will carry the live bounds at call time.
  }
}

const Type* Sema::structLeafType(Expr* e) {
  if (e->kind != Expr::VarRef || !e->sym || e->sym->kind == Symbol::ProcName)
    return nullptr;
  if (!e->ty.isStruct())
    return nullptr;
  return &e->ty;
}

void Sema::checkByNameMatch(const Type& dst, const Type& src, SourceLoc loc) {
  // BY NAME (rule 86): walk the target structure's members; a member is copied
  // from the same-named member of the source when both are present. Nested
  // structures recurse by name, so the two layouts need not match. An arrayed
  // structure matches element-wise, so both sides must have the same extents.
  if (dst.isArray() || src.isArray()) {
    if (!dst.isArray() || !src.isArray() || dst.dims != src.dims) {
      d_.error(loc, "BY NAME assignment between arrayed structures needs matching extents", "(86)");
      return;
    }
  }
  for (const auto& dm : dst.members) {
    const Member* sm = nullptr;
    for (const auto& m : src.members)
      if (m->name == dm->name) {
        sm = m.get();
        break;
      }
    if (!sm)
      continue; // name absent from the source: skipped, not an error
    if (dm->ty.isStruct() && sm->ty.isStruct()) {
      checkByNameMatch(dm->ty, sm->ty, loc);
    } else if (dm->ty.isStruct() || sm->ty.isStruct()) {
      d_.error(loc,
               "BY NAME assignment mixes a structure with a non-structure member '" + dm->name +
                   "'",
               "(86)");
    } else if (dm->ty.isArray() || sm->ty.isArray()) {
      if (!(dm->ty == sm->ty))
        d_.error(loc,
                 "BY NAME array member '" + dm->name + "' must have the same type on both sides",
                 "(86)");
    } else {
      checkAssignable(dm->ty, sm->ty, loc, "BY NAME assignment");
    }
  }
}

Expr* Sema::foldInitialConstant(Expr* e, const Type& ty, SourceLoc loc) {
  Expr* lit = e;
  if (lit && lit->kind != Expr::IntLit && lit->kind != Expr::DecLit && lit->kind != Expr::FltLit &&
      lit->kind != Expr::CharLit && lit->kind != Expr::BitLit) {
    // Not a bare literal: a constant *expression* folds to one (ADR-240).
    // The value keeps the scale its operands imply; codegen rescales it to the
    // declared type's scale, which is the type-directed step. A leading
    // unary sign folds with the expression, so it needs no separate case.
    ConstNum num;
    // A constant expression folds to a decimal literal at its own scale; the
    // codegen initializer then rescales it to the declared FIXED type.
    if (!constNumOf(lit, num) ||
        !foldConstExpr(lit, ty.k == TK::FixedBin ? Type::fixedDec(num.prec, num.scale) : ty,
                       ty.k == TK::FixedBin ? num.scale : ty.scale)) {
      // Not a constant expression - keep original for runtime evaluation.
      // Type checking will be done in codegen.
      return e;
    }
  }
  if (!lit)
    return e;
  // A FIXED target carries a scale, so an integer/decimal literal must be
  // rescaled to it: the constant is expressed with the declared scale and
  // codegen applies the declared scale (ADR-240). Scale > precision rounds to
  // the declared digit count (Y33-6003-0 §4.5).
  if ((lit->kind == Expr::IntLit || lit->kind == Expr::DecLit) && ty.isFixed()) {
    if (ty.k == TK::FixedDec) {
      ConstNum num;
      if (constNumOf(lit, num) && !foldConstExpr(lit, ty, ty.scale)) {
        d_.error(loc, "INITIAL value cannot be folded to target type", "(26)");
        return nullptr;
      }
      if (lit->kind == Expr::IntLit)
        lit->kind = Expr::DecLit;
      lit->decScale = ty.scale;
      lit->ty = Type::fixedDec(lit->decPrec, ty.scale);
      lit->folded = true;
    } else if (ty.k == TK::FixedBin) {
      // The codegen initializer converts the decimal literal with
      // binLitRescaled (value * 2^q, fraction divided by 10^scale).
      lit->ty = Type::fixedBin(ty.prec, ty.scale);
      lit->folded = true;
    }
  }
  bool strInit = lit->kind == Expr::CharLit;
  if (ty.isChar() != strInit) {
    d_.error(loc, "INITIAL value is not compatible with " + ty.desc(), "(26)");
    return nullptr;
  }
  return lit;
}

// True when the expression names a compile-time constant: a literal, a
// constant expression already folded to one (ADR-240), or a named constant
// (a VALUE constant, rule (23)). Rule (31) makes an identifier naming a
// named constant an initial-constant, so such a name is accepted where an
// INITIAL value is required.
bool Sema::isInitialConstant(const Expr* e) const {
  if (!e)
    return false;
  switch (e->kind) {
  case Expr::IntLit:
  case Expr::DecLit:
  case Expr::FltLit:
  case Expr::CharLit:
  case Expr::BitLit:
    return true;
  case Expr::VarRef:
    // A named constant (VALUE constant, rule (23)) is an initial-constant.
    return e->sym && e->sym->isValue;
  default:
    return false;
  }
}

// Check if an expression is a constant literal (for STATIC INITIAL validation).
// Returns true for IntLit, FltLit, DecLit, CharLit, BitLit, and unary minus/not on constants.
bool Sema::isConstantExpr(Expr* e) const {
  if (!e)
    return false;
  switch (e->kind) {
  case Expr::IntLit:
  case Expr::FltLit:
  case Expr::DecLit:
  case Expr::CharLit:
  case Expr::BitLit:
    return true;
  case Expr::Unary:
    // Allow unary minus/not on a constant literal
    if (e->op == Tok::Minus || e->op == Tok::Not)
      return isConstantExpr(e->a.get());
    return false;
  default:
    return false;
  }
}

// STATIC INITIAL (rules (23),(26)): program-lifetime storage is initialized at
// program start, so every expanded element must be a compile-time constant.
void Sema::checkStaticConstants(const std::vector<Expr*>& elems) const {
  for (Expr* e : elems)
    if (!isConstantExpr(e))
      d_.error(e->loc, "STATIC INITIAL requires constant expressions", "(23),(26)");
}

void Sema::checkStaticConstants(Expr* e) const {
  if (!isConstantExpr(e))
    d_.error(e->loc, "STATIC INITIAL requires constant expressions", "(23),(26)");
}

void Sema::expandInitItems(const std::vector<InitItem>& items, const Type& elemTy, SourceLoc loc,
                           std::vector<Expr*>& out, long long maxElems) {
  for (const InitItem& it : items) {
    switch (it.kind) {
    case InitItem::Value:
      if (Expr* f = foldInitialConstant(it.value.get(), elemTy, loc))
        out.push_back(f);
      break;
    case InitItem::Repeat:
      if (out.empty())
        d_.error(loc, "'*' in INITIAL has no preceding value to repeat", "(29)");
      else
        out.push_back(out.back()); // repeat the last folded value
      break;
    case InitItem::Group:
      expandInitItems(it.items, elemTy, loc, out, maxElems);
      break;
    case InitItem::Iter: {
      size_t before = out.size();
      expandInitItems(it.items, elemTy, loc, out, maxElems);
      size_t after = out.size();
      long long factor = it.factor;
      if (factor < 0)
        factor = 0;
      long long limit = maxElems >= 0 ? maxElems : kMaxInitElems;
      if (factor > limit) {
        d_.error(loc, "an INITIAL repetition factor exceeds the number of elements", "(29)");
        break;
      }
      for (long long k = 1; k < factor; ++k) {
        for (size_t i = before; i < after; ++i) {
          if (maxElems >= 0 && (long long)out.size() >= maxElems)
            break;
          out.push_back(out[i]);
        }
        if (maxElems >= 0 && (long long)out.size() >= maxElems)
          break;
      }
      break;
    }
    }
  }
}

long long Sema::elementCount(const Type& ty) {
  long long n = 1;
  for (const auto& d : ty.dims)
    n *= (long long)d.ub - (long long)d.lb + 1; // the span is computed in 64 bits
  return n;
}

// Rule (91): an ON-unit compiles to a handler function without the
// establishing frame. A top-level unit may still touch establishing-frame
// automatics: sema collects the capturable ones (whole plain-scalar automatic
// variables of the establishing procedure) onto the ON statement, so codegen
// captures their addresses at establishment and threads them through the
// handler's capture context. Anything else needing the frame — subscripts,
// qualified or locator-based references, parameters, BASED/DEFINED storage,
// FILE variables, or any automatic reached from a nested unit (which runs
// inside a handler with no frame) — stays diagnosed, as do RETURN with a
// value, DECLARE and ENTRY.
// A nested ON is allowed: it establishes a handler when the outer unit runs.
void Sema::checkOnUnit(Stmt* on, Proc* p) {
  Stmt* u = on ? on->unit.get() : nullptr;
  if (!u)
    return;
  bool nested = inUnit_ > 1;
  std::vector<Symbol*> caps;
  auto noteCap = [&](Symbol* sym, bool whole, SourceLoc loc) {
    // A static symbol is a module global: it needs no capture and is visible
    // from the frameless handler (rule 91). A DEFINED item keeps the old
    // path: its base may still be an automatic of the establishing frame.
    if (sym->kind == Symbol::Var && sym->isStatic && !sym->definedBase)
      return;
    // A whole reference to an automatic of the establishing frame: the
    // capture stores the address the reference would use (ADR-253/299).
    const bool plainOwn = sym->kind == Symbol::Var && !sym->isStatic && !sym->isBased() &&
                          !sym->definedBase && !sym->fileAttr && sym->owner == p;
    // A subscript or a member reference needs a base address the frame owns
    // and that cannot move: fixed-size own storage only (ADR-321).
    const bool ownFixed = plainOwn && !sym->controlled && !sym->ty.isArea() && !sym->ty.isDynamic();
    if (!nested && plainOwn && whole) {
      if (std::find(caps.begin(), caps.end(), sym) == caps.end())
        caps.push_back(sym);
      return;
    }
    if (!nested && ownFixed && (sym->ty.isArray() || sym->ty.isStruct())) {
      if (std::find(caps.begin(), caps.end(), sym) == caps.end())
        caps.push_back(sym);
      return;
    }
    d_.error(loc, "an ON-unit reaching an automatic variable is not implemented in this stage",
             "(91)");
  };
  std::function<void(Expr*)> checkExpr = [&](Expr* e) {
    if (!e)
      return;
    if ((e->kind == Expr::VarRef || e->kind == Expr::Subscript) && e->sym &&
        e->sym->kind != Symbol::ProcName && e->sym->owner && !e->locPtr &&
        !e->sym->isBased()) {
      noteCap(e->sym, e->kind == Expr::VarRef && e->path.empty(), e->loc);
    }
    // A locator may itself be a general reference (rule 124):
    // its automatics reach the establishing frame too.
    if (e->locPtr)
      checkExpr(e->locPtr.get());
    if (e->a)
      checkExpr(e->a.get());
    if (e->b)
      checkExpr(e->b.get());
    for (auto& a : e->args)
      checkExpr(a.get());
  };
  std::function<void(Stmt*)> check = [&](Stmt* s) {
    if (!s)
      return;
    // Rule (65) prefixes name storage in the establishing frame; the frameless
    // handler has no capture for that array in this stage.
    if (!s->labelElems.empty())
      d_.error(s->loc, "a label-array prefix inside an ON-unit is not implemented in this stage",
               "(91)");
    switch (s->kind) {
    case Stmt::On:
      // A nested ON establishes a new handler when the outer unit runs
      // (rule 91). Its own unit was already type-checked and validated
      // by checkStmt, so skip it here to avoid duplicate diagnostics.
      return;
    case Stmt::Return:
      // Rule (81) type-checking happens in checkStmt; an ON-unit may bare
      // RETURN (ends the unit, resumes after SIGNAL) or RETURN(value)
      // (returns from the establishing procedure). No extra restriction here.
      break;
    case Stmt::Leave:
    case Stmt::Iterate: {
      // LEAVE/ITERATE as an ON-unit (rule 91): escape from the handler back
      // to the establishing frame's labeled iterative DO-group's exit block.
      // IRGen emits the handler escape via the label-based dispatch (ADR-105),
      // keyed by label; an unlabeled target has no key and cannot be served.
      const char* what = s->kind == Stmt::Leave ? "LEAVE" : "ITERATE";
      if (s->name.empty()) {
        d_.error(s->loc, std::string(what) + " inside an ON-unit must name a "
                        "loop target (ADR-105)", "(91)");
        break;
      }
      bool found = false;
      for (auto it = loopStack_.rbegin(); it != loopStack_.rend(); ++it)
        if (std::find(it->begin(), it->end(), s->name) != it->end()) {
          found = true;
          break;
        }
      if (!found)
        d_.error(s->loc, "no enclosing iterative DO-group named '" + s->name +
                            "' (ADR-105)", "(91)");
      break;
    }
    case Stmt::Declare:
      // Declarations in a BEGIN unit are block-locals of that block (rule
      // (68)): sema gave it its own scope, and codegen captures the storage
      // by address like any other automatic of the establishing frame. A
      // bare DECLARE as the unit itself is not an unconditional statement.
      if (!u || u->kind != Stmt::Begin)
        d_.error(s->loc, "a DECLARE is only allowed inside a BEGIN ON-unit", "(91)");
      break;
    case Stmt::DefineAlias:
      d_.error(s->loc, "DEFINE ALIAS inside an ON-unit is not implemented in this stage", "(91)");
      break;
    case Stmt::DefineConstant:
      d_.error(s->loc, "DEFINE CONSTANT inside an ON-unit is not implemented in this stage",
               "(91)");
      break;
    case Stmt::Entry:
      d_.error(s->loc, "ENTRY inside an ON-unit is not implemented in this stage", "(91)");
      break;
     case Stmt::Goto:
       // Capture any LABEL variable the indirect GO TO reads (rule 77).
       if (s->gotoTarget)
         checkExpr(s->gotoTarget.get());
       // GO TO target validation happens in checkStmt; an ON-unit may GO TO a
       // label in the same procedure (rule 77). Non-local GO TO to an enclosing
       // procedure remains M4/M5 and is rejected by the label-resolution above.
       break;
    case Stmt::DoIter:
      // The control variable lives in the establishing frame.
      if (s->sym && s->sym->owner)
        d_.error(s->loc,
                 "an ON-unit reaching an automatic variable is not implemented in this stage",
                 "(91)");
      break;
    default:
      break;
    }
    checkExpr(s->target.get());
    for (auto& t : s->extraTargets)
      checkExpr(t.get());
    checkExpr(s->value.get());
    checkExpr(s->cond.get());
    checkExpr(s->from.get());
    for (const auto& v : s->doValues)
      checkExpr(v.get());
    checkExpr(s->to.get());
    checkExpr(s->by.get());
    checkExpr(s->skipCount.get());
    for (auto& it : s->items)
      checkExpr(it.get());
    for (auto& a : s->args)
      checkExpr(a.get());
    for (auto& b : s->allocBase)
      checkExpr(b.get());
    for (auto& b : s->allocSet)
      checkExpr(b.get());
    for (auto& b : s->allocArea)
      checkExpr(b.get());
    for (auto& b : s->freeBase)
      checkExpr(b.get());
    for (auto& b : s->freeArea)
      checkExpr(b.get());
    if (s->thenS)
      check(s->thenS.get());
    if (s->elseS)
      check(s->elseS.get());
    if (s->unit)
      check(s->unit.get());
    for (auto& b : s->body)
      check(b.get());
  };
  check(u);
  on->onCaps = std::move(caps);
}

long long Sema::structureLeafCount(const Type& ty) {
  long long n = 0;
  for (const auto& m : ty.members) {
    if (m->ty.isStruct()) {
      n += structureLeafCount(m->ty);
    } else if (m->ty.isArray()) {
      long long cnt = elementCount(m->ty);
      if (m->ty.elementType().isStruct())
        n += cnt * structureLeafCount(m->ty.elementType());
      else
        n += cnt;
    } else {
      n += 1;
    }
  }
  return n;
}

void Sema::flattenInitItems(const std::vector<InitItem>& items, SourceLoc loc,
                            std::vector<Expr*>& out, long long maxElems) {
  for (const InitItem& it : items) {
    switch (it.kind) {
    case InitItem::Value:
      out.push_back(it.value.get());
      break;
    case InitItem::Repeat:
      if (out.empty())
        d_.error(loc, "'*' in INITIAL has no preceding value to repeat", "(29)");
      else
        out.push_back(out.back()); // repeat the last raw value
      break;
    case InitItem::Group:
      flattenInitItems(it.items, loc, out, maxElems);
      break;
    case InitItem::Iter: {
      std::vector<Expr*> sub;
      flattenInitItems(it.items, loc, sub, maxElems);
      // Bound the factor before expanding it (see expandInitItems).
      long long factor = it.factor;
      if (factor < 0)
        factor = 0;
      long long limit = maxElems >= 0 ? maxElems : kMaxInitElems;
      if (factor > limit) {
        d_.error(loc, "an INITIAL repetition factor exceeds the number of elements", "(29)");
        break;
      }
      for (long long k = 0; k < factor; ++k)
        for (Expr* s : sub)
          out.push_back(s);
      break;
    }
    }
  }
}

void Sema::foldStructInit(const Type& ty, const std::vector<Expr*>& vals, size_t& idx,
                          SourceLoc loc, std::vector<Expr*>& out) {
  for (const auto& m : ty.members) {
    if (m->ty.isStruct()) {
      foldStructInit(m->ty, vals, idx, loc, out);
    } else if (m->ty.isArray()) {
      long long cnt = elementCount(m->ty);
      const Type& el = m->ty.elementType();
      for (long long k = 0; k < cnt; ++k) {
        if (el.isStruct()) {
          foldStructInit(el, vals, idx, loc, out);
        } else if (idx < vals.size()) {
          // A null slot marks a per-member-INIT zero-fill (rule (26)): push
          // it through so irgen's positional walk stays aligned.
          Expr* ve = vals[idx++];
          if (!ve) {
            out.push_back(nullptr);
            continue;
          }
          if (Expr* f = foldInitialConstant(ve, el, loc))
            out.push_back(f);
        }
      }
    } else if (idx < vals.size()) {
      Expr* ve = vals[idx++];
      if (!ve) {
        out.push_back(nullptr);
        continue;
      }
      if (Expr* f = foldInitialConstant(ve, m->ty, loc))
        out.push_back(f);
    }
  }
}

// Rules (94),(99): resolve a condition to its dispatch key (0 = ERROR, the
// negative Stmt::k*CondKey constants are the fixed conditions, else a
// programmer-named condition index + 1).
// FNV-1a 32-bit hash — deterministic per-name so all compilation units agree
// on the integer key for a given condition name (cross-object SIGNAL).
static unsigned fnv1a(const char* s, size_t len) {
  unsigned h = 2166136261u;
  for (size_t i = 0; i < len; ++i) {
    h ^= static_cast<unsigned>(static_cast<unsigned char>(s[i]));
    h *= 16777619u;
  }
  return h;
}

int Sema::resolveCondKey(Stmt* s, Scope* sc) {
  if (s->condName == "ERROR")
    return 0;
  if (s->condName == "SIZE")
    return Stmt::kSizeCondKey;
  if (s->condName == "SUBSCRIPTRANGE")
    return Stmt::kSubscriptrangeCondKey;
  if (s->condName == "ZERODIVIDE")
    return Stmt::kZerodivideCondKey;
  if (s->condName == "CONVERSION")
    return Stmt::kConversionCondKey;
  if (s->condName == "STRINGRANGE")
    return Stmt::kStringrangeCondKey;
  if (s->condName == "FINISH")
    return Stmt::kFinishCondKey;
  if (s->condName == "AREA")
    return Stmt::kAreaCondKey;
  if (s->condName == "UNDERFLOW")
    return Stmt::kUnderflowCondKey;
  if (s->condName == "OVERFLOW")
    return Stmt::kOverflowCondKey;
  if (s->condName == "FIXEDOVERFLOW")
    return Stmt::kFixedoverflowCondKey;
  if (s->condName == "STRINGSIZE" || s->condName == "STRZ")
    return Stmt::kStringSizeCondKey;
  if (s->condName == "STORAGE")
    return Stmt::kStorageCondKey;
  if (s->condName == "CONFORMANCE")
    return Stmt::kConformanceCondKey;
  if (s->condName == "ANYCONDITION")
    return Stmt::kAnyConditionCondKey;
  if (s->condName == "ATTENTION")
    return Stmt::kAttentionCondKey;
  if (s->condName == "RECORD" || s->condName == "KEY" || s->condName == "NAME") {
    int base = s->condName == "RECORD"   ? Stmt::kRecordBaseCondKey
               : s->condName == "KEY"    ? Stmt::kKeyBaseCondKey
                                         : Stmt::kNameBaseCondKey;
    if (s->fileIdent.empty())
      return base;
    Symbol* f = lookup(sc, s->fileIdent);
    if (!f || !f->fileAttr) {
      d_.error(s->loc, "'" + s->fileIdent + "' is not a FILE variable", "(97)");
      return base;
    }
    s->fileSym = f;
    return base - f->fileSlot;
  }
  // Programmer-named conditions: deterministic hash ensures every
  // compilation unit assigns the same key to the same name, enabling
  // cross-object signal dispatch.
  // Diagnose if the name collides with a non-condition entity.
  if (Symbol* sym = lookup(sc, s->condName)) {
    if (sym->isCond && sym->hasCondKey)
      return (int)sym->condKey;
    if (!sym->isCond) {
      if (sym->kind == Symbol::ProcName)
        d_.error(s->loc, "'" + s->condName + "' is a procedure, not a condition name", "(99)");
      else
        d_.error(s->loc, "'" + s->condName + "' is a variable, not a condition name", "(99)");
    }
  }
  /* Mask off the top bit so the +1 cannot wrap to 0 (0 is the ERROR key). */
  return (unsigned int)((fnv1a(s->condName.data(), s->condName.size()) & 0x7FFFFFFFU) + 1);
}

// Rule (97): the conditions the runtime raises against one named file.
static bool isFileCondName(const std::string& n) {
  return n == "ENDFILE" || n == "UNDEFINEDFILE" || n == "ENDPAGE";
}

// Rule (97): ENDFILE, UNDEFINEDFILE, and ENDPAGE are file conditions, so their
// handlers are keyed by the file: base - slot keeps each file's unit separate
// on the shared ON stack.
int Sema::resolveFileCondKey(Stmt* s, Scope* sc) {
  if (s->fileIdent.empty()) {
    d_.error(s->loc, s->condName + " requires a FILE ( f ) reference", "(97)");
    return 0;
  }
  Symbol* f = lookup(sc, s->fileIdent);
  if (!f || f->kind == Symbol::ProcName || !f->fileAttr) {
    d_.error(s->loc, "'" + s->fileIdent + "' is not a FILE variable", "(97)");
    return 0;
  }
  s->fileSym = f;
  int base;
  if (s->condName == "UNDEFINEDFILE")
    base = Stmt::kUndefinedfileBaseCondKey;
  else if (s->condName == "ENDPAGE")
    base = Stmt::kEndpageBaseCondKey;
  else
    base = Stmt::kEndfileBaseCondKey;
  return base - f->fileSlot;
}

// Whole-array expressions (rules 86, 127; QR2.1): storage a DO desugar can
// address — a variable or by-reference parameter with addressable storage.
// DEFINED overlays, BASED storage, and dynamic structure members stay
// diagnosed in this stage. A CONTROLLED dynamic array (rules (13),(89))
// also stays out: its live bound is per-generation in the runtime stack.
bool Sema::wholeArrayStorageOk(Expr* e) {
  Symbol* s = e->sym;
  if (!s)
    return false;
  if (s->kind != Symbol::Var && s->kind != Symbol::Param)
    return false;
  if (s->definedBase)
    return false;
  if (s->isBased())
    return false;
  if (!e->memberPath.empty() && e->ty.isDynamic())
    return false;
  // A CONTROLLED array has per-generation live bounds (an ALLOCATE (n)
  // override changes the extent), so whole-array element-wise ops stay out;
  // element access and LBOUND/HBOUND/DIM read the live generation instead.
  if (s->controlled && s->ty.isArray())
    return false;
  return true;
}

// Pure predicate matching what rewriteWholeArrayRefs would expand: a
// whole-array VarRef outside any Call, or a cross-section value anywhere.
// Served reductions and array-parameter calls keep their whole form.
bool Sema::valueHasWholeArrayRef(Expr* e, bool underCall) {
  if (!e)
    return false;
  if (e->kind == Expr::VarRef && e->ty.isArray())
    return !underCall;
  if (e->kind == Expr::Subscript && e->ty.isArray())
    return true;
  if (e->kind == Expr::Call) {
    // INDEX and SUBSTR map array arguments element by element (z/OS 6.2
    // "Aggregate arguments"); reductions and procedure calls keep aggregates.
    bool elementwise = e->name == "INDEX" || e->name == "SUBSTR";
    for (auto& a : e->args)
      if (valueHasWholeArrayRef(a.get(), elementwise ? false : true))
        return true;
    return false;
  }
  if (e->kind == Expr::Binary)
    return valueHasWholeArrayRef(e->a.get(), underCall) ||
           valueHasWholeArrayRef(e->b.get(), underCall);
  if (e->kind == Expr::Unary)
    return valueHasWholeArrayRef(e->a.get(), underCall);
  if (e->kind == Expr::Subscript) {
    for (auto& a : e->args)
      if (valueHasWholeArrayRef(a.get(), underCall))
        return true;
    return false;
  }
  return false;
}

// Compare logical array shapes without treating runtime-bound placeholders or
// caller-extent provenance as part of the shape.
static bool sameRuntimeShape(const Type& a, const Type& b) {
  if (a.dims.size() != b.dims.size())
    return false;
  for (size_t k = 0; k < a.dims.size(); ++k) {
    const Dim& da = a.dims[k];
    const Dim& db = b.dims[k];
    if (da.dyn != db.dyn || da.lbDyn != db.lbDyn || (!da.dyn && da.ub != db.ub) ||
        (!da.lbDyn && da.lb != db.lb))
      return false;
  }
  return true;
}

// Rewrite whole-array VarRef uses to subscript calls over the index names.
// References under a Call keep their whole form (served reductions and
// array-parameter calls consume whole arrays); a nested cross-section value
// has no element-wise form here and is diagnosed. Returns false after a
// diagnostic.
bool Sema::rewriteWholeArrayRefs(ExprP& e, const std::vector<std::string>& idx, const Type& shape,
                                 bool underCall) {
  if (!e)
    return true;
  if (e->kind == Expr::VarRef && e->ty.isArray()) {
    if (underCall)
      return true;
    // Logical shapes must match so every side can share the target's indices;
    // element types convert on the per-element store, as in scalar assignment.
    if (!sameRuntimeShape(e->ty, shape)) {
      d_.error(e->loc, "whole-array assignment requires identical array shapes in this stage",
               "(86)");
      return false;
    }
    if (!wholeArrayStorageOk(e.get())) {
      d_.error(e->loc,
               "whole-array assignment of DEFINED overlays, BASED storage, or "
               "dynamic members is not implemented in this stage",
               "(86)");
      return false;
    }
    auto sub = std::make_unique<Expr>();
    sub->kind = Expr::Call;
    sub->name = e->name;
    sub->path = e->path;
    sub->loc = e->loc;
    for (const std::string& in : idx) {
      auto a = std::make_unique<Expr>();
      a->kind = Expr::VarRef;
      a->name = in;
      a->loc = e->loc;
      sub->args.push_back(std::move(a));
    }
    e = std::move(sub);
    return true;
  }
  if (e->kind == Expr::Subscript && e->ty.isArray()) {
    // A cross-section A(i, *) (rule 126) inside a whole-array expression: it
    // is a reduced-rank array value, so rewrite it to a full subscript over
    // the loop indices — each '*' axis takes the next index, each fixed axis
    // keeps its original expression. The reduced shape must match the target.
    size_t nStar = 0;
    for (auto& a : e->args)
      if (a->kind == Expr::Star)
        ++nStar;
    if (nStar != idx.size() || !sameRuntimeShape(e->ty, shape)) {
      d_.error(e->loc, "whole-array assignment requires identical array shapes in this stage",
               "(86)");
      return false;
    }
    if (!wholeArrayStorageOk(e.get())) {
      d_.error(e->loc,
               "whole-array assignment of DEFINED overlays, BASED storage, or "
               "dynamic members is not implemented in this stage",
               "(86)");
      return false;
    }
    auto sub = std::make_unique<Expr>();
    sub->kind = Expr::Call;
    sub->name = e->name;
    sub->path = e->path;
    sub->loc = e->loc;
    size_t si = 0;
    for (auto& a : e->args) {
      if (a->kind == Expr::Star) {
        auto v = std::make_unique<Expr>();
        v->kind = Expr::VarRef;
        v->name = idx[si++];
        v->loc = e->loc;
        sub->args.push_back(std::move(v));
      } else {
        sub->args.push_back(std::move(a));
      }
    }
    e = std::move(sub);
    return true;
  }
  if (e->kind == Expr::Call) {
    bool elementwise = e->name == "INDEX" || e->name == "SUBSTR";
    for (auto& a : e->args)
      if (!rewriteWholeArrayRefs(a, idx, shape, elementwise ? false : true))
        return false;
    return true;
  }
  if (e->kind == Expr::Binary)
    return rewriteWholeArrayRefs(e->a, idx, shape, underCall) &&
           rewriteWholeArrayRefs(e->b, idx, shape, underCall);
  if (e->kind == Expr::Unary)
    return rewriteWholeArrayRefs(e->a, idx, shape, underCall);
  if (e->kind == Expr::Subscript) {
    for (auto& a : e->args)
      if (!rewriteWholeArrayRefs(a, idx, shape, underCall))
        return false;
    return true;
  }
  return true;
}

// Expand `T = <array expression>` into explicit DO loops over the target's
// axes (rules 86, 127). The loops carry live bounds, so dynamic extents work
// and a source/target extent mismatch traps through the per-element
// SUBSCRIPTRANGE checks; scalar subexpressions evaluate per iteration, as the
// written loop would. Returns true when rewritten (the caller then checks the
// statement as a DO group), false otherwise: identical static plain shapes
// and scalar broadcasts ride the existing paths, anything unsupported is
// diagnosed here.
bool Sema::expandWholeArrayAssign(Stmt* s, Scope* sc, Proc* p) {
  Expr* t = s->target.get();
  Expr* v = s->value.get();
  // A scalar target for an array-valued source mixes ranks (rule 86).
  // The gate only routes here when the value carries a whole-array
  // reference, so this always diagnoses.
  if (!t->ty.isArray()) {
    d_.error(s->loc, "cannot assign an array value to a scalar variable in this stage", "(86)");
    return false;
  }
  // Identical static plain shapes ride the aggregate-copy path below.
  if (v->kind == Expr::VarRef && v->ty.isArray() && v->ty == t->ty && t->memberPath.empty() &&
      v->memberPath.empty() && !t->ty.isDynamic() && wholeArrayStorageOk(t) &&
      wholeArrayStorageOk(v))
    return false;
  const size_t n = t->ty.dims.size();
  // Dynamic non-first axes are now supported (rule 13) via live LBOUND/HBOUND.
  if (!wholeArrayStorageOk(t)) {
    d_.error(s->loc,
             "whole-array assignment of DEFINED overlays, BASED storage, or dynamic "
             "members is not implemented in this stage",
             "(86)");
    return false;
  }
  // Fresh index per axis, pre-declared so no implicit-declaration warning fires.
  std::vector<std::string> idx(n);
  for (size_t k = 0; k < n; ++k) {
    std::string base = "PLI$WA" + std::to_string(k);
    while (lookup(sc, base))
      base += "X";
    idx[k] = base;
    Symbol* is = declare(sc, base, Type::fixedBin(31, 0), s->loc, Symbol::Var, false);
    is->owner = p;
    p->localSyms.push_back(is);
  }
  // Rewrite the value tree first: every whole reference becomes a subscript
  // over the fresh indices (mismatches diagnosed inside).
  if (!rewriteWholeArrayRefs(s->value, idx, t->ty, false))
    return false;
  // One bound expression per axis: constants for static axes, live
  // LBOUND/HBOUND for a dynamic first axis.
  auto boundExpr = [&](size_t k, bool upper) -> ExprP {
    const Dim& d = t->ty.dims[k];
    if (!d.dyn && !d.lbDyn) {
      auto e = std::make_unique<Expr>();
      e->kind = Expr::IntLit;
      e->ival = upper ? d.ub : d.lb;
      e->loc = s->loc;
      return e;
    }
    auto e = std::make_unique<Expr>();
    e->kind = Expr::Call;
    e->name = upper ? "HBOUND" : "LBOUND";
    e->loc = s->loc;
    auto a = std::make_unique<Expr>();
    a->kind = Expr::VarRef;
    a->name = t->name;
    a->path = t->path;
    a->loc = s->loc;
    e->args.push_back(std::move(a));
    auto ax = std::make_unique<Expr>();
    ax->kind = Expr::IntLit;
    ax->ival = (long long)k + 1;
    ax->loc = s->loc;
    e->args.push_back(std::move(ax));
    return e;
  };
  // The inner assignment assigns one element from the rewritten value.
  auto inner = std::make_unique<Stmt>();
  inner->kind = Stmt::Assign;
  inner->loc = s->loc;
  inner->noSize = s->noSize;
  inner->noSub = s->noSub;
  inner->noZdiv = s->noZdiv;
  inner->noConv = s->noConv;
  inner->noUnder = s->noUnder;
  inner->noOver = s->noOver;
  inner->noFOver = s->noFOver;
  inner->chkSize = s->chkSize;
  inner->chkSub = s->chkSub;
  inner->chkZdiv = s->chkZdiv;
  inner->chkConv = s->chkConv;
  inner->chkUnder = s->chkUnder;
  inner->chkOver = s->chkOver;
  inner->chkFOver = s->chkFOver;
  inner->strRange = s->strRange;
  {
    auto tgt = std::make_unique<Expr>();
    tgt->kind = Expr::Call;
    tgt->name = t->name;
    tgt->path = t->path;
    tgt->loc = t->loc;
    for (const std::string& in : idx) {
      auto a = std::make_unique<Expr>();
      a->kind = Expr::VarRef;
      a->name = in;
      a->loc = t->loc;
      tgt->args.push_back(std::move(a));
    }
    inner->target = std::move(tgt);
  }
  inner->value = std::move(s->value);
  // Nest one DO loop per axis around it, outermost first.
  StmtP body = std::move(inner);
  for (size_t k = n; k-- > 0;) {
    auto loop = std::make_unique<Stmt>();
    loop->kind = Stmt::DoIter;
    loop->loc = s->loc;
    loop->name = idx[k];
    loop->from = boundExpr(k, false);
    loop->to = boundExpr(k, true);
    loop->body.push_back(std::move(body));
    body = std::move(loop);
  }
  // The statement becomes its outermost loop; the caller checks it as one.
  StmtP outer = std::move(body);
  s->kind = Stmt::DoIter;
  s->name = std::move(outer->name);
  s->from = std::move(outer->from);
  s->to = std::move(outer->to);
  s->by = std::move(outer->by);
  s->cond = std::move(outer->cond);
  s->body = std::move(outer->body);
  s->target.reset();
  s->value.reset();
  s->byName = false;
  return true;
}

// Deep-copy an expression tree (fixed cross-section indices fan out to one
// copy per transmitted element).
static ExprP cloneExpr(const Expr* e) {
  if (!e)
    return nullptr;
  auto c = std::make_unique<Expr>();
  c->kind = e->kind;
  c->loc = e->loc;
  c->ty = e->ty;
  c->ival = e->ival;
  c->wideIval = e->wideIval;
  c->fval = e->fval;
  c->decScale = e->decScale;
  c->decPrec = e->decPrec;
  c->sval = e->sval;
  c->name = e->name;
  c->path = e->path;
  c->memberPath = e->memberPath;
  c->sym = e->sym;
  if (e->locPtr)
    c->locPtr = cloneExpr(e->locPtr.get());
  c->op = e->op;
  if (e->a)
    c->a = cloneExpr(e->a.get());
  if (e->b)
    c->b = cloneExpr(e->b.get());
  for (auto& a : e->args)
    c->args.push_back(cloneExpr(a.get()));
  return c;
}

void Sema::checkDoIter(Stmt* s, Scope* sc, Proc* p) {
  Symbol* sym = lookup(sc, s->name);
  if (!sym) {
    sym = implicitDeclare(sc, s->name, s->loc, false);
    sym->owner = p;
    p->localSyms.push_back(sym); // implicit vars are AUTOMATIC storage
  }
  s->sym = sym;
  if (sym->isValue)
    d_.error(s->loc,
             "cannot assign to the VALUE constant '" + sym->name +
                 "' as a DO control variable (ADR-108)",
             "");
  if (!sym->ty.isNumeric() && s->doValues.empty())
    d_.error(s->loc, "DO control variable must be arithmetic, found " + sym->ty.desc(), "(72)");
  // A scaled FIXED control variable would miscompile the loop step and
  // comparison at the scaled representation (invariant 2).
  if (sym->ty.isFixed() && sym->ty.scale != 0)
    d_.error(s->loc, "a scaled FIXED DO control variable is not implemented in this stage", "(16)");
  typeExpr(s->from.get(), sc, p);
  for (auto& v : s->doValues)
    typeExpr(v.get(), sc, p);
  typeExpr(s->to.get(), sc, p);
  typeExpr(s->by.get(), sc, p);
  typeExpr(s->cond.get(), sc, p);
  Stmt* save = curEntry_;
  loopStack_.push_back(s->labels);
  for (auto& b : s->body) {
    if (b && b->kind == Stmt::Entry)
      curEntry_ = b.get();
    checkStmt(b.get(), sc, p);
  }
  loopStack_.pop_back();
  curEntry_ = save;
}

// Expand whole-array and cross-section PUT/GET items into element subscript
// calls in row-major order (rules (104)-(110)). Only static plain-storage
// shapes expand (cross-sections need static star axes); the statement itself
// is retained, so SKIP/PAGE positioning and EDIT format pairing apply to the
// expanded list unchanged. New nodes are typed here. Returns false after a
// diagnostic, in which case the caller skips further item checks.
bool Sema::expandAggregateItems(Stmt* s, Scope* sc, Proc* p, bool isGet) {
  const char* rule = s->edit ? "(108)" : "(110)";
  const char* what = isGet ? "GET" : "PUT";
  std::vector<ExprP> out;
  for (auto& item : s->items) {
    Expr* it = item.get();
    bool whole = it->kind == Expr::VarRef && it->ty.isArray();
    bool cross = it->kind == Expr::Subscript && it->ty.isArray();
    if (!whole && !cross) {
      out.push_back(std::move(item));
      continue;
    }
    Symbol* sym = it->sym;
    if (!sym || sym->kind != Symbol::Var || sym->definedBase || sym->isBased()) {
      d_.error(it->loc,
               std::string(what) + " of a parameter, DEFINED overlay, or BASED array is not "
                                   "implemented in this stage",
               rule);
      return false;
    }
    // The full array type behind the item (through any member path).
    Type full;
    if (it->memberPath.empty()) {
      full = sym->ty;
    } else {
      const Type* cur = &sym->ty;
      for (unsigned f : it->memberPath) {
        if (!cur->isStruct() || f >= cur->members.size()) {
          d_.error(it->loc, std::string(what) + " of this item is not implemented in this stage",
                   rule);
          return false;
        }
        cur = &cur->members[f]->ty;
      }
      full = *cur;
    }
    // Axes to enumerate: every axis for a whole array, the star axes of a
    // cross-section. Enumerated axes must be static; anything else (dynamic
    // extents, dynamic members) stays diagnosed.
    std::vector<size_t> axes;
    if (whole) {
      for (size_t k = 0; k < full.dims.size(); ++k)
        axes.push_back(k);
    } else {
      for (size_t k = 0; k < it->args.size(); ++k)
        if (it->args[k]->kind == Expr::Star)
          axes.push_back(k);
      if (axes.empty()) {
        d_.error(it->loc, "a cross-section needs a '*' axis in this stage", "(126)");
        return false;
      }
    }
    for (size_t k : axes) {
      if (full.dims[k].dyn || full.dims[k].lbDyn) {
        d_.error(it->loc,
                 std::string(what) + " of a dynamic-extent array is not implemented in this stage",
                 rule);
        return false;
      }
    }
    if (isGet)
      checkValueTarget(it); // VALUE arrays cannot receive values (ADR-108)
    // Row-major odometer over the enumerated extents; the fixed axes of a
    // cross-section reuse a clone of the original index per element.
    std::vector<long long> ext;
    for (size_t k : axes)
      ext.push_back((long long)full.dims[k].ub - full.dims[k].lb + 1);
    std::vector<long long> coord(axes.size(), 0);
    bool done = axes.empty();
    while (!done) {
      auto el = std::make_unique<Expr>();
      el->kind = Expr::Call;
      el->name = it->name;
      el->path = it->path;
      el->loc = it->loc;
      for (size_t k = 0; k < full.dims.size(); ++k) {
        auto pos = std::find(axes.begin(), axes.end(), k);
        if (pos != axes.end()) {
          auto idx = std::make_unique<Expr>();
          idx->kind = Expr::IntLit;
          idx->ival = full.dims[k].lb + coord[pos - axes.begin()];
          idx->loc = it->loc;
          el->args.push_back(std::move(idx));
        } else if (cross) {
          el->args.push_back(cloneExpr(it->args[k].get()));
        }
      }
      typeExpr(el.get(), sc, p);
      out.push_back(std::move(el));
      done = true;
      for (size_t j = axes.size(); j-- > 0;) {
        if (++coord[j] < ext[j]) {
          done = false;
          break;
        }
        coord[j] = 0;
      }
    }
  }
  s->items = std::move(out);
  return true;
}

// SELECT desugars to a nested IF/ELSE chain (ADR-104). Walk the ELSE tail
// iteratively so long generated chains do not consume the compiler stack.
void Sema::checkStmt(Stmt* s, Scope* sc, Proc* p) {
  while (s)
    s = checkStmtOne(s, sc, p);
}

Stmt* Sema::checkStmtOne(Stmt* s, Scope* sc, Proc* p) {
  if (!s)
    return nullptr;
  // Rule (65): a statement prefix naming an element of a label array binds the
  // array here; codegen initializes the element with this statement's address.
  for (LabelElem& e : s->labelElems) {
    if (e.sym)
      continue;
    Symbol* sym = lookup(sc, e.name);
    if (!sym || (sym->kind != Symbol::Var && sym->kind != Symbol::Param) || !sym->ty.isArray() ||
        !sym->ty.elementType().isLabel()) {
      d_.error(s->loc, "'" + e.name + "' is not a label array", "(65)");
      continue;
    }
    if (e.subs.size() != sym->ty.dims.size()) {
      d_.error(s->loc,
               "label array '" + e.name + "' has " + std::to_string(sym->ty.dims.size()) +
                   " dimension(s) and takes " + std::to_string(e.subs.size()) + " subscript(s)",
               "(65)");
      continue;
    }
    if (sym->ty.isDynamic() || sym->controlled || sym->isBased()) {
      // The element's address must be fixed when the procedure is entered.
      d_.error(s->loc, "a label-array prefix needs a fixed-extent automatic array in this stage",
               "(65)");
      continue;
    }
    bool inRange = true;
    for (size_t k = 0; k < e.subs.size(); ++k) {
      const Dim& d = sym->ty.dims[k];
      if (e.subs[k] < d.lb || e.subs[k] > d.ub) {
        d_.error(s->loc,
                 "label-array subscript " + std::to_string(e.subs[k]) +
                     " is outside the declared bounds",
                 "(65)");
        inRange = false;
      }
    }
    if (!inRange)
      continue;
    e.sym = sym;
  }
  switch (s->kind) {
  case Stmt::Null:
    break;
  case Stmt::Declare:
    for (auto& item : s->decls)
      if (item.sym && item.sym->ty.isEntry() && item.sym->initExpr)
        typeExpr(item.sym->initExpr, sc, p);
    break; // handled in collectDecls
  case Stmt::DefineAlias:
    break; // handled in collectDecls
  case Stmt::DefineConstant:
  case Stmt::DefineOrdinal:
  case Stmt::DefineStructure:
    break; // handled in collectDecls
  case Stmt::Assign: {
    typeExpr(s->value.get(), sc, p);
    typeExpr(s->target.get(), sc, p);
    // BY NAME assignment (rule 86): S = T BY NAME copies members of S from
    // the same-named members of T. Both sides must be whole structures; members
    // present in only one side are skipped, so the layouts need not match.
    if (s->byName) {
      if (!s->extraTargets.empty()) {
        d_.error(s->loc, "assignment BY NAME requires a single structure target", "(86)");
        break;
      }
      const Type* dst = structLeafType(s->target.get());
      const Type* src = structLeafType(s->value.get());
      if (!dst || !src) {
        if (!dst)
          d_.error(s->target->loc, "assignment BY NAME target must be a structure reference",
                   "(86)");
        if (!src)
          d_.error(s->value->loc,
                   "assignment BY NAME right-hand side must be a structure reference", "(86)");
        break;
      }
      checkByNameMatch(*dst, *src, s->loc);
      break;
    }
    // Multiple assignment (rule 86): evaluate the shared value once, then
    // convert it independently to each target. SUBSTR and whole-structure
    // targets are not served in a multiple-assignment list.
    if (!s->extraTargets.empty()) {
      auto checkOne = [&](Expr* t) {
        typeExpr(t, sc, p);
        if (t->kind != Expr::VarRef && t->kind != Expr::Subscript) {
          d_.error(t->loc,
                   "multiple-assignment target must be a variable or array element in this stage",
                   "(86)");
          return false;
        }
        if (t->kind == Expr::VarRef && t->sym && t->sym->kind == Symbol::ProcName) {
          d_.error(t->loc, "cannot assign to procedure '" + t->name + "'", "(86)");
          return false;
        }
        checkValueTarget(t); // VALUE constants cannot receive values (ADR-108)
        // Array targets and array-valued sources are claimed by the whole-array
        // path below, which checks shapes there; scalar lists check here.
        if (!s->value->ty.isVoid() && !t->ty.isVoid() && !t->ty.isArray() &&
            !s->value->ty.isArray() && !valueHasWholeArrayRef(s->value.get(), false))
          checkAssignable(t->ty, s->value->ty, t->loc, "assignment");
        return true;
      };
      bool ok = checkOne(s->target.get());
      for (auto& t : s->extraTargets)
        ok = checkOne(t.get()) && ok;
      // Whole-array multi-assignment desugars through a temp below. Scalar
      // destinations independently convert the one shared value (rule 86).
      bool anyArrayTarget = s->target->ty.isArray();
      for (auto& t : s->extraTargets)
        anyArrayTarget = anyArrayTarget || t->ty.isArray();
      bool arrayValue = s->value->ty.isArray() || valueHasWholeArrayRef(s->value.get(), false);
      if (!anyArrayTarget && !arrayValue)
        break;
      // An array-valued source into scalar targets mixes ranks (rule 86).
      if (!anyArrayTarget) {
        d_.error(s->loc, "cannot assign an array value to a scalar variable in this stage", "(86)");
        break;
      }
      // Every target must be a plain whole-array variable of one static shape;
      // mixed scalar/array lists, member arrays, and dynamic storage stay
      // diagnosed. The temp below carries the first target's shape.
      bool wholeOk = ok;
      std::vector<Dim> shapeDims = s->target->ty.dims;
      auto checkWhole = [&](Expr* t) {
        if (t->kind != Expr::VarRef || !t->sym || t->sym->kind != Symbol::Var ||
            !t->memberPath.empty() || t->locPtr || !t->ty.isArray()) {
          d_.error(t->loc,
                   "multiple assignment to a whole array needs whole-array variable targets",
                   "(86)");
          wholeOk = false;
          return;
        }
        if (t->ty.isDynamic() || !wholeArrayStorageOk(t)) {
          d_.error(t->loc,
                   "multiple assignment of parameters, DEFINED overlays, BASED storage, or "
                   "dynamic arrays is not implemented in this stage",
                   "(86)");
          wholeOk = false;
          return;
        }
        if (t->ty.isArray() && t->ty.dims != shapeDims) {
          d_.error(t->loc, "multiple assignment to whole arrays requires identical array shapes",
                   "(86)");
          wholeOk = false;
        }
      };
      checkWhole(s->target.get());
      for (auto& t : s->extraTargets)
        checkWhole(t.get());
      if (!wholeOk)
        break;
      // Evaluate the RHS once into a temp, then copy it to every target with
      // plain single whole-array assignments (each rides its own served path:
      // scalar broadcast, identical copy, or element-wise expansion).
      Type tty = arrayValue ? s->target->ty : s->value->ty;
      std::string base = "PLI$MA";
      while (lookup(sc, base))
        base += "X";
      Symbol* ts = declare(sc, base, tty, s->loc, Symbol::Var, false);
      ts->owner = p;
      p->localSyms.push_back(ts);
      auto fill = std::make_unique<Stmt>();
      fill->kind = Stmt::Assign;
      fill->loc = s->loc;
      fill->noSize = s->noSize;
      fill->noSub = s->noSub;
      fill->noZdiv = s->noZdiv;
      fill->noConv = s->noConv;
      fill->noUnder = s->noUnder;
      fill->noOver = s->noOver;
      fill->noFOver = s->noFOver;
      fill->chkSize = s->chkSize;
      fill->chkSub = s->chkSub;
      fill->chkZdiv = s->chkZdiv;
      fill->chkConv = s->chkConv;
      fill->chkUnder = s->chkUnder;
      fill->chkOver = s->chkOver;
      fill->chkFOver = s->chkFOver;
      fill->strRange = s->strRange;
      auto fillTgt = std::make_unique<Expr>();
      fillTgt->kind = Expr::VarRef;
      fillTgt->name = base;
      fillTgt->loc = s->loc;
      fill->target = std::move(fillTgt);
      fill->value = std::move(s->value);
      // One copy per target, in list order (rule 86).
      std::vector<Expr*> targets;
      targets.push_back(s->target.get());
      for (auto& t : s->extraTargets)
        targets.push_back(t.get());
      s->kind = Stmt::Group;
      s->byName = false;
      s->body.push_back(std::move(fill));
      for (Expr* t : targets) {
        auto copy = std::make_unique<Stmt>();
        copy->kind = Stmt::Assign;
        copy->loc = t->loc;
        copy->noSize = s->noSize;
        copy->noSub = s->noSub;
        copy->noZdiv = s->noZdiv;
        copy->noConv = s->noConv;
        copy->noUnder = s->noUnder;
        copy->noOver = s->noOver;
        copy->noFOver = s->noFOver;
        copy->chkSize = s->chkSize;
        copy->chkSub = s->chkSub;
        copy->chkZdiv = s->chkZdiv;
        copy->chkConv = s->chkConv;
        copy->chkUnder = s->chkUnder;
        copy->chkOver = s->chkOver;
        copy->chkFOver = s->chkFOver;
        copy->strRange = s->strRange;
        auto ctgt = std::make_unique<Expr>();
        ctgt->kind = Expr::VarRef;
        ctgt->name = t->name;
        ctgt->path = t->path;
        ctgt->loc = t->loc;
        copy->target = std::move(ctgt);
        auto cval = std::make_unique<Expr>();
        cval->kind = Expr::VarRef;
        cval->name = base;
        cval->loc = t->loc;
        copy->value = std::move(cval);
        s->body.push_back(std::move(copy));
      }
      s->target.reset();
      s->extraTargets.clear();
      checkStmt(s, sc, p);
      break;
    }
    // PRIORITY pseudo-variable (rule (79), ADR-298): priority(t) = n
    // sets the task handle t's priority so that a subsequent priority(t)
    // reads back n. The argument must resolve to a TASK-typed reference.
    if (s->target->kind == Expr::Call && s->target->name == "PRIORITY") {
      Expr* t = s->target.get();
      if (t->args.size() != 1) {
        d_.error(t->loc, "PRIORITY expects 1 argument (a TASK variable)", "(123)");
        break;
      }
      Expr* a = t->args[0].get();
      if (!((a->kind == Expr::VarRef && a->sym && a->sym->kind != Symbol::ProcName &&
             a->ty.isTask()) ||
            (a->kind == Expr::Subscript && a->sym && a->ty.isTask())))
        d_.error(a->loc, "PRIORITY argument must be a TASK variable or element", "(79)");
      if (!s->value->ty.isVoid())
        checkAssignable(Type::fixedBin(15, 0), s->value->ty, s->loc, "assignment");
      break;
    }
    // SUBSTR pseudo-variable (M2): substr(v, i, n) on the left of '=' — v
    // must be a modifiable character variable that the assignment overwrites.
    if (s->target->kind == Expr::Call && s->target->name == "SUBSTR") {
      Expr* t = s->target.get();
      if (t->args[0]->kind != Expr::VarRef || !t->args[0]->sym ||
          t->args[0]->sym->kind == Symbol::ProcName) {
        d_.error(t->args[0]->loc,
                 "SUBSTR assignment target must be a modifiable character variable", "(86)");
        break;
      }
      checkValueTarget(t->args[0].get()); // VALUE constants cannot receive values (ADR-108)
      if (!s->value->ty.isVoid())
        checkAssignable(t->ty, s->value->ty, s->loc, "assignment");
      break;
    }
    // EXPONENT pseudo-variable (rule (123)): exponent(fvar) = n sets the binary
    // exponent of a float variable, preserving the mantissa.
    if (s->target->kind == Expr::Call && s->target->name == "EXPONENT") {
      Expr* t = s->target.get();
      if (t->args[0]->kind != Expr::VarRef || !t->args[0]->sym ||
          t->args[0]->sym->kind == Symbol::ProcName) {
        d_.error(t->args[0]->loc,
                 "EXPONENT assignment target must be a modifiable numeric variable", "(86)");
        break;
      }
      checkValueTarget(t->args[0].get());
      if (!s->value->ty.isVoid())
        checkAssignable(t->ty, s->value->ty, s->loc, "assignment");
      break;
    }
    // PAGENO pseudo-variable (TR 123, ADR-201): pageno(f) = n sets the page
    // counter for file f.
    if (s->target->kind == Expr::Call && s->target->name == "PAGENO") {
      Expr* t = s->target.get();
      if (t->args[0]->kind != Expr::VarRef || !t->args[0]->sym ||
          t->args[0]->sym->kind == Symbol::ProcName) {
        d_.error(t->args[0]->loc, "PAGENO assignment target must be a modifiable variable", "(86)");
        break;
      }
      if (!s->value->ty.isVoid())
        checkAssignable(t->ty, s->value->ty, s->loc, "assignment");
      break;
    }
    // ONSOURCE pseudo-variable (TR 123, ADR-210): onsource = key sets the source
    // condition key of the currently-handled SIGNAL.
    if (s->target->kind == Expr::VarRef && s->target->name == "ONSOURCE") {
      if (!s->value->ty.isVoid() && !s->value->ty.isChar())
        checkAssignable(Type::fixedBin(15, 0), s->value->ty, s->loc, "assignment");
      break;
    }
    if (s->target->kind == Expr::VarRef && s->target->name == "ONCHAR") {
      if (!s->value->ty.isVoid() && !s->value->ty.isChar())
        d_.error(s->value->loc, "ONCHAR assignment requires a CHARACTER value", "(86)");
      break;
    }
    // UNSPEC pseudo-variable (rule (123), ADR-196): UNSPEC(var) = bits copies the
    // RHS bit/pointer view into the raw storage of var.
    if (s->target->kind == Expr::Call && s->target->name == "UNSPEC") {
      Expr* t = s->target.get();
      if (t->args[0]->kind != Expr::VarRef || !t->args[0]->sym ||
          t->args[0]->sym->kind == Symbol::ProcName) {
        d_.error(t->args[0]->loc, "UNSPEC assignment target must be a modifiable variable", "(86)");
        break;
      }
      break;
    }
    // A cross-section assignment target A(i, *) = value (rule 126): the target
    // denotes a reduced-rank slice (its type was set to the star-axis shape by
    // typeExpr). The value must be a same-shape array variable or cross-section,
    // or a scalar broadcast over the slice's element type.
    {
      bool tgtCross = false;
      if (s->target->kind == Expr::Subscript)
        for (auto& a : s->target->args)
          if (a->kind == Expr::Star) {
            tgtCross = true;
            break;
          }
      if (tgtCross) {
        const Type& t = s->target->ty;
        if (s->value->ty.isArray()) {
          if ((s->value->kind == Expr::VarRef || s->value->kind == Expr::Subscript) &&
              s->value->ty == t)
            break;
          d_.error(s->loc, "cross-section assignment target and value must have the same shape",
                   "(126)");
          break;
        }
        if (!s->value->ty.isVoid() && !t.isVoid())
          checkAssignable(t.elementType(), s->value->ty, s->loc, "assignment");
        break;
      }
    }
    // Array element assignment: A(i) = e — a modifiable subscripted target.
    if (s->target->kind == Expr::Subscript) {
      if (!s->value->ty.isVoid() && !s->target->ty.isVoid())
        checkAssignable(s->target->ty, s->value->ty, s->loc, "assignment");
      break;
    }
    if (s->target->kind != Expr::VarRef) {
      d_.error(s->target->loc, "assignment target must be a variable reference in this stage",
               "(86)");
      break;
    }
    if (s->target->sym && s->target->sym->kind == Symbol::ProcName) {
      d_.error(s->target->loc, "cannot assign to procedure '" + s->target->name + "'", "(86)");
      break;
    }
    checkValueTarget(s->target.get()); // VALUE constants cannot receive values (ADR-108)
    // Reductions over array expressions (rule (123); QR2.1): expand pending
    // SUM/PROD/ANY/ALL calls in the value into array temps first, so the
    // whole-array path below sees bare reductions.
    if (s->target->kind == Expr::VarRef && expandReductionTemps(s, sc, p))
      break;
    // Cross-section assignment (rule 126): B = A(i, *) — the right-hand side is
    // a reduced-dim array value produced by a '*' subscript. Only a subscript
    // carries Star axes; a call's '*' arguments omit OPTIONALs (extension).
    {
      bool isCross = false;
      if (s->value->kind == Expr::Subscript)
        for (auto& a : s->value->args)
          if (a->kind == Expr::Star) {
            isCross = true;
            break;
          }
      if (isCross) {
        if (s->target->ty.isArray() && s->target->ty == s->value->ty)
          break;
        d_.error(s->loc,
                 "cross-section assignment requires the target to be an array of the "
                 "cross-section's shape",
                 "(126)");
        break;
      }
    }
    // Whole-array assignment (rules 86, 127; QR2.1): a whole-array target or
    // an array-valued source expands to explicit DO loops. Identical static
    // plain copies and scalar broadcasts ride the path below; anything
    // unsupported is diagnosed inside. Root cross-sections were claimed by
    // the block above, so they never reach the expander.
    if (s->target->kind == Expr::VarRef &&
        (s->target->ty.isArray() || valueHasWholeArrayRef(s->value.get(), false))) {
      if (expandWholeArrayAssign(s, sc, p))
        checkDoIter(s, sc, p);
      break;
    }
    if (!s->value->ty.isVoid() && !s->target->ty.isVoid())
      checkAssignable(s->target->ty, s->value->ty, s->loc, "assignment");
    break;
  }
  case Stmt::If: {
    typeExpr(s->cond.get(), sc, p);
    if (s->cond && !s->cond->ty.isBit() && !s->cond->ty.isNumeric())
      d_.error(s->cond->loc, "IF condition must yield a bit value", "(75)");
    checkStmt(s->thenS.get(), sc, p);
    return s->elseS.get();
  }
  case Stmt::Group: {
    // A segment boundary (rule (56)) may sit inside a group body.
    Stmt* save = curEntry_;
    for (auto& b : s->body) {
      if (b && b->kind == Stmt::Entry)
        curEntry_ = b.get();
      checkStmt(b.get(), sc, p);
    }
    curEntry_ = save;
    break;
  }
  case Stmt::Begin: {
    // Descend with the block's own scope (rule (68)); see collectDecls.
    auto it = beginScopes_.find(s);
    Scope* bsc = it != beginScopes_.end() ? it->second : sc;
    Stmt* save = curEntry_;
    curBeginChain_.push_back(s); // active block for a GO TO's target check
    for (auto& b : s->body) {
      if (b && b->kind == Stmt::Entry)
        curEntry_ = b.get();
      checkStmt(b.get(), bsc, p);
    }
    curBeginChain_.pop_back();
    curEntry_ = save;
    break;
  }
  case Stmt::DoWhile: {
    if (s->cond)
      typeExpr(s->cond.get(), sc, p);
    Stmt* save = curEntry_;
    loopStack_.push_back(s->labels);
    for (auto& b : s->body) {
      if (b && b->kind == Stmt::Entry)
        curEntry_ = b.get();
      checkStmt(b.get(), sc, p);
    }
    loopStack_.pop_back();
    curEntry_ = save;
    break;
  }
  case Stmt::DoIter: {
    checkDoIter(s, sc, p);
    break;
  }
  case Stmt::Put: {
    typeExpr(s->skipCount.get(), sc, p);
    // LINE ( expression ) stream option (rule (105)): a numeric line number.
    typeExpr(s->lineCount.get(), sc, p);
    if (s->lineCount && !s->lineCount->ty.isNumeric())
      d_.error(s->lineCount->loc, "a LINE count must be numeric", "(105)");
    // COPY copies the remainder of the current input record to the output
    // file, so it has no meaning with a STRING sink (rule (105)).
    if (s->copy && s->stringTarget)
      d_.error(s->loc, "COPY cannot be combined with STRING", "(105)");
    checkStringTarget(s, sc, p, false);
    checkFileTarget(s, sc);
    if (s->edit) {
      checkEditFormats(s, sc, p, false);
      break;
    }
    if (s->data) {
      // Data-directed output (rule (106)): each item prints as NAME=value,
      // so it must be a plain scalar variable reference. Subscripted,
      // qualified, structure, pointer, and array items stay diagnosed; a
      // scalar COMPLEX prints through the list-directed re+imI image.
      for (auto& it : s->items) {
        typeExpr(it.get(), sc, p);
        if (it->kind == Expr::PutIter) {
          Expr* value = it->putIterExpr.get();
          if (!value || (value->kind != Expr::VarRef && value->kind != Expr::Subscript) ||
              !value->sym || value->sym->kind == Symbol::ProcName) {
            d_.error(it->loc, "a PUT DATA iterative item must iterate a variable reference",
                     "(110)");
            continue;
          }
          if (value->ty.isVoid() || value->ty.isPointer() || value->ty.isArray() ||
              value->ty.isStruct())
            d_.error(value->loc, "PUT DATA of this type is not implemented in this stage", "(110)");
          if (value->locPtr || (value->sym->ty.isArray() && !value->memberPath.empty()))
            d_.error(value->loc, "this qualified iterative PUT DATA reference is not implemented",
                     "(110)");
          for (auto& index : value->args)
            if (!index->ty.isFixed() || index->ty.scale != 0 || index->ty.intBits() > 64)
              d_.error(index->loc, "iterative PUT DATA subscripts must be unscaled FIXED values",
                       "(126)");
          continue;
        }
        if (it->kind != Expr::VarRef || !it->sym || it->sym->kind == Symbol::ProcName) {
          d_.error(it->loc, "a PUT DATA item must be a variable reference", "(110)");
          continue;
        }
        // Allow structures: they will be expanded to their members in codegen
        if (it->ty.isVoid() || it->ty.isPointer() || it->ty.isArray()) {
          d_.error(it->loc, "PUT DATA of this type is not implemented in this stage", "(110)");
        }
      }
      break;
    }
    for (auto& it : s->items)
      typeExpr(it.get(), sc, p);
    // Aggregate items transmit element-wise (rules (104),(105)).
    if (!expandAggregateItems(s, sc, p, false))
      break;
    for (auto& it : s->items) {
      if (it->ty.isVoid())
        d_.error(it->loc, "invalid data list item", "(110)");
    }
    break;
  }
  case Stmt::Get: {
    // List-directed input writes a value into each data-list item, so every
    // item must be an assignable scalar reference, not a constant or procedure
    // (rules (109),(110)).
    typeExpr(s->skipCount.get(), sc, p);
    // LINE ( expression ) stream option (rule (105)): a numeric line number.
    typeExpr(s->lineCount.get(), sc, p);
    if (s->lineCount && !s->lineCount->ty.isNumeric())
      d_.error(s->lineCount->loc, "a LINE count must be numeric", "(105)");
    // COPY is a PUT-side option: it copies input to output (rule (105)).
    if (s->copy)
      d_.error(s->loc, "COPY is not valid on a GET statement", "(105)");
    checkStringTarget(s, sc, p, true);
    checkFileTarget(s, sc);
    if (s->edit) {
      checkEditFormats(s, sc, p, true);
      break;
    }
    if (s->data) {
      // Data-directed input (rule (106)): each NAME=value pair stores into
      // the named variable, so items must be plain scalar variable
      // references, mirroring PUT DATA (subscripted, qualified, structure,
      // pointer, picture, and array items stay diagnosed). A scalar COMPLEX
      // reads the list-directed re+imI (or bare-number) image.
      for (auto& it : s->items) {
        typeExpr(it.get(), sc, p);
        if (it->kind != Expr::VarRef || !it->sym || it->sym->kind == Symbol::ProcName ||
            !it->memberPath.empty()) {
          d_.error(it->loc, "a GET DATA item must be a scalar variable", "(110)");
          continue;
        }
        if (it->ty.isVoid() || it->ty.isStruct() || it->ty.isPointer() || it->ty.isArray() ||
            (it->ty.isChar() && !it->ty.picture.empty())) {
          d_.error(it->loc, "GET DATA of this type is not implemented in this stage", "(110)");
        }
      }
      break;
    }
    for (auto& it : s->items)
      typeExpr(it.get(), sc, p);
    // Aggregate items read element-wise (rules (109),(110)).
    if (!expandAggregateItems(s, sc, p, true))
      break;
    for (auto& it : s->items) {
      bool ref = (it->kind == Expr::VarRef && it->sym && it->sym->kind != Symbol::ProcName) ||
                 it->kind == Expr::Subscript;
      if (!ref) {
        d_.error(it->loc, "GET LIST item must be a variable to receive the value", "(110)");
        continue;
      }
      checkValueTarget(it.get()); // VALUE constants cannot receive values (ADR-108)
      if (it->ty.isVoid()) {
        d_.error(it->loc, "invalid data list item", "(110)");
        continue;
      }
      if (it->ty.isBit() && it->ty.len > 1) {
        d_.error(it->loc, "GET LIST of a BIT(n>1) value is not implemented in this stage", "(110)");
        continue;
      }
      if (it->ty.isStruct()) {
        d_.error(it->loc, "a whole structure cannot be read with GET LIST in this stage", "(110)");
        continue;
      }
      // A numeric PICTURE variable is numeric character data (rule (19)):
      // GET LIST reads an arithmetic value and edits it, so it is not the
      // character-token path below (ADR-292).
      // A plain CHARACTER member or array element is read through
      // storeArrayElement / member paths, which are not served (mirrors
      // assignment, rule (11)/(12)).
      if (it->ty.isChar() && it->ty.picture.empty() &&
          ((it->kind == Expr::VarRef && !it->memberPath.empty()) || it->kind == Expr::Subscript)) {
        d_.error(it->loc,
                 "GET LIST of a CHARACTER member or array element is not implemented in this "
                 "stage",
                 "(110)");
        continue;
      }
    }
    break;
  }
  case Stmt::CallS: {
    if (s->callTarget) {
      typeExpr(s->callTarget.get(), sc, p);
      const Type ct = s->callTarget->ty;
      if (!ct.isEntry()) {
        d_.error(s->loc, "indirect CALL target is not an ENTRY value", "(78)");
        break;
      }
      for (auto& a : s->args)
        typeExpr(a.get(), sc, p);
      if (s->args.size() != ct.entryParams.size()) {
        d_.error(s->loc, "indirect CALL argument count does not match ENTRY descriptor", "(78)");
      } else {
        checkParamTypes(ct.entryParams, s->args, s->loc);
      }
      break;
    }
    Symbol* sym = lookup(sc, s->name);
    // A procedure name, an external ENTRY, or an entry variable (IBM
    // extension, ADR-171) is a valid CALL target.
    if (!sym || (sym->kind != Symbol::ProcName && !sym->isEntryVar)) {
      d_.error(s->loc, "'" + s->name + "' is not a known internal procedure", "(78)");
      break;
    }
    s->sym = sym;
    // ABNORMAL(label) (rule (38)) replaces the return point of a synchronous
    // CALL; an asynchronous CALL (rule (79)) has no return point to replace.
    if (!sym->abnormalLabel.empty() && (s->hasTaskOpt || s->eventRef || s->priorityExpr))
      d_.error(s->loc, "a CALL to an ABNORMAL entry cannot be asynchronous", "(38)");
    if (!sym->abnormalLabel.empty() && sym->abnormalOwner && sym->abnormalOwner != p)
      d_.error(s->loc, "an ABNORMAL entry can only be called from the procedure that declares it",
               "(38)");
    Proc* callee = sym->proc;
    Stmt* en = sym->entry; // rule (56): an ENTRY name uses the entry's params
    std::vector<Symbol*> calleeParams =
        en ? en->entryParamSyms : (callee ? callee->paramSyms : std::vector<Symbol*>());
    for (auto& a : s->args)
      typeExpr(a.get(), sc, p);
    // External entries carry their descriptor in entryParams (rule (38)).
    // Arity counts parameter NAMES: resolved symbols may still lag for a
    // nested callee (ADR-094), when per-argument checks are skipped as before.
    const size_t expect = en       ? en->params.size()
                          : callee ? callee->params.size()
                                   : sym->entryParams.size();
    if (callee || en) {
      // OPTIONAL parameters (extension, ADR-119): a '*' argument omits an
      // OPTIONAL parameter in any position, and trailing OPTIONALs may be
      // left out entirely. Anything else keeps the exact-count rule (78).
      if (s->args.size() > expect) {
        d_.error(s->loc,
                 "'" + s->name + "' expects " + std::to_string(expect) + " argument(s), " +
                     std::to_string(s->args.size()) + " given",
                 "(78)");
      } else {
        size_t i = 0;
        for (; i < s->args.size(); ++i) {
          if (s->args[i]->kind == Expr::Star) {
            if (i >= calleeParams.size() || !calleeParams[i]->isOptional)
              d_.error(s->args[i]->loc, "'*' omits a parameter that is not OPTIONAL (ADR-119)", "");
          } else if (i < calleeParams.size()) {
            checkAssignable(calleeParams[i]->ty, s->args[i]->ty, s->args[i]->loc, "argument");
            checkStarLaterAxes(calleeParams[i]->ty, s->args[i]->ty, s->args[i]->loc);
          }
        }
        for (; i < expect; ++i)
          if (i >= calleeParams.size() || !calleeParams[i]->isOptional) {
            d_.error(s->loc,
                     "'" + s->name + "' expects " + std::to_string(expect) + " argument(s), " +
                         std::to_string(s->args.size()) + " given",
                     "(78)");
            break;
          }
      }
    } else if (s->args.size() != expect) {
      d_.error(s->loc,
               "'" + s->name + "' expects " + std::to_string(expect) + " argument(s), " +
                   std::to_string(s->args.size()) + " given",
               "(78)");
    } else {
      // External entries carry Type descriptors with no OPTIONAL info, so a
      // '*' argument cannot be validated and stays diagnosed (rule (38)).
      for (auto& a : s->args)
        if (a->kind == Expr::Star)
          d_.error(a->loc, "'*' arguments to an external entry are not implemented (ADR-119)", "");
      checkByValueArgs(sym, s->args);
      checkParamTypes(sym->entryParams, s->args, s->loc);
    }
    // Task options (rule (79), QR2.8): any option makes the CALL asynchronous.
    // TASK takes a TASK variable (or nothing), EVENT an EVENT variable,
    // PRIORITY a numeric expression.
    // External entry procedures (rule 34) now support async CALL (ADR-298);
    // function procedures stay diagnosed, internal or external.
    if (s->hasTaskOpt || s->eventRef || s->priorityExpr) {
      if ((callee && callee->isFunction) || (en && en->entryIsFunction) ||
          (!callee && !en && sym->entryIsFunction))
        d_.error(s->loc, "CALL with TASK/EVENT/PRIORITY on a function procedure is not implemented",
                 "(79)");
      if (s->taskRef) {
        typeExpr(s->taskRef.get(), sc, p);
        Expr* t = s->taskRef.get();
        // A TASK reference is a scalar TASK variable, a TASK array element
        // t(i), or a TASK structure member S.T (rules (79),(82)); each must
        // resolve to a TASK-typed reference.
        if (!((t->kind == Expr::VarRef && t->sym && t->sym->kind != Symbol::ProcName &&
               t->ty.isTask()) ||
              (t->kind == Expr::Subscript && t->sym && t->ty.isTask())))
          d_.error(t->loc, "TASK option requires a TASK variable or element", "(79)");
      }
      if (s->eventRef) {
        typeExpr(s->eventRef.get(), sc, p);
        Expr* e = s->eventRef.get();
        if (!((e->kind == Expr::VarRef && e->sym && e->sym->kind != Symbol::ProcName &&
               e->ty.isEvent()) ||
              (e->kind == Expr::Subscript && e->sym && e->ty.isEvent())))
          d_.error(e->loc, "EVENT option requires an EVENT variable or element", "(79)");
      }
      if (s->priorityExpr) {
        typeExpr(s->priorityExpr.get(), sc, p);
        if (!s->priorityExpr->ty.isNumeric() && !s->priorityExpr->ty.isVoid())
          d_.error(s->priorityExpr->loc, "PRIORITY expression must be numeric", "(79)");
      }
    }
    break;
  }
  case Stmt::Wait: {
    // WAIT (rule (82), QR2.8): every event is a scalar EVENT variable, an
    // EVENT array element, or an EVENT member; the optional count is a
    // numeric expression (how many must complete).
    if (s->waitEvents.empty())
      d_.error(s->loc, "WAIT requires at least one event", "(82)");
    for (auto& e : s->waitEvents) {
      typeExpr(e.get(), sc, p);
      if (!((e->kind == Expr::VarRef && e->sym && e->sym->kind != Symbol::ProcName &&
             e->ty.isEvent()) ||
            (e->kind == Expr::Subscript && e->sym && e->ty.isEvent()))) {
        d_.error(e->loc, "WAIT requires an EVENT variable or element", "(82)");
        continue;
      }
    }
    if (s->waitCount) {
      typeExpr(s->waitCount.get(), sc, p);
      if (!s->waitCount->ty.isNumeric() && !s->waitCount->ty.isVoid())
        d_.error(s->waitCount->loc, "WAIT count must be numeric", "(82)");
    }
    break;
  }
  case Stmt::Delay: {
    // DELAY (rule (83), QR2.8): suspend for N milliseconds; N is numeric.
    if (!s->value)
      d_.error(s->loc, "DELAY requires an expression", "(83)");
    else {
      typeExpr(s->value.get(), sc, p);
      if (!s->value->ty.isNumeric() && !s->value->ty.isVoid())
        d_.error(s->value->loc, "DELAY expression must be numeric", "(83)");
    }
    break;
  }
  case Stmt::Return: {
    // rule (81): RETURN(value) supplies a function procedure's result; a plain
    // RETURN ends a procedure. In a multi-entry procedure each segment carries
    // its own result type (rule 56): the primary segment uses `p->retTy`, an
    // ENTRY segment uses its RETURNS type. A bare RETURN is valid in a void
    // segment even when another segment returns a value, and RETURN(value) is
    // valid in a valued segment even when another segment is void (ADR-359).
    const bool inFuncEntry = curEntry_ && curEntry_->entryIsFunction;
    const bool isFunc = curEntry_ ? inFuncEntry : p->isFunction;
    const Type& rty = curEntry_ ? curEntry_->entryRetTy : p->retTy;
    if (s->value) {
      if (!isFunc) {
        d_.error(s->loc, "RETURN with a value is only valid in a function procedure", "(81)");
        break;
      }
      typeExpr(s->value.get(), sc, p);
      if (expandReductionTemps(s, sc, p))
        break;
      if (!s->value->ty.isVoid())
        checkAssignable(rty, s->value->ty, s->loc, "RETURN value");
    } else {
      // A bare RETURN in an ON-unit ends the unit and resumes after the
      // SIGNAL (rule 91); elsewhere a valued segment must RETURN a value (81).
      if (inUnit_)
        break;
      if (isFunc) {
        d_.error(s->loc, "a function procedure must RETURN a value", "(81)");
      }
    }
    break;
  }
  case Stmt::Stop:
  case Stmt::Entry: // declaration-like; params/type resolved in processProc
    break;
  case Stmt::Format: {
    // A FORMAT statement (rule (44)) stores its list for R splicing; type
    // the widths so errors surface even when no EDIT references the label.
    for (auto& f : s->formats) {
      typeExpr(f.w.get(), sc, p);
      typeExpr(f.d.get(), sc, p);
      typeExpr(f.s.get(), sc, p);
      for (auto& sb : f.subs) {
        typeExpr(sb.w.get(), sc, p);
        typeExpr(sb.d.get(), sc, p);
        typeExpr(sb.s.get(), sc, p);
      }
    }
    break;
  }
  case Stmt::Leave:
  case Stmt::Iterate: {
    // Extension (ADR-105): LEAVE exits / ITERATE continues the innermost
    // enclosing iterative DO-group, or the named one. Plain groups and
    // BEGIN blocks are transparent (only iterative frames are tracked).
    const char* what = s->kind == Stmt::Leave ? "LEAVE" : "ITERATE";
    if (s->name.empty()) {
      if (loopStack_.empty())
        d_.error(s->loc, std::string(what) + " outside an iterative DO-group (ADR-105)", "");
    } else {
      bool found = false;
      for (auto it = loopStack_.rbegin(); it != loopStack_.rend(); ++it)
        if (std::find(it->begin(), it->end(), s->name) != it->end()) {
          found = true;
          break;
        }
      if (!found)
        d_.error(s->loc, "no enclosing iterative DO-group named '" + s->name + "' (ADR-105)", "");
    }
    break;
  }
  case Stmt::Display: {
    // Rule (114): DISPLAY takes one scalar value.
    typeExpr(s->value.get(), sc, p);
    if (s->value && (s->value->ty.isArray() || s->value->ty.isStruct()))
      d_.error(s->loc, "DISPLAY takes a scalar value", "(114)");
    // DISPLAY ... REPLY ( reference ) (rule 114): the reply line lands in a
    // NONVARYING scalar character variable.
    if (s->replyTarget) {
      typeExpr(s->replyTarget.get(), sc, p);
      Expr* rt = s->replyTarget.get();
      bool ref =
          rt && ((rt->kind == Expr::VarRef && rt->sym && rt->sym->kind != Symbol::ProcName) ||
                 rt->kind == Expr::Subscript);
      if (!ref)
        d_.error(rt ? rt->loc : s->loc, "DISPLAY REPLY requires a variable", "(114)");
      else if (!rt->ty.isChar() || rt->ty.isArray() || rt->ty.varying)
        d_.error(rt->loc, "DISPLAY REPLY requires a NONVARYING scalar CHARACTER variable", "(114)");
      else
        checkValueTarget(rt); // VALUE constants cannot receive the reply
    }
    // DISPLAY ... EVENT ( reference ) (rule 114): the event to complete when
    // the display (and any REPLY read) finishes.
    if (s->eventRef) {
      typeExpr(s->eventRef.get(), sc, p);
      Expr* e = s->eventRef.get();
      bool ev = e && ((e->kind == Expr::VarRef && e->sym && e->sym->kind != Symbol::ProcName &&
                       e->ty.isEvent()) ||
                      (e->kind == Expr::Subscript && e->sym && e->ty.isEvent()));
      if (!ev)
        d_.error(e ? e->loc : s->loc, "DISPLAY EVENT requires an EVENT variable or element",
                 "(114)");
    }
    break;
  }
  case Stmt::Read: {
    // Rules (112),(113): READ FILE ( f ) INTO ( reference ) — one fixed-size
    // binary record into a plain scalar variable (sequential slice).
    Symbol* rsym = lookup(sc, s->fileIdent);
    if (!rsym || rsym->kind == Symbol::ProcName || !rsym->fileAttr) {
      d_.error(s->loc, "'" + s->fileIdent + "' is not a FILE variable", "(112)");
      break;
    }
    s->fileSym = rsym;
    typeExpr(s->target.get(), sc, p);
    Expr* t = s->target.get();
    if (!t || t->kind != Expr::VarRef || !t->sym || t->sym->kind == Symbol::ProcName ||
        !t->memberPath.empty()) {
      d_.error(s->loc, "READ INTO requires a variable to receive the record", "(112)");
      break;
    }
    checkValueTarget(t); // VALUE constants cannot receive values (ADR-108)
    if (t->ty.isVoid() || t->ty.isArray() || t->ty.isStruct() || t->ty.isPointer() ||
        t->ty.isComplex() || (t->ty.isChar() && t->ty.varying))
      d_.error(s->loc, "READ INTO of this type is not implemented in this stage", "(112)");
    // Key options (rules (112),(113)): require a keyed/direct open; key must be
    // non-varying CHARACTER; KEYTO target a CHARACTER variable.
    if (s->keyOpt || s->keyToOpt || s->keyFromOpt)
      if (!s->fileSym->openKeyed && !s->fileSym->openDirect)
        d_.error(s->loc, "KEY/KEYTO/KEYFROM require a KEYED or DIRECT file", "(113)");
    if (s->keyOpt) {
      typeExpr(s->keyOpt.get(), sc, p);
      Expr* k = s->keyOpt.get();
      if (!k || !k->ty.isChar() || k->ty.varying)
        d_.error(s->loc, "KEY must be a non-varying CHARACTER expression", "(113)");
    }
    if (s->keyToOpt) {
      typeExpr(s->keyToOpt.get(), sc, p);
      Expr* kt = s->keyToOpt.get();
      if (!kt || kt->kind != Expr::VarRef || !kt->sym || !kt->ty.isChar() || kt->ty.varying)
        d_.error(s->loc, "KEYTO requires a non-varying CHARACTER variable", "(113)");
    }
    if (s->keyFromOpt) {
      typeExpr(s->keyFromOpt.get(), sc, p);
      Expr* kf = s->keyFromOpt.get();
      if (!kf || !kf->ty.isChar() || kf->ty.varying)
        d_.error(s->loc, "KEYFROM must be a non-varying CHARACTER expression", "(113)");
    }
    // Rule (113) record options: IGNORE, SET, EVENT, NOLOCK, UNLOCK
    if (s->ignoreCount) {
      typeExpr(s->ignoreCount.get(), sc, p);
    }
    if (s->setTarget) {
      typeExpr(s->setTarget.get(), sc, p);
      if (!isPointerSink(s->setTarget.get()))
        d_.error(s->setTarget->loc, "SET requires a POINTER or BASED variable", "(113)");
    }
    if (s->recordEventTarget) {
      typeExpr(s->recordEventTarget.get(), sc, p);
      if (!isEventSink(s->recordEventTarget.get()))
        d_.error(s->recordEventTarget->loc, "EVENT requires an EVENT variable or element", "(113)");
    }
    if (s->unlockOpt) {
      // UNLOCK valid on READ/REWRITE
    }
    if (s->keyNoLock) {
      // NOLOCK valid on READ/REWRITE/DELETE (not WRITE)
    }
    if (s->locateVar)
      d_.error(s->loc, "LOCATE is valid only on WRITE", "(113)");
    break;
  }
  case Stmt::Write:
  case Stmt::Rewrite: {
    // Rules (112),(113): WRITE/REWRITE FILE ( f ) FROM ( expression ) — one
    // fixed-size binary record from a scalar value; REWRITE replaces the
    // record most recently read or written.
    const std::string verb = s->kind == Stmt::Rewrite ? "REWRITE" : "WRITE";
    Symbol* rsym = lookup(sc, s->fileIdent);
    if (!rsym || rsym->kind == Symbol::ProcName || !rsym->fileAttr) {
      d_.error(s->loc, "'" + s->fileIdent + "' is not a FILE variable", "(112)");
      break;
    }
    s->fileSym = rsym;
    // For WRITE LOCATE, no FROM expression is required - the LOCATE variable provides the buffer.
    // Only validate FROM type when not using LOCATE.
    if (!s->locateVar) {
      typeExpr(s->value.get(), sc, p);
      Expr* v = s->value.get();
      if (!v || v->ty.isVoid() || v->ty.isArray() || v->ty.isStruct() || v->ty.isPointer() ||
          v->ty.isComplex() || (v->ty.isChar() && v->ty.varying))
        d_.error(s->loc, verb + " FROM of this type is not implemented in this stage", "(112)");
    }
    // Key options (rules (112),(113)): require a keyed/direct open; key must be
    // non-varying CHARACTER; KEYFROM source a CHARACTER expression.
    if (s->keyOpt || s->keyToOpt || s->keyFromOpt)
      if (!s->fileSym->openKeyed && !s->fileSym->openDirect)
        d_.error(s->loc, "KEY/KEYTO/KEYFROM require a KEYED or DIRECT file", "(113)");
    if (s->keyOpt) {
      typeExpr(s->keyOpt.get(), sc, p);
      Expr* k = s->keyOpt.get();
      if (!k || !k->ty.isChar() || k->ty.varying)
        d_.error(s->loc, "KEY must be a non-varying CHARACTER expression", "(113)");
    }
    if (s->keyToOpt) {
      typeExpr(s->keyToOpt.get(), sc, p);
      Expr* kt = s->keyToOpt.get();
      if (!kt || kt->kind != Expr::VarRef || !kt->sym || !kt->ty.isChar() || kt->ty.varying)
        d_.error(s->loc, "KEYTO requires a non-varying CHARACTER variable", "(113)");
    }
    if (s->keyFromOpt) {
      typeExpr(s->keyFromOpt.get(), sc, p);
      Expr* kf = s->keyFromOpt.get();
      if (!kf || !kf->ty.isChar() || kf->ty.varying)
        d_.error(s->loc, "KEYFROM must be a non-varying CHARACTER expression", "(113)");
    }
    // Rule (113) record options: LOCATE, EVENT, NOLOCK, UNLOCK
    if (s->locateVar) {
      if (s->kind != Stmt::Write)
        d_.error(s->loc, "LOCATE is valid only on WRITE", "(113)");
      typeExpr(s->locateVar.get(), sc, p);
      if (!isBased(s->locateVar.get()))
        d_.error(s->locateVar->loc, "LOCATE requires a BASED variable", "(113)");
      if (s->value)
        d_.error(s->loc, "LOCATE and FROM are mutually exclusive", "(113)");
    }
    if (s->recordEventTarget) {
      typeExpr(s->recordEventTarget.get(), sc, p);
      if (!isEventSink(s->recordEventTarget.get()))
        d_.error(s->recordEventTarget->loc, "EVENT requires an EVENT variable or element", "(113)");
    }
    if (s->unlockOpt) {
      if (s->kind != Stmt::Read && s->kind != Stmt::Rewrite)
        d_.error(s->loc, "UNLOCK is valid only on READ or REWRITE", "(113)");
    }
    if (s->keyNoLock) {
      if (s->kind == Stmt::Write || s->kind == Stmt::Delete)
        d_.error(s->loc, "NOLOCK is not valid on WRITE or DELETE", "(113)");
    }
    if (s->ignoreCount)
      d_.error(s->loc, "IGNORE is valid only on READ", "(113)");
    if (s->setTarget)
      d_.error(s->loc, "SET is valid only on READ or LOCATE", "(113)");
    if ((s->fileSym->openKeyed || s->fileSym->openDirect) &&
        !s->keyOpt && !s->keyFromOpt)
      d_.error(s->loc, "KEY or KEYFROM required on a KEYED or DIRECT file", "(113)");
    break;
  }
  case Stmt::Delete: {
    // Rule (112): DELETE FILE ( f ) removes the record most recently read.
    Symbol* rsym = lookup(sc, s->fileIdent);
    if (!rsym || rsym->kind == Symbol::ProcName || !rsym->fileAttr) {
      d_.error(s->loc, "'" + s->fileIdent + "' is not a FILE variable", "(112)");
      break;
    }
    s->fileSym = rsym;
    // Key options (rules (112),(113)): require a keyed/direct open; KEYFROM must
    // be non-varying CHARACTER.
    if (s->keyOpt || s->keyToOpt || s->keyFromOpt)
      if (!s->fileSym->openKeyed && !s->fileSym->openDirect)
        d_.error(s->loc, "KEY/KEYTO/KEYFROM require a KEYED or DIRECT file", "(113)");
    if (s->keyOpt) {
      typeExpr(s->keyOpt.get(), sc, p);
      Expr* k = s->keyOpt.get();
      if (!k || !k->ty.isChar() || k->ty.varying)
        d_.error(s->loc, "KEY must be a non-varying CHARACTER expression", "(113)");
    }
    if (s->keyToOpt) {
      typeExpr(s->keyToOpt.get(), sc, p);
      Expr* kt = s->keyToOpt.get();
      if (!kt || kt->kind != Expr::VarRef || !kt->sym || !kt->ty.isChar() || kt->ty.varying)
        d_.error(s->loc, "KEYTO requires a non-varying CHARACTER variable", "(113)");
    }
    if (s->keyFromOpt) {
      typeExpr(s->keyFromOpt.get(), sc, p);
      Expr* kf = s->keyFromOpt.get();
      if (!kf || !kf->ty.isChar() || kf->ty.varying)
        d_.error(s->loc, "KEYFROM must be a non-varying CHARACTER expression", "(113)");
    }
    // Rule (113) record options: EVENT, NOLOCK, UNLOCK
    if (s->recordEventTarget) {
      typeExpr(s->recordEventTarget.get(), sc, p);
      if (!isEventSink(s->recordEventTarget.get()))
        d_.error(s->recordEventTarget->loc, "EVENT requires an EVENT variable or element", "(113)");
    }
    if (s->unlockOpt) {
      d_.error(s->loc, "UNLOCK is valid only on READ or REWRITE", "(113)");
    }
    if (s->keyNoLock) {
      // NOLOCK valid on DELETE (keyed/direct)
    }
    if (s->locateVar)
      d_.error(s->loc, "LOCATE is valid only on WRITE", "(113)");
    if (s->ignoreCount)
      d_.error(s->loc, "IGNORE is valid only on READ", "(113)");
    if (s->setTarget)
      d_.error(s->loc, "SET is valid only on READ or LOCATE", "(113)");
    if ((s->fileSym->openKeyed || s->fileSym->openDirect) &&
        !s->keyOpt && !s->keyFromOpt)
      d_.error(s->loc, "KEY or KEYFROM required on a KEYED or DIRECT file", "(113)");
    break;
  }
  case Stmt::Allocate:
    // ALLOCATE (rules 87,88): heap-allocate each based structure and store its
    // address in the SET pointer target. The based variable must be fixed-size
    // (a runtime-extent based array is QR2.3), and the SET target a POINTER.
    for (size_t i = 0; i < s->allocBase.size(); ++i) {
      typeExpr(s->allocBase[i].get(), sc, p);
      Symbol* bsym = s->allocBase[i]->sym;
      if (!bsym || (!bsym->isBased() && !bsym->controlled &&
                    !(i < s->allocSet.size() && s->allocSet[i]))) {
        d_.error(s->allocBase[i]->loc,
                 "'" + s->allocBase[i]->name +
                     "' is not a BASED variable; ALLOCATE requires based storage",
                 "(88)");
        continue;
      }
      if (bsym->controlled) {
        // CONTROLLED allocation (rules 87-90, ADR-140): bare ALLOCATE pushes
        // a generation; a SET option is stack-managed anyway, so it warns
        // and is ignored rather than failing the call. A CHARACTER item
        // (rule 89) may carry a dimension `(expr)` and/or `CHAR(expr)` size;
        // for `CHAR(*)` the size is required unless the descriptor has
        // `CHAR(expr)`.
        if (i < s->allocSet.size() && s->allocSet[i])
          d_.warn(s->allocSet[i]->loc,
                  "SET on CONTROLLED ALLOCATE is ignored; generations are stack-managed", "(88)");
        Expr* clE = (i < s->allocCharLen.size()) ? s->allocCharLen[i].get() : nullptr;
        const auto& bounds = (i < s->allocBounds.size()) ? s->allocBounds[i] : emptyAllocBounds;
        // WS-K8 (ADR-257): this allocation changes the variable's generation,
        // so note it — the qualification needs to see every one of them, and
        // to know whether the allocation used the declared extent.
        {
          bool extentDiffers = false, starReuse = false;
          if (bounds.empty()) {
            // A bare ALLOCATE pushes a generation of the declared extent.
          } else if (bsym->ty.dims.size() == 1 && bounds.size() == 1) {
            const Dim& d = bsym->ty.dims[0];
            if (bounds[0].star)
              starReuse = true;
            else if (bounds[0].lb || !bounds[0].ub) {
              // an lb:ub pair or a missing bound: the extent is not the
              // declared one, whatever it evaluates to
              extentDiffers = true;
            } else {
              Expr* ub = bounds[0].ub.get();
              long long declared = (long long)d.ub - (long long)d.lb + 1;
              if (ub->kind != Expr::IntLit || ub->ival != declared)
                extentDiffers = true;
            }
          } else {
            extentDiffers = true; // multi-axis or a bound list: not the declared extent
          }
          noteCtlTouch(bsym, p, extentDiffers, starReuse);
        }
        for (const auto& b : bounds) {
          if (b.lb) {
            typeExpr(b.lb.get(), sc, p);
            if (!b.lb->ty.isNumeric())
              d_.error(b.lb->loc, "ALLOCATE bound must be numeric", "(89)");
          }
          if (b.ub) {
            typeExpr(b.ub.get(), sc, p);
            if (!b.ub->ty.isNumeric())
              d_.error(b.ub->loc, "ALLOCATE length must be numeric", "(89)");
          }
        }
        if (clE) {
          typeExpr(clE, sc, p);
          if (!clE->ty.isNumeric())
            d_.error(clE->loc, "ALLOCATE length must be numeric", "(89)");
        }
        // Legacy single-extent view for CHARACTER sizing below: a lone `(n)`.
        // A lone `*`, an `lb:ub` pair, or multiple axes never sized CHARACTER
        // generations (diagnosed in their own paths, as before).
        Expr* dimE =
            (bounds.size() == 1 && !bounds[0].star && !bounds[0].lb) ? bounds[0].ub.get() : nullptr;
        if (dimE && clE)
          d_.error(clE->loc, "duplicate CHARACTER length in ALLOCATE", "(89)");
        if (!bsym->ty.isChar()) {
          // CONTROLLED numeric generations (rules (13),(89), IBM Enterprise
          // PL/I asterisk notation): a scalar `DCL FDS FIXED CONTROLLED`, a
          // 1-D `DCL G(*)` or fixed `DCL A(10)` array takes one extent from
          // `ALLOCATE x (n)` (lb preserved from the DECLARE); an N-D array
          // (`DCL M(3,4)`, `DCL X(*,*)`, mixed `DCL Y(10,*)`) takes one bound
          // per axis from `ALLOCATE x (m,n,...)`. A `*` bound copies that
          // axis from the previous generation. Per IBM, ALLOCATE bounds
          // override the DECLARE bounds.
          const Type& el = bsym->ty.isArray() ? bsym->ty.elementType() : bsym->ty;
          bool numEl = !el.isChar() && !el.isStruct() && !el.isPointer() && !el.isVoid() &&
                       (el.isNumeric() || el.isBit());
          size_t rank = bsym->ty.isArray() ? bsym->ty.dims.size() : 0;
          bool scalarDyn = !bsym->ty.isArray() && numEl;
          bool anyAdj = false;
          if (bsym->ty.isArray())
            for (const auto& d : bsym->ty.dims)
              if (d.adj)
                anyAdj = true;
          bool rank1Ctl = bsym->ty.isArray() && rank == 1 && numEl &&
                          (bsym->ty.dims[0].adj || !bsym->ty.isDynamic());
          bool rankNDCtl = bsym->ty.isArray() && rank >= 2 && numEl;
          if (clE)
            d_.error(s->allocBase[i]->loc,
                     "ALLOCATE length is only valid on CHARACTER CONTROLLED storage", "(89)");
          else if (bounds.empty()) {
            // Bare ALLOCATE: served from the descriptor, except a `(*)` axis
            // has no descriptor extent — it needs an explicit bound.
            if (anyAdj)
              d_.error(s->allocBase[i]->loc,
                       "ALLOCATE of (*) needs extent(s): ALLOCATE x (n[, ...])", "(89)");
            // Served otherwise: sizing happens in IRGen.
          } else if (!numEl) {
            d_.error(s->allocBase[i]->loc,
                     "ALLOCATE length is only valid on CHARACTER CONTROLLED storage", "(89)");
          } else {
            // An lb:ub pair in ALLOCATE is parsed (rule 89) but not served:
            // single extents (and `*`) cover the IBM override idiom.
            bool hasPair = false;
            for (const auto& b : bounds)
              if (b.lb)
                hasPair = true;
            if (hasPair)
              d_.error(s->allocBase[i]->loc,
                       "ALLOCATE lb:ub bounds are not implemented in this stage", "(89)");
            else if (scalarDyn && bounds.size() != 1)
              d_.error(s->allocBase[i]->loc,
                       "ALLOCATE of a scalar CONTROLLED variable takes a single extent", "(89)");
            else if ((rank1Ctl || scalarDyn) && bounds.size() == 1) {
              // Served: sizing happens in IRGen from n * element size
              // (a `*` bound reuses the previous generation's extent).
            } else if (rankNDCtl && bounds.size() == rank) {
              // Served: N-D sizing happens in IRGen from the per-axis
              // extents (`*` reuses that axis of the previous generation).
            } else if (rankNDCtl || rank1Ctl || scalarDyn)
              d_.error(s->allocBase[i]->loc,
                       "ALLOCATE of '" + s->allocBase[i]->name + "' takes " +
                           std::to_string(rank == 0 ? 1 : rank) + " bound(s), " +
                           std::to_string(bounds.size()) + " given",
                       "(89)");
            else
              d_.error(s->allocBase[i]->loc,
                       "ALLOCATE length is only valid on CHARACTER CONTROLLED storage", "(89)");
          }
        } else if (bsym->ty.isArray()) {
          d_.error(s->allocBase[i]->loc, "ALLOCATE of arrays is not implemented in this stage",
                   "(89)");
        } else if (bsym->ty.starLen) {
          bool hasDeclSize = bsym->declHasLen;
          if (!dimE && !clE && !hasDeclSize)
            d_.error(s->allocBase[i]->loc,
                     "ALLOCATE of CHAR(*) needs a length: ALLOCATE x (n) or CHAR(n)", "(89)");
        } else if (bsym->declHasLen) {
          // CHAR(expr) descriptor: no per-ALLOCATE size served; the descriptor
          // expression sizes every generation.
          if (dimE || clE)
            d_.error(s->allocBase[i]->loc,
                     "ALLOCATE length on CHAR(expr) CONTROLLED storage is not implemented", "(89)");
        } else {
          // Fixed-length CHARACTER: a per-ALLOCATE size is not served.
          if (dimE || clE)
            d_.error(s->allocBase[i]->loc,
                     "ALLOCATE length on fixed-length CHARACTER is not implemented", "(89)");
        }
        continue;
      }
      // A dynamic-extent BASED heap array (rules (25),(89)): ALLOCATE sizes
      // the block from the live DECLARE bounds, so a bare `ALLOCATE x SET(p)`
      // is served. All dynamic axes (first and later) are supported; the block
      // size is computed from the live extents at ALLOCATE time. Element types
      // and later-axis dynamics are now supported (Wave 2): all axes can have
      // runtime bounds, evaluated at entry.
      const auto& bbounds = (i < s->allocBounds.size()) ? s->allocBounds[i] : emptyAllocBounds;
      bool hasCharLen = (i < s->allocCharLen.size() && s->allocCharLen[i]);
      // Type the per-ALLOCATE bound expressions first so their symbols resolve.
      for (const auto& b : bbounds) {
        if (b.lb) {
          typeExpr(b.lb.get(), sc, p);
          if (!b.lb->ty.isNumeric())
            d_.error(b.lb->loc, "ALLOCATE bound must be numeric", "(89)");
        }
        if (b.ub) {
          typeExpr(b.ub.get(), sc, p);
          if (!b.ub->ty.isNumeric())
            d_.error(b.ub->loc, "ALLOCATE length must be numeric", "(89)");
        }
      }
      if (hasCharLen) {
        typeExpr(s->allocCharLen[i].get(), sc, p);
        d_.error(s->allocBase[i]->loc,
                 "ALLOCATE length is only valid on CHARACTER CONTROLLED storage", "(89)");
      }
      if (!bbounds.empty()) {
        // Per-ALLOCATE bounds override the DECLARE extent (rules (89),(25)).
        // A single extent on a 1-D array is served; other shapes stay
        // diagnosed rather than silently sized wrong.
        if (!bsym->ty.isArray())
          d_.error(s->allocBase[i]->loc, "ALLOCATE bounds are only valid on an array", "(89)");
        else if (bsym->ty.dims.size() != 1)
          d_.error(s->allocBase[i]->loc,
                   "per-ALLOCATE bounds for a multi-axis BASED array are not implemented "
                   "in this stage",
                   "(89)");
        else if (bbounds.size() != 1)
          d_.error(s->allocBase[i]->loc,
                   "ALLOCATE of '" + s->allocBase[i]->name + "' takes 1 bound, " +
                       std::to_string(bbounds.size()) + " given",
                   "(89)");
        else if (bbounds[0].lb)
          d_.error(s->allocBase[i]->loc, "ALLOCATE lb:ub bounds are not implemented in this stage",
                   "(89)");
        else if (bbounds[0].star)
          d_.error(s->allocBase[i]->loc,
                   "ALLOCATE (*) of BASED storage is not implemented in this stage", "(89)");
        else
          // Served: the live extent comes from this ALLOCATE, so mark the axis
          // dynamic for references and the array built-ins.
          bsym->ty.dims[0].dyn = true;
      } else if (bsym->ty.isArray()) {
        // A `(*)` BASED array has no DECLARE extent: every ALLOCATE needs one.
        bool anyAdj = false;
        for (const auto& d : bsym->ty.dims)
          if (d.adj)
            anyAdj = true;
        if (anyAdj)
          d_.error(s->allocBase[i]->loc, "ALLOCATE of (*) needs extent(s): ALLOCATE x (n[, ...])",
                   "(89)");
      }
      // The IN ( area ) option (rule (88)): the block is allocated from the
      // named AREA region; the reference must name an AREA variable.
      Expr* areaE = (i < s->allocArea.size()) ? s->allocArea[i].get() : nullptr;
      if (areaE) {
        typeExpr(areaE, sc, p);
        if (!isAreaRef(areaE))
          d_.error(areaE->loc,
                   areaE->ty.isArea()
                       ? "an AREA array names one region only through a subscript, e.g. ar(1)"
                       : "the IN target of ALLOCATE must be an AREA variable",
                   "(88)");
      }
      // BASED without SET is served with IN ( area ), or with an OFFSET locator
      // whose declaration names the default area (ADR-317): the block address
      // lands in the based variable's own locator. A plain heap ALLOCATE of
      // BASED storage still requires SET.
      if (i >= s->allocSet.size() || !s->allocSet[i]) {
        if (!areaE && bsym->basedBase && bsym->basedBase->ty.isOffset() &&
            !bsym->basedBase->ty.isArray() && bsym->basedBase->offsetArea)
          areaE =
              setImplicitArea(s->allocArea, i, bsym->basedBase->offsetArea, s->allocBase[i]->loc);
        if (!areaE || bsym->basedNoPtr) {
          if (!bsym->basedNoPtr && bsym->basedBase && bsym->basedBase->ty.isOffset() &&
              !bsym->basedBase->ty.isArray())
            d_.error(s->allocBase[i]->loc,
                     "ALLOCATE of an OFFSET-based variable without IN requires the offset to be "
                     "declared with an AREA",
                     "(88)");
          else
            d_.error(s->allocBase[i]->loc,
                     "ALLOCATE of BASED storage requires the SET ( reference ) option", "(88)");
        }
      } else {
        typeExpr(s->allocSet[i].get(), sc, p);
        // The SET target is any assignable locator reference: a scalar
        // variable, an array element, or a member (rule (88)).
        const Expr* tgt = s->allocSet[i].get();
        const bool assignable = tgt->kind == Expr::VarRef || tgt->kind == Expr::Subscript;
        const bool scalarLoc = !tgt->ty.isArray() && (tgt->ty.isPointer() || tgt->ty.isOffset());
        if (!assignable || !scalarLoc)
          d_.error(tgt->loc,
                   "the SET target of ALLOCATE must be a POINTER or OFFSET variable or element",
                   "(88)");
        // An OFFSET target has no heap meaning: without IN the block comes
        // from the AREA the offset was declared with (ADR-317).
        else if (tgt->ty.isOffset() && !areaE) {
          if (tgt->sym && tgt->sym->offsetArea)
            areaE = setImplicitArea(s->allocArea, i, tgt->sym->offsetArea, tgt->loc);
          else if (!tgt->path.empty())
            d_.error(tgt->loc,
                     "an OFFSET member SET target without IN is not implemented in this stage",
                     "(88)");
          else
            d_.error(tgt->loc,
                     "an OFFSET SET target without IN requires the offset to be declared with an "
                     "AREA",
                     "(88)");
        }
      }
    }
    break;
  case Stmt::Free:
    // WS-K8 (ADR-257): a FREE pops the generation, so it is a touch too.
    for (const auto& fb : s->freeBase)
      if (fb && fb->sym && fb->sym->controlled)
        noteCtlTouch(fb->sym, p, false, false);
    // FREE (rule 90): free the storage of each based variable, addressed either
    // by an explicit locator pointer or by the variable's own BASED pointer,
    // optionally returning the block to an AREA ( IN ( area ) ).
    for (size_t i = 0; i < s->freeBase.size(); ++i) {
      Expr* f = s->freeBase[i].get();
      // rule (90): `FREE [reference ->] identifier` frees the based variable
      // named by the trailing identifier, so a subscripted name or a member
      // path names storage, not the variable to free.
      if (f->kind != Expr::VarRef || !f->path.empty()) {
        d_.error(f->loc, "FREE requires a based variable name", "(90)");
        continue;
      }
      typeExpr(f, sc, p);
      Symbol* bsym = f->sym;
      if (bsym && bsym->controlled) {
        // CONTROLLED FREE (rule 90, ADR-140): the plain form pops a
        // generation; a locator has no stack meaning and stays diagnosed.
        if (f->locPtr)
          d_.error(f->loc, "a locator FREE of CONTROLLED storage is not implemented", "(90)");
        if (i < s->freeArea.size() && s->freeArea[i])
          d_.error(s->freeArea[i]->loc,
                   "FREE ... IN ( AREA ) of CONTROLLED storage is not "
                   "implemented in this stage",
                   "(90)");
        continue;
      }
      if (!bsym || (!bsym->isBased() && !bsym->controlled && !f->locPtr))
        d_.error(f->loc, "'" + f->name + "' is not a BASED variable; FREE requires based storage",
                 "(90)");
      if (f->locPtr &&
          ((!f->locPtr->ty.isPointer() && !f->locPtr->ty.isOffset()) || f->locPtr->ty.isArray()))
        d_.error(f->locPtr->loc, "the locator of '->' in FREE must be a POINTER or OFFSET", "(90)");
      // IN ( area ) (rule (90)): return the block to the named AREA region.
      // Without IN, an OFFSET locator or the based variable's own OFFSET base
      // supplies its declared AREA as the default; a POINTER keeps the heap
      // FREE (ADR-317).
      Expr* areaE = (i < s->freeArea.size()) ? s->freeArea[i].get() : nullptr;
      if (areaE) {
        typeExpr(areaE, sc, p);
        if (!isAreaRef(areaE))
          d_.error(areaE->loc,
                   areaE->ty.isArea()
                       ? "an AREA array names one region only through a subscript, e.g. ar(1)"
                       : "the IN target of FREE must be an AREA variable",
                   "(90)");
      } else {
        const Type* offTy = nullptr;
        Symbol* offSym = nullptr;
        const Expr* offExpr = nullptr;
        if (f->locPtr) {
          offTy = &f->locPtr->ty;
          offSym = f->locPtr->sym;
          offExpr = f->locPtr.get();
        } else if (bsym && bsym->basedBase) {
          offTy = &bsym->basedBase->ty;
          offSym = bsym->basedBase;
        }
        if (offTy && offTy->isOffset() && !offTy->isArray()) {
          if (offSym && offSym->offsetArea)
            setImplicitArea(s->freeArea, i, offSym->offsetArea, offExpr ? offExpr->loc : f->loc);
          else if (offExpr && !offExpr->path.empty())
            d_.error(offExpr->loc,
                     "FREE of an OFFSET member without IN is not implemented in this stage",
                     "(90)");
          else
            d_.error(offExpr ? offExpr->loc : f->loc,
                     "FREE of an OFFSET without IN requires the offset to be declared with an "
                     "AREA",
                     "(90)");
        }
      }
    }
    break;
  case Stmt::Open:
  case Stmt::Close:
    // OPEN/CLOSE FILE ( f ) (rules 100-103): f must be a declared FILE variable.
    checkFileTarget(s, sc);
    // Propagate the open organisation to the file symbol so record I/O can check it.
    if (s->kind == Stmt::Open && s->fileSym) {
      s->fileSym->openRecord = s->openRecord;
      s->fileSym->openKeyed = s->openKeyed;
      s->fileSym->openDirect = s->openDirect;
      s->fileSym->openBackwards = s->openBackwards;
    }
    if (s->kind == Stmt::Open) {
      // OPEN options (rule (101)): IDENT/LINESIZE/PAGESIZE take expressions.
      if (s->openIdent)
        typeExpr(s->openIdent.get(), sc, p); // any scalar type, converted to CHAR for label
      if (s->openLinesize) {
        typeExpr(s->openLinesize.get(), sc, p);
        if (!s->openLinesize->ty.isFixed())
          d_.error(s->openLinesize->loc, "LINESIZE expression must be numeric", "(101)");
      }
      if (s->openPagesize) {
        typeExpr(s->openPagesize.get(), sc, p);
        if (!s->openPagesize->ty.isFixed())
          d_.error(s->openPagesize->loc, "PAGESIZE expression must be numeric", "(101)");
      }
      // RECSIZE/BLKSIZE (rule (101)): implementation-defined record block
      // sizing, parsed for side effects with no runtime effect.
      for (auto& rs : s->openRecordSizeNoops)
        typeExpr(rs.get(), sc, p);

      // Validate combinations (rule 101)
      // LINESIZE: only for STREAM/PRINT output files
      // OUTPUT without RECORD = STREAM OUTPUT
      // PRINT = STREAM PRINT (filePrint)
      // STREAM = STREAM
      // INPUT without RECORD = STREAM INPUT
      // RECORD = RECORD (not STREAM)
      bool isRecord = s->openRecord;
      // PRINT can be given on the DECLARE (the FILE variable's own PRINT
      // attribute) or on the OPEN statement itself; either makes the file a
      // formatted stream.
      bool isPrint = (s->fileSym && s->fileSym->filePrint) || s->openPrint;
      bool isStream = false;
      if (isRecord) {
        isStream = false;
      } else if (isPrint) {
        isStream = true;
      } else if (s->openInput) {
        isStream = true;
      } else {
        // OUTPUT or default without RECORD = STREAM
        isStream = true;
      }

      if (s->openLinesize && !isStream && !isPrint) {
        d_.error(s->openLinesize->loc, "LINESIZE only valid for STREAM or PRINT files", "(101)");
      }
      if (s->openPagesize && !isPrint) {
        d_.error(s->openPagesize->loc, "PAGESIZE only valid for PRINT files", "(101)");
      }
      // IDENT: no restriction (implementation-dependent)
    }
    if (s->kind == Stmt::Close) {
      // CLOSE options (rule (103)): IDENT takes an expression.
      if (s->closeIdent)
        typeExpr(s->closeIdent.get(), sc, p); // any scalar type, converted to CHAR for label
    }
    break;
  case Stmt::Goto:
    // Direct GO TO label: target must be a label in this procedure (rules (64),(77)).
    // Indirect GO TO (expr): operand is a LABEL value, skip the label check.
    if (s->gotoTarget) {
      typeExpr(s->gotoTarget.get(), sc, p);
      if (!s->gotoTarget->ty.isVoid() && !s->gotoTarget->ty.isLabel())
        d_.error(s->gotoTarget->loc, "the GO TO operand must be a LABEL value", "(77)");
    } else if (procLabels_.find(s->name) == procLabels_.end()) {
      // GO TO label-variable (rule (77)): a LABEL variable used without the
      // parenthesized form is IBM's documented spelling of the indirect jump.
      Symbol* sym = lookup(sc, s->name);
      if (sym && (sym->kind == Symbol::Var || sym->kind == Symbol::Param) && sym->ty.isLabel()) {
        auto target = std::make_unique<Expr>();
        target->kind = Expr::VarRef;
        target->name = s->name;
        target->loc = s->loc;
        s->gotoTarget = std::move(target);
        typeExpr(s->gotoTarget.get(), sc, p);
        s->name.clear();
        break;
      }
      // IBM (77)/(91): an ON-unit may GO TO a label in an enclosing procedure.
      bool inEnclosing = false;
      for (Proc* ap = p ? p->parent : nullptr; ap && !inEnclosing; ap = ap->parent) {
        auto scanTree = [&](auto& self, const StmtP& st) -> bool {
          if (!st)
            return false;
          for (const auto& l : st->labels)
            if (l == s->name)
              return true;
          if (self(self, st->thenS) || self(self, st->elseS) || self(self, st->unit))
            return true;
          for (const auto& ch : st->body)
            if (self(self, ch))
              return true;
          return false;
        };
        for (const auto& st : ap->body)
          if (scanTree(scanTree, st)) { inEnclosing = true; break; }
      }
      if (inEnclosing && inUnit_ > 0) {
        s->nonLocalGoto = true;
        s->gotoLabelId = 1;
        break;
      }
      d_.error(s->loc, "'" + s->name + "' is not a label in this procedure", "(77)");
      break;
    } else {
      {
        auto lc = labelBeginChains_.find(s->name);
        if (lc != labelBeginChains_.end()) {
          const std::vector<const Stmt*>& target = lc->second;
          if (target.size() > curBeginChain_.size() ||
              !std::equal(target.begin(), target.end(), curBeginChain_.begin()))
            d_.error(s->loc, "GO TO into an inactive block is not allowed", "(77)");
        }
      }
    }
    break;
  case Stmt::On:
    // Rules (91),(94),(97),(99): ERROR, a fixed condition, ENDFILE(file) or
    // UNDEFINEDFILE(file), or a programmer-named condition; the unit body only
    // needs typing plus the establishing-frame checks.
    s->condKey = isFileCondName(s->condName) ? resolveFileCondKey(s, sc) : resolveCondKey(s, sc);
    if (!s->isSystem && s->unit) {
      unitCondKeys_.push_back(s->condKey);
      ++inUnit_;
      checkStmt(s->unit.get(), sc, p);
      checkOnUnit(s, p);
      --inUnit_;
      unitCondKeys_.pop_back();
    }
    break;
  case Stmt::Revert:
    // A REVERT with no established handler is a no-op reverting to SYSTEM.
    s->condKey = isFileCondName(s->condName) ? resolveFileCondKey(s, sc) : resolveCondKey(s, sc);
    break;
  case Stmt::Signal:
    if (s->resignal) {
      if (unitCondKeys_.empty()) {
        d_.error(s->loc, "RESIGNAL is only valid inside an ON-unit", "(91)");
      } else {
        s->condKey = unitCondKeys_.back();
        if (s->oncodeExpr)
          typeExpr(s->oncodeExpr.get(), sc, p);
      }
      break;
    }
    // Rule (97): the file conditions are raised by the runtime, never by SIGNAL.
    if (s->condName == "ENDFILE") {
      d_.error(s->loc, "SIGNAL ENDFILE is not allowed; the condition is raised by READ", "(93)");
      break;
    }
    if (s->condName == "UNDEFINEDFILE") {
      d_.error(s->loc, "SIGNAL UNDEFINEDFILE is not allowed; the condition is raised by OPEN",
               "(93)");
      break;
    }
    s->condKey = resolveCondKey(s, sc);
    // SIGNAL ... SET ONCODE(expr) (rule (93)): the code is numeric.
    if (s->oncodeExpr) {
      typeExpr(s->oncodeExpr.get(), sc, p);
      if (!s->oncodeExpr->ty.isVoid() && !s->oncodeExpr->ty.isNumeric())
        d_.error(s->oncodeExpr->loc, "SET ONCODE requires a numeric code expression", "(93)");
    }
    break;
  }
  return nullptr;
}

// The STRING ( reference ) stream option (rule 105): the target must be a
// NONVARYING CHARACTER variable, and PAGE/SKIP are stream-only, meaningless
// against a string sink/source.
// Extension (ADR-114): register a DEFINE ALIAS type in scope.
void Sema::defineAlias(Scope* sc, const std::string& name, const Type& ty, SourceLoc loc) {
  if (sc->aliases.count(name))
    d_.error(loc, "'" + name + "' is already declared in this block (ADR-114)", "");
  else
    sc->aliases[name] = ty;
}

void Sema::defineOrdinal(Scope* sc, Stmt* st, SourceLoc loc, Proc* p) {
  if (!st)
    return;
  if (sc->ordinals.count(st->name)) {
    d_.error(loc, "'" + st->name + "' is already declared in this block (ADR-404)", "");
    return;
  }
  if (st->ordinalMembers.empty()) {
    d_.error(loc, "DEFINE ORDINAL requires at least one member (ADR-404)", "");
    return;
  }
  // Evaluate member values (restricted integer constants).
  std::vector<long long> vals;
  vals.reserve(st->ordinalMembers.size());
  bool anyNeg = false;
  long long mn = 0, mx = 0;
  bool firstVal = true;
  for (size_t i = 0; i < st->ordinalMembers.size(); ++i) {
    Expr* v = st->ordinalMemberValues[i].get();
    long long value = 0;
    if (v) {
      // Accept integer literals and a leading unary sign.
      if (v->kind == Expr::IntLit) {
        value = v->ival;
      } else if (v->kind == Expr::Unary && v->a &&
                 (v->op == Tok::Minus || v->op == Tok::Plus)) {
        if (v->a->kind != Expr::IntLit) {
          d_.error(v->loc, "ordinal VALUE must be an integer constant (ADR-404)", "");
          value = 0;
        } else {
          value = v->a->ival;
          if (v->op == Tok::Minus)
            value = -value;
        }
      } else {
        d_.error(v->loc, "ordinal VALUE must be an integer constant (ADR-404)", "");
      }
    } else {
      if (i == 0)
        value = 0;
      else
        value = vals.back() + 1;
    }
    // strict increasing
    if (!firstVal && !(value > vals.back())) {
      d_.error(loc, "ordinal values must be strictly increasing (ADR-404)", "");
    }
    vals.push_back(value);
    if (firstVal) {
      mn = mx = value;
      firstVal = false;
    } else {
      if (value < mn)
        mn = value;
      if (value > mx)
        mx = value;
    }
    if (value < 0)
      anyNeg = true;
    // Store the (possibly synthesized) constant expression for codegen.
    if (!st->ordinalMemberValues[i]) {
      auto lit = std::make_unique<Expr>();
      lit->kind = Expr::IntLit;
      lit->loc = loc;
      lit->ival = value;
      lit->wideIval = pli_from_i64(value);
      st->ordinalMemberValues[i] = std::move(lit);
    }
  }
  // Duplicate member names.
  std::set<std::string> seen;
  for (const auto& m : st->ordinalMembers) {
    if (!seen.insert(m).second)
      d_.error(loc, "duplicate ordinal member '" + m + "' (ADR-404)", "");
  }

  bool unsignedType = st->ordinalUnsigned;
  if (!st->ordinalSignedSpecified && !anyNeg)
    unsignedType = true;
  if (anyNeg)
    unsignedType = false;

  int prec = st->ordinalPrec;
  if (prec <= 0) {
    if (unsignedType) {
      // bits to represent mx
      int bits = 1;
      unsigned long long v = (mx < 0) ? 0ULL : (unsigned long long)mx;
      while (v > 0 && bits < 127) {
        v >>= 1;
        ++bits;
      }
      if (mx == 0)
        bits = 1;
      prec = bits;
      if (prec < 1)
        prec = 1;
    } else {
      long long a = mn < 0 ? -mn : mn;
      long long b = mx;
      if (b < 0)
        b = 0;
      int bits = 1; // sign
      unsigned long long v = (unsigned long long)std::max(a, b + 1);
      while (v > 0 && bits < 127) {
        v >>= 1;
        ++bits;
      }
      prec = bits;
      if (prec < 2)
        prec = 2;
    }
  }
  if (prec < 1)
    prec = 1;
  if (prec > 127)
    prec = 127;

  Type t = Type::fixedBin(prec, 0);
  t.ordinal = true;
  t.ordinalName = st->name;
  sc->ordinals[st->name] = t;

  bool isStatic = (p == nullptr);
  for (size_t i = 0; i < st->ordinalMembers.size(); ++i) {
    Symbol* sym = declare(sc, st->ordinalMembers[i], t, loc, Symbol::Var, isStatic);
    if (sym) {
      sym->isValue = true;
      sym->initExpr = st->ordinalMemberValues[i].get();
      if (!isStatic && p)
        p->localSyms.push_back(sym);
      if (isStatic)
        sym->isStatic = true;
    }
  }
}

// Extension (ADR-108): a VALUE named constant keeps its storage but no
// statement may receive a value into it.
void Sema::checkValueTarget(Expr* t) {
  if (t && t->kind == Expr::VarRef && t->sym && t->sym->isValue)
    d_.error(t->loc, "cannot assign to the VALUE constant '" + t->sym->name + "' (ADR-108)", "");
}

void Sema::checkStringTarget(Stmt* s, Scope* sc, Proc* p, bool isGet) {
  if (!s->stringTarget)
    return;
  typeExpr(s->stringTarget.get(), sc, p);
  Expr* t = s->stringTarget.get();
  if (t->kind != Expr::VarRef || !t->sym || t->sym->kind == Symbol::ProcName)
    d_.error(t->loc, "the STRING option requires a character variable", "(105)");
  else if (!t->ty.isChar())
    d_.error(t->loc, "the STRING option requires a CHARACTER variable", "(105)");
  else if (isGet && t->ty.varying)
    d_.error(t->loc, "GET STRING requires a NONVARYING CHARACTER variable", "(105)");
  else if (!isGet)
    checkValueTarget(t); // PUT STRING formats into its target (ADR-108)
  if (s->page || s->skip)
    d_.error(s->loc, "PAGE/SKIP cannot be combined with the STRING option", "(105)");
}

// The FILE ( f ) stream option (rule 105) and OPEN/CLOSE FILE ( f ) (rules
// 100-103): f must be a declared FILE variable. FILE and STRING are mutually
// exclusive stream targets. Resolves s->fileIdent to s->fileSym.
void Sema::checkFileTarget(Stmt* s, Scope* sc) {
  if (s->fileIdent.empty())
    return;
  Symbol* sym = lookup(sc, s->fileIdent);
  if (!sym || sym->kind == Symbol::ProcName || !sym->fileAttr) {
    d_.error(s->loc, "'" + s->fileIdent + "' is not a FILE variable", "(105)");
    return;
  }
  s->fileSym = sym;
  if (s->stringTarget)
    d_.error(s->loc, "the FILE and STRING options cannot be combined", "(105)");
}

// Deep-copy one format width/decimals tree for R splicing (rule (55)).
static ExprP cloneFmtExpr(const Expr* e) {
  if (!e)
    return nullptr;
  auto c = std::make_unique<Expr>();
  c->kind = e->kind;
  c->loc = e->loc;
  c->ty = e->ty;
  c->ival = e->ival;
  c->wideIval = e->wideIval;
  c->fval = e->fval;
  c->decScale = e->decScale;
  c->decPrec = e->decPrec;
  c->sval = e->sval;
  c->name = e->name;
  c->path = e->path;
  c->memberPath = e->memberPath;
  c->sym = e->sym;
  if (e->locPtr)
    c->locPtr = cloneFmtExpr(e->locPtr.get());
  c->op = e->op;
  if (e->a)
    c->a = cloneFmtExpr(e->a.get());
  if (e->b)
    c->b = cloneFmtExpr(e->b.get());
  for (const auto& a : e->args)
    c->args.push_back(cloneFmtExpr(a.get()));
  return c;
}

static FormatItem cloneFmtItem(const FormatItem& f) {
  FormatItem c;
  c.kind = f.kind;
  c.w = cloneFmtExpr(f.w.get());
  c.d = cloneFmtExpr(f.d.get());
  c.s = cloneFmtExpr(f.s.get());
  c.pic = f.pic;
  c.remote = f.remote;
  for (const auto& sb : f.subs)
    c.subs.push_back(cloneFmtItem(sb));
  c.count = cloneFmtExpr(f.count.get());
  for (const auto& it : f.items)
    c.items.push_back(cloneFmtItem(it));
  return c;
}

// Splice R(label) items with the referenced FORMAT lists (rules (44),(55)).
// Nested R references expand recursively; cycles and unknown labels are
// diagnosed, never silently dropped. Expanded items are deep copies so the
// EDIT statement owns its expressions for typing.
bool Sema::expandRemoteFormats(std::vector<FormatItem>& fmts, SourceLoc loc) {
  std::unordered_set<std::string> active;
  std::function<bool(std::vector<FormatItem>&, int)> expand = [&](std::vector<FormatItem>& list,
                                                                  int depth) -> bool {
    if (depth > 16) {
      d_.error(loc, "remote format nesting too deep (possible R cycle)", "(55)");
      return false;
    }
    std::vector<FormatItem> out;
    for (auto& f : list) {
      if (f.kind != FormatItem::Remote) {
        if (f.kind == FormatItem::Repeat) {
          FormatItem copy = cloneFmtItem(f);
          if (!expand(copy.items, depth))
            return false;
          out.push_back(std::move(copy));
        } else {
          out.push_back(cloneFmtItem(f));
        }
        continue;
      }
      auto it = formatMap_.find(f.remote);
      if (it == formatMap_.end()) {
        d_.error(loc, "R('" + f.remote + "') does not name a FORMAT statement", "(55)");
        return false;
      }
      if (!active.insert(f.remote).second) {
        d_.error(loc, "remote format cycle through '" + f.remote + "'", "(55)");
        return false;
      }
      std::vector<FormatItem> inner;
      for (auto& g : it->second->formats)
        inner.push_back(cloneFmtItem(g));
      if (!expand(inner, depth + 1))
        return false;
      for (auto& g : inner)
        out.push_back(std::move(g));
      active.erase(f.remote);
    }
    list = std::move(out);
    return true;
  };
  return expand(fmts, 0);
}

// Edit-directed transmission (rule (108)): type the format widths/decimals and
// the data items, then pair each data item with its data (A/B/C/F/E) format,
// skipping the control formats (X/SKIP/PAGE/LINE/COLUMN) that act without
// consuming data. For GET the paired item must be an assignable reference of
// a format-compatible type.
void Sema::checkEditFormats(Stmt* s, Scope* sc, Proc* p, bool isGet) {
  // Remote formats splice before typing so the copies are typed here.
  if (!expandRemoteFormats(s->formats, s->loc))
    return;
  for (auto& it : s->items)
    typeExpr(it.get(), sc, p);
  for (auto& it : s->items)
    if (it->kind == Expr::PutIter && (isGet || s->items.size() != 1)) {
      d_.error(it->loc, "an iterative EDIT datalist must be the sole PUT EDIT item in this stage",
               "(111)");
      return;
    }
  // First pass: type all format items including nested Repeat groups.
  std::function<void(std::vector<FormatItem>&)> typeFormats = [&](std::vector<FormatItem>& fmts) {
    for (auto& f : fmts) {
      typeExpr(f.w.get(), sc, p);
      typeExpr(f.d.get(), sc, p);
      typeExpr(f.s.get(), sc, p);
      for (auto& sb : f.subs) {
        typeExpr(sb.w.get(), sc, p);
        typeExpr(sb.d.get(), sc, p);
        typeExpr(sb.s.get(), sc, p);
      }
      if (f.kind == FormatItem::Repeat) {
        typeExpr(f.count.get(), sc, p);
        // The repetition count must be an integer-compatible scalar (rule
        // 47): not merely numeric. A FIXED DECIMAL with a fractional scale
        // (1.5) is numeric but names no whole number of repetitions.
        if (f.count && !f.count->ty.isVoid()) {
          const Type& ct = f.count->ty;
          bool integerish = ct.isNumeric() && (!ct.isFixed() || ct.scale == 0);
          if (!integerish)
            d_.error(f.count->loc, "a format iteration count must be an integer expression",
                     "(47)");
        }
        // A nonpositive count skips the group (Y33-6003-0 §4.7 lines
        // 15675-15690: "if the value is zero or negative, the format item is
        // skipped"), so a negative count is not an error.
        typeFormats(f.items);
      }
      // An F/E scale factor (rule (50)) is a numeric expression evaluated for
      // its effects; formatting itself uses (w,d).
      if (f.s && !f.s->ty.isNumeric() && !f.s->ty.isVoid())
        d_.error(f.s->loc, "a scale factor on an F/E format must be numeric", "(50)");
    }
  };
  typeFormats(s->formats);
  // Aggregate items transmit element-wise; expansion runs before format
  // pairing so EDIT counts line up.
  if (!expandAggregateItems(s, sc, p, isGet))
    return;
  size_t dataIdx = 0;
  // Second pass: pair data formats with data items, skipping control formats
  // and Repeat groups (which expand at runtime).
  std::function<void(std::vector<FormatItem>&, size_t&)> pairFormats =
      [&](std::vector<FormatItem>& fmts, size_t& dataIdx) {
        for (auto& f : fmts) {
          if (f.kind == FormatItem::X || f.kind == FormatItem::Skip || f.kind == FormatItem::Page ||
              f.kind == FormatItem::Line || f.kind == FormatItem::Column)
            continue; // a control format consumes no data item
          if (f.kind == FormatItem::Remote) {
            d_.error(s->loc, "unexpanded remote format R (internal)", "(55)");
            continue;
          }
          if (f.kind == FormatItem::Repeat) {
            size_t savedDi = dataIdx;
            pairFormats(f.items, dataIdx);
            dataIdx = savedDi;
            continue;
          }
          if (dataIdx >= s->items.size()) {
            d_.error(s->loc, "more data formats than data items in EDIT", "(108)");
            break;
          }
          Expr* it = s->items[dataIdx].get();
          if (f.kind == FormatItem::A && !it->ty.isChar())
            d_.error(it->loc, "an A format requires a CHARACTER item", "(52)");
          else if (f.kind == FormatItem::B && !it->ty.isBit())
            d_.error(it->loc, "a B format requires a BIT item", "(52)");
          else if (f.kind == FormatItem::C && !it->ty.isComplex())
            d_.error(it->loc, "a C format requires a COMPLEX item", "(51)");
          else if ((f.kind == FormatItem::F || f.kind == FormatItem::E) && !it->ty.isNumeric()) {
            const char* letter = f.kind == FormatItem::F ? "F" : "E";
            const char* rule = f.kind == FormatItem::F ? "(50)" : "(53)";
            d_.error(it->loc, "an " + std::string(letter) + " format requires a numeric item",
                     rule);
          }
          if (f.kind == FormatItem::P && isGet) {
            validatePictureFormat(f, it, isGet, false);
          } else if (f.kind == FormatItem::P && it->ty.isNumeric()) {
            validatePictureFormat(f, it, isGet, false);
          } else if (f.kind == FormatItem::P) {
            d_.error(it->loc, "a P format requires a numeric item", "(53)");
          }
          // C(real[,real]) may hold a P picture part (rule (51)); validate it as a
          // numeric complex part.
          if (f.kind == FormatItem::C) {
            for (auto& sb : f.subs)
              if (sb.kind == FormatItem::P)
                validatePictureFormat(sb, it, isGet, true);
          }
          if (isGet) {
            if (it->ty.isChar() && !it->ty.picture.empty() && f.kind != FormatItem::P)
              d_.error(it->loc, "GET EDIT of a PICTURE variable is not implemented in this stage",
                       "(53)");
            bool ref = (it->kind == Expr::VarRef && it->sym && it->sym->kind != Symbol::ProcName) ||
                       it->kind == Expr::Subscript;
            if (!ref)
              d_.error(it->loc, "GET EDIT item must be a variable to receive the value", "(110)");
            else if (it->ty.isStruct())
              d_.error(it->loc, "a whole structure cannot be read with GET EDIT in this stage",
                       "(110)");
            else
              checkValueTarget(it); // VALUE constants cannot receive values (ADR-108)
          } else if (it->ty.isVoid()) {
            d_.error(it->loc, "invalid data list item", "(110)");
          }
          ++dataIdx;
        }
      };
  pairFormats(s->formats, dataIdx);
  size_t dataFormats = 0;
  bool hasRepeat = false;
  std::function<void(std::vector<FormatItem>&)> countDataFormats =
      [&](std::vector<FormatItem>& fmts) {
        for (auto& f : fmts) {
          if (f.kind == FormatItem::A || f.kind == FormatItem::B || f.kind == FormatItem::C ||
              f.kind == FormatItem::F || f.kind == FormatItem::E || f.kind == FormatItem::P)
            ++dataFormats;
          else if (f.kind == FormatItem::Repeat) {
            hasRepeat = true;
            countDataFormats(f.items);
          }
        }
      };
  countDataFormats(s->formats);
  if (!hasRepeat && dataFormats < s->items.size())
    d_.error(s->loc, "more data items than data formats in EDIT", "(108)");
}

// A constant subscript is range-checked at compile time (SUBSCRIPTRANGE, rule
// (126)); a runtime index is left to the generated bounds check in IRGen.
// Each constant subscript is checked against its own axis (rules (12),(13)).

// WS-K8 (ADR-257): note that this procedure changes the variable's
// generation, and whether the allocation used the declared extent.
void Sema::validatePictureFormat(FormatItem& f, Expr* it, bool isGet, bool complexPart) {
  const pli::PictureSpec spec = pli::classifyPicture(f.pic);
  const bool targetIsPicture = it->ty.isChar() && !it->ty.picture.empty();
  const bool numericTarget = it->ty.isNumeric() || complexPart;
  if (isGet) {
    if (spec.badChar) {
      d_.error(f.w ? f.w->loc : it->loc,
               "picture character '" + std::string(1, spec.badChar) + "' is not in a picture class",
               "(148)");
    } else if (spec.binary) {
      d_.error(f.w ? f.w->loc : it->loc,
               "binary PICTURE digit elements 1, 2 and 3 are not implemented in this stage",
               "(148)");
    } else if (spec.sterling) {
      if (!spec.valid || spec.width <= 0)
        d_.error(f.w ? f.w->loc : it->loc, "invalid sterling PICTURE format", "(53)");
      else if (spec.intDigits > 18)
        d_.error(it->loc,
                 "sterling P input with more than 18 digit positions is not implemented in "
                 "this stage",
                 "(53)");
      else {
        for (char c : spec.expanded) {
          if (std::string("GHMPB./9Z").find(c) == std::string::npos) {
            d_.error(it->loc,
                     std::string("sterling P input does not support the picture character '") + c +
                         "' in this stage",
                     "(53)");
            break;
          }
        }
      }
    } else if (!spec.valid || spec.width <= 0 || !spec.numeric || spec.hasScale) {
      d_.error(f.w ? f.w->loc : it->loc, "invalid PICTURE format for input", "(53)");
    } else if (spec.width > 127) {
      d_.error(it->loc, "P input wider than 127 positions is not implemented in this stage",
               "(53)");
    } else if (spec.intDigits + spec.fracDigits > 38) {
      d_.error(it->loc,
               "P input with more than 38 digit positions is not implemented in this stage",
               "(53)");
    } else {
      for (char c : spec.expanded) {
        if (std::string("9ZV.,+-S CRDTIB/$*YEK").find(c) == std::string::npos) {
          d_.error(it->loc,
                   std::string("P input does not support the picture character '") + c +
                       "' in this stage",
                   "(53)");
          break;
        }
      }
    }
    if (!numericTarget && !targetIsPicture)
      d_.error(it->loc, "an input P format requires a numeric or PICTURE item", "(53)");
    // Complex parts are doubles; wide/sterling conversions are not meaningful there.
    if (complexPart && (spec.sterling || spec.intDigits + spec.fracDigits > 18)) {
      d_.error(it->loc, "sterling or wide P inside C input is not implemented in this stage",
               "(53)");
    }
  } else {
    if (spec.badChar) {
      d_.error(f.w ? f.w->loc : it->loc,
               "picture character '" + std::string(1, spec.badChar) + "' is not in a picture class",
               "(148)");
    } else if (spec.binary) {
      d_.error(f.w ? f.w->loc : it->loc,
               "binary PICTURE digit elements 1, 2 and 3 are not implemented in this stage",
               "(148)");
    } else if (spec.sterling && (!spec.valid || spec.width <= 0)) {
      d_.error(f.w ? f.w->loc : it->loc, "invalid sterling PICTURE format", "(53)");
    } else if (!complexPart && spec.sterling &&
               (it->ty.scale != 0 || (it->ty.k == TK::FixedDec && it->ty.intBits() == 128))) {
      d_.error(it->loc, "sterling PICTURE output requires a non-wide whole-pence value", "(53)");
    } else if (!complexPart && it->ty.k == TK::FixedBin && it->ty.scale > 0) {
      if (it->ty.scale >= 127)
        d_.error(it->loc, "PICTURE output of a scaled FIXED BINARY needs a scale below 127",
                 "(53)");
      else if (spec.valid && spec.fracDigits > 18)
        d_.error(it->loc,
                 "PICTURE output of a scaled FIXED BINARY supports at most 18 "
                 "fractional positions",
                 "(53)");
    }
  }
}

void Sema::noteCtlTouch(Symbol* sym, Proc* p, bool extentDiffers, bool starReuse) {
  if (!sym || !sym->controlled)
    return;
  CtlTouch& t = ctlTouches_[sym];
  if (p)
    t.procs.insert(p);
  if (extentDiffers)
    t.extentDiffers = true;
  if (starReuse)
    t.starReuse = true;
}

// WS-K8 (ADR-257): decide which CONTROLLED variables the compiler can
// address directly. A direct address is a slot holding the current
// generation's pointer, refreshed at every allocation and free; the length
// is then the declared extent, a compile-time constant.
//
// The conditions, all of which must hold:
//  - the element type is numeric and the extent is static — the character
//    and VARYING paths need the live length for other reasons;
//  - the variable is not a package variable (ADR-109) and nothing is BASED
//    on it, so its address is only ever the generation's own;
//  - every ALLOCATE and FREE of it is in the procedure that declares it — a
//    nested procedure may ALLOCATE an enclosing procedure's CONTROLLED
//    variable, and then the compiler would not see the generation change;
//  - every ALLOCATE of it uses the declared extent (no '*' reuse, no other
//    bound), so the live length is the declared one.
void Sema::markDirectCtl() {
  for (auto& kv : ctlTouches_) {
    Symbol* sym = kv.first;
    const CtlTouch& t = kv.second;
    if (!sym->controlled || sym->ctlDirect)
      continue;
    if (t.extentDiffers || t.starReuse)
      continue;
    // Every touch must be in the declaring procedure.
    if (!sym->owner)
      continue;
    bool sameProc = true;
    for (Proc* p : t.procs)
      if (p != sym->owner)
        sameProc = false;
    if (!sameProc)
      continue;
    // The type conditions: a numeric, statically bounded, rank-1 variable.
    const Type& ty = sym->ty;
    if (ty.isChar() || ty.isBit() || ty.isStruct() || ty.isPointer())
      continue;
    if (ty.isDynamic() || ty.dims.size() > 1)
      continue;
    if (!ty.isFixed())
      continue;
    if (ty.dims.size() == 1 && (ty.dims[0].dyn || ty.dims[0].lbDyn))
      continue;
    // A package variable's generation is program-lifetime (ADR-109).
    if (sym->owner->isPackage)
      continue;
    // Nothing BASED on it: such a base has its own allocation path.
    bool based = false;
    for (Symbol* other : storage()) {
      if (other && other->basedBase == sym) {
        based = true;
        break;
      }
    }
    if (based)
      continue;
    sym->ctlDirect = true;
  }
}

void Sema::checkSubscriptBounds(Expr* e, Symbol* arr) {
  checkSubscriptBoundsDims(e, arr->ty.dims, arr->name);
}

// A subscript must be of an integer type (rule 126, ADR-277): the value
// addresses an element, so it needs an integer to address with. FIXED BINARY
// with scale 0 is an integer type, and so is a FIXED DECIMAL with scale 0 —
// its stored value *is* the integer (an integer literal has that type here),
// so it is accepted. Anything else — a scaled FIXED (binary or decimal), a
// FLOAT, a CHARACTER — has no integer value: the compiler used to take the
// stored bits as the index, so a decimal subscript of 2.00 addressed element
// 200 of a three-element array.
static bool isIntegerSubscriptType(const Type& t) {
  return (t.k == TK::FixedBin || t.k == TK::FixedDec) && t.scale == 0;
}

void Sema::checkSubscriptTypes(Expr* e) {
  for (auto& a : e->args) {
    if (a->kind == Expr::Star)
      continue; // a cross-section axis marker (rule 126), not a value
    const Type& t = a->ty;
    if (t.isVoid())
      continue; // already diagnosed elsewhere
    if (isIntegerSubscriptType(t))
      continue;
    d_.error(a->loc, "a subscript must be of an integer type, not " + t.desc(), "(126)");
  }
}

void Sema::checkSubscriptBoundsDims(Expr* e, const std::vector<Dim>& dims,
                                    const std::string& name) {
  const size_t n = std::min(e->args.size(), dims.size());
  for (size_t k = 0; k < n; ++k) {
    Expr* idx = e->args[k].get();
    if (idx->kind != Expr::IntLit)
      continue;
    const Dim& d = dims[k];
    if (d.dyn) // a dynamic axis has no compile-time upper bound to check
      continue;
    long long v = idx->ival;
    if (v < d.lb || v > d.ub)
      d_.error(idx->loc,
               "subscript " + std::to_string(v) + " is out of bounds " + std::to_string(d.lb) +
                   ":" + std::to_string(d.ub) + " for array '" + name + "'",
               "(126)");
  }
}

const Type* Sema::resolveMemberPath(Expr* e, const Type& base) {
  const Type* cur = &base;
  e->memberPath.clear();
  for (const std::string& mname : e->path) {
    if (!cur->isStruct()) {
      d_.error(e->loc,
               "'" + e->name + "' is not a structure, so it cannot be qualified by '" + mname + "'",
               "(124)");
      return nullptr;
    }
    int m = -1;
    for (size_t k = 0; k < cur->members.size(); ++k)
      if (cur->members[k]->name == mname) {
        m = (int)k;
        break;
      }
    if (m < 0) {
      d_.error(e->loc, "structure '" + e->name + "' has no member '" + mname + "'", "(124)");
      return nullptr;
    }
    e->memberPath.push_back((unsigned)m);
    cur = &cur->members[m]->ty;
  }
  return cur;
}

void Sema::typeExpr(Expr* e, Scope* sc, Proc* p) {
  if (!e)
    return;
  switch (e->kind) {
  case Expr::IntLit: {
    // An integer constant is a fixed-point constant whose precision is its
    // digit count (rule 135): a value beyond i64 is genuinely wide (ADR-191)
    // and needs i128 storage like any DECIMAL(p>18). In-range values keep the
    // historical 15/5 precision tiers exactly.
    if (e->wideIval != pli_from_i64(e->ival)) {
      PliU128 u = pli_mag_s(e->wideIval);
      int digits = 0;
      do {
        pli_divmod10(&u);
        ++digits;
      } while (!pli_iszero_u(u));
      e->ty = Type::fixedDec(digits, 0);
    } else {
      e->ty = Type::fixedDec(e->ival > 99999 || e->ival < -99999 ? 15 : 5, 0);
    }
    if (e->ty.intBits() == 32 && (e->ival > 2147483647LL || e->ival < -2147483648LL))
      e->ty = Type::fixedBin(63, 0);
    break;
  }
  case Expr::DecLit:
    // A folded constant (ADR-240) carries the result type it was folded to;
    // a literal from the source keeps the type its digits describe.
    if (!e->folded)
      e->ty = Type::fixedDec(e->decPrec > 0 ? e->decPrec : 1, e->decScale);
    break;
  case Expr::FltLit:
    e->ty = Type::flt(6);
    break;
  case Expr::ComplexLit:
    e->ty = Type::complexTy();
    break;
  case Expr::CharLit:
    e->ty = Type::chr((int)e->sval.size());
    break;
  case Expr::BitLit:
    e->ty = Type::bit((int)std::max<size_t>(1, e->sval.size()));
    break;
  case Expr::Star:
    // A '*' subscript is a cross-section axis marker (rule 126), not a value;
    // its meaning is assigned by the enclosing subscript, so it stays void.
    e->ty = Type::voidTy();
    break;
  case Expr::TypeTag:
    // A ': ... :' designator (ADR-206/207/208) names a declaration or type
    // for an enquiry built-in; standing alone it is not a value. The Call
    // pre-pass above skips designator args, so reaching here means misuse.
    d_.error(e->loc, "a ': ... :' designator is only allowed in an enquiry built-in", "(123)");
    e->ty = Type::voidTy();
    break;
  case Expr::PutIter: {
    // A PUT LIST iterative datalist (rules (72),(73),(111)):
    //   ( expression DO control = from TO to [BY by] )
    // The control variable is resolved like a DO control variable (it may be
    // implicit), and the iterated expression carries the item's type: each
    // iteration transmits one value of that type.
    Symbol* ctl = lookup(sc, e->putIterVar);
    if (!ctl) {
      ctl = implicitDeclare(sc, e->putIterVar, e->loc, false);
      ctl->owner = p;
      p->localSyms.push_back(ctl); // implicit vars are AUTOMATIC storage
    }
    if (!ctl->ty.isNumeric() || ctl->ty.isArray())
      d_.error(e->loc,
               "the control variable of an iterative datalist must be arithmetic, found " +
                   ctl->ty.desc(),
               "(72)");
    if (ctl->isValue)
      d_.error(e->loc, "an iterative datalist cannot modify a VALUE constant", "(72)");
    if (ctl->ty.isFixed() && ctl->ty.scale != 0)
      d_.error(e->loc, "a scaled FIXED datalist control variable is not implemented", "(16)");
    noteStaticUse(p, ctl);
    e->sym = ctl;
    typeExpr(e->putIterExpr.get(), sc, p);
    typeExpr(e->putIterFrom.get(), sc, p);
    typeExpr(e->putIterTo.get(), sc, p);
    typeExpr(e->putIterBy.get(), sc, p);
    for (Expr* bound : {e->putIterFrom.get(), e->putIterTo.get(), e->putIterBy.get()})
      if (bound && (!bound->ty.isNumeric() || bound->ty.isArray()))
        d_.error(bound->loc, "an iterative datalist bound or step must be scalar arithmetic",
                 "(73)");
    ConstNum step;
    if (e->putIterBy && constNumOf(e->putIterBy.get(), step) && step.value == 0)
      d_.error(e->putIterBy->loc, "an iterative datalist step must not be zero", "(73)");
    if (e->putIterExpr && e->putIterExpr->kind == Expr::PutIter)
      d_.error(e->loc, "nested iterative datalists are not implemented in this stage", "(111)");
    if (e->putIterExpr && !e->putIterExpr->ty.isNumeric() && !e->putIterExpr->ty.isChar())
      d_.error(e->loc, "an iterative datalist item must be a numeric or character expression",
               "(111)");
    // The item's type is the iterated expression's: every iteration
    // transmits one value of it.
    e->ty = e->putIterExpr->ty;
    break;
  }
  case Expr::VarRef: {
    // ONSOURCE pseudo-variable (TR 123, ADR-210): bare ONSOURCE has a type so
    // it can be assigned to; the IRGen emits pli_set_on_source calls.
    if (e->name == "ONCHAR") {
      e->ty = Type::chr(1);
      break;
    }
    if (e->name == "ONSOURCE") {
      e->ty = Type::fixedBin(15, 0);
      break;
    }
    if (procLabels_.count(e->name)) {
      e->ty = Type::labelTy();
      e->isLabel = true;
      break;
    }
    Symbol* sym = lookup(sc, e->name);
    if (!sym) {
      sym = implicitDeclare(sc, e->name, e->loc, false);
      p->localSyms.push_back(sym); // implicit vars are AUTOMATIC storage
    }
    if (!sym->owner)
      sym->owner = p;
    e->sym = sym;
    e->ty = sym->ty;
    // A FILE variable is a designator for OPEN/CLOSE/FILE( f ), not a data
    // value (rules (39),(40)); a scalar use is diagnosed instead of silently
    // assigning through its void type.
    if (sym->fileAttr)
      d_.error(e->loc, "'" + e->name + "' is a FILE variable and has no value", "(39)");
    // A locator-qualified reference P -> X (rule 124): P is a POINTER or an
    // OFFSET, X a based variable whose storage is addressed through P. The
    // member path below then resolves X.A against the based structure type.
  if (e->locPtr) {
    typeExpr(e->locPtr.get(), sc, p);
    if ((!e->locPtr->ty.isPointer() && !e->locPtr->ty.isOffset()) || e->locPtr->ty.isArray())
      d_.error(e->locPtr->loc, "the locator of '->' must be a POINTER or OFFSET value", "(124)");
    // A locator-qualified reference addresses storage through the locator even
    // when the named variable is not declared BASED (ADR-420): the variable
    // supplies the storage type, the locator supplies the address.
  }
    // Bare BASED (rule 25) declares no locator, so every reference must carry
    // an explicit locator qualifier (rule (124)); the named operand of an
    // ALLOCATE item is the one context that may omit it.
    if (sym->basedNoPtr && !e->locPtr && !e->allocBaseRef)
      d_.error(e->loc,
               "'" + e->name +
                   "' is declared BASED without a pointer; references must be locator-qualified",
               "(124)");
    // A qualified reference S.A.B (rule 124): resolve each member against
    // the structure type, recording the LLVM field index along the path.
    if (!e->path.empty()) {
      if (const Type* leaf = resolveMemberPath(e, sym->ty); leaf)
        e->ty = *leaf;
      else
        e->ty = Type::voidTy();
    }
    if (sym->kind == Symbol::ProcName) {
      // A procedure name is an entry value (IBM ENTRY VARIABLE extension,
      // ADR-171): it may be stored into an entry variable or passed as an
      // argument. Non-entry contexts reject it through checkAssignable.
      e->ty = Type::entryTy();
    }
    // rule (8)/(42) static link: a reference to a variable of an enclosing
    // procedure is served through this procedure's static link. Parameters are
    // frame-addressable too (inc referencing outer's dummy).
    if (sym->kind == Symbol::Var || sym->kind == Symbol::Param)
      noteStaticUse(p, sym);
    break;
  }
  case Expr::Subscript:
    // Reclassified in the Call case; never re-dispatched here.
    break;
  case Expr::Call: {
    for (auto& a : e->args) {
      // A `: ... :` designator (ADR-206/207/208) is interpreted by its
      // enquiry built-in below, not typed as a value; resolve a single-word
      // designator to its symbol here so DECLARESIZE can read the type.
      if (a->kind == Expr::TypeTag) {
        auto words = splitDesignator(a->sval);
        if (words.size() == 1)
          a->sym = lookup(sc, words[0]);
        continue;
      }
      typeExpr(a.get(), sc, p);
    }
    // A qualified reference being subscripted, S.A(i) (rules 124,126): the
    // callee name is a structure and the path resolves to an array member.
    // Reclassify as a Subscript of the member's element type, carrying the
    // base structure symbol and the resolved field path.
    if (!e->path.empty()) {
      // A locator-qualified member subscript P->S.A(i) (rules 124,126): the
      // locator supplies the base address and the path resolves the member
      // array inside the BASED structure. The declared BASED pointer is not
      // used, so Q->S.A(i) can address a different block than P->S.A(i).
      if (e->locPtr) {
        typeExpr(e->locPtr.get(), sc, p);
        if ((!e->locPtr->ty.isPointer() && !e->locPtr->ty.isOffset()) || e->locPtr->ty.isArray()) {
          d_.error(e->locPtr->loc, "the locator of '->' must be a POINTER or OFFSET value",
                   "(124)");
          e->ty = Type::voidTy();
          break;
        }
        Symbol* ls = lookup(sc, e->name);
        if (ls && ls->kind == Symbol::Var && ls->ty.isArray() && ls->ty.elementType().isStruct()) {
          d_.error(e->loc,
                   "a locator-qualified array-of-structures member is not implemented in this "
                   "stage",
                   "(124)");
          e->ty = Type::voidTy();
          break;
        }
        if (!ls || ls->kind != Symbol::Var || !ls->ty.isStruct()) {
          d_.error(e->loc,
                   "'" + e->name + "' is not a structure, so it cannot be subscripted by member",
                   "(124)");
          e->ty = Type::voidTy();
          break;
        }
        if (!ls->isBased()) {
          d_.error(e->loc,
                   "'" + e->name + "' is not a BASED variable; '->' requires a based reference",
                   "(124)");
          e->ty = Type::voidTy();
          break;
        }
        const Type* leaf = resolveMemberPath(e, ls->ty);
        if (!leaf) {
          e->ty = Type::voidTy();
          break;
        }
        if (!leaf->isArray()) {
          d_.error(e->loc, "structure member is not an array and cannot be subscripted", "(126)");
          e->ty = Type::voidTy();
          break;
        }
        // locator-qualified dynamic member array served (rule 124).
        if (e->args.size() != leaf->dims.size()) {
          d_.error(e->loc,
                   "member array has " + std::to_string(leaf->dims.size()) +
                       " dimension(s) and takes " + std::to_string(leaf->dims.size()) +
                       " subscript(s), " + std::to_string(e->args.size()) + " given",
                   "(126)");
          e->ty = Type::voidTy();
          break;
        }
        bool star = false;
        for (const auto& a : e->args)
          if (a->kind == Expr::Star) {
            d_.error(e->loc, "a locator-qualified cross-section is not implemented in this stage",
                     "(126)");
            star = true;
            break;
          }
        if (star) {
          e->ty = Type::voidTy();
          break;
        }
        e->kind = Expr::Subscript;
        e->sym = ls;
        checkSubscriptTypes(e);
        e->ty = leaf->elementType();
        std::string mname = e->name;
        for (const std::string& q : e->path)
          mname += "." + q;
        checkSubscriptBoundsDims(e, leaf->dims, mname);
        // rule (8)/(42): a structure of an enclosing procedure is reached
        // through this procedure's static link.
        noteStaticUse(p, ls);
        break;
      }
      Symbol* bs = lookup(sc, e->name);
      // An array of structures arr(i).x (rules 124,126): the subscripts index
      // the array to select one structure element, then the path resolves a
      // member of that element. Served for a scalar (or nested minor-structure)
      // member; a member array of an element is diagnosed unimplemented.
      if (bs && bs->kind == Symbol::Var && bs->ty.isArray() && bs->ty.elementType().isStruct()) {
        if (e->args.size() != bs->ty.dims.size()) {
          d_.error(e->loc,
                   "array of structures '" + e->name + "' has " +
                       std::to_string(bs->ty.dims.size()) + " dimension(s) and takes " +
                       std::to_string(bs->ty.dims.size()) + " subscript(s), " +
                       std::to_string(e->args.size()) + " given",
                   "(126)");
          e->ty = Type::voidTy();
          break;
        }
        e->kind = Expr::Subscript;
        e->sym = bs;
        checkSubscriptTypes(e);
        Type elem = bs->ty.elementType();
        const Type* leaf = resolveMemberPath(e, elem);
        if (!leaf) {
          e->ty = Type::voidTy();
          break;
        }
        if (leaf->isArray())
          d_.error(e->loc,
                   "a member array of an array-of-structures element is not implemented in this "
                   "stage",
                   "(124)");
        e->ty = *leaf;
        // Rule (8): thread outer storage plus any BASED/DEFINED base.
        noteStaticUse(p, bs);
        break;
      }
      if (!bs || bs->kind != Symbol::Var || !bs->ty.isStruct()) {
        d_.error(e->loc,
                 "'" + e->name + "' is not a structure, so it cannot be subscripted by member",
                 "(124)");
        e->ty = Type::voidTy();
        break;
      }
      // Reclassify as a Subscript up front so an assignment target that fails
      // to resolve is still recognised as a (void) subscript, not a call.
      e->kind = Expr::Subscript;
      e->sym = bs;
      checkSubscriptTypes(e);
      const Type* leaf = resolveMemberPath(e, bs->ty);
      if (!leaf || !leaf->isArray()) {
        if (leaf)
          d_.error(e->loc, "structure member is not an array and cannot be subscripted", "(126)");
        e->ty = Type::voidTy();
        break;
      }
      if (e->args.size() != leaf->dims.size()) {
        d_.error(e->loc,
                 "member array has " + std::to_string(leaf->dims.size()) +
                     " dimension(s) and takes " + std::to_string(leaf->dims.size()) +
                     " subscript(s), " + std::to_string(e->args.size()) + " given",
                 "(126)");
        e->ty = Type::voidTy();
        break;
      }
      int nStar = 0;
      Type reduced;
      if (crossSectionType(e, *leaf, reduced, nStar)) {
        // A member-array cross-section S.A(i, *) (rules 124,126): a reduced-dim
        // array value whose rank is the number of '*' axes (rule 126).
        e->ty = reduced;
      } else {
        e->ty = leaf->elementType();
      }
      std::string mname = e->name;
      for (const std::string& q : e->path)
        mname += "." + q;
      checkSubscriptBoundsDims(e, leaf->dims, mname);
      // rule (8)/(42): a structure of an enclosing procedure is reached
      // through this procedure's static link.
      noteStaticUse(p, bs);
      break;
    }
    // A subscripted reference (rule (126)): the callee name resolves to a
    // declared array. Reclassify as a Subscript of the element type; the
    // index (single axis in this stage) is checked against the bounds. A
    // procedure parameter array (rule (126)) is subscriptable the same way.
    if (Symbol* arr = lookup(sc, e->name);
        arr && (arr->kind == Symbol::Var || arr->kind == Symbol::Param) && arr->ty.isArray()) {
      // A locator-qualified array subscript P->X(i) (rules 124,126): the
      // locator supplies the base address instead of the declared BASED
      // pointer. The locator is typed first so a non-locator or
      // a non-BASED target is diagnosed with its rule cite, never
      // silently given the own base.
      if (e->locPtr) {
        typeExpr(e->locPtr.get(), sc, p);
        if ((!e->locPtr->ty.isPointer() && !e->locPtr->ty.isOffset()) || e->locPtr->ty.isArray())
          d_.error(e->locPtr->loc, "the locator of '->' must be a POINTER or OFFSET value",
                   "(124)");
        if (!arr->isBased()) {
          d_.error(e->loc,
                   "'" + e->name + "' is not a BASED variable; '->' requires a based reference",
                   "(124)");
          e->ty = Type::voidTy();
          break;
        }
        if (e->args.size() != arr->ty.dims.size()) {
          d_.error(e->loc,
                   "array '" + e->name + "' has " + std::to_string(arr->ty.dims.size()) +
                       " dimension(s) and takes " + std::to_string(arr->ty.dims.size()) +
                       " subscript(s)",
                   "(126)");
          e->ty = Type::voidTy();
          break;
        }
        e->kind = Expr::Subscript;
        e->sym = arr;
        checkSubscriptTypes(e);
        int nStar = 0;
        Type reduced;
        if (crossSectionType(e, arr->ty, reduced, nStar)) {
          d_.error(e->loc, "a locator-qualified cross-section is not implemented in this stage",
                   "(126)");
          e->ty = Type::voidTy();
          break;
        }
        e->ty = arr->ty.elementType();
        // rule (8)/(42): an array of an enclosing procedure is reached through
        // this procedure's static link.
        noteStaticUse(p, arr);
        // A CONTROLLED array subscript skips the static bounds check: an
        // ALLOCATE (n) override changes the live extent per generation, so the
        // DECLARE bounds may not match (rules (13),(89)); IRGen checks the
        // live bounds at run time. A BASED array has the same override rule.
        if (!arr->controlled && !arr->isBased())
          checkSubscriptBounds(e, arr);
        break;
      }
      if (e->args.size() != arr->ty.dims.size()) {
        d_.error(e->loc,
                 "array '" + e->name + "' has " + std::to_string(arr->ty.dims.size()) +
                     " dimension(s) and takes " + std::to_string(arr->ty.dims.size()) +
                     " subscript(s)",
                 "(126)");
        e->ty = Type::voidTy();
        break;
      }
      e->kind = Expr::Subscript;
      e->sym = arr;
      checkSubscriptTypes(e);
      int nStar = 0;
      Type reduced;
      if (crossSectionType(e, arr->ty, reduced, nStar)) {
        // A cross-section A(*, ...) (rule 126): a reduced-dim array value whose
        // rank is the number of '*' axes.
        e->ty = reduced;
      } else {
        e->ty = arr->ty.elementType();
      }
      // rule (8)/(42): an array of an enclosing procedure is reached through
      // this procedure's static link.
      noteStaticUse(p, arr);
      // CONTROLLED and BASED skip the static check (live bounds, above).
      if (!arr->controlled && !arr->isBased())
        checkSubscriptBounds(e, arr);
      break;
    }
    // A scalar CONTROLLED numeric variable subscripted once (rules (13),(126)):
    // `DCL FDS FIXED CONTROLLED` with `ALLOCATE FDS(n)` is a 1-D dynamic
    // array whose live bound is the top generation size. Type as a Subscript
    // of the scalar type; bounds are checked at run time in IRGen.
    if (Symbol* ctl = lookup(sc, e->name);
        ctl && (ctl->kind == Symbol::Var || ctl->kind == Symbol::Param) && ctl->controlled &&
        !ctl->ty.isArray() && !ctl->ty.isChar() && !ctl->ty.isStruct() && !ctl->ty.isPointer() &&
        !ctl->ty.isVoid() && (ctl->ty.isNumeric() || ctl->ty.isBit()) && e->args.size() == 1 &&
        e->path.empty()) {
      e->kind = Expr::Subscript;
      e->sym = ctl;
      checkSubscriptTypes(e);
      e->ty = ctl->ty;
      noteStaticUse(p, ctl);
      break;
    }
    // Built-ins are typed in typeBuiltin; a non-builtin call (a user
    // function procedure) falls through to the general path below.
    if (typeBuiltin(e, p))
      break;
    Symbol* sym = lookup(sc, e->name);
    if (sym && sym->kind == Symbol::Generic) {
      // GENERIC dispatch (rule 41): bind e->sym to the entry whose WHEN
      // selector matches the argument's attribute class.
      if (!resolveGenericCall(e, sym, sc)) {
        e->ty = Type::voidTy();
        break;
      }
      sym = e->sym; // the selected entry symbol
    }
    if (!sym || (sym->kind != Symbol::ProcName && !sym->isEntryVar)) {
      d_.error(e->loc, "'" + e->name + "' is not a function procedure", "(123)");
      e->ty = Type::voidTy();
      break;
    }
    // A procedure name, an external ENTRY (rule (34)), or an entry variable
    // (IBM extension, ADR-171): the descriptor lives on the symbol.
    const bool isFunc = sym->proc
                            ? (sym->proc->isFunction || (sym->entry && sym->entry->entryIsFunction))
                            : sym->entryIsFunction;
    if (!isFunc) {
      d_.error(e->loc, "'" + e->name + "' is a procedure and returns no value", "(123)");
      e->ty = Type::voidTy();
      break;
    }
    e->sym = sym;
    Proc* callee = sym->proc;
    Stmt* en = sym->entry; // rule (56): an ENTRY name uses the entry's params
    // External entries (rule (34)) carry Type descriptors, not Symbol params, so
    // there is no per-argument type check against callee symbols.
    std::vector<Symbol*> calleeParams =
        en ? en->entryParamSyms : (callee ? callee->paramSyms : std::vector<Symbol*>());
    const size_t expect =
        en ? en->params.size() : (callee ? callee->params.size() : sym->entryParams.size());
    // OPTIONAL parameters (extension, ADR-119): as in the CALL statement,
    // '*' omits an OPTIONAL in any position and trailing OPTIONALs may be
    // left out. External entries keep the exact-count rule (38).
    // Arity counts parameter NAMES: resolved symbols may still lag for a
    // nested callee at INITIAL CALL time, when per-argument checks are
    // skipped exactly as before (ADR-094).
    if (callee || en) {
      const size_t nparams = en ? en->params.size() : callee->params.size();
      if (e->args.size() > nparams) {
        d_.error(e->loc,
                 "'" + e->name + "' expects " + std::to_string(nparams) + " argument(s), " +
                     std::to_string(e->args.size()) + " given",
                 "(78)");
        e->ty = Type::voidTy();
        break;
      }
      size_t i = 0;
      for (; i < e->args.size(); ++i) {
        if (e->args[i]->kind == Expr::Star) {
          if (i >= calleeParams.size() || !calleeParams[i]->isOptional)
            d_.error(e->args[i]->loc, "'*' omits a parameter that is not OPTIONAL (ADR-119)", "");
        } else if (i < calleeParams.size()) {
          checkAssignable(calleeParams[i]->ty, e->args[i]->ty, e->args[i]->loc, "argument");
          checkStarLaterAxes(calleeParams[i]->ty, e->args[i]->ty, e->args[i]->loc);
        }
      }
      for (; i < nparams; ++i)
        if (i >= calleeParams.size() || !calleeParams[i]->isOptional) {
          d_.error(e->loc,
                   "'" + e->name + "' expects " + std::to_string(nparams) + " argument(s), " +
                       std::to_string(e->args.size()) + " given",
                   "(78)");
          e->ty = Type::voidTy();
          break;
        }
    } else {
      if (e->args.size() != expect) {
        d_.error(e->loc,
                 "'" + e->name + "' expects " + std::to_string(expect) + " argument(s), " +
                     std::to_string(e->args.size()) + " given",
                 "(78)");
        e->ty = Type::voidTy();
        break;
      }
      for (auto& a : e->args)
        if (a->kind == Expr::Star)
          d_.error(a->loc, "'*' arguments to an external entry are not implemented (ADR-119)", "");
      checkByValueArgs(sym, e->args);
      checkParamTypes(sym->entryParams, e->args, e->loc);
    }
    e->ty =
        en ? (en->entryIsFunction ? en->entryRetTy : Type::voidTy())
           : (callee ? callee->retTy : (sym->entryIsFunction ? sym->entryRetTy : Type::voidTy()));
    break;
  }
  case Expr::Unary: {
    typeExpr(e->a.get(), sc, p);
    const Type& t = e->a->ty;
    if (e->op == Tok::Not) {
      if (!t.isBit() && !t.isNumeric())
        d_.error(e->loc, "operand of NOT must be a bit or arithmetic value", "(122)");
      // NOT of a bit string is the string itself complemented (rule (122)).
      e->ty = t.isBit() ? Type::bit(t.len) : Type::bit(1);
    } else {
      if (!t.isNumeric()) {
        d_.error(e->loc, "operand of unary '-' must be arithmetic, found " + t.desc(), "(122)");
        e->ty = Type::fixedBin(31, 0);
      } else {
        e->ty = t;
      }
    }
    break;
  }
  case Expr::Binary: {
    typeExpr(e->a.get(), sc, p);
    typeExpr(e->b.get(), sc, p);
    const Type &A = e->a->ty, &B = e->b->ty;
    switch (e->op) {
    case Tok::Plus:
    case Tok::Minus:
      if (A.ordinal || B.ordinal) {
        d_.error(e->loc, "arithmetic is not allowed on ORDINAL values", "(120)");
        e->ty = Type::fixedBin(31, 0);
      } else if (complexArith(A, B)) {
        e->ty = Type::complexTy();
      } else if (!A.isNumeric() || !B.isNumeric()) {
        d_.error(e->loc,
                 "arithmetic operator requires arithmetic operands (" + A.desc() + ", " + B.desc() +
                     ")",
                 "(120)");
        e->ty = Type::fixedBin(31, 0);
      } else {
        e->ty = arithResultType(A, B);
      }
      break;
    case Tok::Star:
      // The product's scale is the sum of the operand scales (ADR-006).
      if (A.ordinal || B.ordinal) {
        d_.error(e->loc, "arithmetic is not allowed on ORDINAL values", "(120)");
        e->ty = Type::fixedBin(31, 0);
      } else if (complexArith(A, B)) {
        e->ty = Type::complexTy();
      } else if (!A.isNumeric() || !B.isNumeric()) {
        d_.error(e->loc,
                 "arithmetic operator requires arithmetic operands (" + A.desc() + ", " + B.desc() +
                     ")",
                 "(120)");
        e->ty = Type::fixedBin(31, 0);
      } else {
        e->ty = mulResultType(A, B);
      }
      break;
    case Tok::Slash:
      // FIXED/FIXED division keeps the rule's exact result type (ADR-361/362):
      // the maximum precision and the scale maxP - p1 + q1 - q2, so 7/2 is a
      // DECIMAL/BINARY 3.5 (truncating only on assignment to a FIXED target).
      // Same-base operands keep their base; a mixed pair is binary, with the
      // DECIMAL operand converted first. A non-FIXED operand (FLOAT) stays
      // FLOAT for a correct fractional result.
      if (A.ordinal || B.ordinal) {
        d_.error(e->loc, "arithmetic is not allowed on ORDINAL values", "(121)");
        e->ty = Type::flt(6);
      } else if (complexArith(A, B)) {
        e->ty = Type::complexTy();
      } else if (!A.isNumeric() || !B.isNumeric()) {
        d_.error(e->loc, "operator requires arithmetic operands", "(121)");
        e->ty = Type::flt(6);
      } else if (A.isFixed() && B.isFixed()) {
        e->ty = divResultType(A, B);
      } else {
        e->ty = Type::flt(std::max(6, std::max(A.prec, B.prec)));
      }
      break;
    case Tok::Power:
      // Exponentiation is evaluated in floating point (rule 121, CM5).
      if (A.ordinal || B.ordinal) {
        d_.error(e->loc, "arithmetic is not allowed on ORDINAL values", "(121)");
        e->ty = Type::flt(6);
      } else if (complexArith(A, B)) {
        e->ty = Type::complexTy();
      } else if (!A.isNumeric() || !B.isNumeric()) {
        d_.error(e->loc, "operator requires arithmetic operands", "(121)");
        e->ty = Type::flt(6);
      } else {
        e->ty = Type::flt(std::max(6, std::max(A.prec, B.prec)));
      }
      break;
    case Tok::Concat: {
      // The concatenated length is computed in 64 bits: A.len + B.len can
      // overflow an int for two large character operands.
      long long len = (A.isChar() ? (long long)A.len : 24) + (B.isChar() ? (long long)B.len : 24);
      if (len > INT_MAX) {
        d_.error(e->loc, "the concatenated character length is too large", "(119)");
        len = INT_MAX;
      }
      // Rule (119): non-character operands are implicitly converted to
      // CHAR (24) before concatenation, mirroring the CHAR builtin.
      e->ty = Type::chr((int)len);
      break;
    }
    case Tok::Amp:
    case Tok::Bar:
      if ((!A.isBit() && !A.isNumeric()) || (!B.isBit() && !B.isNumeric())) {
        d_.error(e->loc, "logical operator requires bit operands", "(116)");
        e->ty = Type::bit(1);
      } else if ((A.isBit() && A.len > 1) || (B.isBit() && B.len > 1)) {
        // Wide strings operate byte-wise (rule (116)); mixing lengths or
        // kinds stays diagnosed while padding rules are out of scope.
        if (!(A.isBit() && B.isBit()) || A.len != B.len)
          d_.error(e->loc, "logical operators require identical BIT lengths in this stage",
                   "(116)");
        e->ty = Type::bit(A.isBit() ? A.len : B.len);
      } else {
        e->ty = Type::bit(1);
      }
      break;
    case Tok::Eq:
    case Tok::Ne:
      // Equality/inequality of a POINTER or OFFSET is allowed only against
      // another locator (rules (15),(22),(117)); mixed locator/arithmetic
      // comparison is diagnosed rather than silently comparing an address.
      if (A.ordinal || B.ordinal) {
        if (!(A.ordinal && B.ordinal && A.ordinalName == B.ordinalName))
          d_.error(e->loc, "comparison requires the same ORDINAL type", "(117)");
      } else if ((A.isLocator() || B.isLocator()) && !(A.isLocator() && B.isLocator()))
        d_.error(e->loc, "a POINTER or OFFSET can only be compared with another locator", "(117)");
      else if (A.isComplex() || B.isComplex()) {
        // Exact part-wise equality (CM5); a complex side against anything
        // but complex-or-numeric is diagnosed.
        if (!(A.isComplex() || A.isNumeric()) || !(B.isComplex() || B.isNumeric()))
          d_.error(e->loc, "cannot compare " + A.desc() + " with " + B.desc(), "(117)");
      } else if (A.isChar() != B.isChar())
        d_.error(e->loc, "cannot compare " + A.desc() + " with " + B.desc(), "(117)");
      e->ty = Type::bit(1);
      break;
    case Tok::Lt:
    case Tok::Le:
    case Tok::Gt:
    case Tok::Ge:
    case Tok::Ngt:
    case Tok::Nlt:
      // Ordered comparisons are not meaningful on addresses (rule (117)).
      if (A.isComplex() || B.isComplex())
        d_.error(e->loc, "ordered comparison of a COMPLEX value is not allowed", "(117)");
      else if (A.isLocator() || B.isLocator())
        d_.error(e->loc, "ordered comparison of a POINTER or OFFSET is not allowed", "(117)");
      else if (A.ordinal || B.ordinal) {
        if (!(A.ordinal && B.ordinal && A.ordinalName == B.ordinalName))
          d_.error(e->loc, "cannot compare " + A.desc() + " with " + B.desc(), "(117)");
      } else if (A.isChar() != B.isChar())
        d_.error(e->loc, "cannot compare " + A.desc() + " with " + B.desc(), "(117)");
      e->ty = Type::bit(1);
      break;
    default:
      e->ty = Type::fixedBin(31, 0);
      break;
    }
    // A constant `+`, `-` or `*` folds to its value at compile time (ADR-240).
    // The fold is type-directed: the value is computed at the scale of the
    // result type, so it is exactly the value the runtime path produces. A
    // division is never folded — ZERODIVIDE must still fire.
    if ((e->op == Tok::Plus || e->op == Tok::Minus || e->op == Tok::Star) &&
        e->ty.k == TK::FixedDec)
      foldConstExpr(e, e->ty, e->ty.scale);
    break;
  }
  }
}
// Validate a reduction argument as an element-wise expression (rule (123)):
// every whole reference outside calls resolves to a compatible addressable
// shape (set in shapeOut). Silent: false simply keeps the existing diagnostic
// at the caller. Dynamic shapes require plain arrays so their live bounds can
// be copied to the temporary; shapeRef returns the first such source.
bool Sema::reduceArgShapeOk(Expr* e, Type& shape, Expr** shapeRef) {
  if (shapeRef)
    *shapeRef = nullptr;
  std::vector<Expr*> refs;
  std::function<bool(Expr*, bool)> walk = [&](Expr* x, bool underCall) -> bool {
    if (!x || x->ty.isVoid())
      return false;
    if (x->kind == Expr::VarRef && x->ty.isArray()) {
      if (!underCall)
        refs.push_back(x);
      return true;
    }
    if (x->kind == Expr::Subscript && x->ty.isArray()) {
      // A cross-section A(i, *) (rule 126) is a reduced-rank array value: its
      // type is already the star-axis shape, so it counts as a whole reference
      // of that shape (expanded to element subscripts by the caller).
      if (!underCall)
        refs.push_back(x);
      return true;
    }
    if (x->kind == Expr::Call) {
      for (auto& a : x->args)
        if (!walk(a.get(), true))
          return false;
      return true;
    }
    if (x->kind == Expr::Binary)
      return walk(x->a.get(), underCall) && walk(x->b.get(), underCall);
    if (x->kind == Expr::Unary)
      return walk(x->a.get(), underCall);
    if (x->kind == Expr::Subscript) {
      for (auto& a : x->args)
        if (!walk(a.get(), underCall))
          return false;
      return true;
    }
    return true;
  };
  if (!walk(e, false) || refs.empty())
    return false;
  // Runtime bounds must be represented on the same axes. Placeholder bounds
  // and caller-extent provenance do not distinguish otherwise equal shapes.
  shape = refs[0]->ty;
  for (Expr* r : refs)
    if (!sameRuntimeShape(r->ty, shape))
      return false;
  for (Expr* r : refs)
    if (!wholeArrayStorageOk(r) || (shape.isDynamic() && r->kind != Expr::VarRef))
      return false;
  if (shapeRef)
    *shapeRef = refs[0];
  return true;
}

// Drop a consumed or diagnosed reduction from the pending list.
void Sema::dropPendingReduce(Expr* call) {
  auto same = [&](const PendingReduce& pr) { return pr.call == call; };
  pendingReduces_.erase(std::remove_if(pendingReduces_.begin(), pendingReduces_.end(), same),
                        pendingReduces_.end());
}

// Expand pending reductions in an assignment or RETURN value: one array temp
// per call holds the expression values, then the original uses bare-temp
// arguments. The statement becomes a Group of the fills plus the original and
// is re-checked as one (each fill desugars through the whole-array path).
bool Sema::expandReductionTemps(Stmt* s, Scope* sc, Proc* p) {
  std::vector<Expr*> found;
  std::function<void(Expr*)> scan = [&](Expr* e) {
    if (!e)
      return;
    if ((e->kind == Expr::Call) && (e->name == "SUM" || e->name == "PROD" || e->name == "ANY" ||
                                    e->name == "ALL" || e->name == "EVERY" || e->name == "SOME")) {
      for (auto& pr : pendingReduces_)
        if (pr.call == e && pr.owner == p) {
          found.push_back(e);
          break;
        }
    }
    if (e->kind == Expr::Binary) {
      scan(e->a.get());
      scan(e->b.get());
    } else if (e->kind == Expr::Unary) {
      scan(e->a.get());
    } else if (e->kind == Expr::Call || e->kind == Expr::Subscript) {
      // A locator may be a general reference (rule 124);
      // reductions inside it belong to the same statement.
      if (e->locPtr)
        scan(e->locPtr.get());
      for (auto& a : e->args)
        scan(a.get());
    } else if (e->kind == Expr::VarRef && e->locPtr) {
      scan(e->locPtr.get());
    }
  };
  scan(s->value.get());
  if (found.empty())
    return false;
  std::vector<StmtP> fills;
  for (Expr* call : found) {
    Expr* arg = call->args[0].get();
    Type shape;
    Expr* shapeRef = nullptr;
    if (!reduceArgShapeOk(arg, shape, &shapeRef)) {
      d_.error(call->loc,
               call->name + " over an array expression is not implemented in this stage", "(123)");
      dropPendingReduce(call);
      continue;
    }
    // The temp holds expression values: the argument's scalar type on the
    // resolved shape. Its assignment desugars through the whole-array path
    // when the Group below is checked.
    Type tty = arg->ty;
    tty.dims = shape.dims;
    std::string base = "PLI$WS";
    while (lookup(sc, base))
      base += "X";
    Symbol* ts = declare(sc, base, tty, call->loc, Symbol::Var, false);
    ts->owner = p;
    p->localSyms.push_back(ts);
    if (shape.isDynamic()) {
      // A compiler-generated declaration owns live bound expressions, which
      // HIR lowers into the temporary's dope vector before any statements run.
      auto decl = std::make_unique<Stmt>();
      decl->kind = Stmt::Declare;
      decl->loc = call->loc;
      DeclItem item;
      item.name = base;
      item.ty = tty;
      item.loc = call->loc;
      item.sym = ts;
      item.dynBounds.resize(shape.dims.size());
      item.dynLbBounds.resize(shape.dims.size());
      for (size_t k = 0; k < shape.dims.size(); ++k) {
        for (bool upper : {false, true}) {
          const Dim& dim = shape.dims[k];
          if (upper ? !dim.dyn : !dim.lbDyn)
            continue;
          auto bound = std::make_unique<Expr>();
          bound->kind = Expr::Call;
          bound->name = upper ? "HBOUND" : "LBOUND";
          bound->loc = call->loc;
          auto ref = std::make_unique<Expr>();
          ref->kind = Expr::VarRef;
          ref->name = shapeRef->name;
          ref->path = shapeRef->path;
          ref->loc = shapeRef->loc;
          bound->args.push_back(std::move(ref));
          auto axis = std::make_unique<Expr>();
          axis->kind = Expr::IntLit;
          axis->ival = (long long)k + 1;
          axis->loc = call->loc;
          bound->args.push_back(std::move(axis));
          typeExpr(bound.get(), sc, p);
          if (upper)
            item.dynBounds[k] = std::move(bound);
          else
            item.dynLbBounds[k] = std::move(bound);
        }
      }
      decl->decls.push_back(std::move(item));
      fills.push_back(std::move(decl));
    }
    auto fill = std::make_unique<Stmt>();
    fill->kind = Stmt::Assign;
    fill->loc = call->loc;
    auto tgt = std::make_unique<Expr>();
    tgt->kind = Expr::VarRef;
    tgt->name = base;
    tgt->loc = call->loc;
    fill->target = std::move(tgt);
    fill->value = std::move(call->args[0]);
    auto tref = std::make_unique<Expr>();
    tref->kind = Expr::VarRef;
    tref->name = base;
    tref->loc = call->loc;
    call->args[0] = std::move(tref);
    dropPendingReduce(call);
    fills.push_back(std::move(fill));
  }
  // The statement becomes a Group of the fills plus the original statement.
  auto inner = std::make_unique<Stmt>();
  inner->kind = s->kind;
  inner->loc = s->loc;
  inner->labels = std::move(s->labels);
  inner->target = std::move(s->target);
  inner->value = std::move(s->value);
  inner->extraTargets = std::move(s->extraTargets);
  inner->byName = s->byName;
  inner->noSize = s->noSize;
  inner->noSub = s->noSub;
  inner->noZdiv = s->noZdiv;
  inner->noConv = s->noConv;
  inner->noUnder = s->noUnder;
  inner->noOver = s->noOver;
  inner->noFOver = s->noFOver;
  inner->chkSize = s->chkSize;
  inner->chkSub = s->chkSub;
  inner->chkZdiv = s->chkZdiv;
  inner->chkConv = s->chkConv;
  inner->chkUnder = s->chkUnder;
  inner->chkOver = s->chkOver;
  inner->chkFOver = s->chkFOver;
  inner->strRange = s->strRange;
  s->kind = Stmt::Group;
  s->byName = false;
  for (auto& f : fills)
    s->body.push_back(std::move(f));
  s->body.push_back(std::move(inner));
  checkStmt(s, sc, p);
  return true;
}

// Backstop (rule (123)): reductions over array expressions only expand in
// assignment and RETURN; diagnose anything left pending for this procedure.
void Sema::drainPendingReduces(Proc* p) {
  for (auto& pr : pendingReduces_)
    if (pr.owner == p)
      d_.error(pr.call->loc,
               pr.call->name + " over an array expression is not implemented in this position in "
                               "this stage",
               "(123)");
  pendingReduces_.erase(std::remove_if(pendingReduces_.begin(), pendingReduces_.end(),
                                       [&](const PendingReduce& pr) { return pr.owner == p; }),
                        pendingReduces_.end());
}

// By-value C entries (rule (34)): a POINTER parameter takes a pointer
// argument, and a structure parameter stays diagnosed (C struct-by-value is
// unimplemented; the by-reference copy would silently mismatch the ABI).
// Anything else rides checkAssignable, with scalar conversions handled by
// convert() at emission.
void Sema::checkByValueArgs(Symbol* sym, const std::vector<ExprP>& args) {
  if (!sym->entryByValue)
    return;
  for (size_t i = 0; i < args.size() && i < sym->entryParams.size(); ++i) {
    const Expr* a = args[i].get();
    if (!a || a->kind == Expr::Star || a->ty.isVoid())
      continue;
    const Type& pty = sym->entryParams[i];
    if (pty.isPointer() && !a->ty.isPointer()) {
      d_.error(a->loc, "a POINTER parameter of a by-value entry requires a pointer argument",
               "(38)");
      continue;
    }
    if (pty.isStruct()) {
      d_.error(a->loc, "a structure parameter of a by-value entry is not implemented", "(38)");
      continue;
    }
    checkAssignable(pty, a->ty, a->loc, "argument");
  }
}
// Type a built-in function call; return true if `e` is one of the
// recognised built-ins (typed or diagnosed here). Extracted from the
// typeExpr Call case so each built-in is a self-contained block.
// Split a ': ... :' designator's raw text on blanks (ADR-206/207/208).
static std::vector<std::string> splitDesignator(const std::string& raw) {
  std::vector<std::string> words;
  std::string cur;
  for (char c : raw) {
    if (c == ' ' || c == '\t') {
      if (!cur.empty()) {
        words.push_back(cur);
        cur.clear();
      }
    } else
      cur += c;
  }
  if (!cur.empty())
    words.push_back(cur);
  return words;
}
// Declared static storage bytes of a type (ADR-207); -1 when the size is not
// statically known (dynamic bounds, void). Aggregates sum their members.
static long long staticStoreBytes(const Type& t) {
  if (!t.dims.empty()) {
    long long n = 1;
    for (const auto& d : t.dims) {
      if (d.dyn || d.lbDyn)
        return -1;
      n *= (long long)(d.ub - d.lb + 1);
    }
    long long el = staticStoreBytes(t.elementType());
    return el < 0 ? -1 : n * el;
  }
  switch (t.k) {
  case TK::FixedBin:
  case TK::FixedDec:
    return t.intBits() / 8;
  case TK::Float:
    return 8; // every FLOAT lowers to a double
  case TK::Char:
    return t.len; // VARYING: the declared maximum
  case TK::Bit:
    return (t.len + 7) / 8;
  case TK::Pointer:
  case TK::Offset:
  case TK::Area:
  case TK::Entry:
  case TK::Label:
    return 8; // opaque pointer-sized handles
  case TK::Task:
  case TK::Event:
    return 4; // an i32 handle/flag
  case TK::Complex:
    return 16; // two doubles
  case TK::Struct: {
    // A UNION overlays its members (ADR-202): the size is the largest one.
    long long n = 0;
    for (const auto& m : t.members) {
      long long s = staticStoreBytes(m->ty);
      if (s < 0)
        return -1;
      n = t.isUnion ? std::max(n, s) : n + s;
    }
    return n;
  }
  default:
    return -1;
  }
}

// GENERIC dispatch (rule 41): match the call's argument attribute class against
// the WHEN selectors and bind e->sym to the selected entry. Returns false after
// diagnosing no match, ambiguity, or an undeclared entry name.
bool Sema::resolveGenericCall(Expr* e, Symbol* gen, Scope* sc) {
  if (e->args.empty()) {
    d_.error(e->loc, "a GENERIC reference requires exactly one argument", "(41)");
    return false;
  }
  Type argTy = e->args[0]->ty;
  struct Cand {
    Symbol* sym;
  };
  std::vector<Cand> cands;
  for (const auto& [entryName, whenTy] : gen->genericEntries) {
    Symbol* esym = lookup(sc, entryName);
    if (!esym || (esym->kind != Symbol::ProcName && !esym->isEntryVar))
      continue; // undeclared entry: not a candidate
    if (matchWhenType(argTy, whenTy))
      cands.push_back({esym});
  }
  if (cands.empty()) {
    d_.error(e->loc, "no GENERIC entry matches the argument's attributes", "(41)");
    return false;
  }
  if (cands.size() > 1) {
    d_.error(e->loc, "ambiguous GENERIC reference: more than one entry matches", "(41)");
    return false;
  }
  e->sym = cands[0].sym;
  return true;
}

// Attribute-class match for a GENERIC WHEN selector (rule 41): precision,
// scale and length are wildcards; only the type kind matters. FIXED BINARY and
// FIXED DECIMAL are the same FIXED attribute class, so WHEN(FIXED BINARY)
// matches any FIXED argument regardless of base.
static TK whenClass(const Type& t) {
  switch (t.k) {
  case TK::FixedBin:
  case TK::FixedDec:
    return TK::FixedBin; // one FIXED class
  default:
    return t.k;
  }
}
bool Sema::matchWhenType(const Type& arg, const Type& when) {
  return whenClass(arg) == whenClass(when);
}

bool Sema::typeBuiltin(Expr* e, Proc* p) {
  // Names matching none of these are user function procedures and are
  // handled in typeExpr's general function-call path.
  // A ': ... :' designator outside the five enquiry built-ins (ADR-206/207/
  // 208) is never a value; diagnose it once instead of cascading per-builtin
  // arity/type errors.
  const bool isEnquiry = e->name == "NULL" || e->name == "DECLARESIZE" || e->name == "EPSILON" ||
                         e->name == "MAXVAL" || e->name == "MINVAL" ||
                         e->name == "SIZE" || e->name == "STG" || e->name == "STORAGE";
  if (e->name == "SIZE" || e->name == "STG" || e->name == "STORAGE") {
    if (e->args.size() != 1) {
      d_.error(e->loc, e->name + " takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    if (e->args[0]->kind == Expr::TypeTag) {
      Expr* a = e->args[0].get();
      long long bytes = -1;
      if (a->sym)
        bytes = typeStorageBytes(a->sym->ty);
      if (bytes < 0) {
        Scope* sc = p ? scopeFor(p) : rootScope_;
        auto words = splitDesignator(a->sval);
        if (words.size() == 1) {
          const Type* t = lookupOrdinal(sc, words[0]);
          if (!t)
            t = lookupAlias(sc, words[0]);
          if (t)
            bytes = typeStorageBytes(*t);
          else if (Symbol* vs = lookup(sc, words[0]))
            bytes = typeStorageBytes(vs->ty);
        }
      }
      if (bytes < 0) {
        d_.error(a->loc, e->name + " designator does not name a known type or variable", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      e->ival = bytes;
      e->args.clear();
    }
    return true;
  }
  if (e->name == "NULLENTRY") {
    e->ty = Type::entryTy();
    e->ty.limitedEntry = true;
    return true;
  }
  if (e->name == "POINTERVALUE" || e->name == "HANDLE") {
    if (e->args.size() != 1) {
      d_.error(e->loc, e->name + " takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::ptr();
    return true;
  }
  if (e->name == "ENTRYADDR") {
    if (e->args.size() != 1 || !e->args[0]->ty.isEntry()) {
      d_.error(e->loc, "ENTRYADDR takes one ENTRY argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::ptr();
    return true;
  }
  if (e->name == "ONPROC" || e->name == "ONPROCEDURE" || e->name == "ONLOC") {
    if (!e->args.empty()) {
      d_.error(e->loc, e->name + " takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(64);
    return true;
  }
  if (e->name == "ONCONDCOND") {
    if (!e->args.empty()) {
      d_.error(e->loc, e->name + " takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(64);
    return true;
  }
  if (e->name == "ONOFFSET") {
    if (!e->args.empty()) {
      d_.error(e->loc, e->name + " takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  if (e->name == "ONCHAR") {
    if (!e->args.empty()) {
      d_.error(e->loc, "ONCHAR takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(1);
    return true;
  }
  if (e->name == "ONCONDID" || e->name == "ONLINE" || e->name == "ONSUBSCRIPT" ||
      e->name == "ONLBOUND" || e->name == "ONHBOUND") {
    if (!e->args.empty()) {
      d_.error(e->loc, e->name + " takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  if (!isEnquiry) {
    for (const auto& a : e->args)
      if (a->kind == Expr::TypeTag) {
        d_.error(a->loc, "a ': ... :' designator is only allowed in an enquiry built-in", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
  }
  // NULL built-in (rule 123, Appendix 1): yields the null POINTER value.
  // With a designator (EXT, ADR-206) — NULL(:ENTRY:) / NULL(:LABEL:) — it
  // yields a typed null ENTRY / LABEL value instead.
  if (e->name == "NULL") {
    if (e->args.size() == 1 && e->args[0]->kind == Expr::TypeTag) {
      auto words = splitDesignator(e->args[0]->sval);
      if (words.size() == 1 && words[0] == "ENTRY") {
        e->ty = Type::entryTy();
        return true;
      }
      if (words.size() == 1 && words[0] == "LABEL") {
        e->ty = Type::labelTy();
        return true;
      }
      if (words.size() == 1 && words[0] == "FILE") {
        d_.error(e->args[0]->loc, "NULL(:FILE:) is not implemented in this stage", "(40)");
        e->ty = Type::voidTy();
        return true;
      }
      d_.error(e->args[0]->loc, "NULL designator must be :ENTRY:, :FILE: or :LABEL:", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args.empty())
      d_.error(e->loc, "NULL takes no arguments", "(123)");
    e->ty = Type::ptr();
    return true;
  }
  // DECLARESIZE (EXT, ADR-207): DECLARESIZE(:var:) -> FIXED BIN(31), the
  // declared static storage bytes of a variable (the maximum for VARYING).
  // The count is folded here so IRGen emits a constant (e->ival carries it).
  if (e->name == "DECLARESIZE") {
    if (e->args.size() != 1 || e->args[0]->kind != Expr::TypeTag) {
      d_.error(e->loc, "DECLARESIZE takes a ':variable:' designator", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    if (!a->sym || (a->sym->kind != Symbol::Var && a->sym->kind != Symbol::Param)) {
      d_.error(a->loc, "DECLARESIZE designator must name a declared variable", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    long long bytes = staticStoreBytes(a->sym->ty);
    if (bytes < 0) {
      d_.error(a->loc,
               "DECLARESIZE of a dynamically-sized variable is not implemented in this stage",
               "(13)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ival = bytes;
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // EPSILON/MAXVAL/MINVAL (EXT, ADR-208): float enquiries over a `:FLOAT...:`
  // designator. Every FLOAT lowers to a double, so the designator only has to
  // name a float type; precision details do not change the value.
  if (e->name == "EPSILON" || e->name == "MAXVAL" || e->name == "MINVAL") {
    if (e->args.size() != 1 || e->args[0]->kind != Expr::TypeTag) {
      d_.error(e->loc, std::string(e->name) + " takes a ':FLOAT ...:' designator", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    auto words = splitDesignator(e->args[0]->sval);
    if (words.empty() || words[0] != "FLOAT") {
      d_.error(e->args[0]->loc, std::string(e->name) + " designator must name a FLOAT type",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::flt(6);
    return true;
  }
  // OFFSETADD/OFFSETSUBTRACT/OFFSETDIFF (Y33-6003 builtins, rule (22)
  // locators; ADR-311): byte arithmetic on an OFFSET. ADD/SUBTRACT move an
  // offset by a numeric count (converted to FIXED BIN(31,0)) and yield an
  // OFFSET; DIFF yields the FIXED BIN(31,0) byte distance between two
  // offsets.
  if (e->name == "OFFSETADD" || e->name == "OFFSETSUBTRACT" || e->name == "OFFSETDIFF") {
    const bool diff = e->name == "OFFSETDIFF";
    if (e->args.size() != 2) {
      d_.error(e->loc,
               e->name + (diff ? " expects 2 arguments (offset, offset)"
                               : " expects 2 arguments (offset, bytes)"),
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isOffset() || e->args[0]->ty.isArray()) {
      d_.error(e->args[0]->loc, "the first argument to " + e->name + " must be an OFFSET", "(22)");
      e->ty = Type::voidTy();
      return true;
    }
    if (diff) {
      if (!e->args[1]->ty.isOffset() || e->args[1]->ty.isArray()) {
        d_.error(e->args[1]->loc, "the second argument to OFFSETDIFF must be an OFFSET", "(22)");
        e->ty = Type::voidTy();
        return true;
      }
      e->ty = Type::fixedBin(31, 0);
      return true;
    }
    if (!e->args[1]->ty.isNumeric() || e->args[1]->ty.isArray()) {
      d_.error(e->args[1]->loc, "the byte count of " + e->name + " must be a numeric scalar",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::offsetTy();
    return true;
  }
  // OFFSET(x, y) (Y33-6003, rule (22); ADR-319): convert a POINTER that
  // addresses a generation in the AREA y into an OFFSET. OFFSETVALUE (a
  // computational value to an offset) stays diagnosed: an OFFSET holds an
  // absolute address here, so an integer cannot name storage.
  if (e->name == "OFFSET") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "OFFSET expects 2 arguments (pointer, area)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isPointer() || e->args[0]->ty.isArray()) {
      d_.error(e->args[0]->loc, "the first argument to OFFSET must be a POINTER", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!isAreaRef(e->args[1].get())) {
      d_.error(e->args[1]->loc, "the second argument to OFFSET must be an AREA", "(22)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::offsetTy();
    return true;
  }
  if (e->name == "OFFSETVALUE") {
    d_.error(e->loc,
             "OFFSETVALUE is not implemented: an OFFSET holds an absolute address in "
             "this implementation, so an integer displacement cannot name storage",
             "(22)");
    e->ty = Type::voidTy();
    return true;
  }
  // ADDR built-in (rule 123, Appendix 1; Y33-6003 BASED storage builtin;
  // IBM ADDR storage-control): yields the address of a variable as a
  // POINTER value. An array element (rules 123,126, wishlist #4) is a
  // variable too: ADDR(A(i)) addresses the scaled element storage.
  if (e->name == "ADDR") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "ADDR takes one argument (a variable)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    // ADDR of a cross-section A(i, *) (rule 126): the address of the first
    // element of the reduced view. Replace each '*' axis with its lower bound
    // so the ordinary element-addressing path serves it; a dynamic star axis
    // stays diagnosed rather than reading a stale bound.
    if (a->kind == Expr::Subscript) {
      bool cross = false;
      for (const auto& ix : a->args)
        if (ix->kind == Expr::Star) {
          cross = true;
          break;
        }
      if (cross) {
        bool dyn = false;
        size_t sj = 0;
        for (auto& ix : a->args) {
          if (ix->kind != Expr::Star)
            continue;
          long long lb = 1;
          if (sj < a->ty.dims.size()) {
            const Dim& dk = a->ty.dims[sj];
            if (dk.lbDyn) {
              dyn = true;
              lb = dk.lb;
            } else {
              lb = dk.lb;
            }
            if (dk.dyn && !dk.lbDyn) {
              // ub dynamic but lb constant: served (lb constant).
            }
          }
          auto lit = std::make_unique<Expr>();
          lit->kind = Expr::IntLit;
          lit->ival = lb;
          lit->loc = a->loc;
          ix = std::move(lit);
          ++sj;
        }
        if (dyn) {
          d_.error(a->loc, "ADDR of a dynamic cross-section is not implemented in this stage",
                   "(126)");
          e->ty = Type::voidTy();
          return true;
        }
        a->ty = a->ty.elementType();
      }
    }
    bool ok = a->kind == Expr::VarRef || a->kind == Expr::Subscript;
    if (ok && a->sym && a->sym->kind == Symbol::ProcName)
      ok = false;
    if (a->kind == Expr::VarRef && a->isLabel) {
      e->ty = Type::labelTy();
      return true;
    }
    if (!ok) {
      d_.error(a->loc, "ADDR requires a variable or array element in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::ptr();
    return true;
  }
  // BYADDR marker (rule (38)): byaddr(s) passes a structure's own address so
  // callee writes are visible, opting out of the rule-127 by-value copy for
  // that call. Exactly one structure argument; the type rides through so
  // ordinary call-argument checking still applies. Anything but a direct
  // call argument is diagnosed at emission.
  if (e->name == "BYADDR") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "BYADDR takes one argument (a structure)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isStruct()) {
      d_.error(e->args[0]->loc, "BYADDR argument must be a structure", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = e->args[0]->ty;
    return true;
  }
  // SUBSTR built-in (M2): substr(s, i, n) yields a character string of
  // length n; the length must be a constant so the result type is sized.
  if (e->name == "SUBSTR") {
    if (e->args.size() != 3) {
      d_.error(e->loc, "SUBSTR expects 3 arguments (string, start, length)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "SUBSTR first argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[1]->ty.isNumeric() || !e->args[2]->ty.isNumeric()) {
      d_.error(e->loc, "SUBSTR start and length must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int n = e->args[2]->kind == Expr::IntLit ? (int)e->args[2]->ival : -1;
    if (n < 0) {
      // A runtime length (rule (123)): the result is VARYING over the
      // source's static maximum, with the live length fixed at emission.
      e->ty = Type::chr(e->args[0]->ty.len, true);
      return true;
    }
    e->ty = Type::chr(n);
    return true;
  }
  // INDEX built-in (M2): index(s1, s2) yields a FIXED BINARY position.
  if (e->name == "INDEX") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "INDEX expects 2 arguments (string, substring)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isChar()) {
      d_.error(e->loc, "INDEX arguments must be character strings", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // ABS built-in (M2): abs(x) preserves the numeric type of its argument.
  if (e->name == "ABS") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "ABS expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    // ABS of a complex is its magnitude, a real FLOAT; numeric args keep type.
    if (e->args[0]->ty.isComplex()) {
      e->ty = Type::flt(6);
      return true;
    }
    if (!e->args[0]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, "ABS argument must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = e->args[0]->ty;
    return true;
  }
  // SIGN built-in (rule (123), Appendix 1): returns -1, 0, or +1 for a
  // negative, zero, or positive numeric argument; result is FIXED BIN(31).
  if (e->name == "SIGN") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "SIGN takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, "SIGN argument must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // REVERSE (rule (123)): mirrors a string; returns same-length CHAR.
  if (e->name == "REVERSE") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "REVERSE expects 1 argument (string)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "REVERSE argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len);
    return true;
  }
  // LENGTH reads the current string length; MAXLENGTH reads its capacity.
  if (e->name == "LENGTH" || e->name == "MAXLENGTH") {
    if (e->args.size() != 1) {
      d_.error(e->loc, e->name + " expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() && !e->args[0]->ty.isBit()) {
      d_.error(e->args[0]->loc, e->name + " argument must be a string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // STRING concatenates a static character array in row-major element order.
  if (e->name == "STRING") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "STRING expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    const Type& a = e->args[0]->ty;
    if (!a.isArray() || !a.isChar() || a.isDynamic() || a.dims.size() != 1 ||
        e->args[0]->kind != Expr::VarRef) {
      d_.error(e->args[0]->loc,
               "STRING requires a plain static one-dimensional character array in this stage",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int extent = a.dims[0].ub - a.dims[0].lb + 1;
    e->ty = Type::chr(a.len * extent, a.varying);
    return true;
  }
  // SHA2DIGEST256(s) (z/OS 6.2): CHAR(20) raw digest (rule (123)).
  if (e->name == "SHA2DIGEST256") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "SHA2DIGEST256 expects 1 argument (string)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "SHA2DIGEST256 argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(20);
    return true;
  }
  // UUID4() -> CHAR(16) (rule (123)).
  if (e->name == "UUID4") {
    if (!e->args.empty()) {
      d_.error(e->loc, "UUID4 takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(16);
    return true;
  }
  // HEXENCODE/HEXENCODE8(s) -> CHAR(2*n) (rule (123)).
  if (e->name == "HEXENCODE" || e->name == "HEXENCODE8") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "HEXENCODE expects 1 argument (string)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "HEXENCODE argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len * 2);
    return true;
  }
  // MEMUVALID8(s) -> FIXED BIN(31,0) (rule (123)).
  if (e->name == "MEMUVALID8") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "MEMUVALID8 expects 1 argument (string)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "MEMUVALID8 argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // ADDDAYS(d, n) -> CHAR (same width as the input date) (rule (123)).
  if (e->name == "ADDDAYS") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "ADDDAYS expects 2 arguments (date, days)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, "ADDDAYS arguments must be (char, numeric)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len);
    return true;
  }
  // DAYSDIFF(d1, d2) -> FIXED BIN(31,0) (rule (123)).
  if (e->name == "DAYSDIFF") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "DAYSDIFF expects 2 arguments (date1, date2)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isChar()) {
      d_.error(e->args[0]->loc, "DAYSDIFF arguments must be (char, char)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // ISLEAP(d) -> BIT(1) (rule (123)).
  if (e->name == "ISLEAP") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "ISLEAP expects 1 argument (date)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "ISLEAP argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::bit(1);
    return true;
  }
  // LASTDAY(d) -> CHAR (same width as the input date) (rule (123)).
  if (e->name == "LASTDAY") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "LASTDAY expects 1 argument (date)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "LASTDAY argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len);
    return true;
  }
  // WEEKDAY(d) -> FIXED BIN(31,0), 1=Monday..7=Sunday (rule (123)).
  if (e->name == "WEEKDAY") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "WEEKDAY expects 1 argument (date)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "WEEKDAY argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // OMITTED/PRESENT (extension, ADR-119): test whether an OPTIONAL
  // parameter was omitted at the call (passed '*' or left out). Codegen
  // compares the by-reference slot against null.
  if (e->name == "OMITTED" || e->name == "PRESENT") {
    if (e->args.size() != 1) {
      d_.error(e->loc, e->name + " expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    if (a->kind != Expr::VarRef || !a->sym ||
        (a->sym->kind != Symbol::Var && a->sym->kind != Symbol::Param) || !a->sym->isOptional) {
      d_.error(a->loc, e->name + " takes an OPTIONAL parameter (ADR-119)", "");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::bit(1);
    return true;
  }
  // Scalar math built-ins (QR2.7, Appendix 1, <math.h> analogues): FLOOR,
  // CEIL, SQRT, EXP, LOG, SIN, COS, TAN, LOG2, LOG10, ATAN, SINH, COSH, TANH,
  // ATANH, ERF, ERFC, and the degree trig variants SIND, COSD, TAND, ATAND —
  // one numeric argument, FLOAT result.
  if (e->name == "FLOOR" || e->name == "CEIL" || e->name == "SQRT" || e->name == "EXP" ||
      e->name == "LOG" || e->name == "SIN" || e->name == "COS" || e->name == "TAN" ||
      e->name == "LOG2" || e->name == "LOG10" || e->name == "ATAN" || e->name == "SINH" ||
      e->name == "COSH" || e->name == "TANH" || e->name == "ATANH" || e->name == "ERF" ||
      e->name == "ERFC" || e->name == "SIND" || e->name == "COSD" || e->name == "TAND" ||
      e->name == "ATAND" || e->name == "ASIN" || e->name == "ACOS" || e->name == "CBRT") {
    if (e->args.size() != 1) {
      d_.error(e->loc, e->name + " expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, e->name + " argument must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::flt(6);
    return true;
  }
  // EXPONENT built-in (rule (123), Appendix 1): the binary exponent e such
  // that x = f * 2^e (0.5 <= |f| < 1); 0 for 0.0 or NaN. Returns FIXED BIN(63).
  if (e->name == "EXPONENT") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "EXPONENT expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, "EXPONENT argument must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(63, 0);
    return true;
  }
  // ATAN2(y, x) (CM5, Appendix 1): C-order two-argument arctangent.
  if (e->name == "ATAN2") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "ATAN2 expects 2 arguments (y, x)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, "ATAN2 arguments must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::flt(6);
    return true;
  }
  // Complex component/conjugate built-ins (QR2.2/CM5, Appendix 1): COMPLEX(a,b)
  // forms a complex value from a real and an imaginary part; REAL(z) and IMAG(z)
  // extract the real/imaginary part as a FLOAT; CONJG(z) returns the conjugate.
  if (e->name == "COMPLEX") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "COMPLEX expects 2 arguments (real, imaginary)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, "COMPLEX arguments must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::complexTy();
    return true;
  }
  if (e->name == "REAL" || e->name == "IMAG") {
    if (e->args.size() != 1) {
      d_.error(e->loc, e->name + " expects 1 argument (a complex value)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isComplex()) {
      d_.error(e->args[0]->loc, e->name + " argument must be a complex value", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::flt(6);
    return true;
  }
  if (e->name == "CONJG") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "CONJG expects 1 argument (a complex value)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isComplex()) {
      d_.error(e->args[0]->loc, "CONJG argument must be a complex value", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::complexTy();
    return true;
  }
  // TRUNC built-in (M2): trunc(x) preserves the numeric type of its arg.
  if (e->name == "TRUNC") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "TRUNC expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, "TRUNC argument must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = e->args[0]->ty;
    return true;
  }
  // PRECISION built-in (M2): precision(x, p) — x with p digits/bits of
  // precision, keeping x's base type (M0 model; the value is unchanged and
  // only the declared precision differs, so the storage width may change).
  if (e->name == "PRECISION") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "PRECISION expects 2 arguments in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, "PRECISION first argument must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int p = e->args[1]->kind == Expr::IntLit ? (int)e->args[1]->ival : -1;
    if (p <= 0) {
      d_.error(e->args[1]->loc, "PRECISION must be a positive integer constant", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Type t = e->args[0]->ty;
    t.prec = p;
    e->ty = t;
    return true;
  }
  // MIN built-in (rule (123)): min(a, b, ...) — the smallest of the numerics,
  // in their common arithmetic type (folded left to right).
  if (e->name == "MIN" || e->name == "MAX") {
    const char* nm = e->name.c_str();
    if (e->args.size() < 2) {
      d_.error(e->loc, std::string(nm) + " expects at least 2 arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Type common = e->args[0]->ty;
    for (auto& a : e->args) {
      if (!a->ty.isNumeric()) {
        d_.error(a->loc, std::string(nm) + " arguments must be numeric", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      common = arithResultType(common, a->ty);
    }
    e->ty = common;
    return true;
  }
  // MOD built-in (M2): mod(a, b) — remainder with the divisor's sign, in
  // the common arithmetic type.
  if (e->name == "MOD") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "MOD expects 2 arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, "MOD arguments must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = arithResultType(e->args[0]->ty, e->args[1]->ty);
    return true;
  }
  // ROUND built-in (M2): round(x, n). A FIXED DECIMAL argument rounded to a
  // constant digit count keeps its exactness: the result is a FIXED DECIMAL
  // with that scale, and the conversion does the rounding (ADR-006, ADR-276).
  // Every other shape — a FLOAT or FIXED BINARY argument, a runtime digit
  // count, a negative count — is a FLOAT, the library rounding.
  if (e->name == "ROUND") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "ROUND expects 2 arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, "ROUND arguments must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::flt(6);
    const Expr* xa = e->args[0].get();
    const Expr* na = e->args[1].get();
    // The digit count must be a constant integer. The folder may have
    // rewritten the literal as a decimal one (ADR-240), so both spellings
    // count as long as it has no fraction digits.
    const bool countIsInt =
        na->kind == Expr::IntLit || (na->kind == Expr::DecLit && na->decScale == 0);
    if (xa->ty.k == TK::FixedDec && countIsInt && na->ival >= 0) {
      // The result keeps the source's precision, widened by the extra
      // fraction digits when the count asks for more of them (the 31-digit
      // maximum is the ceiling; beyond it the float path takes over).
      long long prec = xa->ty.prec + std::max<long long>(0, na->ival - xa->ty.scale);
      if (prec <= 31)
        e->ty = Type::fixedDec((int)prec, (int)na->ival);
    }
    return true;
  }
  // REPEAT built-in (M2): repeat(s, n) — s repeated n times; the length
  // must be a constant so the result type is sized.
  if (e->name == "REPEAT") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "REPEAT expects 2 arguments (string, count)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "REPEAT first argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int n = e->args[1]->kind == Expr::IntLit ? (int)e->args[1]->ival : -1;
    if (n < 0) {
      d_.error(e->args[1]->loc, "REPEAT count must be a constant in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len * n);
    return true;
  }
  // VERIFY built-in (M2): verify(s, t[, start]) yields a FIXED BINARY
  // position — the 2-arg form searches from 1, the 3-arg merged-bridge form
  // from start (rule (123)).
  if (e->name == "VERIFY") {
    if (e->args.size() != 2 && e->args.size() != 3) {
      d_.error(e->loc, "VERIFY expects 2 or 3 arguments (string, set[, start])", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isChar()) {
      d_.error(e->loc, "VERIFY arguments must be (string, set[, start])", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (e->args.size() == 3 && !e->args[2]->ty.isNumeric()) {
      d_.error(e->args[2]->loc, "VERIFY start must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // TRANSLATE built-in (M2): translate(s, out, in) — same length as s.
  if (e->name == "TRANSLATE") {
    if (e->args.size() != 3) {
      d_.error(e->loc, "TRANSLATE expects 3 arguments (string, out, in)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isChar() || !e->args[2]->ty.isChar()) {
      d_.error(e->loc, "TRANSLATE arguments must be character strings", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len);
    return true;
  }
  // TRIM built-in (extension, ADR-107): trim(s[, pad]) — s minus
  // leading/trailing blanks (or pad-set characters); the result keeps
  // the input length, left-justified and blank-padded.
  if (e->name == "TRIM") {
    if (e->args.size() < 1 || e->args.size() > 2) {
      d_.error(e->loc, "TRIM expects 1 or 2 arguments (string[, pad])", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    for (auto& a : e->args)
      if (!a->ty.isChar()) {
        d_.error(a->loc, "TRIM arguments must be character strings", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
    e->ty = Type::chr(e->args[0]->ty.len);
    return true;
  }
  // TALLY built-in (extension, ADR-107): tally(x, y) — non-overlapping
  // occurrences of y in x, case-sensitive; zero when absent or null.
  if (e->name == "TALLY") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "TALLY expects 2 arguments (string, substring)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isChar()) {
      d_.error(e->loc, "TALLY arguments must be character strings", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // UPPERCASE built-in (Bridge B4, rule 123): uppercase(s) — s with
  // a-z folded to A-Z, other characters unchanged; same length as s.
  if (e->name == "UPPERCASE") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "UPPERCASE expects 1 argument (string)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "UPPERCASE argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len);
    return true;
  }
  // LOWERCASE/CENTER/SEARCH/VERIFY/RANK/COLLATE (rule (123)): merged
  // from the builtins bridge (libc-native, blank-padded, 1-based positions).
  if (e->name == "LOWERCASE") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "LOWERCASE expects 1 argument (string)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "LOWERCASE argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->args[0]->ty.len);
    return true;
  }
  if (e->name == "CENTER") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "CENTER expects 2 arguments (string, width)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, "CENTER arguments must be (string, width)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int n = e->args[1]->kind == Expr::IntLit ? (int)e->args[1]->ival : -1;
    if (n < 0) {
      d_.error(e->args[1]->loc, "CENTER width must be a constant in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(n);
    return true;
  }
  if (e->name == "SEARCH") {
    if (e->args.size() != 3) {
      d_.error(e->loc, "SEARCH expects 3 arguments (string, set, start)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar() || !e->args[1]->ty.isChar() || !e->args[2]->ty.isNumeric()) {
      d_.error(e->loc, "SEARCH arguments must be (string, set, start)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  if (e->name == "RANK") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "RANK expects 1 argument (string)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isChar()) {
      d_.error(e->args[0]->loc, "RANK argument must be a character string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  if (e->name == "COLLATE") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "COLLATE expects 1 argument (code)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric()) {
      d_.error(e->args[0]->loc, "COLLATE argument must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(1);
    return true;
  }
  // HIGH/LOW built-ins (M2): high(n)/low(n) — n copies of the top/bottom
  // collating character; n must be constant to size the result.
  if (e->name == "HIGH" || e->name == "LOW") {
    const char* nm = e->name == "HIGH" ? "HIGH" : "LOW";
    if (e->args.size() != 1) {
      d_.error(e->loc, std::string(nm) + " expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int n = e->args[0]->kind == Expr::IntLit ? (int)e->args[0]->ival : -1;
    if (n < 0) {
      d_.error(e->args[0]->loc, std::string(nm) + " length must be a constant in this stage",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(n);
    return true;
  }
  // DATE/TIME built-ins (M2): date() -> CHARACTER(8) 'YYYYMMDD', time()
  // -> CHARACTER(6) 'HHMMSS'; both take no arguments.
  if (e->name == "DATE" || e->name == "TIME" || e->name == "DATETIME") {
    if (!e->args.empty()) {
      d_.error(e->loc,
               std::string(e->name == "DATE"   ? "DATE"
                           : e->name == "TIME" ? "TIME"
                                               : "DATETIME") +
                   " takes no arguments",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(e->name == "DATE" ? 8 : e->name == "TIME" ? 6 : 14);
    return true;
  }
  // SYSPARM built-in (rule (123)): sysparm() -> CHARACTER(n) holding the
  // SYSPARM compiler-option value verbatim (empty when none was given).
  if (e->name == "SYSPARM") {
    if (!e->args.empty()) {
      d_.error(e->loc, "SYSPARM takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr((int)sysparm_.size());
    return true;
  }
  // ONCODE built-in (rules (91)-(94)): ONCODE() yields the current ERROR
  // code as FIXED BINARY(31): 1 inside an ERROR unit raised by SIGNAL,
  // 0 elsewhere. Takes no arguments.
  if (e->name == "ONCODE") {
    if (!e->args.empty()) {
      d_.error(e->loc, "ONCODE takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // SYSTEM built-in (rule (123)): SYSTEM(x) -> FIXED BIN(31) invoking the
  // command processor with the command string x (character, or converted
  // to character when numeric); returns the processor's exit code.
  if (e->name == "SYSTEM") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "SYSTEM takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    if (!a->ty.isChar() && !a->ty.isNumeric()) {
      d_.error(a->loc, "SYSTEM argument must be character or numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // FIXED built-in (rule (123)): FIXED(char) parses decimal text with
  // truncation, FIXED(numeric) truncates toward zero (the PL/I
  // FIXED(x) conversion entry point used by libnet's `port =
  // fixed(substr(url, pos+1))`). The optional p/q form takes the result
  // base from a fixed source; FLOAT is read as FLOAT DECIMAL (ADR-343).
  if (e->name == "FIXED") {
    if (e->args.empty() || e->args.size() > 3) {
      d_.error(e->loc, "FIXED expects 1-3 arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    const Type& a = e->args[0]->ty;
    if (e->args.size() == 1) {
      if (a.isComplex() && !a.isArray()) {
        // FIXED(complex) keeps the complex mode (the result has the base and
        // mode of x); both parts are truncated toward zero.
        e->ty = Type::complexTy();
        return true;
      }
      if (a.isChar() || a.isNumeric()) {
        // The one-argument form keeps the historical BIN(31,0) result so
        // existing FIXED(x) programs do not change (B11 compatibility tail).
        e->ty = Type::fixedBin(31, 0);
        return true;
      }
      d_.error(e->args[0]->loc, "FIXED argument must be character or numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    // Precision/scale form: p and q are integer constants, q defaults to 0.
    if (a.isArray() || a.isComplex() || (!a.isNumeric() && !a.isChar())) {
      d_.error(a.isArray() ? e->args[0]->loc : e->loc,
               "FIXED precision requires a scalar numeric or character value", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int p = 0, q = 0;
    auto readInteger = [&](size_t idx, const char* what, int& out) -> bool {
      ConstNum c;
      if (!constNumOf(e->args[idx].get(), c) || c.scale != 0 || c.value < (PliI128)INT_MIN ||
          c.value > (PliI128)INT_MAX) {
        d_.error(e->args[idx]->loc, std::string("FIXED ") + what + " must be an integer constant",
                 "(123)");
        return false;
      }
      out = (int)pli_to_i64(c.value);
      return true;
    };
    if (!readInteger(1, "precision", p)) {
      e->ty = Type::voidTy();
      return true;
    }
    if (e->args.size() == 3 && !readInteger(2, "scale", q)) {
      e->ty = Type::voidTy();
      return true;
    }
    // FLOAT is read as FLOAT DECIMAL, matching the ADR-343 source table;
    // Type does not retain the FLOAT base, so FLOAT BINARY stays a B11 tail.
    // A CHARACTER source is decimal too: its digits are decimal, so p counts
    // decimal digits (e.g. FIXED('1234', 9) holds 1234, IBM 446).
    const bool dec = a.k == TK::FixedDec || a.k == TK::Float || a.isChar();
    const int maxP = dec ? 31 : 127;
    if (p < 1 || p > maxP) {
      d_.error(e->args[1]->loc, "FIXED precision must be between 1 and " + std::to_string(maxP),
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    const int maxQ = dec ? (p > 18 ? 38 : 18) : 62;
    if (q < 0 || q > maxQ) {
      d_.error(e->args.size() == 3 ? e->args[2]->loc : e->args[1]->loc,
               "FIXED scale must be between 0 and " + std::to_string(maxQ), "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = dec ? Type::fixedDec(p, q) : Type::fixedBin(p, q);
    return true;
  }
  // FIXEDBIN/FIXEDDEC built-ins (rule (123), Appendix 1): convert x to a
  // fixed binary/decimal value. Explicit p/q must be constants; when both
  // are omitted IBM's source-type table derives them.
  if (e->name == "FIXEDBIN" || e->name == "FIXEDDEC") {
    const bool bin = e->name == "FIXEDBIN";
    const char* nm = e->name.c_str();
    if (e->args.empty() || e->args.size() > 3) {
      d_.error(e->loc, std::string(nm) + " expects 1-3 arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    const Type& a = e->args[0]->ty;
    if (a.isArray() || (!a.isNumeric() && !a.isChar() && !a.isBit())) {
      d_.error(e->args[0]->loc,
               std::string(nm) + " argument must be a scalar numeric, bit, "
                                 "or character value",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int p = 0, q = 0;
    const bool haveP = e->args.size() >= 2;
    const bool haveQ = e->args.size() >= 3;
    auto readInteger = [&](size_t idx, const char* what, int& out) -> bool {
      ConstNum c;
      if (!constNumOf(e->args[idx].get(), c) || c.scale != 0 || c.value < (PliI128)INT_MIN ||
          c.value > (PliI128)INT_MAX) {
        d_.error(e->args[idx]->loc, std::string(nm) + " " + what + " must be an integer constant",
                 "(123)");
        return false;
      }
      out = (int)pli_to_i64(c.value);
      return true;
    };
    if (haveP && !readInteger(1, "precision", p)) {
      e->ty = Type::voidTy();
      return true;
    }
    if (haveQ && !readInteger(2, "scale", q)) {
      e->ty = Type::voidTy();
      return true;
    }
    if (haveP) {
       const int maxP = bin ? 127 : 31;
      if (p < 1 || p > maxP) {
        d_.error(e->args[1]->loc,
                 std::string(nm) + " precision must be between 1 and " + std::to_string(maxP),
                 "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      // The conversion paths use a 64-bit power of two for BINARY and an
      // i64/i128 power of ten for DECIMAL; keep q inside those slots.
      const int maxQ = bin ? 62 : (p > 18 ? 38 : 18);
      if (haveQ && q > maxQ) {
        d_.error(e->args[2]->loc,
                 std::string(nm) + " scale must not exceed " + std::to_string(maxQ), "(123)");
        e->ty = Type::voidTy();
        return true;
      }
    }
    if (haveQ && q < 0) {
      d_.error(e->args[2]->loc, std::string(nm) + " scale must be nonnegative", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (haveP) {
      e->ty = bin ? Type::fixedBin(p, q) : Type::fixedDec(p, q);
      return true;
    }
    // The source-type table (IBM Appendix 1). The compiler's FLOAT type
    // does not retain its base, so it is read as FLOAT DECIMAL here; the
    // FLOAT base is part of B11's precision tail.
    int dp = 0, dq = 0;
    switch (a.k) {
    case TK::FixedBin:
      if (bin) {
        dp = a.prec;
        dq = a.scale;
      } else {
        dp = binToDecDigits(a.prec);
        dq = binToDecScale(a.scale);
      }
      break;
    case TK::FixedDec:
      if (bin) {
        dp = decToBinDigits(a.prec);
        dq = decToBinScale(a.scale);
      } else {
        dp = a.prec;
        dq = a.scale;
      }
      break;
    case TK::Float:
      if (bin)
        dp = std::min(63, ceilMulDiv(a.prec, 83, 25));
      else
        dp = std::min(31, a.prec);
      break;
    case TK::Bit:
      dp = bin ? 63 : binToDecDigits(63);
      break;
    case TK::Char:
      dp = bin ? decToBinDigits(std::max(1, a.len)) : 31;
      break;
    default:
      break;
    }
    const int maxQ = bin ? 62 : (dp > 18 ? 38 : 18);
    if (dq > maxQ) {
      d_.error(e->args[0]->loc,
               std::string(nm) + " source-derived scale must not exceed " + std::to_string(maxQ),
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = bin ? Type::fixedBin(dp, dq) : Type::fixedDec(dp, dq);
    return true;
  }
  // BINARY/DECIMAL/FLOAT built-in (rule (123), Appendix 1): convert x to
  // FIXED BINARY, FIXED DECIMAL, or FLOAT, with optional precision/scale.
  // BINARY(x[,p]), DECIMAL(x[,p[,s]]), FLOAT(x[,p]) — p/s must be constants.
  if (e->name == "BINARY" || e->name == "DECIMAL" || e->name == "FLOAT") {
    const char* nm = e->name.c_str();
    int lo = 1, hi = 3;
    if (e->name == "BINARY" || e->name == "FLOAT")
      hi = 2;
    if (e->args.size() < (size_t)lo || e->args.size() > (size_t)hi) {
      d_.error(e->loc,
               std::string(nm) + " expects " + std::to_string(lo) + "-" + std::to_string(hi) +
                   " arguments",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    const Type& a = e->args[0]->ty;
    if (!a.isChar() && !a.isNumeric()) {
      d_.error(e->args[0]->loc, std::string(nm) + " argument must be character or numeric",
               "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int p = 0, s = 0;
    if (e->args.size() >= 2) {
      if (e->args[1]->kind != Expr::IntLit) {
        d_.error(e->args[1]->loc, std::string(nm) + " precision must be a constant", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      p = (int)e->args[1]->ival;
    }
    if (e->args.size() >= 3) {
      if (e->args[2]->kind != Expr::IntLit) {
        d_.error(e->args[2]->loc, std::string(nm) + " scale must be a constant", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      s = (int)e->args[2]->ival;
    }
    if (e->name == "BINARY")
      e->ty = Type::fixedBin(p > 0 ? p : 31, s);
    else if (e->name == "DECIMAL")
      e->ty = Type::fixedDec(p > 0 ? p : 31, s);
    else
      e->ty = Type::flt(p > 0 ? p : 6);
    return true;
  }
  // CHAR built-in (rule (123)): CHAR(x) renders a scalar value as text
  // (the PL/I CHAR(x) conversion used by libnet's
  // `trim(char(moves))` and `'...' || char(port)` chains).
  if (e->name == "CHAR") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "CHAR expects 1 argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    const Type& a = e->args[0]->ty;
    if (a.isChar()) {
      e->ty = Type::chr(a.len);
      return true;
    }
    if (a.isNumeric() || a.isBit()) {
      e->ty = Type::chr(24); // decimal or %.6g image, blank-padded
      return true;
    }
    if (a.isComplex() && !a.isArray()) {
      // CHAR(complex) is the real image followed by a signed imaginary
      // image and I. The compiler's complex mode is FLOAT DECIMAL(6), so
      // IBM's intermediate length is 2*p+17 = 29.
      e->ty = Type::chr(2 * Type::complexTy().prec + 17);
      return true;
    }
    d_.error(e->args[0]->loc, "CHAR argument must be a scalar value in this stage", "(123)");
    e->ty = Type::voidTy();
    return true;
  }
  // EVENT built-in (rules (79),(82), QR2.8): EVENT(ev) polls an event's
  // completion status as BIT(1) ('1'B complete, '0'B incomplete).
  if (e->name == "EVENT") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "EVENT expects 1 argument (an EVENT variable)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    // An EVENT argument may be a scalar EVENT variable, an EVENT array element
    // ev(i), or an EVENT member S.EV (rules (79),(82)); each resolves to an
    // EVENT-typed reference whose live address the poll reads.
    const Type* et = nullptr;
    if (a->kind == Expr::VarRef && a->sym && a->sym->kind != Symbol::ProcName && a->ty.isEvent())
      et = &a->ty;
    else if (a->kind == Expr::Subscript && a->sym && a->ty.isEvent())
      et = &a->ty;
    if (!et) {
      d_.error(a->loc, "EVENT argument must be an EVENT variable or element", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::bit(1);
    return true;
  }
  // PRIORITY built-in/pseudo-variable (rule (79), QR2.8): takes a TASK
  // variable reference, yields FIXED BINARY(15,0). PRIORITY(t) = n is
  // handled as an assignment-target pseudo-variable (rule 86).
  if (e->name == "PRIORITY") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "PRIORITY expects 1 argument (a TASK variable)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    // A TASK argument may be a scalar TASK variable, a TASK array element
    // t(i), or a TASK member S.T (rules (79),(82)); each resolves to a
    // TASK-typed reference whose live address the built-in reads/writes.
    const Type* tt = nullptr;
    if (a->kind == Expr::VarRef && a->sym && a->sym->kind != Symbol::ProcName && a->ty.isTask())
      tt = &a->ty;
    else if (a->kind == Expr::Subscript && a->sym && a->ty.isTask())
      tt = &a->ty;
    if (!tt) {
      d_.error(a->loc, "PRIORITY argument must be a TASK variable or element", "(79)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(15, 0);
    return true;
  }
  // MULTIPLY built-in (M2): multiply(a, b) — product of two numerics; for
  // FIXED operands the result scale is the sum of the operand scales.
  if (e->name == "MULTIPLY") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "MULTIPLY expects 2 arguments in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, "MULTIPLY arguments must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = mulResultType(e->args[0]->ty, e->args[1]->ty);
    return true;
  }
  // DIVIDE built-in (M2): divide(a, b) — quotient of two numerics, computed
  // in floating point (M0 model, ADR-014; exact decimal division is M2).
  if (e->name == "DIVIDE") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "DIVIDE expects 2 arguments in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, "DIVIDE arguments must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::flt(std::max(6, std::max(e->args[0]->ty.prec, e->args[1]->ty.prec)));
    return true;
  }
  // ADD/SUBTRACT built-in (rule (123), Appendix 1): a+b / a-b as the common
  // arithmetic type, or as FIXED BINARY(p,s) when precision/scale override
  // is given. The 3rd/4th args must be constant integers.
  if (e->name == "ADD" || e->name == "SUBTRACT") {
    const char* nm = e->name.c_str();
    if (e->args.size() < 2 || e->args.size() > 4) {
      d_.error(e->loc, std::string(nm) + " expects 2-4 arguments (a, b [, p [, s]])", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isNumeric() || !e->args[1]->ty.isNumeric()) {
      d_.error(e->loc, std::string(nm) + " arguments must be numeric", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    // Precision/scale override: result is FIXED BINARY(p, s), s defaults to 0.
    if (e->args.size() >= 3) {
      int p = (int)e->args[2]->ival;
      int s = e->args.size() >= 4 ? (int)e->args[3]->ival : 0;
      if (e->args[2]->kind != Expr::IntLit || p <= 0 ||
          (e->args.size() >= 4 && (e->args[3]->kind != Expr::IntLit || s < 0))) {
        d_.error(e->loc, std::string(nm) + " precision/scale must be constants", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      e->ty = Type::fixedBin(p, s);
    } else {
      e->ty = arithResultType(e->args[0]->ty, e->args[1]->ty);
    }
    return true;
  }
  // Array attribute built-ins (M2, rules (12),(13),(123)): LBOUND/HBOUND/
  // DIM/DIMENSION of an array. With constant bounds these fold to
  // compile-time values; the first argument must be an unsubscripted array.
  // An optional second integer-constant argument selects the axis (1-based);
  // without it LBOUND/HBOUND report the first axis and DIM the total count.
  if (e->name == "LBOUND" || e->name == "HBOUND" || e->name == "DIM" || e->name == "DIMENSION") {
    if (e->args.size() != 1 && e->args.size() != 2) {
      d_.error(e->loc, e->name + " takes an array and an optional axis in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    // An unsubscripted array reference: a plain array variable/parameter
    // (A or x(k)) or a qualified structure member array (S.V). a->ty is the
    // resolved reference type, which is the array for an unsubscripted VarRef.
    // A scalar CONTROLLED numeric variable is a 1-D dynamic array whose bound
    // comes from ALLOCATE (rules (13),(89)), so it counts as an array here.
    bool isArr = a->kind == Expr::VarRef && a->sym && a->ty.isArray();
    bool isCtlDyn = a->kind == Expr::VarRef && a->sym && a->sym->controlled && !a->ty.isArray() &&
                    !a->ty.isChar() && !a->ty.isStruct() && !a->ty.isPointer() && !a->ty.isVoid() &&
                    (a->ty.isNumeric() || a->ty.isBit()) && a->memberPath.empty();
    if (!isArr && !isCtlDyn) {
      d_.error(a->loc, e->name + " argument must be an array in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (e->args.size() == 2) {
      Expr* n = e->args[1].get();
      if (n->kind != Expr::IntLit) {
        d_.error(n->loc, e->name + " axis must be an integer constant in this stage", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      long long rank = isCtlDyn ? 1 : (long long)a->ty.dims.size();
      if (n->ival < 1 || n->ival > rank) {
        d_.error(n->loc,
                 e->name + " axis " + std::to_string(n->ival) + " out of range (1.." +
                     std::to_string(rank) + ")",
                 "(123)");
        e->ty = Type::voidTy();
        return true;
      }
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // Array reduction built-ins (M2, rule (123)): SUM/PROD reduce a numeric
  // array to its element type; ANY/ALL/EVERY/SOME reduce a BIT array or BIT
  // expression to BIT(1). EVERY ≡ ALL, SOME ≡ ANY (IBM PL/I).
  if (e->name == "SUM" || e->name == "PROD" || e->name == "ANY" || e->name == "ALL" ||
      e->name == "EVERY" || e->name == "SOME") {
    if (e->args.size() != 1) {
      d_.error(e->loc, e->name + " takes one array argument in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    Expr* a = e->args[0].get();
    const bool isAllAny = (e->name == "ALL" || e->name == "ANY");
    const bool isEverySome = (e->name == "EVERY" || e->name == "SOME");
    const bool isBitReduce = isAllAny || isEverySome;
    // An unsubscripted array reference, including a qualified structure member
    // array (S.V); a->ty is the resolved array reference type.
    bool isArr = a->kind == Expr::VarRef && a->sym && a->ty.isArray();
    if (isArr) {
      const Type& el = a->ty.elementType();
      // Reduction accumulators hold single bits; wider elements stay out.
      if (el.isBit() && el.len > 1) {
        d_.error(a->loc, e->name + " over a BIT(n>1) array is not implemented in this stage",
                 "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      if (isBitReduce) {
        if (!el.isBit()) {
          d_.error(a->loc, e->name + " requires a BIT array in this stage", "(123)");
          e->ty = Type::voidTy();
          return true;
        }
        e->ty = Type::bit(1);
      } else {
        if (el.isChar() || !el.isNumeric()) {
          d_.error(a->loc, e->name + " requires a numeric array in this stage", "(123)");
          e->ty = Type::voidTy();
          return true;
        }
        e->ty = el;
      }
      return true;
    }
    // An element-wise expression over whole arrays of one matching shape
    // (rule (123); QR2.1): validated here, expanded to an array temp in
    // assignment or RETURN, diagnosed at the backstop anywhere else.
    Type shape;
    if (reduceArgShapeOk(a, shape)) {
      if (isBitReduce && !a->ty.isBit()) {
        d_.error(a->loc, e->name + " requires a BIT expression in this stage", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      if (!isBitReduce && (a->ty.isChar() || !a->ty.isNumeric())) {
        d_.error(a->loc, e->name + " requires a numeric expression in this stage", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      pendingReduces_.push_back({e, p});
      e->ty = isBitReduce ? Type::bit(1) : a->ty;
      return true;
    }
    d_.error(a->loc, e->name + " argument must be an array in this stage", "(123)");
    e->ty = Type::voidTy();
    return true;
  }
  // COPY(s,n) repeats either character or bit string positions. MAXLENGTH is
  // a restricted expression, so it also determines a static result capacity.
  if (e->name == "COPY") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "COPY takes two arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    const Type& source = e->args[0]->ty;
    if (!source.isChar() && !source.isBit()) {
      d_.error(e->args[0]->loc, "COPY argument 1 must be a string", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int n = e->args[1]->kind == Expr::IntLit ? (int)e->args[1]->ival : -1;
    Expr* count = e->args[1].get();
    if (count->kind == Expr::Call && count->name == "MAXLENGTH" && count->args.size() == 1)
      n = count->args[0]->ty.len;
    if (n < 0) {
      d_.error(e->args[1]->loc, "COPY count must be a constant in this stage", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = source.isChar() ? Type::chr(source.len * n) : Type::bit(source.len * n);
    return true;
  }
  // ISOCHAR (IBM extension, ADR-193): ISOCHAR(i1, i2) -> CHARACTER(n) where
  // n = i2 - i1 + 1, containing the characters with code points i1..i2.
  if (e->name == "ISOCHAR") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "ISOCHAR takes two arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    for (size_t i = 0; i < e->args.size(); ++i) {
      if (!e->args[i]->ty.isNumeric()) {
        d_.error(e->args[i]->loc, "ISOCHAR arguments must be numeric", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
    }
    e->ty = Type::chr(256); // max span for 8-bit code points
    return true;
  }
  // BOOL (rule (123), Appendix 1): BOOL(b1, b2, b3) -> if b1 then b2 else b3.
  // b1 is BIT(1); b2/b3 must have a common type, the result has that type.
  if (e->name == "BOOL") {
    if (e->args.size() != 3) {
      d_.error(e->loc, "BOOL takes three arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (!e->args[0]->ty.isBit() || e->args[0]->ty.len != 1) {
      d_.error(e->args[0]->loc, "BOOL argument 1 must be BIT(1)", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    if (e->args[1]->ty != e->args[2]->ty) {
      d_.error(e->loc, "BOOL arguments 2 and 3 must have the same type", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = e->args[1]->ty;
    return true;
  }
  // ONKEY (rule (123), Appendix 1): ONKEY() -> BIT(1) indicating whether a
  // SIGNAL is pending in the current ON handler chain. Takes no arguments.
  if (e->name == "ONKEY") {
    if (!e->args.empty()) {
      d_.error(e->loc, "ONKEY takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::bit(1);
    return true;
  }
  // ONSOURCE (rule (123), Appendix 1): ONSOURCE() -> FIXED BIN(15) key of the
  // current SIGNAL's source procedure (0 if no SIGNAL is active). Takes none.
  if (e->name == "ONSOURCE") {
    if (!e->args.empty()) {
      d_.error(e->loc, "ONSOURCE takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(15, 0);
    return true;
  }
  // ONFILE (rule (123), Appendix 1): ONFILE() -> CHARACTER(32) naming the file
  // of the current I/O condition (blank when none is active). Takes none.
  if (e->name == "ONFILE") {
    if (!e->args.empty()) {
      d_.error(e->loc, "ONFILE takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::chr(32);
    return true;
  }
  // CURRENTSIZE (rule (123), Appendix 1): CURRENTSIZE(x) -> the storage size
  // (in bytes/units) currently allocated to x. x may be any variable.
  if (e->name == "CURRENTSIZE") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "CURRENTSIZE takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // EMPTY (rule (123), Appendix 1): EMPTY() -> AREA. Returns a null AREA handle.
  if (e->name == "EMPTY") {
    if (!e->args.empty()) {
      d_.error(e->loc, "EMPTY takes no arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::areaTy();
    return true;
  }
  // FILEOPEN (rule (123), Appendix 1): FILEOPEN(x) -> BIT(1) = 1 if file x is
  // open, 0 otherwise. x is an EXTERNAL file (by name) or a file designator.
  if (e->name == "FILEOPEN") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "FILEOPEN takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::bit(1);
    return true;
  }
  // LINENO (rule (123), Appendix 1): LINENO(x) -> FIXED BIN(31) line number of
  // the file x (1-based), 0 if closed or no line tracking.
  if (e->name == "LINENO") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "LINENO takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // PAGENO (rule (123), Appendix 1): PAGENO(x) -> FIXED BIN(31) page number of
  // the file x, 0 if closed or no page tracking.
  if (e->name == "PAGENO") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "PAGENO takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    e->ty = Type::fixedBin(31, 0);
    return true;
  }
  // IDENTICAL (rule (123), Appendix 1): IDENTICAL(a, b) -> BIT(1) = 1 if a and
  // b have identical types and values (element-wise for aggregates), 0 otherwise.
  if (e->name == "IDENTICAL") {
    if (e->args.size() != 2) {
      d_.error(e->loc, "IDENTICAL takes two arguments", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    // Unions overlay members with no active-member tracking in this stage;
    // VARYING strings compare by live length and dynamic member arrays by
    // live bounds, neither of which the lowering resolves below the top
    // level; arrays of aggregates carry padding with no value semantics.
    // Diagnose any of those shapes rather than miscompare.
    std::function<bool(const Type&)> hasUnion = [&](const Type& t) -> bool {
      if (t.isUnion)
        return true;
      if (t.isArray())
        return hasUnion(t.elementType());
      if (t.isStruct())
        for (auto& m : t.members)
          if (hasUnion(m->ty))
            return true;
      return false;
    };
    // True for aggregate shapes below the top level that the struct folder
    // cannot compare: dynamic or aggregate-element arrays, and VARYING
    // members (top-level dynamic arrays pair live bounds directly).
    std::function<bool(const Type&, int)> badNested = [&](const Type& t, int depth) -> bool {
      if (t.isArray()) {
        const Type& el = t.elementType();
        if (el.isStruct() || el.isArea() || el.isUnion || el.varying)
          return true;
        return depth > 0 && t.isDynamic();
      }
      if (t.isStruct())
        for (auto& m : t.members)
          if (m->ty.varying || badNested(m->ty, depth + 1))
            return true;
      return false;
    };
    for (auto& arg : e->args) {
      if (hasUnion(arg->ty)) {
        d_.error(arg->loc, "IDENTICAL over unions is not implemented in this stage", "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      if (badNested(arg->ty, 0)) {
        d_.error(arg->loc, "IDENTICAL over this aggregate shape is not implemented in this stage",
                 "(123)");
        e->ty = Type::voidTy();
        return true;
      }
      // An element of an array of aggregates (arr(i) holding a structure)
      // has the same padding problem one level down.
      if (arg->kind == Expr::Subscript && arg->sym && arg->sym->ty.isArray() &&
          arg->ty.isStruct()) {
        d_.error(arg->loc, "IDENTICAL over arrays of aggregates is not implemented in this stage",
                 "(123)");
        e->ty = Type::voidTy();
        return true;
      }
    }
    e->ty = Type::bit(1);
    return true;
  }
  // UNSPEC (rule (123), ADR-196): UNSPEC(x) returns the raw storage of x as a
  // BIT string whose length in bits is the storage size of x.
  if (e->name == "UNSPEC") {
    if (e->args.size() != 1) {
      d_.error(e->loc, "UNSPEC takes one argument", "(123)");
      e->ty = Type::voidTy();
      return true;
    }
    int bits = e->args[0]->ty.intBits();
    e->ty = Type::bit(bits);
    return true;
  }
  return false;
}
