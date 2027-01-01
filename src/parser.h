// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// parser.h — recursive-descent parser for the M0 subset of TR 25.084.
#pragma once
#include "ast.h"
#include "diag.h"
#include "token.h"
#include <memory>
#include <string>
#include <vector>

// Result of encountering an END clause (rule 7). `label` non-empty means the
// END names an *enclosing* block, i.e. multiple closure (TR §2.3.2.2).
struct EndInfo {
  bool present = false;
  std::string label;
  // Labels prefixed to the END (`nxt: end;`, rule (7)): they label the group's
  // exit, so the parser places a labelled null statement after the group.
  std::vector<std::string> endLabels;
  // Label-array elements prefixed to the END (`AR(1): end;`, rule (7)): they
  // label the group's exit the same way; sema binds each element to the exit
  // statement's address (rule (65)).
  std::vector<LabelElem> labelElems;
  SourceLoc loc{};
};

class Parser {
public:
  Parser(std::vector<Token> toks, Diags& d) : t_(std::move(toks)), d_(d) {}
  std::unique_ptr<Program> parse();

private:
  // --- token access ---------------------------------------------------
  const Token& cur() const { return t_[i_]; }
  const Token& peek(size_t n = 1) const {
    size_t j = i_ + n;
    return j < t_.size() ? t_[j] : t_.back();
  }
  bool at(Tok k) const { return cur().kind == k; }
  bool atWord(const char* w) const { return cur().isWord(w); }
  void advance() {
    if (i_ + 1 < t_.size())
      ++i_;
  }
  bool eat(Tok k) {
    if (at(k)) {
      advance();
      return true;
    }
    return false;
  }
  bool eatWord(const char* w) {
    if (atWord(w)) {
      advance();
      return true;
    }
    return false;
  }
  bool expect(Tok k, const char* rule = "");
  void resync(); // error recovery: skip to next ';'

  // --- contextual keyword recognition (ADR-004) -----------------------
  bool atStmtKeyword(const char* w) const;
  bool looksLikeAssignment() const;
  StmtP keywordStatement(Proc* owner, const std::vector<std::string>& labels, bool probe);
  StmtP probeKeywordStatement(Proc* owner, const std::vector<std::string>& labels);

  // --- grammar --------------------------------------------------------
  void parseExternalProcedure();
  void parsePackage(const std::string& name, SourceLoc loc); // PACKAGE (extension, ADR-109)
  Proc* startProc(const std::string& name, SourceLoc loc, Proc* parent);
  EndInfo parseProcBody(Proc* p);
  EndInfo parseBody(Proc* owner, std::vector<StmtP>& body, const std::string& ownName);
  void parseEndOptions(); // compoundend [procedure-optionslist] (TR §2.3.2.2)
  StmtP parseStatement(Proc* owner);
  // condition-prefix-list (rules (60)-(63)): consume `(cond [, cond]*) :`
  // and record the enables/disables on the statement. False after a
  // diagnostic (a malformed prefix).
  bool parseCondPrefixes(Stmt* st);
  StmtP parseDeclare();
  StmtP parseIf(Proc* owner);
  StmtP parseDo(Proc* owner, const std::vector<std::string>& labels);
  StmtP parseSelect(Proc* owner);        // SELECT (extension, ADR-104): desugars to IFs
  StmtP parseLoopExit(bool isIterate);   // LEAVE/ITERATE [label] (extension, ADR-105)
  StmtP parseDefineAlias();              // DEFINE ALIAS name attrs (extension, ADR-114)
  StmtP parseDefineOrdinal();            // DEFINE ORDINAL name (members...) (extension, ADR-404)
  StmtP parseDefineStructure();          // DEFINE STRUCTURE name ... (extension, ADR-405)
  StmtP parseDefineConstant();           // DEFINE CONSTANT name const (extension, ADR-205)
  static ExprP cloneExpr(const Expr* e); // deep copy for SELECT value lists
  std::vector<InitItem>
  cloneInitItems(const std::vector<InitItem>& src); // deep copy for factored INITIAL
  // Decode a hex X literal payload to bytes (rule (143)); false after a
  // diagnostic, in which case out is untouched.
  bool decodeHexLiteral(const std::string& hex, SourceLoc loc, std::string& out);
  StmtP parsePut();
  StmtP parseDisplay(); // display-statement (rule 114)
  StmtP parseGet();
  // Parse one datalist element (rule (111)): an expression, or an iterative
  // datalist `( expr DO var = from TO to [BY by] )` lowered to an
  // Expr::PutIter node. Used by the LIST, DATA and EDIT datalists alike.
  ExprP parseDatalistElement(const char* rule);
  // Edit-directed transmission (rule (108)): parse `EDIT ( { ( datalist )
  // formatlist }••• )` into st->items/st->formats with st->edit set. Returns
  // true on success; on error emits a diagnostic, resyncs, and returns false.
  bool parseEditClause(Stmt* st);
  // Parse one format item (rules (46)-(54)) into st->formats; returns false
  // (after a diagnostic) on an unimplemented or malformed item. An
  // iteration group (n)(...) unrolls inline, nesting by recursion.
  bool parseFormatItem(Stmt* st);
  // Parse one format item into out (groups unroll here); single items land
  // in parseSingleFormatItem.
  bool parseFormatItemInto(std::vector<FormatItem>& out);
  // Parse one non-group format item into fi.
  bool parseSingleFormatItem(FormatItem& fi);
  // FORMAT statement (rule (44)): FORMAT(formatlist); with labels for R(ref).
  StmtP parseFormatStmt(const std::vector<std::string>& labels);
  StmtP parseCall();
  StmtP parseWait();  // WAIT (rule 82, QR2.8): WAIT(ev,...)[(count)];
  StmtP parseDelay(); // DELAY (rule 83, QR2.8): DELAY(expr);
  StmtP parseAssignment();
  StmtP parseOn(Proc* owner); // rule (91)
  StmtP parseRevert();        // rule (92)
  StmtP parseSignal();        // rule (93)
  // Parse one condition (rule 94); returns its name ("ERROR" or a rule (99)
  // programmer-named condition, otherwise "" after diagnosing the
  // unimplemented condition). A file condition (ENDFILE, rule 97) writes its
  // FILE reference through fileArg.
  std::string parseCondition(std::string* fileArg = nullptr);
  // Consume a balanced (...) group (e.g. an unimplemented CHECK list).
  void skipParen(const char* rule);
  StmtP parseAllocate(); // ALLOCATE (rule 87)
  StmtP parseFree();     // FREE (rule 90)
  StmtP parseOpen();     // OPEN (rules 100,101)
  StmtP parseClose();    // CLOSE (rules 102,103)
  StmtP parseRecordIO(); // READ/WRITE/REWRITE/DELETE (rules (112),(113))
  void parseProcOptions(Proc* p);
  bool parseDeclItem(DeclItem& item);
  // Parse the dimension + attribute tail shared by a declaration item and by a
  // factored declaration list (rule 11); builds item.ty / item.dims / item.init.
  void parseDeclTail(DeclItem& item);
  // Try to parse a dimension (rules (12),(13)) at the current LParen. Consumes
  // tokens only when it is genuinely a dimension; returns false (with the token
  // stream restored) so the caller can treat the group as a precision/length.
  // Fills `out` with the per-axis Dim (a dynamic axis is marked `dyn`/`lbDyn`)
  // and `dynBounds` with the runtime upper-bound expression of each dynamic
  // upper bound, `dynLbBounds` with the runtime lower-bound expression of each
  // dynamic lower bound (null entries for constant axes). Supports (ub),
  // (lb:ub), and (expr)/(lb:expr).
  bool tryParseDimension(std::vector<Dim>& out, std::vector<ExprP>& dynBounds,
                         std::vector<ExprP>& dynLbBounds);
  bool parseDescriptorType(Type& out);              // one ENTRY parameter type (rule 38)
  bool parseEntryParams(std::vector<Type>& params); // ENTRY ( ... )

  // Shared scalar-computational attribute accumulator (rules 15-18). Both
  // parseDeclItem (rule 11) and parseDescriptorType (rule 38) consume the same
  // attribute words; only their conflict checking and type selection differ.
  struct AttrBag {
    bool fixed = false, floating = false, binary = false, decimal = false;
    bool character = false, bit = false, varying = false;
    bool varyingz = false;
    bool varying4 = false; // VARYING4 (z/OS 6.2); storage alias of VARYING in this compiler
    bool pointer = false;
    bool picture = false;    // PICTURE('...') (rules (19),(146)-(148), ADR-290)
    bool complex = false;    // COMPLEX (QR2.2/CM5): a real+imaginary pair
    bool imaginary = false;  // IMAGINARY (IBM Enterprise PL/I extension, ADR-364)
    bool file = false;       // FILE (rules 39,40): a named file variable
    bool controlled = false; // CONTROLLED (rule (15), ADR-140): generation-stack storage
    bool area = false;       // AREA (rule (20)): a region for BASED allocation
    ExprP areaSize;          // AREA( expression ): region size in bytes; null = default
    bool areaStar = false;   // AREA(*): the size is inherited from the argument
    bool staticAttr = false; // STATIC keyword seen (a warned no-op; AREA diagnoses it)
    bool offset = false;     // OFFSET (rule (22)): a locator into an AREA
    std::string offsetRef;   // OFFSET( area ): the associated AREA; empty = unassociated
    bool task = false;       // TASK (rules (15),(79), QR2.8): a task name
    bool event = false;      // EVENT (rules (15),(79),(82), QR2.8): an event name
    bool aligned = false;    // ALIGNED (rule (15)): natural layout (the default)
    bool unaligned = false;  // UNALIGNED (ADR-169): packed layout for C interop
    int alignedN = 0;        // ALIGNED(n): explicit alignment override (z/OS 6.2)
    bool jsonNull = false;    // JSONNULL (z/OS 6.2): emit as JSON null in JSONPUT
    int prec = -1, scale = 0, slen = -1;
    bool starLen = false; // '*' string length (rule (18)): adjustable extent
    ExprP slenExpr;       // CHAR(n) runtime length expression (rule (18)); null = constant
  };
  // Consume one attribute word (FIXED, FLOAT, BINARY, DECIMAL, CHARACTER,
  // BIT, VARYING, REAL) with its optional precision into `bag`. Returns true
  // if the current token was such an attribute. `rule` cites the TR production
  // for the precision parenthesised group (16 for a declaration, 38 for a
  // descriptor parameter).
  bool parseScalarAttr(AttrBag& bag, const char* rule);
  // Parse a GENERIC WHEN selector's attribute spec into a Type (attribute
  // class only: precision/scale/length are wildcards). rule (41).
  bool parseWhenType(Type& out);
  // The scale factor of a FIXED attribute must fit the precision (rule (16)):
  // FIXED DECIMAL(p,q) takes q <= p decimal digits; FIXED BINARY(p,q) takes
  // q < p binary digits (the sign bit takes one of the p).
  static bool fixedScaleFits(const AttrBag& bag, bool binary);
  // --- nesting depth guards ---------------------------------------------
  // A deeply nested expression or block must be diagnosed, not crash the
  // compiler with a stack overflow. The counters are RAII-guarded so every
  // exit path decrements them.
  int exprDepth_ = 0;
  int blockDepth_ = 0;
  static constexpr int kMaxExprDepth = 512; // a parenthesised level costs two
  static constexpr int kMaxBlockDepth = 128;
  // A replicated string constant is expanded at parse time; 1 MiB of result
  // is far beyond any real program and keeps a short source line from
  // asking for gigabytes.
  static constexpr long long kMaxReplicatedChars = 1 << 20;
  // A structure level number is 1..49 (IBM PL/I); a deeper level builds a
  // deeper member tree, which sema walks recursively.
  static constexpr int kMaxStructureLevel = 49;
  struct DepthGuard {
    int& d;
    explicit DepthGuard(int& depth) : d(depth) { ++d; }
    ~DepthGuard() { --d; }
  };

  // --- expressions (rules 115-129) ------------------------------------
  ExprP parseExpr(int minPrec = 1);
  // parseExpr with a placeholder for a failed parse: the tree must not hold a
  // null expression, because sema dereferences the expressions it walks (the
  // diagnostic has already been reported, and the driver stops before sema).
  ExprP parseExprOrPlaceholder();
  ExprP parseUnary();
  ExprP parsePower();
  // Parse a simple variable reference (VarRef or Subscript) for lvalue contexts.
  ExprP parseReference();
  ExprP parsePrimary();
  // A ': ... :' enquiry designator (ADR-206/207/208): captures the raw words
  // between the colons for the five enquiry built-ins to interpret.
  ExprP parseTypeDesignator(const char* rule);

  // --- INITIAL itemlist (rules 26-31) ---------------------------------
  // Parse a comma-separated list of INITIAL items, stopping at the enclosing
  // ')'. Returns the item tree for sema to expand. If `topLevel` is true,
  // a parenthesized constant '(n)' is treated as a Group (single-element
  // itemlist) rather than a Value, to support factored INITIAL per-name
  // itemlists: INITIAL((1), (2)).
  std::vector<InitItem> parseInitialList(bool topLevel = false);
  // Parse one INITIAL item: a constant, an iteration factor (n) value/sublist,
  // a '*' repeat-last, or a parenthesised group. If `topLevel` is true,
  // a parenthesized constant '(n)' is treated as a Group.
  InitItem parseInitialItem(bool topLevel = false);

  std::vector<Token> t_;
  Diags& d_;
  size_t i_ = 0;
  std::unique_ptr<Program> prog_ = std::make_unique<Program>();
  EndInfo pendingEnd_{}; // propagates multiple closure outward
  // End-clause labels (rule (7)) collected by the closing group: a following
  // labelled null statement marks the group's exit for a GO TO.
  std::vector<std::string> endClauseLabels_;
  // End-clause label-array elements (rule (7)) collected by the closing
  // group: bound to the exit statement's address by sema (rule (65)).
  std::vector<LabelElem> endClauseLabelElems_;
  StmtP closeWithEndLabels(StmtP base);
  // Scope of a condition prefix on a PROCEDURE statement (rules (60)-(63)):
  // 0 = inherit, 1 = enabled, -1 = disabled. Every statement parsed inside
  // that procedure starts from this state.
  int procStrRange_ = 0;
  int procStrz_ = 0;
  // Scope of the CHECK/NO... prefix elements on a PROCEDURE statement
  // (rules (61),(95),(96); ADR-320): 0 = default, 1 = disabled by the
  // procedure's prefix, 2 = re-enabled by CHECK. Every statement parsed
  // inside that procedure starts from this state.
  int procCond_[7] = {0, 0, 0, 0, 0, 0, 0};
};
