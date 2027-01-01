// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM
// irgen.h — LLVM IR generation.
//
// M1 generates IR with llvm::IRBuilder<> (ADR-002); `run` prints the built
// llvm::Module to textual IR so the driver and the Makefile/clang pipeline are
// unchanged. Everything the rest of the compiler sees is the IRGen/Val
// interface below; parser and sema are untouched.
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"

#include "ast.h"
#include "diag.h"
#include "hir.h"
#include "irgen_decisions.h"
#include "sema.h"

// Experimental lowering modes (design-docs/mlir-runtime-migration-plan.md §5.2).
// Auto: use each operation's policy-table default. Runtime: force pli_* calls.
// LLVM: direct IRBuilder where implemented, else runtime fallback. MLIR: only
// in MLIR-enabled builds (P2).
enum class LowerMode { Auto, Runtime, LLVM, MLIR };

// A materialised PL/I value.
//   scalars : `reg` holds the LLVM value (i32/i64/double, or i1 for BIT)
//   strings : `ptr` holds a pointer to the first character and `len` an i64
//   complex : `cpx` holds an {double,double} struct of the real/imaginary parts
struct Val {
  Type ty{};
  llvm::Value* reg = nullptr;
  llvm::Value* ptr = nullptr;
  llvm::Value* len = nullptr;
  llvm::Value* cpx = nullptr;
  // A complex value is the {double,double} struct itself. A scalar variable
  // load publishes it as `cpx`; a subscript or member load has it in `reg`
  // (the loaded struct), so every consumer reads it through here.
  llvm::Value* cpxVal() const { return cpx ? cpx : reg; }
};

class IRGen {
public:
  IRGen(Diags& d, Sema& s, std::string triple, bool noSizeChecks = false, bool noZdivChecks = false,
        bool noConvChecks = false, bool noSubChecks = false, bool linkBitcode = false,
        LowerMode lowerMode = LowerMode::Auto, std::map<std::string, LowerMode> perOpOverrides = {},
        std::string platformBc = "", bool noMemoryEffects = false, bool optimize = true)
      : noMemoryEffects_(noMemoryEffects), optimize_(optimize), d_(d), sema_(s),
        triple_(std::move(triple)), mod_("pli", ctx_), b_(ctx_), noSizeChecks_(noSizeChecks),
        noSubChecks_(noSubChecks), noZdivChecks_(noZdivChecks), noConvChecks_(noConvChecks),
        linkBitcode_(linkBitcode), platformBc_(std::move(platformBc)), lowerMode_(lowerMode),
        perOpOverrides_(std::move(perOpOverrides)) {}

  std::string run(HProgram& prog);

  // WS-A2 (ADR-267): the effects another module published for the external
  // procedures this unit calls, read from a published-effects file.
  // The library-call remark (ADR-254): every built-in that hands a
  // conversion to the library routine reports it.
  void setRemarkLibraryCalls(bool on) { remarkLibraryCalls_ = on; }
  // D1 (ADR-365): the differential oracle for the range fact — the same
  // program with the fact suppressed, so a pair prices what it is worth.
  void setNoRangeFacts(bool on) { noRangeFacts_ = on; }
  void setPublishedEffects(std::map<std::string, pli::PublishedEffect> e) {
    published_ = std::move(e);
  }

  // WS-A2 (ADR-267): what this module's own procedures promise, for publishing
  // to the modules that call them.
  const std::map<const HProc*, pli::ProcEffects>& procEffects() const { return effects_; }
  // The digest of a procedure's PL/I signature: the promise is published for
  // it, and a consumer only uses a promise published for the same signature.
  std::string definitionDigest(const HProc* p) const;

  // The facts the compiler computed while lowering (ADR-260); --print-facts
  // dumps them. The store lives in irgen_decisions.cpp, outside this file.
  const pli::FactStore& facts() const { return facts_; }

  // Module ownership for the in-process backend (review §4): reuses run()
  // (so `-emit-llvm` stays byte-identical) then re-parses the IR into a fresh
  // context the caller owns. Null on any diagnostic failure.
  struct OwnedModule {
    std::unique_ptr<llvm::LLVMContext> ctx;
    std::unique_ptr<llvm::Module> mod;
  };
  std::unique_ptr<OwnedModule> takeModule(HProgram& prog);

private:
  // --- emission primitives -------------------------------------------
  llvm::Type* llvmTy(const Type& t);
  llvm::Value* i32(int v);
  llvm::Value* i64(long long v);
  llvm::Value* i128(PliI128 v);
  // LLVM constant for a wide DECIMAL literal rescaled to FIXED target t (ADR-191).
  llvm::Constant* wideDecConstant(const Type& t, PliI128 w);
  llvm::Value* flt(double d);
  llvm::AllocaInst* entryAlloca(llvm::Type* ty, const llvm::Twine& name);
  void startBlock(llvm::BasicBlock* bb); // branch into bb unless terminated, then insert there
  void newBlock();                       // a fresh dead block for unreachable code
  void branch(llvm::BasicBlock* target);
  llvm::GlobalVariable* globalString(const std::string& s);

  // --- lvalues / storage ---------------------------------------------
  llvm::Value* addressOf(Symbol* sym);
  // Every storage-owning symbol this frame can address directly (global,
  // local alloca, parameter, or a static link) to its address value.
  std::unordered_map<Symbol*, llvm::Value*> symAddr_;
  // Per-symbol biased base for constant lower bounds (ADR-418): the array
  // alloca offset by -sum(lb_k * stride_k) * sizeof(element), emitted once at
  // entry so a scaled index GEP needs no per-access lower-bound subtraction.
  std::unordered_map<Symbol*, llvm::Value*> biasedBase_;
  // A10: one marker global per FILE variable. Its address is the file's
  // identity across separately compiled units; EXTERNAL files use a common
  // symbol so the linker merges the marker.
  std::unordered_map<Symbol*, llvm::GlobalVariable*> fileMarkers_;
  // P6.1b (ADR-215): every internal-procedure parameter decided by-value
  // (read-only scalar, address never taken) maps to true; absent or false
  // keeps the by-reference address form. Filled by computeWholeProgramFacts.
  std::unordered_map<Symbol*, char> byValParam_;
  // P2 alias facts (LICM/LAA): one domain per emitted function; each plain
  // AUTOMATIC local owns a scope in it. Scalar loads/stores stamp
  // !alias.scope={own} + !noalias={all other scopes}. Reset per function so
  // nested procedures never claim disjointness from a parent frame.
  llvm::MDNode* aliasDomain_ = nullptr;
  std::vector<llvm::MDNode*> aliasScopes_;
  std::unordered_map<Symbol*, llvm::MDNode*> aliasScopeOf_;
  // Stamp !alias.scope/!noalias on one memory instruction for symbol s;
  // silently skips symbols without a scope (shared/aliased storage).
  void annotateAlias(llvm::Instruction* inst, Symbol* s);
  // Stamp !range from a FIXED BINARY(p) declared precision on a load (D1,
  // ADR-365). The fact is emitted only where the SIZE check enforces the
  // declared range at every write and no other declaration shares the storage;
  // `memberPath` names the UNION levels when the load is a member leaf.
  void stampFixedBinRange(llvm::LoadInst* load, const Type& ty, Symbol* root = nullptr,
                          const std::vector<unsigned>* memberPath = nullptr);
  // P3.3 loop metadata state (set in emitDoIter preheader, used on backedge).
  llvm::MDNode* loopID_ = nullptr;
  llvm::SmallVector<llvm::Metadata*, 4> loopMDs_;
  // For a dynamic (runtime-extent, rule (13)) array symbol: the runtime upper
  // bound value of its dynamic axis, loaded once at block entry.
  std::unordered_map<Symbol*, std::vector<llvm::Value*>> dynUb_;
  // For an adjustable-length `CHAR(*)` parameter (rule (18)): the live length,
  // read from the caller-supplied hidden i64 length argument once at entry.
  // The mirror of `dynUb_` for character parameters.
  std::unordered_map<Symbol*, llvm::Value*> dynLen_;
  // For a CONTROLLED `CHAR(*)` dummy (rules (15),(18)): the effective
  // generation-stack key, selected from the hidden i64 slot-key argument at
  // entry (-1 = fresh stack, else the actual's key). The mirror of `dynLen_`
  // for CONTROLLED parameters; every pli_ctl_* call uses it via ctlKeyOf.
  std::unordered_map<Symbol*, llvm::Value*> ctlKey_;
  // The runtime lower bound value of a dynamic lower bound (rule (13)), the
  // mirror of `dynUb_`, loaded once at block entry.
  std::unordered_map<Symbol*, std::vector<llvm::Value*>> dynLb_;
  // Map from AST Proc* to HProc* for callee lookup during call emission.
  std::unordered_map<const Proc*, const HProc*> procToHProc_;
  // Owned synthetic symbols for return value dynamic member bounds.
  std::vector<std::unique_ptr<Symbol>> ownedRetSyms_;

  // The membership table of each constant character alphabet used by
  // VERIFY/SEARCH (ADR-241), keyed by the alphabet's text.
  std::map<std::string, llvm::GlobalVariable*> searchTables_;
  // The translate table of each constant (out, in) pair used by TRANSLATE
  // (ADR-273), keyed by `out` + NUL + `in`.
  std::map<std::string, llvm::GlobalVariable*> translateTables_;
  // Dynamic array member (rule 13) runtime bound values, keyed by (structure
  // symbol, member field path), recorded once at block entry.
  struct MemberDyn {
    Symbol* sym = nullptr;
    std::vector<unsigned> path;
    bool operator==(const MemberDyn& o) const { return sym == o.sym && path == o.path; }
    struct Hash {
      size_t operator()(const MemberDyn& k) const {
        size_t h = std::hash<Symbol*>{}(k.sym);
        for (unsigned u : k.path)
          h = h * 31 + u;
        return h;
      }
    };
  };
  struct MemberBounds {
    llvm::Value* ub = nullptr;
    llvm::Value* lb = nullptr;
  };
  std::unordered_map<MemberDyn, MemberBounds, MemberDyn::Hash> memberDyn_;
  void emitGlobals();
  void declareProc(HProc* p); // pre-create a proc's functions/aliases so calls resolve
  // WS-A1 (ADR-264): what each procedure can do to memory, computed by the
  // decision layer before any function is declared, so the promise can be
  // stamped on the function itself.
  std::map<const HProc*, pli::ProcEffects> effects_;
  // WS-A2 (ADR-267): the effects another module published for the external
  // procedures this unit calls. A caller that cannot see the callee's body
  // has this description and nothing else.
  std::map<std::string, pli::PublishedEffect> published_;
  // Stamp a published promise on an external declaration.
  void applyPublishedEffect(llvm::Function* f, const Symbol* sym);
  // --no-memory-effects: skip the inference, so every call keeps LLVM's
  // default effects. The escape hatch that lets a benchmark measure what the
  // inference is worth.
  bool noMemoryEffects_ = false;
  // True above -O0: the packed-integer BIT lowering (ADR-314) relies on the
  // optimizer, so the byte-array path stays for -O0 where packing is pure
  // extra work.
  bool optimize_ = true;
  // The library-call remark (ADR-254): --remark-library-calls makes every
  // library-path built-in report the conversion it hands to the routine.
  bool remarkLibraryCalls_ = false;
  // D1 (ADR-365): --no-range-facts suppresses the declared-precision !range,
  // the oracle that lets a benchmark price the fact itself.
  bool noRangeFacts_ = false;
  // D1 (ADR-365): storage the range fact may not describe — an overlay base, an
  // address that escapes to a callee or ADDR, a raw READ INTO / UNSPEC store,
  // and any target written under a (NOSIZE) prefix.
  std::unordered_set<const Symbol*> rangeUnsafe_;
  // WS-K8 (ADR-257): the compiler's slot for a CONTROLLED variable's current
  // generation — the ALLOCATE fills it, so a reference is a load.
  std::map<Symbol*, llvm::Value*> ctlAnchor_;
  // The source location of the statement or built-in call being lowered, for
  // that remark.
  SourceLoc curLoc_;
  pli::MemEffect effectOf(const HProc* p) const;
  // The control-flow verdict: can the procedure unwind, does it return?
  void applyControlAttrs(llvm::Function* f, const HProc* p);
  void emitProc(HProc* p);
  void emitPlainProc(HProc* p, llvm::Type* retLLVM);
  void emitMultiEntryProc(HProc* p, const std::vector<HStmt*>& entries);
  void allocaLocals(HProc* p);
  void emitInitials(HProc* p); // INITIAL stores on AUTOMATIC vars (rule 26)
  // Folded constant INITIAL/VALUE on a Fixed/Float scalar (rules (26), ADR-108):
  // true + `out` when `s` qualifies. Stored at alloca time so later entry code
  // (dynamic bounds) loads the value even without optimization.
  bool constScalarInit(Symbol* s, Val& out);
  // Record the runtime upper bound of each dynamic (runtime-extent) array
  // parameter at entry (rules (12),(13),(34)-(38)): a parameter like `x(k)` is
  // a by-reference pointer with no own storage, so its extent must be read from
  // the bound argument (itself by-ref) once, mirroring allocaLocals' locals.
  void recordDynParamUbs(const std::vector<Symbol*>& params);
  void collectGotoBlocks(HStmt* s,
                         std::vector<int>& chain); // assign an LLVM block to each labelled stmt
  // rule (56): LLVM function name for an ENTRY statement's alternate entry point.
  static std::string entryIrName(const std::string& proc, const std::string& parent,
                                 const std::string& entry);
  // ON ERROR handlers (rules (91)-(94)): assign dense handler ids (1-based;
  // 0 means SYSTEM), pre-create the handler functions, and fill their bodies.
  void assignOnIds(HProgram& prog);
  void declareOnHandlers(HProgram& prog);
  void emitOnHandlers(HProgram& prog);
  void emitOn(HStmt* s);     // establish a handler (or SYSTEM)
  void emitSignal(HStmt* s); // raise ERROR: dispatch or take the system action
  void emitFinishSignal();   // FINISH at a task procedure's exit (ADR-322)
  Val applyUnderflow(Val r, llvm::Value* a, llvm::Value* b); // UNDERFLOW (ADR-326)
  Val applyOverflow(Val r);                                  // OVERFLOW (ADR-333)
  // IBM's normal-return rule for OVERFLOW: raise ERROR through the runtime ON
  // stack, or take ERROR's system action when no unit is established.
  void emitErrorRaise(const std::string& msg = "", long long code = 1000);

  // --- statements & expressions --------------------------------------
  void emitStmt(HStmt* s);
  void beginStmt(HStmt* s);
  void finishStmt();
  // WS-K8 (ADR-257): the slot holding a CONTROLLED variable's current
  // generation, created on first use.
  llvm::Value* ctlAnchorSlot(Symbol* sym);
  // The declared extent of a statically bounded CONTROLLED variable.
  long long ctlDeclaredExtent(Symbol* sym);
  // WS-K8 (ADR-257): keep the anchor in step with the runtime's generation
  // stack.
  void ctlNoteAlloc(Symbol* sym, llvm::Value* addr);
  void ctlNoteFree(Symbol* sym, llvm::Value* addr);
  void emitAssign(HStmt* s);
  // Self-append peephole (rule (119), P4): X = X || lit... appends in place
  // for AUTOMATIC scalar VARYING targets; false for any other shape.
  bool emitSelfAppend(HStmt* s);
  // Constant-offset concatenation store (rule (119), ADR-242): A = B || C
  // into a fixed-length CHARACTER target stores every leaf at a constant
  // offset, with no temporary buffer; false for any other shape.
  bool emitConcatConstStore(HStmt* s);
  // Merge two masked bit tests on the same value into one masked test
  // (ADR-243): (X & M1) = E1 & (X & M2) = E2 is one test on X. False for
  // any other shape, and when the two tests may not be merged.
  bool emitCombinedBitTest(HExpr* e, Val& out);
  // Lower one masked bit test, (X & M) = E, on a BIT(n<=64) value as a
  // packed-integer compare: pack(X) & M against E, instead of materialising
  // the byte-array AND and comparing byte by byte. False for any other shape.
  bool emitMaskedBitTest(HExpr* e, Val& out);
  // Value-width-independent BIT comparison (Wave 4 slice 3): compares two
  // BIT operands of any width as a byte loop, masking padding bits (ADR-283).
  Val emitBitCmp(const Val& a, const Val& b, Tok op, SourceLoc loc);
  // True when `s` is a parameter of the current procedure or of one of its
  // enclosing procedures: such a symbol's storage may be the caller's.
  bool isParamOfScope(Symbol* s) const;
  // Rule (119): a concat RHS evaluates into a fresh pli_alloc buffer; once
  // an assignment has copied it into the target the buffer is dead. Free it
  // unless the RHS is some other shape (no-op then).
  void freeConcatTemp(HExpr* rhs, llvm::Value* buf);
  // libc scan declaration (memchr/memcmp) with audited facts for LICM (P4).
  llvm::Function* scanFn(const std::string& name, llvm::Type* ret,
                         llvm::ArrayRef<llvm::Type*> params);
  void emitIf(HStmt* s);
  void emitDoWhile(HStmt* s);
  void emitDoIter(HStmt* s);
  void emitPut(HStmt* s);
  void emitPutListValue(const Val& v);
  // A PUT iterative datalist (rule (111)): run its DO specification, calling
  // `emitOne` with the expression to evaluate. Same loop for LIST (writes each value
  // list-directed), EDIT (feeds the format pairer), and DATA (writes NAME=value).
  void emitPutIter(HExpr* e, std::function<void(HExpr*)> emitOne);
  // DATA names and element values must share one evaluation of each index.
  std::unordered_map<HExpr*, Val> dataIndexValues_;
  void emitPutDataReference(HExpr* e);
  // WRITE ... LOCATE(v) (rule (113)): the record holds the based variable's
  // current contents - one value's image, or a structure's members' images
  // in declaration order.
  void writeLocateValue(llvm::Value* slot, const Type& ty, llvm::Value* addr, SourceLoc loc);
  void writeLocateMembers(llvm::Value* slot, const Type& ty, llvm::Value* addr, SourceLoc loc);
  void emitGet(HStmt* s); // GET (rules 104-109), list-directed input
  // ADR-233: the stream calls of one statement, deferred so the whole record
  // is written or read under the matching lock. A program without a task
  // emits the call in place - no deferral, no lock, no cost.
  struct PendingCall {
    llvm::Function* fn = nullptr;
    std::vector<llvm::Value*> args;
    bool capture = false; // keep the call's result (the STRING close)
    // Code emitted after the lock is released: the GET path stores the value
    // the statement read. The results are the deferred calls' return values
    // in order; idx is this call's index in that list.
    std::function<void(const std::vector<llvm::Value*>&, size_t)> post;
  };
  std::vector<PendingCall> pendingCalls_;
  // The results of the deferred calls made so far in this statement: the
  // post actions index into it. The inline path (a program without a task)
  // keeps the same list, so an index means the same thing in both paths.
  std::vector<llvm::Value*> callResults_;
  // True when the program has an asynchronous CALL (rule (79)): then every
  // stream statement is written or read under the matching lock.
  bool hasAsync_ = false;
  // The result of the last captured stream call.
  llvm::Value* lastPutResult_ = nullptr;
  // Record one stream call; a program with a task writes it at the end of the
  // statement, under the lock, a program without one writes it in place.
  void deferCall(const char* fn, std::vector<llvm::Value*> args, bool capture = false,
                 std::function<void(const std::vector<llvm::Value*>&, size_t)> post = nullptr);
  // Write the deferred calls of the statement between the two bracket calls
  // (the lock) and run their post actions after it. Returns the result of the
  // last captured call.
  llvm::Value* flushCalls(const char* beginFn, const char* endFn);
  // Edit-directed transmission (rule (108)): walk the format list, pairing each
  // data item with its A/F format and emitting the control (X/SKIP/PAGE/LINE)
  // items in order.
  void emitPutEditItems(HStmt* s);
  void emitPutEditItem(const HFormatItem& f, HStmt* s, size_t& di, llvm::Value* defW,
                       llvm::Value* defD, const std::vector<Val>& dataItems);
  void emitGetEditItems(HStmt* s);
  void emitGetEditItem(const HFormatItem& f, HStmt* s, const std::vector<HExprP>& items, size_t& di,
                       llvm::Value* defW);
  // Data-directed output (rule (106)): each item as NAME=value, ", "-separated
  // and ";"-terminated; names are compile-time globals, values reuse the
  // list-directed printers.
  void emitPutDataItems(HStmt* s);
  void emitPutDataStruct(HExpr* t, const std::string& prefix);
  void emitPutDataScalar(HExpr* t, const std::string& name);
  // Data-directed input (rule (106)): read NAME=value pairs in any order,
  // storing each into the matching item and skipping unknown names.
  void emitGetDataItems(HStmt* s);
  // Store a list-directed input value into a data-list reference (the same
  // target-addressing as an assignment's left-hand side).
  void storeGetTarget(HExpr* t, const Val& v, SourceLoc loc);
  void emitCall(HStmt* s);
  // Asynchronous CALL (rule (79), QR2.8): pack the callee arguments into a
  // heap context, spawn a detached thread running a per-site wrapper, and
  // return at once. Shared by emitCall when a task option is present.
  void emitAsyncCall(HStmt* s);
  // Shared spawn tail for emitAsyncCall: builds the context and spawns the
  // task, passing PRIORITY if present.
  void emitAsyncSpawn(HStmt* s, llvm::Function* calleeF, std::vector<llvm::Value*> callArgs,
                      const std::vector<llvm::Type*>& dummyTys);
  void emitWait(HStmt* s); // WAIT (rule (82), QR2.8)
  // One WAIT operand -> its event addresses (an EVENT array expands).
  void appendWaitAddrs(HExpr* e, std::vector<llvm::Value*>& out, SourceLoc loc);
  // Address of a task/event operand (rule (78),(81)): accepts a scalar,
  // array-element (ev(i)) or member reference, covering CONTROLLED/dynamic
  // storage for the latter two. Returns a pointer to the underlying flag.
  llvm::Value* taskEventAddr(HExpr* e, SourceLoc loc);
  void emitDelay(HStmt* s);    // DELAY (rule (83), QR2.8)
  void emitAllocate(HStmt* s); // ALLOCATE (rule 87)
  void emitFree(HStmt* s);     // FREE (rule 90)
  void emitOpen(HStmt* s);     // OPEN (rules 100,101)
  void emitClose(HStmt* s);    // CLOSE (rules 102,103)
  // A10: the FILE variable's marker global and its process-wide runtime slot.
  // The slot is looked up by the marker's address, so units cannot collide.
  llvm::GlobalVariable* fileMarker(Symbol* f);
  llvm::Value* fileSlotValue(Symbol* f);
  // A10: a file condition's key is base minus the runtime slot, not a
  // per-unit compile-time constant.
  llvm::Value* fileCondKeyValue(HStmt* s);
  void emitRecordRead(HStmt* s);         // READ (rules (112),(113)): one binary record in
  void emitRecordWrite(HStmt* s);        // WRITE (rules (112),(113)): one binary record out
  void emitRecordRewrite(HStmt* s);      // REWRITE (rule (112)): replace the current record
  void emitRecordDelete(HStmt* s);       // DELETE (rule (112)): remove the current record
  void emitRecordReadKeyed(HStmt* s);    // READ ... KEY(k) [KEYTO(kv)]
  void emitRecordWriteKeyed(HStmt* s);   // WRITE ... KEY(k)
  void emitRecordRewriteKeyed(HStmt* s); // REWRITE ... KEYFROM(k)
  void emitRecordDeleteKeyed(HStmt* s);  // DELETE ... KEYFROM(k)

  // Address of one call argument for a by-reference parameter (rule 4): a
  // direct variable of the same type passes its own address; anything else is
  // copied into a fresh dummy argument. Shared by emitCall and emitExpr so the
  // marshalling logic has a single home. `dummyTy`, when non-null, receives
  // the dummy's allocated type for a copied actual, so an asynchronous call
  // can carry the value in its heap context instead of the caller's frame
  // (A9, ADR-352); it is left null for a direct address.
  llvm::Value* argAddr(HExpr* a, const Type& pty, llvm::Type** dummyTy = nullptr);
  // Materialized call actuals, keyed by the expression node. argAddr evaluates
  // an actual once and records it; argLen (the hidden CHAR(*) length argument)
  // reads the record back, so an actual is evaluated exactly once per call
  // (rule 78). Without the record the actual ran twice — once for the buffer
  // and once for its length — and the two evaluations could disagree.
  std::unordered_map<HExpr*, Val> actuals_;
  // A CHARACTER VARYING argument of a different declared length than the
  // parameter is marshalled into a parameter-sized dummy (see argAddr); after
  // the call the callee's result is copied back into the caller's variable,
  // clamped to the caller's own capacity. Each entry records what to copy
  // back; flushVarWrites emits the copies right after a synchronous call.
  struct PendingVarWrite {
    llvm::Value* dummy = nullptr; // the parameter-typed dummy alloca
    Symbol* sym = nullptr;        // the caller's varying-char variable
    Type pty;                     // the parameter (dummy) type, for layout
  };
  // Saves and restores `actuals_` around a call, so a nested call does not
  // clobber the outer call's entries (the outer scope is restored intact).
  // The lifetime markers and the pending VARYING copy-backs are scoped the
  // same way: a nested call ends only its own buffers' lifetimes and copies
  // back only its own arguments — otherwise the outer buffer's lifetime
  // would end before the outer call had even filled it, and the outer
  // call's copy-back would happen before the outer call had run.
  struct ActualScope {
    IRGen& g;
    std::unordered_map<HExpr*, Val> saved;
    std::vector<llvm::Value*> savedLifetimes;
    std::vector<PendingVarWrite> savedVarWrites;
    explicit ActualScope(IRGen& ir)
        : g(ir), saved(std::move(ir.actuals_)), savedLifetimes(std::move(ir.pendingTempLifetimes_)),
          savedVarWrites(std::move(ir.pendingVarWrites_)) {
      ir.actuals_.clear();
      ir.pendingTempLifetimes_.clear();
      ir.pendingVarWrites_.clear();
    }
    ~ActualScope() {
      g.actuals_ = std::move(saved);
      g.pendingTempLifetimes_ = std::move(savedLifetimes);
      g.pendingVarWrites_ = std::move(savedVarWrites);
    }
  };
  // Evaluate a call actual once: reuse the value recorded for this call, or
  // evaluate and record it.
  Val materializeActual(HExpr* a);
  // Fit an integer value to the destination integer type: widen with a sign
  // extension, narrow with a truncation. A direct SExt/Trunc is invalid IR
  // when the widths do not line up — an i64 runtime result into an i128
  // wide-DECIMAL slot, or an i128 value into an i64 slot.
  llvm::Value* fitTo(llvm::Value* v, llvm::Type* dst, const char* name);
  std::vector<PendingVarWrite> pendingVarWrites_;
  void flushVarWrites();
  // ADR-246: the stack buffers that live only until the call returns — the
  // argument dummies, the character-expression buffer and the NUL-terminated
  // copy. Each is an entry-block alloca, so without a lifetime marker every
  // one of them owns a stack slot for the whole procedure; with one, LLVM's
  // stack colouring can give them the same slot.
  std::vector<llvm::Value*> pendingTempLifetimes_;
  // Mark the buffer live from here: the marker goes in the block that uses
  // the buffer, not in the entry block, or a loop would end the lifetime
  // before the next iteration's use.
  void markTempLifetime(llvm::Value* buf);
  // End the marked lifetimes (the buffers are dead after this point).
  void endTempLifetimes();
  // Marshal one argument for a by-value C entry (rules (34),(38)): FIXED and
  // FLOAT scalars convert to the parameter type and ride as values, POINTERs
  // ride as the pointer itself; anything else keeps the argAddr form. A
  // POINTER parameter given a non-pointer is diagnosed (sema pins the common
  // case; this is the backstop).
  llvm::Value* marshalArg(HExpr* a, const Type& pty, SourceLoc loc);
  // VARYINGZ argument for a by-value C entry (ADR-168): materialise the
  // actual's current value into a fresh NUL-terminated buffer and return its
  // address, so the C callee sees a `char *` with no explicit length.
  llvm::Value* cstrArg(HExpr* a, const Type& pty, SourceLoc loc);
  // Append the callee's static-link arguments (its enclosing automatic
  // variables, rule 8). Shared by emitCall and emitExpr.
  void appendStaticLinks(Proc* callee, std::vector<llvm::Value*>& args);
  // True when a parameter is a `*`-adjustable-extent array (rule (13)) or an
  // adjustable-length `CHAR(*)` (rule (18)); such a parameter carries a hidden
  // i64 extent/length argument from the caller.
  bool isAdjustable(Symbol* s) {
    if (s->ty.isChar() && s->ty.starLen)
      return true;
    if (!s->ty.isArray() || s->ty.dims.empty())
      return false;
    // A `*`-extent parameter is adjustable if ANY axis is `*`.
    // Each such axis gets one hidden extent argument; axes with runtime
    // bounds supplied by an expression are evaluated at entry instead.
    for (const auto& d : s->ty.dims) {
      if (d.adj)
        return true;
    }
    return false;
  }
  // True when a parameter is an adjustable-length `CHAR(*)` (rule (18)); its
  // hidden argument is a character length, not an array extent.
  static bool isStarLen(const Type& t) { return t.isChar() && t.starLen; }
  // P6.1: true for a small internal, non-recursive, single-entry procedure
  // whose parameters are all plain scalars or fixed-size arrays — safe to
  // mark AlwaysInline so hot call sites pay no frame setup at -O2.
  bool inlineInternal(const HProc* p) const;
  // P6.1b (ADR-215): read-only scalar parameters of eligible internal
  // procedures ride by value. Decided once per program before declareProc;
  // consulted by declareProc, emitPlainProc, and every call site.
  void computeWholeProgramFacts(const HProgram& prog);
  bool isByValueParam(Symbol* s) const {
    if (s && s->paramByVal)
      return true;
    auto it = byValParam_.find(s);
    return it != byValParam_.end() && it->second;
  }
  // P6.1b (ADR-215) eligibility walk: any VarRef to s, address taken for s
  // in e, and stores/address escapes for s in st (all true = keep by-ref).
  bool exprMentions(HExpr* e, Symbol* s) const;
  bool exprTakesAddr(HExpr* e, Symbol* s) const;
  bool stmtTakesAddr(HStmt* st, Symbol* s) const;
  // Number of `*`-adjustable-extent parameters in `params` (each contributes a
  // hidden i64 extent argument after the by-reference pointers).
  size_t nAdjustable(const std::vector<Symbol*>& params) {
    size_t n = 0;
    for (Symbol* s : params)
      if (isAdjustable(s))
        ++n;
    return n;
  }
  // Element count of a call argument passed to a `*`-extent parameter: constant
  // for a fixed array, the recorded live bound for a dynamic-bound array.
  // axis: which axis extent to compute (0-based).
  llvm::Value* argExtent(HExpr* a, size_t axis);
  // Buffer capacity of a call argument passed to an adjustable-length `CHAR(*)`
  // parameter (rule (18)): a fixed char variable's declared length, a forwarded
  // `CHAR(*)` parameter's live length, or the emitted value's length.
  llvm::Value* argLen(HExpr* a, bool ptyVarying);
  // Live capacity of an adjustable-length `CHAR(*)` value (rule (18)): the
  // hidden length for a parameter, the current generation size for a
  // CONTROLLED variable (rule (15)). Returns nullptr when the type is not an
  // adjustable character (fixed/VARYING keep their static lengths).
  llvm::Value* adjustLen(Symbol* sym, const Type& ty);
  // Effective generation-stack key of a CONTROLLED variable (rules (15),(87)):
  // the key bound at entry for a controlled `CHAR(*)` dummy (an alias of the
  // actual's stack), else the symbol's own deterministic slot.
  llvm::Value* ctlKeyOf(Symbol* sym);
  // Hidden i64 for a controlled `CHAR(*)` dummy (rules (15),(18)): the
  // actual's generation-stack key, or -1 when the actual is not controlled
  // (the dummy then gets a stack of its own).
  llvm::Value* ctlKeyArg(HExpr* a);
  // The hidden i64 one adjustable parameter receives at a call site (rules
  // (13),(15),(18)): the actual's slot key for a CONTROLLED `CHAR(*)` dummy,
  // zero for an omitted `*`/trailing OPTIONAL, else the actual's array extent
  // or character buffer length. `a` is null for an omitted argument.
  // axis: which axis extent to compute (0-based), or SIZE_MAX for CHAR(*) length.
  llvm::Value* hiddenAdjustArg(HExpr* a, const Type& ty, bool ctl, size_t axis);

  Val emitExpr(HExpr* e);
  // Conditions evaluate scalar BIT conjunctions and disjunctions by branch so
  // an operand is evaluated only when the left operand does not decide the result.
  llvm::Value* emitCondition(HExpr* e);
  // Number of elements across all axes: the product of (ub - lb + 1) (rule (12)).
  long long arrayExtent(const Type& arr);
  // Address of one array element A(i,j,...) (rule 126), after a runtime bounds
  // check on each axis. `arr` is the array type (bounds + element), `base` the
  // address of the array storage; `idxs` holds one index per axis. For a
  // dynamic (runtime-extent) array, `dynUb` supplies the runtime upper bound of
  // the (single, 1-D) dynamic axis, `dynLb` the runtime lower bound, and `base`
  // is a bare element pointer. When `owner` is a local fixed array with a
  // constant nonzero lower bound, `base` is its unbiased address and the
  // cached biased base (ADR-418) replaces the per-access `idx - lb` subtract.
  llvm::Value* arrayElementAddr(const Type& arr, llvm::Value* base, const std::vector<HExprP>& idxs,
                                SourceLoc, const std::vector<llvm::Value*>& dynUbs = {},
                                const std::vector<llvm::Value*>& dynLbs = {},
                                Symbol* owner = nullptr);
  // Address of a qualified member S.A.B (rule 124): a GEP off the structure
  // base through the recorded LLVM field indices (relative to each nested
  // struct), loading the leaf member's scalar value.
  llvm::Value* memberAddr(Symbol* base, const std::vector<unsigned>& path, SourceLoc loc);
  // GEP to a struct member at field index `f` in struct type `cur`. For a UNION
  // (ADR-202), all members share offset 0 — returns `addr` unchanged. For regular
  // structs, emits CreateStructGEP to the sequential field offset.
  llvm::Value* structMemberGEP(const Type& cur, llvm::Value* addr, unsigned f, const char* name);
  // Map a logical member index `f` of struct type `cur` to its LLVM field
  // index, accounting for padding inserted before ALIGNED(n) members.
  unsigned structFieldIndex(const Type& cur, unsigned f);
  // Address of a member of one structure element of an array of structures
  // (rule 124): like memberAddr, but GEPs from a caller-supplied element address
  // through the recorded field indices against the element structure type.
  llvm::Value* elementMemberAddr(Symbol* base, const std::vector<unsigned>& path,
                                 llvm::Value* elemAddr);
  // Address of a member of a locator-qualified reference P->X.FIELD (rule 124):
  // like memberAddr, but GEPs from a caller-supplied base address (the loaded
  // pointer value) through the field indices against the based structure type.
  llvm::Value* locatorMemberAddr(Symbol* base, const std::vector<unsigned>& path,
                                 llvm::Value* baseAddr);
  // The resolved type of a qualified member S.A.B (rule 124): walk the recorded
  // field indices to recover the leaf member's type (an array member's array
  // type), mirroring memberAddr without emitting GEPs.
  const Type& memberType(Symbol* base, const std::vector<unsigned>& path);
  // Buffer pointer and live bounds of a dynamic-array structure member (rule
  // 13): load the runtime-sized buffer pointer held in the struct field, and
  // return the bounds recorded at entry. Caller passes a dynamic-array member
  // path; the returned base is a bare element pointer.
  llvm::Value* dynamicMemberBase(Symbol* base, const std::vector<unsigned>& path, SourceLoc loc,
                                 llvm::Value*& ub, llvm::Value*& lb);
  // BY NAME assignment (rule 86): copy each same-named member of `dst` from
  // `src` at their struct bases, recursing into minor structures; names absent
  // from either side are skipped. The symbol/root-path pairs address dynamic
  // member buffers (rule (13), ADR-093); empty when the base is not a plain
  // variable (then dynamic members are diagnosed, never pointer-copied).
  void emitByNameCopy(llvm::Value* dstBase, llvm::Value* srcBase, const Type& dst, const Type& src,
                      SourceLoc loc, Symbol* dstSym, const std::vector<unsigned>& dstPrefix,
                      Symbol* srcSym, const std::vector<unsigned>& srcPrefix);
  // Store a structure's INITIAL element list (rule (26)) into its storage,
  // walking members in declaration order and storing each value to the matching
  // scalar leaf (recursing into nested structures and array members). `idx` is
  // the position in `vals` and advances as leaves are consumed.
  void emitStructInitValues(llvm::Value* base, const Type& ty, const std::vector<Expr*>& vals,
                            size_t& idx, SourceLoc loc);
  // Emit a built-in function call (SUBSTR, INDEX, ABS, …). Returns true if
  // `e` was a recognised built-in; false otherwise, so emitExpr can fall
  // through to the general function-call path.
  bool emitBuiltin(HExpr* e, Val& out);
  // Math transcendental helpers (W4b): emit LLVM intrinsic in llvm mode or
  // pli_* call in runtime mode, gated by useRuntimeCall.
  llvm::Value* emitUnaryMath(const std::string& plifn, const std::string& intrinsic, llvm::Value* x,
                             const llvm::Twine& name);
  llvm::Value* emitBinaryMath(const std::string& plifn, const std::string& intrinsic,
                              llvm::Value* x, llvm::Value* y, const llvm::Twine& name);
  Val loadSym(Symbol* sym, const Type& ty);
  void storeTo(Symbol* sym, const Val& v, SourceLoc loc);
  // `packed` marks a destination inside an UNALIGNED structure: the store then
  // uses align 1 rather than the value type's natural alignment (ADR-169).
  // `aliasSym` (P2) stamps !alias.scope/!noalias when the address is exactly
  // that symbol's own AUTOMATIC alloca; null leaves the store unannotated.
  void storeScalarTo(llvm::Value* addr, const Type& ty, const Val& v, bool packed = false,
                     Symbol* aliasSym = nullptr);
  // Copy a character value into a buffer (rules (34),(37),(86)): blank-pad or
  // truncate to the destination length, setting the live length for VARYING.
  // `packed` as for storeScalarTo (the VARYING length word is the aligned part).
  void storeCharTo(llvm::Value* addr, const Type& dst, const Val& v, SourceLoc loc,
                   bool packed = false);
  // An LLVM scalar constant for an INITIAL element value (rule 26), or null for
  // types without a constant form (e.g. STRUCT).
  llvm::Constant* scalarInitConstant(const Type& ty, const Expr* ini);
  // A materialised scalar value for an INITIAL element (rule 26), for storing
  // into an AUTOMATIC array element.
  Val initValue(const Type& ty, const Expr* e);
  // Load / store one array element (rule 126), with the SUBSCRIPTRANGE check.
  // A locator-qualified subscript P->X(i) (rules 124,126) addresses off the
  // locator value instead of the declared BASED pointer; null means the own
  // base. CONTROLLED dynamic arrays never carry a locator (rule 124 rejects
  // non-BASED targets in sema).
  Val loadArrayElement(Symbol* sym, const std::vector<HExprP>& idxs, SourceLoc loc,
                       HExpr* locPtr = nullptr);
  void storeArrayElement(Symbol* sym, const std::vector<HExprP>& idxs, const Val& src,
                         SourceLoc loc, HExpr* locPtr = nullptr);
  // A CONTROLLED dynamic numeric array (rules (13),(89)): a scalar
  // `DCL FDS FIXED CONTROLLED` or a 1-D `(*)` array whose extent is the top
  // generation size. True for the scalar form and for a dynamic array form.
  static bool isCtlDynArray(Symbol* sym);
  // Live upper bound of a CONTROLLED dynamic array (rule (126)): lb is 1, ub
  // is `pli_ctl_len(key) / elemSize` so LIFO generations report their own size.
  llvm::Value* ctlDynBound(Symbol* sym);
  // Live lower bound: the DECLARE lb for a fixed 1-D array, else 1.
  static long long ctlDynLb(Symbol* sym);
  // Address of one CONTROLLED dynamic array element (rule 126) with the
  // SUBSCRIPTRANGE check against the live bound.
  llvm::Value* ctlDynElementAddr(Symbol* sym, const std::vector<HExprP>& idxs, SourceLoc loc);
  // An N-D CONTROLLED numeric array (rules (13),(89), IBM asterisk notation):
  // rank >= 2 with numeric/BIT elements. Every generation carries per-axis
  // live extents (pli_ctl_rank/pli_ctl_extent); lower bounds are static (the
  // DECLARE lb, else 1). True for fixed N-D and `(*)`/mixed N-D forms alike,
  // so bare and overriding ALLOCATEs share one live-bounds path.
  static bool isCtlNDynArray(Symbol* sym);
  // Static lower bound of one N-D axis: the DECLARE lb for a fixed axis,
  // else 1 for a `(*)` axis.
  static long long ctlNDLb(Symbol* sym, size_t axis);
  // Live extent of one N-D axis (rule (126)): pli_ctl_extent(key, axis).
  llvm::Value* ctlNDExtent(Symbol* sym, size_t axis);
  // Address of one N-D CONTROLLED element (rule 126): per-axis live
  // SUBSCRIPTRANGE checks, then a row-major GEP off the top generation base.
  llvm::Value* ctlNDElementAddr(Symbol* sym, const std::vector<HExprP>& idxs, SourceLoc loc);
  // Push the DECLARE extents of a fixed N-D CONTROLLED array as the new top
  // generation's live extents (bare ALLOCATE and implicit allocation).
  void emitCtlNDDescDims(Symbol* sym);
  // Copy a slice (rule 126) between two array views; either side may be a
  // cross-section A(i, *, ...), a whole array being the all-'*' case. Walks the
  // reduced rank's linear index and maps each star-axis coordinate to both
  // views; a scalar value broadcasts over the target slice.
  void emitCrossSectionAssign(HExpr* target, HExpr* value, SourceLoc loc);
  // Address of a DEFINED scalar element overlay (rule 24): the base element at
  // the constant subscripts, computed once (sema bounds-checked them).
  llvm::Value* definedConstAddr(Symbol* sym);
  // Address of a subscripted iSUB-DEFINED array element Y(k) (rules 134,126):
  // the base X element at the fixed subscripts with the iSUB slot set to k.
  llvm::Value* definedSubElementAddr(Symbol* y, const std::vector<HExprP>& idxs, SourceLoc);

  Val convert(const Val& v, const Type& dst, SourceLoc loc);
  // Numeric value -> PICTURE variable (ADR-290): format through the declared
  // picture into a CHARACTER(width) temp using the same formatter as P output.
  Val convertToPicture(const Val& v, const Type& dst, SourceLoc loc);
  llvm::Value* toI1(const Val& v, SourceLoc loc);
  llvm::Value* toI64(const Val& v, SourceLoc loc = SourceLoc{});
  // Packed BIT(n) layout (rule (18), QR2.2): big-endian bytes, the first
  // character in the top bit of byte 0, unused low bits of the last byte
  // zero. Bytes of a BIT(1); [ceil(n/8) x i8] above.
  static int bitBytes(int nbits) { return (nbits + 7) / 8; }
  // Pack a [B x i8] aggregate (nbits <= 64) big-endian into an i64; anything
  // wider is diagnosed, never silently truncated.
  llvm::Value* packBitValue(llvm::Value* agg, int nbits, SourceLoc loc);
  // Pack a [B x i8] aggregate (64 < nbits <= 128) big-endian into an i128.
  llvm::Value* packBitValueWide(llvm::Value* agg, int nbits, SourceLoc loc);
  // Unpack an integer's low nbits big-endian into a [B x i8] aggregate.
  llvm::Value* unpackBitValue(llvm::Value* intval, int nbits, SourceLoc loc);
  // Unpack an i128's low nbits big-endian into a [B x i8] aggregate.
  llvm::Value* unpackBitValueWide(llvm::Value* intval, int nbits, SourceLoc loc);
  // Pack a bit-string literal (characters '0'/'1') into bytes, padding and
  // truncating on the right to nbits.
  static std::vector<unsigned char> packBitLiteral(const std::string& sval, int nbits);
  // Bytes for an INITIAL value: a bit literal packs directly, anything else
  // contributes its integer value low-bits-first big-endian (zero when absent).
  static std::vector<unsigned char> packBitInit(const Expr* ini, int nbits);
  Val charTemp(int len);                          // alloca [len x i8]
  Val charOf(HExpr* e);                           // materialise a character value
  Val convertToChar(const Val& v, SourceLoc loc); // numeric -> CHAR for IDENT
  // Hidden result buffer for a character function (rules (34),(37)): a
  // `CHAR(*) VARYING` result (rule (18)) gets a caller-sized max
  // (kStarRetMax) so the callee never writes past the buffer; other results
  // use their static descriptor size.
  static constexpr long long kStarRetMax = 32767;
  llvm::Type* sretBufTy(const Type& rty);
  llvm::Value* sretAlloc(const Type& rty, const char* name = "sret");
  // FIXED BINARY checked +,-,* (QR1.2): overflow traps to the SIZE path
  // (hard ERROR when no SIZE handler is established, QR1.4).
  llvm::Value* checkedArith(Tok op, llvm::Value* a, llvm::Value* b, bool dec = false);
  llvm::Value* checkedMul(llvm::Value* a, llvm::Value* b);
  llvm::Value* checkedAdd(llvm::Value* a, llvm::Value* b);
  // FIXED DECIMAL precision trap (QR1.2): an i64 magnitude at or beyond
  // `limit` (10^prec digits, or a binary width) traps to the SIZE path.
  void magTrap(llvm::Value* v, long long limit);
  // Wide FIXED DECIMAL precision trap: same SIZE path as magTrap, but the
  // 10^prec limit is built at the value's width (ADR-289).
  void wideMagTrap(llvm::Value* v, int prec);
  // FIXED BINARY declared-precision trap (QR1.2, rule (86), ADR-282): a value
  // outside [-2^p, 2^p-1] traps to the SIZE path, and a resuming handler
  // receives the value wrapped inside the declared precision. `v` may be
  // wider than the destination slot (the check runs before a narrowing).
  llvm::Value* fixedBinPrecTrap(llvm::Value* v, int prec);
  // FLOAT -> FIXED range trap (QR1.2): FPToSI outside the destination range
  // is UB, so the float is checked first (ordered compares, so NaN traps).
  // `loIncl` selects the closed lower bound (exact INT_MIN stays storable).
  void floatRangeTrap(llvm::Value* f, double lo, bool loIncl, double hi);
  // SIZE dispatch (QR1.4, rules (91)-(94)): emit the body of an overflow
  // trap block. With no ON SIZE in the module this is the unconditional
  // hard-ERROR call; otherwise check the SIZE stack — empty resumes the
  // abort path, established runs the top handler then branches to okBB.
  // Resumes with the wrapped value; ONCODE stays ERROR-only in this stage.
  void emitSizeTrap(llvm::BasicBlock* okBB);
  // Computational-condition trap (rules (91)-(94)): the shared shape behind
  // emitSizeTrap. Without an ON unit for `key` in the module emit the
  // A condition trap: with no handler, call the unconditional `abortFn`;
  // otherwise consult the stack — empty takes the abort path, established
  // runs the matching handler then branches to okBB, where the caller
  // resumes with its own recovery value. With notifyOnly the no-handler
  // path calls `abortFn` as the implicit action (it returns) and resumes at
  // okBB instead of aborting (STRINGRANGE).
  void emitCondTrap(int key, const std::string& abortFn, llvm::BasicBlock* okBB,
                    bool notifyOnly = false);
  // STRINGRANGE check (rules (60)-(63),(94)): with the condition enabled in
  // the current scope, an invalid SUBSTR argument triple raises before the
  // clamped extraction runs.
  void emitStringrangeCheck(const Val& start, const Val& len, llvm::Value* srcLen);
  // WS-F1 (ADR-249): the ON dispatch — the stack scan, the handler calls and
  // the abort — lives in a cold function of its own, so the hot function
  // carries only the branch and the call. One function per condition key:
  // the handlers of a key are known before any procedure body is emitted
  // (declareOnHandlers), so the dispatch can be shared by every trap site
  // of that key.
  llvm::Function* onTrapDispatch(int key, const std::string& abortFn, bool notifyOnly = false);
  std::map<int, llvm::Function*> trapDispatch_;
  // Clamp an index into [lb, ub] (SUBSCRIPTRANGE resume value, rule 94).
  llvm::Value* clampIndex(llvm::Value* i, llvm::Value* lb, llvm::Value* ub);
  // ZERODIVIDE value trap (rule 94): branch before the division so the
  // hot path has no safe-divisor select or resume select. beginZerodivide
  // emits the cold/zero branch and returns the compute + join blocks; the
  // caller emits the division in the compute block; endZerodivide emits
  // the trap dispatch and a phi that resumes with `zero` on the faulting
  // path and `computed` on the clean path.
  struct ZdivCheck {
    llvm::BasicBlock* trapBB = nullptr;
    llvm::BasicBlock* computeBB = nullptr;
    llvm::BasicBlock* okBB = nullptr;
    llvm::Value* zero = nullptr;
    int key = 0;
    bool active() const { return computeBB != nullptr; }
  };
  ZdivCheck beginZerodivide(llvm::Value* isZero, llvm::Value* zero, int key);
  llvm::Value* endZerodivide(ZdivCheck z, llvm::Value* computed);
  // Constant-zero divisor fast path (rule 94): emit the trap directly and
  // return `zero`, no phi or dead compute block.
  llvm::Value* zerodivideResume(llvm::Value* isZero, llvm::Value* computed, llvm::Value* zero);
  int ovSeq_ = 0; // disambiguates overflow trap blocks within a function

  // Runtime callee lookup: get-or-create the declaration for a pli_* symbol.
  // The signature is taken from runtime/pli_rt_abi.def (the single source of
  // truth for the runtime ABI), not re-specified by the caller.
  llvm::Function* runtimeFn(const std::string& name);
  // Wide (>18 digit) FIXED DECIMAL output (ADR-191): pass the i128 value as
  // explicit (lo, hi) i64 halves plus the scale (see pli_rt_abi.def).
  void emitWideDecOut(const char* fn, llvm::Value* wideReg, long long scale);
  // Resolve the effective lowering mode for one operation, honouring a
  // per-operation override first and then the global mode. Returns true when
  // the operation should use its pli_* runtime call; false when a direct
  // LLVM lowering is implemented for the requested mode. Forced modes that
  // have no implementation fall back to runtime and report the fallback
  // under -v (design-docs/mlir-runtime-migration-plan.md §5.2, §6.5).
  // Resolve the effective lowering mode for one operation, honouring a
  // per-operation override first and then the global mode. Returns true when
  // the operation should use its pli_* runtime call; false when a direct
  // LLVM lowering is implemented for the requested mode. Forced modes that
  // have no implementation fall back to runtime and report the fallback
  // under -v (design-docs/mlir-runtime-migration-plan.md §5.2, §6.5).
  bool useRuntimeCall(const std::string& op, const pli::CallSite& site = {});
  // The lowering policy for `op` without recording the decision: used where
  // the caller has already asked for it (ADR-260).
  bool runtimePath(const std::string& op);
  // The lowering decision for one call site (ADR-254): the path and the
  // reason. The decision layer owns the policy (constraint C2); the
  // --experimental-lowering override wins over it (constraint C3).
  pli::InlineDecision inlineDecision(const std::string& op, const pli::CallSite& site);
  // True when a direct LLVM lowering exists for `op` (populated in P1+).
  bool hasLLVMLowering(const std::string& op);
  // Dispatch wrappers for the P0/P1 pilot operations. Each checks the
  // active lowering mode and either emits a pli_* runtime call or a direct
  // LLVM lowering (P1+). call sites always go through these so the policy
  // table and per-op overrides are honoured uniformly.
  void emitAssignChar(llvm::Value* dst, llvm::Value* dstLen, llvm::Value* src, llvm::Value* srcLen);
  llvm::Value* emitIndex(llvm::Value* a, llvm::Value* aLen, llvm::Value* b, llvm::Value* bLen,
                         const pli::CallSite& site);
  // Dispatch wrappers for W1 string operations (P3). Each checks the active
  // lowering mode and either emits a pli_* runtime call or a direct LLVM
  // lowering.
  llvm::Value* emitAssignVarying(llvm::Value* dst, llvm::Value* cap, llvm::Value* src,
                                 llvm::Value* srcLen);
  void emitHigh(llvm::Value* dst, llvm::Value* n);
  void emitLow(llvm::Value* dst, llvm::Value* n);
  void emitUppercase(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen);
  void emitLowercase(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen);
  void emitReverse(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen);
  void emitCenter(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen,
                  llvm::Value* w);
  llvm::Value* emitCmpChar(llvm::Value* a, llvm::Value* aLen, llvm::Value* b, llvm::Value* bLen);
  // Dispatch wrappers for W2 search/scan operations (P3). Each checks the
  // active lowering mode and either emits a pli_* runtime call or a direct
  // LLVM lowering.
  llvm::Value* emitVerify(llvm::Value* s, llvm::Value* sLen, llvm::Value* t, llvm::Value* tLen);
  llvm::Value* emitVerifyFrom(llvm::Value* s, llvm::Value* sLen, llvm::Value* t, llvm::Value* tLen,
                              llvm::Value* start);
  llvm::Value* emitSearch(llvm::Value* s, llvm::Value* sLen, llvm::Value* t, llvm::Value* tLen,
                          llvm::Value* start);
  llvm::Value* emitTally(llvm::Value* x, llvm::Value* xLen, llvm::Value* y, llvm::Value* yLen);
  // Dispatch wrappers for W3 clipping/padding operations (P3).
  void emitSubstr(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen,
                  llvm::Value* start, llvm::Value* len);
  void emitSubstrAssign(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* start, llvm::Value* len,
                        llvm::Value* src, llvm::Value* srcLen);
  void emitSubstrAssignVarying(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* lenptr,
                               llvm::Value* start, llvm::Value* len, llvm::Value* src,
                               llvm::Value* srcLen);
  void emitRepeat(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen,
                  llvm::Value* n);
  void emitTranslate(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* s, llvm::Value* sLen,
                     llvm::Value* out, llvm::Value* outLen, llvm::Value* in, llvm::Value* inLen);
  void emitTrim(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* s, llvm::Value* sLen,
                llvm::Value* pad, llvm::Value* padLen);
  // Direct LLVM lowering for SUBSTR (P3): extract + blank-pad.
  void emitSubstrLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen,
                      llvm::Value* start, llvm::Value* len);
  // Direct LLVM lowering for substr_assign (P3): overwrite + blank-pad.
  void emitSubstrAssignLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* start,
                            llvm::Value* len, llvm::Value* src, llvm::Value* srcLen);
  // Direct LLVM lowering for substr_assign_varying (P3): +grow VARYING length.
  void emitSubstrAssignVaryingLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* lenptr,
                                   llvm::Value* start, llvm::Value* len, llvm::Value* src,
                                   llvm::Value* srcLen);
  // Direct LLVM lowering for assign_char (P1+): memmove + blank-pad tail.
  void emitAssignCharLLVM(llvm::Value* dst, llvm::Value* dstLen, llvm::Value* src,
                          llvm::Value* srcLen);
  // Direct LLVM lowering for INDEX (P1+): bytewise search loop.
  llvm::Value* emitIndexLLVM(llvm::Value* a, llvm::Value* aLen, llvm::Value* b, llvm::Value* bLen);
  // P7.2: SIMD-accelerated INDEX for constant needles on ARM64 NEON.
  llvm::Value* emitIndexConstantNEON(llvm::Value* a, llvm::Value* aLen, llvm::Value* b,
                                     llvm::Value* bLen, llvm::StringRef needleStr);
  // SSE2-accelerated INDEX for constant needles on x86-64.
  llvm::Value* emitIndexConstantSSE2(llvm::Value* a, llvm::Value* aLen, llvm::Value* b,
                                     llvm::Value* bLen, unsigned char first, uint64_t needleLen);
  // Direct LLVM lowering for assign_varying (P3): memmove + blank-pad + return n.
  llvm::Value* emitAssignVaryingLLVM(llvm::Value* dst, llvm::Value* cap, llvm::Value* src,
                                     llvm::Value* srcLen);
  // Direct LLVM lowering for HIGH (P3): memset with 0xFF.
  void emitHighLLVM(llvm::Value* dst, llvm::Value* n);
  // Direct LLVM lowering for LOW (P3): memset with 0x00.
  void emitLowLLVM(llvm::Value* dst, llvm::Value* n);
  // Direct LLVM lowering for UPPERCASE (P3): byte-fold a-z → A-Z loop + pad.
  void emitUppercaseLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src,
                         llvm::Value* srcLen);
  // Direct LLVM lowering for LOWERCASE (P3): byte-fold A-Z → a-z loop + pad.
  void emitLowercaseLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src,
                         llvm::Value* srcLen);
  // Direct LLVM lowering for REVERSE (P3): reverse-copy loop + pad.
  void emitReverseLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src,
                       llvm::Value* srcLen);
  // Direct LLVM lowering for CENTER (P3): center in field width + pad.
  void emitCenterLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen,
                      llvm::Value* w);
  // Direct LLVM lowering for cmp_char (P3): blank-extended byte comparison.
  llvm::Value* emitCmpCharLLVM(llvm::Value* a, llvm::Value* aLen, llvm::Value* b,
                               llvm::Value* bLen);
  // Direct LLVM lowering for VERIFY (P3): bytewise scan for first char
  // absent from the delimiter set, 1-based result.
  llvm::Value* emitVerifyLLVM(llvm::Value* s, llvm::Value* sLen, llvm::Value* t, llvm::Value* tLen);
  // VERIFY with a constant alphabet (ADR-241): a 256-entry membership table
  // replaces the inner scan, so each character costs one lookup instead of a
  // scan of the whole alphabet (MULTICS compile_exp.pl1:1348-1380).
  llvm::Value* emitVerifyTable(llvm::Value* s, llvm::Value* sLen, llvm::Value* table);
  // VERIFY(s,t,from) with a constant alphabet: as above, starting at
  // position `start` (1-based, clamped to 1).
  llvm::Value* emitVerifyFromTable(llvm::Value* s, llvm::Value* sLen, llvm::Value* table,
                                   llvm::Value* start);
  // SEARCH with a constant alphabet: the first char present in the set,
  // 1-based, starting at `start` (clamped to 1).
  llvm::Value* emitSearchTable(llvm::Value* s, llvm::Value* sLen, llvm::Value* table,
                               llvm::Value* start);
  // The 256-entry membership table for a constant character alphabet; one
  // global per distinct alphabet, reused across call sites.
  llvm::GlobalVariable* searchTable(const std::string& alphabet);
  // TRANSLATE with constant `out`/`in` strings (ADR-273): a 256-entry
  // translation table turns the inner scan of `in` into one lookup per
  // character (MULTICS compile_exp.pl1:1392-1440).
  void emitTranslateTable(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* s, llvm::Value* sLen,
                          llvm::Value* table);
  // The 256-entry translation table for a constant (out, in) pair; one global
  // per distinct pair, reused across call sites.
  llvm::GlobalVariable* translateTable(const std::string& out, const std::string& in);
  // Direct LLVM lowering for VERIFY(s,t,from) (P3): same as verify but
  // starting at position `start` (1-based, clamped to 1).
  llvm::Value* emitVerifyFromLLVM(llvm::Value* s, llvm::Value* sLen, llvm::Value* t,
                                  llvm::Value* tLen, llvm::Value* start);
  // Direct LLVM lowering for SEARCH (P3): first char present in the set,
  // 1-based, starting at `start` (clamped to 1).
  llvm::Value* emitSearchLLVM(llvm::Value* s, llvm::Value* sLen, llvm::Value* t, llvm::Value* tLen,
                              llvm::Value* start);
  // Direct LLVM lowering for TALLY (P3): non-overlapping count of y in x.
  llvm::Value* emitTallyLLVM(llvm::Value* x, llvm::Value* xLen, llvm::Value* y, llvm::Value* yLen);
  // Direct LLVM lowering for REPEAT (P3): copy src n times + blank-pad.
  void emitRepeatLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* src, llvm::Value* srcLen,
                      llvm::Value* n);
  // Direct LLVM lowering for TRANSLATE (P3): map in→out table, passthrough unmatched.
  void emitTranslateLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* s, llvm::Value* sLen,
                         llvm::Value* out, llvm::Value* outLen, llvm::Value* in,
                         llvm::Value* inLen);
  // Direct LLVM lowering for TRIM (P3): strip leading/trailing pad chars, blank-pad.
  void emitTrimLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* s, llvm::Value* sLen,
                    llvm::Value* pad, llvm::Value* padLen);
  // Direct LLVM lowering for FIXED(float) (W4): fptosi.sat.i64 matches the
  // runtime pli_fixed_of_float clamping + truncation-toward-zero semantics.
  llvm::Value* emitFixedOfFloatLLVM(llvm::Value* x);
  // Direct LLVM lowering for character text: parse a decimal point, returning
  // signed significant digits and *frac.
  llvm::Value* emitFixedCharPartsLLVM(llvm::Value* s, llvm::Value* slen, llvm::Value* okSlot,
                                      llvm::Value* fracSlot);
  // Shared character parse: digits and fraction count, with the CONVERSION
  // trap on unparseable text (rule 94). Returns signed i256 digits.
  llvm::Value* emitCharParts(llvm::Value* s, llvm::Value* slen, llvm::Value* fracSlot);
  // Character text → a fixed target, including decimal scale conversion.
  Val emitFixedFromChar(llvm::Value* s, llvm::Value* slen, const Type& dst);
  // Character text → FLOAT: signed digits divided by 10^frac in double.
  Val emitFloatFromChar(llvm::Value* s, llvm::Value* slen, const Type& dst);
  // Direct LLVM lowering for CHAR(fixed) (W4): integer → decimal string,
  // blank-padded to dstcap. Mirrors rt_stream.c pli_char_of_fixed.
  void emitCharOfFixedLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* v);
  // Dispatch wrapper: uses runtime call or direct LLVM lowering for CHAR(fixed).
  void emitCharOfFixed(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* v);
  // Direct LLVM lowering for CHAR(float) (W4): float → %.6g string via sprintf,
  // blank-padded to dstcap. Eliminates the opaque pli_char_of_float call.
  void emitCharOfFloatLLVM(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* x);
  // Dispatch wrapper: uses runtime call or direct LLVM lowering for CHAR(float).
  void emitCharOfFloat(llvm::Value* dst, llvm::Value* dstcap, llvm::Value* x);
  // Get-or-create an LLVM intrinsic with an explicit signature (used only for
  // non-ABI LLVM builtins such as llvm.pow.f64 / llvm.fabs.f64).
  llvm::Function* intrinsicFn(const std::string& name, llvm::Type* ret,
                              std::vector<llvm::Type*> args);
  // Resolve a call target's LLVM function; for an external C entry (rule 38),
  // get-or-create its external declaration (no PL/I body).
  llvm::Function* calleeFn(Symbol* sym);
  // LLVM function type of a call through an entry variable/parameter (IBM
  // ENTRY VARIABLE extension, ADR-171), built from its declared descriptor.
  // No static-link arguments: a captured procedure is diagnosed at assignment.
  llvm::FunctionType* entryFnType(Symbol* sym);
  // An indirect call through an entry variable (ADR-171): load the stored
  // function pointer and call it with the declared signature. Shared by the
  // CALL statement (result discarded) and a function reference; `sretPtr`
  // receives the hidden result buffer when the entry returns a structure or
  // character (diagnosed in sema in this slice).
  llvm::CallInst* emitEntryCall(Symbol* sym, std::vector<HExprP>& args, SourceLoc loc,
                                llvm::Value** sretPtr);
  // Descriptor-based overload for indirect CALL through a member or subscripted
  // entry value (IBM 8931/8978): signature comes from the entry Type, callee fp.
  llvm::FunctionType* entryFnType(const std::vector<Type>& params, bool isFunc,
                                  const Type& retTy, bool entryByVal);
  llvm::CallInst* emitEntryCall(const std::vector<Type>& params, bool isFunc,
                                const Type& retTy, bool entryByVal,
                                llvm::Value* fp, std::vector<HExprP>& args,
                                SourceLoc loc, llvm::Value** sretPtr);
  // Implicit ALLOCATE for CONTROLLED variables (IBM Enterprise PL/I): push a
  // generation sized to the compile-time descriptor if none exists yet. Skips
  // CHAR(*) entirely — those require an explicit ALLOCATE with a known size.
  void ensureCtlAlloc(Symbol* sym, SourceLoc loc = SourceLoc{});
  // Push a CONTROLLED generation sized from the DECLARE runtime bounds (rules
  // (13),(89)): a non-`*` runtime upper bound `A(n)` is evaluated at the point
  // of allocation and recorded as the generation's live per-axis extent.
  void ctlAllocDeclared(Symbol* sym, SourceLoc loc);
  // True when a CONTROLLED array has a non-`*` runtime DECLARE upper bound
  // (sized per generation) rather than an ALLOCATE-supplied `*` axis.
  static bool ctlDeclaredRuntimeBound(Symbol* sym);
  // INITIAL on a CONTROLLED generation (rules (15),(26), SC26-3114): assign
  // the declared initial value into the just-allocated generation. Assumes
  // the generation exists (just pushed); no-INITIAL symbols are a no-op.
  void emitCtlInit(Symbol* sym, SourceLoc loc = SourceLoc{});
  // Package CONTROLLED generations (extension, ADR-109): program-lifetime
  // storage shared by member procedures. Ensure one generation exists (alloc
  // + INITIAL on first entry, reuse after) without ever popping per proc.
  void emitPackageCtlEnsure();
  // Implicit FREE for CONTROLLED variables at procedure exit: pop exactly one
  // generation for each symbol this proc implicitly allocated, leaving any
  // explicitly-ALLOCATEd generations above/below untouched.
  void emitCtlEpilogue();

  Diags& d_;
  Sema& sema_;
  std::string triple_;
  llvm::LLVMContext ctx_;
  llvm::Module mod_;
  llvm::IRBuilder<> b_;
  llvm::Function* curFn_ = nullptr; // the function we are currently filling
  std::vector<llvm::GlobalVariable*> strLits_;
  int n_ = 0;
  HProc* curProc_ = nullptr;
  Type curRetTy_; // result type of the segment currently being emitted: the primary
                  // entry's type for segment 0, an ENTRY's RETURNS type after it
  // Multi-entry procedures (rule (56), ADR-359): the shared impl always
  // returns void and writes the segment's result through this pointer. Each
  // thunk passes a buffer of its own entry's result type.
  bool multiEntry_ = false;
  llvm::Value* multiResult_ = nullptr;
  // The hidden result pointer of a structure- or character-valued function
  // (rules 127 and (34),(37)): the caller-supplied buffer that a RETURN
  // copies into before returning void.
  llvm::Value* structRetPtr_ = nullptr;
  llvm::BasicBlock* lookupLabelBlock(const std::string& name) {
    return labelBlocks_.count(name) ? labelBlocks_[name] : nullptr;
  }
  std::map<std::string, llvm::BasicBlock*> labelBlocks_; // label -> block (rule 77)
  // Rule (65) initial-label: each statement prefix that names an element of a
  // label array contributes an entry here; the element is initialized with the
  // statement's block address in the procedure's entry block.
  struct LabelElemInit {
    Symbol* sym = nullptr;
    std::vector<long long> subs;
    llvm::BasicBlock* bb = nullptr;
  };
  std::vector<LabelElemInit> labelElemInits_;
  // The block that a labelled statement starts (rule (64) or (65)), so emission
  // can begin it without looking names up.
  std::map<const HStmt*, llvm::BasicBlock*> stmtBlocks_;
  void emitLabelElemInits();
  // ON-unit scope on block termination (rule (91); Y33 "Activation and
  // Termination of Blocks"): a GO TO that leaves one or more BEGIN blocks
  // reverts the handlers those blocks established. Each BEGIN carries a unique
  // scope id; `onScopes_` is the emission-time chain of active blocks with the
  // handler depth saved at their entry, and `labelBeginChain_` records the
  // chain enclosing each label. `onExitDepth` returns the depth to restore at
  // a GO TO (the outermost exited block's entry depth), or null when no block
  // is left.
  struct OnScope {
    int id = 0;
    llvm::Value* entryDepth = nullptr;
  };
  std::vector<OnScope> onScopes_;
  std::map<std::string, std::vector<int>> labelBeginChain_;
  int nextOnScope_ = 0;
  llvm::Value* onExitDepth(const std::string& label);
  // B4: snapshot of each establishing procedure's label->block map, taken
  // before emitOnHandlers clears labelBlocks_ for handler emission. Keyed by
  // HProc so emitEscapeGotoBlock can look up the right procedure's labels
  // (curProc_ is the establishing procedure during escape-block emission).
  std::map<HProc*, std::map<std::string, llvm::BasicBlock*>> procLabelBlocks_;
  // B5: snapshot of each establishing procedure's loop label -> exit/continue
  // block map, taken before emitOnHandlers clears the working maps. Used by
  // LEAVE/ITERATE escape from an ON-unit handler back to the establishing
  // frame's iterative DO-group (rule 91, ADR-105).
  std::map<HProc*, std::map<std::string, llvm::BasicBlock*>> procLoopExitBlocks_;
  std::map<HProc*, std::map<std::string, llvm::BasicBlock*>> procLoopContBlocks_;
  // Working maps, cleared per procedure and populated during DO-loop emission.
  std::map<std::string, llvm::BasicBlock*> loopExitBlocks_;
  std::map<std::string, llvm::BasicBlock*> loopContBlocks_;
  // Enclosing iterative groups for LEAVE/ITERATE (extension, ADR-105):
  // labels with the break (end) and continue (re-entry) blocks, innermost last.
  struct LoopTargets {
    std::vector<std::string> labels;
    llvm::BasicBlock* breakBB = nullptr;
    llvm::BasicBlock* contBB = nullptr;
  };
  std::vector<LoopTargets> loopStack_;
  // Condition enable-state (rules (60)-(63), ADR-110/112): effective
  // disables per statement, OR-inherited through compound statements so a
  // prefixed group covers its body. The trap sites read the top.
  struct CheckState {
    bool noSize = false;
    bool noSub = false;
    bool noZdiv = false;
    bool noConv = false;
    bool noUnder = false;
    bool noOver = false;
    bool noFOver = false;
    // Explicitly enabled in this scope by a (SIZE)/(SUBRG)/... or CHECK(...)
    // prefix: overrides the -O2/-O3 default elision, while (NOSIZE) etc win.
    bool onSize = false, onSub = false, onZdiv = false, onConv = false;
    bool onUnder = false, onOver = false, onFOver = false;
    // STRINGRANGE is opt-in (ADR-297): 0 disabled/inherited, 1 enabled,
    // -1 explicitly disabled in this scope.
    int strRange = 0;
    int strz = 0; // STRINGSIZE: same tri-state convention
  };
  std::vector<CheckState> checkStack_;
  // Global --no-size-checks (ADR-111) disables every SIZE trap, including
  // ones an ON SIZE handler would otherwise route.
  bool noSizeChecks_ = false;
  bool noSubChecks_ = false;
  bool noZdivChecks_ = false;
  bool noConvChecks_ = false;
  bool sizeChecks() const {
    if (!checkStack_.empty()) {
      const auto& c = checkStack_.back();
      if (c.noSize)
        return false;
      if (c.onSize)
        return true;
    }
    return !noSizeChecks_;
  }
  bool subChecks() const {
    if (!checkStack_.empty()) {
      const auto& c = checkStack_.back();
      if (c.noSub)
        return false;
      if (c.onSub)
        return true;
    }
    return !noSubChecks_;
  }
  bool zdivChecks() const {
    if (!checkStack_.empty()) {
      const auto& c = checkStack_.back();
      if (c.noZdiv)
        return false;
      if (c.onZdiv)
        return true;
    }
    return !noZdivChecks_;
  }
  bool convChecks() const {
    if (!checkStack_.empty()) {
      const auto& c = checkStack_.back();
      if (c.noConv)
        return false;
      if (c.onConv)
        return true;
    }
    return !noConvChecks_;
  }
  bool strzChecks() const {
    return !checkStack_.empty() && checkStack_.back().strz == 1;
  }
  // UNDERFLOW (rule 94; ADR-326) rides the arithmetic-trap switch: -O2 and
  // --no-size-checks mean "this program never overflows or underflows".
  bool underflowChecks() const {
    return !noSizeChecks_ && (checkStack_.empty() || !checkStack_.back().noUnder);
  }
  // OVERFLOW and FIXEDOVERFLOW (rules (60)-(63); ADR-333/334) ride the same
  // arithmetic-trap switch: -O2 and --no-size-checks mean "this program never
  // overflows".
  bool overflowChecks() const {
    if (!checkStack_.empty()) {
      if (checkStack_.back().noOver)
        return false;
      if (checkStack_.back().onOver)
        return true;
    }
    return !noSizeChecks_;
  }
  bool fixedOverflowChecks() const {
    if (!checkStack_.empty()) {
      if (checkStack_.back().noFOver)
        return false;
      if (checkStack_.back().onFOver)
        return true;
    }
    return !noSizeChecks_;
  }
  bool strRangeChecks() const { return !checkStack_.empty() && checkStack_.back().strRange == 1; }
  // P6.1: true when internal procedures should be marked AlwaysInline
  // (checks off = -O2/-O3 default; at -O0 checks are on, no inliner runs).
  bool inlineProcs() const {
    return noSizeChecks_ && noSubChecks_ &&
           (checkStack_.empty() || (!checkStack_.back().noSize && !checkStack_.back().noSub));
  }
  // P6.3: track DO control variables whose FROM is a non-negative constant
  // so MOD(index, k) with positive k skips the sign-adjust chain.
  std::unordered_set<Symbol*> nonNegDoIndices_;
  bool isDerivedFromNonNegDoIndex(llvm::Value* v) const;
  // ON state (rules (91)-(94),(99)): condition key (0 = ERROR,
  // Stmt::kSizeCondKey = SIZE, else a rule (99) name) to handler
  // functions, ids dense from 1 within a key.
  std::map<int, std::vector<llvm::Function*>> onHandlers_;
  // Procedure-entry ERROR depth slot for exit restore; null when the module
  // establishes no handlers (the common path stays free) or inside a handler.
  llvm::AllocaInst* curOnDepth_ = nullptr;
  // ON-unit-entry depth slot (rule 91; ADR-350): an ON unit is a block
  // activation of its own, so a unit it arms ends when the unit returns.
  // Null outside a handler body.
  llvm::AllocaInst* curOnUnitDepth_ = nullptr;
  // The activation base for ON/REVERT at the current point: the innermost
  // ON-unit, BEGIN block or procedure entry depth (ADR-350).
  llvm::Value* onBaseDepth();
  // True while filling an ON-unit handler: calls needing static links are
  // diagnosed (the handler has no establishing frame).
  bool inHandler_ = false;
  // B4: true if any ON-unit in the current procedure contains a GO TO
  // statement. Used to avoid creating goto escape blocks (and their CFG
  // edges to label blocks) in procedures that don't need them, which would
  // otherwise break SSA dominance.
  bool hasHandlerGoto_ = false;
  // B5: true if any ON-unit in the current procedure contains a LEAVE or
  // ITERATE statement. Used to avoid creating leave/iterate escape blocks in
  // procedures that don't need them.
  bool hasHandlerLeave_ = false;
  bool hasHandlerIterate_ = false;
  // B4: true if any ON-unit in the current procedure contains an indirect
  // GO TO (label-variable) statement. Used to create the indirect-goto escape
  // block in procedures that need it.
  bool hasHandlerIndirectGoto_ = false;
  // Module-wide escape facts (Ut condition semantics): set before procedure
  // emission so callers can propagate escapes raised in outer ON units.
  bool moduleHasEscapes_ = false;
  bool escapeCapable() const {
    return curProc_ && (curProc_->isFunction || hasHandlerGoto_ || hasHandlerLeave_ ||
                        hasHandlerIterate_ || hasHandlerIndirectGoto_ || moduleHasEscapes_);
  }
  bool hasCrossProcGoto_ = false;
  static bool hasNonLocalGotoStmt(HStmt* s);
  // Cross-procedure non-local GO TO escape block (escape code 6): branches to
  // a matching label block in curFn_ or returns from curFn_ keeping code 6.
  void emitNonLocalGotoBlock();
  // Scan the procedure body for ON-units that contain a GO TO statement.
  static bool hasHandlerGotoStmt(HStmt* s);
  // Scan the procedure body for ON-units that contain an indirect GO TO
  // (label-variable) statement.
  static bool hasHandlerIndirectGotoStmt(HStmt* s);
  // Scan the procedure body for ON-units that contain a LEAVE/ITERATE statement.
  static bool hasHandlerLeaveStmt(HStmt* s);
  static bool hasHandlerIterateStmt(HStmt* s);
  // B4: ON-unit RETURN(value)/GO TO non-local exit escape slots. The handler
  // stores escape info in these module-level globals and returns void; the
  // trap/signal dispatch reads the code after the handler returns and branches
  // to the return-with-value or goto-label target in the establishing
  // procedure.
  llvm::GlobalVariable* escapeCodeGlobal(); // @onEscapeCode (i32): 0=none,1=return,2=goto,5=indirect goto
  llvm::GlobalVariable*
  escapeRetKindGlobal(); // @onEscapeRetKind (i32): 0=i64,1=double,2=struct,3=char
  llvm::GlobalVariable* escapeRetI64Global();   // @onEscapeRetI64 (i64)
  llvm::GlobalVariable* escapeRetF64Global();   // @onEscapeRetF64 (double)
  llvm::GlobalVariable* escapeRetBufGlobal();   // @onEscapeRetBuf ([4096 x i8])
  llvm::GlobalVariable* escapeRetSizeGlobal();  // @onEscapeRetSize (i64)
  llvm::GlobalVariable* escapeLabelIdxGlobal(); // @onEscapeLabelIdx (i32)
  llvm::GlobalVariable* escapeLabelAddrGlobal(); // @onEscapeLabelAddr (i64): runtime label address for indirect goto
  // CF-14 cross-procedure non-local GO TO: the escape destination's owner
  // procedure id (@onEscapeOwner) and a globally-unique label id
  // (@onEscapeLabelId). Only the owner procedure consumes code 6; every other
  // frame propagates it by returning (keeping the globals).
  llvm::GlobalVariable* escapeOwnerGlobal();   // @onEscapeOwner (i64): owner proc id, 0 = none
  llvm::GlobalVariable* escapeLabelIdGlobal(); // @onEscapeLabelId (i64): globally-unique label id
  // Globally-unique ids so a cross-procedure escape can name its destination
  // across frame boundaries (CF-14). A proc id per HProc; a label id per
  // (proc, name) allocated when its label blocks are snapshotted.
  std::map<HProc*, int64_t> procId_;
  int64_t nextProcId_ = 1;
  std::map<HProc*, std::map<std::string, int64_t>> labelId_;
  int64_t nextLabelId_ = 1;
  // Reverse per-owner lookup for consuming a code-6 escape: label id -> block.
  std::map<HProc*, std::map<int64_t, llvm::BasicBlock*>> labelBlockById_;
  // Consume-or-propagate a cross-procedure escape at a call site or trap site
  // inside curFn_ (curProc_). Branches to the target label when curProc_ owns
  // the escape; otherwise restores the on depth and returns (keeping code 6).
  void consumeCrossProcEscape(llvm::BasicBlock* resumeBB);
  // CF-14 pre-pass: assign each procedure a unique id, each labelled statement
  // a globally-unique label id, and detect cross-procedure non-local GO TOs so
  // call sites emit escape checks. Runs once before procedure emission.
  void assignCrossProcIds(HProgram& prog);
  // CF-14: after a synchronous CALL returns inside curFn_, check whether a
  // cross-procedure escape is pending; if so, consume it (owner) or propagate
  // it (non-owner returns). The continuation block becomes the fall-through so
  // the statement after the CALL emits there. No-op when the module has no
  // cross-procedure GO TO.
  void maybeEmitCallEscapeCheck();
  // CF-10b: materialise the current procedure's name as a (CSTR, length) pair
  // on the builder, used as the raiser name threaded into a trap dispatch so
  // ONPROC/ONLOC report the raising procedure inside a handler.
  void emitRaiserName(llvm::Value*& ptr, llvm::Value*& len);
  // Emit escape code inside a handler unit: RETURN(value) stores the converted
  // value in the escape globals and returns void from the handler.
  void emitEscapeReturn(Val v);
  // GO TO stores the label index and returns void from the handler.
  void emitEscapeGoto(HStmt* s);
  // After a handler returns at a trap or signal site, check the escape code:
  // branch to resumeBB when zero, otherwise to the return/goto escape block.
  void emitEscapeCheck(llvm::BasicBlock* resumeBB);
  // Fill the return-with-value escape block: finish, reset, ctl epilogue,
  // then return the stored value.
  void emitEscapeReturnBlock();
  // Fill the goto-label escape block: reset depth, then indirect-br to the
  // target label block.
  void emitEscapeGotoBlock();
  // Fill the indirect goto-label escape block: reset depth, then indirect-br
  // to the runtime label address stored in escapeLabelAddrGlobal().
  void emitEscapeGotoIndirectBlock();
  // Fill the LEAVE escape block: reset depth, then indirect-br to the target
  // loop's exit block (selected by escapeLabelIdxGlobal).
  void emitEscapeLeaveBlock();
  // Fill the ITERATE escape block: reset depth, then indirect-br to the
  // target loop's continue block (selected by escapeLabelIdxGlobal).
  void emitEscapeIterateBlock();
  // Per-procedure tracking for implicit ALLOCATE of CONTROLLED variables
  // (IBM Enterprise PL/I): one bit per symbol prevents duplicate pushes.
  std::unordered_set<Symbol*> ctlImplicitAlloc_;
  // Loop-invariant CONTROLLED base/length cache (IRGen LICM for ctl stacks):
  // a DO loop with no ALLOCATE/FREE/CALL inside hoists pli_ctl_addr/len out
  // of the body; addressOf/ctlDynBound hit these while the loop emits.
  std::unordered_map<Symbol*, llvm::Value*> ctlAddrHoist_;
  std::unordered_map<Symbol*, llvm::Value*> ctlLenHoist_;
  std::map<std::pair<Symbol*, size_t>, llvm::Value*> ctlExtHoist_;
  void collectCtlExprUses(HExpr* e, std::unordered_set<Symbol*>& uses, bool& hasCall);
  void collectCtlLoopInfo(HStmt* s, std::unordered_set<Symbol*>& uses,
                          std::unordered_set<Symbol*>& muts, bool& hasCall);
  void hoistCtlForLoopBody(const std::vector<HStmtP>& body, HExpr* cond,
                           std::vector<Symbol*>& hoisted,
                           std::vector<std::pair<Symbol*, size_t>>& hoistedExt);
  // AUTOMATIC AREA region slots of the procedure being emitted (rule (20)):
  // each slot holds one region pointer (a scalar AREA's alloca, or one element
  // of an AREA array). The region is created at entry and destroyed on every
  // exit path.
  std::vector<llvm::Value*> areaSlots_;
  // Bitcode runtime (OPTIMIZATION.md §10, P3): the embedded blob's pli_*
  // definitions merge into the module when linkBitcode_ requests it. Only
  // the MAIN unit embeds (runtime globals must stay shared across units).
  bool linkBitcode_ = false;
  // Split runtime: platformBc_ names a custom platform TU (--rt-platform;
  // empty selects the embedded pli_rtplat.bc), merged alongside the portable
  // blob so its pli_plat_*/thread definitions resolve in one step.
  std::string platformBc_;
  LowerMode lowerMode_;
  std::map<std::string, LowerMode> perOpOverrides_;
  // The PL/I-specific decisions made while lowering, and the report
  // --print-facts prints (ADR-260).
  pli::FactStore facts_;
  // Parse the embedded runtime blob, check its LLVM stamp and target triple,
  // merge the whole
  // runtime into the module, and re-apply the P0 side-table facts to the real
  // bodies. The embedded definitions keep their external linkage so every
  // unit's pli_* references resolve to this one shared copy (runtime globals
  // stay shared).
  // Returns false after diagnosing.
  bool linkRuntimeBitcode();
};
