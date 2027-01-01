// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// ast.h — abstract syntax tree.
//
// WIREFRAME NOTE: M0 uses two "wide" node structs (Expr, Stmt) with a kind tag
// instead of a class hierarchy. This keeps the bootstrap small; M1 replaces
// them with a proper node hierarchy + visitor, and inserts the HIR layer
// described in docs/ARCHITECTURE.md.
#pragma once
#include "../runtime/pli_wide128.h" /* PliI128: portable 128-bit int (ADR-191) */
#include "token.h"
#include "types.h"
#include <memory>
#include <string>
#include <vector>

struct Symbol;
struct Proc;

struct Expr;
using ExprP = std::unique_ptr<Expr>;

struct Expr {
  enum Kind {
    IntLit,
    FltLit,
    DecLit, // FIXED DECIMAL constant (rule 135): exact, value scaled by 10^decScale
    CharLit,
    BitLit,
    VarRef,
    Binary,
    Unary,
    Call,
    Subscript,
    Star,       // '*' in a subscript list — a cross-section axis (rule 126); not a value
    ComplexLit, // imaginary constant 2i (rule 139): fval is the imaginary part
    TypeTag,    // ': ... :' enquiry designator (ADR-206/207/208): raw text in sval
    PutIter,    // PUT LIST iteration: (expr DO var = from TO to [BY by])
  } kind = IntLit;
  SourceLoc loc{};
  Type ty{}; // assigned by sema

  long long ival = 0;
  PliI128 wideIval =
      0; // DecLit: full scaled value (ADR-191); ival is its i64 truncation
         // IntLit: full value when the digits exceed i64 (rule 135); ival is strtoll (saturating)
  double fval = 0;
  int decScale = 0; // DecLit: fraction digits q (the 10^q scaling of ival)
  int decPrec = 0;  // DecLit: total significant digits p
  std::string sval; // CharLit / BitLit payload
  std::string name; // VarRef / Call target
  std::vector<std::string>
      path; // VarRef: member qualifiers after the base name (S.A.B -> {"A","B"})
  std::vector<unsigned> memberPath; // VarRef: resolved LLVM struct field indices (set by sema)
  Symbol* sym = nullptr;            // resolved by sema
  ExprP locPtr; // VarRef: the locator pointer of a P->X reference (rule 124); null = none
  // VarRef: this is the based-variable operand of an ALLOCATE item (rule (88)).
  // An unconnected BASED variable may be named there without a locator.
  bool allocBaseRef = false;
  bool isLabel = false;
  // The node was rewritten in place by the constant folder (ADR-240): its
  // `ty` is the result type the expression was folded to, not the type its
  // digits describe, so typing must not re-derive it.
  bool folded = false;
  Tok op = Tok::Eof; // Binary / Unary operator
  ExprP a, b;
  std::vector<ExprP> args; // Call
  // PutIter (PUT LIST iteration): fields for the DO specification
  ExprP putIterExpr;      // the expression to evaluate each iteration
  std::string putIterVar; // control variable name
  ExprP putIterFrom;      // starting value
  ExprP putIterTo;        // ending value
  ExprP putIterBy;        // step value (null = 1)
};

struct Stmt;
using StmtP = std::unique_ptr<Stmt>;

// One INITIAL item (rules (26)-(31)): a constant value, an iteration factor
// (n) that repeats its sublist n times, a bare '*' that repeats the last value,
// or a Group — a parenthesised sublist. Sema expands a list of these into a flat
// sequence of element values.
struct InitItem {
  enum Kind { Value, Iter, Repeat, Group } kind = Value;
  ExprP value;                 // Value: the constant; Iter: the factor count
  long long factor = 0;        // Iter: iteration count
  std::vector<InitItem> items; // Iter/Group: the repeated sublist
};

// One DEFINED base subscript (rules 24,126): either an iSUB dummy variable
// (rule 134, uses one subscript of the DEFINED array) or a fixed index
// expression. An iSUB subscript may be affine `m * kSUB + c` (rule 134 index
// arithmetic): isub=true carries the item axis (kSUB = axis+1) and the
// coefficients mult (=m) and add (=c); a bare 1SUB is axis=0, mult=1, add=0.
struct DefinedSub {
  bool isub = false;  // true: this subscript contains the iSUB dummy
  int axis = 0;       // item subscript the dummy names: 0 for 1SUB, 1 for 2SUB
  ExprP expr;         // fixed index expression (constant in this stage)
  long long mult = 1; // affine iSUB multiplier (m in m*kSUB + c)
  long long add = 0;  // affine iSUB offset (c)
};

// One FORMAT item for edit-directed I/O (rules (48)-(54)): a data format
// (A character, B bit, C complex, F/E fixed) that transmits the next data
// item, a control format (X spacing, SKIP/PAGE/LINE/COLUMN line control)
// that acts without consuming data, or a remote R(label) spliced from a
// FORMAT statement (rule (55)). F(w,d[,p]): w = field width, d =
// fractional digits, p = scale factor (evaluated, then formatting uses
// (w,d)); A(w)/B(w)/X(w): w = field width; C holds 1-2 inner real
// formats for the real/imaginary parts; P carries a picture string (rule 53).
// Repeat(iter, items): iteration factor (rule 47) - runtime-evaluated count
// with nested format group; a zero count skips the group (a negative count is
// diagnosed, rule 47).
struct FormatItem {
  enum Kind { A, B, C, F, E, X, Skip, Page, Line, Column, Remote, P, Repeat } kind = A;
  ExprP w;                      // field width
  ExprP d;                      // F/E: fractional digits
  ExprP s;                      // F/E: scale factor p (rule (50)); null = absent
  std::string remote;           // R: FORMAT statement label (rule (55)); empty = none
  std::string pic;              // P: picture string (rules (53),(146)-(148)); empty = none
  std::vector<FormatItem> subs; // C: 1-2 inner real (F/E/P) formats (rule (51))
  // Repeat (rule 47):
  ExprP count;                   // repetition count expression
  std::vector<FormatItem> items; // nested format group
};

struct DeclItem {
  std::string name;
  Type ty{};
  SourceLoc loc{};
  int level = 0; // rule (11) level number; 0 when absent (no structure)
  // Runtime upper-bound expressions for dynamic array axes (rule (13)); empty
  // for a fully constant array. Parallel to ty.dims: an entry is non-null when
  // the corresponding axis's upper bound is a runtime value.
  std::vector<ExprP> dynBounds;
  // Runtime lower-bound expressions for dynamic array axes (rule (13)); empty
  // when every lower bound is constant. Mirrors `dynBounds` for the lower bound.
  std::vector<ExprP> dynLbBounds;
  ExprP init;      // INITIAL(...) — a single simple scalar constant (M0 scalar path)
  ExprP slenExpr;  // CHAR(expr) runtime length (rule (18)); null = constant length
  ExprP valueInit; // VALUE(const) — a named-constant value (extension, ADR-108)
  ExprP initCall;  // INITIAL(CALL f(...)) — a function call initializer (rule 27)
  std::vector<InitItem> initItems;     // INITIAL(...) itemlist (arrays, rule 26-31)
  std::string like;                    // LIKE template (rule 43): plain name or S.A.B path
  std::string typeRef;                 // TYPE <alias> (extension, ADR-114); empty = none
  bool ordinalAttr = false;             // ORDINAL(name) attribute (extension, ADR-404)
  std::string definedBase;             // DEFINED <reference> base name (rule 24); empty = none
  std::vector<DefinedSub> definedSubs; // base subscript list; empty = whole base
  bool hasPos = false;                 // DEFINED base POSITION(n) (rule 24): the 1-based position
  long long pos = 1;                   // in the base at which the defined item starts
  std::string basedBase;               // BASED( <pointer-name> ) base (rule 25); empty = none
  bool basedNoPtr = false;             // bare BASED (rule 25): no locator, refs must qualify
  bool controlled = false;             // CONTROLLED generation-stack storage (rule (15), ADR-140)
  bool area = false;                   // AREA attribute (rule (20)); areaSize = size expr
  ExprP areaSize;                      // AREA( expression ) region size; null = default 1000
  bool areaStar = false;               // AREA(*): size inherited from the parameter argument
  bool sawStatic = false;              // STATIC keyword: a no-op except for an AREA (rule (20))
  bool offset = false;                 // OFFSET attribute (rule (22)); offsetRef = OFFSET(area)
  std::string offsetRef;  // OFFSET( <area-name> ) association (rule (22)); empty = none
  bool aligned = false;   // ALIGNED (rule (15)): natural layout (the default)
  bool unaligned = false; // UNALIGNED packed layout (ADR-169)
  int alignN = 0;         // ALIGNED(n) explicit alignment override (z/OS 6.2)
  bool jsonNull = false;  // JSONNULL metadata (z/OS 6.2)
  bool initAcross = false; // INITACROSS rows (z/OS 6.2); see initAcrossRows
  std::vector<InitItem> initAcrossRows; // each top-level item is a Group = one array element
  bool optional = false;  // OPTIONAL parameter (extension); valid only on parameters
  // A dynamic (runtime-extent) array that is a structure member (rule 13): its
  // field path (the indices memberAddr walks) and its bound expressions. The
  // member's DeclItem still owns dynBounds/dynLbBounds; these reference them.
  struct DynMemberInfo {
    std::vector<unsigned> path;
    Expr* ub = nullptr; // runtime upper bound expr (null = constant); non-owning
    Expr* lb = nullptr; // runtime lower bound expr (null = constant); non-owning
  };
  std::vector<DynMemberInfo> dynMembers;
  Symbol* sym = nullptr;
  bool isEntry = false;          // DECLARE name ENTRY(...) (rule 38)
  bool entryVariable = false;    // ENTRY ... VARIABLE (IBM extension, ADR-171)
  bool limited = false;          // LIMITED attribute on an ENTRY declaration
  bool paramByVal = false;       // BYVALUE on a parameter declaration
  bool paramByAddr = false;      // BYADDR on a parameter declaration
  int paramDir = 0;              // INONLY(1) / INOUT(2) / OUTONLY(3)
  bool handleAttr = false;       // HANDLE attribute (typed handle)
  std::string handleRef;         // HANDLE(structure-type-name) target
  bool internalAttr = false;     // INTERNAL on a CONDITION declaration
  bool isCondition = false;      // DECLARE name CONDITION; (rule 9)
  bool fileAttr = false;         // DECLARE name FILE (rules 39,40): a named file
  std::vector<Type> entryParams; // ENTRY ( ... ) descriptor
  bool entryIsFunction = false;  // ENTRY ... RETURNS(...) (rule (34)): returns a value
  Type entryRetTy;               // the RETURNS(...) result type of an ENTRY declaration
  // Dynamic member paths (rule 13) for the ENTRY's RETURNS structure.
  std::vector<std::vector<unsigned>> entryRetDynMemberPaths;
  std::string returnsStructName; // rule 127: a bare structure name naming the
                                 // structure whose shape this entry returns;
                                 // resolved to a deep copy in sema
  std::string extName;           // EXTERNAL('name') case-sensitive C symbol
  int extCase = 0;              // EXTCASE option: 0 default(lower),1 LOWER,2 ASIS,3 UPPER
  int cmpat = 0;                // CMPAT(V1|V2|V3) (metadata only)
  bool amode31 = false;         // AMODE31 (metadata only)
  bool amode64 = false;         // AMODE64 (metadata only)
  bool rent = false;            // RENT on fetchable entry (metadata only)
  bool suppressNolaxentry = false; // SUPPRESS(NOLAXENTRY) (metadata only)
  bool external = false;         // EXTERNAL variable (rule (42)): module-wide storage
  bool entryByValue = false;     // ENTRY OPTIONS(LINKAGE(SYSTEM)/BYVALUE) (rule (34)):
                                 // scalar/pointer params marshal by value (C ABI)
  std::vector<std::string> uses; // USES( ... ) entry-name-attribute (rules (34),(38))
  std::vector<std::string> sets; // SETS( ... ) entry-name-attribute (rules (34),(38))
  int reducible = 0;             // REDUCIBLE (1) / IRREDUCIBLE (-1) entry-name attribute
                                 // (rule (34)): an optimization hint, metadata only
  std::string abnormalLabel;     // ABNORMAL(label) entry-name-attribute (rule (38))
  bool normal = false;           // NORMAL entry-name-attribute (rule (38)): no ABNORMAL
  std::string picture;           // PICTURE 'fmt' attribute (rules (19),(146)-(148))
  bool reserved = false;         // RESERVED (ADR-203): no init
  bool unionAttr = false;        // UNION (ADR-202): overlay with next member
  bool labelAttr = false;        // LABEL (rule (21)): label variable
  bool nonprint = false;         // NONPRINT (ADR-204): stream output suppressed
  bool printAttr = false;        // PRINT (rule 40): stream file with page/line formatting
  bool imaginary = false;        // IMAGINARY attribute: COMPLEX storage with zero real part
  // File modifiers (rules 39,40): implementation-dependent, no runtime effect
  bool buffered = false;   // BUFFERED
  bool unbuffered = false; // UNBUFFERED
  bool exclusive = false;  // EXCLUSIVE
  bool dataAttr = false;   // a computational/string data attribute was given
                           // on this item (used to validate GENERIC)
  // GENERIC dispatch matrix (rule 41): entry name → WHEN attribute-class type.
  std::vector<std::pair<std::string, Type>> genericEntries;
};

// Deep-clone helpers for factored declarations (rule 11): each name gets its
// own copy of INITIAL expressions, dynamic bounds, and initItems.
ExprP cloneExpr(const Expr& e);
inline InitItem cloneInitItem(const InitItem& it);
inline DeclItem cloneDeclItem(const DeclItem& base);

// Rule (65) initial-label: an element of a label array named by a statement
// prefix (AR(1): ...). The subscripts are optionally signed integer constants;
// `sym` is the label array, bound by sema.
struct LabelElem {
  std::string name;
  std::vector<long long> subs;
  Symbol* sym = nullptr;
};

struct Stmt {
  enum Kind {
    Null,           // rule (67)
    Declare,        // rule (9)
    Assign,         // rule (86)
    If,             // rule (74)
    Group,          // rule (70)  DO; ... END;
    Begin,          // rule (68)  BEGIN; ... END; — a block with its own scope
    DoWhile,        // rule (71)  DO WHILE(e);
    DoIter,         // rule (71)+(72)+(73)
    Put,            // rules (104)-(109)
    Get,            // rules (104)-(109)
    CallS,          // rule (78)
    Return,         // rule (81)
    Stop,           // rule (85)
    Goto,           // rule (77)  GO TO label — local, within a procedure (M1)
    Entry,          // rule (56)  label: ENTRY [(params)] [RETURNS(...)] —
                    //            an alternate entry point into this procedure
    Allocate,       // rule (87)  ALLOCATE based-allocate-item{,...}
    Free,           // rule (90)  FREE ( [reference ->] identifier ){,...}
    Open,           // rule (100) OPEN open-optionslist{,...};
    Close,          // rule (102) CLOSE close-optionslist{,...};
    Leave,          // extension (ADR-105): LEAVE [label]; exits an iterative group
    Iterate,        // extension (ADR-105): ITERATE [label]; continues one (`name` = target)
    On,             // rule (91)  ON condition [SNAP] (unit | SYSTEM)
    Revert,         // rule (92)  REVERT condition
    Signal,         // rule (93)  SIGNAL condition
    Display,        // rule (114) DISPLAY (expression) — one scalar value
    Read,           // rule (112) READ FILE ( f ) INTO ( reference ) — sequential slice
    Write,          // rule (112) WRITE FILE ( f ) FROM ( reference ) — sequential slice
    Rewrite,        // rule (112) REWRITE FILE ( f ) FROM ( reference ) — replace the current record
    Delete,         // rule (112) DELETE FILE ( f ) — remove the current record
    Wait,           // rule (82) WAIT(ev,...)[(count)] — suspend until events complete (QR2.8)
    Delay,          // rule (83) DELAY(expr) — suspend for N milliseconds (QR2.8)
    Format,         // rule (44) FORMAT(formatlist); — remote format repository for R(ref)
    DefineAlias,    // extension (ADR-114): DEFINE ALIAS name attrs (no HIR twin;
                    // dropped in lowering after sema registers the type)
    DefineConstant, // extension (ADR-205): DEFINE CONSTANT name const (lowers
                    // to a Declare carrying the symbol, so inits emit)
    DefineOrdinal,  // extension (ADR-404): DEFINE ORDINAL name (members...)
    DefineStructure, // extension (ADR-405): DEFINE STRUCTURE name ...
  } kind = Null;

  SourceLoc loc{};
  std::vector<std::string> labels; // rule (64) label prefixes
  // Rule (65) initial-label: an element of a label array as a statement prefix
  // (AR(1): ...). The subscripts are signed integer constants; sema binds the
  // array symbol, and codegen stores the statement's block address into that
  // element at procedure entry.
  std::vector<LabelElem> labelElems;

  std::vector<DeclItem> decls;

  ExprP target, value, cond, from, to, by;
  bool until = false;              // DO UNTIL (extension, ADR-106): test cond after the body
  bool forever = false;            // DO FOREVER (extension, ADR-370): infinite loop, no condition
  std::vector<ExprP> extraTargets; // rule (86) multiple assignment a, b, c = e
  std::vector<ExprP> doValues;     // rule (73) additional single-value DO specifications
  bool byName = false;             // rule (86) trailing ", BY NAME" on assignment
  bool noSize = false;             // (NOSIZE) prefix (rules (60)-(63), ADR-110)
  bool noSub = false;              // (NOSUBSCRIPTRANGE) prefix (rules (60)-(63), ADR-112)
  bool noZdiv = false;             // (NOZERODIVIDE) prefix (rules (60)-(63), ADR-112)
  bool noConv = false;             // (NOCONVERSION) prefix (rules (60)-(63), ADR-170)
  bool noUnder = false;            // (NOUNDERFLOW) prefix (rules (60)-(63), ADR-326)
  bool noOver = false;             // (NOOVERFLOW) prefix (rules (60)-(63), ADR-333)
  bool noFOver = false;            // (NOFIXEDOVERFLOW) prefix (rules (60)-(63), ADR-334)
  // CHECK(...) prefix (rules (61),(95); ADR-320): re-enable the named check
  // for this scope, overriding a NO... prefix inherited from an enclosing one.
  bool chkSize = false;
  bool chkSub = false;
  bool chkZdiv = false;
  bool chkConv = false;
  bool chkUnder = false;
  bool chkOver = false;
  bool chkFOver = false;
  // (STRINGRANGE)/(NOSTRINGRANGE) prefix (rules (60)-(63)): 0 = inherit
  // (disabled unless an enclosing scope enables it), 1 = enable, -1 = disable.
  int strRange = 0;
  int strz = 0; // (STRINGSIZE)/(STRZ) prefix: 0 inherit, 1 enable, -1 disable
  StmtP thenS, elseS;
  std::vector<StmtP> body;

  std::string name;      // DO control variable, CALL target, ENTRY name
  Symbol* sym = nullptr; // resolved control variable / callee
  Type aliasTy;          // DEFINE ALIAS type (extension, ADR-114)
  std::string aliasTypeRef; // DEFINE ALIAS ... TYPE target (alias of alias)
  ExprP callTarget;      // CALL target when not a plain name (e.g. cbs(1), s.cb)
  // DEFINE ORDINAL (extension, ADR-404): named ordered value set.
  std::vector<std::string> ordinalMembers;
  std::vector<ExprP> ordinalMemberValues; // parallel; null when VALUE omitted
  int ordinalPrec = 0;
  bool ordinalUnsigned = false;
  bool ordinalSignedSpecified = false;

  // ENTRY statement (rule 56): an alternate entry point, with its own params
  // and optional RETURNS type.
  std::vector<std::string> params; // ENTRY parameter names
  bool entryIsFunction = false;
  Type entryRetTy{};
  // Dynamic member paths (rule 13) for the ENTRY's RETURNS structure.
  std::vector<std::vector<unsigned>> entryRetDynMemberPaths;
  std::vector<Symbol*> entryParamSyms; // resolved by sema

  // PUT/GET stream statement options (rules (104),(105))
  bool skip = false, page = false;
  bool copy = false; // COPY stream option (rule 105)
  bool line = false; // LINE(n) stream option (rule 105)
  ExprP skipCount;
  ExprP lineCount; // LINE(n) expression
  std::vector<ExprP> items;
  // Edit-directed transmission (rule (108)): when true, the data items are
  // written/read through the paired format list instead of list-directed.
  bool edit = false;
  // Data-directed transmission (rule (106)): when true, PUT writes each item
  // as NAME=value (GET DATA stays diagnosed in this stage).
  bool data = false;
  std::vector<FormatItem> formats; // one per data item or control action
  // STRING ( reference ) option (rule 105): the character variable that the
  // list-directed output is written into (PUT) or input is read from (GET);
  // null when the stream is SYSIN/SYSPRINT.
  ExprP stringTarget;
  // FILE ( f ) option (rule 105) and OPEN/CLOSE FILE ( f ): the name of the
  // FILE variable being named; resolved to `fileSym` by sema. For OPEN, the
  // TITLE ('name') string and the INPUT/OUTPUT mode are also carried.
  std::string fileIdent;
  Symbol* fileSym = nullptr;
  std::string openTitle;
  bool openInput = false;
  bool openUpdate = false;      // OPEN ... RECORD SEQUENTIAL UPDATE (rules (101),(112)):
                                // read and write in place (REWRITE/DELETE)
  bool openRecord = false;      // OPEN ... RECORD SEQUENTIAL (rules (101),(112)): a record
                                // file; READ/WRITE transfer fixed-size binary records
  bool openKeyed = false;       // OPEN ... RECORD KEYED (rules (100),(101),(112),(113)):
                                // keyed organisation; READ/WRITE/REWRITE/DELETE use KEY/
                                // KEYTO/KEYFROM to address records by key
  bool openDirect = false;      // OPEN ... RECORD DIRECT (rules (100),(101),(112),(113)):
                                // direct organisation; same keyed access as KEYED
  bool openStream = false;      // OPEN ... STREAM: an unformatted stream file
  bool openPrint = false;       // OPEN ... PRINT: a stream file with page/line
                                // formatting
  bool openBackwards = false;   // OPEN ... BACKWARDS (rule (101)): a sequential
                                // record file is read from the last record first
  bool openEnvironment = false; // OPEN ... ENVIRONMENT: not an OPEN option
                                // (rule (101)); diagnosed on OPEN
  // OPEN options (rule (101)): IDENT/LINESIZE/PAGESIZE expressions.
  ExprP openIdent = nullptr;    // IDENT ( expression )
  ExprP openLinesize = nullptr; // LINESIZE ( expression )
  ExprP openPagesize = nullptr; // PAGESIZE ( expression )
  // RECSIZE/BLKSIZE (rule (101)): implementation-defined record block sizing,
  // parsed for side effects with no runtime effect.
  std::vector<ExprP> openRecordSizeNoops;
  // File modifiers (rules 39,40): implementation-dependent, no runtime effect
  bool openBuffered = false;   // BUFFERED
  bool openUnbuffered = false; // UNBUFFERED
  bool openExclusive = false;  // EXCLUSIVE
  // CLOSE options (rule (103))
  ExprP closeIdent = nullptr; // IDENT ( expression )
  // Key options on record I/O statements (rules (112),(113)): KEY( ) supplies the
  // record key (WRITE/READ/REWRITE/DELETE), KEYTO( ) receives the key read (READ),
  // KEYFROM( ) supplies the key to rewrite/delete (REWRITE/DELETE).
  ExprP keyOpt = nullptr;     // KEY( expression )
  ExprP keyToOpt = nullptr;   // KEYTO( variable )
  ExprP keyFromOpt = nullptr; // KEYFROM( expression )
  // Rule (113) record options (keyed/direct + sequential):
  bool keyNoLock = false;            // NOLOCK                READ/REWRITE/DELETE
  ExprP setTarget = nullptr;         // SET(ref)              READ / LOCATE (POINTER sink)
  ExprP ignoreCount = nullptr;       // IGNORE(n)             READ (skip n records)
  ExprP locateVar = nullptr;         // LOCATE(var)           WRITE (BASED variable)
  bool unlockOpt = false;            // UNLOCK                READ/REWRITE (release lock)
  ExprP recordEventTarget = nullptr; // EVENT(ev)         READ/WRITE/REWRITE/DELETE/LOCATE

  // DISPLAY ... REPLY (reference) (rule 114): the character variable to receive
  // the reply input.
  ExprP replyTarget;

  std::vector<ExprP> args; // CALL arguments
  ExprP gotoTarget;        // GO TO (expr) via LABEL variable (rule (77), rule (21))

  // CALL task options (rule (79), QR2.8): TASK[(ref)], EVENT(ref),
  // PRIORITY(expr) in any order. taskRef/eventRef are VarRef to a TASK/EVENT
  // variable (taskRef null = bare TASK with no name); priority is evaluated
  // and ignored in this stage (best-effort, ADR-016).
  // Also used for DISPLAY ... EVENT ( rule 114 ).
  bool hasTaskOpt = false; // bare TASK present (named or not)
  ExprP taskRef;           // TASK(name) — null when bare TASK
  ExprP eventRef;          // EVENT(name)
  ExprP priorityExpr;      // PRIORITY(expr)
  // WAIT (rule (82)): the event list and the optional count expression.
  std::vector<ExprP> waitEvents;
  ExprP waitCount;

  // ON statement (rule 91): the established condition, whether SNAP was
  // given, whether the unit is SYSTEM, and the unit body (null for SYSTEM).
  // REVERT/SIGNAL (rules 92,93) use condName only.
  // Condition keys: 0 = ERROR, kSizeCondKey = SIZE (rule 94, QR1.4),
  // kSubscriptrangeCondKey = SUBSCRIPTRANGE and kZerodivideCondKey =
  // ZERODIVIDE (rule 94), else index + 1 into Program::condNames for a
  // rule (99) name.
  static constexpr int kSizeCondKey = -1;
  static constexpr int kSubscriptrangeCondKey = -2;
  static constexpr int kZerodivideCondKey = -3;
  static constexpr int kConversionCondKey = -4;     // CONVERSION (rule 94, QR1.2)
  static constexpr int kStringrangeCondKey = -5;    // STRINGRANGE (rules 60-63, 94)
  static constexpr int kFinishCondKey = -6;         // FINISH (rule 94, ADR-322)
  static constexpr int kAreaCondKey = -7;           // AREA (rule 94, ADR-323)
  static constexpr int kUnderflowCondKey = -8;      // UNDERFLOW (rule 94, ADR-326)
  static constexpr int kOverflowCondKey = -9;       // OVERFLOW (rule 94, ADR-333)
  static constexpr int kFixedoverflowCondKey = -10; // FIXEDOVERFLOW (rule 94, ADR-334)
  static constexpr int kStringSizeCondKey = -11;    // STRINGSIZE / STRZ
  static constexpr int kStorageCondKey = -12;       // STORAGE
  static constexpr int kConformanceCondKey = -13;   // CONFORMANCE
  static constexpr int kAnyConditionCondKey = -14;  // ANYCONDITION
  static constexpr int kAttentionCondKey = -15;     // ATTENTION
  // ENDFILE(f) and UNDEFINEDFILE(f) (rule 97) are file conditions: each key is
  // its base minus the FILE variable's runtime slot, so every file has its own
  // handler. Mirrored in runtime/rt_file.c (RT_ENDFILE_KEY_BASE /
  // RT_UNDEFINEDFILE_KEY_BASE).
  static constexpr int kEndfileBaseCondKey = -1000;
  static constexpr int kUndefinedfileBaseCondKey = -2000;
  // ENDPAGE(f) (rule 97): raised when a STREAM PRINT file exceeds PAGESIZE.
  // Keyed by file slot like ENDFILE/UNDEFINEDFILE. Mirrored in rt_stream.c.
  static constexpr int kEndpageBaseCondKey = -3000;
  static constexpr int kRecordBaseCondKey = -4000;  // RECORD(f)
  static constexpr int kKeyBaseCondKey = -5000;     // KEY(f)
  static constexpr int kNameBaseCondKey = -6000;    // NAME(f)
  std::string condName; // e.g. "ERROR", "SIZE", "SUBSCRIPTRANGE", "ZERODIVIDE",
                        // or a rule (99) condition name
  int condKey = 0;      // 0 = ERROR, negative = fixed key above, else condNames index + 1
  bool nonLocalGoto = false; // GO TO label owned by an enclosing procedure
  long long gotoLabelId = 0; // cross-procedure label identity for escape code 6
  bool snap = false;
  bool isSystem = false;
  bool resignal = false; // RESIGNAL statement inside an ON-unit
  StmtP unit;
  int onIndex = -1; // dense handler id assigned during lowering (rule 91)
  // Establishing-frame automatics the ON-unit touches (rule 91): collected by
  // sema, captured by address at establishment, read through the handler's
  // capture context. Empty when the unit touches none.
  std::vector<Symbol*> onCaps;
  // SIGNAL ... SET ONCODE(expr) (rule (93)): the code stored as ONCODE
  // before the unit runs; null when absent.
  ExprP oncodeExpr;
  // ALLOCATE (rule 87): per based-allocate-item, the based variable reference
  // (a VarRef to a based structure) and its SET(...) locator target (rule 88;
  // a POINTER or OFFSET variable, element, or member). A CONTROLLED item
  // (rule 89) may carry a dimension-attribute bound list (allocBounds[i], one
  // entry per axis: an extent expression `ub`, an explicit `*` reuse, or an
  // `lb:ub` pair) and/or a CHAR length (allocCharLen[i]); allocVarying[i]/
  // allocHasChar[i] record the trailing CHARACTER/VARYING keywords. An empty
  // bound list = bare ALLOCATE with no dimension.
  struct AllocBound {
    ExprP lb;          // lower bound of an lb:ub pair; null = single extent (lb static)
    ExprP ub;          // extent expression, or upper bound of an lb:ub pair
    bool star = false; // '*' : extent copied from the previous generation (89)
  };
  std::vector<ExprP> allocBase;
  std::vector<ExprP> allocSet;
  std::vector<std::vector<AllocBound>> allocBounds;
  std::vector<ExprP> allocCharLen;
  std::vector<char> allocVarying;
  std::vector<char> allocHasChar;
  // ALLOCATE ... IN ( area ) (rule (88)): the AREA variable the block is
  // allocated from; null = the default heap (pli_alloc). Sema fills it from
  // the declared AREA of an OFFSET base or SET target when IN is omitted
  // (ADR-317).
  std::vector<ExprP> allocArea;
  // FREE (rule 90): per item, the based variable reference. An explicit locator
  // is carried on freeBase[i]->locPtr; null means the BASED base pointer.
  std::vector<ExprP> freeBase;
  // FREE ... IN ( area ) (rule (90)): the AREA the block is returned to;
  // null = the default heap (pli_free). Sema fills it from the declared AREA
  // of an OFFSET locator or based base when IN is omitted (ADR-317).
  std::vector<ExprP> freeArea;
};

struct Proc {
  std::string name;
  SourceLoc loc{};
  bool isMain = false;
  bool isExternal = false;  // rule (42): a top-level non-MAIN procedure is
                            // externally linked under its upper-cased name
  bool isRecursive = false; // RECURSIVE option (rule (5))
  bool isFunction = false;  // has a RETURNS attribute (rules (5),(34))
  Type retTy{};             // function return type (RETURNS)
  // A structure-valued function's result type (rule 127): the name of an
  // enclosing structure variable whose shape the function returns. The parser
  // records the name; sema resolves it to a deep copy of that type into retTy.
  std::string returnsStructName;
  // Field paths of dynamic members in the RETURNS structure (rule 13), relative
  // to the structure root; nested structures recurse. Collected by sema for
  // HIR lowering so the caller can allocate buffers and the callee can deep-copy.
  std::vector<std::vector<unsigned>> retDynMemberPaths;
  std::vector<std::string> params;     // rule (4) parameterlist
  bool isPackage = false;              // extension (ADR-109): a PACKAGE block —
                                       // scope and linkage only, never emitted
  std::vector<std::string> exports;    // extension (ADR-109): EXPORTS member names
  std::vector<std::string> entryNames; // rule (3) entry-namelist extra names
  std::vector<StmtP> body;
  Proc* parent = nullptr; // lexical nesting (rule (8) sentence)
  std::vector<Symbol*> paramSyms;
  std::vector<Symbol*> localSyms;  // AUTOMATIC variables needing an alloca
  std::vector<Symbol*> directUses; // enclosing vars referenced by this body
  std::vector<Symbol*> env;        // static-link targets for this procedure
  std::string irName;              // mangled LLVM symbol
};

struct Program {
  // All procedures, flattened; `parent` preserves lexical nesting.
  std::vector<std::unique_ptr<Proc>> procs;
  // File-scope DEFINE ALIAS statements (extension, ADR-114), in order.
  std::vector<StmtP> defines;
  Proc* mainProc = nullptr;
  // Programmer-named conditions in first-use order (rule 99). A use-site key
  // is NOT the index into this list: the key is a hash of the name (see
  // Sema::resolveCondKey), so it stays the same across separately compiled
  // objects. Key 0 means ERROR, negative keys are the fixed conditions above.
  std::vector<std::string> condNames;
};

// Deep-clone implementation for factored declarations (rule 11).
// All Expr::Kind variants share the same struct layout; we copy all fields
// and recursively clone child expressions (a, b, args).
inline ExprP cloneExpr(const Expr& e) {
  auto r = std::make_unique<Expr>();
  r->kind = e.kind;
  r->loc = e.loc;
  r->ty = e.ty;
  r->ival = e.ival;
  r->wideIval = e.wideIval;
  r->fval = e.fval;
  r->decScale = e.decScale;
  r->decPrec = e.decPrec;
  r->sval = e.sval;
  r->name = e.name;
  r->path = e.path;
  r->memberPath = e.memberPath;
  // sym, locPtr, allocBaseRef, isLabel, folded — NOT cloned (sema/runtime fills)
  r->op = e.op;
  if (e.a)
    r->a = cloneExpr(*e.a);
  if (e.b)
    r->b = cloneExpr(*e.b);
  for (const auto& arg : e.args)
    if (arg)
      r->args.push_back(cloneExpr(*arg));
  return r;
}

inline InitItem cloneInitItem(const InitItem& it) {
  InitItem r;
  r.kind = it.kind;
  r.factor = it.factor;
  if (it.value)
    r.value = cloneExpr(*it.value);
  for (const auto& child : it.items)
    r.items.push_back(cloneInitItem(child));
  return r;
}

inline DeclItem cloneDeclItem(const DeclItem& base) {
  DeclItem r;
  // Trivial copies
  r.ty = base.ty;
  r.level = base.level;
  r.isEntry = base.isEntry;
  r.extName = base.extName;
  r.extCase = base.extCase;
  r.cmpat = base.cmpat;
  r.amode31 = base.amode31;
  r.amode64 = base.amode64;
  r.rent = base.rent;
  r.suppressNolaxentry = base.suppressNolaxentry;
  r.entryParams = base.entryParams;
  r.entryByValue = base.entryByValue;
  r.controlled = base.controlled;
  r.like = base.like;
  r.picture = base.picture;
  r.fileAttr = base.fileAttr;
  r.nonprint = base.nonprint;
  r.genericEntries = base.genericEntries;
  r.typeRef = base.typeRef;
  r.definedBase = base.definedBase;
  // DefinedSub has ExprP expr — deep clone each
  for (const auto& ds : base.definedSubs) {
    DefinedSub nds;
    nds.isub = ds.isub;
    nds.axis = ds.axis;
    nds.mult = ds.mult;
    nds.add = ds.add;
    if (ds.expr)
      nds.expr = cloneExpr(*ds.expr);
    r.definedSubs.push_back(std::move(nds));
  }
  r.hasPos = base.hasPos;
  r.pos = base.pos;
  r.basedBase = base.basedBase;
  r.basedNoPtr = base.basedNoPtr;
  r.area = base.area;
  r.areaStar = base.areaStar;
  r.sawStatic = base.sawStatic;
  r.offset = base.offset;
  r.offsetRef = base.offsetRef;
  r.aligned = base.aligned;
  r.unaligned = base.unaligned;
  r.alignN = base.alignN;
  r.jsonNull = base.jsonNull;
  r.initAcross = base.initAcross;
  for (const auto& it : base.initAcrossRows)
    r.initAcrossRows.push_back(cloneInitItem(it));
  r.optional = base.optional;
  r.isCondition = base.isCondition;
  r.entryVariable = base.entryVariable;
  r.limited = base.limited;
  r.paramByVal = base.paramByVal;
  r.paramByAddr = base.paramByAddr;
  r.paramDir = base.paramDir;
  r.handleAttr = base.handleAttr;
  r.handleRef = base.handleRef;
  r.internalAttr = base.internalAttr;
  r.entryParams = base.entryParams;
  r.entryIsFunction = base.entryIsFunction;
  r.entryRetTy = base.entryRetTy;
  r.returnsStructName = base.returnsStructName;
  r.uses = base.uses;
  r.sets = base.sets;
  r.reducible = base.reducible;
  r.abnormalLabel = base.abnormalLabel;
  r.normal = base.normal;
  r.reserved = base.reserved;
  r.unionAttr = base.unionAttr;
  r.labelAttr = base.labelAttr;
  r.imaginary = base.imaginary;
  r.dataAttr = base.dataAttr;
  // Deep clones
  if (base.init)
    r.init = cloneExpr(*base.init);
  if (base.slenExpr)
    r.slenExpr = cloneExpr(*base.slenExpr);
  if (base.valueInit)
    r.valueInit = cloneExpr(*base.valueInit);
  if (base.initCall)
    r.initCall = cloneExpr(*base.initCall);
  for (const auto& e : base.dynBounds)
    if (e)
      r.dynBounds.push_back(cloneExpr(*e));
  for (const auto& e : base.dynLbBounds)
    if (e)
      r.dynLbBounds.push_back(cloneExpr(*e));
  for (const auto& it : base.initItems)
    r.initItems.push_back(cloneInitItem(it));
  // Non-owning / runtime-filled — leave null/empty
  r.sym = nullptr;
  r.dynMembers.clear();
  return r;
}
