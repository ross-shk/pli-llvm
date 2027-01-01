// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// sema.h — declaration processing, name resolution and expression typing.
#pragma once
#include "ast.h"
#include "diag.h"
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

struct HExpr; // forward decl; dynamic array bounds are lowered to HIR in hir.cpp

struct Symbol {
  std::string name;
  Type ty{};
  SourceLoc loc{};
  enum Kind { Var, Param, ProcName, Generic } kind = Var;
  bool isStatic = false;      // STATIC storage: an LLVM global
  bool external = false;      // EXTERNAL (rule (42)): shared across translation units
  bool implicit = false;      // created by the implicit-declaration rule
  bool isEntry = false;       // external C entry (DECLARE ... ENTRY): no body
  bool isEntryVar = false;    // ENTRY ... VARIABLE (IBM extension, ADR-171): procedure value
  bool isValue = false;       // VALUE named constant (extension, ADR-108): reassignment diagnosed
  bool isOptional = false;    // OPTIONAL parameter (extension): may be omitted at a call
  bool isCond = false;        // DECLARE name CONDITION; (rule 9) programmer-named condition
  int condKey = 0;            // assigned condition dispatch key when hasCondKey
  bool hasCondKey = false;    // per-declaration key (INTERNAL conditions)
  bool paramByVal = false;    // parameter declared BYVALUE
  bool paramByAddr = false;   // parameter declared BYADDR
  int paramDir = 0;           // parameter INONLY/INOUT/OUTONLY (1/2/3)
  bool limitedEntry = false;  // LIMITED on an ENTRY declaration/variable
  int handleId = 0;           // typed HANDLE target strong struct id
  bool fileAttr = false;      // FILE variable (rules 39,40): a named file
  bool fileNonprint = false;  // NONPRINT (ADR-204): stream writes to this file discarded
  bool filePrint = false;     // PRINT (rule 40): stream file with page/line formatting
  int fileSlot = -1;          // runtime slot index for a FILE variable (100-103)
  bool openRecord = false;    // OPEN ... RECORD SEQUENTIAL (rules (101),(112))
  bool openKeyed = false;     // OPEN ... RECORD KEYED (rules (100),(101),(112),(113))
  bool openDirect = false;    // OPEN ... RECORD DIRECT (rules (100),(101),(112),(113))
  bool openBackwards = false; // OPEN ... BACKWARDS (rule 101): read in reverse
  std::vector<Type> entryParams; // ENTRY(...) descriptor, for codegen
  bool entryIsFunction = false;  // ENTRY ... RETURNS(...): an external function entry
  Type entryRetTy;               // the RETURNS(...) result type of an ENTRY declaration
  // Dynamic member paths (rule 13) for the ENTRY's RETURNS structure.
  std::vector<std::vector<unsigned>> entryRetDynMemberPaths;
  bool entryByValue = false;          // ENTRY OPTIONS(LINKAGE(SYSTEM)/BYVALUE) (rule (34))
  std::vector<std::string> entryUses; // USES(...) interface metadata (rules (34),(38))
  std::vector<std::string> entrySets; // SETS(...) interface metadata (rules (34),(38))
  // REDUCIBLE (1) / IRREDUCIBLE (-1) entry-name attribute (rule (34)): an
  // optimization hint. Recorded as interface metadata; the decision layer
  // performs no interprocedural value numbering, so it changes no code.
  int reducible = 0;
  // ABNORMAL(label) (rule (38)): a CALL through this entry returns to that label
  // instead of the statement after the CALL. Empty = the normal return point.
  // The label lives in the declaring procedure's block, so only calls from that
  // procedure can use it (abnormalOwner records which one declared it).
  std::string abnormalLabel;
  Proc* abnormalOwner = nullptr;
  // GENERIC dispatch matrix (rule 41): entry name → WHEN attribute-class type.
  // Populated when a DECLARE name carries the GENERIC attribute; call sites
  // match an argument's attribute class against it to select an entry.
  std::vector<std::pair<std::string, Type>> genericEntries;
  std::string irName;            // "@pli_g_x" / "%x.addr" / "%x.ptr" (ADR-393: identifier segments lowercase)
  Proc* proc = nullptr;          // for ProcName
  Proc* owner = nullptr;         // the procedure that declares this variable (static link)
  Stmt* entry = nullptr;         // if this ProcName is an ENTRY statement (rule 56)
  Expr* initExpr = nullptr;      // folded INITIAL constant, rule (26)
  std::vector<Expr*> initElems;  // folded INITIAL element list for arrays, rule (26)
  Expr* initCall = nullptr;      // INITIAL(CALL f(...)) call expr (rule 27), lowered to HIR
  HExpr* initCallH = nullptr;    // the lowered INITIAL CALL expression, for codegen
  Symbol* definedBase = nullptr; // DEFINED on this variable's storage (rule 24); null = none
  // DEFINED ... POSITION(n) (rule 24): the item starts this many bytes into the
  // base (n-1, since IBM counts the base's characters from 1 and a CHARACTER
  // is one byte here). Zero when the overlay starts at the base's first byte.
  long long definedPos = 0;
  // BASED (rule 25): the POINTER variable that addresses this based structure's
  // storage; a based symbol has no own storage, its address is the pointer value.
  Symbol* basedBase = nullptr;
  // Bare BASED (rule 25): no locator is declared, so every reference to this
  // based variable must be explicitly locator-qualified (rule (124)).
  bool basedNoPtr = false;
  bool isBased() const { return basedBase != nullptr || basedNoPtr; }
  bool controlled = false; // CONTROLLED (rule (15), ADR-140): generation-stack storage
  int ctlSlot = -1;        // runtime generation-stack slot index (87-90)
  // WS-K8 (ADR-257): the compiler can address this CONTROLLED variable
  // directly — it keeps the current generation's address in a slot and takes
  // the length from the declared extent, so a reference costs a load instead
  // of a runtime call. Set by the module-wide qualification.
  bool ctlDirect = false;
  // AREA (rule (20)): the region's byte size, a compile-time constant (default
  // 1000, the IBM default). The runtime region is created at procedure entry.
  long long areaSize = 1000;
  // OFFSET (rule (22)): the associated AREA named by OFFSET(area); null when
  // the offset is unassociated. Used to validate ALLOCATE/FREE ... IN(area).
  Symbol* offsetArea = nullptr;
  // For a DEFINED base that is a subscripted reference (rule 126):
  // definedConst holds one fixed index per base axis. An iSUB slot (rule 134)
  // instead names the item subscript that drives it: the base index is
  // `definedSlotMult * item_index + definedSlotAdd`. The same item axis may
  // drive several base axes (a diagonal overlay). definedSlotAxis is empty
  // when the base is not an iSUB overlay.
  std::vector<long long> definedConst;
  std::vector<int> definedSlotAxis; // per base axis: item axis, or -1 for a constant
  std::vector<long long> definedSlotMult;
  std::vector<long long> definedSlotAdd;
  bool hasIsubOverlay() const { return !definedSlotAxis.empty(); }
  // Runtime base subscripts of a DEFINED element overlay (rule 24), one entry
  // per base axis; null for a compile-time constant. Each is re-evaluated at
  // every reference to the defined item, with a SUBSCRIPTRANGE check.
  std::vector<HExpr*> definedIdx;
  // Runtime upper-bound expression of a dynamic array's first axis (rule (13)),
  // lowered to HIR during AST->HIR lowering; null for a constant array. Used by
  // irgen to size and bounds-check the dynamic array.
  HExpr* dynUb = nullptr;
  // Per-axis runtime upper-bound expressions for a dynamic array (rule (13)),
  // one entry per axis; null where that axis is constant. [0] mirrors dynUb.
  std::vector<HExpr*> dynUbAxes;
  // The lowered runtime lower-bound expression of a dynamic array (rule (13)),
  // the mirror of `dynUb`; null when the lower bound is constant.
  HExpr* dynLb = nullptr;
  // Per-axis runtime lower-bound expressions (rule (13)); [0] mirrors dynLb.
  std::vector<HExpr*> dynLbAxes;
  // The lowered runtime length expression of an adjustable `CHAR(expr)`
  // declaration (rule (18)); null unless the declaration named an explicit
  // length expression. Used by irgen to size CONTROLLED generations at each
  // ALLOCATE. Lowered from DeclItem::slenExpr during AST->HIR lowering.
  HExpr* dynLenExpr = nullptr;
  // True when the declaration named `CHAR(expr)` (rule (18)): the descriptor
  // sizes CONTROLLED generations when an ALLOCATE names no size (rule (89)).
  // Set by sema; lets ALLOCATE checking distinguish `CHAR(*)` (needs a size)
  // from `CHAR(expr)` (bare ALLOCATE is complete).
  bool declHasLen = false;
  // A dynamic (runtime-extent) array that is a structure member (rule 13), with
  // its field path (the indices memberAddr walks) and its lowered bound exprs.
  // Lowered from DeclItem::dynMembers during AST->HIR lowering.
  struct DynMemberH {
    std::vector<unsigned> path;
    HExpr* ub = nullptr;
    HExpr* lb = nullptr;
  };
  std::vector<DynMemberH> dynMembers;
  // Sema-time dynamic member info (rule 13): paths and bound expressions (Expr*),
  // copied from DeclItem::dynMembers so LIKE declarations can inherit them.
  struct SemaDynMemberInfo {
    std::vector<unsigned> path;
    Expr* ub = nullptr;
    Expr* lb = nullptr;
  };
  std::vector<SemaDynMemberInfo> semaDynMembers;

  // Fully constructed array descriptor for this symbol (if array).
  // Built at declaration after bounds are known; for parameters, built
  // at call site from hidden args.
  std::unique_ptr<ArrayDesc> arrayDesc;

  // For parameters: the expected descriptor shape from the ENTRY declaration.
  std::vector<AxisDesc> paramAxes; // mirrors Type::paramAxes

  // For adjustable CHAR(*): the hidden length parameter index.
  int charStarLenParamIdx = -1;
};

struct Scope {
  Scope* parent = nullptr;
  // The scope of the procedure this scope belongs to. A BEGIN block opens a
  // child scope (rule (68)), but an implicit declaration (rule (130)) is
  // established in the procedure's scope, so the name is visible outside the
  // block that first used it.
  Scope* procScope = nullptr;
  std::unordered_map<std::string, Symbol*> tab;
  std::vector<Symbol*> order; // declaration order, for deterministic output
  // DEFINE ALIAS types (extension, ADR-114): a separate namespace from
  // variables, so an alias never collides with a variable of any type.
  std::unordered_map<std::string, Type> aliases;
  std::unordered_map<std::string, Type> ordinals; // DEFINE ORDINAL types (extension, ADR-404)
};

class Sema {
public:
  explicit Sema(Diags& d) : d_(d) {}
  void setSysparm(std::string v) { sysparm_ = std::move(v); }
  const std::string& sysparm() const { return sysparm_; }
  // WS-A5 (ADR-266): opt-in warning for an AUTOMATIC read before it is set.
  void setWarnUnset(bool v) { warnUnset_ = v; }
  bool run(Program& prog, bool compileOnly = false);

  // Symbols that require storage, in declaration order.
  const std::vector<Symbol*>& storage() const { return storage_; }

  // External entries (DECLARE ... ENTRY) to forward-declare, in decl order.
  const std::vector<Symbol*>& entries() const { return entries_; }

private:
  Scope* scopeFor(Proc* p);
  Symbol* lookup(Scope* sc, const std::string& n);
  Symbol* declare(Scope* sc, const std::string& n, Type t, SourceLoc l, Symbol::Kind k,
                  bool isStatic);
  Symbol* implicitDeclare(Scope* sc, const std::string& n, SourceLoc l, bool isStatic);

  void processProc(Proc* p);
  // Resolve a structure-valued function's RETURNS name (rule 127): deep-copy the
  // referenced structure variable's type into p->retTy. Runs after all
  // declarations are collected, so the template is visible in the proc's scope.
  void resolveStructReturn(Proc* p);
  // Bottom-up: fill each Proc::env with the enclosing variables its subtree
  // accesses, so codegen can thread a static link (M1, removes ADR-010 dev).
  void computeEnv(Proc* p);
  void addEnv(std::vector<Symbol*>& env, Symbol* s);
  // Rule (8): record a static-link use of `s` and its BASED/DEFINED bases.
  void noteStaticUse(Proc* p, Symbol* s);
  // Rule (5): every procedure in a static call cycle must carry RECURSIVE.
  // Runs after all bodies are typed so CALL and function-reference callees
  // are resolved; reports one error at each non-recursive cycle member.
  void checkRecursion();
  // WS-A5 (ADR-266): warn where an AUTOMATIC local is read before the walk can
  // prove it is set on every path. Runs last: every reference is resolved.
  void checkUnset(Program& prog);
  void collectCallees(const std::vector<StmtP>& body, std::vector<Proc*>& out);
  void collectStmtCallees(const Stmt* s, std::vector<Proc*>& out);
  void collectExprCallees(const Expr* e, std::vector<Proc*>& out);
  void collectInitItemCallees(const InitItem& item, std::vector<Proc*>& out);
  // Is `p` nested (directly or transitively) inside `anc`?
  bool isDescendantOf(Proc* p, Proc* anc);
  // Turn a parameter name list into by-reference Param symbols in `sc`, so the
  // same storage is shared when a name repeats (proc param vs ENTRY param).
  void resolveParams(Scope* sc, Proc* p, const std::vector<std::string>& names,
                     std::vector<Symbol*>& out);
  // Resolve a procedure's own parameters and its ENTRY statements' parameters
  // (rules (34),(56)); safe to call twice, the second call is a no-op.
  void resolveProcParams(Proc* p);
  void collectDecls(std::vector<StmtP>& body, Scope* sc, Proc* p, bool isStatic);
  void collectLabels(Stmt* s,
                     std::vector<const Stmt*>& chain); // gather GO TO targets defined in this proc
  void checkStmt(Stmt* s, Scope* sc, Proc* p);
  // Check one statement and return its ELSE successor, if any.
  Stmt* checkStmtOne(Stmt* s, Scope* sc, Proc* p);
  // The WS-K8 qualification (ADR-257): for each CONTROLLED symbol, the
  // procedures that change its generation, and whether every allocation used
  // the declared extent.
  struct CtlTouch {
    std::set<Proc*> procs;      // the procedures that change its generation
    bool extentDiffers = false; // an allocation used a different extent
    bool starReuse = false;     // an allocation reused the '*' extent
  };
  std::map<Symbol*, CtlTouch> ctlTouches_;
  // Rule (91): reject ON-unit constructs that need the establishing frame
  // (automatic-variable access, RETURN, nested ON, DECLARE, ENTRY). The unit
  // was already type-checked by checkStmt, so symbol references are resolved.
  void checkOnUnit(Stmt* u, Proc* p);
  // Extension (ADR-109): resolve PACKAGE EXPORTS against hoisted members,
  // marking listed member procedures external. Runs before pass 1.
  void resolvePackageExports();
  // Extension (ADR-109): a package contributes scope and linkage only —
  // diagnose package-level data and non-member statements in its body.
  void processPackage(Proc* p);
  // Rules (94),(99): resolve a condition to its dispatch key
  // (0 means ERROR, negative Stmt::k*CondKey are the fixed conditions,
  // else a hash of the condition name — the same name yields the same key
  // across separately compiled objects, which an index into
  // prog_->condNames would not). A programmer-named name already declared as
  // a variable, parameter, or procedure is diagnosed.
  int resolveCondKey(Stmt* s, Scope* sc);
  // ENTRY descriptor helpers (IBM 9022-9065): resolve TYPE/LIKE references and
  // nested descriptors, and validate actual arguments against descriptors.
  Type resolveDescrType(const Type& t, Scope* sc, SourceLoc loc);
  void checkParamTypes(const std::vector<Type>& dps, const std::vector<ExprP>& args,
                       SourceLoc loc);
  // Rule (97): resolve a file condition (ENDFILE) to its per-file dispatch
  // key — Stmt::kEndfileBaseCondKey minus the FILE variable's runtime slot.
  // Sets s->fileSym; returns 0 after diagnosing a missing or non-FILE name.
  int resolveFileCondKey(Stmt* s, Scope* sc);
  // Validate the STRING ( reference ) stream option (rule 105): the target must
  // be a NONVARYING CHARACTER variable, and PAGE/SKIP are stream-only. A PUT
  // STRING formats into its target, so a VALUE constant is diagnosed there.
  void checkStringTarget(Stmt* s, Scope* sc, Proc* p, bool isGet);
  // Extension (ADR-108): diagnose a write to a VALUE named constant.
  void checkValueTarget(Expr* t);
  // Extension (ADR-114): register a DEFINE ALIAS type in scope.
  void defineAlias(Scope* sc, const std::string& name, const Type& ty, SourceLoc loc);
  void defineOrdinal(Scope* sc, Stmt* s, SourceLoc loc, Proc* p = nullptr);
  // Resolve and validate the FILE ( f ) stream option (rule 105) and the
  // OPEN/CLOSE FILE ( f ): `f` must be a declared FILE variable. Resolves
  // s->fileIdent to s->fileSym.
  void checkFileTarget(Stmt* s, Scope* sc);
  // Validate edit-directed transmission (rule (108)): type the format widths,
  // and check that the data items pair one-to-one with the data (A/F) formats,
  // and for GET that each item is an assignable reference of a matching type.
  void checkEditFormats(Stmt* s, Scope* sc, Proc* p, bool isGet);
  // Validate a PICTURE format item (rules (53),(146)-(148)); complexPart
  // treats the target as a numeric double part (used by C inner formats).
  void validatePictureFormat(FormatItem& f, Expr* it, bool isGet, bool complexPart);
  // FORMAT statements (rule (44)) collected per procedure: label -> statement,
  // so R(label) remote formats (rule (55)) splice the referenced list.
  std::unordered_map<std::string, Stmt*> formatMap_;
  // Collect FORMAT statements under body (recursively) into formatMap_.
  void collectFormats(const std::vector<StmtP>& body);
  // Collect one statement and its children into formatMap_.
  void collectFormatsFromStmt(Stmt* s);
  // Splice R(remote) items in fmts with the referenced FORMAT lists (rule 55).
  // Returns false after a diagnostic (unknown label, cycle, P picture part).
  bool expandRemoteFormats(std::vector<FormatItem>& fmts, SourceLoc loc);
  void typeExpr(Expr* e, Scope* sc, Proc* p);
  // Compile-time SUBSCRIPTRANGE check for a constant subscript (rule 126).
  void checkSubscriptBounds(Expr* e, Symbol* arr);
  // A subscript must be of an integer type (rule 126, ADR-277): the index
  // addresses an element, so it needs an integer value.
  void checkSubscriptTypes(Expr* e);
  // Compile-time SUBSCRIPTRANGE check for a constant subscript against an
  // explicit bound list (rule 126); `name` is the array's diagnostic name.
  void checkSubscriptBoundsDims(Expr* e, const std::vector<Dim>& dims, const std::string& name);
  // The WS-K8 qualification (ADR-257): note that a procedure changes this
  // CONTROLLED variable's generation, and whether the allocation used the
  // declared extent.
  void noteCtlTouch(Symbol* sym, Proc* p, bool extentDiffers, bool starReuse);
  // Decide which CONTROLLED variables the compiler can address directly.
  void markDirectCtl();
  // Resolve a qualified reference S.A.B (rule 124) against a structure type,
  // recording the LLVM field index of each step in e->memberPath. Returns the
  // leaf member's type, or nullptr after reporting a diagnostic.
  const Type* resolveMemberPath(Expr* e, const Type& base);
  // Type a built-in function call (SUBSTR, INDEX, ABS, …). Returns true if
  // `e` is a known built-in (result typed or diagnosed); false otherwise, so
  // typeExpr can fall through to the general function-call path. Reductions
  // over array expressions defer to Assign expansion via pendingReduces_.
  bool typeBuiltin(Expr* e, Proc* p);
  // GENERIC dispatch (rule 41): match the call's argument attribute class
  // against the WHEN selectors and bind e->sym to the selected entry. Returns
  // false after diagnosing no match / ambiguity / an undeclared entry.
  bool resolveGenericCall(Expr* e, Symbol* gen, Scope* sc);
  // Attribute-class match for a GENERIC WHEN selector (rule 41): precision,
  // scale and length are wildcards; only the type kind matters.
  static bool matchWhenType(const Type& arg, const Type& when);
  // A SUM/PROD/ANY/ALL call over an array expression awaiting expansion in
  // an assignment or RETURN (rule (123)); anything left at processProc end was
  // never expanded and is diagnosed there.
  struct PendingReduce {
    Expr* call = nullptr;
    Proc* owner = nullptr;
  };
  std::vector<PendingReduce> pendingReduces_;
  // BASED base deferred to after all DECLAREs are collected (rule 25): a
  // BASED(P) may name a POINTER declared later in the same procedure, or a
  // procedure POINTER parameter with no DECLARE yet (which becomes POINTER).
  struct PendingBased {
    DeclItem* item = nullptr;
    Scope* sc = nullptr;
    Proc* proc = nullptr;
  };
  std::vector<PendingBased> pendingBased_;
  // An ENTRY declaration carrying ABNORMAL(label) (rule (38)): the label is
  // resolved after the procedure's labels are collected.
  struct PendingAbnormal {
    Symbol* sym = nullptr;
    Proc* owner = nullptr;
    SourceLoc loc{};
    std::string label;
  };
  std::vector<PendingAbnormal> pendingAbnormal_;
  // Try to resolve one deferred BASED base; create a POINTER Var for a
  // parameter base with no DECLARE yet. Returns true when resolved.
  bool tryResolveBased(PendingBased& pb);
  // Resolve deferred BASED bases for one procedure (before its params
  // resolve, so a bare param base becomes POINTER, not implicit FLOAT).
  void resolvePendingBased(Proc* p);
  // Final retry for all procedures after every DECLARE is collected; errors
  // on anything still unresolvable.
  void flushPendingBased();
  // Drop a consumed or diagnosed reduction from the pending list.
  void dropPendingReduce(Expr* call);
  // Validate a reduction argument as an element-wise expression: every whole
  // reference outside calls has a compatible addressable shape (set in
  // shapeOut). shapeRef optionally returns its first whole-array reference.
  // Silent: false simply keeps the existing diagnostic.
  bool reduceArgShapeOk(Expr* e, Type& shape, Expr** shapeRef = nullptr);
  // Expand pending reductions in an assignment or RETURN value into an array
  // temp per call, then check the statement as a Group of the fills plus the
  // original (whose calls now take the bare temps). Returns true when expanded.
  bool expandReductionTemps(Stmt* s, Scope* sc, Proc* p);
  // Backstop (rule (123)): reductions over array expressions only expand in
  // assignment and RETURN; diagnose anything left pending for this procedure.
  void drainPendingReduces(Proc* p);
  // By-value C entries (rule (34)): a POINTER parameter takes a pointer
  // argument, structure parameters stay diagnosed, and anything else rides
  // checkAssignable. No-op unless the entry carries
  // OPTIONS(LINKAGE(SYSTEM)/BYVALUE).
  void checkByValueArgs(Symbol* sym, const std::vector<ExprP>& args);
  // Expand whole-array and cross-section PUT/GET items into element subscript
  // calls in row-major order (rules (104)-(110)). Static plain-storage
  // shapes only; anything else is diagnosed with the position's rule.
  // New nodes are typed here; the caller re-validates. Returns false after
  // a diagnostic.
  bool expandAggregateItems(Stmt* s, Scope* sc, Proc* p, bool isGet);
  bool checkAssignable(const Type& dst, const Type& src, SourceLoc loc, const char* what);
  // Later-axis match for a multi-axis adjustable parameter (rules (13),(36)):
  // the actual must be an array of the same rank with equal static later axes,
  // so callee addressing with the hidden first-axis extent stays in bounds.
  // No-op for anything else (single-axis keeps its lax flat-view contract).
  void checkStarLaterAxes(const Type& pty, const Type& aty, SourceLoc loc);
  // Struct leaf type of a whole-structure reference (VarRef, top-level or
  // qualified path to a minor structure), or nullptr if it is not a structure.
  const Type* structLeafType(Expr* e);
  // BY NAME assignment (rule 86): validate that each member of `dst` has a
  // same-named, assignable member in `src` (recursively); names absent from
  // either side are skipped, so the layouts need not match.
  void checkByNameMatch(const Type& dst, const Type& src, SourceLoc loc);
  // Check an iterative DO group (rule 71): resolve the control variable,
  // type the bounds, then check the body with loop bookkeeping.
  void checkDoIter(Stmt* s, Scope* sc, Proc* p);
  // Whole-array storage a DO desugar can address (rule 86): a variable or
  // by-reference parameter (static or dynamic bounds); DEFINED overlays,
  // BASED storage, and dynamic members are excluded.
  bool wholeArrayStorageOk(Expr* e);
  // True when an expression tree contains a whole-array reference that
  // element-wise rewriting would expand (references under a Call keep their
  // whole form and do not count); cross-section values always count.
  bool valueHasWholeArrayRef(Expr* e, bool underCall);
  // Rewrite whole-array VarRef uses to subscript calls over `idx` (all must
  // match `shape`); references under a Call keep their whole form, and a
  // nested cross-section is diagnosed. Returns false after a diagnostic.
  bool rewriteWholeArrayRefs(ExprP& e, const std::vector<std::string>& idx, const Type& shape,
                             bool underCall);
  // Whole-array expressions (rules 86, 127; QR2.1): rewrite `T = <array
  // expression>` into explicit DO loops over the target's axes. Returns
  // true when rewritten (the caller then checks it as a DO group), false
  // after diagnosing an unsupported shape or storage combination.
  bool expandWholeArrayAssign(Stmt* s, Scope* sc, Proc* p);
  // Fold an INITIAL constant expression (rule 26) to a literal, negating a
  // leading unary minus; returns the folded literal, or nullptr after a
  // diagnostic when it is not a literal or not assignable to `ty`.
  Expr* foldInitialConstant(Expr* e, const Type& ty, SourceLoc loc);
  // Rule (31): an INITIAL value must be an initial-constant.
  bool isInitialConstant(const Expr* e) const;
  // Expand an INITIAL itemlist (rules (28)-(31)) into a flat sequence of folded
  // element values, expanding iteration factors and resolving '*'.
  // `maxElems` bounds the expansion: an iteration factor larger than the
  // declared element count is diagnosed instead of expanded (the expansion
  // allocates one vector slot per element).
  void expandInitItems(const std::vector<InitItem>& items, const Type& elemTy, SourceLoc loc,
                       std::vector<Expr*>& out, long long maxElems = -1);
  // Check if an expression is a constant literal (for STATIC INITIAL validation).
  bool isConstantExpr(Expr* e) const;
  // STATIC INITIAL (rules (23),(26)): diagnose any non-constant initializer
  // element of program-lifetime storage.
  void checkStaticConstants(const std::vector<Expr*>& elems) const;
  void checkStaticConstants(Expr* e) const;
  // Total element count of an array type: the product of (ub - lb + 1) (rule 12).
  long long elementCount(const Type& ty);
  // Number of scalar leaf values a structure's INITIAL list must supply (rule
  // (26)): sum over members — a scalar counts 1, a nested structure recurses,
  // an array member counts its element count (an array of structures counts the
  // leaves of each element).
  long long structureLeafCount(const Type& ty);
  // Flatten an INITIAL itemlist into raw (unfolded) values, expanding iteration
  // factors and '*' but not folding, so a heterogeneous structure can fold each
  // value against its own member type later. `maxElems` bounds the expansion
  // the same way expandInitItems does.
  void flattenInitItems(const std::vector<InitItem>& items, SourceLoc loc, std::vector<Expr*>& out,
                        long long maxElems = -1);
  // Fold raw INITIAL values against a structure's scalar leaves in order into
  // `out` (an index into `vals` advanced as leaves are consumed).
  void foldStructInit(const Type& ty, const std::vector<Expr*>& vals, size_t& idx, SourceLoc loc,
                      std::vector<Expr*>& out);

  Diags& d_;
  Program* prog_ = nullptr;
  std::string sysparm_;    // SYSPARM option value (rule (123)): SYSPARM() returns it
  bool warnUnset_ = false; // --warn-unset: run the WS-A5 check (ADR-266)
  std::vector<std::unique_ptr<Symbol>> owned_;
  std::vector<std::unique_ptr<Scope>> scopes_;
  std::unordered_map<Proc*, Scope*> procScopes_;
  Scope* rootScope_ = nullptr; // program scope: all external procedure names
  std::vector<Symbol*> storage_;
  std::vector<Symbol*> entries_;     // external C entries, in declaration order
  int nextFileSlot_ = 0;             // next FILE variable slot index (100-103)
  std::set<std::string> procLabels_; // GO TO targets in the current proc (rule 77)
  // Enclosing BEGIN blocks of each label and of the statement being checked:
  // a GO TO may not enter an inactive block (Y33 "Activation and Termination
  // of Blocks"), so the target's chain must be a prefix of the current one.
  std::map<std::string, std::vector<const Stmt*>> labelBeginChains_;
  std::vector<const Stmt*> curBeginChain_;
  Stmt* curEntry_ = nullptr; // the ENTRY segment currently being checked
                             // (rule 56): enables RETURN(value) in its body
  int condSerial_ = 0;       // unique salt source for INTERNAL condition names
  std::vector<int> unitCondKeys_; // enclosing ON-unit keys for RESIGNAL (rule 91)
  int inUnit_ = 0;           // ON-unit nesting depth while checking (rule 91):
                             // nonzero inside a unit body, where a bare
                             // RETURN ends the unit, never the function
  std::vector<std::vector<std::string>> loopStack_; // labels of enclosing iterative
                                                    // DO-groups, innermost last (ADR-105)
  std::set<std::string> irNames_;                   // irNames in use, to disambiguate shadowing
  std::unordered_map<Stmt*, Scope*> beginScopes_;   // BEGIN block -> its scope
  bool declsCollected_ = false; // true once the pass-0 collectDecls pre-pass ran
};

// Arithmetic result type per the conversion rules (M0 approximation).
Type arithResultType(const Type& a, const Type& b);
