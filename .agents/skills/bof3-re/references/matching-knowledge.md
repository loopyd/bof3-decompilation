# Matching knowledge

Follow the [match-loop](match-loop.md) ladder. Before changing addresses or
qualifiers, read the [memory API](memory-api.md). Treat each lever as a
hypothesis until the owning live native comparison confirms it. Keep the best
coherent PRE and the full attempt ledger.
Acceptance requires the complete native gate, including frame, linked words
and readonly bytes. Keep source semantics, access order and qualifiers. A
matched example is evidence for that shape, not permission to change behavior.

Counts: matched/total instructions (insn). Size deltas: bytes (B) vs original.
“Target” means original payload. “Stronger rung” marks a retained partial
that needed deeper analysis, not a shortcut past the match-loop ladder.

Branches: [first diff](#first-diff-decisions), [control flow](#control-flow),
[explicit cursors](#explicit-cursors-and-signed-bounds),
[operation scopes](#operation-scopes-and-loop-note-dependencies),
[delay slots](#delay-slots-and-entry-copies), [representation](#representation-and-volatility),
[allocation](#allocator-sensitive-functions), [orphan stack slots](#orphan-stack-slots),
[named scale products](#named-scale-products),
[repeated literals](#repeated-literals-through-one-narrow-value-local),
[compiler](#compiler-evidence), [boolean returns](#boolean-return-expansion),
[guard scheduling](#guard-scheduling-and-value-reuse),
[CSE and operand order](#cse-lifetimes-and-commutative-targets),
[narrow load sharing](#narrow-load-sharing-and-real-value-reuse),
[halfword read-modify-write](#halfword-read-modify-write),
[scratch cursor groups](#scratch-cursor-group-variables),
[shared and branch-local loads](#shared-and-branch-local-cursor-loads),
[runtime](#runtime-evidence), [storage](#storage-and-analysis-context),
[failure/capture](#failure-and-capture).

## Prohibited matching actions

Never propose, test, retain or recommend `do { ... } while (0)` or equivalent
single-pass loops to manipulate CSE, register allocation, scheduling or delay
slots. Real work inside the wrapper does not justify it. Reject the candidate
even at 100% byte match. Restore the last clean source and measured metadata,
then re-gate. Use ordinary C blocks for lexical scope and loops only for
program control flow. This rule overrides all historical scope examples below.

## First-diff decisions

| Symptom | Evidence and clean-C lever |
| --- | --- |
| Pointer load versus address calculation | Prove pointer versus array declaration |
| Wrong relocation/base folding | Read target base register. Displacement off live pointer (`addiu $a0,$s0,0x63C`) beside `lui $at` neighbour: use pointer arithmetic. Compiler won't fold separate symbols. Scaled read plus independent `lui`+`lh` for record 0: keep indexed array and reviewed same-map `view = array;` alias for fixed fields. Verify address/access identity. Single typed array or cast shares/spills base, grows frame. Keep both linker names; Splat takes only owner (rejects aliases/duplicate addresses). Fold vs allocation: `base[0xE96 + i * 5]` → 239/317, spilled index, `0x50` frame; second symbol → 280/318, +4 bytes; region pointer plus `u32 offset = i * 5;` → 311/317, target size. |
| `addu $at,index,$at` vs `addu $at,$at,index` | Never pin `$at`. Named extern array can defer `lw table(index)` expansion to assembler (`lui $at; addu $at,$at,index`). Named subscript, `(u32)sym + off`, pointer add and offset local all one instruction short. Fixed base restored `addu $at,index,$at` with either constant scale (`PSX_REF(u8, base + i*STRIDE)`) or runtime offset (`*(u16 *)(PSX_PTR(u8, base) + off)`). Neither form always wins. Known RAM pointer global: narrow evidenced local extern, not anonymous macro. |
| Fixed address steals entry copy | Verify whole register web. Named extern breaks constant-address CSE. For one base across accesses use `p = &g; *p = *p + 1;`; bare `g += 1` splits into `lui`+displacement per access. `*(u16 *)&g \|= K` folds back into `%lo`. Choose per access: halfword pointer and folded `%lo` neighbour can coexist. Preserve qualifiers. Pointer assignment before/after store group tied; keep reviewed donor order. Scalar store plus base or repeated read: `extern u16 D[];`, `D[0] = v;` beside `p = D;`. Element 0 keeps reviewed address, stride and layout. Scalar extern folds store into `%lo`, separate pointer needs another base. For address live across calls bind `p = &cell;` at first use, read `*p` per site; repeated extern rematerializes, short at target size. Clear plus displaced argument: `state = &cell; *state = 0; f(state + K);` matched vs separate constants 74/98 at target size. |
| Frame/size equal, count stalls, arm bases rotate registers | Declare and initialize **every** base inside consuming arm (`T *p = &cell;`). Function temporaries, block value temporaries and declaration swaps tied. Scoping one of two pointer cells regressed to 45/59. Loop-head declaration before guarding `if` materializes on both paths: ten instructions short at target size, first diff index 1. |
| Saved copy moves to entry or commutative operands stay swapped | Trace [CSE lifetimes and commutative targets](#cse-lifetimes-and-commutative-targets) |
| Entry diff survives width, mask and cast probes | For early initializer register only, reorder assignments (`i`, destination, source), not declarations. Later diff can score worse. Both zeros before base → 96/98, reversed pair 90/98, split exact. Later zero standalone or `for` initializer tied. Counter zero between two table bases: 15/16 → 16/16. Cell before record base fixed three instructions at equal size. Also test two loop locals after count. Check pairs and full chain: only setup call → counter clear → base pointer matched. Single moves gained at most one instruction; next call's argument setup follows preceding statement position. |
| Second copy loop setup early or pointers swapped | Separate source and target locals per loop. Initialize count → target → source. Reusing pair, count last or source first swaps second pair. |
| Pointer `addiu` early, one instruction short | `t[i] = s[i] \| K` matched vs `*t++ = *s++ \| K` under both `for` and `do`/`while`. Separate `t++; s++;` or moved `i++` failed. |
| `andi 0xff` instead of `sll`/`sra` | Use signed byte lvalue or `s8` local; `u8` forces mask. Seed `0xfdc0` from `u16` vs `li -576`: negative `s16` fixed mask (25/32 → 26); second cell pointer fixed remaining base swap. Narrow at assignment if extension precedes test: `s16` local matched `sll v0,v0,0x10`; inline `(s16)` on decremented field left `andi v0,v0,0xffff` (39/40). |
| Mask destination swapped | Check which store consumes byte first. Move one before three siblings: 53/82 at 324 bytes → 82/82 at 328. Settle element form first: six-byte struct pointer 36 to 40 bytes short either way. Strided call result still swapped after store, mask and declaration probes: `u32` index and one `index * stride` into `u32` offset, not `u8` or shift-add. Then apply span-loop pointer rule. |
| Two masked call results index same byte array | Use `u8` indices. `s32` schedules both `andi` before both `addu`, one instruction short at target size. `u8` pairs each mask with its add. |
| Extra sign extension or `andi` | Prove signedness, width and mask independently of decompiler. Plain byte view of narrowed `volatile` cell drops wider index mask (diagnostic only; preserve qualifiers). Already zero-extended byte with redundant `andi 0xFF`: cast at use. Reused byte: `(u8)value` at compare matched both local widths. Explicit mask keeps temporary and re-masks (+one instruction, +4 bytes, first diff temporary); `u8` local moves mask to call result and may change compare signedness. For one `andi` without copy preserve both guard tests `!((u32)mode < 2u \|\| mode == 2)`; `mode <= 2` replaces `sltiu` plus `addiu`/`bne` with one compare. |
| Argument mask before `jal` | Check target argument register and callee prologue, not other targets' declarations. `u16` parameter added eight bytes even without call-site cast; `u32` removed mask, left `addiu` in delay slot. Narrow formal folds explicit mask; skip equivalent probe. Per-parameter `sll`/`sra` means signed narrow: widening drops extension and shortens caller setup. |
| Extra `andi 0xff` on masked byte load | Combined narrow assignment +one instruction, +4 bytes. Split load then in-place `&=`; widening lost instructions. Two shifts: load at sibling field width, mask once before both. Per-shift masks duplicate `andi`, advance first shift. Byte argument stored and widened as base: `u8 captured = index;` then `slot = captured; slot += K;`. Word capture lets CSE forward zero extension, losing copies and argument masks. |
| `sll` shifts copy instead of computed value | Narrow at test via `(s16)value`; `s16` local (implicit or explicit conversion) costs one instruction at equal size. Shifted store: wide local and `(u8)(count << 5)` matched; `(count << 5) & 0xFF` or `u8` shifted local 45/51, four bytes short. Shifted store plus shifted argument: keep unshifted field width, separate store shift and mask, shift narrow local again at call. Shared shift, folded store mask or fresh copy leaves copy or changes size. |
| Halfword scaled offset split into load and `<<=` | `offset = (*(s16 *)(p + K)) << 1;` matched. Split: 109/111 at target size either side of record-byte store; moving load alone neutral. |
| Post-join operation overwrites source instead of fresh destination | Duplicate operation and store in both defining arms: 55/59 → 59/59. Shared local in argument register plus join store: 24/33 → 33/33 with per-arm stores merged by compiler. CSE label before premature cell reload: duplicate common field update inside arms, leave field copy after join to restore reload after updates. |
| Delay-slot `andi` writes row counter register | Byte counter and two masked reads share CSE pseudo. Use `u32` counter, `u8` views at test, shift and compare, word masks on handles. Separates byte subreg zero extension from mask. Combined field in `s32` grew body, still short. |
| A value selected in both arms of an `if`/`else` and read later through a narrow signed type: the build emits a shift pair where target reloads a signed halfword | Assign the destination lvalue directly in each arm rather than through a shared local or a ternary. A local or ternary lets CSE keep the selected value in a register and extend it with shifts, while per-arm assignment leaves the value in the cell so the later signed read reloads it with `lh`. Stronger rung. |
| A shift by a runtime count comes out `srlv` where target has `srav`, or the reverse | A register-count shift takes its opcode from the operand's type, so read signedness off that word: `srav`/`sllv` mean a signed operand and `srlv` an unsigned one. Mask the extracted bits and cast at the shift (`(s32)(color & 0x1f) >> count`), because the same body's constant-count extracts stay unsigned and emit `srl`, so decide each shift from its own word |
| One derived value feeding two byte stores shifts logically (`srl`) where target shifts arithmetically (`sra`), size already equal | Hold the shared value in one signed `s32` local for both stores: a `u8` local emits `srl` at equal size, and splitting the quotient from a `u8` mask leaves the count short. Stronger rung. |
| Frame a few bytes short and first diff is a halfword load from a frame slot (`lhu` off `sp`) | That slot's declared width is the lever, and this function's own prologue states it: an `sll`/`sra` pair on an incoming argument register means a signed narrow parameter, and an `lhu` of a stacked argument slot means an unsigned one, so declare those parameters `s16`/`u16` rather than `s32`. Three `s32` spellings differing only in casts and clamp arm order tied 19 insn short at 4 B under, while the narrow declarations matched at the payload's frame size; the casts on the comparisons then measured identical, so drop them. Unchanged score and byte count across such rewrites is the signal that the width, not the spelling, is the residual |
| Two computed narrow values stored to adjacent frame slots and reloaded each iteration (`sh` then `lhu` off `sp`) | Declare them as a narrow array (`s16 v[2]`) rather than scalar locals, which keep the reloads in registers and land 8 B under; the array reached target size and count. Declare the halfword-proven parameters `s16` as well: wide parameters kept the prologue save order and two `addu` operands swapped at that same size until the narrow formals matched the whole body |
| Frame 8 B long with every statement matching, where two halves of one 32-bit position word are read at different offsets | Keep the word one `s32` local and read its upper half through the halfword view (`((u16 *)&w)[1]`). A two-`u16` struct declared for that pair makes each address-taken aggregate take an 8-byte slot where the separate word locals take 4, so the frame came out 8 B long with first diff at the frame size, while the word plus halfword view matched at the payload's own size |
| Fixed-address `lui %hi` register keeps changing | Count `lui`/`addiu` pairs per site before allocation. Building once and copying fixed a register-only plateau spanning tens of matches at equal size. Cast, array and widened-load forms tied. Check other live widths: byte stores alone observed `u32`; narrowing broke 81/84 plateau after thirty variants. Two reads via one pointer 16/21 at target size → named read-modify-write and pointer for reread/guarded store 21. Constant stores need separate named reads; keep one pointer for consecutive byte stores. Shared reads 12/27 or 19/27; further byte split neutral. Subrecord anchor plus neighbour displacement: direct extern members. Outer/current pointers regressed with saved `lui` exchange; initializer swaps only moved it. |
| Early saved `lui` instead of scratch after state load | Declare uninitialized enclosing pointer; assign at guarded site after load. Block-head initializer hoisted `lui`/`addiu`: 142/144 → 144/144 at 576 bytes, same frame. |
| Byte group, constant or strided index | `G[1]` emits `lui v1,%hi`, `addiu v1,v1,%lo+1`, `lbu 0(v1)`. For folded `lui` plus `%lo(X)` and per-store `$at`, bind absolute scalar byte. Independent `%hi`/`%lo` per field: separate `u8` arrays, `index = (u32)row[slot] * STRIDE;` then `D_f0[index]`, `D_f1[index]`. Record view shares base. For one symbol with `D+1`, `D+2` relocations use one byte array; repeat `offset = (u32)row[slot] * STRIDE;` before each `D[offset + 1] -= 1;` where index reloads. Choose per site, not table: shared binding for stride and separate-base reads saved both base and constant (24 insn short, 8 B over); either split matched. One zero-extended read used block base, two signed reads array view. Scalar cells +8 B at `addiu sp`; three splits tied once signedness matched. |
| Two byte loads and a two-part compare where target issues one `lhu` against one constant pairing both values | Bind the pair as a single `u16` extern at the lower address and write the one combined compare. This width belongs to the body, not to the neighbourhood: exact sources on the same address pair may store those bytes separately, and a split-byte spelling reaches the pair in two accesses, so it cannot emit that one halfword load |
| `lh` plus `lhu` replaces `lh` plus register copy | Trace [narrow load sharing](#narrow-load-sharing-and-real-value-reuse), known bits and later definitions. Mirror case: one record halfword target reloads twice needs its own signed word temporary at the second read, since a reused local or an inline cast at the second use folds the pair into one zero-extending load and lands one or 2 insn short with first diff at that load |
| Signed halfword field load feeding a sum stored straight into a narrower cell emits `lhu` where original has `lh` | Bind the signed sum to an `s32` local before the store; the inline expression truncates at the narrower destination, so sign extension is dead and the compiler selects the zero-extending load, while `s16`/`u16` temporaries, a signed destination, volatile views and swapped or cast addends all kept `lhu`. Stronger rung. |
| Byte-cell load hoisted above the record's word stores, extra live registers | Split the record view by access width: [record views](#scratchpad-cells-and-record-views) |
| Wrong access width or a scaled record displacement | Check the pointee type and convert byte offsets to element indices. With a `u16 *`, byte offset `0x0A` is `[5]`, not `[0x0A]`. Index zero hides the scaling error but not an incorrect access width |
| Indirect call copies whole table to frame | Assign named extern to aggregate local, index local. Direct indexing stays in place. GCC 2.7.2 copies initializer temporary (`T handlers[3] = {D_t[0], D_t[1], D_t[2]};`), extra load/store per word, 15/24, 28-byte frame, first diff entry `lui`. Assignment kept cell load before `subu sp`. `src = D_tbl; handlers[i] = src[i];` split bases (+4 B). Aggregate casts, pointer locals, `memcpy` and record extern assignment tied; skip equivalent probes. Size extern to copied prefix only, one word per declared element. `handlers[D_cell[2]]();` matched; earlier cell pointer competed for entry register (`$a2` vs `$v0`, 22/37). |
| Block copy alignment: `lw`/`sw` vs `lwl`/`lwr` and `swl`/`swr` | GCC 2.7.2 uses unaligned pairs for alignment 1. Assign byte-array struct, or alignment-1 typedef per four-byte field, not `u32`. For aligned `lw`/`sw`, byte operands trigger alignment-tested `lwl`/`lwr` and grow by most of block even with `u32 *` argument casts. Assign struct over word-count `u32` row or use `__builtin_memcpy` through `u32 *` locals (target size, first diff past copy). Size to transfer, not stride: `0xA` in `0xC` slot uses `lwl`/`lwr` plus `swl`/`swr`, final two bytes `lb`/`sb`; slot-sized type copies padding. |
| Fixed-pointer aggregate copy, fields correct, 4 B over | Type source local only: `head = (T *)D_table; *(T *)record = *head;`. Cast from `u8 *` at copy, typed head derived from `u8 *`, or typed destination each scored 116 at or above target size. |
| First diff second destination's field run, size equal | Finish each destination (`a_x, a_y, a_z, b_x, b_y, b_z`). Interleaving, reversing whole run or reversing fields per destination all short at target size. Check lifetime before width. |
| Contiguous word group copied between two records: target issues all its loads then all its stores, while the build pairs `lw`/`sw` and lets surrounding arithmetic fill a nearby branch delay slot | Spell the group as one assignment of a struct sized to the copied words (`*(T *)dst = *(T *)src;`): the declared element count sets both runs, so four words emit four loads before four stores. Per-field statements emit a load/store pair per field with load-delay `nop`s. Measured 92/92 with the group's loads issued together |
| Word copy between two named cells: the build materialises the destination base in `$v1` where target keeps `$v0` | Write the copy as one assignment indexing both cells at their offsets (`work[0x08] = src[0x08];`). A local for the read value gave the two bases conflicting quantities and the destination took `$v1`, scored 15/30 at target size, while the direct assignment matched; per-cell locals matched too, so the fault is the shared value quantity rather than the two-cell form |
| Frame/size mismatch | Correct calls/prototypes, address-taken locals, aggregate copies, lifetime and topology; trace unused frame bytes through [orphan stack slots](#orphan-stack-slots), then name repeated scale products (#named-scale-products). With no missing saved register or spill, move an accumulator local's assignment to each original read site in turn: assigned after its last store it left the frame 8 B long, assigned before the earlier reads 4 B short with nineteen instructions lost, and the site between the byte updates and the word store returned target size with nine instructions still differing. Store form waits for that frame: rewriting the separate load/add/store updates as `+=`/`++` measured identical at the long frame and closed those nine once the assignment point was right |
| Frame 8 B short with first diff at the prologue's `sp` immediate, where one cell is reached twice: dereferenced as an argument and taken as the base of a `cell - K` pointer | Bind that cell to one pointer local used at both sites. Inline spellings differing only in failure-block topology both scored 107/118 at 468 bytes against the payload's 472, so the statement shape was not the residual; the shared local matched 118/118 |
| Frame grows with callee-saved registers and a cell store target commits before a call ends up after it in the build | Keep that store at its original place, as an in-place update on the record (`p[n]++`). Carrying the incremented value in a local and storing it after the call keeps the value live across the call: one measured body cost two callee-saved registers and an `0x20`-byte frame (22/32, 144 bytes against 128), while the in-place form let the following argument load fill the load-delay gap and the store fill the call's delay slot. This is the mirror of a `jal` result target stores right after the call, which does take its own local |
| Pointer read hoisted above a call, extra saved register, frame unchanged | Bind the call-derived scaled value to its own local before the pointer read; folding the mask/shift into the later address expression keeps the pointer live across the call. The mirror costs a saved register the same way: a value target recomputes from two cells for sites that each end in a call takes no local, because a named one stays live across those calls and buys a callee-saved register and its frame slot (one `s16` pair scored 50/77 at 336 bytes against target 308, `s32` 49/79, and the recomputed expression at each site matched). A narrowed cell read repeated across lanes splits the same way: a named `s32` of the halfword added a copy and shifted a branch target 4 B over, while the cast at each lane matched. Read target's own separate materialisation before naming either way, per [named scale products](#named-scale-products) |
| Extra callee-saved register whose first diff is the prologue's `sp` immediate, inside a loop that loads a shifted cell word and masks it to a few bits | Declare the local holding that masked word at the width the load yields (`u8`): the `s32`/`u32` spellings kept a loop-invariant constant hoisted into the saved register, measuring 205/234 with the frame 4 B over, while the narrow local dropped the register and recovered 21 instructions at 226/233. Width of a per-iteration local is what decides that hoist, not the mask spelling or the loop form |
| A loop writing paired stores from a masked value hoists the mask and add above the stores, with the body size and saved-register set shifted | Carry the narrowed counter in one local advanced once per pair, compute each masked value at its store, and keep the products inline: narrowing the counter alone regressed. Stronger rung. |
| Narrow read sinks past stores, oversized frame | Capture at target load in cell-width local; publish at late store. Include split explicitly: order permutations cannot express it. Late read 3 insn short, 4 B over at `lui`/`lhu`. For `u32` through byte array, keep both word sites inside narrow run. Earlier read, word before zeros and reordered narrow stores changed count but missed. Byte read between stores and published after second: local matched; mutable runtime field view kept memory access and regressed first diff (stronger rung). |
| A global pointer load feeding a later narrow read sits after an intervening store, adding a `nop` before that read | Put the pointer local's assignment before the store, where target issues it: leaving that load after the store placed its load-delay `nop` beside the dependent byte read (3 insn short, 4 B over target size, first diff the branch target it shifted), while moving the load before the store matched. The store does not fence that independent load; this is statement position, not width or reload spelling. The same position lever governs a branch that tests a bit of a cell word: written after an intervening store (`if (word & 1)`), both that word load and a second load sat immediately before their consumers with unfilled delay `nop`s and no store in the branch delay slot, 8 B over at 48/55, while binding the masked bit to a local above the store, or binding the whole word and testing the local, put each read at target's site and matched |
| Saturating step scale: the capped arm shifts each scaled value left and never reads the step byte, and the build loads that byte above the test | Keep the step's read inside the arm that multiplies by it. A step read before the gate, or held in a local for both arms, gives the capped path a `lbu` target does not issue, so first diff sits on that load rather than on the shift |
| Saved-register group differs at entry while one stack aggregate feeds repeated calls and some of its fields keep a literal | Assign every field at each update, including the fields whose value does not change. Each assignment is that field's definition, so a skipped field drops its literal's liveness, which moves the literal to a caller-saved register and removes its store (one measured partial 61/67 at 244 bytes, first diff at the entry group). Naming those literals as locals measured identical, so the lever is field coverage, not spelling |
| First argument setup of a call passes a frame address (`addiu a0,sp,N`) while the seed builds it from a fixed scratchpad cell | Declare a local buffer at that callee's scratch size and pass each call its own array; two setup calls to the same helper need two distinct arrays at their original frame offsets. A seed using a fixed scratchpad cell scored 108/156 with `first=` on that `addiu`, while the local arrays matched 156/156 at 624 bytes |
| Saved-register group differs at entry with first diff at the save offsets, while the body reads a wide formal only as a halfword | Narrow it once at entry into a local of that width and read that local at every later use. That scored 99/99, while halfword locals placed at only the sites that need the width lost the same entry order at 79/99 |
| Strided row stores whose scale target re-reads from a published byte before the later rows | Keep the computed index in a local for the uses before that reload, and address each later row through the published byte (`D_row[(u32)*scratch * stride] = ...`). Read both ends off target: the store that consumes the register without reloading it, and the `lbu` that precedes the first row which does reload. Count that byte's loads before choosing: where target re-reads it before every row including the first, keep no index local and repeat the scaled subscript at each store, matched beside a body whose byte loads once and takes one `index` local for both of its row lookups |
| Call result stored inside the next call's delay slot | Target stores a `jal` result into its outgoing argument slot right after that call, before the next call's argument setup. Bind the result to a local; nesting the call in the later argument list moves that store into the following `jal` delay slot |
| Store of a call answer plus a mask or add, written through a cell the body reads after that call | Keep only the call in the value local and leave the mask and add in the store expression. A local holding the finished value makes the build emit the mask and add before the cell load: scored 24/27 at target size with that load as first diff, while the raw local, then the cell read, then `(roll & 3) + 0x9F` in the store matched. A pointer local assigned before the call is the other arm of the same choice and hoists the cell load above it, keeping the base in `$s0` at 15/27 and 8 B over |
| A comparison tests a narrowed call result while a later store keeps the wide one | Keep the raw result in its own `s32` local and narrow a second local for the compare, then store the raw one: target narrows into a second register before the comparison, so one narrowed local serving both uses loses that register. With nothing storing the narrowed value the cast at the compare is enough: a body whose narrowed call answer feeds only that compare and reuses the wide local for a second probe of the same call measured exact, so the second local belongs to the narrowed value that is also stored |
| A call result that also fills the stored cell builds the test one polarity off (`beqz` where original `bnez`) and hoists the later store's constant above the first store | Bind the call result to that cell's own local, compare the local, and let both arm constants assign back to it (`s = wait(); if (s == 0) s = 0x0A; else s = 0x14;`). Testing the call inline in the `if` leaves the value in a register the call did not return it in. Arm order alone inverts a test without moving a constant, which separates the two causes. The same arm pair selected by an already-loaded byte needs no value local: read the byte into a local, then write one conditional expression into the cell (`cell = (gate != 0) ? 0x14 : 0xA;`), which matched on the first gate because the load's value and the selected constant keep their own registers. That local's width is not part of the shape: a compare-and-store local with no arithmetic emitted the same `lbu` as `u8` and as `s32` across two exact bodies, so take the sibling's width and spend no variant on it. |
| Set-once flag assigned a literal in several arms and returned as the result; body short of original with first diff inside the dispatch | Declare the flag and the return at the width original stores it (`u8` for a byte store). As `s32` the pair measured 4 B short, because a wide value reuses a constant the dispatch already holds and drops the flag's own `addiu` and store; the byte pair restored both at original size. That width insensitivity belongs to a compared-and-stored local, not a returned literal. A flag set inside a loop and returned after it pays more: as `s32` its assignment folds into the switch's compare constant, one arm takes the compare delay slot and cross-jumps into another arm's tail, measuring 14 instructions and 12 B short at original size, while the `u8` local matched unchanged. Mirror: a flag never stored but masked at its own test (`andi` before a constant select) keeps word width with the mask written at that test, because a byte local makes the mask redundant and build drops it. That is the opposite of the narrow low-byte test, where the written mask folds and the byte conversion emits the `andi`. |
| Arm tests a loaded value and passes it as a call argument; the build reloads the cell for the argument | Give that load its own local, test the local and pass the local. Read the arm's argument register: when it is the register the `sltiu`/compare tested, one load feeds both uses, so the same cell written in the argument list is a second load. Mirror: when the body stores a computed value into a cell and target later reloads that cell for a call argument, pass the cell expression (`*p` or `p->field`) at each call instead of a local holding the pre-store value; the local lets CSE forward and drop the reload, while passing the cell restores it. Stronger rung. |
| `beq`/`bne`, return web or tail merge | Invert branches, early return versus result local, duplicate branch calls |
| One hunk differing only in the register order of a single `beq`/`bne`, with size, count and frame already equal | Reverse the written operands of that compare so the held value is on the left (`value != table[index]`); comparison operands follow the written order, so this swap works where an arithmetic commutative respelling normalizes back. That order also decides where a mask's result lands: when the compared value is a call answer masked at the comparison and the boolean result outlives the next call, put the limit constant on the left (`value = limit > (f() & M);`) so the mask stays in the register `f()` answers in; a left-hand mask, a local holding the unmasked answer and either callee return width each put it in a second register that the call keeps live, and each measured 2 insn short at original size with first diff at the `andi` destination. The same written order decides a call-carrying side: a comparison written `f(...) + K < *(s16 *)(p + n)` sank the halfword load below the `jal` and scored 18/35 at 4 B short, while the load on the left and `f(...) + K` on the right matched, so write the loaded value first and the call expression last |
| One narrow local carries two different cells' byte values and the masked compare emits `andi` into the input register where target writes a separate one | Give each cell its own value local. The shared local is one allocno, so the mask's destination takes the register the other cell's value held; size, count and the test's own spelling stay equal, so the value split is the lever, not another rewrite of the test |
| A byte flag path duplicates its load or store, or a word temporary mirrors the loaded byte before the range test | Keep one byte load and one byte store per path and compare the narrow value itself: a word-only mirror lets combine forward the word copy and drop the equality mask, casting a signed flag to `u32` only at the zero test keeps the mask, and placing the reject branch after the mirror and before the narrow copy keeps the value live for the `sra` delay slot. Stronger rung. |
| A test on the low byte of a value held at halfword width: the compare emits a register copy where original has `andi`, or the mask disappears | Test that value through a byte conversion (`(u8)half != 0xFF`). A written `half & 0xFF` on the promoted halfword scored 204/206 with `move` in place of original's `andi`, an unsigned mask (`half & 0xFFu`) left the mask out at 205, and `(u8)(half & 0xFF)` matched the conversion, so the conversion is the lever and the written mask is redundant or harmful |
| Indexed record hoists saved `la` (`lui`/`addiu`) instead of per-store `lui $at` + `addu $at,$at,index` | Declare record element, index `Table[index].field`. Flat byte stride/addend, `row = &Table[index]`, named offset across fields and `volatile` flat or cast pointer all hoist. For shared target base use byte view plus named offset. Even one masked strided store: flat subscript folded scaled index into materialized base (315/448); named `u32` byte offset restored address but used `$v1` vs `$v0` (416/448); row extern `T[slot][0]` fixed both (446/448, held-out placement row jump-table words remain). |
| Strided entry walk that updates a byte and a wider field of the same entry; the build folds a field address into a third table base and the frame gains a saved register | Form the entry's offset pointer inside the loop so each pass derives it from the table base, and step the wider field before the narrower store. Preheader constants for the two field addresses measured 180->196 bytes with the block's flag pushed into an extra saved register and first diff in the prologue's save group; with the offset pointer formed in the loop but the narrow store written first, the pass derived the wider field's address as its base and held at 41/45 at target size |
| Indexed `addu` operands swapped | Extend address lifetime: `entry = records + index + 2; if (g < *entry)`. Index casts and reversed comparison refold. Keep displacement in load: `p = table + i * STRIDE; ... p[K]`; named scaled index 51/53, folded constant rebuilt base and lost displacement (45/54, 4 B over). Inline five-store run: `buffer + i * 2 + K`, `2 * i` and scaled halfword view index-first; `buffer + (i << 1) + K` matched base-first. Local offsets kept `i * 2`. Row byte run: flattened or inline-cast array typedef 79/81 at equal size/count; `s32` offset lost nine, row pointer lost five (76/81, 8 B under). Single-member struct `rows[slot].member[i]` matched. Value sum, not address: `i + record[0]` matched at target size vs reversed 62/64 (`addu` swap). |
| A field of a second record element read through the first element's base (`v[1].field`, a field-offset macro, or a cast) adds an address instruction at that load | Give the second element its own typed pointer local (`w = v + 1; w->field`), or index the named array directly where one is bound: the offset-on-first-base form rebuilds the element address, while the separate typed pointer matches at target size and count |
| Two bit tests on one word collapse into one combined mask compare | `&&` on two distinct bits lets GCC merge them into `(x & (a\|b)) == a`; write nested `if`s to keep both tests. The merge needs one loaded word: two non-zero tests on different byte fields of a record stay two loads, so keep that conjunction as written |
| Only the jump target and delay slot differ: `andi` replaces an argument `move`, and later calls share a saved index register | Assign the first index early, then reuse its local for both later indexes after each value’s last use. The stronger rung restored the jump and `move` together; either reuse alone regressed |
| An indexed bit test fills the delay slot but the word index shares the address pseudo and displaces an argument register | Keep the raw byte index, form the byte displacement directly, reuse the address for the load and put the loaded word first in the AND. This restored the register without losing the slot on the stronger rung |
| Both arms truncate the same value, then differ only in a constant, and the current build masks once before the branch | Repeat the truncation as its own statement inside each arm (`angle &= 0xFFFF;` then `angle += bias;`). One combined expression lets GCC share the mask across the arms and fill the branch delay slot, which came out 2 insn short with identical memory events; the split arms keep a per-arm `andi` and target's unfilled slot |
| Both arms are calls and the consumer narrows their shared answer, so one extension sits after the join | Cast once around the whole conditional (`f((s16)(gate == K ? a() : b()))`) and leave each arm its own `sll 16`: the single `sra 16` then lands in the consumer's `jal` delay slot, which is original's shape. A cast inside each arm extends both arms and leaves the join bare. The join's own word decides: a narrowing after both arms takes this cast, while a mask or shift the arms apply for themselves stays inside each arm |
| A constant selected into a cell beside a real shared field side effect such as a clear or mask store builds an early store with the opposite branch polarity, puts the shared store in the load delay slot, or preloads the negative constant into another register | Write the conditional directly in the destination store and repeat the real side effect inside each arm before that arm's constant. The compiler still merges the side effect into one shared store, and the arm-local placement stops it from hoisting into the load delay slot, so the loaded value keeps its original register and the branch takes the delay-slot store. A separate local for the selected constant preloads it into a saved register, one shared side effect after a common store hoists it before the branch, side effects written after each arm's assignment match the baseline, and overwriting the tested value with the ternary reverses the two loads. Stronger rung. |
| A shared halfword takes one bit set in one arm and cleared in the other, and target builds that value with `ori` into a register the next branch's delay slot stores | Write both arms as in-place set and clear on that halfword (`rec->status \|= A;` in one, `rec->status &= ~A;` in the other): GCC if-converts the pair into one select with a pre-test store, which is target's single store. A ternary over the two constants keeps the value in a second register and puts first diff on that `ori`'s destination, scored 262/282, so the pair is the spelling; the inverted arm order of the surrounding blocks is a separate axis and neither change substitutes for the other |
| First diff: same value stored to a later byte offset of one record than target's first store, inside a field run the body repeats | One chained assignment over a record's adjacent byte fields emits those stores in reverse of the written order, so write them as separate ascending statements: the chain scored 113/121 with `first=` on the third byte of the first colour run, and the separate form matched on the next gate |
| CSE folds a field store off a local base into an absolute symbol, and size or frame grows | Give each related base its own pointer local and write each offset field through its struct member as a separate statement. Chaining the stores left instructions short at target size; separate typed member stores matched on the stronger rung |
| Two adjacent byte fields of one record swapped in place, target issuing a three-`xor` chain that reloads each cell between the operations | Write the swap as three statements on that byte view (`p[7] ^= p[8]; p[8] ^= p[7]; p[7] ^= p[8];`). A temp-byte swap shortened the walk's read-modify-writes by sixteen instructions and twenty bytes; the chain matched at target size. Two elements of one array object are distinct objects, so the idiom stays defined C89 here |
| Two equality tests on one byte each call the same function with a different constant; the build is 4 B under target with first diff at the outer branch's target | Write a `switch` over that byte with one case per constant in target's test order. Every `if`/`else if` spelling stayed off: the chain and its nested and reversed forms 4 B under, two separate `if`s sixteen over, the disjunction of both tests eight over. The reversed case order kept the size and inverted the second case's test (61/63). Mirror topology: a body whose original negates the second test keeps that nested form instead of the switch, where the chain scored 55/63 4 B under with its then arm holding a jump to the merged call, and `if (a != A) { if (a == B) f(C); } else f(D);` matched. Read which test target negates before choosing between the two forms |
| One helper is called again at each test of a chain, and build issues fewer `jal`s to it than original | Re-issue the call at each site and compare its own result (`p = probe(x, y); if (p == A) ... else { p = probe(x, y); if (p == B) ... }`). Those are successive readings, not one value tested repeatedly, so neither a result local bound once nor a `switch` over one reading matches. The arms need no distinct value to stay apart: where both tests assign the same literal, keep one call and one store per arm, because folding the equal tests into a `\|\|` moves that literal to a join store original does not have |
| Three-term sum one instruction long or late divergence | Test `a + (b + c)`, `(a + b) + c`, `(b + c) + a` before guards, casts or truthiness (neutral). Mirror 1 insn short at last term. Reused product minus constant: `s32` bias per store group. Inline parentheses folded earlier argument `addiu`, lost `move` (8 B short); ungrouped lost nine at target size. `v + bias + shifted` matched; `v + shifted + bias` or `v - bias + shifted` with positive constant lost four to five at late store. Eight inline forms 69–80/87 at equal size. Early `mflo` before final byte-table add: group each load-plus-offset instead of left association. Single bias `(a >> 9) - 0x4000 + p` keeps `addiu` on addend; `(a >> 9) + (p - 0x4000)` folds into product (10 insn short, size equal). `x + step + (u32)((K - width(label)) * 4 + 6)` keeps `6` in inset; signed sum folded onto coordinate (145/146). Word + signed byte + constant: `acc += (s8)delta; acc += K;` matched vs `acc += delta + K` (+4 B, prologue diff). |
| A three-factor product with a constant factor leaves the multiply chain short at target size | Sweep the constant's written position before touching surrounding stores: `a * K * c` matched at target count where `K * c * a` and `(c * K) * a` held 2 insn short, `c * (K * a)`, `a * (c * K)` and `a * (K * c)` fell to 236/264, and a named temporary reached 259 |
| A scaled index added to a promoted halfword base is 2 insn short at target size, first diff a constant `addiu` on the accumulator where target's rides the scaled index | Write the offset as the right operand's own group and the base first (`(s16)((u32)x + (i * STRIDE + K))`): that grouping recovered fourteen instructions and the unsigned cast on the halfword base cleared the last pair, while the signed cast, the same terms as `i * STRIDE + K + x`, and every named-offset form kept the residual - and the hoisted local also left the frame 28 B short |
| A constant base plus a scaled offset is 9 insn short, with first diff at the base load | Keep the base first. Both `PSX_PTR(u32, BASE) + off` and `(u32 *)(BASE + off * 4)` matched. The offset-first form `(u32 *)(off * 4 + BASE)` scored 32/41 and diverged at the base's `lui`/`ori` pair. Test addend order before changing the scale. It also decides the `addu` joining two runtime offset summands where the base folding is already right: writing the scaled product before the constant-scaled index matched at target count, its reversal kept target size with only that `addu`'s operands swapped at each store, naming the index term as a local dropped to 154/164, and putting the product before the base let GCC factor the multiply and come 4 B short. The same addend order can present as a narrow load's destination exchanging with the cell-address register and reversed addition operands rather than a count deficit; swapping the two scaled byte-offset terms inside a fixed-address index restored both registers on a retained partial |
| `(u8 *)rec + (n + 1) * 4` is 1 insn short, with first diff at the step's `sll`/`addiu` pair | Keep the header addition separate from the scaled count. `(u8 *)rec + 4 + n * 4` and the typed element step `rec += n + 1` both matched. The byte view alone does not explain this residual |
| Two operand chains of one subtraction issued in the opposite order, count and size already equal, first diff where one chain's load pair sits where target has the other's shift pair | Name the right operand's biased sum as one `s32` local (`offset = FIELD_REF(u16, p, n) + K;` then `(p[b] << S) - offset`). Binding only the loaded halfword, or both loads as separate temporaries, left the chains free to interleave at the same partial; the named sum fixed the order and matched on the next gate |
| Repeated `sel - K` folds into address, losing `addiu -K` per use | `enemy = sel; enemy -= 3;` then reuse reduced local. Per-field statements 135/144 at target size; inline `s32` and `u32` 134, 4 B under. Copy base: `copied = D_<ADDRESS>; copied -= K;` 23/23, 92 bytes. Six folded forms including pointer and `u32` base 11/23 at 80 bytes, first diff base `lui` temporary. For copy destination capture byte displacement before acting byte load, then name subtracted index for load order. Inlining either shortened body and lost matches (stronger rung). |
| `mult` plus `bgez`/`addiu (N-1)`/`sra log2(N)` | Signed truncation: `product / N`, not bare `sra`. Magic `mult`/`multu` without correction: check unsigned dividend per use. Two divides by same constant can share reciprocal in saved register across call, explaining frame save. `u8` promotes to `int`; unsigned cast or `u32` local selects `multu`. For `andi` after `multu`/`srl`, narrow result, not dividend: `(u8)(count % 5) == 0`, `func((u8)(count / 5) + 4)`, `(u8)(channel / 17) << 5`. Plain byte range can yield bare shift; preserve subtract and result cast in `(u8)((cell - 1) / 2 + K)`. Record distance `multu` plus logical shift: `((u32)((u8*)p - (u8*)base)) / STRIDE`. Typed pointer subtraction signed; opaque byte-array element of proven stride emits signed multiply/shift without `/ STRIDE` or cast. |
| Original shifts one register left and then arithmetic-shifts the same register right, the two counts differing | That pair fuses an extension or truncation with a scale, so write both operations on the value (`(v << 24) >> 21` for a sign-extended byte scaled by eight, `(v * 0x2000) >> 12`, `(v << 6) >> 3`) rather than the net shift, which emits one word where original has two. Exact bodies in unrelated overlays keep the spelling for a helper's angle answer and for a signed byte ordinal, so read a simple value's pair as one expression, not as two statements. When the pair scales a product into a local that later expressions reuse, write it as two statements on that local (`x = (a * b) << 8; x >>= 16;`): one-expression product spellings leave a register mismatch at target size, while the in-place right shift matches |
| Absolute difference `subu`, `bgez`, `negu` | Single-use: `<stdlib.h>` `abs` in `abs(a - K) > L` keeps transient chains beside shared limit (three-test band). Reused: `s32` local, `d = a - b; if (d < 0) d = -d;`. Comparing magnitudes: compute both before tests, separate locals, inline each halfword `<< 16` per guard. Later arm work: `d = d >= 0 ? d : -d;`; mirror `d = d < 0 ? -d : d;` and `if (d < 0) d = -d;` left negation outside, later constant/copy in sign slot, 1 insn short at equal size. Surviving copy: `d = __builtin_abs(d);` emits in-place `bgez`/`nop`/`negu`, blocks later constant. Apply per arm and define shared-tail bound after each guard; shared magnitude or post-join bound can leave slots empty and tail short. Doubled then narrowed: `(__builtin_abs(v) << 17) >> 16` matches `bgez`, slot copy, in-place `negu`, `sll`/`sra`. Split, ternary or `if`/`else` duplicates shifts, branches on copy with empty slot and delays next call constant past join. Separate successively published magnitudes; shared local saves second and adds copy. |
| `andi 1`, `sll 1` and `addiu -1` before one `mult` | The sign is arithmetic, not a select: write `s = (gate & 1) * 2 - 1;` on an `s32` and multiply the scaled value with it (`(u16)(s * (count >> 1))`), so a value the product consumes carries it instead of a branch on the bit |
| Fixed-point constant minus a record word shifted right; count and size near-equal with first diff at the `sra` register pair | Form the difference in `u32` from the raw cell word (`(s32)(CONST - word) >> S`) and keep separate signed `value` and `magnitude` locals with `magnitude = (value >= 0) ? value : -value;`. Thirteen declaration-order, `if`/`else`-value and pointer-local variants stayed at 28/37 at target 148 bytes with that same `sra` first diff, while this shape matched 37/37 and a sibling closed 34/34 on the same shape |
| Boolean result misses the return register; extra return copy | Trace [boolean return expansion](#boolean-return-expansion) before allocation. First verify that the function returns a value. When callers do not consume a result and the reviewed handler table uses `void`, do not invent a return from a constant used only by a store. In one 60-byte handler, value-returning spellings measured 10 or 11/15; the `void` spellings matched 15/15. |
| Boolean flag seeded once from a probe and only ever set to `1` by the later arms | Seed the flag with that probe's own comparison (`hit = (probe(x, y, 0) != -1);`) and let the arms overwrite it, so the call's answer is consumed inline and the flag's initial value is the tested boolean rather than an initialised flag the negative path branches away from. Two targets matched that shape on the first gate with no probe-result local |
| Loop topology | Compare while/do/for/guarded loop/explicit labels; matched goto is not style debt. For displaced induction setup or derived narrow counters, inspect [explicit cursors](#explicit-cursors-and-signed-bounds) |
| Global/BSS offsets | Audit COMMON/section/alignment/order/padding and following symbols |
| Phantom read-only object | Local static constant versus existing shared extern ownership |
| Load uses wrong argument register | Verify callee argument consumption and caller setup before allocator probes: where that load's only consumer is the next call, its destination register is that call's argument number, so write the value in the argument list rather than as a body value that lands in a scratch register. A row byte kept as a body value scored 46/48 with `first=` at that load, and eight statement-order, local-spelling and guard variants held the same 46 until the byte was passed as the callee's third argument and matched on the next gate; a value the arm also tests still needs its own local |
| A call site fills an argument register the callee's own body never reads | Parameter count belongs to the call site, not the callee. Where every call of a callee sets `$a3` while that callee's own lifted body reads three parameters, this caller declares the fourth argument target fill needs and the callee's source keeps the three it reads: measured exact on the first gate, with the callee's own row gating unchanged. Read the fills off the `jal` sites, and keep each list in its own source, since a shared header would carry one and conflict. A parameter's width disagrees the same way: one caller's prototype may declare the pair `s16` while the definition takes `u16`, and each file keeps the width its own body measures, because the call crosses the same low half and the definition re-narrows at entry, so no shared header reconciles the two. A donor's widths are the same blind spot in a clone: the copied body gates exact under either width, so the call site's own argument load is the only evidence and the caller's row is the gate that shows a wrong pick (`lhu` where target has `lh`, 44/46, against 46/46 once the contract came from the caller's prototypes) |
| One small `li` for an argument sits before the address load another argument needs, instead of after it | Hold the value that fills that slot at the width the call consumes: a `u16` local narrowed it and the compiler hoisted the literal over the `lui`/`lw`, while the same body with an `s32` local emitted source order and matched. Argument-list respellings at that call (an extra local, a cast, an extra zero argument) kept the one-instruction swap, so read the residual as the held value's width, not the call's argument list |
| Body at target size and a couple of instructions short, first diff inside the entry block's saved-argument copies, and no loop setup in that block | That offset is the width of a local that only forwards an argument into a narrower store: an `s16` holder for a halfword packet field converts the `s32` argument into a second entry value, and declaring the holder `s32` while the store keeps its cast matched as the single change. A forwarded argument is not a computed accumulator, which does take the store's width, so read whether target computes the value before narrowing it |
| Original stores one cell twice on one path: the same constant, or a second value derived from the first read | Write both stores in original order. The repeat is real bytes: one store leaves build short and puts first diff in that cell's block, while folding the pair into one expression emits one store. That covers a byte original adds a second byte to and then masks back through the same cell, and a counter it stores `+1` into before a guard overwrites it with `+2`. The same non-zero constant written to two different cells costs one materialisation, so that body is one `addiu` under a twin whose two stores carry distinct literals: keep the equal literal in both stores, and read an extra `addiu` before the second store as two unequal source values rather than a shape fault |
| Exactly 4 B over an exact twin whose bodies differ only in the constants they store | A store of zero reads `$zero` and needs no materialisation, while a store of a non-zero constant costs the `addiu` that produces it, so the twin that stores zero is the shorter one by that instruction and the difference is not a shape fault. Read both stored constants before reshaping, and do not recover the bytes by respelling the store |
| Missing reload after store or call | Check aliasing and qualifiers. Reread actual address after shared-state call (e.g. formatter) or through-pointer store possibly aliasing cell (two byte stores). Across store through second symbol's pointer, vary either read via same-address indirect accessor or use separate locals. Shared local loses second `lui`/`lw` pair even within arm. Record casts and `u32` base neutral. If named store proves disjoint and read changes fail, inspect `-da` for missing reference. `PSX_REF(u32, ADDR) = 0;` emits `lui $at` plus `sw %lo`, retaining alias possibility. Use only where no following call already forces reload. Repeated compares: fixed-address arm stores can restore each reload where named stores let CSE retain one. |
| Second read of one byte missing with no store between the two | That pair needs a volatile pointee on the pointer reaching the byte, keeping the record's word fields on plain typed views; see [representation](#representation-and-volatility) |
| A partial shows an extra copied base register before a guard and a pointer load where target indexes, with the loop backedge shifted | Split the access by use: compute the pointer before the guard for the comparison only, index the later append separately, and keep the companion byte offset block-local. Sharing one pointer or offset across both uses links their address phases and moves the backedge; the split matched on the stronger rung |
| Second read of one table element scheduled above an intervening store | Write that read as a scalar dereference through its own pointer local (`p = &row[i]; ... return *p;`): a repeated `row[i]` compiles as an array-element reference, which the pre-reload scheduler lifts above the store, moving the store's constant into another register, while the scalar load stays at its statement. One pointer for both uses measured a 48/49 partial with the `addu` operands exchanged, and one value local folded the pair into one load 4 B short; width, cast and guard respellings held at 46/49 at target size, so the split of uses is the lever, not another local's width |
| A scalar clear run written through one record or array view leaves the size exact but order wrong, with a pre-reload load hoisted above the run | Write each clear as a scalar dereference through a pointer local typed for that field, and capture the base pointer the post-run code uses before the run: neither the scalarized run alone nor the early capture on the old store shape closed the order, and the pair matched only on the stronger rung |
| CSE drops a reload after a clear; recomputing the field address restores the load but shifts registers | Save the store destination, recompute the field address after the clear, then scale the tail index separately and keep the coordinate sum wide until the store. The last two changes together matched on the stronger rung; neither alone matched. |
| Quad or record stores built from a local point array lose a record reload or a recomputed edge term | The array's address escaped to an earlier call, so stores into it may alias the pointer argument and each store through the packet pointer reloads the array: write every record read at its own site (the second read of the record's size halfword after the first point store needs no `volatile`) and leave the repeated edge term (`near - ((s16)w >> 1)` inside the far-edge store) inline, since a scalar local holds it in a register across those stores |
| An indexed load is issued one slot above the load that produces its base, count and size already equal | Split the chain into two statements, base local first and indexed entry second (`base = T[cell]; entry = base + *(u16 *)(arg + OFF);`): one expression over both reads lets the scheduler hoist the dependent load before the base load. Typed record view, `u16 *` view and a hoisted halfword local all measured identical to the unsplit body, so the split is the lever and the load's type is not |
| One extern array covers a run of same-size tables and a later table is reached as `base[i + N]` | Bind that table at its own symbolic address and index it with its own element type (`extern s16 D_A[16][2]; extern s16 D_B[16][2];` then `D_B[i][0]`). The offset form gives both tables one base pseudo and one index quantity: one measured seed spelled the second table as `D_A[i + 16][0]` and held 23/46 with a swapped index-register pair (`move a0,v0` against `move a1,v0`), while the two symbolic rows matched on the next gate. Both addresses are the payload's own immediates, so this is a binding split, not a layout change |
| Fixed run of identical calls whose arguments differ only in a constant | Write each call out with its own literal arguments rather than looping over an argument table: target's run has no latch, and a loop adds the induction, the counter register and the frame bytes target never had. The all-literal run confirms the same rule: a leaf whose whole body is a fixed run of literal calls into one shared callee (verified ABI `s16, s16, u32`) matched exact on the first gate when every call kept its own literal arguments, because the constant argument's `li` fills the call's delay slot and preserves argument order while the leaf frame matches the C call sequence; two exact lifts (22/22 insn, 88 B) share one callee owned by a single source file, and the sibling lane calls it with no new symbol and no shared header |
| GPU `g_PrimCursor` packet size or calls differ | Build in place in target order: `SetDrawMode((DR_MODE *)g_PrimCursor, ...)`, `GpuAppendPrim(ot_index, 0xC)`, `SetPolyFT4((POLY_FT4 *)g_PrimCursor)`, vertex/texture/colour writes, `GpuAppendPrim(ot_index, 0x28)`. Follow local `jal` list: all-`0x80` quad omitted `SetSemiTrans`, translucent siblings added it. Inline page in `SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, GetTPage(0, 0, X, Y), 0)`; repeat helper at `+0x16` if called again, no cached answer. `primitive->x2 = primitive->x0;` for `lhu`/`lbu` reload, not argument recomputation; store live saved values directly. Group by source byte, zeros first (first triangle red/green, then remaining blues); RGB order across three triangles 103/113. Per-vertex `r1`/`g1`/`b1`, `r2`/`g2`/`b2` in `0x1C` require `POLY_G3` even for uniform colour; `POLY_F3` lacks members. `POLY_F4` corners then colour 72/72 at 288 bytes, colour first 64/72, raw `u32` casts in correct order 58/73 and 4 B over. Full vertex plus two half-intensity rim vertices: reuse one `u8` half per channel (246/246, 984 bytes); inline halves 87.23%, 144 B over. |
| Two scaled products of one live value feed stores on both sides of a setup call, 4 B over with first diff inside the store run | Compute both products once into their own locals above that call. Multiplying at each store scored 102/131, and computing the products after the call reproduced that miss, while the hoisted pair matched, so a reused product's phase is set by the call it crosses, not by the store that consumes it |
| Saved pair exchanged or one save missing, 8 B under | Trace deaths, reuse and merged quantities. Follow prologue order for first mentions: state-byte store before coordinate fixed `$s3` vs `$s2`; coordinate in `$s1` reused for literal 1 can hide save. Bind helper result before cell test if called first, not later `&&` operand; check argument-register width. Raw byte and signed consumer need a [value-lifetime](#allocator-sensitive-functions) split. Count preheader words: pointer reuse `move` vs symbol `lui`+`addiu` shifts loop numbering one word. `= &CELL` fixed it. Nonzero counter: separate before pointer setup, not `for` head. Late prologue save: `i = 0;` before scaling, `for (; i < N; i++)`. `s32 phase = 0xA0000;` at declaration 96/117, after pointer locals 117. Incoming copies all start at entry: GCC 2.7.2 weights global references by lifetime; latest consumer took last save. Store early copies before long computation (three-way rotation 54/62 at target size; dropping/retyping local or reordering declarations 54, masking third argument 56). Countdown read `count = WORK; if (--count[9] == 0)` split pointer lifetime, fixed 25/40 where order, aliases, `const`, offsets and qualifiers failed. |
| Two structurally identical blocks call one helper and consume its answer, or publish a value, and target assigns them different registers | Keep one local set per block and do not reuse it across the two blocks: a shared pair made the allocator give both blocks the same two registers and moved ten words, while per-block pairs reproduce each block's own load targets. For a published value, split only the local holding the published value per block: splitting the record or slot-offset local instead measured worse or unchanged. This is a value-lifetime lever; statement order inside each block is unchanged. Stronger rung. |
| Direct store swaps `a1` and `a2` at equal size; halfword limit widens | Pair the store with a limit reload before widening. Together they restored `a1` and `v0`; neither alone matched. |
| Two pointer bases read on both sides of a call exchange registers (`$3`/`$4` where target has `$4`/`$3`) at equal size and count | Split both lifetimes at the call: one local per base before it and a fresh local per base after it. One local per base held across the call keeps each pre-call value live into the join, and the allocator exchanges the two bases there (25/33 at the payload size), while splitting one base alone reallocated the whole body (14/35); swapping the two post-call reads in source order measured that same 25 because the scheduler keeps the emitted load order, so this is a value-lifetime lever, not representation or statement order. The single-base mirror is a post-call global record pointer whose post-call uses take a non-argument register (`a2` where original has `a0`) at several indices: reload it into a fresh local after the call, or read the global directly at those sites, one reload per post-call path. One separate pointer shared by both post-call paths kept the wrong register, while the fresh post-call reload matched on the stronger rung. |
| Guard load/test displaced around a product/store chain | Trace [guard scheduling and value reuse](#guard-scheduling-and-value-reuse) before changing arithmetic |
| Adjacent independent literal stores | Three cells: `li` and `lui $at` hoist between neighbour reload and shift. Ascending cells, literal last matched; emitted order one instruction (four bytes) short. Equal count/size, no dependencies: sweep statement permutations, not emitted offsets (six stores, 720 orders). Repeated literal around another: preserve overlap in distinct registers. Collapsing repeats or crossing zero clears stayed short. |
| Entry block: first diff is the second instruction, a literal store and a following work-object load hoisted above the prologue's `sw ra`, count far short at equal size | Write the table binding before the neighbouring literal store (`handlers = D_table;` then `D_cell = K;`). Literal first let the scheduler lift that store and the load above the frame save; the swapped pair matched at target bytes |
| One output record filled field by field; first diff is where the computation behind a later field group sits | Write the fields in target's store order and place a dependent lookup at the field that consumes it: the lookup and the neighbouring store group share scheduler slots, so moving those writes later merges the lookup into the wrong group. One fill scored 75/81 at 328 bytes with the dependent writes moved after a neighbouring field write, and 81/81 at 324 bytes with them at their own fields |
| Several arms of one `switch` each stall a few instructions on their own store order, and reordering one arm at a time leaves the others unchanged | One body writes an arm's independent stores in the same sequence in every arm, so take the sequence from the arm already measured and write it into all of them. A single arm's reordered sequence scored 499/519; the same sequence written into three arms reached 510 and into the fourth 517, where the last two differing instructions were the reviewed table placement rather than the order |
| Repeated record blocks place a store on different sides of their helper calls | Check each record's original store/call order separately. Moving the store in every block measured 8 B over; changing only the blocks whose original order differed matched. A repeated shape does not prove identical scheduling in every record |
| First diff: a store's `lui` base where the build has the shift or product computing the stored value, and that offset survives every reordering of the block | Target sets that store's base up before computing the value, so store the value back into its cell immediately after the statement that computes it, and let the later copies that read that cell follow in target's order. Keeping that store at the end of the group scored 120/127, moving it among the neighbouring stores without the adjacency 116/127, and computing, storing, then the neighbouring pair reordered matched: the store's position relative to its own computation is the lever, and the pair's order is a second decision that shows only once the first is in place |
| Byte size equal and first diff is the register a later call's argument setup leaves a product in (`mflo` into the neighbouring register) | Assign that product's local above the neighbouring record store. Written between that store and the `+=` that consumes it the same body scored 88/99 at target size; the same local assigned before the store matched, so read this signature as statement position, not as a multiply or argument-order defect |
| Masked byte sum shifted for halfword store and call, `lui` register diff, 4 B under | `u16` sum keeps both shifts and bases. `s32` collapses shifts; second width local, store truncation or `s16 *` view also 4 B short. Single call-derived colour byte local fixed two instructions at target size. Unmasked byte case: capture word before shifts (`s32 dir = work[0xB]; *angle = dir << 9; f((s16)(dir << 9));`) 61/61. Shifted `s16` or `u16` 58; `u8` 52/62, 4 B over; shared `s32` extension 52/61, 4 B under. Store `(u8)` neutral. Narrow argument at call; `s16` formal 47/64. |
| Body short with first diff at the point the loop's running value is established | When that value arrives as a parameter and the body only advances it, advance the parameter in place (`phase += K;`) instead of copying it into a local. Four local forms tied 2 insn short at that same first diff, over both widths (`s32`, `u32`) and either declaration position, with chained and with separate stores, so the copy, not the local's width or position, is the lever. The mirror is a body that stores the incoming value and that value plus a constant: do not advance the parameter there, because the write-back keeps both values live and buys a saved register and frame bytes, while a local holding only the advanced value fuses original's copy and `addiu` into one add. Write each store from the untouched parameter (`p->x0 = x; p->x1 = x + K;`), which matched at original size; original's own copy word tells the two cases apart |
| A run of fixed-offset cell stores original makes once before a loop, spelled through the loop's indexed object | Put them at literal addresses before the loop. Written with the induction subscript each store's address stays loop-relative and costs its own address instruction, so three halfword clears cost three instructions, while the same three written before the loop at literal addresses matched at original size |
| A strided-record loop gains a second address register and loses original's unused frame reservation | Test a cursor anchored at the containing table base, with explicit field offsets. In the measured body, anchoring at the first stored byte kept the base induction variable live and `loop.c` created another address register, as shown in the `-da` dump. The table-base form kept one register and restored original frame. Changing only the fixed-address spelling did not help |
| Body 8 B over at two extra instructions, first diff a drifted branch target, where the source wraps a `for` loop in an `if` retesting the same bound cell | Drop the outer `if (count != 0)` and leave the count test to the `for` head. The guard emits a second test and branch on the same cell (72/76 at 304->312 bytes); the loop alone matched 76/76 at target size |
| A byte counter scaled by a power of two for a byte store comes 4 B short at a branch target, and the build's `sll` has lost the `andi` that masks the counter | Write the stride as a product (`(i * 4) + 1`, `(i & 0xFF) * 4 + 1`), not a shift (`i << 2`, `(u8)i << 2`, `(u16)i << 2`). GCC folded the byte mask away under the shift spellings, while the product spellings kept the `andi` and matched 125/125 at target size |
| A shifted-and-masked condition nibble tested against shifted flags, where CSE masks the flags before the condition's own mask and shift and the result register changes | Bind the extracted nibble to its own `u32` mask local before the AND (`mask = (condition >> 4) & 15;` then `(flags & mask) == (condition & 15)`). Inlining the mask and shift, testing flags first, or moving the flag shift after the condition load kept the same partial; the separate mask restored condition masking, shift order and the result register, matching on the stronger rung |
| Branch delay slot copies one raw input on both paths while the current source clamps or offsets it per arm | Remove the per-arm clamp and assign the shared value before the branch when the delay slot copies the raw input on both paths. Keep both locals at the width their original extensions show; a narrower pair can match target size with the copy or offset still in the wrong registers, and a mixed pair can keep the size miss, so check width pairing after the hoist. The union matched on the stronger rung |
| A loop updates one fixed-address cell through a pointer local and the only mismatch is a constant-load/move order at unchanged size | Bind the cell's address symbolically at its loop use site after the preceding store group (`p = &CELL;`) instead of reusing an outer pointer or deriving it from another local. Reusing the outer pointer, copying it into the loop local, or deriving the address from another local changes the loop's register web; separate symbolic bindings keep the outer and inner base phases apart and restore target constant-load/move order. Stronger rung. |
| Comparing a current byte field with a saved previous byte loses the shared address base and exchanges a branch delay-slot move | Keep the previous value in a local at the field's byte width and compare the promoted full-width values. A direct word symbol binding with a `u32` snapshot and word comparison measured 4 B short with the shared address base gone, while a separate previous-byte local around the pad test lost the delay-slot move; the byte snapshot with full-width comparison restored both. Stronger rung. |
| A byte addition clamped to a cap emits an extra move while the sum stays in one narrowed local | Repeat the addition at the store after the cap test instead of sharing one local or chaining the assignment. A shared typed local, inline test and precomputed sum each let CSE merge the byte extensions, while the recomputed form matched. Stronger rung. |
| A record field freshly assigned from a formal equals that formal and two later destinations compute the same difference from it | Use the field at exactly one destination and the formal at the other. Using either value at both sites loses the repeated subtraction, while either single-site split matched; confirm the field equals the formal on every incoming path. Stronger rung. |
| A loop byte index incremented in place lets CSE reuse its pseudo and drop a copy in a call delay slot | Hold the successor in its own narrow local instead of updating the index in place; the in-place latch lets CSE merge the latch with the index pseudo and delete the delay-slot copy, while the separate byte successor restored it. Keep fixed record offsets as named `s32` locals when the address add operands swap. Stronger rung. |
| A straight-line byte initializer's tail store sits at a large offset from the head base and leaves the body 1 insn short at target size | Advance the byte cursor explicitly to the tail offset and store through the advanced pointer (`p += OFF; *p = 0;`) instead of a constant subscript from the head base; the advance reproduces target address add and keeps the linked store order. When an early shared constant is already CSE'd, move its independent first store earlier and check the linked order. Stronger rung. |
| A word flag assembled from several narrow status loads, where original masks each load separately, leaves the body short | Mask each status load before it joins the word flag; one mask applied to the joined word lets GCC share the mask and drop the per-load `andi`. Stronger rung. |
| A record body emits cursor `addiu` updates and places a companion read before preceding word stores | Address each field at its constant offset from one record base instead of advancing a cursor, and place that read after the preceding word stores; the constant offsets remove the cursor updates and the read position matches the load order. Stronger rung. |
| A pointer load trails a shift and an ordinal byte store, but moving it earlier lets the first coordinate store pass the byte store | Capture the pointer inside each arm before storing the ordinal and read each coordinate triplet at fixed offsets from its record base. Only the pair restored both orders on the stronger rung |
| A near-exact body trades the registers of two locals that share one trailing conversion | Widen one local so both share that conversion; the changed reference counts move GCC's weighted allocation to target register pair, then order the two assignments as target schedules to close the remaining immediate. Stronger rung. |
| Nested conditionals select one of two constants for the same destination store, or a four-corner record's coordinate stores follow declaration order | Collapse the tests into one short-circuit `\|\|` expression (`g == 1 \|\| g == 2 ? A : B`) so both comparisons feed one selection, then write each corner's coordinate stores in the order its source operands are read, X before Y per vertex. The short-circuit form removes the repeated selection and the source operand order places the stores; both were needed to close a retained partial at the stronger rung |
| A guarded record field is decremented after two sibling field stores, and the build assigns the field load and a sibling load to the same register | Write the update as a prefix decrement on the field (`--rec->field;`) in its own statement after both stores. Explicit subtraction or a saved old value moved the field load into the wrong register and lost the load schedule, while the prefix decrement keeps the narrow read-modify-write at its original site and restores it. Stronger rung. |
| A value selected in one branch arm and consumed after the join: size and count already equal, a few instructions differing only in which registers carry that value's neighbours | Declare the selected offset inside each arm instead of once at function scope. One function-wide local is one pseudo spanning both blocks, so GCC 2.7.2 local allocation gives the adjacent temporaries each other's registers; the per-arm declarations restored both swapped pairs at equal size and count, and the `-da` local dump showed the shared pseudo and the dying shift register. A wider scope or a reused index local kept the swap, so this is a value-lifetime lever that closed the partial at rung 3, not a representation or statement-order one. |
| Two cells are updated and republished in turn, and the second update's reload of the first cell is missing | Compute both updates before publishing either: target reads both cells, then stores both. Publishing each field right after its own update lets CSE forward the stored value into the later read and drop target's reload. Where the later stores re-arm a cell through a pointer the body already holds, give the re-arm its own pointer local instead of reusing the main work pointer; that split plus the publication order closed the partial at the value-lifetime rung. |
| Setter calls take their arguments straight from a record, and the body lands short with the argument setup in another order | Stage each argument in its own local before the call, at the width the callee declares, and order those assignments as target's stores show, x then y then width then height for a tile setter. Inline field reads at the argument list let the build fold or reorder the setup and leave the body short; staging the signed dimensions restored target bytes and left only the assignment order, which that stored sequence closed. |

## Sibling seeding and clone proof

Classify before editing. Ledger your own live baseline, never donor scores.
Follow [eligible-condition levers](match-loop.md#eligible-condition-levers) and
[terminal ladder](match-loop.md#terminal-ladder).

| Evidence | Route |
| --- | --- |
| Lifted byte-identical sibling in another target | Clone dry-run. |
| Discriminating immediate unique to this target's binaries | No cross-target twin. Decline without adapter. |
| Identical `asm` twin | Prove equality by payload `cmp`; no source, decline adapter. Seed nearest exact differing only in immediate. |
| Uncarved `bin` twin | No row or extract. Compare words at `address - load` for statement order. |
| Cross-target byte-repeat family, all offsets 0, one full-span instruction count, no macro owner | Whole-function harvest candidate. Record members and support. Exact member represents clone, others supply shape. Membership alone proves no interior window and requires no adapter. |

**Near matches seed shape, not clones.** Copy statement order, operand forms,
offset locals and declarations. Read receiving operator, literals, passed
constants, `sll`/`srl` counts, pointer-cell/record offsets, tests and symbol
bindings from payload. A symbol within one `0x8000` page may differ only in
`%lo`. Mirror siblings follow the same rule.

- Relocated `j`/`jal`: equal span delta on every differing absolute word,
  unchanged relative branches and other words identify one body. An off-delta
  call names another callee. Unequal handler-address shifts: reconstruct and
  verify each address. Relative branch, loop test or tail differences mean
  another walk; use shape and naming only.
- Choose by differing site, not proximity. Combine exact regions (saved state,
  guarded tail) with local literals. For missing operation prefer sibling
  `asm` over partial C that may encode the residual.
- Verify each branch: `beq`/`beq`/`j` suggests two-case `switch`, lone `bne`
  suggests `if`/`else`. Both can coexist in one target. Match shared-call
  arm direction or keep order and use receiving polarity. One inverted site
  blocks clone despite otherwise equal spans. Exported run proves order,
  not guards: zero vs nonzero literal, reread equality vs unsigned bound on
  stored value. Follow local return, store source, adjacent order and any
  added or omitted calls/stores. Frame-only delta: check [orphan stack slots](#orphan-stack-slots)
  for one unused local of missing size.
- Draft with two arities: extra live words can masquerade as parameters even
  at exact bytes. Use exact body's narrow declaration.
- A twin naming this span can seed order, operands and name. Prove each
  cited carrier by payload `cmp` or omit it. Record equality, not mutable
  lift status. Correct contradicted comments and re-gate.

## Control flow

Read delay slots on both paths: a constant can be a comparison operand, not
selected result. Bound probes to ordered, nested or inverted equality;
ungrouped cases; duplicated stores/returns; shared locals or labels. Locals
change allocation. GCC can normalize inversion. Equivalent byte tests `x > K`
and `x >= K + 1` tied; vary arm order or tested value instead.

**Grouping and reach**

- Two hits, one assignment and `li C` in branch slot: disjunction
  (`if (f() == A || f() == B) v = C; else v = D;`). Preserve target call count:
  this spelling retests by calling again on first miss. Repeated assignment
  in `else if` can merge compares instead.
- Byte retested after arm stores: separate `if` statements restore base and
  reload. `switch` or `if`/`else if` evaluates once and skips later tests
  after success (252/312, 32 B short vs 312 at target size).
- Shared range arm with bound live across joins: separate guarded `if` per
  window. Identical bodies cross-jump while each guard rematerializes bound.
- UV stores tie coordinate registers: duplicate all per arm to split CSE.
  Splitting `GetClut` too removed narrow copies and restored frame. Adding
  width first fixed remaining operand order.

**Dispatch topology**

- Shared byte, two `beq` then `j`: `switch (state)` matched. `if`/`else if`
  left arms `0x14` short and shifted table words. Reviewed placement may
  refuse wrong arm addresses even with correct row. Group emitted vs payload
  slots by address and offset (25/31, then four, then seven default slots
  off by one arm's 4 bytes). Correct arm lengths restore ordinary diff.
- Compare tree instead of absolute table: psyq gcc may need denser cases.
  Use payload word count for range; give every value a `case`, even for
  shared tail alone. Listing only active values produced oversized tree and
  one fewer table. Never fill gaps without measured tree: sparse cases with
  no `default` can emit full table, holes targeting post-switch block.

**Clamps and nested guards**

- Lower bound first, upper nested:
  `if (v >= LO) { if (v < HI) x = v; else x = HI; } else x = LO;`.
  Twenty ternary, `&&`, inversion, swap, in-place and copy-first probes
  scored 171–184/187; only nesting matched.
- Separate lower `if`: `v > HI ? HI : v` matched. `v <= HI ? v : HI`,
  `if (v > HI) v = HI;` and `if`/`else if` scored 91–98/160, undersized.
  Nested ternary oversized. After dispatch fix, bind affine sibling from
  same source before clamp. Inline call argument 4 B over, 4 insn short.
- Flag around mode-guarded calls: flag-clear then-block, flag-set trailing
  `else` matched 240 bytes. Mode outermost 28/60, frame 16 B under; two
  early returns 39/60, 12 B under. Range compare and sub-state local tied
  short. Preserve depth and single chain.

If `x + (test ? 10 : 6)` comes out short, add the common bias before the conditional increment.
`x + 6 + (test ? 4 : 0)` matched; `x + (test ? 4 : 0) + 6` stayed 24 B short. Subtracting the complementary increment
from `x + 10` restored size but not bytes. Keep the base wide until the final
conversion.

**Cross-jumping calls.** `if (cond) f(x+A); else f(x+B);` can yield one `jal` where a ternary argument
cannot. Even identical calls can retain separate setup and joins through CSE and
allocation, then merge late. Compare early dumps and final code: separate joins
can kill coordinate sums across packet calls, saving copies and spills. Different
table bases keep separate sites and setup.

- One literal argument: ternary or `if`/`else` assigning a shared local can hoist
  the literal into the load-delay slot and lose the join `j` (2 insn short at
  target size). A shared constant local can also hoist the fall-through literal
  and put `sw $ra` in the branch slot (three short). Selecting `-1` or `0` can
  replace the branch with compare-and-negate. Duplicate the call to retain the
  branch.
- Two constants for one argument: first materialized (`addiu reg,$zero,C`) belongs to false arm,
  other assigned after branch. Mirrored polarity missed three of 52 at equal frame
  and size, starting at default constant.

**Count target stores and loads before choosing a join.** Compare per-arm
operations with per-arm selection and one shared store.

- Shared high half: arm stores to one cell can merge, `lui` in branch slot. Result
  local keeps an extra general register live. For masks feeding a common
  shift/store, duplicate shift (`(f & 6) << 5 | 0x3F` vs `(~f & 6) << 5 | 0x3F`). One shared shift after `if` or
  ternary swapped saves and fell short at equal size.
- Constant vs read-modify-write: even unrelated high halves can merge, losing arm
  load/store (28/39 at target size). Give increment arm its own pointer base to
  retain both stores.
- Same constant in both arms: assign local per arm, store once after join. Join
  literal missed one instruction; arm stores added twelve bytes. For a shared
  test, same arm-local bound fixed constant register (62/65 → 65/65 at target
  size). For ±delta on shared halfword, assign pointer and value in each arm to
  preserve separate base materializations and loads.
- Three-way byte selection: arm stores can merge to one. Selecting a local missed
  at equal size; reusing loaded byte's local first missed at `li`. Read pointer
  base per arm: hoisted read kept three stores (first diff extra store) with
  either constant slot accessor or named cell.
- Identical outer and nested `else` stores can merge late, losing outer store path
  (two short, first diff outer branch to merged block, empty delay slot). Use
  inner result local at store width and assign once after chain; copy coalesces
  during allocation.
- Store-only arms: plain `if`/`else` matched. Ternary selected one value and
  inverted test at equal size. Overwrite of initial constant ten further short.
  With calls, even constants without shared high halves can cross-jump.
  Function-level local, conditional store and separate stores missed under both
  polarities. Nest select inside positive guard ending in `return 1`. Correct order
  leaves branch slot empty; mirror short at same size.

**Arm order and exits.** Start with fall-through as `if` body, branch target as
`else` or continuation after early return. Read opcode, not workload.

- Separate returns reversed: frame and size unchanged, test and target inverted
  (`bnez` vs `beqz`). Without returns, `==` and single store first emitted `beq`
  plus `j` around longer chain, 4 B short. Complement with chain first matched
  `bne`.
- Same constant returns: wrong order inverts test and hoists constant above stores
  at equal size/count. For result in branch slot, end leading guard with `return` and
  let fall-through reach same tail. One `return` after `if`/`else` left `nop` and
  gave stored constant the result register.
- Common tail: inverse order can add `j` (+one instruction, four bytes, equal
  frame). In `else if` chain with distinct tail statements, `j` past chain landing 4
  bytes early and size four short: negating middle test alone matched. Verify
  semantics before changing any test.
- Calls/stores with different constant exits: put work inside `if`, constant arm
  after. Work goes out of line behind `beq`; `j <epilogue>` retains `move $v0,$zero` in slot. Early
  returns vs initialized result change `$v0` lifetime. Result live across calls
  costs saved register and frame bytes. Early `return B;` moved out of line at equal
  `.text` size (`bne` to trailing `move $v0,$zero`).
- Guard returns loop-exit constant: early return needs `bne` plus `j` to shared
  block. Wrap in complement, use `for`, keep constant arm inside. Early return and
  do-while wrap scored 43/52 vs 51/51, 4 B over, frame unchanged.
- Nested `switch` guards returning tail constant: `break` at each exit and one `return`
  after switch let each `break` slot take result copy. Per-site `return C;` scored 116/137
  at target size, first diff loaded register. Keep unrelated early returns; decide
  per exit group.

Per-arm cleanup is the arm merge in the other direction: when every case of a
`switch` ends with the same block and target's failure edge lands past it, write that
block inside each case before its `break`. One copy placed after the switch gives
the default edge a block target never enters, and first diff is that branch's
target, one instruction away, with a re-arm constant then hoisted into the case's
delay slot. The identical per-arm tails cross-jump into the one site target shows,
so the cleanup still emits as one block. Where two switch arms reach the same
guarded tail and target shares one gate accepting either of two constants, repeat
that full two-constant guard in each arm; a partial that gave each arm only the
constant its path appears to use splits the gate and stays short, while the
identical guards cross-jump into target shared block. Where target keeps a call
plus two cell clears inline in every arm, write that tail out per arm and give the
cell those tails share a pointer local of its own, which materialises its address
once instead of per arm. One such body scored 439/448 with its tails merged into
one site and closed at 448 with both changes in place. Share that local only
across arms that address one cell. Where each arm seeds its own record, declare
the index and the pointer inside its own case block, because a function-scope
declaration is one live range across the arms and gcc then answers them with one
register set: a first seed that declared both at function scope scored 555/573
with the record-seeding arms the only differing hunks, summing the address into
`$a0` and holding the store constants in `$v1`/`$v0` where target sums into `$v0`
and keeps them in `$a0`/`$v1`, while the per-arm declarations matched all 573 at
equal size. That is a rung-3 live-range class, not a rung-1 spelling. A pointer
local declared at function scope across disjoint case arms can instead
re-materialise the cell address with an extra `lui` where target stores through
the pointer; declare that pointer inside each arm's case block, and the store
keeps its base and count. The same live-range split applies to sequential passes
in one loop body: a function-scope value temporary shared by two passes pins the
later pass's value to the earlier pass's register and lets the scheduler hoist it,
while declaring each pass's temporary in its own block scope matches at target
size and count. The same split covers sequential guarded call-and-store blocks
too: a scaled row-offset local declared once at function scope scored 102/123
where one declared inside each block, or the scaled product inlined at each store,
matched 123/123. A route switch that shares one offset local across its arms is
that split again: a body already at target size and count stalled on a register
exchange between a pointer and the offset local with the offset in a branch delay
slot, while declaring the offset inside each arm's block, or one local per arm,
matched exact; statement and declaration order shuffles held at the same stall and
folding the offset into the value expression measured lower, so the scope is the
lever. Mirror that at the head of an arm: where target's compare names the
epilogue block, the arm's work is its success path, so write that test as an
arm-leading exit guard (`if (slot == NO_FREE) break;`) and leave the seeding and the arm's tail after it
at the arm's own scope instead of wrapped inside the success branch. The wrapped
form held target size and stayed 1 insn short with first diff at that compare's
target, which pointed inside the arm rather than at the epilogue; the guard-first
form matched at that same size.

The table follows the highest live case, not the number of arms. Where target's
dispatch table is dense over its index and every unused slot names the exit, spell
a `switch` over the live arms alone and let the compiler pad the table to the highest
label, which keeps the bound and each dead slot's target.

GCC loop rotation can move invariants: assigning inside loop body can permit late
hoisting/preheader copies; moving before loop can lose them. A residual that is
one register-to-register copy of a cell address has the arm as its lever: assign
that address inside the arm that stores through it, because one assignment above
the loop puts the copy before the hoisted invariants. Its position inside the arm
is not a lever: pre-store, post-store and block-scoped forms all measured exact.
Keep only measured semantically correct shape; record negative experiments before
trying another shape. Hoisting also reorders whatever sits beside it: a mask the
body re-derives from an argument each iteration belongs at that use, because
assigning it once above the loop moved the neighbouring entry-block masks and
rotated the temporary pool at equal size. A loop-invariant literal or type
constant declared inside the loop body rematerializes per iteration at target
size; declaring it above the loop holds it in a saved register and grows the
frame. A loop body's next-step value is the mirror case: keep the current step in
one local and leave the next-step expression inline at each consumer, because a
local for the next step spans the helper calls that consume the current one and
scored 156/252, both locals with the last vertex on that local scored 178/252, and
the inline-next forms matched 252/252. When a loop's phases derive from a step,
the written arithmetic direction decides the last instructions. After every
ordering permutation of the loop's paired new and old value slots plateaued one or
2 insn short, deriving next, previous or both phases from the step and subtracting
the step from the next value each scored lower, while adding the step to the
current value matched, so a stepped loop that exhausts ordering variants takes the
arithmetic-direction rung next. When target's entry branch carries the loop
index's zeroing in its delay slot, put the `index = 0;` statement before an explicit
`if (count != 0)` guard and keep the body as `do`/`while`: the count is an unrestricted byte,
so the guard is required, and the `do` supplies the latch compare target shows.
That zeroing also matters when the counter feeds a scale before the loop: folding
`index = 0` into the `for` initializer moved first diff to instruction 0 at unchanged
size, while `for`, `do`/`while` and `continue`-per-bound-test spellings of the loop
measured identical, so spend no variant on the loop keyword. That neutrality holds
only while the latch compare is the exit: a counted body whose only exit is a
`break` at the top needs the `for` form, because `do { ... } while (i < N)` re-emits the stop test at the
back edge, measured five instructions and 20 B over target with first diff at that
back edge. For a capped row walk, test the cap first and append the live bound
with `&&` so the last iteration adds no volatile read. If `addiu` biases the wrong
argument, test the guard with a narrowed row offset before adding the base. Prove
the offset fits; the two changes matched together. A constant-bound walk can also
need a top test. With a zero-initialised counter and a nonzero constant bound,
target had no entry branch. The `do`/`while` form peeled the first iteration and
duplicated the body, matching 8/18 at 116 bytes. Both `for` and `while` matched all
18 at target 72 bytes. A terminator walk whose original shares one load between
its top exit test and the byte it stores keeps that test as its own `if (*p == 0) break;` before
the body; the condition spellings (`while (*p)`, `for (; *p; p++)`) rotate the walk so the store's
byte is loaded again after the store and the advance moves before it. Neutrality
also ends where the body closes with a store group that carries a value read: kept
as the `for` increment the counter schedules after that group and matched, while
the same body with `i++` written among those stores measured 3 insn short with
first diff inside the group, and the same two spellings with no read in the group
measured alike. Read the increment's placement before spending a sweep on the
stores. Keep only the counter increment in the `for` clause when the body must
update a stored value first. Putting both updates in the clause, or both in the
body, added one instruction and four bytes. Incrementing the counter in a
`do`/`while` condition also matched. The guard applies with no zeroing in play as
well: when target leaves load-delay `nop`s before the loop's own setup, a plain
`while` hoists that setup into a preheader and fills them, so write an explicit
guard with a `do`/`while` body and keep the bound expression inline in both tests,
while the same shape carrying a declared `end` local scored 125/141. Inline owes
each test target's own load: one exact body read the entry bound through a hoisted
`&cell` local (`if (i < *count)`) and the bottom bound through the map symbol direct (`while (i < D_<ADDRESS>)`), so
spell each test as its own access instead of forcing one form on both. One cell
word narrowed into a stored byte count and reused as a bound keeps both spellings
at once: the stored byte local plus each bound written as the inline mask of the
source word (`count = word & 0x7F;` with `i < (word & 0x7F)`). A bound through the count local scored 46/64 at
240 bytes, an inline mask with no count local 47 at 252, every other count width
or per-arm spelling 43 to 47 at 236 to 252, and that pair 62/64 at target 256
bytes.

A shared test after value-producing arms extends a local across the join. Test
per-arm checks branching to the existing common operation. When that common
statement sits behind a further guard that only some paths reach, write it once at
a `goto` label inside that guard and jump there from each arm's own test, so both
arms share the one store target branches to. For tail-merged stores, express
target subtraction, saturation and capped paths explicitly; retain sentinel exits
and each path's memory effects. Duplicate no calls or volatile reads.

For indexed fields, match target calculation's branch boundary. A partial stride
such as `four = slot << 2` before the branch, completed as `(four + slot) << 6` inside each arm, can preserve
folded field addressing where hoisting the full stride does not. Prove unsigned
range, shifts and equivalence to `slot * 0x140`. Share only until an intervening store/call
can change the index; preserve original post-store rereads. Do not add volatility
to force them.

For preheader or delay-slot order, test block-local initialization or evidenced
[operation-scope placement](#operation-scopes-and-loop-note-dependencies). If a constant loads after the base instead of before it, initialize a byte
local for the store and promote it to a word local for the comparison before
assigning the base.

Write a two-sided range guard as the inclusion conjunction target branches on,
`(x >= lo && x <= hi)`, not the exclusion disjunction `(x < lo || x > hi)`: the exclusion form emits the inverse
test and swaps the arms behind it while size stays equal, so a wrong tail arm
order there is a symptom of the range spelling rather than a second defect. Masks
and a re-typed narrow index on that compared value measured neutral at the same
residue. A conjunction also folds rather than swaps arms when its low bound is
`>= 0`, because that pair is exactly the unsigned bound: GCC emits one `sltiu` and
lands 2 insn short of target's separate sign and magnitude tests, so write each
test as its own early return. Where both tests guard one shared arm that no return
separates, nest them (`if (x >= 0) { if (x < N) ... }`): the conjunction measured nine instructions and 4 B
short with a single `sltiu` where target has `bltz` plus `slti`, its first diff the
register of the `lui` that builds a shared cell the guarded arm writes, and the
nested pair matched at the payload's own size while the compared local's width
measured neutral at that spelling. A `lui` register difference beside one folded
compare is therefore that guard, not the address's build count. A bounded range
whose lower bound target subtracts before a single `sltiu` is that wrapped unsigned
compare, not the two-test conjunction: write `(u32)(x - lo) >= N`, casting at the compare so a
value below `lo` wraps into the reject range. Two signed compares cannot emit the
`addiu`/`sltiu` pair, and the failure arm stays the early return. A conjunction target
does keep is the redundant equality: where it compares a value with the bound
itself before that `sltiu`, write `x != K && x < K`. The equality is implied, yet GCC keeps both
tests as written, and the bound alone matched 1 instruction fewer and emitted 4
bytes fewer at the same seed. A pair of adjacent discrete code values is that same
single compare with `N = 2`, so write `((v + 0x100 - lo) & 0xFF) < 2`: the mask is what keeps the compare
`sltiu`, while a lone code value in the same body stays its own `==` on the byte
cast. The wrapped compare and a disjunction of `==` tests are one spelling only
while the compared value is the byte lvalue itself: the equality run folded into
one `addiu`/`andi`/`sltiu` pair per adjacent run plus the lone code's own compare, so
take whichever the seed shows and owe no probe on the other. A wide local or an
explicit cast folds that surviving `andi 0xFF` away, so the equality run belongs on the
cell: ten variants that read the byte into a `u32`, `s32` or `u8` local all
stayed 4 B short at an unchanged count with first diff at the missing mask, while
the same tests written as repeated reads of the cell matched at target size. An
`andi .,.,0xFF` directly after an `lbu` plus a range check marks that lvalue chain, not a
source mask.

Each exclusion gate keeps its own constant order: where one body tests the same
cell against two code values in two separate gates, read every gate's own
`li`/`addiu` pair instead of copying the other gate's order. Writing both gates in
one order measured short, and correcting only the gate the diff named moved first
diff onto that gate's base register, which was then the body's own residual.

Unrelated reject tests around a block that itself calls are the opposite case:
write them as one conjunction with a single `return 0` after that block. A ladder of
early `return 0`s merges its returns into one block at the first reject position, so
that block takes the slot the accepted block's call needs and the accept arms
swap; measured at unchanged size with first diff inside the reject region. Where
the accepted block calls nothing further, the early-return ladder is what matches.

A guarded dispatcher (`sltiu` bound, table base, one indexed load, `jr`) gives the
dense switch shape directly: one arm per table word, in order, and the arm an
out-of-range index reaches is the default, so that case carries the default's
statements instead of a duplicate block. Count the labels off that bound: a sparse
`case 0:`/`default:` set builds a comparison chain and emits no table, which surfaces as a
reviewed-`.rodata` placement refusal with no instruction count, so a `sltiu N` with no MIN
subtraction and an N-entry table owes labels 0 through N-1. Sparseness alone does
not decide it: a set that declares no `default` and leaves its unpopulated slots
unwritten built the table with nine of 22 slots populated - `sltiu`, scaled load,
`jr`, those slots sharing the return edge - so read target's dispatch before
adding empty labels or a chain. The values below an arm's own case are part of
that dispatch: where target sends two values past a `case 2` arm together, write them
as empty grouped labels on one `break` (`case 0: case 1: break;` before `case 2:`), which gained four
matched instructions at unchanged size, while the same arm as a lone `case 2:` scored
654/686 with the body twenty bytes short. An idle value takes its own empty case
for the same reason: a two-value dispatch whose original compares the dispatched
value itself, then materialises the acting constant and compares again, sends the
first value nowhere, so keep that arm as `case K: break;` rather than dropping it, because an
arm set written as a lone `if (v == K)` compares a materialised constant with `bne` and
loses the direct compare. An arm set whose unmatched values leave through the
shared epilogue needs its own `default: return;` when another arm `break`s into a tail after the
switch: without it those values reach that tail too, and the arms measured 2 insn
short at target size. When one arm falls through into that tail, the gate measures
its placement as well. A table-emitting switch with the tail written after it
fills the unmatched slots with the tail's address, so the refusal is a reviewed
`.rodata` placement naming the slots target points at the epilogue, and a live-range
change in the arms does not move them. Write the tail inside that last arm and
reach it with `goto`, which keeps one copy and measured exact. Such a body's switch
operand is the address-taken byte, read once for the whole body: a direct `switch` on
the named byte scored 51/83 with the frame 8 B over, and an `if`/`else` chain on a
byte copy 41/81 with it short. Label placement is part of that shape: write `default`
first, because with it last the same arms measured 4 insn short at that size, and
a middle `default` with the cases reversed stayed short there too. That placement
belongs to the table form: a sparse `switch` can lay out its comparison chain
differently from the written case order. Keep `default` where target chain needs it:
writing it first added eight bytes, while an `if`/`else if` chain was 12 B short.
Sweep case order when first diff is an arm's branch target. One three-arm order
matched 120/120; the losing orders were 29 to 31 insn short and 28 to 36 B under.
Neither ascending order nor target compare sequence predicted the winning written
order. When a switch returning constants leaves one dispatch branch inverted,
group cases by shared returned value and order the groups by that value: separate
per-case returns in case-label order kept the branch inverted, while the grouped
form matched and restored the shared return edges. Stronger rung. A case that
carries the default's body must be numbered below the cluster's lowest real case,
where it folds into that same bound: numbered inside the cluster it scored 150/143
at 600 bytes against 572, and one above the top 144/143 at 576, while every
below-cluster value probed, zero included, byte-matched, so take one and spend no
variant on which. A comparison chain needs that pair with no bound to fold into:
both labels on one block (`default: case 0:`) emit the body once, as the chain's fall-through
with its first instruction in the last compare's delay slot, which measured exact.
When the first seed already builds to target `.text` size and differs only at
address-bearing words, the source shape is settled; finish the symbol bindings and
the reviewed table placement before probing more C. A table whose entries differ
only in which block each case value reaches is part of that step, because the
reviewed `.rodata` compares entry contents: when reshaping the arms leaves one
differing table word at matching `.text` size, move the case labels and leave the
bodies alone. The dispatch value's own width is part of that placement. A `u8`
mask cast on the loaded mode emits one `andi` target lacks and shifts the emitted
jump table a word later, which the gate reports as a reviewed `.rodata` placement
refusal at target instruction count, so test the loaded value at its own width and
drop the cast. The mirror carries no bound at all: a body that loads a state byte,
scales it by four and adds it to the table base with no `sltiu` in front is one
indexed call on an extern bound at that word, whatever the entry count, so write
no clamp, no bound check and no arms.

A guard whose second operand is a call that reads another cell takes the whole
test as one short-circuit chain (`if (mode != K || wait(cell, id) == 0)`): the second operand keeps that cell's load
and its `jal` on the matching path, where target has them, instead of both landing
before the first test. Two guards on one byte whose misses reach a shared arm take
the same chain, with the work between the tests written inline: as two `if`
statements the first guard branches to the second test, where target branches to
that arm. A query the test asks twice (`f() == 1 || f() == 2`) writes both calls inline, the second
behind the first test; the span's two `jal`s are the evidence that no cached
answer local belongs before it. If the following loop swaps its counter and base
registers, try `i = f(); if (i == 1 ||
(i = f()) == 2)` and reuse `i` for the selected page before resetting it.
Keep the second call conditional.

### Operation scopes and loop-note dependencies

Diagnostic history only. Never introduce a loop to generate compiler notes. The
following pass observations explain rejected shapes, not allowed repairs.

An operation scope can change CSE regions before scheduling. A loop-end note can
end a region, allowing dead-copy cleanup to remove a narrow view that would
otherwise serve later stores. Reconstruct the surviving quantity ties and live
intervals before applying the scope's reference weights.

Use when real initialization has the required lifetime but adjacent call arguments
schedule incorrectly. Keep owning compiler/flags fixed; inspect both scheduling
passes before changing scope placement.

Under this MIPS profile, prologue save RTL enters after reload, before the second
scheduling pass. An entry scope can add save dependencies absent from `.sched` and
hold every save before its first instruction. If saves cluster, inspect the scope
edges in `.sched2` and compare compiler assembly before attributing the order to the
assembler. A counter's save follows where its definition dominates. A loop counter
zeroed below the guard that precedes the loop left its callee-saved `sw` at the
wrong prologue slot at target size (97/99), while moving that initializer above
the guard restored target slot and matched 99/99.

After reload, a scope end can attach to a hard call-argument SET when self-copies
disappear, forcing a calculation before that argument. Keep a promoted argument
separate from its derived offset. Offsets from different record families can use
distinct locals and share a saved register on exclusive arms. A single-definition
offset may then receive the scheduling boost before reload. Inspect the actual
boundary receivers, both schedules and the complete native body.

For a load after a store, capture its complete address before a scope around that
store when target computes the index shift first. Combine can fold the pointer
definition into the later load while leaving the shift before `LOOP_BEG`; a raw index
capture can fold into the later calculation. Inspect both note receivers and
schedules, including neighboring stores. Use only real later dereferences,
preserve memory order, and reject added address operations, copies, accesses or
NOPs before native comparison.

For a scoped multiply, inspect its output after reload. Reload can insert `mflo`
before the loop end, which makes a following load depend on that copy in the
second schedule. Target multiply can precede a load while its result copy follows
it. Check both instructions before accepting the scope boundary.

For a special-register product, inspect preferred and alternate classes after
changing real arithmetic phases. Loop-depth weights can remove a general-register
alternate and make the narrow preferred class eligible for local allocation. If
reload spills that local allocation, it cannot retry it through global allocation
and may create a stack home. Trace output copies after producers separately from
input copies before consumers. Equal producer and consumer depths can restore an
alternate class, but following loop notes can still fence output copies. Check
classes, allocation, notes, frame and both schedules before native comparison. A
reload needed elsewhere in the same block can evict an LO allocation despite
disjoint lifetimes. A general-register alternate does not remove a multiply's
mandatory LO output.

Moving the last statement can make an implicit byte mask receive `LOOP_END` after
reload. A bound reload fenced after that mask can gain a load-delay `nop` even
with unchanged RTL operation counts. Where the same loop test remains valid,
capture its consumed result inside the existing operation scope. The end note may
then attach to the branch, freeing the reload to precede the mask. Verify both
receiver and dependency in `.sched2`, preserve conversions and effects, and compare
complete native output.

In GCC 2.7.2's first schedule, inspect note payloads before interpreting ready
priority. The scheduler removes `REG_DEAD(REG)` notes before adjustment and reconstructs
them after selection. Loop markers use `REG_DEAD(CONST_INT)` and survive that removal. One or two
markers halve priority and skip the birth boost. Moving a scope boundary therefore
changes both dependency edges and priority. Trace the actual receiver and its
surviving notes before predicting instruction order.

Check block heads when tracing a scope across a guard. GCC 2.7.2 skips leading
labels and notes during scheduling. A scope end before the success label can
change reference weights without fencing that path's first instruction.

1. In GCC 2.7.2 `sched.c::sched_analyze_insn`, trace `LOOP_BEG`/`LOOP_END` handling. Loop notes can attach
   dependencies to the next instruction: pending uses/sets gain edges, `reg_pending_sets_all` marks
   every register set, and memory lists flush. An apparent output dependency
   between unrelated arguments may come from this boundary, not ABI or register
   overlap.
2. Reject artificial loop scopes around initializers, loads, stores and calls. The
   following historical observations describe why these hacks can match.

   Move the intact operation scope across a call only when value independence,
   address escapes and every path permit it. Preserve call, volatile and memory
   effects. Initialization needs a real later consumer. Empty scopes, dummy work,
   extra accesses and barrier substitutes remain forbidden. A scope may hold one
   real store rather than an initializer: its `LOOP_END` note flushes the pending
   memory lists, which keeps a following reload of an earlier-read cell after that
   store, with or without an intervening call. Without the scope the bare store
   lets the reload hoist above it or drop into the first load's delay slot; scope
   the store alone, since wrapping the following cell load instead, or both store
   and load, regressed. A readback of a cell the body has just stored is that
   store's mirror with the containment reversed. Target issues the readback before
   a following load, and its pointee has to stay volatile, or CSE forwards the
   stored word and no load remains to order. Scope the readback statement alone,
   with the store and the value's use left outside; a scope that also held the
   store grew the body 4 B over target. The scope also fences first CSE: when two
   adjacent stores carry the same computed right-hand side and target emits the
   computation at both, wrap one store alone so the pass keeps them separate
   (unscoped the merged value scored 300/307 at 4 B under, and `volatile` over the
   stores left a delay-slot `nop` at 301/307). A load group with no store of its
   own takes the same scope for the mirror residual: when the build is 1 insn
   short and first diff is a filled load delay slot, single-definition live loads
   are being raised by the [guard-scheduling](#guard-scheduling-and-value-reuse) boost and sunk past a later store. Wrap the real
   loads in the scope; its `LOOP_END` stays between them and that store and holds them
   before it. Containment is exact, because `LOOP_BEG` is a boundary as well: a load
   target issues before the prologue save group stays outside, with only the group
   that must clear the later store inside. Wrapping that first load with the rest
   moved the saves before it with `nop` in its delay slot and one differing hunk
   at offset 0, the unscoped body fell five instructions further, and the split
   matched. A callee-saved spill is the same boundary: when the body is 1 insn
   short and first diff is the prologue's `sw $ra`, which the build emits after the
   entry stores instead of at the frame adjustment, wrap the first real operation
   - a cell read into its pointer local - in the scope. Its `LOOP_BEG` boundary then
   keeps the spill before that read and of the stores that follow it. The same
   note pins a constant rather than a reload: when block order and size already
   match and one branch delay slot holds `nop` where target loads a literal, wrap
   that literal's real initialization in the scope. Its `LOOP_END` then stays before
   the following cursor reload, so the first scheduling pass cannot move the
   constant above that load and the delay-slot pass fills the empty slot with it.
   A volatile view over the same cursors recovered the block order and still left
   that slot `nop`, and a baseline `.sched2` kept both constants in the body while
   only the delay-slot pass hoisted one, so name the pass from its dump. A
   synthetic `LOOP_END` can also pin an index reset below a call. Keep the reset plain;
   that scheduling trick is prohibited. The boundary closes at the scope's own
   `LOOP_END`, so it must sit past the value's last consumer and not only past its
   definition. A computed value target keeps after two calls that later read it
   stays hoisted when the scope wraps that computation alone, the following stores
   alone, or the following calls alone: those three, and the computation with one
   store, each had the same one-instruction deficit at target size, while one scope around
   the whole dependent group - the computation, its stores and the calls between
   them - matched. Name the pass first: `bin/cc -da` showing the hoist already in `.sched`
   while `.loop`, `.cse` and `.combine` still hold the value after those calls names the
   pre-reload scheduler, so neither statement order nor a narrower scope is the
   lever. The boundary pins the opposite order too: when the one remaining hunk
   shows a later statement's zeroing (`move r,zero`) before two narrowed conversions whose
   results a following block consumes, one scope around those two conversions
   alone clears it, with the zeroing and its conditional left outside. That hunk
   is the scope rung rather than a lifetime question: on a retained
   representation-level partial whose only difference was that hunk, variants that
   reused a consumed local for the flag measured below the partial, and the scope
   matched. If a computation-only scope fixes store order but exchanges locals,
   retain the outer update scope and group the real computations inside it. The
   inner `LOOP_END` can order arithmetic before the first store while the outer one
   keeps stores before the following narrowed comparison during scheduling. Verify
   both receiving instructions, local quantities and final delay slots. The later
   delay-slot pass can move a store past the scheduling boundary.
3. Compare plain initialization, PRE placement and proposed placement through
   `bof3_harness({"action":"lift sweep"})`. Plain form may rematerialize a constant or drop saved registers; another
   placement may retain allocation while freeing argument order. Bind `.sched`/`.sched2`
   to source hashes and verify the dependency change.
4. Check the whole function, frame and readonly bytes with the live gate and
   independent semantic review; freeze during review. Scope necessity or one
   corrected pair alone proves neither admissibility nor exactness. Keep the
   mechanism profile-specific, not proof of original source spelling.

### Explicit cursors and signed bounds

Use when loop accesses match but induction setup, entry guard or bound compare
differs. Diagnose before changing statement order; keep compiler/flags fixed.

1. Bind RTL to source hashes. In GCC 2.7.2, trace `loop.c` strength reduction and
   invariant insertion, then `.sched`/`.sched2`. An index loop can acquire pointer setup
   after another initializer; scheduling may preserve that order. When setup
   instructions fill earlier guard slots out of order, keep the real counter,
   table base and coordinate initializers in their required order in the `for`
   initializer. Moving the counter reset before the guards can retain an extra
   loop-entry test; changing to `do` can alter allocation weights. Trace the
   resulting loop notes and delay-slot output before measuring. Keep every dump
   out of the repository: `cc1 -da`/`-dR` writes `<basename>.*` into the compiler's working
   directory. `-dumpbase` takes a bare base name, so a `/tmp/...` path there does not move
   the files: run the compile from `/tmp`, or move the dumps immediately. Four
   lanes have leaked dumps to the repo root this way.
2. Test an explicit cursor and endpoint. Use `do` only when original control flow
   and the complete input domain prove at least one iteration. Prove start,
   stride, count, final cursor and parallel indices, including exit and `continue`
   paths. Preserve conditional loads, byte truncation and aliases. When a byte
   scan uses a bound counter and an advancing pointer, retain both: put the
   counter increment in the `for` update and the pointer increment at the body's
   end when that matches target branch-delay slots. When that scan's exit is one
   bound-first short-circuit condition carrying a postincremented byte test, write
   it in the `while` head with the source saved in a local. That form closed a
   scan-exit branch residual at target count, while an independent postincrement
   cursor with a guarded `break` split the exit, measured lower and grew the body.
   In a strided-record loop where an optional call sits between two field loads,
   keep the pointer un-incremented across the call and advance it after the guard
   before the second load: the early increment emits its own `addiu`, while the late
   advance folds into the second access's displacement. An increment before the
   first guard or at the first load stayed short at the larger size. Stronger
   rung.
3. If the cursor form loses an original address copy, trace CSE and allocation.
   After deriving accumulator pointers, test reusing the consumed address scalar
   for a real kind value. Preserve every reload; add no dummy use or alias view.
4. Match compare semantics, not just loop length. Pointer `<` may emit `sltu`
   where original cursors use `slt`; `!=` may remove the compare. Test signed
   address casts only after proving target pointer width/conversion, ordered
   endpoints within one signed region, reachable stride progression and no
   wraparound. Re-prove these bounds for relocated copies; never cast solely to
   select an opcode. A wrap test belongs to the compare, not the declaration: when
   target decrements a counter and branches on a signed below-zero result, write
   `(s16)field < 0` and leave a shared unsigned declaration alone, because an unsigned
   compare never reaches the wrap arm and a signed re-declaration re-types every
   sibling handler. A latch that zero-extends the counter with `andi` before an
   unsigned `sltiu` bound is the same placement. The compare reads the counter's low
   byte, so keep the counter wide and write `((u8)i < 10)` at the test. Declare that wide
   value unsigned: a `u8` local or a named masked local folds the `andi` away, and
   a signed wide local emits `slti` for the bound where target has `sltiu`, one
   instruction off. A `u8` induction variable also emitted `andi` and `sltiu` in an
   exact free-record scan. The mask/compare pair alone does not prove a wide
   counter; check every use. A bound sampled from a cell is the same split from
   the other side: read the byte cell into a word local so the entry zero test
   compares the word, and take the byte copy inside the guard for the latch,
   because one narrow local narrows the entry test too and one word local makes
   the latch widen the cell. Both single-width spellings measured short on a body
   of target size; the pair matched.
5. Confirm predicted setup, entry test and compare through `bof3_harness({"action":"lift sweep"})`, then full
   function/readonly-byte gate and independent review. Freeze during review.
   Correct setup alone proves neither semantics nor exactness; this lever does not
   establish original C or universal compiler behavior.

Spell the cursor as one source pointer and let the compiler derive an interior
anchor. A second pointer declared at the record's interior offset added a third
address anchor, an extra literal materialisation and sixteen bytes, while the
exact body keeps the base pointer for the head accesses and reaches the tail group
through the anchor the compiler derives, whose stores then read as negative
displacements. The increment list is order-bearing in the same way: of two
updates, the one that advances the anchor comes first, and the reversed list lost
one instruction at the advance block with size unchanged. Moving the anchor
increment from the `for` clause into the loop body after the exit test matched
32/32 where the paired clause had matched 31/32, at unchanged size. The loss can
land at the loop head instead, with the reversed step rotated in there and dropped
after the last store, and moving the same two steps to trailing `while` statements
reproduces it: the order is the lever and the loop spelling is not. Separate
statements are not order-safe either: at target size a loop-body pair of
independent updates left the counter's `addiu` in a later slot and a zeroed call
argument's `move` hoisted before it across every statement-shape variant that
reached target size, while one comma expression in target order (`phase += 0x80, i++;`) measured
byte-exact. A walk over one pointer whose last store group also feeds a call keeps
that group on the cursor: hold the pre-step address in a second local for the
call, step once more and write the group through `[0]`. Spelled as a
constant-offset element of the earlier pointer (`p[4]`) the group collapsed to a
fresh fixed base (`lui $at` plus a store off it) where target stores off the live
cursor, and that store was first diff, 2 insn short at target size.

An entry zero-count test and the loop after it can share one scaled offset only as
two values: form the product into its own word for the test (`n = group * 5;` then `if (table[n] == 0)`),
and open the loop's offset variable from it below the branch. One offset variable
serving both scored 125/146, and target defines its offset after that test.

## Delay slots and entry copies

- Converted argument value: a value target builds inside one argument's own chain
  stays in that expression. A heading converted at one argument site, hoisted into
  its own local, was scheduled before the later argument loads and scored 172/174
  with first diff at that reorder, while `(u16)(angle + 0x400)` written at the argument matched;
  the same heading read by two calls keeps its local, so the form is per value,
  not per expression class.
- Loop-counter update scheduled above the loop bottom: an `i++` written before the
  loop's last call is hoisted into that call's argument setup, so first diff is a
  `nop` where target has the increment and the body is 8 B short at target count.
  Write the increment after the call, which puts it back at the loop bottom beside
  the exit test. Three representation rungs on the same body left that site
  standing, so read it as statement position before another rewrite.
- Store group across an intervening call: the callee is a scheduling anchor, not
  an ordering fence, so a group written before it lands above it. Three
  independent halfword clears written before the call that computes a neighbouring
  field were scheduled above that call, 6 insn short at the payload's own size;
  moving the surrounding setup instead measured ten short, and the same group
  written after the call matched. Read the side off this span's own emission,
  because a sibling seed may hold that group on the other side of the same call. A
  fixed-address base local across a call is placed the same way: written above the
  call it landed before the call's argument setup, leaving the body 1 insn short
  at target size. Moving the direct address assignment below the call matched,
  while reusing the earlier base local inside the loop regressed at a smaller body
  and introducing an explicit pointer local for the call argument regressed at a
  larger body. Stronger rung.
- Store in a call's own delay slot: a store target emits as that `jal` word's slot
  instruction is the statement written directly before the call. Left at its
  program-order place inside the neighbouring store group it hands the slot to the
  call's argument constant instead, and first diff lands there at target size. If
  a pointer reload separates the value computation from the call, hold that value
  in a local and store it after the reload. In one 212-byte body this preserved
  target call-delay store; inline forms produced both larger and smaller bodies.
  Its mirror is the store target keeps before that same group, the
  volatile-pointee case under [representation and volatility](#representation-and-volatility); the two sit on opposite sides of the group's
  statement order.
- Store in a pointer reload's load-delay slot: stage the stored field in a local,
  put an independent intervening store before the pointer capture, and write the
  staged value after the capture. The pointer reload then lands before the store,
  which fills its load-delay slot; capturing the pointer earlier moves the reload
  and leaves the store out of the slot. Compose it with the nonnegative-first
  magnitude branch, because the capture change alone measured worse and the
  composed pair matched on the stronger rung.
- Same-size branch/`jal`/`j` difference: identify exact instruction, live
  inputs/ outputs, value use after transfer. Try branch inversion, early return,
  independent statement order, one local or pointer hoist. When the pair is two
  neighbouring stores with no call between them, the local has to hold the updated
  value: computing the byte update into a local and storing it from there matched,
  while a copy of the old byte taken only for the test left the pair swapped.
  Where a store of that updated cell follows its neighbour, the update's own add
  belongs above the intervening store and only its write below: computing the add
  after that store scored 173/179 and the same pair written in the reverse order
  measured 172, while the add above the store with its write deferred matched, so
  a count deficit sited at that store is this position, not another width or cast
  rung.
- Original `move tN,aN`/`move vN,aN`: prove lifetime across call/branch or overlapping
  temporary, then local copy at that lifetime with bounded declaration/first-use
  order. A `move` that copies a freshly loaded base into a saved register after a
  store group marks a second local's live-range start: one local serving both the
  store group and the loop base keeps that saved register live from the first
  store on and drops the copy, so load the loop base into its own local after the
  group. Tell the two cases apart at target's own second build: where the loop
  base repeats a `lui`/`addiu` pair, the loop needs `&cell` in its own local; where
  the loop only `move`s the store's register, assign the loop base from the store's
  pointer local instead, because a second `&cell` there builds the address twice and
  measured 4 insn short at target's byte size with that store's `lui` gone. The
  same copy lands on an argument register: with one pointer local spanning an
  earlier store group and the stores that feed a later call's argument, the build
  emitted `move $a0,$a1` and four extra bytes, and giving that second region its own local
  removed both.
- Entry-block save pair inverted (`sw s0` before `sw ra`) with first diff in those
  prologue words: that order is post-reload scheduling of the entry block, not
  prologue emission, because GCC 2.7.2 `save_restore_insns` emits saves high-to-low through
  `emit_insn`. Move the statements the first test competes with: one scored 73/76 body
  also put a zeroing `move` in the dispatch branch's delay slot instead of the
  pre-test one, and reading the cell into a local and zeroing the flag before that
  test moved both at unchanged size and matched, while the flag's
  declaration-initializer form alone measured neutral. If only `ra` and `s8`
  saves swap and the first call saves `a1` in its delay slot, check whether the
  callee overwrites `a1` before use. Correct a proven extra argument in both
  prototype and call.
- Frame mismatch: solve prototype/width/call/aggregate/address-taking first.
- Relocation/load order: owner, symbol form, offset, pointer-cell volatility and
  cache/reload evidence first.

Preinitialization that fills one slot but damages downstream allocation is
rejected. Sole commutative `$at` operand-order residual may survive representation
and compiler-informed clean-C work. Assembler need not canonicalize operand
encoding. Preserve the unresolved result; opt-in work remains untried, not
exhausted.

## Representation and volatility

**Qualify the object that actually changes.** Volatile stores cannot move into
jump delay slots. Never access a volatile object through an unqualified pointer
to fix a slot. Keep qualifier and report partial if necessary. Never add
volatility for scheduling alone. Removing an unjustified qualifier requires
semantic evidence and a reviewed plain view. Check the [memory API](memory-api.md).

- Volatile pointee forces post-store reload. Saturation test reusing stored
  sum indicates plain field. Test then fresh byte decrement can indicate
  volatile byte pointee with independently plain typed word fields still
  interleaved. Narrow volatile load may emit `lbu` plus sign extension vs `lb`.
- Lone field store before group: if order and second group alias both leave
  first diff there, check qualification through field address. Byte-offset
  form tied; no sweep. Narrowing call result instead puts `andi` in call slot.
- Three scaled indices from one selector: plain cell folded reads, direct
  volatile symbol rebuilt `lui`+`lbu` each time. For one `addiu` base and
  repeated `0(base)`, use `volatile u8 *p = &cell;` and `p[0]` per site.
- One byte read despite repeated address formation: reviewed plain storage
  used `u8 *const p = (u8 *)&CELL;` across whole region, header unchanged.
  Partial view or volatile pointee fell short. Keep named volatile cell for
  required post-call reread.
- Base formed after call: early read by symbol, then `u8 *p = &cell;`.
  Local restored frame. Symbol alone 8 B short (`first=` at `sw ra`); local
  across call seven instructions and 4 B short; `volatile` cell 32/65, 24 B
  over. For plain scalar read/write (`u8 *p = &cell; *p = *p + 1;` or
  `if (--*p != 0u)`), bind at target `lui`/`addiu`, possibly before another
  extern store. Both accesses use `0(base)` vs direct folded `lbu`/`sb`.

**Pointer cell vs pointee.** Volatile cell forces pointer reload without
qualifying its target. Record original ordering and count loads per group.

- Shared scratchpad work cell: five exact siblings use `u8* volatile` for
  consecutive handoff stores without calls. Cite them, don't invent barriers
  or extend to other cells. Each target needs its own `@source`-tagged extern
  and map row supported by its bytes. Never copy bindings across targets.
- Another cell written and reread before call: `extern u8 *volatile cell;`
  stopped forwarding into field read (99/111, 16 B under → 111/111).
  A store *through that cell's pointer* can already alias it. Plain named
  accesses then reload per byte clear, even for in-image cells. Stores only
  through another pointer may not: separate locals failed for copied fields,
  `u8* volatile` restored reads. Match sibling handoff pattern, not name.
  Don't change a cell with exact siblings supporting both patterns.
- One load across calls: one local, including later fields. Reverting join
  store to symbol gave 82 instructions/328 bytes vs 81/324, first diff arm.
  Per-store reloads: named accesses, no cached pointer. Start each later
  single-load group with fresh assignment. See [scratchpad cells and record views](#scratchpad-cells-and-record-views).
- Volatile store cursor can keep group loads after prior store while cells
  remain CSE'd. Volatile cells alone restore reads but permit hoisting.
  Each alone short; together restored byte count with store order unresolved.
  First diff cell load despite volatile cursor: inspect cell qualifications.
  Work pointer read before setup store: capture first; check both cell and
  setup store if neither alone preserves order. Later reads plain unless
  evidence requires otherwise.
- Already forced reload after store/call: plain cell lets re-arm constant
  fill next test slot, volatile leaves `nop`. One instruction short there:
  check declaration before scheduling.

Signedness belongs to the use site, not the cell: read it off that site's load.
One byte cell can need `*(s8*)&cell` where target emits `lb` in a branch test and an
unsigned read where another function emits `lbu` on the same address, so a shared
header's `u8` scalar fixes the address without proving the signedness. Declare
the signed view locally at the use that shows `lb`. Width is per target use in
the same way: an address sibling targets declare and access as a `u16` takes a
`u32` extern in the target whose own original compares the whole word, because the
declaration picks the load that compare reads.

Unaligned fields/padding/SDK stack types follow type-application reference. For
pooled member addresses, compare direct access through the existing member with an
initialized pointer local serving one operation. Direct member access can retain
folded offsets where a reused pointer materializes the cell address. If direct
stores to two coordinates leave a `nop` after a pointer reload, try one typed
pointer assigned to each member in turn. Preserve target load order. An array of
rows is that same comparison at a wider scale: a per-column `u8*` row-pointer
local kept the narrowed column in a caller-saved register across the row's draw
call and cost two instructions and eight bytes, while declaring the table with its
own rank and indexing `[col][row]` matched, and re-narrowing the column into an `s16`
local lost nineteen instructions. Let the declaration carry the rank. The ranked
declaration alone is not the whole lever when a local row base replaces the index:
a typed row pointer `u8 (*row)[N]` built from the selector hoisted the base and scored
148/172 at 12 B over target, equal count and size as a byte-typed row base, while
the direct two-index subscript kept the selector in the loop and matched 169/169.
Index the ranked table directly; a second table reached three indices deep keeps
all three ranks in its own declaration. Compare plain and single-execution scopes;
loop notes can change CSE/combine as well as scheduling. Preserve cell/pointee
types, qualifiers, evaluation count, aliases and reloads after stores. Do not
replace the owning aggregate, add cell aliases or qualify accesses solely for
matching. Check the whole function and frame, not the first fixed load.

Match local views to existing storage and consumers. A mutable source view over a
mutable byte table can change read-after-write code generation without adding
volatility. `const` does not imply non-aliasing. A `const volatile` view is a separate
declaration from a mutable `volatile` one: when a partial's view already re-reads its
live fields and a tail of load and store order differences survives, dropping
`const` from both the declaration and the cast leaves every access and store
unchanged and closed that residual at target size, while qualifier probes on the
individual reads measured neutral. A plain cell takes the same drop without any
volatility: where a byte cell's address is rebuilt at each use instead of staying
in a saved register and one constant rides into the prologue, a `const`-qualified
byte cell scored 164/178 at 700/712 bytes in two spellings of that read, while the
unqualified array read at its first element matched at 178/178 and target size, so
the declaration's qualifier is the lever there and the reads keep their own
spelling. A pointer-cell reload after a store may correct an earlier
reconstruction rather than preserve PRE under every alias. Prove original accesses
and final linked bytes; make no universal alias guarantee.

Use established halfword/aggregate views when field widths and consumers support
them. Preserve public constness and ABI unless caller/callee evidence supports a
change. Bitfields require target layout and codegen proof, not guessed packing.
Regroup unsigned address sums through a row/base temporary when original addition
order differs; prove value equivalence and preserve all memory events. Declare
that temporary at the narrower unsigned width when two uses narrow it in opposite
directions. A `u16` row that feeds one unsigned and one signed cast keeps the sum
un-narrowed until each use and matched; the inline spelling stayed a couple of
instructions short, an `s16` temporary that narrows at the assignment measured one
instruction worse again, and an `s32` temporary lost the addition chain.

Pin a reload where target reads it with a typed value local. Reading a cell
straight into the store keeps the load next to that store, while assigning it to a
`u8` local at an earlier statement pins the load at that statement and leaves the
store later, which is the shape a record-arming block shows. That earlier position
is also what lets the store fill a following branch or return delay slot; loading
at the store instead puts the load and its delay `nop` next to it and leaves the
slot empty. A pointer local instead defers the dereference, so choose the local's
type by which side of the load target fixes. The same pin works for a scalar read
from another symbol. When target loads one shared halfword before an unrelated
store and consumes it after a pointer-cell reload, bind it to a `u16` local at
that earlier statement. Spelling that consuming store inline measured 8 bytes
longer with first diff in the entry block, because the compiler then reloads the
pointer cell again for the later stores. Two independent loads keep that order
too: a build 4 B over size whose first diff is the record load before the
pointer-cell reload is a statement-order residual, and issuing the reload first
recovered the size. A local for the record base emitted the same bytes either way, while the
pinning value local stayed load-bearing: inlining it back cost two instructions at
target size. Keep that pin at its own statement: moving the same value's read
above the neighbouring store group scored 56/76, so the intervening store fixes
that one read's place and leaves its neighbours at theirs.

Keep a narrow parameter narrow. Copying an `s16` argument into an `s32` local
moves the sign extension to the entry block, where target converts at each use
site. Read the parameter directly and cast at the use instead. The formal's own
width decides this: a wide parameter cast to `s16` at each use is a different
shape that moved the entry block, frame and size, so declare the narrow formal and
leave the body's uses alone. When no statement extends the value, both widths emit
the same body instructions and differ only in where the entry copy of that
argument lands: the wide formal copied it two slots early and scored 114/116 at
target size with its first diff at +0x14, while the narrow formal placed the copy
after the entry's own literal words. Read a prologue-only deficit at unchanged
size as that signature, and take the width from a sibling that hands the identical
pair to the same callee. A seed's formals are a hypothesis, since the ABI encodes
no width: the surplus reads the same way, where a current-side extra word in that
entry block at target size (`first=+0x0004 [o-/c1]`) is that seed's narrow formal, whose entry
conversion target never issues, so declare it full width and let the halfword
stores truncate - which closed a body that eleven alias, order, cast, mask and
statement variants held at 92/96 or below. Several arguments share that block, and
one mismatched width permutes the whole group. With two narrow formals and one
wide formal whose every use masked it, the copies came out in a different order at
target size, and shapes that left the body alone kept that order. Declaring the
remaining formal narrow, with the matching prototype, restored it. Read a permuted
copy group as the widths of its arguments, not as their statement order. Count the
narrowings of one incoming register: where target narrows it at the prologue and
again at later call sites, the narrowed value did not survive the wide path
between them, so keep the wide formal and let those calls convert again while the
entry-narrowed pair stays in locals for the calls it dominates. The mirror case is
a cast used twice: `(s8)value` in both the call and the comparison lets one conversion
serve both, while reassigning `value = (s8)value;` between them duplicates it.

Where the mask sits, not the parameter's name, decides that width. An original
that masks a byte argument once at entry (`andi $a0,$a0,0xff`) and leaves it alone after has the
wide formal with the mask written into the body: the `u8` formal made GCC mask
per use and left the body 68 B over at 39/60, while `s32` parameters with in-place
`& 0xFF` matched on the next gate. That in-place form belongs to an argument whose
mask is also its last use: with the raw word still live across a call, the mask
rewrites the argument's home register and every address built after it lands a
register lower, so give each extract its own local after the call (`id = arg & 0xFF;`), which
writes the incoming register and leaves the saved copies holding the raw words;
one measured body differed in its masks and in both addresses built after them
under the in-place form and matched on the next sweep with the locals. The mirror
is the call site. A truncation this build emits in a `jal` delay slot that target
lacks means the prototype the body declares for that callee is narrower than
target's, so widen the declared parameter and re-gate. That declaration belongs to
the caller, because the conversion is the caller's: two exact callers of one
helper declared it `u8` and `s32` and each matched its own call-site bytes, so
unifying them into one declaration owes both call sites a fresh gate.

The formal's width decides the exit the same way. When target's tail sign-extends
the return value with `sll`/`sra` of `$v0`, that conversion comes from a narrow
declared return type: an `s32` local returned as `return (s16)local;` folds the cast away and
leaves `j $31` plus `move $2,$4`, 4 B short, and widening the return type to `s32`
reproduces the same loss. Declare the narrow return and return the narrow local
plainly. The call site decides that declaration from the other side: a mask the
build adds to the answer at its assignment, where target carries the whole answer,
means the declared return is narrower than that callee's real one, so declare the
width the site shows - a bare `addu` of the answer into the result register is a
32-bit return - and leave the body's own exit to narrow what it returns. A body
whose returns are all literals has no exit conversion to reproduce, so its
declared width measures nothing: the same two-return body declared `s32`, `s8`
and `u32` kept one shortfall and one first diff, and the arm and constant shape
was the lever. Read the exit before spending a gate on the width.

Mirror the width rule at the assignment: when a narrow callee return feeds a
narrow cell, keep the accumulator local at the cell's width. A clamp result stored
into several byte fields takes those fields' width too, not the `s16` it was
computed from: the wide local measured two instructions and 8 B over with first
diff inside the second clamp group, and the `u8` local left one `andi 0xff` per group.
A wider local converts the return where it is assigned and costs an `sll`/`sra`
pair target does not have, while the narrow local leaves the truncation to the
store. A callee return used as a scaled index is the exception, because nothing
stores it at the narrow width: the `u8` local defers the truncation there, so the
entry block copies the return register and every scaled site masks again (16 B
over, first diff the copy where target masks once), while the same local declared
wide and truncated at that one assignment (`u32 n; n = (u8)claim(slot);`, then scale `n` at each site)
masks once and every site reuses that masked register. The accumulator's width
also picks the load: scaling a signed byte element by a wider value through an
`s8` local made GCC load it `lbu` and widen with `sll`/`sra` before the multiply,
which overshot that body by eight bytes, while a word-wide `s32` local restored
target's single `lb` at target size. Read an `lbu`-plus-widen pair as that
accumulator width rather than the cell's signedness, and set the width by where
target converts: truncation at the store takes the cell's width, widening at the
multiply takes the wider local. A loop-carried accumulator takes the narrow width
too, with the pack written as one truncating assignment (`packed = (u16)((packed << 5) |
component);`) so the copy back
into it stays a real `move`. A wide accumulator emits the same body but lets the
CSE pass after loop optimisation substitute the product word for its later uses,
which rotates the temporary pool at equal size; read that rotation as this width
rather than an allocation residual, and keep the width on the accumulator, since a
second narrow product local measured worse.

A value stored into a byte field takes the field's width for a second reason. When
two such stores take one computed base plus different offsets, halfword locals
keep the second value as an increment of the first, because the store keeps only
the low byte, while word locals let GCC fold both offsets into one base offset and
drop that add. Two `s16` locals scored 119/119, and the same body with `s32`
locals measured 114.

Declare the sum, not its addends. A local holding a published byte plus a signed
byte delta, later passed as a halfword argument and compared, takes `s16` with no
cast at the use. `s32` sums cast at each use built the frame 8 B short with the
entry pair of callee-saved saves missing, and scored 100/138; `s16` delta
temporaries feeding those `s32` sums, and `u8`, `s8` and shift-pair spellings of
the same loads, stayed at that count.

A narrow value built from a difference wants that split one step further: assign
the base constant, subtract in place, then truncate with a self-assignment
(`w = 0x40; w -= limit; w = (u8)w;`). The one-expression `(u8)(0x40 - limit)` and the `& 0xFF` respelling both let GCC fold the
constant and the mask and stayed 2 insn short at target size, and an arm-local
narrow temporary copied into the wide local tied. A store to another cell written
before that staircase closed the remaining pair, while swapping declarations did
not move it.

One argument word that carries a signed cell in its high half and a fraction in
its low half wants that split as well: read the cell out into a narrow local and
mask off the fraction in its own statement, both before the dependent index and
the repack. Respelling that single expression - a cast at each use, a shift-pair
cast, narrower step locals, a by-value struct parameter - stayed short's size or
kept the wrong order, and the split matched at its order and size. A later arm
that tests the same word's low half again needs that word in a second local bound
before the split: one narrow half then claims the word's own register (target
narrows one half in place and the other into a fresh register), so one local that
is both split and tested later has no register left for the test.

### Halfword read-modify-write

Use when a scratch halfword is decremented or advanced and then compared, or when
adjacent fields of one record are updated in a row.

1. Address the field through a plain `s16*` and keep the arithmetic in place: `*half = (s16)(*half + delta);`
   then compare `*half`. The add stays on the zero-extended load, the store
   truncates, and the sign extension happens after the store. That reproduces the
   usual `lhu`, `addiu`, `sh`, `sll`/`sra`, `slti` sequence. For a fixed-address
   extern halfword, test `p = &CELL; value = *p; ...; *p = value;` when first diff is an extra base-building `addiu`
   before a zero-displacement access. This address form improved 9/15 instructions
   and 64 bytes to 15/15 and target 60 bytes in a read/store pair separated by
   another store. Keep the value and statement order fixed while testing the
   address form.
2. When the cell is volatile and target does not reload it, keep the decremented
   value in an `s32` local and cast at both uses: `value = *(volatile u16*)(p + n) - delta; *(volatile s16*)(p + n) = (s16)value;` then `if ((s16)value < limit)`. The store then
   precedes the sign extension. Widening without the comparison cast, or storing
   the uncast value, moves the extension before the store. An `s16` local is
   still wrong: GCC copies it with `move` and emits a register `slt` instead of
   `slti`. A plain cell whose stored value is tested rather than reloaded takes
   that same store-then-extend order, and its local may sit at the cell's own
   width: `u16 half = *p - delta; *p = half; if ((s16)half < limit)` is what an exact handler of that condition wrote, so the volatile
   qualifier and the wider local belong to a cell the body re-reads. An inherited
   partial that retained `volatile` on an ordinary-RAM halfword read-modify-write
   measured a smaller instruction count at a larger frame than target. An `sh`
   in the call's delay slot, no cell re-read, no async access and no competing
   declaration show the qualifier is unjustified; plain `u16` through one local
   pointer cleared it on the stronger rung.
3. When target stalls on its first load, or keeps two cursor registers, read the
   cell again into a second pointer variable placed after the first store. See
   [scratch cursor group variables](#scratch-cursor-group-variables).
4. Update adjacent fields with one in-place read-modify-write each, in target
   store order. Binding every loaded value to a local first measured a partial
   whose first divergence was the first add, because the separate locals let GCC
   hoist all the loads above the whole add chain; the all-in-place form matched on
   the next probe. Once every update is in place, the remaining store positions
   are free: interleaving the countdown store between two updates also matched,
   but that freedom sits between adjacent in-place updates. Where the block
   instead copies a descriptor, advances a field, decrements a counter and then
   decrements-and-tests another, the plain decrement keeps the place target's
   store sequence gives it, before that test: moving it after the test dropped
   nine instructions at target size with first diff inside the block, and moving
   the test earlier cost more. Locals win instead when target groups its own loads
   above its adds: bind both new values and order the two stores so the one the
   slot carries is written last before the test, because a store sitting
   immediately before a test is that slot's own candidate. Both splits are
   measured: a slot holding the tested field's own store writes the other field
   first, while a slot holding the other field's store writes the tested field
   first and leaves the test on its local. Where target's adds sit tells which
   side applies.
5. Confirm with live asm-diff and the whole-function gate before retaining.

A tick statement whose value nothing reads takes none of those forms: write the
compound form (`(*p)--`, `++*p`), because the update then fills the branch delay
slot before the next call's argument setup, while `*p = *p - 1`, `*p -= 1` and a `u16`
value local each measured 1 insn short at unchanged size.

Byte cells take a `u8` accumulator instead: `countdown = (u8)(p[n] - 1); p[n] = countdown; if (countdown == 0)` is the form whose `sb` is
followed by `andi 0xff` and `bnez` on that stored register, with no second load of the
cell. The exact countdown handlers across these overlays keep that shape, so the
truncation, not a reload, supplies the compared value. Where that mask sits picks
the form: a byte update whose mask shapes the stored value stays in place (`p[n] = (p[n] - 1) & 0x1F;`
emits `lbu`, `addiu -1`, `andi 0x1F`, `sb` on one loaded base), while the `sb` an
`andi 0xff` follows is this accumulator, because only the test consumes that mask. The
local itself is not load-bearing: `if (--p[n] == 0)` emits the same `lbu`, `addiu -1`, `sb`,
`andi 0xff` and `bnez` on the stored register. Both spellings reached exact on that
class, so take the one the sibling shows and spend no probe on the other - unless
the same loaded pointer also carries a word update: there the named accumulator
measured a partial at unchanged size with the pointer and that word holding each
other's registers from the first instruction, while the in-place decrement
matched, and rebinding the word's statements, deriving a word view or swapping the
cell spelling all measured that same partial, so remove the accumulator instead. A
volatile pointee is the other exception and keeps the accumulator: a test written
on the cell expression (`if (--*p != 0)`) cannot read the stored register through the
qualifier, so it lands one instruction (four bytes) over, while `v = *p - 1; *p = v;` matched and
left the test on the local. Where that accumulator held the cell advanced by the
word beside it, the store takes the sum: a narrow local filled from the cell and
advanced with `+=` scored 15/24 with first diff at the entry `lui`, while
storing `cell + word` and holding that sum in its own narrow local each matched, and
typed views of the pointer, a wider counter, declaration order and the test's
spelling all repeated that partial. The next group's base read can also affect a
compound update. One body merged its base materialization with the next group's
read and left a `nop` where target loaded that base. Reading the next base into a
pointer local before the store matched; splitting the value loads into typed
locals also matched. Test that base lifetime before changing the accumulator
again. The test's signedness picks that extension: `if ((s8)countdown == 8)` on the same `u8`
accumulator emits `sll`/`sra` of the stored register before the compare, so a
test against a signed-looking channel value takes a cast at the test and leaves
the accumulator `u8`. That cast carries the conversion only against a nonzero
constant. A zero test is sign-agnostic, so `if ((s8)accumulator == 0)` folds back to the `u8` build
and keeps the same one-instruction residual at unchanged size; declare the
accumulator `s8` and store and test it plainly. A cell whose test has its own
load takes the `s8` view on the cell expression at that test instead. An
add-then-test cell takes its spelling from that test: one that re-reads the cell
stays in place (`p[n] += 4; if (p[n] == limit)`), while an unsigned bound on the value just stored takes
the `u8` accumulator. That bound admits the in-place result too: `if ((p[n] += 0x10) == 0x80)` and
`if (++p[n] >= 0x81)` each reached exact on the first gate, so a body seeded from a sibling that
compares its own update owes no accumulator probe. A guard on the value before the
store is neither: when target's `andi` tests the loaded byte while the incremented
byte's `sb` fills the branch delay slot, keep the old value (`old = p[n]++; if ((old & 3) == 0)`) rather than
testing the stored byte. Two exact sources on one overlay differ in nothing else,
so the cell's test decides before either form is probed. A countdown target parks
at a sentinel keeps that sentinel's own test in the same condition: `if (p[n] != K && --p[n] == 0)` emits
the parked-value load and its skip before the decrement, with the stage block
inside that take arm.

### Scratch cursor group variables

Use when a function re-reads or re-derives a base before each store or call group
and the current build keeps one register for all of them, whether that base is a
pointer cell load or a record address computed from a cursor.

1. Read the cell into its own variable at each original reload point. One variable
   reused across groups becomes one global pseudo, and that pseudo conflicts with
   the registers target used across its whole range. The same split applies to
   per-group record temporaries: a cursor shared by two store groups kept both in
   one register and left the block's tail mismatched. Mutually exclusive arms
   split the same way: a record pointer declared once and used by both arms of an
   `if`/`else` stays one quantity, so declare it inside each arm. That split
   made the already-close arm exact at unchanged byte count, while sharing the
   pointer kept that arm mismatched. Arms whose tails are identical need the split
   for a second reason: those tails cross-jump into the one site target keeps only
   while every arm takes its pointer at the same statement position, so moving one
   arm's pointer after its test scored 472/537 and mirroring the other arm's to
   that position closed it at 527/530, where one function-scope pointer for those
   same arms kept them apart at 459. A switch whose arms each test and then write
   one shared byte takes the same split, and there the register class decides it:
   an arm's own pointer dies inside that arm, so it takes a scratch register where
   its last use precedes the arm's call and a saved one where the clear follows,
   while one function-scope pointer for that cell held every arm on the saved
   register. Reading the named cell straight in each arm is not that split: such
   an arm still needs the address held across its own test and clear. Loop
   counters split the same way: one column counter serving two sequential loops
   put both inductions in one register and left the body short, while a distinct
   counter for the second loop matched, and a counter target runs both sequential
   loops through stays one local even when the second loop resets it to its own
   start and bound; reusing one count local across two sequential loops of
   different bounds matched at target size where a separate index for the second
   loop left three instructions differing, so split only the counters whose
   registers differ. Only the reuse is the defect, not the missing variable. A
   group read once before the next reload point emitted the same bytes reached through the
   named cell as through its own variable, so split where two groups share one,
   not every access: routing the leading group through the later group's variable
   merges them into one quantity and hands the leading group the later group's
   register (measured `v1` against `a0` at unchanged size). Two reads of one
   cell inside one statement are separate reload points as well: when target's two
   loads land in different registers, one local serving both arguments of that one
   call is one allocno and gives them one register (measured 9 insn short), while
   the inline named-cell spelling and two distinct locals both matched.
2. Read the allocator dump before changing spelling. `.greg` reports the number of
   global pseudos, each conflict set and the register each pseudo receives.
3. Give the variables distinct names. GCC then keeps separate quantities, so each
   can take the register target used. Renaming one variable in place does not
   split it. Scope is not part of the split: the same second block written as an
   inner scope with shadowed names measured identical to distinct sibling names,
   so scoping owes no variant.
4. Place each reload where target has it. A second read after the first store also
   reproduces a load-delay `nop` that a merged read removes. Ordering against an
   unrelated store is part of that placement: with the cell read written after a
   halfword store the pointer took the register that store writes, its slot stayed
   empty and the load dropped below the store, 8 B long at equal frame; reading
   the cell pointer before the store and deriving the offset after it restored
   target register and both filled slots. Moving the index byte ahead instead of
   the pointer kept the same eight-byte loss, so the value moved early is the cell
   pointer. The other side of that placement is forwarding: a second read of the
   cell written before a store the block also makes is folded into the earlier
   load, so the build is one `lui` short at that read and 4 B over. Put the read
   between the two stores, after the one that would forward it and before the
   store that ends the block, and hold the value that store commits in a
   block-local that dies before the next update. Statement order alone does not
   show which store forwards, so this class goes to the compiler-evidence rung for
   the store its reload depends on, not another ordering sweep.
5. Confirm with live asm-diff. Register choice inside later groups can still
   differ; the dump explains which quantity moved.
6. Count target's groups before naming variables. Splitting groups one at a time
   raised the score at that group's first diff and no further. Once every group
   has its own variable, a remaining tail mismatch is usually a value width on the
   indexed row, not another cursor.

This split also repairs a partial, not only a seed. Once the branch layout
matches, a residual that puts one call group's reload cursor in the neighbouring
register while byte count and frame already agree is this lever, not another arm
spelling. Splitting only the mismatching group emitted the same bytes as splitting every
group, so keep the narrowest split and spend no variants on the rest.

A reload per iteration is not a group. When target interleaves a work-pointer
reload between copies of one record's fields, keep those reads inline on the named
cell and give a value local only to the copy whose store target places later. A
pointer local for that block measured a partial at unchanged size and instruction
order: its reload attached to the preceding field load, and the byte-masked slot
index then took the neighbouring register. Step 1 applies where a reload opens a
store or call group, not between fields of one record. Split by the register
target gives each reload, not by adjacency: reloads it lands in one register stay
one local even with a whole block between them, and reloads it lands in different
registers take one local each, so count groups from those registers rather than
from statement distance.

The walk state itself can be that cell: when target advances a published cursor by
the record stride and re-materialises the cell's load after each call or
iteration, keep the loop on the cell - advance the cell in place and address the
body through it, or read one fresh local from it per iteration - instead of
carrying one pointer local across the loop, which keeps one base and drops those
reloads. When the base comes once from a selector byte and the body then branches
on that same byte each iteration, keep the base in its local and spell the test on
the named cell, because one local for both hoists the test's reload out of the
loop.

### Shared and branch-local cursor loads

Use when the body and size match but a branch target is off by eight bytes, or
when target reuses one cursor load across stores that the current build reloads.

1. When a byte store and the following word stores in target share one cursor
   load, write both through one local pointer. Reading the volatile pointer cell
   directly reloads it for every use, which adds a `lui`/`lw` pair per store.
   The mirror case is a cell target reloads per use with an unfilled load delay:
   keep that access inline through the named cell, because a pointer local placed
   before the neighbouring work raises the load, fills the slot target leaves as
   `nop`, and moves the branch target earlier by one nop per group. One function
   can need both spellings: when target re-materialises the cell for its leading
   statements and then shares one load for a later run, keep those leading
   statements on the named cell and open the single pointer local at target's
   first shared load. The switch is a statement in the body, not a function-wide
   choice. Count the cell's loads for the whole span too: one cell load with the
   pointer's register in the frame's save group means one local across every call,
   which is the spelling even in a family whose other members reload before every
   access. The inverse split needs no local at all: when a guard read and the
   arm's first store share one loaded base while later stores re-read the cell,
   write every access on the named cell and the store's own possible aliasing of
   the cell supplies those later reloads. Once a cell is volatile, the number of
   locals carrying it still decides allocation: one local per read and one local
   for every read each put the first cell load in `$a0` where target has `$v1`
   (27/35 at 8 B under, 21/35 at the payload size), while one local per read group
   matched. Reassigning one local in several groups still shares that local's
   lifetime. Two cell locals shared by three store groups scored 7/32, with first
   diff at the entry `lui`; separate group locals matched. With a volatile
   pointer cell that feeds two store groups, give each group its own pointer
   local. At equal size and count, reusing one local lets CSE redefine the shared
   pseudo before both stores and swap the groups' destination registers, while
   separate captures from the cell keep target destinations. Stronger rung. A low
   score alone therefore does not prove a structural mismatch. Group by the base
   the payload shares, not by access. Split by call, not by block: two blocks with
   no call between them share one cursor local, and giving each its own added a
   redundant `move` into the just-loaded register at 4 B over, while the shared
   local matched.
2. When a reload runs on one arm only, make it the last statement of that arm.
   Written after the `if`, both arms share it and the branch target lands eight
   bytes before the original target. Size stays equal because the instruction count does
   not change; only the target exposes the difference.
3. Judge argument width from the mask. `andi 0xffff` means a `u16` parameter; a cast to
   `s16` emits `sll`/`sra` instead. Widening a shared prototype is safe when
   the existing exact callers still pass whole-number constants. The same
   judgement reads inside a body you are defining: a residual that survives the
   statement-order probes and sits in the argument's own shift or mask chain is
   that parameter's declared width, so narrow the definition to the byte extent
   the shift implies. A literal argument emits the same caller code under either
   width, so a caller TU that still declares it wider is a separate prototype
   alignment, not an obstacle to the narrower definition.
4. For a run of consecutive word clears that shares one cursor load, take a `u32*`
   local and index by word: `words = (u32*)D_x; words[24] = 0u;`. A `u8*` local with byte offsets emits the
   same stores yet blocks the delay-slot fill of the call that follows the run,
   leaving a `nop` where target has the last store.
5. Store a negative byte constant through an `s8*` pointer. `(u8)-100` folds to 156
   and emits `li ...,156` where target has `li ...,-100`. An addend needs the same reading:
   `value - 1` emits `addiu ...,-1` where target's bytes show `addiu ...,0xFF`, and `value + 0xFF` stores the
   same truncated byte with target immediate.

### Scratchpad cells and record views

**Choose per access, not per symbol or sibling.** Count target loads, record
base registers, inspect hi/lo pairs and check the [memory API](memory-api.md).
A map row establishes ownership, not a universal access form. Preserve qualifiers.

| Target address sequence | Candidate and discriminator |
| --- | --- |
| One `lui` plus `ori`, repeated `lw 0(vN)` | Integer constant, CSE across accesses. Zero low half: lone `lui`; symbol still pays `%lo`. A constant accessor can match one read shared by guard and store. |
| `lui 0x1F80` plus `lw 68(vN)` per read | Named pointer-cell extern. `%hi`/`%lo` folds displacement where it fits; otherwise expect `addiu`. `SPAD_PTR_SLOT` built 56 vs 52 bytes (`lui`/`ori` once); extern restored per-read `lui`/`lw`, 13/13. Single reads can match accessor. |
| Same register, reload count and folded `lui`/`lw` | Named cell and `SPAD_PTR_TABLE` at cell word can tie. Verify emitted sequence, keep donor spelling, skip redundant probe. |
| Separate base `addiu v0,v0,OFFSET` vs folded `lbu v0,OFFSET(v0)` | Take address explicitly for byte read-modify-write: `u8 *flags = &D_<ADDRESS>; *flags \|= 1;`. Even without `addiu`, try pointer when next call takes base register as first argument. Symbol rematerialized `$at`, moved argument setup (80.00% for one byte of flag pair); pointer matched. |
| Per-store `lui $at, %hi(sym)` and `sb` | One named extern per cell. For one cell, `cell = cell - 1` folds read into `lui`+`lbu %lo`, restores `$at` for store. Pointer or aggregate can wrongly share base. |
| Shared load/store base, even guard to arm | Pointer local. For byte field of wider declaration, `*(u8*)&cell += 1` kept base; byte extern folded load and rebuilt `$at` for store. Direct second `%lo` in `$at` can block branch-slot store. Use compound form alone; across intervening stores split `\|=` into local read and write through same pointer at target sites. Folded tail short at equal size. |

**Symbol and width checks.**

- Header alias (`#define D_X g_Cell`) can hide symbol behind constant macro.
  For repeated materialization, `#undef` in source and use target-local symbol.
  Unconditional `#undef` at outer body level allowed for ordinary function.
- Mapped pointer: typed `extern` allows `lui $v1,0x1F80` then `lw ...,0x44($v1)`.
  Accessor 18/35, 24/40, 54/64 → symbol 35/35, 40/40, 64/64. Without map
  row, nonvolatile offset local `u32 off = 0x44u;` then
  `PSX_REF(u8 *, SPAD_BASE + off)` per reload scored 28/28 vs literal offset
  hoisted into `$s0` (18/28).
- Second name goes in map alias section; duplicate definition gives
  `address collision`. For second width, byte symbol cast to word
  (`*(s32*)&cell`) can add saved address register, one instruction short.
  `volatile` cast tied. Bind width: rename owning row `CELL_WORD = 0xADDRESS;`,
  declare word `extern` beside byte one, use plain symbol. Splat rejects
  `CELL_WORD = CELL;` (`splat requires <name> = 0xADDRESS;`).

**Call boundaries.** A constant accessor can keep an address across `jal`,
costing save/restore and frame bytes. Named cells can share bases until a call
or aliasing store separates reads. Distinguish address lifetime from value lifetime.

- Extra save and eight frame bytes with identical accesses: check shared base
  before orphan slots. `0x20` vs `0x10` or `0x18`, first diff `addiu sp,sp,-32`:
  inline single-use store to delay load until after call. For reads on both
  sides use `extern u8 *D_<ADDRESS>` at each access. Examples: +2 instructions,
  +8 code bytes, first diff instruction 0 (target loads before frame setup);
  15/23, 92 → 108 bytes with accessor. Named reloads matched both.
- Even two accesses *before* consuming call can move frame setup above loads
  at equal size, first diff instruction 0. Shared base trades first
  `lui`+`ori`+`lw 0(base)` and second `lw 0(base)` against two pairs, but can
  cache address in argument register. Many accesses after one `jal`: 35/66,
  `sw s0,16(sp)` instead of cell materialization. Inline and per-group locals
  tied; test symbol first. Already named but save group short: split locals
  per post-alias group.
- Two adjacent field arrays at one scale can keep two bases across a call,
  costing an extra save even without apparent use. One row struct with field
  displacements over same bytes needs one base. Also check a small literal
  stored before and after call: target can save constant, not pointer. Keep
  literal at each store.
- Equal frame/count, only reload register wrong: split pre/post locals
  (`lui $s0,$1F80` → `lui $v1,$1F80`) or keep pre-call local and test named
  cell after call (`$v1` → `$v0`). Check volatility: `volatile` symbol put
  post-call base in `$a0` vs `$v1` (31 or 32/40 across three arrangements).
  Plain `slots = SPAD_PTR_TABLE(u8)` before call with `slots[N]` after matched.
  Never drop required qualifiers.
- Saved base, fresh byte per call: one `u8 *` to symbol. Direct expressions
  repeat `lui %hi`/`lbu %lo`. For pointer cells use `T **cell =
&sym;` and `*cell` each time, including outside scratchpad
  (`u8 **cell = &D_<ADDRESS>;`, `f(*cell, ...)`). Direct `%hi`/`%lo` per load
  can lose one saved word, first diff `sw ra` displacement. Value locals
  (`T *p = sym;`, `u8 *p = D_<ADDRESS>`) miss callee republication.
- Destination passed to callee then read back: `screen = &cell;`, pass and
  read through same local. Read-only neighbour can remain a symbol. Mere
  promoted-value retyping (`u16 row = y;`) folded away.

**Reload groups and publication.**

- Keep every publish and restore when parking a record; reread after restore.
  Between publish and call, use published pointer local for field store in
  call slot. After call, reread named cell: callee may have changed record.
  A local read-modify-write can itself alias cell; inspect later `lui`/`lw`
  pairs. One arm may need repeated pointer-local reads, another direct symbol
  indexing. Never unify by sibling convention.
- Per-width `u16 *`/`u8 *` or per-group local can hide reloads. Cast/index
  named cell at each required read. Fresh `u8 *` per access scored 46/78 at
  target size, first diff load `lui`; inline indexing matched. Conversely,
  reassigning one local creates one allocno: 34/43 at entry `lui` vs `$a1`
  then `$a0`; separate locals or inline matched. Three published reads:
  35/38 → 38/38 with separate locals at equal size.
- Post-alias groups: `step = D_1F800044;` per group loads `$v0`, then copies
  to group register. Shared local loaded directly into later register,
  40/50 at 196 bytes, first diff load. Place assignment at target load,
  not first use: fourth read can precede third group's word store through
  older local. Single access: index fresh pointer directly; extra work copy
  moved base (stronger rung).
- Field passed to callee: inline cell expression can keep base out of argument
  register. Reused narrow local, two narrow locals and wide local narrowed at
  call all 21/27, first diff base `lui`; inline 27/27. Across intervening store
  a pointer copy can instead advance base into preceding delay slot, saving two
  instructions. One base for guard load, store and re-arm can keep re-arm
  constant in both branch slots.
- Two entry-live cells saved together: both named or both pointers in target
  save order. Mixed spelling or reversed locals scored 26/37, `first=` at
  prologue save exchange; entry materialization numbers pair.

**Store groups and array elements.**

- One live base plus offsets: cast from that pointer for three halfwords
  (`*(u16 *)base`, `*(u16 *)((u8 *)base + 8)`). Separate fixed address adds
  `lui $at` pair and shifts block. Far member may derive from neighbouring
  vertex instead. Word indexing 39/48, four bytes short; shared word temporary
  33/48 at target size; `u8 *` with `*(u32 *)(p + offset)` matched.
- Base formed after earlier calls: cast lvalues on named cell retained
  displacements and timing. Pointer assignment folded offsets; initializer
  or per-arm assignment hoisted load above first call. Eight order variants
  tied. At correct bases and size but reversed stores, move feeding assignment
  between stores: fixed six instructions where shared base did not.
- Separate bases per adjacent byte: preserve each `lui $at` and `%lo`. Read
  receiving span's store order even with twin seed; swapping adjacent tail
  stores fixed two instructions starting at source load. Within a width, use
  store order and constant rematerializations. Mixed widths: `sh` pair can
  precede earlier `sb` statements. Follow byte sequence and constants; order
  compound assignments by operand loads, not resulting stores.
- Constant subscripts and first diff `lui` register at equal size: index
  `extern u16 D_<ADDRESS>[]` directly. Typed pointer failed across declaration
  and statement orders; `SPAD_ADDR` and explicit address-of subscript regressed.
  Sharing array base across stores and call arguments: 83/85, four bytes over,
  first diff first store. Direct extern at each site matched.
- Adjacent halfwords in loop: derive `p2 = p + 1;` beside base. `p[1]`, cast
  on symbol, symbol alone and byte cast all eight bytes over, first diff
  neighbour materialization.
- Unrolled strided repeat without latch: advance only field with shared base.
  Other words rebuild `$at` independently
  (`p = D_t; *p = K; *PSX_PTR(s32, ADDR) = K2; p += 8;`). Keep unrolled; omit
  unwritten fields. Whole-record pointer shares too much.

Give a work record a word-typed view before chasing pointer roles. A typed pointer
over the same storage fixes which value the pointer holds and where the second
cell load lands; a byte view leaves both ambiguous, so the gap shows up as a
displaced load rather than a wrong one. Check target access order before widening
the view. That type also picks the register the live pointer gets: over one group
of member updates, inline byte offsets scored 42/49 because the `sb` forces a
second cell load, a flat `u8 *` local 41/49 because the pointer lands in `$a0`
rather than `$v1`, and a struct local over the evidenced offsets 49/49, its
members keeping target's `lbu`/`sb` then `lhu`/`sh` order. It pays for a
group sharing one live pointer, so the single-store case below still keeps its
cast inline.

A displaced store/load pair that keeps its score and its first diff through
reorder variants is the representation, not an ordering residual: give each
accessed field of the record a typed member over its evidenced offset with the
unknown gaps padded, and keep the separately loaded fixed cell on its own local. A
member access does not enter the `sched.c` `true_dependence` test against a standalone fixed
cell, so the pair orders against it where two pointer expressions cannot. A typed
member view also changed address-computation order around a fixed-address table
read. Cast stores through a byte pointer left the next index's final `addu` after
the scaled table load. Member stores put it before the load and matched;
statement-order variants alone did not close the mismatch. The mirror reads the
other way: when a representation change agrees the value registers and leaves the
same first offset, the group's statement order is still owed - a word-typed view
of the moving words moved 59 to 62/66 with `first=` at the same offset, and only the
group written in the image's store order (both word decays, then both
integrations, then the byte decay through the derived view) matched, so a fixed
register is not closure. Measured negatives: reading that cell earlier, binding
its value to a local, moving its read-modify-write above the record's pointer
stores, and one pointer local serving both bases each kept first diff or lost
instructions. A single store can carry that need with no other member: an inline
one-field struct cast at that store reproduced target's cursor-load order where
the same store through an array element left that load early, and a struct pointer
declared for the one store scored 189/203 with a 12-byte larger frame and first
diff in the prologue, so keep the cast inline and give it no pointer lifetime.

Split record views by access width, not only by type. When word-pair updates match
but a byte cell's load is hoisted above them, keep the word pairs on one
word-typed pointer and reach that byte through a `u8*` derived from it: `words[13] += words[3]; ((u8 *)words)[9]++; words[14] += words[4];`.
Correct store order alone still hoisted the byte load and kept extra live
registers; the split view closed it, so this drift needs the wider representation
change rather than another reorder. The same accesses read through signed words
emit identical bytes, so signedness is not that lever. The split can also sit
inside one store run: a byte store target makes through the copy group's base
stays on the derived view, and the next store to that record re-reads the named
cell, because a store through the derived pointer may alias the cell. Two exact
bodies reached a byte cell through the derived view at the end of the word copy
and the following byte store of that same record through the named cell; writing
both on the local gives both stores one base and drops that reload. Two adjacent
word updates through one word-typed view also serialise through one `$v0`, as
target's do, while the same negations written at byte offsets let the scheduler
pair them into `$v0`/`$v1`, scored 44/50. A halfword store off a `u8 *` cursor
answers the other way: through a byte-offset `u16` cast it moved before the next
pointer load and left one unfilled load-delay slot per group, while a `u16` index
view of that same base kept the slot and matched, so measure this spelling per
body rather than carrying the word-store result across. A strided record's
halfword load went the other way: a `u8[]` byte view with an `s32` byte-offset
local and a cast at the load (`*(s16 *)&table[offset]`) matched at target size, while indexing an
`s16[]` element view at the halved element stride scored 75/98 and 16 B over with
the same hoisted table base.

An SDK packet is the same choice with the opposite answer, because there the typed
member spelling is what displaces the store. Where a libgfx packet body already
matches count and size and one texturing store lands three slots late, write the
packet through a flat `u8 *` with byte offsets: member stores kept the
texture-page `sh` late at 118/119, inlining the mask at one site or giving that
word its own `u16` temporary tied, and assigning the masked value above the
primitive load regressed to 115/119 and 4 B under, while the byte-offset form
matched with the mask's value consumed where target stores it. That lever is about
position, not displacement. A packet store that lands at a different offset
instead of late (`sh s6,16(s0)` where target has `12(s0)`) is the declaration's field
layout, not the statement: a clone written through the SDK primitive's members
scored 59/61 that way, and the seed's own `0x10`-byte struct with its two packet
members at `0xC`/`0xE` matched 61/61.

A scratchpad block target addresses through one base register is one object, not
one extern per cell: declare a struct over the whole block at the block's own
origin, take each member's width from target's own load width, and cast at the
member it loads signed. GCC 2.7.2 then forms the base at the cell the body
addresses most and writes the others as displacements from it, plus a second base
at the origin when some cells are cheaper from there, which per-cell externs
cannot produce.

When a fixed-address cell is seeded once before a loop and then read through it,
seed through one pointer local and alias a second pointer local to it after the
seed stores (`cells = radius;`). One pointer for both exchanged the cell base with the loop
counter and left the body 4 B short at 119/138 and 548 bytes against target 552
bytes. Writing the seed through the fixed-address cell left the seed store's
addressing short at target size, 134/138. The two locals with the repeated literal
`1` in one narrow local matched 138/138.

### Signed table index feeding a scaled offset

When a signed table load feeds an index multiply, GCC 2.7.2 can allocate the
offset and the value to the opposite registers from target (`v0`/`v1`
exchanged at each read-modify-write arm) while everything else matches. Three
separate lanes reached this residual from different starting shapes, each retrying
lvalue forms and each landing on the same exchange. Treat it as an allocation fact
rather than a source-spelling problem: record the exchange and the arm count, and
do not spend further candidates on it. The orphan frame that often accompanies it
*is* source-shaped - reusing the computed offset as the next record address, as
the exact sibling does, removes it.

## Allocator-sensitive functions

These retained partials closed on the stronger rung:

- If a record cursor and a computed angle trade saved registers, initialize the
  first record through the advancing cursor to restore their allocation.
- If target masks the offset to `0xff` and reloads a selection byte per row, use a
  `u8` offset to avoid spilling hoisted addresses and test selection per row so
  the ordinal dies before drawing calls. Neither alone matched.
- If only the last saved pair spills and reloads in reverse order, try literal
  `1` instead of a shared unit local **and** name the depth and radius loads.
  The literal alone regressed; naming the loads alone left the pair reversed.
- If a constant and a pointer load each take the wrong argument register at equal
  size and count (constant `4` in `$a1` where target has `$a2`, pointer load `$a0`
  where target has `$a1`) and a signed division ends in `srl` where target has
  `sra`, pair a full signed `s32` helper result declaration with a full signed
  `s32` record index: the result-call's `$v0` reservation plus the signed count
  moves the multiply to `$a0`. Either change alone regressed, and pointer staging
  with the result prototype stayed lower. An unused `s32` helper result still
  reproduces the allocation; caller bytes alone do not establish the callee's
  signedness, and a signed word difference narrows only at its byte publication.

When two adjusted arguments and a loop index rotate among the same three saved
registers at equal size, compute both adjusted values into new locals instead of
updating the arguments. Moving index initialization around the updates did
nothing; separate locals matched on either side of the index declaration and with
the index initialized first or last.

If a scaled offset and work pointer still use the wrong registers after fixing the
slot mask, test where the arms rejoin. Repeating the last record stores in each
arm left the same mismatch. Keeping the following pointer reload in each arm
matched; publication and increment could stay shared. If the slot mask moves
before two pointer stores, compute the slot address and publish both pointers in
each arm. Share only the queue initialization. Moving just one store into each arm
left the mask early.

Same-CFG near match plus narrow probe causing spills/frame/size/save-register/
prologue changes indicates allocation sensitivity. Follow the match-loop ledger
and exhaustion gate. Move intact statements across dependency-safe lifetime
boundaries before expression churn. A store group is one of those statements: when
one register tie survives declaration order, scope and narrowing variants with the
same `first=`, the residual is program order. Move that group to the point target's
stores show, after the statement that produces the later value; the move alone
flipped the allocated pair and dropped the scheduling drift that followed the tie.
Order the groups inside that block by shared address expression and take their
sequence from target, never by ascending offset: a block written as one ascending
per-store sweep measured 7 insn short, swapping two of its groups measured three
short of the grouped form, and chained against separate stores inside one group
tied, so the grouping and the group order are the levers and the chaining is free,
except over one record's adjacent byte fields: there a chain emits their stores in
reverse, so the separate ascending form is that run's lever ([first difference](#first-diff-decisions)). Classify
retained improvement, retained frontier, reverted neutral/local
regression/structural regression. Rank exact bytes, matched instructions, later
first diff, fewer hunks, unchanged size/count/frame, then least source
disturbance. Frontier alone is not completion; keep it separately and combine with
best strict improvement only with semantic evidence and live comparison.

Unexpected frame/size/spill/multi-block/prologue drift means restore, unless
predicted by original diff. Ledger retains source parent, moved statement/crossed
lifetime, score/first diff/hunks/size/count/frame, retained changes and
interaction result. Reopen rejected shape only with changed definition/last use,
overlapping call, interfering saved value/frame/residual block. Equivalent emitted
forms share one optimizer class; retry only when representation, lifetime or
supported access evidence changes. Chained assignments and local reuse change
lifetimes. Unsupported probes/compile failures never prove exhaustion.

Preserve original surviving calculations even if analyzer calls them dead. Caller
`andi v0,v0,0xFF` proves low-byte consumption, not narrow callee ABI; retain evidenced
full-width return and explicit caller cast, verify both. Boolean spelling can
alter narrow-type code. Local representation view may yield memory `lhu` instead
of register `andi`; no generic punning framework.

Trace each local from definition through its final consumer and address escapes.
After its value is consumed, test reusing it for a later real helper result or
calculation with a compatible type. Preserve call order, signed multiplication,
shifts and narrowing. The new result must have a genuine consumer. One pointer and
one value local serving two arms of a `switch` measured short of the count at target
size, with the operands target keeps elsewhere pushed out of their registers,
while binding and reading the pair inside each arm matched at the same
function-scope declarations. Mutually exclusive arms gain nothing from a shared
value. When the residual is a tail register exchange, write that result back into
the same local before its consumer: a fresh local leaves both quantities live and
the exchange survives, while the self-assignment merges them. Where the later
result is a product of a separately loaded value, assign the product into the dead
local and leave that load in its own scalar. Mask, shift and operand-order
spellings of that tail stall at one hunk with the size already exact, so the
residual belongs to this rung, not to another shaping attempt. A copy is not that
rung: copying a consumed operand into fresh locals tied at every placement
attempted, while defining the value a later consumer needs into that same formal
closed a size-and-saved-register residual, because target keeps two live phases of
the operand and only a later real definition keeps them apart. Reusing the dead
formal for an unrelated quantity can restore that pair and still leave a residual.
Read a copy-only sweep that ties everywhere as the operand being a formal, not a
missing placement. Never add dummy uses to inflate liveness. Compatible locals can
also serve mutually exclusive arms when each arm defines before use and no value
escapes the join. Split phase values when their interference differs; share a
consumed scalar only with a real later consumer. Review the whole allocator
output, not one register pair.

A pointer base is a phase value too. When two arms derive the same two bases and
one arm re-derives a base after a call, declare and initialize each base inside
the block that uses it (`u8 *record = D_<CELL>; u8 *work = g_Cell;` at that arm's top) instead of assigning one
function-scope base. A function-scope base reused for the post-call reseed scored
51/59 8 B over, first diff in the prologue's save group; giving the reseed its own
base took it to 55, and both arms owning both bases reached 59/59 at target size,
while the same spelling owning only the record base scored 45/59 at that size.
Both bases are owed, not one as a partial gain. Hoisting both source loads above
both stores is not part of it: two live values for the copied pair scored 50/59
and 4 B short.

A head exchange is the same rung with the opposite fix. When size, frame, memory
events and every instruction agree except that two locals of one type hold each
other's adjacent registers from the first divergent instruction, treat it as a
reference-count ordering fact: read `.lreg` counts and `.greg` order, then give the
local that must take the earlier register a second genuine use - load the raw
narrow value into that same local and compute the widened result from it - so its
count rises and the allocation order reverses. One lane spent its whole shape
sweep on this exchange and closed it on the compiler-evidence rung alone with that
one change. Declaration-order swaps, a named limit constant and respelled clamps
measured neutral at the same score, so they are not candidates for it. The same
count lever reaches a call result: when a masked call result is compared against a
loaded table byte and the two trade registers mid-body at equal size and frame,
write the mask as its own statement on the same local (`v = draw(); v &= MASK;`). The folded `v = draw() & MASK`
put the result in `$a0` and the byte in `$v1`, the reverse of target's `.greg`
order, and the split statement restored the pair; the same split on a table-read
mask (`flag = table[i]; flag &= K;`) restored a switch-arm temporary swap against a sibling operand at
equal size. Width, cast and declaration-order spellings of that local measured
identical there, so the statement count is the lever and the type is not.

The count runs the other way for a value the body reads once: naming a sampled
call answer that has one consumer adds a pseudo whose allocation order stands
before the pointer's web, so the answer leaves `$v0` and the pointer lands a
register off, and every later read group drifts with it. Fold that sample into the
statement that consumes it and both come back to target registers.

One call answer read two ways takes two locals at the call. When first diff at
target size and frame is the register that answer's `move` targets, define a
raw-width local and a wider signed view of it rather than casting at each use: the
signed local then stays live as the sentinel the later arm tests, and the raw
local takes the next answer of the same class. Casting at each use, naming the
view and reordering declarations measured 121-122/147; access-shape and
sibling-body variants plateaued at 132-133 at target size and prototype variants
at 125-148, 4 B over. Reusing that raw local for a claim's status byte instead
measured two instructions and 8 B over target. The split is the lever, not another
spelling.

A narrowed induction temporary needs a complete reachable-range proof, including
the final endpoint. A higher score at equal size can be a retainable partial while
introducing a different residual. More matched instructions with missing original
bytes is not exactness; inspect conversion, mask, frame and flow changes.

### Orphan stack slots

Use this lever when the body matches but the frame differs, with no emitted body
access to the extra bytes. First exclude ABI, call, aggregate and address-escape
errors. A slot the body writes once immediately before a call is that call's own
outgoing argument: a callee declared with more than four parameters puts its fifth
at `0x10($sp)`. Declare those parameters and pass the values rather than reading the
slot as frame growth, because the shorter prototype drops that store and leaves
the bytes unexplained. An indexed access to a strided record type is no aggregate
error and can reserve that frame on its own, so try the record spelling before
declaring a padding local, and let target's stride words pick the form: where the
index is a stored byte scaled by the record stride, the flat byte array with a
computed byte offset reserves more frame and lands short, 54/60 behind a 0x28
frame with first diff the entry `addiu sp,sp,-40` against target's `-24`, while the strided
record type matched all 60 at that 0x18 frame. Two indexed tables owe both
spellings together: with either one typed, the frame stayed 0x30 against target's
0x18 at 70/76, and only both at their proven strides reached 76/76 at that frame,
so a frame residual over several indexed tables closes on the last one typed, not
on the likeliest one. It cuts the other way on a frame-less leaf over a strided
table: a record-typed view of three byte fields reserved a 16-byte frame target
does not have, while the same statements as byte arrays with a computed byte
offset matched on the first gate, so read target's frame before choosing the view.
A record stride belongs in the declaration too. `extern u8 table[][STRIDE]` keeps each step's address a
folded `lui`/`addu` on target's form, where a flat byte array with `i * STRIDE`, a
scalar extern with `(&sym)[i * STRIDE]`, cast pointer arithmetic and a wide-typed base each
hoisted the base into a general register and grew the span four bytes. A struct
view of those records matched and is still the wrong install, because it asserts
field widths the span never reads. In GCC 2.7.2, a folded address can leave an
internal `USE` of a pseudo whose definition disappeared. Reload may allocate a
slot for that pseudo even though the `USE` emits no instruction. When the pseudo
is a record view the declaration is the lever and the expression is not: a cast at
each use, and the same access through a raw fixed-address reference, each left the
`USE` standing with `vars` non-zero and the frame 8 B over target at an equal
instruction count, while one declaration of the table as an array of the matching
element type keeps the base in the load's symbol displacement, leaves no address
pseudo behind to hold a death note, and lets the signed sites cast `(s8)` for
free.

Before treating an internal `USE` as a register reservation, follow combine's
backward search for the removed consumer's death note. In GCC 2.7.2, a prior
surviving reference or definition can receive the note; combine inserts a label
`USE` only if neither provides a location before the label. Giving an orphan a
real earlier producer can therefore remove the orphan and shorten its live
interval. Check post-combine death notes and allocation intervals; a usable
register class alone does not prove occupancy at a later operation.

An original frame larger than this body's own locals is a second cause: the
reservation comes from a declaration target translation unit carried that emitted
no code. Read that gap off the rows that name `sp`, not off the entry `addiu`
alone: with saved registers present it shows as the reservation, each save offset
and each restore differing together while every other row and both counts stay
equal, which is this lever and not a save-group ordering. One declared local of
the missing size restores the frame, and it must take no use: a used array keeps
its own stores and scored 44/49 at 12 B over, while the same declaration unused
matched 46/46. Type and position at that size are free: `u8` and `u32`, first
slot and last, all matched. That size must be the whole gap: a local larger than
the missing bytes reopened the entry difference. That holds when an exact sibling
hands the same callee its own scratch region: the region stays a declaration and
the call stays argless, because passing it measured 1 insn over target, the
region's address copied into the argument register in the call's delay slot. The
bytes constrain only that size, so the name and type are a reconstruction choice
rather than recovered source: flag the declaration for review and record what
removing it leaves, which is the frame and offset residual with the body otherwise
matching. An empty body is that cause at its limit: original bytes of only a
prologue, `jr $ra` and a `nop` still take one declared local of the frame's size,
so a frame on a function that reads and writes no state is this lever, not a
missing call or a wrong boundary.

A local the body already uses bounds the frame the same way. When an aggregate it
passes to a callee sets the frame and the frame still falls short by a fixed gap,
widen that aggregate's declared extent rather than adding an unused local beside
it: every access and offset stays as written and the gap closes. Only the bytes
the callee reads evidence that type, so the wider extent is shape evidence, not a
recovered declaration.

1. Bind before/after dumps to the source and unchanged compiler settings. Trace
   the address definition, its death note and surviving `USE` through combine,
   allocation and reload. Confirm a stack-slot `USE` and the extra frame bytes; a
   frame-size difference alone does not establish this cause.
2. Reuse one compatible scalar after each value's final consumer, for example
   store address, next store address, then a later real row index. Preserve each
   original reload, store and call. For address/index reuse through `u32`, prove
   the target's pointer width, lossless round-trip, alignment and unsigned offset
   arithmetic. Do not narrow an address or invent an aggregate to steer aliasing.
3. Check whether the later numeric consumer gives the local a hard register. An
   internal `USE` may remain; it must no longer require an orphan stack slot.
   Pointer-only reuse may reduce slots without removing the last one. Typed
   indexing can instead change alias analysis, reloads and the instruction body.
4. Measure through `bof3_harness({"action":"lift sweep"})`, then the owning live gate and independent review.
   Require target frame, complete function bytes and reviewed readonly data for
   exact acceptance. Preserve semantic and memory-event equivalence; smaller
   frames or fewer `USE`s alone are not acceptance evidence.

### Named scale products

Use this lever when a repeated index scale such as `span * 3` sits inline in a load
and an address, and the difference is outside the body you are shaping: a larger
frame, a saved register or hoisted base, or a shifted induction setup. The unnamed
product can force a temporary that widens the frame without any body access to the
extra bytes. That lever belongs to the product, not to the read feeding it: a cell
read once into a scaled offset stays inline (`(s8)D_cell * 16` as the offset term), because a
local for that read, at either width, moves the load's destination register at
equal size, and taking it above the preceding call adds body and frame bytes. Read
target's load register before naming either quantity. A scaled call answer is the
same lever: write the small factor on the answer and the shift as its own
operation (`(sample * 3) << 4`), because the folded constant (`* 0x30`), its split factors
(`* 3 * 16`, `* 16 * 3`) and a `scale` local each let the frontend move the constant onto
the neighbouring record load, and every one of those spellings lost the same ten
instructions at target size.

1. Bind both forms before and after to the same source and compiler settings.
   Confirm the mismatch is the prologue/epilogue, the base materialisation or the
   preheader, not the instruction body. One occurrence is enough and no loop is
   needed: an inline `((cell * 2) + 1) * 32` offset in one load came out a few bytes short with two
   saved registers exchanged because GCC folded the `+0x20` into the load
   displacement, while naming that offset as an `s32` or `u32` local restored
   the separate base, and three algebraic respellings of the same inline constant
   tied. A repeated product that reserves unused word temporaries has a second
   spelling when its value range is narrow: casting the subscript to that width
   (`(u16)(byte * 3)`) kept every consuming instruction identical and removed the three
   unused 8-byte stack temporaries the word spelling reserved, which restored the
   frame where the other probe spellings had not. When the loop head's first
   divergence is its constant `li` emitted before the hoisted `sll` products of
   the enclosing index, name each product as a local and assign it before that
   constant init; moving the init against a neighbouring zero assignment alone
   kept the same one-instruction swap at unchanged size.
2. Name the product once as a scalar local and index the same array symbol through
   it in both places: `offset = span * 3;` then `D_x[offset + 2]` and `&D_x[offset]`. Keep the symbol name on both
   uses; a pointer local used for both changes the base materialisation order and
   emits the base late. Name nothing else in that store: a second local for the
   record pointer, or for the pointer difference the stored value computes, took
   the register the offset held in every measured shape, so leave the difference
   inline in the store's operand. A subscript that carries a real row stride needs
   the named offset and a byte-typed base: naming the product alone left the base
   hoisted as `lui`/`addiu` plus `lw|sw 0(reg)`, and re-typing the base to `u8 *` with the
   byte sum still inline tied, each 20 B short with the first divergence at the
   base materialisation. The exception is an index term that is itself a cell
   read: a store run whose original re-reads that cell at every store keeps the
   product inline (`D_row[(u32)cell[b] * 0x74u] = 1u;` at each store), because a named offset also hands every
   store one shared cell load and drops the reloads target shows, the same miss as
   a cached record-byte subscript ([cache nothing](#repeated-literals-through-one-narrow-value-local)). Write the byte offset as its own local
   against the byte view (`offset = slot * 152; ((u8 *)D_x)[offset] += ...;`) so every access re-derives the base. Five
   respellings of the word-scaled subscript, including a named `slot * 38` and a
   separate load/store value local, measured identical. A parameter target re-adds
   on every pass belongs outside that offset: name the scaled row offset and add
   the parameter at the use (`dy = j * 0x10 + 0x10; y = arg1 + dy;`). Every single-expression form initialises the
   induction variable at the parameter plus the constant and drops the per-pass
   add, so fourteen spellings of a 139-instruction body held 83 to 126
   instructions, from 12 B under to 20 over, while the named offset matched at the
   payload's own size with the parameter re-added each pass. An exact body that
   already indexes the same table settles that local's declared width and
   signedness along with the rest of the record's spelling: keeping the scale
   inline in the subscript and holding the lookup result in its own `u8`
   measured 4 B short, while the sibling's `s32` offset local and the existing
   `u8` carrying that result closed it at unchanged size. Width and signedness
   are that same choice, and signedness is not free: where target re-adds a row
   coordinate and subtracts 2 from it for a second call, a `u16` local scored
   172/178 at target size, the `u32` spelling 144 and 153, and an `s16` one 144
   at 16 B short, so the gain belongs to the narrow unsigned width and not to
   narrowness alone. The same named product covers an input that also feeds a
   predicate: keep the input unmodified and give the scaled row an offset local,
   because in-place scaling (`x *= 4`) swaps the zeroing and count-copy registers,
   while inlining the scale at each lookup grew the body by eight bytes and lost
   instructions. Stronger rung.
3. An inline scale inside a fixed-address array subscript makes the whole symbol
   address loop-invariant. GCC hoists that base into a saved register before the
   loop and indexes from it, 1 instruction more than target's per-iteration `lui $at,%hi(X)`
   + `addu $at,$at,offset` + `lbu %lo($at)` fold; the named offset restores the fold. That hoist counts
   per symbol. Four fixed-address tables subscripted inline in one loop each kept
   a hoisted base (`$s1` through `$s4`), with the frame at `0x28` against target
   `0x20` and the body `0x30` bytes over at 372/444, and the one reused offset
   local removed all four. A bare-index subscript such as `D_y[i]` already folds, so
   leave that one inline. That hoist is not generic: with the stride in its own
   register - a separate counting index feeding the bound compare and the stride's
   `addiu` in the latch delay slot - an inline `D_x[index << 3]` keeps the per-access fold and
   takes no saved base, so read target's base register before naming an offset.
   Naming it sets the hoisting depth as well, because the declaration site bounds
   how far the base moves: on a row-and-column block the declared offset kept the
   per-access fold for the two byte-table lookups it served, while the destination
   address folded into the preheader and the preheader copies reordered at
   unchanged size, and moving that same declaration into the inner body let GCC
   hoist it one level and cleared both. When body size is already exact and the
   first divergence is the base materialisation, sweep the declaration site before
   another spelling. Where that hoist does happen, the gate reports it as a
   placement refusal: with the field offset folded into one flat byte extern's
   scaled subscript (`D_x[i * 0x74 + 5]`), the build held the table base in a saved register,
   widened the frame, moved every table entry, and the gate stopped at reviewed
   `.rodata` placement with no instruction count, while the target's own per-field
   fixed-address symbols matched 244/244 at target size. Read the emitted `.text`
   and `.rodata` from the owning compiler under the target's canonical flags to tell
   the two causes apart: entries that moved together with a wider frame are that
   base, while entries pointing at an arm's epilogue are the switch label
   topology. Conversely, if CSE hoists `field_symbol + index` and shifts the backedge, try `descriptor[index + field_offset]`
   on the proven byte base. On the stronger rung this restored the per-iteration
   `$at` load sequence after the preceding store.
4. Two passes need one offset local per pass, whether they walk one table on one
   stride or two tables on different strides. A shared local ties the second pass'
   product to the first pass' quantity, so the scale stops being block-local: one
   shared `u32` offset over two strided loops measured 2 insn short at target
   size with first diff the destination register of the second pass' scale add,
   while one offset local per pass matched at target count, and reversing the
   declaration order, block-scoping the locals or declaring the count first all
   stayed exact once separated. Keep each pass' own index reset and multiply. The
   cursor splits the same way: when each pass publishes its record pointer into
   one shared cell, the second pass keeps its own pointer local, because reusing
   the first pass' record pointer, or chaining the publish store with the record
   pointer, left the second base folded and three instructions differing at target
   size.
5. Measure. Require target frame, target base load position and the complete
   function bytes before accepting.

`func_801D41E4` (47/47, 188 B) needed this after four forms: branch polarity first, array
symbol for both row uses, then the named product. The named product also shrank
the frame from 32 to target 24 bytes, which no body instruction had shown.

When the name is already right and the residual is the register that carries the
product rather than the frame or the base, sweep the constant's own decomposition
before the declaration. A named stride of the form `(2^k - 1) << j` measured short at target
size as one `x * STRIDE`, as `(x * m) << j`, and with that product written inside the consuming
call, while one statement per shift (`x <<= k; x -= x; x <<= j;`) matched. That chain is the pseudo set
GCC 2.7.2 lowers the multiply to, and the `.lreg` dump names the accumulator each
spelling allocates. The rule is about the constant, not that form: a stride that
is not a power of two took the same sweep when that product's own fresh local
measured one copy and 4 B over target with first diff at the copy, and the
one-statement-per-shift chain on that same local matched, so a lone copied product
is this decomposition class and not a declaration-site fault.

The mirror is not a lever: a sum target recomputes at each use stays inline. One
local both edge stores read measured a hunk short at a wider frame, rewriting the
parameter in place measured 8 B over with an extra saved register, and writing the
sum out at each store matched, because GCC still copies the parameter and adds
into that copy per site. Before naming, find target's own separate
materialisation; a name serving only two existing uses widens a live range without
adding an instruction target has. A narrow local for a parameter-plus-constant sum
shared by two field stores shows the same miss as a scheduling slot: the
pre-reload scheduler hoists its single `addiu` above an intervening store at equal
size. Inline the sum at each field store and keep target field order, since
placing both inline stores after that intervening store measured worse; this also
matched on the stronger rung.

If `bgez` for signed division precedes the parity mask instead of following it,
repeat the complete parity and division expression at each byte store. Sharing
even just the dividend left four texture-coordinate stores 12 B short; computing
parity first in a local also stayed short.

A named offset and a field reload are one rung in two halves. When target stores a
context pointer, reloads the field it just wrote, then stores again, write both
the local that reloads that field and the offset in `index * stride + stride` form: the reload alone
scored 18/34, that same reload with `(index + 1) * stride` measured 30, and both halves reached
34, while every expression, summation-order or store-order spelling missing a half
stayed between 11 Read a store, reload, store sequence as that condition and write
the pair in one edit.

A folded non-power-of-two stride on a returned row product is the same
named-product choice: put the small product in the returned value local and leave
the power-of-two scale at the subscript (`result = row * 5; table[result * 4]`). The folded stride from a partial
sibling, separate row and offset locals, and shift/add decompositions all kept the
index and offset registers exchanged; either operator at the final scale (`* 4`
or `<< 2`) matched, so the named product is the lever. Stronger rung.

### Repeated literals through one narrow value local

Use when a constant load occupies the register target keeps for reloaded cell
pointers and the same value is stored at several sites or compared in a test.
Write those stores through one narrow value local - assign, store, reassign, store
- so the literals become one multi-definition quantity. Read `.lreg`/`.greg`/`.cse2`
first: an inline constant can surface as its own quantity with several references,
allocated over a pointer reload, and routing the writes through one `s8` local
merges them into the earlier write's quantity and frees that register. Keep every
store site, order and value exact; one different literal or an extra store splits
the quantity again. Confirm with the complete live gate, and keep this as the
matching form: restoring inline literals re-opens the exchange. That local covers
one literal: a second, different constant in the same block takes none of its own.
The test that compares a value against that constant belongs to the same local: a
body that stores the constant into several fields and tests a call answer against
it matched once the test named the local, while a local serving the stores alone
with the literal left inline in the test measured 4 insn short at a frame 4 B
over. The operand position takes the same local: two wide bit-clear constants
written inline at consecutive `&=` sites on one record word left the record
pointer and the mask in each other's registers while size, frame and count already
agreed, respellings of those constants measured neutral, and one `u32` local
assigned at each store matched, so read a pointer/constant register exchange at
unchanged size as that inline constant and not as an allocation residual. Where
target loads one constant into a register and re-uses it for two stores before
loading a second constant into that same register for a three-store triplet, keep
the repeated literal on its narrow local and write the triplet inline at each
store through the signed view of the cell (`((s8 *)cell)[N] = -0x40;`). Naming the triplet in an
`s8` local of its own scored 51/61 at unchanged bytes with first diff the seeded
pointer-local spelling already showed, an unsigned `0xC0` spelling 60/61, and the
inline signed stores matched. The access type carries that sign too when the
literal is already negative: one constant stored through an unsigned view of the
cell materialises zero-extended (`li v0,0xfca6` where target keeps `li v0,-858`), so declare the
pointer that reaches that store signed at that cell's own width. The
arm-and-merged-tail form is worth trying before any dump: when one constant is
stored inside a switch arm and again at the tail after the switch, assign it in
each arm to one arm-local of the store width and store that local at both sites.
Without the local the compiler loads the constant twice, and first diff then sits
at the case compare's target because the storing arm grew by that load, not at
either store, so read that signature as this lever rather than as an arm-order
defect. The inverse takes a real field, not a literal: when target loads one
record byte once per subscripted table statement, name the field inside each
subscript and cache nothing, because a hoisted `u8` local lets CSE share the two
loads and the span measures short by that one narrow load (23/33 at 128 bytes,
first diff the second `lbu`). The trigger is the repeated re-read, not a
subscript. When target re-reads the cell and its source field before each of
several plain stores into one record, write every store inline and recompute the
value there; a value local assigned once drops those narrow loads even when the
expression is the same at every store. A constant local's assignment site can
control where its load appears. An inline `0xFF` loop store scored 26/27 at 108
bytes, with the load after two zero initialisations. Assigning a local between
those initialisations moved the load there and matched 27/27. The slot holds among
pointer initialisers too: a repeated literal stored at three loop sites through
one local assigned before the loop matched only with that assignment between two
pointer locals, while placing it before both or after both left one instruction
unmatched at original size with first diff moving between two offsets. That
one-instruction residual persisted through repeated sweeps until the slot moved.
Width and declaration form measured neutral. When the literal's `li` schedules
before an earlier guard load, assign the first narrow sample after the literal's
stores into that same local; the chained lifetime restores the guard load before
the literal, while reusing it for a later sample regresses.

## Permuter input safety

`perm_expand_expr` follows lexical assignments without proving dominance or unchanged
operands. It can substitute a conditional write into a later return and bypass the
condition. `perm_split_assignment` can turn `x = a * x` into `x = a; x = x * x`. Disable these passes for such
inputs. For a finite search, `PERM_GENERAL` selects reviewed alternatives and `PERM_LINESWAP`
permutes complete physical lines. Group dependent statements on one line and swap
only independent groups. Disable every random pass when using only explicit
choices. Require semantic review and the complete owning native gate.

## Compiler evidence

Compare both CSE passes, schedules, allocation, assembler directives and linked
words. Check whole register graph, frame and memory events before re-gating.
GCC 2.7.2 observations below depend on owning flags and source. For loop notes
see [operation scopes](#operation-scopes-and-loop-note-dependencies): diagnose
existing boundaries, never introduce artificial loops.

**Delay slots and address selection**

- Identical opcode order can encode different slots. `.dbr` can wrap branch
  and copy in explicit `SEQUENCE` under `.set noreorder`. Without it assembler
  can insert NOP. Move only genuine captures valid on both paths.
- Missing slot store: check common-tail merge in `.jump2` separately from
  `.dbr`. Loop notes do not protect common suffixes. Volatile pointer-cell
  load can block scan to independent value/store through resource conflict.
  Use memory API and access contract; preserve conditional reads and stores.
- Volatile symbol keeps register address but adjacent offset folds: CSE can
  prefer bare register by cost and fold non-register offset later. Struct
  membership doesn't bypass selection. No aliases to evade it.
- `const` pointee may set `RTX_UNCHANGING_P`, suppressing mutable-store
  dependencies. Check RTL flag and writers. Ordinary view of mutable storage
  can restore edges. Verify all loads, capture and publication order.

**Narrow captures, joins and allocation**

- Mutually exclusive paths sharing narrow capture: global classification can
  survive combine deleting one definition and change other path's registers.
  Split only distinct reads. Check flow and signed word consumers.
- Halfword capture after join: combine links stop at blocks. Put signed word
  arithmetic and narrowing in producing branch; confirm copy absorbed.
- Named narrow input deleted: trace surviving word and anonymous result chain
  through local allocation. Multi-block cursor can die twice and reach global
  allocation after result claimed registers. Split genuine samples; retain
  shared word inputs/results, byte accesses, unsigned wrap and reloads.
- Signed byte used in comparisons and result: follow named quantity and
  anonymous promotion. Combine may create word-to-byte copy after CSE removes
  declared copy. Preserve signed domain, load and conversion sequence; check
  global priorities and compiler stack uses.
- Classification before saved byte copy: assign separate snapshot after
  rejecting guards. Trace word sample across index/category temporaries,
  deaths, conflicts and branch slot. Keep byte load, guards and post-helper
  reloads. For proven byte classification result, trace separate comparison
  word → saved byte through combine and allocation. Prove full result range
  and every promoted consumer.
- Raw word → selected byte: distinct arithmetic and consumed quantities.
  Keep-value capture before guard can retain copy. If pointer and raw word
  swap, inspect earlier definitions and weighted references. Consumed record
  pointer can carry prior field address. Verify motion, stack homes and every
  earlier instruction.
- Comparison should overwrite bound: raw input and later bound sharing pseudo
  can cause two deaths and exclude local allocation. Separate real quantities;
  verify single-block, single-death bound, operand/result ties and overlapping
  address temporaries. Deleted boolean assignment alone proves nothing.
- Literal scan limit: share only genuine upper bounds across dispatch arms.
  Keep start and success calculations. Two zero-extended byte operands can
  become unsigned compare before RTL; check first dump. Proven signed-word
  bound may retain literal and register compare. Check definitions, read
  bounds, initialization order and all arms.
- Clamp with separate sample/result: assign explicitly in range. Bound seed
  before test can merge with compare constant. Scheduling may move surviving
  copy before comparison; local allocation can then substitute result for raw
  input. Trace both passes; keep assignment in real arm and target polarity.
- Fade: wrong clamp register in one arm and early channel `sb` in other.
  Isolate first scaled product; share byte local across other clamp and
  saturated stores. Separate final scratchpad read or `lw` narrows to `lbu`.
- Reversed definition/copy: check adjacent-copy optimization. Existing
  independent initialization between them can preserve recipient. Never add
  dummy work. Loop end can bias first CSE toward copy used beyond block;
  later CSE ignores note. Check representatives and surviving seed.
- Shared pseudo, disjoint phases: later literal can exclude its hard register
  from earlier calculation. Check conflicts per interval. Split earlier
  calculation only for proven conflict; verify later phase too.
- Negation left of subtraction can expand after right-hand call. If target
  negates first, assign real negative accumulator before call. Check CSE
  definition and allocation before tuning scheduler.

**Alias and scheduler evidence**

- Pointer-cell sample before destination stores, field read after: snapshot
  pointer only. Prove stores cannot change cell; pointee may still alias
  destination. Verify both memory events. After loop motion check next CSE:
  hoisted in-loop sample may suppress pointer and pointee reloads at equal
  widths.
- Copied halfword store sinks below fixed scalar read: varying `MEM_IN_STRUCT`
  halfword can appear nonaliasing where byte access remains conservative.
  Compatible scalar field pointer can restore dependency. Conversely raw
  fixed-cell dereference can force neighbour load after store. Typed array
  `D[offset / sizeof(u16)] = 0u` let load issue first at unchanged store
  order, width and size. Inspect `.sched` edge before statement/slot probes:
  access form alone fixed 50/53. Verify alignment and both schedules.
- Store precedes required copy reads: inspect first active load. Including
  it makes `LOOP_BEG` attach there instead of store. Intervening store can
  invalidate CSE and retain reload. Ending scope before arithmetic can order
  it after group. Verify both reload and boundary edges, not placement alone.
- Loop note can carry load latency without value dependency. Compare ready
  and queue traces: one-cycle shift can sink past queued loads at equal
  priority. Pinned MIPS scheduler: anti/output cost 1, true R3000 MULT up to
  12. Earlier real normalization may raise just one path's priority. Recheck
  loop motion, spill homes and call slots: corrected loads can displace store.
- Trace `LOOP_END` recipient. Constant initialization followed by store may
  delay independent address. For constant → address → store, place existing
  address immediately after scope and store after address. Keep memory events.
- Redundant mask after scope: trace narrow conversion. Word local can carry
  zero-extended byte into indexing. Verify byte load independently of local type.

**Loop motion and reduction**

- Reconstruct invariant lifetime from pre-loop IDs. GCC 2.7.2 counts non-line
  notes, including discarded declaration-free block markers. Remove only
  unnecessary single-statement braces. Preserve real scopes, declarations,
  operations and access domains. Verify profitability, remaining hoists and
  schedules. Single-iteration groups may be rejected as phony loops.
- Running copy after entry guard: base plus index times stride allows reduction
  to initialize in preheader. Hand-carried cursor can start too early. Carried
  seed advanced before use missed; `base + (i << shift)` restored slot literal
  and target count. Confirm reduction in loop dump.
- Nested scan not advancing selected outer index: separate counters. Resetting
  selection invalidates existing address. Derive pointer inside inner body;
  hoist after guard lets CSE2 reuse outer address. Verify inner counter and
  second calculation disappear, copy leaves predecessor and slot fills.
- Derived narrow counter: inspect `.loop` recognition and reduction. GCC 2.7.2
  unwraps SUBREGs marked `SUBREG_PROMOTED_VAR_P` and follows `SIGN_EXTEND`, not
  ordinary narrowing or `ZERO_EXTEND`. Preserve unsigned wrap; check emitted
  arithmetic, not just algebra.

When an absolute-value guard copies an input and negates the copy in place, check
whether expansion uses `ABS_EXPR`. A conditional absolute-value expression can reach
that backend pattern while a manual branch keeps target input as the negation
operand. Confirm `abs:SI` in RTL and preserve the input for its later consumer;
source equivalence alone does not establish the emitted branch shape.

For a shift/add or shift/subtract scale, trace the intermediate destinations
before allocation. An expression can introduce unnamed temporaries where target
accumulates each real intermediate in one register. Assign those consumed
intermediates to the accumulator and check whether their definitions survive CSE.
Operation scopes can then order independent results, but moving a scope also
changes loop-depth reference weights. Recheck both the scheduler dependencies and
local/global allocation before the native gate.

Casting a word through a signed halfword can create a shift temporary that takes
the pointer's register. An explicit unsigned left shift followed by a signed right
shift can retain that intermediate in the real word quantity. Prove the target's
conversion semantics and group only actual inputs. Check that CSE and combine
preserve the phases. Require unchanged reloads and the native gate.

If an operation scope fixes allocation but disturbs an independent input load,
inspect the new scheduler edges before changing more source. A scope around a
pointer definition can constrain later reads as well as raise its weighted
reference count. A scope around another existing use may preserve the needed
allocation without that earlier dependency. Keep independent updates outside that
scope unless their allocation also needs the weight. Trace both passes and measure
the complete body; neither matching registers nor a matching prologue proves a
match.

When a narrow coordinate addition hoists but its word form ties the input to the
saved result, inspect both CSE passes. GCC 2.7.2's first CSE stops at `LOOP_END`; its
post-loop CSE ignores that note. A scope around the real input capture can leave
two nonconsecutive definitions for loop optimization, keeping the addition in its
branch. Later CSE can forward the input and remove the capture after the only
hoisting pass. Place that capture before an existing independent call when
permitted: a boundary after the call can force the addition before unrelated
arguments. Prove the value, access and call independence before moving it.

Check existing input sharing across the new boundary. If it separates an indexed
argument from its guard, first CSE may retain a duplicate address computation.
Loop optimization can then reduce the extra use into a carried pointer and change
the whole register allocation. Sample the existing input once for its real guard
and argument when no intervening effect can change it. Preserve its range and
signedness, then check CSE, loop motion, both schedulers and the native gate. A
correct local register change alone is insufficient.

When a call answer needs an initial word copy and a saved masked value, inspect
CSE's width conversions. A word local for the first guard and a narrow local for
later masks can remain distinct without an added conversion instruction. Prove
that every later consumer observes only the retained bits for every input value.
Re-gate.

A source range proof does not itself supply an RTL known-bit fact. A 32-bit left
shift by 15 retains only the low 17 input bits. Zero-extending a 16-bit value
clears a bit that still affects output bit 31, so require compiler range or
known-bit evidence before predicting removal of that conversion.

A clamp can need a raw word and two narrow quantities: the saved input and the
selected result. Compute and classify the raw word while preserving the saved byte
for the keep arm. A separate narrow result can retain the byte copy where
selecting into a word adds a sign extension. Trace the first copy, the guard's
narrowing and the join and re-gate.

A consumed address word can become a real arithmetic input after its last load.
Reusing that scalar for the subsequently loaded factor separates the byte load
from the dying pointer quantity and can retain target register pair. Prove the
32-bit address round trip and unchanged multiplication, then inspect CSE and
allocation. A separate byte local alone can instead move the whole division
register group.

For a local constant/pointer exchange, distinguish local quantity priority from
global allocation. A pointer already used for the same field in a mutually
exclusive arm can own both reloaded phases. Define it before every use, preserve
each reload and access, and trace conflicts in both phases before measuring the
complete body.

A pointer local spanning separate real captures shares their allocation conflicts.
When target uses different registers, split the later capture and its consumers
into their own local. Preserve every reload; check cross-block lifetime,
local/global allocation and the complete output. Removing earlier conflicts can
free the required register, but changed priorities can also move other quantities.

A captured literal can stay live across later independent publications when first
scheduling delays its store. Trace that store before changing priorities. Group
only the real publication and its next mode input when target order supports that
boundary; recheck literal intervals, pointer conflicts and both scheduling passes
before the native gate.

When lookup setup hoists before input arithmetic, inspect its address temporaries.
A locally allocated table base can conflict with an earlier scalar and move its
later phase to another register. Scope only the real arithmetic operation, then
check that both schedulers remove the overlap and preserve the complete output.

Successive definitions of real arithmetic intermediates can preserve grouping lost
by folding. An assignment destination may remain a register operand that CSE does
not substitute with its nonconstant definition. Check both CSE passes and combine;
preserved grouping does not establish allocation or native improvement.

When initial RTL already has the wrong addition order, inspect frontend folding
before CSE. Parentheses and equal-mode conversions may be reassociated. Signed and
unsigned locals of one machine mode can take different narrowing and refolding
paths. A coordinate at its consumer width can preserve the intended phase without
extra shifts. Prove its range or low-bit equivalence at every consumer, retain the
final conversion and inspect the complete native diff. The intermediate type needs
a representation reason.

Trace a packed value's final conversion before blaming allocation. A redundant
halfword cast can create a fresh word result, letting combine move the OR into
that result instead of the real accumulator. Remove it only after proving the
packed range and the destination conversion equivalent. Check both CSE passes,
combine, access order and the native gate. Restoring the destination does not
establish the OR operand order or an exact match. A command word built as one
bit-OR fixes its own order: write the shifted term first, the constant next and
the narrow field last (`(v << S) | K | FIELD_REF(s16, p, o)`). With the field first or the operands cast to
`u32` the body stayed at target size and lost nine instructions, first diff the
tail's pointer register, while the ordered expression matched exact.

Consumer width can change sign-extension lowering. In a measured low-byte-only
coordinate loop, a halfword carrier retained the QI-to-HI shift pair where a word
carrier folded it into a signed load. Signed word use of the other path's base
still retained LH. This is a measured lowering, not a general effect of `u16`.
Prove wrapping equivalence at every observation and check both paths, loads,
masks, spills and the native gate.

Distinguish frontend narrowing from RTL constant folding. A nonconst binding
shared by real arithmetic consumers can defer constant discovery until CSE and
change a byte-result subtraction's immediate. Readonly initializers can fold
earlier. Verify that the initializer disappears and the result keeps its direct
word mode, masks and register web. Compare full native image; a named binding
alone proves no improvement.

A new local hard-register assignment can change reload scratch choices throughout
a function. Compare local assignments and whole-function spill ranking before
attributing distant entry or multiply changes to scheduling. Require full native
result.

A small body change can exchange saved loop registers by changing live length,
even when their weighted references stay fixed. Trace both values through `.flow`,
`.sched` and `.lreg`, then compare global-allocation priorities. A redundant `for`
initializer can overwrite an earlier initialization that flow then deletes. Keep
the earlier real initialization and remove the duplicate when its longer lifetime
explains target allocation. Recheck every saved role.

A real consumer can make a saved input copy precede its calculation without a
scope boundary. Trace that dependency through CSE, combine and both schedulers.
The longer interval can offset an added reference in global priority, so calculate
both changes before predicting allocation. An earlier failed form with different
scope weights does not establish the result in the current body.

When a count becomes a last index used by a store and a zero guard, name that
consumed result once. A repeated expression such as `count - 1 != 0` can fold to `count != 1`
before allocation and introduce a literal load. Check initial RTL, the retained
store value and the branch operand before the native gate.

For local allocation, use the quantity's birth and death in the scheduled
instruction stream. The earlier flow dump's live-length statistic can be stale
after scheduling, and a quantity may combine several real values. Trace those
combinations and weighted references before predicting a register exchange.

When an array cell address becomes an unwanted carried pointer, inspect CSE and
loop reduction together. An existing first store through the frame base and index
can precede the local's transition to the cell address used by later consumers.
CSE may share that address while keeping the base and cell as separate quantities.
Confirm that the loop retains its original counter and re-gate.

Before more allocator/scheduler probes, inspect the actual compiler build recipe,
relevant patches and source version. Bind diagnostic dumps to the source image,
effective compiler and unchanged codegen flags. Locate the first differing pass:
parameter expansion, combine, scheduling, jump optimization and delay-slot filling
(`reorg.c`), local/global allocation or reload. Debug dumps and assembly-only
diagnostics are not linked acceptance evidence.

In GCC 2.7.2, an output reload followed by an allocated GPR copy need not
coalesce. A plain hard-register move with move cost 2 bypasses reload emission.
Previous-SET retargeting runs for an input reload whose source remains a pseudo.
Trace the reload trigger and output destination before predicting a direct `mflo`.
Reload does not generally eliminate redundant arithmetic. Verify full native
output.

Parameter setup can break apparent load/copy adjacency. GCC 2.7.2 appends deferred
parameter conversions after copying incoming arguments. A narrow formal can place
a real SET between the final stack-argument load and the first body assignment.
Inspect initial RTL before relying on adjacent-producer retargeting. Changing a
formal type still requires ABI and consumption evidence, consistent declarations
and complete caller preservation.

For an aggregate copy followed by a scratch-word reload, inspect the copy RTL
before adding a qualifier. An opaque `mem:BLK` copy can survive both CSE passes and
split after reload, leaving the ordinary word read intact. Check the owning
backend's size and alignment path and full native result. A private scratch reload
alone does not justify `volatile`.

A halfword field reached through a raw byte-offset cast enters CSE as `mem:HI`; the
same field through its typed struct member over the evidenced offset enters as
`mem/s:HI`, which moves a surviving reload or pointer exchange to target site. When
target samples that record pointer between two field stores, bind it in its own
local at that statement.

When CSE forwards a seeded word that target reloads, inspect real copy phases. For
proven disjoint words, interleaving existing read/store pairs can break memory
equivalences at varying addresses. Preserve access counts and store order. Check
both CSE passes: a loop end stops the first pass, but the later pass can still
forward the value. Re-gate.

A conditional branch whose delay slot holds one arm's constant while the `j`
over the other arm is gone, with the build short by that `j` and its `nop`, is
`reorg.c`: `fill_slots_from_thread` steals the branch's own fall-through arm constant, then `relax_delay_slots`
inverts the branch onto the join and deletes the `j`. That fill tests the
candidate with `insn_sets_resource_p` against what stays live on the opposite thread, and a bare
arm constant writes only the return register, so every arm spelling passes the
test. No spelling of the arms refuses the steal: put the select inside a positive
guard that owns the `return` so the arms have no shared join behind one branch, per
[control flow](#control-flow).

For GCC 2.7.2, inspect `local-alloc.c` quantity membership, births/deaths, classes, call
crossings and hard-register suggestions. Its `combine_regs` can tie a dying input to a
result and sum reference counts. Ordinary priority uses merged references,
register size and lifetime, with suggested-register allocation first. `flow.c`
weights references by loop depth; even single-execution loop notes can matter.
Individual pseudo counts or declaration order alone do not explain allocation.

Splitting a shift by a constant into in-place stages can survive CSE's self-source
guard and merge in combine. The deleted stage's reference weight can still reach
local allocation, changing priority without another native instruction. Compare
complete quantities and intervals: a plain accumulator may already tie into the
same quantity. Use only actual scaling or narrowing phases, prove shift and
conversion equivalence, reject extra operations and re-gate.

For global priorities, use the reference counts and live lengths that reach
`allocno_compare`. Local allocation can change them through copy optimization and discounts
for recorded equivalences, including doubled live lengths. Earlier `.flow`
statistics may predict the wrong order. Check the post-local values, conflicts and
final assignments.

For a block with exactly three local quantities, trace `block_alloc`'s direct sorting
path before assuming priority order. Its comparisons use literal quantity indices
while exchanges modify `qty_order`, so the two orders can differ. Check hard-register
suggestions first. Recalculate complete tied references and half-instruction
intervals after scope or schedule changes.

Assigning a product before accumulating its origin can change the destination
pseudo from initial RTL onward. Compare that real phase with the compound sum
through CSE and both schedules. GCC 2.7.2's `birthing_insn_p` requires one definition, so
accumulation can remove its scheduling priority boost. Reusing a consumed input
for its difference can then break a local quantity chain. Preserve arithmetic
types and execution paths. Post-flow cleanup can change commutative operand order
while retaining earlier SET counts. Check the resulting operands and allocation.
Local allocation requires one block and one death, not one definition. Flow omits
a `REG_DEAD` when the same instruction also sets the register, so actual in-place
updates can retain one final death. Count surviving SETs and deaths separately;
multiple definitions alone do not prove that a pseudo needs global allocation.

Reusing a pointer for initial publication and later record work can exclude it
from local allocation. Separate the initial selection when only those publications
consume it. The new local may tie to a dying address input and change post-reload
store order without loop notes. A do-while-zero group is a separate change: its
`LOOP_END` splits first CSE, and CSE2 may then reuse a live base for later symbol
accesses. Check both CSE passes, allocation, call delays and the complete native
body.

In GCC 2.7.2, `birthing_insn_p` requires a direct `REG` destination; a `SUBREG` misses that
birth boost even with one definition. Trace adjusted priority and local intervals:
a local crossing no calls can still change global hard conflicts and reload
temporaries elsewhere. Compare call edges after reload. The pinned hard-SET loop
indexes call-used flags by word offset without adding the destination register
number, so a callee-saved destination can depend on the latest call. Verify both
schedules, allocation and the complete native body; types still require
representation evidence.

An internal width rewrite needs proof of its conversions on every baseline-defined
path, with accesses and ABI preserved. It need not recover target local
declarations. Trace tree folding and partial-register liveness: a narrowed sum can
become word arithmetic while its separate wide capture still emits a high-word
fill and occupies a pair. A lowpart use alone does not prove that upper-word work
is dead.

A projection local can start with its actual shared multiplier, then hold its
product and coordinate. A copy supplying the other projection can survive CSE and
keep the first quantity born before its origin addition. Local allocation then
cannot absorb that established destination into the origin input. Verify the
copy's real consumers, quantity deaths and origin-load assignments. Consuming the
final difference into that same local can also tie its absolute-value result,
change quantity priority and undo the gain. Check the complete register web.

A statement `if (distance < 0) distance = -distance;` can retain a branch, negation and join where the equivalent
ternary folds to `ABS_EXPR`. The join changes local allocation eligibility. Check load
sharing and quantity classes again; a surviving global distance does not establish
its register.

A magnitude assignment can still take an anonymous local difference as its
operand. When one word local represents successive real values, start with the
actual signed sample, then apply its subtraction and magnitude. Confirm the load
and arithmetic destinations after CSE; block membership and deaths, rather than
declaration spelling, determine local eligibility.

If an output initializer hoists across local arithmetic, inspect its hard-register
conflicts. A single-execution scope around the real producer group through its
consumed predicate can keep the initializer after that work. Check `LOOP_END`, both
schedulers and global conflicts; an old result overwritten on success may already
be dead on that path. Confirm the return register and guarded returns in complete
native output.

Global allocation can derive a general preference from an arithmetic source's
first operand and merge preferences from other dying global operands. The latter
merges copy preferences only for a whole-source register copy. Expansion precedes
conflict pruning, so a preference removed from an input can survive on its later,
nonconflicting result. Inspect both preference sets and actual conflicts.

An explicit shift can honor an assignment target where power-of-two multiply
synthesis creates a fresh result. Prove the arithmetic domain before substituting
it. Two surviving definitions remove the single-definition scheduling boost; an
earlier lifetime and inherited operand preference can defeat the intended reuse.

Locate the pointer's last access after scheduling before predicting an entry
register exchange. Assigning an input register to an earlier field load can
conflict with both the input and the still-live pointer. A global result's return
preference also does not reserve that register against local allocation.

A loop-invariant table base can affect allocation even when reload removes its
preheader load. If a shared base binding survives CSE, it can place that existing
instruction before another initializer instead of at `loop.c`'s hoisted position.
Measure competing live intervals after the first schedule, then verify
rematerialization at target consumers and the second schedule. The binding must
supply real consumers. Check the complete native diff.

Track a promoted narrow formal's raw word and mutable narrow pseudo separately.
Reassigning the formal can define only the narrow pseudo, leaving the raw word
local. A copy retained through combine can then share the incoming argument
register and disappear as a self-copy after allocation. Narrowing a real consumer
can remove an extension without restoring that copy. Check local allocation,
register assignments and the second schedule before attributing the loss to CSE.

A scope around an existing narrow parameter capture can change its weighted
references while combine still removes the incoming formal copy. Keep both
definitions in one basic block when that substitution is needed. Moving the
capture across a guard can preserve the formal and add a handoff even when it
fixes allocation. Check the complete register web and prologue before native
comparison.

Moving a real snapshot past an existing rejecting guard can remove its producer's
combine `LOG_LINK`. Loop notes alone do not create that basic-block boundary. Check
last-value propagation too: single-definition registers can remain valid across
labels. A surviving copy can become local and change input-register preferences;
inspect the entry and complete register web before the native gate.

Distinguish initially ready instructions from newly released predecessors in the
backward scheduler. A single-definition destination does not alone prove a birth
boost. At equal priority and dependence class, GCC 2.7.2 uses stable instruction
order. GCC 2.7.2 then checks potential hazards and can override that order. Follow
the ready list through hazard selection before predicting a changed lifetime.
Moving an existing pure binding across tied initializations can change which
predecessor is released first. The second schedule rebuilds that order from the
first schedule's output. Verify both ready queues, the complete register web and
the native gate before retaining an order change.

A later source redefinition can release a copy through an anti-dependence and
trigger its destination's birth boost before reload. Check which definitions
survive flow and combine before using real value phases to change that priority.

Flow precedes combine in GCC 2.7.2. Retargeting a self-source update into a later
real snapshot can leave its old SET count and weighted references, even when the
copy disappears. A surviving load can therefore miss its birth boost yet outrank
another local quantity. CSE may remove an adjacent snapshot before flow, so check
both CSE passes and the actual combine route. Derive ready priorities and quantity
weights from the dumps; counting surviving definitions is insufficient. Require
the complete register web and native gate.

Check simplifier entry conditions before predicting an algebraic fold. Equivalent
consumed arithmetic phases can reach different rules in a different order. A later
substitution may also cross an operand overwrite. Require the removed operations,
surviving counts, actual intervals and complete native output. Do not add
disposable arithmetic to alter allocation.

When packing disappears during combine, inspect surviving `USE` instructions. GCC
2.7.2 can preserve death notes this way. Register-class analysis skips their
costs, but reload can still allocate stack homes. A `USE(MEM)` may emit nothing while
its frame remains. Check the final frame and surviving producer before claiming
that deleted packing preserves a useful scheduling quantity.

Check the source pseudo's `reg_n_calls_crossed` before predicting initial readiness. GCC 2.7.2
orders reads of a pseudo with zero calls crossed before the next call. That call
can release the copy and trigger its destination's birth boost. Moving an existing
last use past the call can change this dependency. After rescheduling, a
block-local pseudo's count can become zero. For `REG_BLOCK_GLOBAL` pseudos, the scheduler
retains the previous count when the new count is zero. The retained count can
exclude call-used registers during allocation. A stack store created by reload
does not establish a memory dependency in the first schedule. Trace the earlier
pseudo's call crossings and dependencies, then check the reloaded access and
second schedule.

When a pointer copy survives CSE but a later store uses the copied base, trace GCC
2.7.2 `optimize_reg_copy_1`. It forwards source uses through the source's full-mode death.
Definitions of either copied register and control or loop boundaries stop the
scan. Preserve the raw source through CSE2 and compare both schedules. A copy can
stay after the store through local allocation, then move earlier only after
reload. Before reload, one surviving SET and liveness at block exit can give the
copy birth priority that keeps it late. Separating actual pointer capture phases
can supply that condition while preserving every access. Check the complete
register web as well as copy timing, then run the native gate. If the copy already
precedes the store during allocation, require a real stopping condition before its
source dies. Source order or qualifiers alone do not stop forwarding.

Global allocation also reserves preferences. In GCC 2.7.2, `prune_preferences` collects
lower-priority conflicting pseudos' preferred hard registers in `regs_someone_prefers`; `find_reg`
avoids them on its first pass. A raw value can outrank a narrow copy and still
avoid its argument register. Inspect both preferences and conflicts in `.greg`
before changing reference weights. `set_preference` looks through one operation and a
`SUBREG`, so a promoted narrow argument can give its source that preference. Trace
the argument SET through combine; a direct memory-to-argument load gives a removed
local no preference. Use real value phases; never add a consumer or extend a
lifetime to create a preference.

Local allocation uses interval hard-register occupancy without `regs_someone_prefers`. A local can
take an incoming argument register after its entry use ends, then create a hard
conflict for the overlapping global argument value. Reusing the local for later
real phases can make it global and remove that conflict. The argument may then
retain its preference even when the new global has higher priority. Compare `.lreg`
assignments and `.greg` conflicts after changing allocation classes.

A pseudo's own preference can cancel a same-size reservation in `prune_preferences` without
guaranteeing allocation. Reuse only nonoverlapping real value phases and trace the
later argument that supplies that preference. Pointer/numeric reuse can weaken
signed-byte facts across labels. Keep the actual signed-byte sample separate from
its word argument when that restores target extension and register web. Reusing
another byte local can change loads at its other consumers. Check complete
combine/allocation output and the native body before applying the frame lever.

Trace the consumer when a narrow snapshot disappears in CSE. A signed comparison
can use a paradoxical `SUBREG` that CSE replaces with the raw word; a direct
unsigned call argument can use `ZERO_EXTEND` and retain the snapshot. Check the argument
preferences after combine as well. A conversion next to its call can fold into the
hard argument, while a real argument calculation before an existing guard can keep
its pseudo and preference. Preserve the actual value phases and inspect conflicts,
reserved registers and full native output.

A full-word capture can keep a signed halfword comparison and a halfword store on
one pseudo. A cast at the call assignment can leave the narrow snapshot and CSE's
raw-word substitution intact. Check initial RTL and both CSE passes; preserve the
callee's return width and each consumer's retained bits.

`expand_preferences` also propagates preferences through a non-copy SET when its destination and
dying source are nonconflicting global pseudos. This includes a load from a dying
pointer. Trace those links before `prune_preferences`, which can remove a preference from the
value while leaving it on the pointer.

Calculate local priority for the complete tied quantity. GCC 2.7.2 uses `floor_log2(refs) * refs * size / (death - birth)`, so
crossing a power of two can change allocation more than the added reference
suggests. A real coordinate operation that includes its final origin bias can
cross that threshold without adding an instruction. Keep the initial width and
later upper bound separate when a CSE boundary otherwise leaves two definitions on
one pseudo and excludes it from local allocation. Check the merged quantities
again after every scope change; a correct schedule can still exchange the byte and
position registers. If the following real operation already orders an input
capture, remove the capture's redundant scope before adding another boundary.
Keeping the input outside that operation can preserve the required order without
inflating its quantity's references. Check both interval lengths and weighted
counts again.

Sharing a word result at its stores can remove a narrow copy without changing
allocation. Reordering proven independent stores can lengthen one quantity's
interval and shorten another enough to reverse allocation priority. Check both
schedules. GCC 2.7.2 rebuilds LUIDs from the order entering each scheduling pass;
a source reorder erased by the first schedule cannot change a later LUID tie. A
store moved later to extend a quantity's interval before allocation can move
earlier after reload. Compare ready priorities and per-pass LUIDs of surrounding
independent stores. Reordering those stores can preserve the longer interval while
restoring publication order; require full native comparison.

Use the allocator's half-instruction intervals. A normal `SET` births its output
at `2 * instruction_number`; `CLOBBER` uses the preceding half-slot. An address that dies at a load
therefore does not by itself exclude that register from the load's result.
Reconcile births, deaths and tie order before predicting a register from an
apparent address overlap. Preserve real operations and re-gate.

At a narrow capture, trace later uses of its word producer. A calculation held
beyond a scope boundary can keep that word live and prevent coalescing. Keep
related calculations together when their dependencies permit it, then verify the
death note, allocated registers and native load delays.

For a raw bound and a selected narrow copy, trace their overlap at the comparison.
Capturing the existing comparison result before the copy can let the raw source
die at that copy. Global allocation processes source deaths before destination
births. Preserve branch polarity and effects, then inspect scheduling,
interference and both selections in the native gate.

For division, include unused remainder outputs in the allocation trace even when
no `mfhi` survives. CSE can forward a quotient and delete its copy back to a
source local, leaving the sample and divisor on a pseudo with two deaths. The
local allocator then excludes that pseudo. Split those real phases and inspect its
eligibility again. A later sample can also reserve an earlier global word against
the numerator; a separate local lets the allocator place that short sample first.
Assign a consumed mask result back to its real result variable when target masks
in place, then check the removed temporary and hard-register conflicts. Require
the native gate; each split can change the other path.

An operation scope also changes register-class costs. A product can become a local
LO-only quantity and remain live through the next multiply. Reload can then spill
it to a stack home, even when the following arithmetic still uses the MFLO
temporary and no load from that home survives. Inspect preferred and alternate
classes, the hard-LO assignment and reload spills before attributing a larger
frame to address-taking. Preserve arithmetic and re-gate.

In a sentinel loop, distinguish a loop-owned `break` from `return` before tracing
rotation. GCC 2.7.2 can rotate an exit to the loop's own end label; a return
targets the function epilogue. Duplicating the entry test can preserve a named
address calculation that CSE2 then forwards into a reduced loop cursor. The two
quantities need not coalesce, leaving an extra copy. When that pointer has no
independent consumer, direct record-relative dereferences can remove the duplicate
quantity. Check the chosen displacements, empty-table exit, allocation and both
schedules and re-gate.

For affine record addresses, inspect GIV replaceability before induction merging.
A reused parameter can fail the first-definition check and lose address derivation
across a loop branch. A fresh local for the real per-record tail can pass that
check and let its field addresses share one reduced cursor. Confirm the merged
class, both cursor updates and complete native output; algebra alone predicts none
of those choices.

Shared accepted returns can lower a hoisted narrow result's weighted references
without changing the final branch-delay copies. Preserve every guarded read, then
trace conversion uses, global priorities and conflicts. Check the final control
flow and complete native gate before attributing a register change to that merge.

A global accumulator can inherit hard-register conflicts from its earlier real
phase. Reusing it for a later, nonoverlapping accumulation can therefore change
allocation even when neither value crosses a call. GCC 2.7.2 accumulates conflicts
for the whole allocno. Require a complete definition at each phase, preserve all
accesses and arithmetic, and inspect the shared pseudo and complete register web.
Independent locals do not inherit each other's conflicts.

Read `expr.c` for promoted-variable conversions and `combine.c`/`loop.c` for known bits and
induction rewrites. Predict which temporary survives and which instruction
changes. Verify that prediction in before/after RTL and a supported live
comparison. Do not infer exact allocator causality from matching scores,
debug-register names or source formulas without accounting for suggestions and
interference. Keep flags fixed; no automatic flag catalogs or compiler-variant
batches.

When a halfword store/readback becomes an `andi`, inspect the stored value's CSE
quantity. Separate pending and sampled locals can still forward that value.
Reusing the consumed pending word for the next real slot read can end that
availability and restore the load. Preserve every memory event and check the
subtraction range before removing a narrowing conversion.

When strength reduction removes a real record-pointer capture, inspect GIV
replaceability in `.loop`. GCC 2.7.2 requires an unconditional definition or all
uses after it in one basic block. Capturing after an existing length guard can
fail that test and retain the cursor copy when uses cross blocks. Preserve
empty-record handling and inspect CSE2, allocation and the native gate. Do not add
a guard or consumer solely to preserve a copy.

A consumed definition before the loop can also prevent whole-GIV replacement: GCC
checks that the GIV definition is the register's first recorded reference. Reuse
only real phases, such as the table head and later selected record. Strength
reduction can still introduce a cursor-initialization copy across a guard. Placing
the real initialization after the existing guard can put its arithmetic and that
copy in one basic block, enabling combine to retarget the producer. Verify both
stages, iteration counts, terminal address arithmetic and the native gate.

When loop motion hoists a table base into an extra saved register, source
parentheses may leave the same canonical address tree. Trace the invariant in
`.loop`. A cursor that consumes the table base and selected-row address before its
later work-record phase can keep the base inside the loop. Check its actual
definitions and every later use before accepting the allocation change.

GCC 2.7.2 `make_regs_eqv` ranks equivalent pseudos by their whole first/last UIDs. Reusing
a raw address for a later value can make CSE prefer that address for earlier loop
accesses. Shortening it can instead leave a single-use load/copy pair that `combine`
folds into one load. Trace both passes. Neither result justifies adding a
consumer, access or unrelated value phase to keep the copy. The longer-lived
equivalent pseudo becomes canonical only when its first or last reference lies
outside the current CSE scan range. GCC 2.7.2 ignores `LOOP_END` in the second pass
and can scan a larger path, leaving both references inside and restoring the older
representative. Compare the `Processing block` ranges and first/last UIDs in both dumps. Block
skipping can cross a branch around NEG without invalidating an unchanged pointer
equivalence.

Use the reference bounds scanned before each CSE pass. CSE can introduce later
consumers without refreshing those bounds. A reused pseudo may then become
canonical and acquire a later call argument, extending its lifetime across a call.
Check later call arguments before assuming the phase ends at its first call.

For a promoted narrow read, track its `QI` or `HI` memory value separately
from the `SI` result. With `flag_force_mem`, overwriting the promoted index can leave the
narrow memory equivalence available. Moving a later read before the intervening
store can then merge the samples. Verify invalidation of the memory representative
in both CSE passes; a later combine fold cannot undo earlier sharing.

An intervening word or halfword store need not invalidate a fixed scalar read. GCC
2.7.2 CSE classifies a varying `PLUS` address like a struct access when deciding
which memory values to invalidate. Clearing `MEM_IN_STRUCT` alone does not change that
rule. Preserve known members; hiding their address or adding volatility is not a
repair.

Prove a scratch-record view from original accesses for each phase. A member read
can lose its CSE equivalence after intervening stores where a fixed scalar read
survives. Do not infer a permanent record from adjacent fields. If a new base copy
survives, trace whether one pointer serves the real phase while independent
accesses retain their original address forms. Check both CSE passes, sample order,
relocation pairs, frame and the complete native body.

Recheck those lifetimes before CSE2. The driver rescans register references after
loop and jump optimization. A later phase canonicalized away during the first CSE
no longer extends the pseudo for the second pass. Check adjacent-copy reversal
when the load moves into the retained quantity. Use RTL arm order for this
comparison. The first jump pass can invert a two-return conditional and exchange
its arms before CSE, making the later source return an earlier reference.

An intervening real instruction can prevent adjacent producer retargeting without
preserving the copy. CSE can replace every copied use with the equivalent source,
leaving an unused SET in `.cse2` that flow deletes before combine. Trace the
consumers and `.flow` before assigning the removal to combine.

A consumed source can take a real helper answer or later sample before its
snapshot is used. Early dead-CSE counts uses across the whole pseudo; later
cleanup can remove the phase after it has preserved the copy. Canonical selection
also compares last references against the scan boundary. A shorter scan can
promote the snapshot, forward earlier consumers and remove interference while the
copy SET survives. Later real result or Boolean phases can keep target carrier
live beyond snapshot consumers and prevent that promotion. Verify actual consumers
in both CSE passes, global conflicts and the pass that removes each phase; require
no extra operations.

Preserving a handoff can require two real value changes. An operand overwrite
between producer and capture can block moving the producer. Overwriting the
producer's result between capture and consumer can block forwarding that result.
Use only consumed value phases and verify both overwrites survive CSE. Inspect
deaths, register classes and emitted lowword extraction. A surviving wide carrier
does not establish correct narrowing.

After CSE preserves the copy, recheck deaths and allocation. Several real phases
can exclude local allocation and change global priority, conflicts and
preferences. Inspect the complete register web before a native probe.

A shared return join can preserve a helper-answer phase that combine would fold
into a same-block return mask. A surviving snapshot can still become a self-copy
after allocation. GCC 2.7.2 `expand_preferences` merges preferences between nonconflicting
quantities when one dies as the other is set. Check source deaths, destination
births and full conflict sets before expecting a separate handoff.

When CSE removes a copy into an increment result, capture the existing predicate
before that copy. An earlier real sample of the same field can preserve the result
quantity through CSE2. Keep the predicate and copy after the preceding publication
operation's END, where first CSE would otherwise drop the comparison equivalence.
Include only the operation's real inputs. Check both scheduling passes, reference
thresholds, conflicts and full native output. A preserved copy alone does not
establish a gain.

If the first initialization store is distinct from later reduction stores, let it
consume the loaded address before capturing the retained loop cursor. That real
consumer can preserve the load/copy pair through combine. Inspect later jump
optimization for store merging and verify every executed access and post-loop
reload.

### Signed division expansion

When division arithmetic and allocation agree but the linked body lacks target
`break 7` and `break 6` checks, compare compiler assembly with linked output and trace
the effective assembler settings. Maspsx `--expand-div` can account for the nine missing
check words and resulting branch offsets without a C change. Matching keeps the
owning profile fixed; an assembler-profile repair needs explicit authority, both
pipeline suites in their required order, and complete live comparisons for every
affected function. When only one object lacks the checks, scope the repair to that
object's own `-Wa,--expand-div` entry in `config/compiler/object-flags.cmake`; the lane requests it and the parent edits the
shared config. Re-gate after the object rebuilds, because a cached object still
measures the old expansion.

### Boolean return expansion

Trace both jump passes when literal return arms become Boolean arithmetic. In GCC
2.7.2, a real shared success exit can prevent the first pass from hoisting a
literal out of a local diamond. The later pass can still merge a final zero
assignment with an earlier zero followed by a jump. A label with multiple
predecessors does not prevent that merge. Share only real outcome exits; check
whether the duplicate disappears, both guard polarities survive and delay-slot
reorganization preserves the complete result.

Where two independent table tests feed one boolean result and target branches to a
shared zero exit, keep each test's mask in its own comparison and share only that
zero exit. Sharing the success path shrinks the body and drifts the guard target;
the independent tests with one shared zero exit restore that target and remove the
materialised `sltu` result. Stronger rung.

If the last equality folds to `xor`/`sltiu` and a failure branch lands one word
past the expected epilogue target, try `if (a && b && c) return 1;` followed by `return 0;`. Combined failure
tests kept the extra word; a shared failure label restored size but not the match.

For join-spanning booleans or extra return copies, inspect initial RTL before
blaming CSE or allocation.

A narrow cast around a comparison need not create a narrow result phase. GCC 2.7.2
`convert.c` changes the comparison's type directly; assigning it to a word local
changes it back before expansion. Trace the assignment type and `do_store_flag` target
before predicting an anonymous temporary or preference.

Trace a boolean's RTL mode through branch combination. GCC 2.7.2 can rewrite
integer-mode `EQ(result, 0)` for a known zero/one result as `XOR(result, 1)`. That later
canonicalization can undo an earlier comparison simplification and leave a
condition the branch pattern rejects. Follow the transformation through backend
recognition before predicting that an inversion disappears.

GCC 2.7.2 searches before a branch for a delay-slot instruction before eagerly
scanning its arms. A real result assignment before the branch can therefore
determine the fill before fall-through work is considered. A target zero inside a
jump-delay sequence can still be stolen. Check shared labels, known bits, return
conversions and allocation. At a shared narrow return, multiple zero definitions
alone can leave known bits unknown. A real comparison definition can establish 0/1
bounds. Require the native gate and add no artificial definition.

An early return graph can still change during delay-slot reorganization. If a
constant return value is unused on the other path because a later call overwrites
the return register, GCC 2.7.2 can move it into the guard's delay slot and invert
the branch around an unconditional jump. Compare `.sched2` with `.dbr` before trying
another spelling of the same guard graph. Early branch agreement alone does not
establish the final return layout.

1. Compare `return condition;` with explicit constant-return arms:

   ```c
   if (condition) {
       return 1;
   }
   return 0;
   ```

   Keep operand calculations and memory accesses in their original locations.
   Preserve short-circuit effects, widths, signedness and return ABI. This lever
   applies only when the required result is exactly zero or one.
2. Pin dumps to source hashes and the unchanged compiler profile. Trace expansion,
   jump optimization, CSE, combine and local/global allocation. GCC 2.7.2 can use
   a join pseudo for expression returns but hard return registers for constant
   arms. Jump optimization can merge the arms, CSE remove duplicate comparisons,
   and combine fold the result into the return register. Verify each claimed
   change in RTL; pseudo numbers alone do not identify values across forms.
3. Measure with `bof3_harness({"action":"lift sweep"})`; require complete live byte equality and owning review.
   Restore neutral/regressive forms. Keep the conclusion profile-specific, not
   recovered source spelling or a universal CSE/allocation rule. Add no pins,
   dummy work or accesses.

Where guards share a rejecting outcome, literal zero/one returns can let GCC 2.7.2
hoist the default zero SET before the guard chain. A computed comparison arm can
fail the required single-SET shape. Trace the resulting hard-return-register
interference through allocation.

For promoted byte operands, XOR order can first reverse during combine's
complex-before-primitive substitution, even when initial RTL and both CSE passes
retain source order. Swapping the operands of `==` or `!=` between already
evaluated scalar locals can change this order. Preserve memory-read order and
re-gate.

For a narrow boolean return, keep a word local whose only definitions are zero and
the final comparison. Reusing it for arithmetic can preserve a narrowing mask or
add a return copy. A separate arithmetic local can still share the return register
when their intervals do not overlap. Check both expansion and allocation before
changing the return declaration.

If that flag still misses the return register, trace hard-register conflicts from
other value phases. Reusing real guard samples and comparison results can remove
short-lived temporaries that occupy the preferred register. Splitting an inline
field load from its subtraction can remove one such conflict. Preserve each read
and calculation; require the whole-function gate rather than treating the desired
register assignment as acceptance.

### Guard scheduling and value reuse

Use when guard loads/tests and a product/store chain have correct operations but
wrong order. Keep compiler/flags fixed; prove the first divergent pass.

1. In GCC 2.7.2 `sched.c`, inspect `birthing_insn_p` and `adjust_priority`. Before reload, a live
   destination with `reg_n_sets[i] == 1` can receive `max_priority` when `n_deaths == 0`. Scheduling runs
   backwards: a boosted guard can land late in forward order. Check adjusted
   ready-list priorities, not raw priorities alone.
2. Test count-to-boolean reuse with two real consumers:

   ```c
   count_or_ready = stage[2];
   count_or_ready = i < count_or_ready;
   ```

   Use the result as the guard; repeat at target latch. Preserve guard reads,
   paths and call/store order, including `continue` paths. Confirm both definitions
   survive optimization and remove the observed boost. Count them immediately
   before scheduling. A narrow final update can survive CSE as a named assignment
   while its consumer already reads the word temporary. Combine then removes the
   unused capture, leaving the scheduling boost. Dummy assignments, duplicate
   reads and invented dependencies remain forbidden.
3. Separate scheduling from allocation. Correct order can still use wrong
   registers. Trace `.lreg`/`.greg`, block-local versus global allocation,
   suggestions and conflicts. After consumption, test a sample local reused for a
   real loop-scale operand; a shared sample-result local may instead force both
   results into one wrong register. Every value needs a genuine consumer.
4. Bind before/after dumps to source hashes. Verify predicted order and register
   changes, then full function/readonly bytes through `bof3_harness({"action":"lift sweep"})`, live gate and
   independent review. Freeze the candidate during review. This lever is
   profile-specific evidence, not a universal spelling or proof of original C.

When a guard skips a loop's offset setup, bind the loop-invariant step and count
to locals before the guarded offset initialization. Moving only the offset
initialization under the guard left 1 insn short; capturing those values before
the guard matched on the stronger rung.

When a shared phase local restores a loop's frame but leaves a loop-invariant
literal's load at a later index, define the loop counter before that phase and
size the shared local to its real quantity: narrow for a narrow scaled offset,
word for a sample. Phase sharing, counter position and the shared local's width
closed three separate residuals in one retained partial; phase sharing restored
the frame, counter-first fixed the literal index, and the matching width closed
the remaining registers. The partial reached exact only with all three on the
stronger rung.

### CSE lifetimes and commutative targets

Use for an early saved-argument copy or a persistent commutative operand swap.
Keep owning settings fixed; inspect that compiler version, recipe and patches.
Nearby-version source supports a hypothesis, not owning-compiler proof.

For an inline indexed address, inspect initial RTL before blaming CSE. GCC 2.7.2
`expr.c` can expand multiplication under `EXPAND_SUM` but emit a shift separately.
Equivalent power-of-two indices can therefore start with opposite `PLUS` operands.
Prove the promoted index range and inspect the complete output before retention.
When first diff is a mask destination or a shift that lands after the symbol's
low-part add, keep the fixed base in its own word local, widen the masked column,
shift it, then add the shifted value into that base in place. Folding base, mask
and scale into one indexed lvalue lets the shift follow the symbol add and trades
the mask register; pointer locals measured worse. The separated form closed a
retained partial only after those three changes composed on the stronger rung.

If a shared record stride forces an early argument copy across conditional field
accesses, recompute `record * stride` inside each field's offset scope. Separate scopes alone
kept the copy; per-field multiplication removed it on the stronger rung.

If both axis biases and the next call's argument setup differ, check for fresh
halfword loads between lookup and linking. On the stronger rung, scoping each
`s16` origin to its axis lookup and using separate link locals restored all
three.

1. For entry copies, trace `cse.c::make_regs_eqv` and `canon_reg`, then scheduler and allocator output.
   GCC 2.6.3 can prefer an equivalent pseudo whose lifetime extends further beyond
   the block. After the argument's final consumer, test reusing the formal for a
   later real index or control value, beyond the saved copy's last use. Preserve
   the saved value, ABI, signed indexing and conversions on every path. Confirm
   canonicalization and call-delay placement in RTL; source assignment order alone
   does not establish the cause.
2. For operand swaps, inspect `optabs.c::expand_binop`. GCC 2.6.3 can swap commutative operands when
   `target == op1`; reversing source operands alone can normalize back. Test a distinct
   genuine result before consuming it:

   ```c
   product = channel * fade;
   fade = product;
   ```

   Preserve signedness, product range, shifts and rounding. Keep both assignments
   only when the product and copied value have real consumers. Confirm RTL avoids
   the swap and allocation coalesces the copy without extra instructions. Byte
   equality alone does not justify an unsigned product or changed narrowing. Two
   sums in one body each need their own destination: splitting only the first or
   only the second scored 75/76 with that swap still open, and the two splits
   matched only with the index expression written inline; a named index local
   beside them let the loads hoist into the delay slots, six instructions worse
   and 8 B short. Source-operand reversals, offset locals, in-place arithmetic and
   cast spellings measured neutral at the same count, so the destinations and the
   inline index are the shape. Pointer addition can canonicalize the base first
   even when the source writes the offset first. For a proven 32-bit PSX address
   calculation, an explicit word-address expression can retain target operand
   order. Verify the pointer round trip, offset bounds and both RTL operands. Keep
   the evidenced base and do not claim the cast is portable.
3. Measure each predicted effect and their interaction through `bof3_harness({"action":"lift sweep"})`. Bind dumps
   to source hashes; inspect the complete register web and memory events. Require
   full function/readonly bytes, live gate and independent review; freeze during
   review. Treat success as profile-specific, not original-source recovery or
   permission to add dummy uses, aliases, pins or barriers.

### Narrow load sharing and real value reuse

Use for `lh` plus `lhu` from one address where original uses one signed load
and a register copy, often in a branch delay slot. Keep declarations and flags
fixed.

1. Bind `.cse`/`.combine`/`.lreg`/`.greg` to source/compiler hashes. Trace narrow `HI`
   value, signed `SI` consumer and all later definitions. GCC 2.7.2 `combine.c::try_combine` can
   split a narrow-load/sign-extension `PARALLEL` into signed load plus copy. Its
   `reg_nonzero_bits` guard rejects a narrow destination assumed zero-extended. Later
   definitions can change this global fact despite nonoverlapping runtime
   lifetimes.
2. Reuse the consumed narrow local for existing real work. Example: carry the
   complemented unsigned status byte through `s16` for an existing bit clear:

   ```c
   /* pending is s16; its previous value is dead on this path. */
   {
     u32 slot = *selected; /* selected already points to volatile u8. */
     pending = ~records[slot].status; /* status is u8. */
     records[slot].status = ~(pending | 0x10);
   }
   ```

   This replaces `records[*selected].status &= ~0x10`, not an extra operation. For unsigned `u8` on the 32-bit
   target, the promoted complement ranges from -256 through -1 and fits `s16`;
   `~(~status | mask)` equals `status & ~mask`. Re-prove widths, promotions and narrowing for other
   fields/masks. Evaluate target index once; preserve status read/store and
   ordering. Require the old value dead on every incoming path and a definition
   before every later use.
3. Subtraction-result reuse can clear duplicate loads but tie output to the input
   register. Constants/booleans/masks may fold away without changing known bits.
   Word promotion can remove internal `USE`s and change frame size; trace [orphan slots](#orphan-stack-slots),
   never pad. Identical emitted forms share one optimizer class; retry only with
   changed compiler evidence.
4. Use `bof3_harness({"action":"lift sweep"})`; require predicted load/copy change and inspect full frame, CFG,
   register web and memory events. Confirm current dumps before causal claims; a
   compiler rule plus exact bytes does not prove every intermediate fact. Finish
   with live whole-function byte gate and required semantic review. No dummy
   complements, discarded values, duplicate accesses, new volatility, pins or
   barriers. Treat as profile-specific hypothesis, not preferred spelling or
   recovered original source.

## Runtime evidence

Use `psx-rizin` for original call/access questions and `psx-emulator` for a bounded behavior
question. Define inputs, selected PCs or writes, stop and coverage before
execution. Natural observations and host-directed calls are different evidence.
For controlled calls, verify original overlay/helper residency, code identities,
register/stack setup and every host edit. Compare original and candidate from the
same supplied state. Keep proprietary captures local.

Check maintained receipts and current/staged input hashes. Version scripts before
changing them; an old receipt with a changed original script path is historical
staged-script evidence, not a current-input pass. Exec snapshots are
pre-instruction observations. Compare actual arguments, helper returns, memory
events and outputs; classify code, saved-return stack, timing and device
differences separately. A passed mission, sampled equality or narrower argument
range cannot replace full source-domain reasoning or live byte equality. Runtime
can expose wrong behavior labels; it does not prove an allocator explanation.

## Storage and analysis context

Pad/layout checks include real field offsets, size, BSS order, GP reach and
following symbols. Prefer owning explicit padding symbol, not universal macro.
COMMON may reorder by name. Prove the owning storage declaration and linker
placement under the attached profile; a layout discrepancy grants no flag changes.
Shared strings/tables need existing extern ownership, not phantom local static
`.rodata`. A count-prefixed row list that continues a count at +1 spells its rows as
a one-element array member (`u8 count; Row rows[1];`), the C89 way to keep the rows' offset a folded
displacement.

Separate Splat code/read-only jump-table objects can obscure m2c flow. Inspect
label resolution through owning generated-layout tooling; no handwritten assembly
workaround or unreviewed boundary change. m2ctx needs
declarations/types/prototypes/macros/helpers, not unrelated bodies/static data
that shift rodata. GNU assembler GTE spelling may use exact `.word` only in
generated/SDK assembly, never C matching technique.

**Jump-table placement.** A reviewed manifest row controls comparison link
only. Check generated `linker.ld` with parent for payload placement: `.rodata`
may group by segment even for a table inside `bin`.

- Leading table data: include `[[matching.section_placements]]` with function,
  section, original address and table size alongside C. Comparator lowers only
  that section's alignment to largest power of two dividing address. It checks
  every emitted word against payload, including unowned slots.
- Equal `.text` size but low count starting at table-base `lui` or case-word
  `lw` displacement: check missing row before arm shape. Misplaced words can
  compare as instructions and shift branch displacements. With wrong arm
  lengths, place first to isolate hunk. Row can still refuse differing case
  words; verify arms before changing address/size. Restore row once arms agree
  (four instructions recovered at equal size).

**Effective addresses.** `lui at,0x8015` plus signed `0x930C` resolves to
`0x8014930C`; `0x8015930C` needs `0x8016`. Wrong names still link. Verify map,
bindings and receiving payload, not donor run start.

- Bind at word receiving scaled index, possibly interior. Two dispatchers can
  differ only in that immediate. Reuse reviewed data-row name if present.
  Runs crossing boundaries and published interior addresses need no row split
  or extension. Keep field at element offset 0 if symbol already names first
  access; double displacement enlarges `addiu` by that amount at equal size.
- Verify each handler word and resolved owner. Packed trailing literals aren't
  handlers. Consumers determine extent, including external pointers or nulls.

A Splat `asm` span is not automatically code. Disassemble the span against the
target binary before treating it as a lift target: `bin/objdump -D -b binary -m mips:isa32 -EL --adjust-vma=<segment va>
--start-address=<lo> --stop-address=<hi> out/binaries/<target>.bin`. Text and table spans
disassemble as `.word` runs or implausible instructions and belong to a data or
rodata segment change instead. Measure span sizes from the segment list rather
than assuming a symbol name marks a function start: one `asm` span can hold
several functions, and its first entry can begin mid-function.

**Dispatch evidence.** Only code-pointer-run references means no in-image
`jal` caller. Read arguments and return use from consumer; bodies can ignore
passed words. Type published slot for indirect call, cast differing callee
prototypes. Index arguments or ignored results need no wrapper or per-callee
slot type.

- Number entries from run base. Forward index requires dispatcher base at or
  below entry. Check actual ranges: unscaled reader reaches only its base.
  One surviving reader identifies caller; stop searching for `jal`. Bounded
  or clamped indices can leave handlers unreachable. Retain table role and
  structural arguments, not an invented caller.
- Overlay entry can lack all in-image references. Use prologue and returns
  for boundary; absent `jal` or table word alone doesn't block lift. Verified
  area descriptor beside textbin pointer and handler-table base supports
  entry role, not caller or argument contract. Keep roles structural until
  consumer proof.

## Failure and capture

Compile failure is not diff or exhaustion. Compare known same-target function to
separate candidate from workspace/toolchain failure. Preserve last verified diff;
regenerate compile database when selected source settings are missing or stale.
Known sandbox i386 failure uses native-execution route, never C/flag churn.

Record reviewed reusable residual class, decisive clean-C shape, before/after and
eligibility in this skill's references through authorized writer.
Function-specific selectors/scores stay mission evidence; source retains required
metadata and rationale for opaque clean-C shapes, not campaign journal. Partial
evidence is not universal rule. Reviewer proposes wording; approval precedes
durable rule promotion.
