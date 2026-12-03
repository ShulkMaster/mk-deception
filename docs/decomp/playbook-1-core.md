# Playbook tier 1: core

Read every task. Deeper tier only when triage points there.

| Tier | File | Holds |
|---|---|---|
| 1 | this | protocol, gates, triage, H index, stops |
| 2 | [playbook-2-common.md](playbook-2-common.md) | H01-H32 detail |
| 3 | [playbook-3-uncommon.md](playbook-3-uncommon.md) | M01-M17: modes, FP, ABI shape, inline/macro, data/link |
| 4 | [playbook-4-rare.md](playbook-4-rare.md) | N01-N14, trace procedure, hard stops, dead ends, permuter |

Rule = `IF mismatch | REQUIRE evidence | TRY one change`. No evidence -> skip
rule. No rule fits -> investigate or stop. Diagnostics, not recipes. IDs
stable across tiers; cite in notes (`H05 closed`). One section:
DecompStudio `docs {op: read, path, section: "H05"}`. Named symbols =
exemplars that reached exact; measurements live in history/reports.

Compilers (`configure.py`): game + CRI GC/2.7, Dolphin SDK GC/1.2.5n, RW
GC/1.3.2. `[da]` = imported from sibling mk-da (GC/1.2.5 + 1.3.2 evidence,
mk-da symbols). Recheck under GC/2.7 before relying on it for game/CRI code.

## Protocol

- Authority: AGENTS.md > retail ASM, callers, ELF symbols/sections, layout >
  donors (RE4, bfbb, TP, pikmin2) > m2c, Ghidra, Mirage, permuter. Lower =
  hypothesis.
- Loop: notes+history -> baseline -> triage -> one rule -> rebuild ->
  same-symbol objdiff -> keep/revert -> note. `TODO: [status]` line below 100
  per AGENTS.md; delete progress comments at measured 100.
- Pre-screen on host `[da]`: get exact TU command (`ninja -t commands
  <obj>`), compile variants with project mwcceppc, objdump symbol vs retail.
  Cheap. Do this before spending `try` attempts.
- Scratch may use dirty tricks (pragmas, aliases, `volatile`, permuter
  residue) as leads `[da]`. Lead = evidence of shape retail wants, never the
  answer. Find honest source doing same thing.
- Classify residue before grinding (R4): diff mwcc_trace `initial` vs
  `presched` pcode for the block owning the differing row (tier 4 Trace
  procedure). Instruction made/removed by a pcode pass (value numbering,
  code motion, strength reduction) or absent from `initial` = not coloring;
  decl sweeps and permuter cannot fix it (H29, N14). Only residue present in
  `initial` and moved by allocation = coloring (H15, H21).
- Shared definition (struct/union layout, prototype, flag) with many
  consumers: change one, measure every consumer + includer together, never
  one function at a time. Aggregate layout moves registers: keep
  `sizeof`/`offsetof`/align = retail; row movement on a neutral flatten is a
  lead, note it.
- Keep math, stores, call order, access widths, lazy null checks.
- Never land: `register`, fake `volatile`, dead sinks, empty arms, invented
  fields/lifetimes/padding, wrong prototypes, undefined returns, asm,
  `(void)param`, bare `{ }` (no `if`/loop/`else` owner) to scope a local,
  copy of in-scope value (sole exception: retail-IR-proven second web, H06),
  reuse of unrelated variable, local redeclaration
  where real header exists. `goto` only per AGENTS.md exception. Real MMIO
  stays `volatile`.

## Gates

- Judge per function, per instruction. TU score up can hide one regression.
- Before scoring, resolve the exact mangled symbol on both sides and require
  nonempty instruction ranges. C++ scratch files must keep the original
  basename: anonymous-namespace mangling embeds it. Extract by ELF section
  identity, value and size; repeated `.text` names and overlapping section
  addresses make objdump labels alone ambiguous (`mwFileMount`). Missing or
  empty input is an error, never a zero-difference match. Unequal nonzero
  sizes may score a partial match; exactness also requires equal sizes.
- Check report fuzzy (`build/GQNE5D/report.json`) and `objdiff-cli diff`.
  They can rank variants differently.
- Run `-c functionRelocDiffs=data_value`. Report-100 can hide wrong
  floats/strings; different float constants can score equal.
- Read every differing offset/immediate, even >99%. One wrong offset = wrong
  member, not residue. Big score swings can be alignment artifacts.
- A compact diff's equal call row does not prove callee identity, especially
  with differing hidden constructor/destructor flags. Objdiff may display the
  retail callee for a paired current wrapper. Read each object's exact caller
  section/value/size and raw relocation symbol/addend before inferring an
  alias or inline collapse (`reserve_priority_queue`: current outer-vector
  dtor, retail base deleter). See the
  [raw-call correction](reports/original-cw8-container-interfaces.md#priority-queue-constructor-and-cleanup-ownership).
- Per-symbol 100 does not prove layout. Check raw offsets/sizes of statics
  (`.sbss` order) and anonymous literal pool order (reversed pair: each
  string matches, relocs wrong) `[da]`.
- Jump table -> check `.data` too (H10): table count and raw section size,
  not only fuzzy score. Removed tables can leave that score unchanged
  (`mk_chess_piece_event`).
- Changed header/helper/macro -> recheck every consumer, exact ones too.
- Finish: quality pass, full `ninja`, SHA-1, progress, `git diff --check`,
  status. Report report-exact vs data-value-exact vs link-exact; disclose
  nonmatching fallbacks.
- Shared main-tree builds use `build/.decompstudio-build.lock`, the Studio
  server's lock. Hold it across Ninja and the checksum check, for example
  `flock -w 900 build/.decompstudio-build.lock sh -c 'ninja && build/tools/dtk shasum -c config/GQNE5D/build.sha1'`.
  A separate `/tmp` lock does not serialize the server's build.

Several rules apply: H02 owner/layout -> H11 joins -> M01 TU mode -> one H15
lifetime insight. ABI/width/effect-order evidence overrides order. Check
shared consumers before grinding an isolated leaf.

Tools:

- Ghidra MCP: verify project, select program explicitly. Pseudocode looks
  unrelated -> compare raw bytes and ELF symbol bounds.
- Native C++ capture: require class-qualified method ownership and matching
  instruction extent. Bare `Update` can select another class's method
  (`ScreenQuestionAction` versus `ScreenElseAction`); low alignment is not
  allocation evidence. Constructors/destructors need the same owner check.
  Pass the selected occurrence/backend run to auxiliary graph reports too;
  the raw multi-function capture can explain another method's webs.
  An encoded-looking identifier may be an explicit C-linkage name, not a
  C++ method: resolve it against the fresh object's nonempty ELF symbol and
  observed compiler names before demangling (`Render__10ScreenPolyFP16ScreenRenderInfo`).
  Prefer the exact spelling; if an initial guessed capture selected another
  function, discard it and recapture. Require matching symbol extent, reject
  ambiguous plain aliases, and remove stale objects before validating identity.
  For a bare IRO display name, bind its native Object/namespace owner to the
  same Object at optimizer handoff and an actually returned compiler linkage
  (`SpreadSheet_text::Update`). Require a unique qualified source definition,
  exact nonempty ELF extent and ordinary/observed whole-object equality; never
  call the mangler to manufacture identity. See
  shared notes 9242 and 9243 for the verified qualified IRO identity checks.
- Reordered integer products: positional register votes can pair different
  values even when opcodes agree (`ADX_DecodeSte4AsMono`). Establish the
  product inputs independently from ABI/load evidence, then compare bounded
  straight-line expression producers. Keep subtraction/shift kinds ordered,
  reject effects or interior control-flow entries, and leave duplicate
  expressions ambiguous. A conditional producer correspondence is not a
  native-vreg mapping or proof that register ordering can realize retail.
  For native binding, trace one allocation-build basic-block window from
  independently established vreg values and retain each use's definition.
  Match unique value trees and operand values, including commuted inputs;
  never majority-vote conflicting target colors. After binding, check actual
  interference: the pre-RA scheduler can overlap a rounded count with a
  history load that retail places later, preventing their shared register.
  Inspect the delaying copies and native availability decisions before
  changing declarations or introducing an aggregate.
- mwcc_trace (GC2.7 regalloc/inline/pcode): callable via DecompStudio
  `submit` even when the tool catalog omits it; full command + reading guide
  = tier 4 Trace procedure.
- m2c rejects directives in context: preprocess scratch copy with project
  include paths/defines. Union-member and data-base guesses still need
  retail offsets/relocs.
- m2c can't resolve branch to function entry: local label in scratch asm,
  retarget only that branch. Self-entry retry loop, not recursion.

## Triage

| Diff symptom | Rules |
|---|---|
| Wrong arg/return regs, extra/missing arg | H01, M10, M11 |
| Wrong load/store offset or width, opaque owner | H02, M07 |
| Signed vs unsigned compare, narrowing, `addis`+`cmplwi` | H03 |
| Bit extract/insert, `rlwimi`, masks, packed bytes | H04, M06 |
| Missing/extra reload of global or owner | H05, M12 |
| Retail keeps value/address source recomputes, or reverse | H06 |
| Retail derives value in the register it loaded into | H26 |
| Raw operand in own web, ours loads into the delta web; second operand snapshot named | H26 nested-assignment subtraction, exact same-TU siblings |
| `v = a; v op= b` keeps load+result in one reg, retail result in a fresh reg | H26 non-update split form `v = (T)(v op b)` / `v = b op v` |
| Signed-conversion stack roles rotate; viewport math/casts already agree | H26, M03 |
| Home swap, decl sweeps neutral, single-use selector/index/latch local | H28 |
| Load/store/pointer-advance order differs, same ops | H27, H14 |
| Call args from one value computed in other order | H15, H16 |
| Extra/missing `bl`, inlining differs | H07, M13 |
| Retail compares value with itself before shared inlined loop; unfolded `li r0,1; cmpwi r0,0; beq` | H07 |
| Pointer+instance latch diamond | H08, H25 |
| Loop entry/latch, CTR; preheader after final return | H09 |
| `-O4,p` unit: retail straight-line copies + local-array `stfs` to r1, ours hand-unrolled scalars (or CTR vs unrolled) | H09 constant-trip loop |
| Prologue order differs, loop body exact | H09, H27 |
| Entry copies `r4` param before `r3`, literal base in own reg, one load feeds two arg regs (`lwz r4; mr r5,r4`) | H01 enum member + enum/int params (two loads reach backend) |
| GC ops exact with a home swap, PS2 score of same source far lower (`movz` vs `sltu`) | H21 select spelling from PS2 |
| GC cannot rank two spellings (rows equal, or hill climb stuck on a home/volatile swap) and unit is PS2-placed | H21 general PS2 discriminator: compile both for PS2, keep the one PS2 retail agrees with |
| Repeated latches, first one swaps owner/object volatile regs; PS2 retail zero arms in line | H21 `MK_HDR_LIVE` on full member chain, no owner local |
| Dead `b epilogue; b preheader` after final return, PS2 retail hoists `addiu sX,sY,off` before the loop | H09 member read through pointer cast of the invariant base |
| Switch, jump table, compare tree | H10 |
| Return/cleanup join, materialized Boolean | H11, H19, M04, M08 |
| POD copy loop; copy load/store order | H12 |
| Intrusive list link order | H13 |
| Stack slots, frame size, store order | H14, H24 |
| Local struct in stack (`lfs`/`stfs` off r1) vs FPRs, or reverse | M07 |
| Dead `b` after loop arm, `li r,0` on normal exit | H11, M13 |
| Unreachable `bl` (no arg setup) jumped by `b`; test with empty arm; empty counted loop | H07, H11, H09 (debug residue) |
| `li rX,0` vs `mr rX,rZero`; `li;li` vs `li;mr` in a preheader | H29, H15, H11 |
| Retail-only `b` to a case body between switch dispatch and first arm | N14 |
| Differing instruction absent from pre-RA `initial` pcode | H29, N14 (not coloring) |
| Same ops, regs swapped | H15, H21, H22, then tier 4 stops; named outer-loop scale (`row * N`) vs in-loop index CSE -> H07 inline scale helper |
| Same ops, only volatile temps (r0/r3-r12, f0-f13) rotated | H27 statement/operand order, H15; inline arg temp propagated past helper's first statement -> H07 param type identity; constant operand and variable operand trade r0 -> H26 in-place derivation in the result's local; load temp beats a helper local to r3 through a folded `&p->member` local -> H21 named owner local |
| Lone web wants r3/f1 (return/arg reg), no order fixes it | H01 return type/arg, H15 |
| Add/or operands commuted in one row | H15, H22 |
| Call result move order | H16 |
| C++: retail copies returned object (stack/own web), ours reads through its address, or reverse | H16 accessor return/binding |
| Residue in `-opt off` TU | H17, M01 |
| Fixed address `0x800000xx` / `0xCC00xxxx` | H18 |
| Inlined state struct colored late | H20 |
| Table base rematerialized; object owned by this unit | H23 |
| Retail `lwz rX,sym@sda21(r13)` of unit `.sdata` word, ours `li rX,K` (or reverse) | H23 sdata operand |
| Compact saves, `divw`, Boolean lowering TU-wide; `_savegpr` vs `stmw` | M01 |
| Scheduling-only residue across one library | M01 |
| Control-word or publication order | M02 |
| Near miss with `const` anywhere in sig/locals (Midway rarely used it) | M12 |
| FP operands, rounding, constants, int-to-float, `fmadds` | M03, M05 |
| Varargs setup | M14 |
| Strings, pools, `.rodata`, constant identity, `[order]` | M15 |
| `.bss`/`.sbss` order, SDA, SHA fails at report-100 | M16, N02 |
| Vtables, weak symbols, C++ emission, extab | M17 |
| Intrinsic idioms, RTTI ladders, reverse walks, factories | N01-N05 |
| Peephole/scheduler residue, compiler revision | N06, N11 |
| Runtime scratch faults after object growth | N07 |
| Byte-swap folding, float word view, uninit stack | N08-N10 |
| Asm-sequence ICE | N12 |
| Several honest byte-neutral edits, no single fix | N13 (`gsweep.py --graph`) |
| Saved homes swap, phantomsearch says no twin, decl/spelling sweeps neutral | H32 sweep lever |
| why.py "every pop order moves a PARAMETER", object param revalidated in a loop, PS2 copies it after the null test | H21 latch aggregate, then `?:` result local type |
| Only coloring left, permuter | tier 4 |

## H index

Core line only; detail = `## Hxx` in tier 2.

- **H01 ABI** | wrong arg/return regs | all callers + callee ABI | fix decls,
  defs, callbacks, calls together; canonical typed pointers/virtuals. Reg
  live at `bl` is arg only if callee reads it before clobber. No invented arg
  or unused return.
- **H02 Layout** | wrong offset/width, opaque owner | multiple accesses +
  allocation/compiler layout | fix proven member; unknown gap = offset-named
  member; verify producers + consumers.
- **H03 Signedness** | signed compare/narrowing differs | loads, callers,
  range | right storage/ABI width; narrow once at real boundary; decode full
  FP CR predicate.
- **H04 Bits** | extract/RMW differs | width, bit pos, every use | existing
  bitfield or proven mask; unsigned byte promotion before shift.
- **H05 Reload** | cached vs retail reload | call, sleep, aliasing store,
  poll | reread authoritative owner at each observed boundary.
- **H06 Retained value** | retail keeps computed value/address | shared uses
  + unchanged ownership | name real typed owner/element/index; no redundant
  alias.
- **H07 Inline boundary** | extra/missing helper call | retail call boundary,
  signature, inline settings | visible inline body = expand, out-of-line =
  call; check scoped auto_inline/dont_inline.
- **H08 Latch** | pointer-instance diamond differs | null-before-instance
  reads, no call | typed accessor returning validated ptr or null; reuse
  existing.
- **H09 Loop** | entry/latch differs | zero-trip behavior, test/update order |
  recover while/do/for; snapshot CTR bound; no one-trip dummy loop. `-O4,p`
  fully unrolls constant trips <= 16: copies may be a real `for`.
- **H10 Switch** | dispatch differs | full case/default/fallthrough set + text
  order | every routed value; case order; check jump table `.data`.
- **H11 Join** | return/cleanup join differs | branch targets + effect
  ownership | trace each failure edge; shape result init/returns to retail
  joins.
- **H12 POD copy** | copy loop differs | real type, size, align, alias |
  aggregate assign for word/CTR, components for `lfs`/`stfs`.
- **H13 Intrusive list** | link accesses differ | link ownership, callback
  effects | exact reciprocal-store order; save next before mutating callback.
- **H14 Stack** | slots/store order differ | address-taken locals, offsets,
  lifetimes | reorder decls/aggregates or narrow scope into existing CFG
  block; addressed locals = reverse decl order. No padding, no bare `{ }`.
- **H15 Coloring** | same ops, regs swapped | same CFG + memory | association
  and staging first, then max one honest lifetime/decl insight, then stop.
- **H16 Producer/consumer** | result move order | real returned object +
  consumer ABI | nest single-use result; `g = f(); use(g);` forwards store.
  C++: accessor `T` vs `const T&` return, `T x = f()` vs `const T& x`.
- **H17 `-opt off`** | residue in opt-off TU | TU really opt off | unread
  stores = source evidence; nonvolatile homes rank by ref count.
- **H18 Absolute address** | fixed-address access scheduled/CSE'd different |
  retail addressing | MWCC absolute-address vars, not pointer-cast macros.
- **H19 Materialized Boolean** | `li 1; b; li 0; cmpwi` | inline predicate |
  `if (c) return 1; return 0;` or `(c) == 0 ? 0 : 1`; if-tests all fold ->
  reuse the predicate's input conversion later (CSE in condition).
- **H20 State struct** | whole-function rotation around inlined state struct
  | retail colors state first | declared scalar locals driven by macros.
- **H21 Helper locals / web kind** | helper loop locals colored above loop
  temps; helper copies under `opt_propagation off`; volatile rotation |
  retail reuses dead outer regs; kind sets web number | open-code + reuse
  outer locals; copy-free helper; change web kind before decl sweeps:
  local type flips (uchar/int/unsigned), `p = a[i];` statement instead of
  `(p = a[i])->f` in a condition; block-scoped copies of one loop role ->
  one function-scope decl + `declclimb.py` (`SpreadSheet_text::Update`).
- **H22 One-row residue** | operand/constant/copy residue in one row |
  single row | try one listed spelling at a time.
- **H23 Unit-owned data** | base rematerialized each use | symbol in this
  object | define in unit, retail constness + order. Operand `lwz @sda21`
  = non-const `static T k = K;`; `li` = const/enum.
- **H24 Inline frame slots** | body exact, frame larger N x k | N expansions
  of one helper | single-exit result local of right type in helper.
- **H25 Latch macro arg** | macro replacing thin latch wrapper regresses |
  arg read before null test | copy arg to typed local first, or keep helper.
- **H26 In-place derivation** `[da]` | retail derives value in its load
  register | one meaning for variable | compute in steps in one local.
- **H27 Statement order** `[da]` | loads/stores/advances ordered differently
  | no alias between moved accesses | write statements in retail order.
- **H28 Folded single-use local** `[da]` | home swap, decl sweeps neutral,
  selector/index/latch local missing from webs | assigned once, used once |
  enum-typed local; `= 0` in caller + `MK_LIVE` at call site.
- **H29 Constant owner kind** | retail `li;li`, ours `li;mr` (or reverse) in
  one block, no call between | trace `initial` shows separate LIs, `presched`
  the MR | constant's owner = real named local at its first text-order use
  (not inline/`@` local, temp, or later use).
- **H30 Inline nesting depth** | several saved homes rotate, capture shows a
  top-level inline `@` object popping before the value retail colours later |
  both are statement-level inline objects | move the earlier helper call into
  a wrapper inline (nested objects number below top-level ones); match handle
  types to the API.
- **H31 Phantom copy** | same ops, saved homes swap, every pop order moves a
  parameter / no pop order, decl sweeps neutral | `phantomsearch.py` Step A:
  N extra coalesced copies across a named web reproduce retail | add exactly N
  honest surviving copies in that range from the measured catalogue (hero-shape
  live helper, block-local call result in a multi-def helper, call result
  passed twice, join with a call arm, static-address argument through
  unfolded pointer arithmetic); plain hoists add none. No catalogue fit ->
  `copyfit.py` ranked graph ops, then the per-argument
  `opt_propagation off` probe.
- **H32 Sweep lever** | saved homes swap, pop order needs a kind change or
  no pop order, no twin (H31), decl sweeps neutral | `numedge.py` Step A: the
  web is pushed at degree K-1 (or K) in its simplify sweep; one exact
  zero-collateral lever printed (copy / numbering / survival / edge) with
  the compiler creation rule | realise that lever only: scalarizer temps =
  first member access order; CSE = first repeated read; inline objects =
  expansion order; codegen temps = emission order; a constant codegen temp
  never becomes a front-end object. Check register-blind rows and fuzzy:
  a lever that reorders IroPropagate hoists can cost more than it gains.

## Stop

- Unknown calls/offsets/CFG != coloring. Classify `borked` or `breakthrough
  needed`, name missing evidence.
- Only coloring after one honest lifetime/decl check -> soft ceiling (tier 4
  Hard stops). `TODO: [near miss]` + score + residual.
- Exhausted decl/spelling searches are not new evidence. Reopen ceiling only
  for new lifetime, CFG, or owner hypothesis.
- Before ceiling: R4 classification (H29/N14), then N13 subset sweep of
  recorded byte-neutral edits.
- Needs assembly -> skip unless user grants per-function permission
  (AGENTS.md).

## Maintaining

Amend rule where it lives: precondition, action, one exemplar. No
percentages, attempt logs, diaries, duplicate rows; measurements go to
`.agent-work/decomp/<campaign>/` or DecompStudio history. Recurs across
campaigns -> lower tier number; proves rare -> higher. Caveman style: short,
exact, no filler, never ambiguous.
