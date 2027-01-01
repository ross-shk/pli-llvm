// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// hir.h — high-level IR (ADR-005).
//
// HIR is PL/I with everything implicit made explicit, still structured. It
// mirrors the typed AST node-for-node so codegen can walk it uniformly, but
// adds the nodes the AST omits — most importantly an explicit `Convert` node
// marking every implicit arithmetic/bit conversion. The plan (IMPLEMENTATION-
// PLAN.md M1) introduces it as a thin mirror first; later milestones hang
// aggregate loops, ON-units and DO semantics off it.
//
// Symbols are shared with sema and still reference the (kept-alive) AST
// procedures/entries; because HIR mirrors their names exactly, codegen's callee
// resolution through Symbol works unchanged.
#pragma once
#include "ast.h"
#include "token.h"
#include "types.h"
#include <memory>
#include <ostream>
#include <string>
#include <vector>

struct Symbol;

struct HExpr;
using HExprP = std::unique_ptr<HExpr>;

struct HExpr {
  enum Kind {
    IntLit,
    FltLit,
    DecLit, // FIXED DECIMAL constant (rule 135), exact
    CharLit,
    BitLit, // literals
    VarRef,
    Binary,
    Unary,
    Call,       // compound
    Subscript,  // array element A(i) — rules (126)
    Star,       // '*' in a subscript list — a cross-section axis (rule 126)
    ComplexLit, // imaginary constant (rule 139): fval is the imaginary part
    Convert,    // explicit conversion (HIR only)
    TypeTag,    // ': ... :' enquiry designator (ADR-206/207/208): raw text in sval
    PutIter,    // PUT LIST iteration: (expr DO var = from TO to [BY by])
  } kind = IntLit;
  SourceLoc loc{};
  Type ty{}; // the value's type after sema typing

  long long ival = 0;
  PliI128 wideIval =
      0; // DecLit: full scaled value (ADR-191); ival is its i64 truncation
         // IntLit: full value when the digits exceed i64 (rule 135); ival is strtoll (saturating)
  double fval = 0;
  int decScale = 0;                 // DecLit: fraction digits q (the 10^q scaling of ival)
  int decPrec = 0;                  // DecLit: total significant digits p
  std::string sval;                 // CharLit / BitLit payload
  std::string name;                 // VarRef / Call target
  std::vector<std::string> path;    // VarRef: member qualifiers (S.A.B -> {"A","B"})
  std::vector<unsigned> memberPath; // VarRef: resolved LLVM struct field indices (sema)
  Symbol* sym = nullptr;            // resolved by sema
  HExprP locPtr;     // VarRef: the locator pointer of a P->X reference (rule 124); null = none
  Tok op = Tok::Eof; // Binary / Unary operator
  HExprP a, b;
  std::vector<HExprP> args; // Call

  Type convTo{}; // Convert: the target type of the conversion
  bool isLabel = false;
  // PutIter (PUT LIST iteration): fields for the DO specification
  HExprP putIterExpr;     // the expression to evaluate each iteration
  std::string putIterVar; // control variable name
  HExprP putIterFrom;     // starting value
  HExprP putIterTo;       // ending value
  HExprP putIterBy;       // step value (null = 1)
};

// The AST and HIR expression kinds are not in the same order (HIR adds the
// HIR-only `Convert` kind), so they are mapped explicitly in hir.cpp
// (mapKind). This assertion catches a future insertion into either enum
// that would silently break that mapping.
static_assert(static_cast<int>(Expr::TypeTag) == static_cast<int>(HExpr::TypeTag) - 1,
              "the AST and HIR expression kinds diverged — update mapKind in hir.cpp");

struct HStmt;
using HStmtP = std::unique_ptr<HStmt>;

struct HDeclItem {
  std::string name;
  Type ty{};
  SourceLoc loc{};
  int level = 0; // rule (11) level number; 0 when absent (no structure)
  // Runtime upper-bound expressions for dynamic array axes (rule (13)); empty
  // for a fully constant array. Parallel to ty.dims.
  std::vector<HExprP> dynBounds;
  // Runtime lower-bound expressions for dynamic array axes (rule (13)); empty
  // when every lower bound is constant. Mirrors `dynBounds`.
  std::vector<HExprP> dynLbBounds;
  // Owns the lowered bound exprs of dynamic-array structure members (rule 13),
  // which Symbol::DynMemberH.ub/lb point into; kept in HIR so IRGen can size the
  // member buffers at entry. Mirrors dynBounds ownership.
  std::vector<HExprP> dynMemberBounds;
  // Owns the lowered runtime length expression of an adjustable `CHAR(expr)`
  // declaration (rule (18)); null when the declaration named no length
  // expression. Symbol::dynLenExpr points into it; kept in HIR so IRGen can
  // size CONTROLLED generations at each ALLOCATE.
  HExprP dynLenBound;
  // Owns the lowered runtime base subscripts of a subscripted DEFINED overlay
  // (rule 24), one entry per base axis; null for a constant or iSUB slot.
  // Symbol::definedIdx points into it, so IRGen re-evaluates it per reference.
  std::vector<HExprP> definedIdxBounds;
  HExprP init;     // INITIAL(...) — scalar constant only in M0
  HExprP initCall; // INITIAL(CALL f(...)) — a function-call initializer (rule 27)
  Symbol* sym = nullptr;
  bool isEntry = false;          // DECLARE name ENTRY(...) (rule 38)
  bool isCondition = false;      // DECLARE name CONDITION; (rule 9)
  std::vector<Type> entryParams; // ENTRY ( ... ) descriptor
  bool entryIsFunction = false;  // ENTRY ... RETURNS(...) (rule (34)): returns a value
  Type entryRetTy;               // the RETURNS(...) result type of an ENTRY declaration
  std::string extName;           // EXTERNAL('name') case-sensitive C symbol
};

// Runtime array descriptor value (HIR-level).
// Used for: passing to callees, LBOUND/HBOUND/DIM builtins, runtime checks.
struct HArrayDesc {
  std::vector<HExprP> lowerBounds; // one per axis
  std::vector<HExprP> upperBounds;
  std::vector<HExprP> strides; // element strides
  HExprP baseAddr;             // void* (i8*)
  Type elementTy;
  // Metadata flags
  std::vector<AxisDesc::Provenance> provenances;
  std::vector<AxisDesc::Lifetime> lifetimes;
  std::vector<bool> isDynamic;
  std::vector<bool> isAdjustable;
  std::vector<bool> isSubscriptRange;
  ArrayDesc::Owner owner = ArrayDesc::Owner::Automatic;
  int ctlSlot = -1;
  Symbol* basedLocator = nullptr;
  Symbol* areaSymbol = nullptr;
};

// One FORMAT item for edit-directed I/O (rules (48)-(54)); mirrors the AST
// FormatItem with lowered width/decimals expressions.
struct HFormatItem {
  enum Kind { A, B, C, F, E, X, Skip, Page, Line, Column, Remote, P, Repeat } kind = A;
  HExprP w;                      // field width
  HExprP d;                      // F/E: fractional digits
  HExprP s;                      // F/E: scale factor (evaluated for effects, formatting uses (w,d))
  std::string remote;            // R: FORMAT label (sema expands R, so HIR never carries one)
  std::string pic;               // P: picture string (rules (53),(146)-(148)); empty = none
  std::vector<HFormatItem> subs; // C: 1-2 inner real (F/E/P) formats
  // Repeat (rule 47):
  HExprP count;
  std::vector<HFormatItem> items;
};

struct HStmt {
  enum Kind {
    Null,
    Declare,
    Assign,
    If,
    Group,
    Begin,
    DoWhile,
    DoIter,
    Put,
    Get,
    CallS,
    Return,
    Stop,
    Goto,
    Entry,
    Allocate,
    Free,
    Open,
    Close,
    Leave,
    Iterate, // extension (ADR-105)
    On,      // rule (91)
    Revert,  // rule (92)
    Signal,  // rule (93)
    Display, // rule (114)
    Read,    // rule (112) READ FILE ( f ) INTO ( reference ) — sequential slice
    Write,   // rule (112) WRITE FILE ( f ) FROM ( reference ) — sequential slice
    Rewrite, // rule (112) REWRITE FILE ( f ) FROM ( reference ) — replace the current record
    Delete,  // rule (112) DELETE FILE ( f ) — remove the current record
    Wait,    // rule (82) WAIT(ev,...)[(count)] (QR2.8)
    Delay,   // rule (83) DELAY(expr) (QR2.8)
    Format,  // rule (44) FORMAT(formatlist); — no code, labels only for R(ref)
  } kind = Null;

  SourceLoc loc{};
  std::vector<std::string> labels;   // rule (64) label prefixes
  std::vector<LabelElem> labelElems; // rule (65) label-array element prefixes

  std::vector<HDeclItem> decls;

  HExprP target, value, cond, from, to, by;
  bool until = false;   // DO UNTIL (extension, ADR-106): test cond after the body
  bool forever = false; // DO FOREVER (extension, ADR-370): infinite loop, no condition
  // sema-folded: true only when BY is a compile-time negative integer constant
  bool byNegConst = false;          // P1.1: lets emitDoIter skip the runtime sign test
  std::vector<HExprP> extraTargets; // rule (86) multiple assignment a, b, c = e
  std::vector<HExprP> doValues;     // rule (73) additional single-value DO specifications
  bool byName = false;              // rule (86) trailing ", BY NAME" on assignment
  bool noSize = false;              // (NOSIZE) prefix (rules (60)-(63), ADR-110)
  bool noSub = false;               // (NOSUBSCRIPTRANGE) prefix (rules (60)-(63), ADR-112)
  bool noZdiv = false;              // (NOZERODIVIDE) prefix (rules (60)-(63), ADR-112)
  bool noConv = false;              // (NOCONVERSION) prefix (rules (60)-(63), ADR-170)
  bool noUnder = false;             // (NOUNDERFLOW) prefix (ADR-326)
  bool noOver = false;              // (NOOVERFLOW) prefix (ADR-333)
  bool noFOver = false;             // (NOFIXEDOVERFLOW) prefix (ADR-334)
  bool chkSize = false;             // CHECK(...) prefix (rules (61),(95), ADR-320)
  bool chkSub = false;
  bool chkZdiv = false;
  bool chkConv = false;
  bool chkUnder = false;
  bool chkOver = false;
  bool chkFOver = false;
  int strRange = 0; // (STRINGRANGE)/(NOSTRINGRANGE) prefix (ADR-297)
  int strz = 0;     // (STRINGSIZE)/(STRZ) prefix: 0 inherit, 1 enable, -1 disable
  HStmtP thenS, elseS;
  std::vector<HStmtP> body;

  std::string name;      // DO control variable, CALL target, ENTRY name
  Symbol* sym = nullptr; // resolved control variable / callee
  HExprP callTarget;     // CALL target expression when not a plain name

  // ENTRY statement (rule 56): an alternate entry point, with its own params
  // and optional RETURNS type.
  std::vector<std::string> params; // ENTRY parameter names
  bool entryIsFunction = false;
  Type entryRetTy{};
  // Dynamic member paths (rule 13) for the ENTRY's RETURNS structure.
  std::vector<std::vector<unsigned>> entryRetDynMemberPaths;
  std::vector<Symbol*> entryParamSyms; // resolved by sema

  // GET/PUT stream statement options (rules (104),(105))
  bool skip = false, page = false;
  bool copy = false; // COPY stream option (rule 105)
  bool line = false; // LINE(n) stream option (rule 105)
  HExprP skipCount;
  HExprP lineCount; // LINE(n) expression
  std::vector<HExprP> items;
  // Edit-directed transmission (rule (108)); mirrors the AST flag and format
  // list, with lowered width/decimals expressions.
  bool edit = false;
  // Data-directed transmission (rule (106)); mirrors the AST flag.
  bool data = false;
  std::vector<HFormatItem> formats;
  // STRING ( reference ) option (rule 105): the character variable the list-
  // directed output is written into (PUT) or input read from (GET); null =
  // SYSIN/SYSPRINT.
  HExprP stringTarget;

  // GO TO (rule (77)): direct jump target label name (name = label), or
  // indirect via a LABEL variable expression (gotoTarget, rule (21)).
  HExprP gotoTarget;

  // FILE ( f ) option (rule 105) and OPEN/CLOSE FILE ( f ): the resolved FILE
  // variable and its runtime slot; OPEN carries the TITLE string and mode.
  Symbol* fileSym = nullptr;
  std::string openTitle;
  bool openInput = false;
  bool openUpdate = false; // OPEN ... RECORD SEQUENTIAL UPDATE (rules (101),(112))
  bool openRecord = false; // OPEN ... RECORD SEQUENTIAL (rules (101),(112))

  bool openKeyed = false;  // OPEN ... RECORD KEYED (rules (100),(101),(112),(113))
  bool openDirect = false; // OPEN ... RECORD DIRECT (rules (100),(101),(112),(113))
  // OPEN options (rule (101)): IDENT/LINESIZE/PAGESIZE expressions.
  HExprP openIdent = nullptr;
  HExprP openLinesize = nullptr;
  HExprP openPagesize = nullptr;
  // File modifiers (rules 39,40): implementation-dependent, no runtime effect
  bool openBuffered = false;
  bool openUnbuffered = false;
  bool openExclusive = false;
  bool openBackwards = false; // OPEN ... BACKWARDS (rule (101)): a sequential
                              // record file is read from the last record first
  // CLOSE options (rule (103))
  HExprP closeIdent = nullptr;
  // Key options on record I/O statements (rules (112),(113)): mirrors the AST flags.
  HExprP keyOpt = nullptr;     // KEY( expression )
  HExprP keyToOpt = nullptr;   // KEYTO( variable )
  HExprP keyFromOpt = nullptr; // KEYFROM( expression )
  // Rule (113) record options (keyed/direct + sequential):
  bool keyNoLock = false;             // NOLOCK                READ/REWRITE/DELETE
  HExprP setTarget = nullptr;         // SET(ref)              READ / LOCATE (POINTER sink)
  HExprP ignoreCount = nullptr;       // IGNORE(n)             READ (skip n records)
  HExprP locateVar = nullptr;         // LOCATE(var)           WRITE (BASED variable)
  bool unlockOpt = false;             // UNLOCK                READ/REWRITE (release lock)
  HExprP recordEventTarget = nullptr; // EVENT(ev)         READ/WRITE/REWRITE/DELETE/LOCATE

  // DISPLAY ... REPLY (reference) (rule 114): the character variable to receive
  // the reply input.
  HExprP replyTarget;
  // DISPLAY ... EVENT ( reference ) (rule 114): the event completed when the
  // display (and any REPLY read) finishes. Reuses the CALL TASK eventRef field
  // since a statement cannot be both DISPLAY and CALL.
  // HExprP eventTarget;  // removed: unified with eventRef

  std::vector<HExprP> args; // CALL arguments

  // CALL task options (rule (79), QR2.8): mirrors the AST fields.
  bool hasTaskOpt = false;
  HExprP taskRef;
  HExprP eventRef; // EVENT(name) for DISPLAY EVENT or CALL TASK EVENT
  HExprP priorityExpr;
  // WAIT (rule (82)): event list + optional count.
  std::vector<HExprP> waitEvents;
  HExprP waitCount;

  // ON statement (rule 91); REVERT/SIGNAL use condName/condKey only.
  std::string condName;
  int condKey = 0; // 0 = ERROR, negative Stmt::k*CondKey = fixed condition, else sema key
  bool nonLocalGoto = false; // GO TO label owned by an enclosing procedure
  long long gotoLabelId = 0;
  bool snap = false;
  bool isSystem = false;
  bool resignal = false;
  HStmtP unit;
  // SIGNAL ... SET ONCODE(expr) (rule (93)): lowered code expression.
  HExprP oncodeExpr;
  int onIndex = -1; // dense handler id assigned by irgen before emission
  // BEGIN-block scope id (irgen-assigned): a GO TO that leaves the block
  // restores the handler depth saved at its entry (rule (91), Y33 block
  // termination). -1 outside a BEGIN.
  int onScope = -1;
  // Establishing-frame automatics the ON-unit touches (rule 91), collected by
  // sema; codegen captures their addresses at establishment for the handler's
  // capture context. Symbols are shared with sema, so a copy suffices.
  std::vector<Symbol*> onCaps;
  // ALLOCATE (rule 87): per based-allocate-item, the based variable reference
  // and its SET(...) pointer target (rule 88). A CONTROLLED item (rule 89)
  // may carry per-axis dimension bounds (allocBounds[i]) and/or a CHAR length
  // (allocCharLen[i]); allocVarying[i]/allocHasChar[i] mirror the AST flags.
  struct HAllocBound {
    HExprP lb;         // lower bound of an lb:ub pair; null = single extent
    HExprP ub;         // extent expression, or upper bound of an lb:ub pair
    bool star = false; // '*' : extent copied from the previous generation
  };
  std::vector<HExprP> allocBase;
  std::vector<HExprP> allocSet;
  // ALLOCATE ... IN ( area ) (rule (88)): the AREA the block comes from.
  std::vector<HExprP> allocArea;
  std::vector<std::vector<HAllocBound>> allocBounds;
  std::vector<HExprP> allocCharLen;
  std::vector<char> allocVarying;
  std::vector<char> allocHasChar;
  // FREE (rule 90): per item, the based variable reference (locPtr carries an
  // explicit locator, null = the BASED base).
  std::vector<HExprP> freeBase;
  // FREE ... IN ( area ) (rule (90)): the AREA the block returns to.
  std::vector<HExprP> freeArea;
};

struct HProc {
  std::string name;
  SourceLoc loc{};
  bool isMain = false;
  bool isExternal = false;  // rule (42): externally linked, upper-cased name
  bool isRecursive = false; // RECURSIVE option (rule (5))
  bool isFunction = false;  // has a RETURNS attribute (rules (5),(34))
  Type retTy{};             // function return type (RETURNS)
  // Field paths of dynamic members in the RETURNS structure (rule 13),
  // relative to the structure root. Mirrors Proc::retDynMemberPaths.
  std::vector<std::vector<unsigned>> retDynMemberPaths;
  bool isPackage = false;              // extension (ADR-109): skipped in codegen
  std::vector<std::string> params;     // rule (4) parameterlist
  std::vector<std::string> entryNames; // rule (3) entry-namelist extra names
  std::vector<HStmtP> body;
  HProc* parent = nullptr; // lexical nesting (rule (8) sentence)
  std::vector<Symbol*> paramSyms;
  std::vector<Symbol*> localSyms;  // AUTOMATIC variables needing an alloca
  std::vector<Symbol*> directUses; // enclosing vars referenced by this body
  std::vector<Symbol*> env;        // static-link targets for this procedure
  std::string irName;              // mangled LLVM symbol
  Proc* src = nullptr;             // the AST procedure this mirrors (Symbol back-references)
};

struct HProgram {
  // All procedures, flattened; `parent` preserves lexical nesting.
  std::vector<std::unique_ptr<HProc>> procs;
  HProc* mainProc = nullptr;
};

// Lower a typed AST into HIR, inserting explicit `Convert` nodes at every
// implicit-conversion site. Does not mutate the AST.
HProgram lower(const Program& prog);

// Print the HIR tree (for `pli --print-hir`).
void printHIR(const HProgram& p, std::ostream& os);
