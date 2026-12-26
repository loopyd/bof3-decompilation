# Matching knowledge

Follow the [match-loop](match-loop.md) ladder. Before address or
qualifier changes read [memory API](memory-api.md). Every lever is hypothesis until
owning live native comparison; keep best coherent PRE and full attempt ledger.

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
| Wrong relocation/base folding | Read original's base register before choosing a symbol. A second address reached as a displacement off a live pointer (`addiu $a0,$s0,0x63C`) while the neighbour is still materialised with `lui $at` stays pointer arithmetic on that local: the compiler folds no two symbols into one base, so a symbol for the second address drops it. The fold also decides one address read two ways. When original materialises its base at a scaled-index read and again with `lui`+`lh` for fixed fields of record 0, keep the array for the indexed read and bind the record-0 view as its own symbol (a same-map `view = array;` alias, reviewed for address and access identity); one declaration for both reads (array of the record type, or a cast of the array) shares or materialises one base, spills it and grows the frame. Folding the displacement into the indexed read (`base[0xE96 + i * 5]`) measured 239 of 317 with the index spilled to a `0x50` frame; naming the second address measured 280 of 318 at four bytes over; one pointer to the region plus `u32 offset = i * 5;` measured 311 of 317 at original size, so an index that spills on this shape is the fold, not allocation. Linker bindings keep both names. A same-map alias avoids duplicate ownership; Splat gets only the owning row because it rejects aliases and duplicate addresses. |
| `addu $at,index,$at` versus `addu $at,$at,index` | Named extern array can shift expansion to assembler; never pin scratch `$at`. What decides is a fixed-address base, not a constant scale: a scaled byte subscript on a named table measured one instruction short on the swapped `addu` in four symbol-based spellings (named-array subscript, `(u32)sym + off`, pointer add, offset local), while the fixed-address lvalue produced original `addu $at,index,$at` both with the scale inside its constant (`PSX_REF(u8, base + i*STRIDE)`) and with a runtime offset added outside it (`*(u16 *)(PSX_PTR(u8, base) + off)`) |
| Fixed-address constant steals entry copy | A named extern binding can prevent constant-address CSE, so verify the entire register web. A fixed-address scalar read and written back later steals it too: bare `g += 1` splits the symbol into `lui` plus displacement per access, while one pointer local (`p = &g; *p = *p + 1;`) keeps original's single base and clears that entry-block difference. The split covers any two accesses to one cell: where original materialises one address and reaches both a load and a store through it, build gives each its own `lui`; a cast dereference of the symbol's own address (`*(u16 *)&g \|= K`) folds the address back into `%lo` and restores the miss, so the named pointer local is the form. Choose per access. One exact body kept a halfword address in a pointer local while reaching its same-page neighbour through folded `%lo`. Preserve volatility in either form; matching address formation does not authorize removing qualifiers. A pointer local's assignment position is no lever: assigning before and after the store group both measured exact at the same count and size, so keep the reviewed donor's order. A cell the body both stores and uses as a base takes a third form: bind the extern as an array of its element type and write the scalar access as element 0 (`extern u16 D[];` then `D[0] = v;` beside `p = D;`), which keeps one symbol for both uses; the scalar extern folded that address into `%lo` at the store and the separate pointer local needed its own base. The same declaration closed a read-only cell read twice, whose scalar spelling folded a base per site instead of re-reading. Element 0 is the reviewed address, so this owes no stride or layout change. A read-only fixed-address scalar read at several sites across calls takes one pointer local the same way when the original holds that address in a register across them: bind it at the first use (`p = &cell;`) and read `*p` at each site, while spelling every read as the named extern rematerialises the base per site and leaves the body short at the original size. A fixed-address cell the body clears and also uses as the base of a displaced argument address takes one pointer local for both uses (`state = &cell; *state = 0; f(state + K);`): spelling the clear and the displaced address as separate constant expressions measured 74 of 98 instructions at the original size, while one local serving both matched |
| Frame and size already equal, but the count stalls and each arm's base sits in a different register than the payload rotates | Own the base inside each arm and declare it with its initializer there (`T *p = &cell;`), which gives that arm's web the register the payload rotates. Function-scope temporaries, block-scope value temporaries and the same declarations in swapped order all measured the same short body at the same size, so no statement order closes it: that plateau is allocation-scope work, not another arm rewrite. Count that ownership per base, not per arm: where an arm reads two pointer-cell bases, owning only one of them measured 45 of 59, below the untouched plateau, so scope every base that arm reads. One scope out is not enough: a cell pointer declared at the loop body's head, before the guarding `if`, measured ten instructions short at the payload's size with the first difference at index 1, while the same pointer taken inside the arm matched, because the wider scope materialises the address on both paths |
| Saved copy moves to entry or commutative operands stay swapped | Trace [CSE lifetimes and commutative targets](#cse-lifetimes-and-commutative-targets) |
| First mismatch stays at one entry-block offset through width, mask and cast probes | Reorder the loop-variable initializer statements (`i`, destination, source); declaration order does not move it. One measured order was exact, another pushed the mismatch later at a lower score. When that block also materialises a fixed-address base, order each zeroing against it separately: hoisting both above the base measured 96/98, the reversed pair 90/98, and the split matched. The later zeroing's home, plain statement or `for` initializer, measured the same, so the split is the lever. In a two-base table clear, moving only the counter zeroing between the base initializers improved 15/16 instructions to 16/16. The rule extends to two fixed-address pointer locals assigned before a loop: assigning the cell base before the record base closed a three-instruction residual at unchanged size where the reversed pair stayed short. Apply this when the first mismatch is an early initializer's register, whether the counter clear or a later loop local's setup, not as a general ordering rule; reordering two loop-local initializers after the count closed a retained partial at the stronger rung. A call in that chain is ordered pairwise and as one chain: with a setup call, the counter clear, a base pointer and a following call's arguments in one entry block, each single move measured the same or one instruction better, and only setup call, then counter clear, then base pointer matched, because the following call's argument setup is emitted where its preceding statement sits. |
| Two sequential copy loops share one counter and the second loop's source/target registers are swapped or its setup lands early | Give each loop its own source and target pointer locals and initialize each loop's count, then target, then source; reusing one pointer pair across the loops, or assigning count after the pointer pair or the source before its target, leaves the second loop's pointer registers swapped |
| A pointer-increment rewrite loop trails one instruction, first difference the pointer's `addiu` scheduled early | Write the body with indexed subscripts (`t[i] = s[i] | K`) instead of post-increment pointers (`*t++ = *s++ | K`): the indexed loop matched at the original count and size where the post-increment body held one instruction short under both `for` and `do`/`while`, and separate `t++; s++;` statements or a moved `i++` did not close it. Both indexed loop wrappers matched identically, so the subscript form is the lever and the wrapper is not |
| An `andi 0xff` truncation on a copied byte where original sign-extends (`sll`/`sra` of the byte) | The byte is signed: reach it as an `s8` lvalue or hold it in an `s8` local, since a `u8` spelling forces the mask. A narrow stored seed takes the same type: the same bits came out `0xfdc0` from a `u16` local where original's `li -576` sign-extends, and an `s16` local carrying the negative value cleared that word. Mask and allocation are separate residuals there: clearing the mask moved 25 of 32 to 26 with the base register still swapped, and only a second pointer local for the other cell read reached exact. The local is not a cast at the test: an inline `(s16)` cast on the decremented field left `andi v0,v0,0xffff` at 39 of 40 where original narrows at the assignment with `sll v0,v0,0x10`, while the `s16` local holding that stored value matched. A cast at the test is no substitute where original's extension comes before it; a computed value narrowed at its test does take the cast. |
| First difference is one masked truncation whose only delta is its destination register, at near-equal count | That register is a symptom of which adjacent store consumes the byte first, not of the mask: transcribe original's store order. Holding the offset form fixed, moving one store ahead of three sibling stores measured 53 of 82 at 324 bytes, then 82 of 82 at the payload's 328. The offset form is a separate residual: a six-byte struct-pointer spelling stayed 36 to 40 bytes under in both orders, so settle the element form before reading store order as a size miss. A swapped mask destination that survives store-order, mask and declaration sweeps on a call answer feeding a strided index belongs to the index form instead: declare the index local `u32` and compute the offset as one `index * stride` into a `u32` offset; a `u8` index local or shift-add chain kept the mask destination swapped, the `u32` index and one multiply moved the first mismatch off the mask, and the span-loop pointer rule above closed the rest |
| Two index locals assigned from masked call results and used as subscripts of one byte array | Declare each local at the masked operand's byte width (`u8`), not `s32`: the wide locals let the build issue both `andi` masks before the two `addu` index adds, one instruction short at original size with the original's add between the masks missing; the `u8` locals keep each mask beside its own add and matched the original count and bytes |
| Extra sign extension or `andi` | Prove signedness, width and necessary mask; never guess from a decompiler. Narrowed `volatile` cell read into a wider index: reading it through a non-volatile byte view drops the mask. Redundant `andi 0xFF` on a byte original's load already zero-extended: write the widening conversion at the use, as a cast. Where that byte is used again, the mask is wrong too: it keeps a second masked byte in a temporary through the compare and re-masks at the later use (one instruction and four bytes over, first difference on that temporary), while `(u8)value` at the compare matched at both local widths; a `u8` local instead moves the mask onto the producing call's result and can change the compare's signedness. Read the condition off original as one `andi` with no kept copy, and keep a byte-validity guard as its two tests (`!((u32)mode < 2u || mode == 2)`); folding them into `mode <= 2` emits one compare where original has `sltiu` plus `addiu`/`bne`. An argument mask original lacks is the callee's declared parameter width, not the argument expression: a `u16` parameter emitted that mask before the `jal` with eight extra bytes; dropping the call-site cast measured the same; declaring the parameter `u32` removed it and left the argument's `addiu` in the delay slot. Take the width off original's argument register, since sources on other targets may declare that callee narrower. With the narrow formal in place the mask folds away, so a masked and a bare argument compile alike and owe no probe. Read the same width off the callee's prologue: `sll`/`sra` per parameter means signed narrow parameters; declaring them wider drops that extension and leaves the caller's argument setup short. A byte-cell load combined with a mask in one assignment to a narrow local emitted an extra `andi 0xff` (one instruction and four bytes over); splitting it into a load statement then an in-place `&=` on that narrow local removed the extra mask, while a wider local lost instructions; the residual closed a retained partial only on the stronger rung. The same split covers one narrow field feeding two shifts: load it separately at a sibling's field width and apply the mask once before both shifts. Per-shift masks add a duplicate `andi` and schedule the first shift early. A byte argument reused both as a stored byte and as a widened base keeps a byte-width capture (`u8 captured = index;`) and splits the widened assignment from its constant addition (`slot = captured; slot += K;`). A word-width capture lets CSE forward a zero-extended value and drops the copies and argument masks, and the byte capture with split addition restores them. This closed a retained partial at the stronger rung. |
| First difference is the source register of the `sll` that narrows a computed value: a fresh copy where the original shifts the value's own register | Convert at the comparison, not into a local: an `s16` local copies the value, so the shift extends the copy, while an inline `(s16)value` cast at the test extends the value's own register. The inline form reached the full count where the local stayed one instruction short at unchanged size, and assigning through the local with the implicit conversion reproduced that residual, so the named local is the fault and the cast's spelling is not. A store of a shifted value splits the same way: a wide local with a cast at the store (`(u8)(count << 5)`) matched, while masking that shift (`(count << 5) & 0xFF`) measured 45 of 51 with the body four bytes short, and a `u8` local taking the shift carried the same shortfall. A masked counter feeding both a shifted store and a shifted call argument splits the same way. Keep the local at the unshifted field width, write the store's shift and mask independently, and shift that narrow local again at the argument. Sharing a shifted temporary, folding the mask into the store expression or shifting a fresh copy beside the store left the copy at the shift or changed the body size, while the split form matched at the original count and size. This closed a retained partial only on the stronger rung. |
| Halfword field load feeding a scaled offset is split into a load assignment and a `<<=` statement, count two short at original size | Fold the load and constant shift into one assignment expression (`offset = (*(s16 *)(p + K)) << 1;`). The split pair measured 109 of 111 instructions at the original bytes in either position around the neighbouring record-byte store, and moving only the load changed nothing, so the statement split is the lever and its position is not |
| Count near-equal or several instructions short, with the first difference the destination register of an operation whose operand both arms define, consumed after the join | The build shares one value across the join, so that op overwrites its own source; original's fresh destination means each arm computes and stores its own. Sharing the value measured 55 of 59, duplicating the op and store into each arm 59 of 59. A shared local followed by one join store measured 24 of 33 instructions with the value in an argument register. Writing the store in each arm matched 33 of 33; the compiler merged the stores at the join. The same per-arm placement fixes a reload at a branch join: when a CSE label sits before a cell reload where the original reloads after both arms' field updates, move the common field update into each arm and leave the following field copy after the join; the reload then lands after both updates and closed a retained partial only on the stronger rung |
| A byte-width row counter feeds two masked handle or field reads and CSE gives both masks one pseudo, so the `andi` in the delay slot writes the counter's register instead of its own | Declare the row counter `u32` and read it through `u8` views at its test, shift and compare, with each handle masked as a word. The word counter keeps the byte subreg's zero extension and the mask as separate operations, so the delay slot regains its own destination. Capturing the combined field in an `s32` local instead grew the body and stayed short of the original; the word counter with byte views closed a retained partial only on the stronger rung |
| A value selected in both arms of an `if`/`else` and read later through a narrow signed type: the build emits a shift pair where the original reloads a signed halfword | Assign the destination lvalue directly in each arm rather than through a shared local or a ternary. A local or ternary lets CSE keep the selected value in a register and extend it with shifts, while per-arm assignment leaves the value in the cell so the later signed read reloads it with `lh`. This closed a retained partial at the stronger rung |
| A shift by a runtime count comes out `srlv` where the original has `srav`, or the reverse | A register-count shift takes its opcode from the operand's type, so read signedness off that word: `srav`/`sllv` mean a signed operand and `srlv` an unsigned one. Mask the extracted bits and cast at the shift (`(s32)(color & 0x1f) >> count`), because the same body's constant-count extracts stay unsigned and emit `srl`, so decide each shift from its own word |
| One derived value feeding two byte stores shifts logically (`srl`) where the original shifts arithmetically (`sra`), size already equal | Hold the shared value in one signed `s32` local for both stores: a `u8` local emits `srl` at the same size, and splitting the quotient from a `u8` mask leaves the count short. This closed a retained partial only on the stronger rung |
| Frame a few bytes short and the first difference is a halfword load from a frame slot (`lhu` off `sp`) | That slot's declared width is the lever, and this function's own prologue states it: an `sll`/`sra` pair on an incoming argument register means a signed narrow parameter, and an `lhu` of a stacked argument slot means an unsigned one, so declare those parameters `s16`/`u16` rather than `s32`. Three `s32` spellings differing only in casts and clamp arm order measured the same 19 instructions short at 4 bytes under, while the narrow declarations matched at the payload's frame size; the casts on the comparisons then measured identical, so drop them. Unchanged score and byte count across such rewrites is the signal that the width, not the spelling, is the residual |
| Two computed narrow values stored to adjacent frame slots and reloaded each iteration (`sh` then `lhu` off `sp`) | Declare them as a narrow array (`s16 v[2]`) rather than scalar locals, which keep the reloads in registers and land eight bytes under; the array reached the original size and count. Declare the halfword-proven parameters `s16` as well: wide parameters kept the prologue save order and two `addu` operands swapped at that same size until the narrow formals matched the whole body |
| Frame eight bytes long with every statement matching, where two halves of one 32-bit position word are read at different offsets | Keep the word one `s32` local and read its upper half through the halfword view (`((u16 *)&w)[1]`). A two-`u16` struct declared for that pair makes each address-taken aggregate take an 8-byte slot where the separate word locals take 4, so the frame came out eight bytes long with the first difference at the frame size, while the word plus halfword view matched at the payload's own size |
| First difference is the register of a `lui %hi` that builds one fixed address, and revised candidates differ only in which register carries it | That register tracks how often the address is built, not allocation: count original's `lui`/`addiu` pairs for it against the candidate's at the same sites. Revisions that changed only the carrying register moved the count by tens at unchanged size and left the first difference on the same site; it cleared when the address was built once and copied. Respelling the load that consumes the base (cast, array form, widened local) kept the same offset and count across three variants, so an offset that survives variants of different statement classes names the base local, not the statement at that site. Where the base is built once, read the width of other locals live across its load before respelling the load: a value local whose only observers are byte stores is wider than anything reads, and narrowing it from `u32` to the store's width closed a body that thirty ledger variants could not move past 81 of 84. Equal build counts do not rule out shared allocator quantities. Two reads through one pointer local measured 16 of 21 at original size, first difference on the leading `lui`; the named cell for the read-modify-write plus a pointer local for the re-read and guarded store matched 21. When constant stores need separate cell reads, read the named cell at each such site and keep one pointer local for a consecutive byte-store group: sharing all reads measured 12 of 27 or 19 of 27 at original size, separating the constant-store sites matched, and splitting the byte-store group further measured identical. A local pointer to a fixed-address record can anchor the base at the record origin. When the original anchors at one subrecord and derives its neighbour by a constant offset, spell every access through the named extern's members: outer-record and current-element pointer forms kept the saved-register `lui` exchange at a lower matched count, direct member accesses let the compiler materialise the subrecord bases and matched, and reordering two independent initializers alone only moved the exchange. |
| First difference is the `lui` of one fixed-address base, sitting earlier than original's and in a callee-saved register where original loads a scratch one, in a body that loads state before reaching that address | The base's declaration site is the residual: declare the pointer uninitialised at the enclosing scope and assign it after that earlier load. Declaring it with its initializer at the block head emitted the `lui`/`addiu` pair ahead of the load and measured 142 of 144 at original 576 bytes; moving only the assignment to the guarded site matched 144 of 144 at unchanged size and frame |
| One byte of a named byte group, addressed by a constant subscript or by a stride the body computes | `G[1]` computes the element address in its own register (`lui v1,%hi`, `addiu v1,v1,%lo+1`, `lbu 0(v1)`), so the first difference is that base, while original folds `lui` plus `%lo(X)`. Declare that byte as its own scalar extern at its absolute address: the load folds and each store re-materialises `$at`, which cleared the residual on the next gate. Split per byte, not per subscript kind: byte fields of one record walked with a runtime stride need one extern each, since every load folds its own `%hi`/`%lo`. Spell each field as a `u8` array extern at its address and index by the row's stride offset carried in one named byte-offset local (`index = (u32)row[slot] * STRIDE;` then `D_f0[index]`, `D_f1[index]`): exact for both fields of one record, because each field re-derives its own base per access, while a record view gives both fields one base. When original folds each field's addend into one record-base symbol's `%hi`/`%lo` (`D+1`, `D+2` relocations), one byte-array extern at that base covers every field: reassign the byte offset before each store (`offset = (u32)row[slot] * STRIDE;` then `D[offset + 1] -= 1;`), because original re-reads its index there and each store re-derives the base off the folded addend. One table can carry opposite views in two exact bodies, element record in one and flat base with a per-store offset in the other, so take the form from this body's relocations and address computation. Split per site too: one byte read through the record base's stride at one site and through a base of its own at another measured 24 instructions short at 8 bytes over with one binding for both, the base hoisted into a saved register and its shared constant pulled into a second, while either assignment of the two spellings measured exact. Read each use's sign before choosing that base: one published byte zero-extended for one consumer and sign-extended for two takes the block base for the unsigned read and the array view for the signed ones; the scalar-per-cell spelling opened on a frame eight bytes over at the prologue's `addiu sp`, and three splits of that base then matched size and count, so the sign decision closes the body and the split owes no variants. |
| Two byte loads and a two-part compare where the original issues one `lhu` against one constant pairing both values | Bind the pair as a single `u16` extern at the lower address and write the one combined compare. This width belongs to the body, not to the neighbourhood: exact sources on the same address pair may store those bytes separately, and a split-byte spelling reaches the pair in two accesses, so it cannot emit that one halfword load |
| `lh` plus `lhu` replaces `lh` plus register copy | Trace [narrow load sharing](#narrow-load-sharing-and-real-value-reuse), known bits and later definitions. Mirror case: one record halfword the original reloads twice needs its own signed word temporary at the second read, since a reused local or an inline cast at the second use folds the pair into one zero-extending load and lands one or two instructions short with the first difference at that load |
| Signed halfword field load feeding a sum stored straight into a narrower cell emits `lhu` where original has `lh` | Bind the signed sum to an `s32` local before the store; the inline expression truncates at the narrower destination, so sign extension is dead and the compiler selects the zero-extending load, while `s16`/`u16` temporaries, a signed destination, volatile views and swapped or cast addends all kept `lhu`. This closed a retained partial only on the stronger rung. |
| Byte-cell load hoisted above the record's word stores, extra live registers | Split the record view by access width: [record views](#scratchpad-cells-and-record-views) |
| Wrong access width or a scaled record displacement | Check the pointee type and convert byte offsets to element indices. With a `u16 *`, byte offset `0x0A` is `[5]`, not `[0x0A]`. Index zero hides the scaling error but not an incorrect access width |
| Indirect call loads the selected pointer but original fills frame slots with the whole table | Assign the named extern table to a local of its aggregate type, then index the local; indexing the extern indexes it in place. An initializer list that dereferences the extern (`T handlers[3] = {D_t[0], D_t[1], D_t[2]};`) is not that spelling: GCC 2.7.2 materialises the elements into a temporary and copies it, costing a load and a store per word where original keeps one register-based load. Measured 15 of 24 with a 28-byte frame, first difference the entry block's `lui` of that base; the aggregate assignment matched and kept the entry cell load ahead of `subu sp`. Element copies through a pointer local (`src = D_tbl; handlers[i] = src[i];`) still emitted separate symbol bases, four bytes over. Aggregate copies through casts, pointer locals, `memcpy` and a record-typed extern assignment all matched in the measured body, so do not sweep those equivalent spellings once the copy matches. When original copies only a leading prefix of a longer pointer run, size the extern to the copied words: the aggregate assignment moves one word per declared element and nothing past it, while a type covering the whole run copies the neighbours. Index the local with the cell read inline (`handlers[D_cell[2]]();`): a pointer local for the cell taken ahead of the table local leaves two bases competing for the entry block's first free register, and build kept `$a2` for the cell where original has `$v0` at 22 of 37, while the inline index matched. |
| Small block copy builds as per-word `lw`/`sw` or as a byte loop, original moves it with `lwl`/`lwr` plus `swl`/`swr` pairs | Give the moved bytes one byte-array struct and assign the whole block through it: GCC 2.7.2 emits an unaligned word-pair move for a block copy whose type has alignment 1, so a `u32` view of the same bytes stays on aligned loads. Fields copied one at a time take the same type per field: assign each moved four-byte field through an alignment-1 typedef, since the record's own `u32` field keeps the aligned load. The mirror sits in the same type: where original moves the block with aligned `lw`/`sw` and build overruns, the copy was spelled through byte-typed operands, which GCC 2.7.2 lowers to the alignment-tested `lwl`/`lwr` path and grows the body by most of the block; casting the operands to `u32 *` leaves codegen identical because alignment belongs to the type, not the argument. Write the block as a struct assignment over a `u32` row sized to its word count, or as `__builtin_memcpy` through `u32 *` locals, which returned original size with the first difference past the copy. Size the byte-array type to the bytes original moves, not the slot: a `0xA`-byte template inside a `0xC`-byte slot moves its leading word groups as `lwl`/`lwr` plus `swl`/`swr` and its trailing two bytes as `lb`/`sb`, while a type covering the slot's stride moves the padding. |
| Aggregate copy of a record from a fixed pointer; per-field stores already right and the build is four bytes over and short of the original | Keep the destination cast inside the assignment and give the source its own pointer local of the aggregate type (`head = (T *)D_table; *(T *)record = *head;`). The cast at the copy from a `u8 *` source, the typed head derived from that `u8 *` local, and a typed destination local each measured 116 matched instructions at or over the original size, so the aggregate type belongs on the source local alone |
| The same field run published for two or more destinations, original size already matched and the first difference inside the second destination's run | Write every field of one destination before opening the next (`a_x, a_y, a_z, b_x, b_y, b_z`). Interleaving the run field by field, reversing it outright, and reversing the field order per destination each measured short at original size, so this is a value-lifetime statement-order lever, not a field width or an access form |
| Contiguous word group copied between two records: the original issues all its loads then all its stores, while the build pairs `lw`/`sw` and lets surrounding arithmetic fill a nearby branch delay slot | Spell the group as one assignment of a struct sized to the copied words (`*(T *)dst = *(T *)src;`): the declared element count sets both runs, so four words emit four loads ahead of four stores. Per-field statements emit a load/store pair per field with load-delay `nop`s. Measured 92 of 92 with the group's loads issued together |
| Word copy between two named cells: the build materialises the destination base in `$v1` where the original keeps `$v0` | Write the copy as one assignment indexing both cells at their offsets (`work[0x08] = src[0x08];`). A local for the read value gave the two bases conflicting quantities and the destination took `$v1`, measured 15 of 30 at the original size, while the direct assignment matched; per-cell locals matched too, so the fault is the shared value quantity rather than the two-cell form |
| Frame/size mismatch | Correct calls/prototypes, address-taken locals, aggregate copies, lifetime and topology; trace unused frame bytes through [orphan stack slots](#orphan-stack-slots), then name repeated scale products (#named-scale-products). With no missing saved register or spill, move an accumulator local's assignment to each original read site in turn: assigned after its last store it left the frame eight bytes long, assigned before the earlier reads four bytes short with nineteen instructions lost, and the site between the byte updates and the word store returned the original size with nine instructions still differing. Store form waits for that frame: rewriting the separate load/add/store updates as `+=`/`++` measured identical at the long frame and closed those nine once the assignment point was right |
| Frame eight bytes short with the first difference on the prologue's `sp` immediate, where one cell is reached twice: dereferenced as an argument and taken as the base of a `cell - K` pointer | Bind that cell to one pointer local used at both sites. Inline spellings differing only in failure-block topology both measured 107 of 118 at 468 bytes against the payload's 472, so the statement shape was not the residual; the shared local matched 118 of 118 |
| Frame grows with callee-saved registers and a cell store the original commits before a call ends up after it in the build | Keep that store at its original place, as an in-place update on the record (`p[n]++`). Carrying the incremented value in a local and storing it after the call keeps the value live across the call: one measured body cost two callee-saved registers and an `0x20`-byte frame (22 of 32 instructions, 144 bytes against 128), while the in-place form let the following argument load fill the load-delay gap and the store fill the call's delay slot. This is the mirror of a `jal` result the original stores right after the call, which does take its own local |
| Pointer read hoisted above a call, extra saved register, frame unchanged | Bind the call-derived scaled value to its own local before the pointer read; folding the mask/shift into the later address expression keeps the pointer live across the call. The mirror costs a saved register the same way: a value the original recomputes from two cells for sites that each end in a call takes no local, because a named one stays live across those calls and buys a callee-saved register and its frame slot (one `s16` pair measured 50 of 77 instructions at 336 bytes against the original 308, `s32` 49 of 79, and the recomputed expression at each site matched). A narrowed cell read repeated across lanes splits the same way: a named `s32` of the halfword added a copy and shifted a branch target four bytes over, while the cast at each lane matched. Read the original's own separate materialisation before naming either way, per [named scale products](#named-scale-products) |
| Extra callee-saved register whose first difference is the prologue's `sp` immediate, inside a loop that loads a shifted cell word and masks it to a few bits | Declare the local holding that masked word at the width the load yields (`u8`): the `s32`/`u32` spellings kept a loop-invariant constant hoisted into the saved register, measuring 205 of 234 instructions with the frame four bytes over, while the narrow local dropped the register and recovered 21 instructions at 226 of 233. Width of a per-iteration local is what decides that hoist, not the mask spelling or the loop form |
| A loop writing paired stores from a masked value hoists the mask and add above the stores, with the body size and saved-register set shifted | Carry the narrowed counter in one local advanced once per pair, compute each masked value at its store, and keep the products inline: narrowing the counter alone regressed. This closed a retained partial only on the stronger rung |
| A narrow cell load original keeps above a store group sinks to its late use, leaving build short with the frame over | Assign that read once to a local of the cell's width at the statement where original's load sits, then store the local at the late site: this is a statement-position lever, not a width or volatility one. Reading the cell at the late use kept the load beside the store, three instructions short and four bytes over with the first difference that hoisted `lui`/`lhu`, while the moved assignment matched. A pure statement-order permutation sweep cannot express this split, so include the hoisted-local form as its own sweep variant instead of enumerating statement orders alone. The wide mirror keeps the same two sites: a cell read into a `u32` local and stored back as one word through a byte-array view belongs where the payload reads and stores it inside the narrow store run, and a read hoisted above the run, the word store moved ahead of the zero stores, or another narrow store reordered around them each moved the count across a full variant batch without closing it. The same split covers a read issued between two stores and published after the later one: capture the byte at its original load site and store the local after the later store. A mutable byte view of that runtime-filled field kept the byte as a memory access across the stores and regressed to an earlier first difference, while the captured local matched; this closed a retained partial only on the stronger rung. |
| A global pointer load feeding a later narrow read sits after an intervening store, adding a `nop` before that read | Put the pointer local's assignment ahead of the store, where the original issues it: leaving that load after the store placed its load-delay `nop` beside the dependent byte read (three instructions short, four bytes over the original size, first difference the branch target it shifted), while moving the load ahead of the store matched. The store does not fence that independent load; this is statement position, not width or reload spelling. The same position lever governs a branch that tests a bit of a cell word: written after an intervening store (`if (word & 1)`), both that word load and a second load sat immediately ahead of their consumers with unfilled delay `nop`s and no store in the branch delay slot, eight bytes over at 48 of 55 instructions, while binding the masked bit to a local above the store, or binding the whole word and testing the local, put each read at the original's site and matched |
| Saturating step scale: the capped arm shifts each scaled value left and never reads the step byte, and the build loads that byte above the test | Keep the step's read inside the arm that multiplies by it. A step read ahead of the gate, or held in a local for both arms, gives the capped path a `lbu` the original does not issue, so the first difference sits on that load rather than on the shift |
| Saved-register group differs at entry while one stack aggregate feeds repeated calls and some of its fields keep a literal | Assign every field at each update, including the fields whose value does not change. Each assignment is that field's definition, so a skipped field drops its literal's liveness, which moves the literal to a caller-saved register and removes its store (one measured partial 61/67 at 244 bytes, first difference at the entry group). Naming those literals as locals measured identical, so the lever is field coverage, not spelling |
| First argument setup of a call passes a frame address (`addiu a0,sp,N`) while the seed builds it from a fixed scratchpad cell | Declare a local buffer at that callee's scratch size and pass each call its own array; two setup calls to the same helper need two distinct arrays at their original frame offsets. A seed using a fixed scratchpad cell measured 108/156 with `first=` on that `addiu`, while the local arrays matched 156/156 at 624 bytes |
| Saved-register group differs at entry with the first difference on the save offsets, while the body reads a wide formal only as a halfword | Narrow it once at entry into a local of that width and read that local at every later use. That measured 99 of 99, while halfword locals placed at only the sites that need the width lost the same entry order at 79 of 99 |
| Strided row stores whose scale the original re-reads from a published byte before the later rows | Keep the computed index in a local for the uses before that reload, and address each later row through the published byte (`D_row[(u32)*scratch * stride] = ...`). Read both ends off the original: the store that consumes the register without reloading it, and the `lbu` that precedes the first row which does reload. Count that byte's loads before choosing: where the original re-reads it before every row including the first, keep no index local and repeat the scaled subscript at each store, matched beside a body whose byte loads once and takes one `index` local for both of its row lookups |
| Call result stored inside the next call's delay slot | The original stores a `jal` result into its outgoing argument slot right after that call, before the next call's argument setup. Bind the result to a local; nesting the call in the later argument list moves that store into the following `jal` delay slot |
| Store of a call answer plus a mask or add, written through a cell the body reads after that call | Keep only the call in the value local and leave the mask and add in the store expression. A local holding the finished value makes the build emit the mask and add ahead of the cell load: measured 24 of 27 at the original size with that load as the first difference, while the raw local, then the cell read, then `(roll & 3) + 0x9F` in the store matched. A pointer local assigned before the call is the other arm of the same choice and hoists the cell load above it, keeping the base in `$s0` at 15 of 27 and eight bytes over |
| A comparison tests a narrowed call result while a later store keeps the wide one | Keep the raw result in its own `s32` local and narrow a second local for the compare, then store the raw one: the original narrows into a second register before the comparison, so one narrowed local serving both uses loses that register. With nothing storing the narrowed value the cast at the compare is enough: a body whose narrowed call answer feeds only that compare and reuses the wide local for a second probe of the same call measured exact, so the second local belongs to the narrowed value that is also stored |
| A call result that also fills the stored cell builds the test one polarity off (`beqz` where original `bnez`) and hoists the later store's constant above the first store | Bind the call result to that cell's own local, compare the local, and let both arm constants assign back to it (`s = wait(); if (s == 0) s = 0x0A; else s = 0x14;`). Testing the call inline in the `if` leaves the value in a register the call did not return it in. Arm order alone inverts a test without moving a constant, which separates the two causes. The same arm pair selected by an already-loaded byte needs no value local: read the byte into a local, then write one conditional expression into the cell (`cell = (gate != 0) ? 0x14 : 0xA;`), which matched on the first gate because the load's value and the selected constant keep their own registers. That local's width is not part of the shape: a compare-and-store local with no arithmetic emitted the same `lbu` as `u8` and as `s32` across two exact bodies, so take the sibling's width and spend no variant on it. |
| Set-once flag assigned a literal in several arms and returned as the result; body short of original with the first difference inside the dispatch | Declare the flag and the return at the width original stores it (`u8` for a byte store). As `s32` the pair measured four bytes short, because a wide value reuses a constant the dispatch already holds and drops the flag's own `addiu` and store; the byte pair restored both at original size. That width insensitivity belongs to a compared-and-stored local, not a returned literal. A flag set inside a loop and returned after it pays more: as `s32` its assignment folds into the switch's compare constant, one arm takes the compare delay slot and cross-jumps into another arm's tail, measuring 14 instructions and 12 bytes short at original size, while the `u8` local matched unchanged. Mirror: a flag never stored but masked at its own test (`andi` ahead of a constant select) keeps word width with the mask written at that test, because a byte local makes the mask redundant and build drops it. That is the opposite of the narrow low-byte test, where the written mask folds and the byte conversion emits the `andi`. |
| Arm tests a loaded value and passes it as a call argument; the build reloads the cell for the argument | Give that load its own local, test the local and pass the local. Read the arm's argument register: when it is the register the `sltiu`/compare tested, one load feeds both uses, so the same cell written in the argument list is a second load. Mirror: when the body stores a computed value into a cell and the original later reloads that cell for a call argument, pass the cell expression (`*p` or `p->field`) at each call instead of a local holding the pre-store value; the local lets CSE forward and drop the reload, while passing the cell restores it. This closed a retained partial at the stronger rung |
| `beq`/`bne`, return web or tail merge | Invert branches, early return versus result local, duplicate branch calls |
| One hunk differing only in the register order of a single `beq`/`bne`, with size, count and frame already equal | Reverse the written operands of that compare so the held value is on the left (`value != table[index]`); comparison operands follow the written order, so this swap works where an arithmetic commutative respelling normalizes back. That order also decides where a mask's result lands: when the compared value is a call answer masked at the comparison and the boolean result outlives the following call, put the limit constant on the left (`value = limit > (f() & M);`) so the mask stays in the register `f()` answers in; a left-hand mask, a local holding the unmasked answer and either callee return width each put it in a second register that the call keeps live, and each measured two instructions short at original size with the first difference on the `andi` destination. The same written order decides a call-carrying side: a comparison written `f(...) + K < *(s16 *)(p + n)` sank the halfword load below the `jal` and measured 18 of 35 at four bytes short, while the load on the left and `f(...) + K` on the right matched, so write the loaded value first and the call expression last |
| One narrow local carries two different cells' byte values and the masked compare emits `andi` into the input register where the original writes a separate one | Give each cell its own value local. The shared local is one allocno, so the mask's destination takes the register the other cell's value held; size, count and the test's own spelling stay equal, so the value split is the lever, not another rewrite of the test |
| A byte flag path duplicates its load or store, or a word temporary mirrors the loaded byte before the range test | Keep one byte load and one byte store per path and compare the narrow value itself: a word-only mirror lets combine forward the word copy and drop the equality mask, casting a signed flag to `u32` only at the zero test keeps the mask, and placing the reject branch after the mirror and before the narrow copy keeps the value live for the `sra` delay slot. This closed a retained partial only on the stronger rung |
| A test on the low byte of a value held at halfword width: the compare emits a register copy where original has `andi`, or the mask disappears | Test that value through a byte conversion (`(u8)half != 0xFF`). A written `half & 0xFF` on the promoted halfword measured 204 of 206 with `move` in place of original's `andi`, an unsigned mask (`half & 0xFFu`) left the mask out at 205, and `(u8)(half & 0xFF)` measured the same as the conversion, so the conversion is the lever and the written mask is redundant or harmful |
| Several stores into one indexed table record, and build folds the row base once (`la`, `lui`/`addiu` in place of original's per-store `lui $at` + `addu $at,$at,index`) into a saved register that the frame then saves | Declare the table's element as its record type and index it directly (`Table[index].field`). The stride belongs in the declaration: a byte-typed extern with the stride or a constant addend written in the subscript, and a materialised row pointer (`row = &Table[index]`), each leave one shared base for GCC to hoist, and naming the offset does not restore the fold once the row carries several fields. A `volatile` qualifier on the flat extern or on the cast pointer measures that same hoist, so the element type is the lever, not the qualifier. Mirror case: an original that does hold one base across the run takes the byte view with a named offset instead, so read original's base register before choosing the view. One strided access owes that declaration too: a single masked store into a flat byte extern written at its stride subscript materialised the symbol base and folded the scaled index into it (315 of 448), a named `u32` byte-offset local restored the address but homed the index in `$v1` where original keeps `$v0` (416 of 448), and the row-typed extern indexed `T[slot][0]` closed both, leaving only the held-out placement row's jump-table words (446 of 448). The row declaration is therefore the first form for one strided access, not only for a store run |
| Strided entry walk that updates a byte and a wider field of the same entry; the build folds a field address into a third table base and the frame gains a saved register | Form the entry's offset pointer inside the loop so each pass derives it from the table base, and step the wider field before the narrower store. Preheader constants for the two field addresses measured 180->196 bytes with the block's flag pushed into an extra saved register and the first difference in the prologue's save group; with the offset pointer formed in the loop but the narrow store written first, the pass derived the wider field's address as its base and held at 41/45 at the original size |
| First difference is one `addu` building an indexed entry address with its operand roles swapped | Give that entry address its own pointer local and compare through the dereference (`entry = records + index + 2; if (g < *entry)`). This is a lifetime edit, not a representation one: casts on the index and a reversed comparison each re-folded the address and stayed short, while the pointer local matched. Where that read also carries a constant displacement, the local takes the stride alone and the displacement stays in the subscript (`p = table + i * STRIDE; ... p[K]`): a named scaled-index local kept the swap at 51 of 53, while folding stride and displacement into one fixed-address constant rematerialised the base, lost the load's displacement and measured 45 of 54 with the body four bytes over. An address that stays inline is a different lever: a byte run reached at one constant displacement from a buffer kept the index-first `addu` at all five stores as `buffer + i * 2 + K`, as `2 * i` and as a scaled halfword subview, and only that add written with the explicit shift (`buffer + (i << 1) + K`) emitted original's base-first form and matched, while the same body's other walks, which carry the byte offset in a local, keep `i * 2`. The store-run twin takes a type change: a byte run per row written as a flattened scaled subscript or through an array-typedef element and its inline cast kept the swapped roles at 79 of 81 with count and size otherwise equal, a named `s32` row offset lost nine instructions, and the row's own pointer local lost five at eight bytes under (76 of 81), while an element declared as a struct whose single member is that byte run matched at `rows[slot].member[i]`. A sum that adds a loop index to a loaded record value is not that address lever and needs no pointer local: writing the index as the left operand (`i + record[0]`) kept the value in the source slot and matched at original size, where the reversed sum sat at 62 of 64 instructions with the two `addu` operands swapped |
| A field of a second record element read through the first element's base (`v[1].field`, a field-offset macro, or a cast) adds an address instruction at that load | Give the second element its own typed pointer local (`w = v + 1; w->field`), or index the named array directly where one is bound: the offset-on-first-base form rebuilds the element address, while the separate typed pointer matches at the original size and count |
| Two bit tests on one word collapse into a single combined mask compare | `&&` on two distinct bits lets GCC merge them into `(x & (a\|b)) == a`; write nested `if`s to keep both tests. The merge needs one loaded word: two non-zero tests on different byte fields of a record stay two loads, so keep that conjunction as written |
| Only the jump target and delay slot differ: `andi` replaces an argument `move`, and later calls share a saved index register | Assign the first index early, then reuse its local for both later indexes after each value’s last use. The stronger rung restored the jump and `move` together; either reuse alone regressed |
| An indexed bit test fills the delay slot but the word index shares the address pseudo and displaces an argument register | Keep the raw byte index, form the byte displacement directly, reuse the address for the load and put the loaded word first in the AND. This restored the register without losing the slot on the stronger rung |
| Both arms truncate the same value, then differ only in a constant, and the current build masks once before the branch | Repeat the truncation as its own statement inside each arm (`angle &= 0xFFFF;` then `angle += bias;`). One combined expression lets GCC share the mask across the arms and fill the branch delay slot, which came out two instructions short with identical memory events; the split arms keep a per-arm `andi` and the original's unfilled slot |
| Both arms are calls and the consumer narrows their shared answer, so one extension sits after the join | Cast once around the whole conditional (`f((s16)(gate == K ? a() : b()))`) and leave each arm its own `sll 16`: the single `sra 16` then lands in the consumer's `jal` delay slot, which is original's shape. A cast inside each arm extends both arms and leaves the join bare. The join's own word decides: a narrowing after both arms takes this cast, while a mask or shift the arms apply for themselves stays inside each arm |
| A constant selected into a cell beside a real shared field side effect such as a clear or mask store builds an early store with the opposite branch polarity, puts the shared store in the load delay slot, or preloads the negative constant into another register | Write the conditional directly in the destination store and repeat the real side effect inside each arm ahead of that arm's constant. The compiler still merges the side effect into one shared store, and the arm-local placement stops it from hoisting into the load delay slot, so the loaded value keeps its original register and the branch takes the delay-slot store. A separate local for the selected constant preloads it into a saved register, one shared side effect after a common store hoists it ahead of the branch, side effects written after each arm's assignment match the baseline, and overwriting the tested value with the ternary reverses the two loads. Closes a retained partial only on the stronger rung |
| A shared halfword takes one bit set in one arm and cleared in the other, and the original builds that value with `ori` into a register the following branch's delay slot stores | Write both arms as in-place set and clear on that halfword (`rec->status |= A;` in one, `rec->status &= ~A;` in the other): GCC if-converts the pair into one select with a pre-test store, which is the original's single store. A ternary over the two constants keeps the value in a second register and puts the first difference on that `ori`'s destination, measured 262 of 282, so the pair is the spelling; the inverted arm order of the surrounding blocks is a separate axis and neither change substitutes for the other |
| First difference is the same value stored to a later byte offset of one record than the original's first store, inside a field run the body repeats | One chained assignment over a record's adjacent byte fields emits those stores in reverse of the written order, so write them as separate ascending statements: the chain measured 113 of 121 instructions with `first=` on the third byte of the first colour run, and the separate form matched on the next gate |
| CSE folds a field store off a local base into an absolute symbol, and size or frame grows | Give each related base its own pointer local and write each offset field through its struct member as a separate statement. Chaining the stores left instructions short at the original size; separate typed member stores closed a retained partial on the stronger rung |
| Two adjacent byte fields of one record swapped in place, the original issuing a three-`xor` chain that reloads each cell between the operations | Write the swap as three statements on that byte view (`p[7] ^= p[8]; p[8] ^= p[7]; p[7] ^= p[8];`). A temp-byte swap shortened the walk's read-modify-writes by sixteen instructions and twenty bytes; the chain matched at the payload's size. Two elements of one array object are distinct objects, so the idiom stays defined C89 here |
| Two equality tests on one byte each call the same function with a different constant; the build is four bytes under the original with the first difference at the outer branch's target | Write a `switch` over that byte with one case per constant in the original's test order. Every `if`/`else if` spelling stayed off: the chain and its nested and reversed forms four bytes under, two separate `if`s sixteen over, the disjunction of both tests eight over. The reversed case order kept the size and inverted the second case's test (61 of 63). Mirror topology: a body whose original negates the second test keeps that nested form instead of the switch, where the chain measured 55 of 63 instructions four bytes under with its then arm holding a jump to the merged call, and `if (a != A) { if (a == B) f(C); } else f(D);` matched. Read which test the original negates before choosing between the two forms |
| One helper is called again at each test of a chain, and build issues fewer `jal`s to it than original | Re-issue the call at each site and compare its own result (`p = probe(x, y); if (p == A) ... else { p = probe(x, y); if (p == B) ... }`). Those are successive readings, not one value tested repeatedly, so neither a result local bound once nor a `switch` over one reading matches. The arms need no distinct value to stay apart: where both tests assign the same literal, keep one call and one store per arm, because folding the equal tests into a `||` moves that literal to a join store original does not have |
| Three-term sum stays one instruction long, or the first divergence sits at a later term | Sweep the three associations `a + (b + c)`, `(a + b) + c`, `(b + c) + a` before touching guards, casts or truthiness spellings of that sum; the mirrored nesting stalled one instruction short with the divergence pushed to the last term, and the re-spellings measured neutral. When one term is a product minus a constant and several stores reuse it, name that bias as one `s32` local per store group instead of keeping the sum inline: the parenthesized form let GCC fold the constant into an earlier argument's `addiu` and drop the `move` that saved it, eight bytes short, and the unparenthesized form lost nine instructions at original size. With the bias named, its place in the sum still decides: `v + bias + shifted` matched, while `v + shifted + bias` and `v - bias + shifted` with the positive constant both held the original size and lost four to five instructions at a late store, and eight inline spellings of the constant measured 69 to 80 of 87 at that same size. Grouping also places the multiply's `mflo`: a scaled sum of two byte-table addends kept left-associative measured a partial with `mflo` ahead of the last addend's add, and parenthesizing each addend's own load-plus-offset fixed that order at unchanged size. A constant bias used once in the sum is part of that choice: `(a >> 9) - 0x4000 + p` keeps the `addiu` on the addend original bills, while the algebraically equal `(a >> 9) + (p - 0x4000)` folds it into the product group and measured ten instructions short of a matched body of identical size, so a size-equal count deficit that survives corrected statement order is this association, not another ordering probe. A coordinate sum owns its own trailing constant the same way: `x + step + (u32)((K - width(label)) * 4 + 6)` keeps the `6` in the inset term, and the plain signed sum folded it onto the coordinate at 145 of 146. When the sum combines a base word, a signed byte delta and a constant into one accumulator feeding one store, write the terms as sequential in-place updates (`acc += (s8)delta; acc += K;`): the combined `acc += delta + K` overran the original by four bytes with the first difference in the prologue, while the two steps matched the original count and size |
| A three-factor product with a constant factor leaves the multiply chain short at the original size | Sweep the constant's written position before touching surrounding stores: `a * K * c` matched at the original count where `K * c * a` and `(c * K) * a` held two instructions short, `c * (K * a)`, `a * (c * K)` and `a * (K * c)` fell to 236 of 264, and a named temporary reached 259 |
| A scaled index added to a promoted halfword base is two instructions short at the original size, first difference a constant `addiu` on the accumulator where the original's rides the scaled index | Write the offset as the right operand's own group and the base first (`(s16)((u32)x + (i * STRIDE + K))`): that grouping recovered fourteen instructions and the unsigned cast on the halfword base cleared the last pair, while the signed cast, the same terms as `i * STRIDE + K + x`, and every named-offset form kept the residual - and the hoisted local also left the frame 28 bytes short |
| A constant base plus a scaled offset is nine instructions short, with the first difference at the base load | Keep the base first. Both `PSX_PTR(u32, BASE) + off` and `(u32 *)(BASE + off * 4)` matched. The offset-first form `(u32 *)(off * 4 + BASE)` measured 32 of 41 instructions and diverged at the base's `lui`/`ori` pair. Test addend order before changing the scale. It also decides the `addu` joining two runtime offset summands where the base folding is already right: writing the scaled product before the constant-scaled index matched at the original count, its reversal kept the original size with only that `addu`'s operands swapped at each store, naming the index term as a local dropped to 154 of 164, and putting the product ahead of the base let GCC factor the multiply and come four bytes short. The same addend order can present as a narrow load's destination exchanging with the cell-address register and reversed addition operands rather than a count deficit; swapping the two scaled byte-offset terms inside a fixed-address index restored both registers on a retained partial |
| `(u8 *)rec + (n + 1) * 4` is one instruction short, with the first difference at the step's `sll`/`addiu` pair | Keep the header addition separate from the scaled count. `(u8 *)rec + 4 + n * 4` and the typed element step `rec += n + 1` both matched. The byte view alone does not explain this residual |
| Two operand chains of one subtraction issued in the opposite order, count and size already equal, the first difference where one chain's load pair sits where the original has the other's shift pair | Name the right operand's biased sum as one `s32` local (`offset = FIELD_REF(u16, p, n) + K;` then `(p[b] << S) - offset`). Binding only the loaded halfword, or both loads as separate temporaries, left the chains free to interleave at the same partial; the named sum fixed the order and matched on the next gate |
| An account or index the body derives by subtraction (`sel - K`) and repeats in every field address, build short one `addiu -K` per use | Bind it once and decrement in place (`enemy = sel; enemy -= 3;`), so each field address reads the reduced local. Inline, the subtraction folds into the symbol's address computation and that `addiu` disappears: one statement per field measured 135 of 144 at original size, the inline `s32` and `u32` forms 134 at four bytes under, and only the in-place decrement matched, so this residual is the reduced value's own lifetime, not a width or a cast. A base the body copies through rather than indexes is the same lever: keeping the adjustment inside the base expression measured 11 of 23 instructions at 80 bytes against 92 in six spellings, a pointer holding the folded expression and a `u32` local of the base among them, first difference the base `lui` landing in a different temporary rather than an `addiu` count, while `copied = D_<ADDRESS>; copied -= K;` matched 23 of 23 at original 92 bytes. On a retained partial, capture the byte displacement in its own local ahead of the acting byte load to restore the copy destination base, then name the subtracted index to restore the load order; that pair closed the partial only on the stronger rung, while inlining either spelling shortened the body and lost instructions |
| `mult` plus `bgez`/`addiu (N-1)`/`sra log2(N)` around a scaled product | That triple is truncating signed division, not a shift: write `product / N` on a signed type. Shifting the product emits the bare `sra` and loses the sign-correction pair, so the divide spelling is what reproduces `mult` and the correction. An unsigned divide of the same kind of value instead shows one `mult`/`multu` with a large magic and no correction, so cast that dividend to an unsigned type at that use; one body can hold both spellings, since division signedness belongs to the use like a load's. Two divides by one constant in a body share one magic: original materialises that reciprocal once, and a call between them makes the register callee-saved, so a saved register whose only occupant is the magic, with the frame carrying its save, is the shared divisor and not an allocation residual. A `u8` dividend promotes to `int`, so that cast, or a `u32` local holding the byte, is what selects `multu`, not the cell's own type. The mask applies to the divided value, not to the dividend: original masks after the `multu`/`srl` pair, so write the byte cast where each result is used (`(u8)(count % 5) == 0`, `func((u8)(count / 5) + 4)`, `(u8)(channel / 17) << 5`), while masking the dividend instead moves that `andi` ahead of the divide and leaves the result bare. A record-slot index is that same dividend from the other side: when original derives the index from the distance between a published record and its table base, its `multu` by a large magic plus a logical shift is that difference divided by the stride, so write the difference through byte pointers with a `u32` cast (`((u32)((u8*)p - (u8*)base)) / STRIDE`) - a typed record-pointer difference is signed, and that dividend brings back the sign-correction pair original does not carry. A subtraction inside the dividend decides that signedness the other way: keep it inside and cast the result (`(u8)((cell - 1) / 2 + K)`), while a plain byte cell divided with no subtraction emits a bare shift because its promoted range is nonnegative, so read original's correction pair before casting a dividend unsigned. The element type can carry that divisor instead of a written divide: declare the element as an opaque byte array of the proven stride and subtract the two typed pointers, which emits original's multiply and shift from the declaration itself, with no `/ STRIDE` and no dividend cast, and matched the signed chain on the first gate. That spelling is a signed difference, so it belongs to the signed chain; the byte-pointer `u32` cast stays the form for `multu` plus a logical shift |
| Original shifts one register left and then arithmetic-shifts the same register right, the two counts differing | That pair fuses an extension or truncation with a scale, so write both operations on the value (`(v << 24) >> 21` for a sign-extended byte scaled by eight, `(v * 0x2000) >> 12`, `(v << 6) >> 3`) rather than the net shift, which emits one word where original has two. Exact bodies in unrelated overlays keep the spelling for a helper's angle answer and for a signed byte ordinal, so read a simple value's pair as one expression, not as two statements. When the pair scales a product into a local that later expressions reuse, write it as two statements on that local (`x = (a * b) << 8; x >>= 16;`): one-expression product spellings leave a register mismatch at the original size, while the in-place right shift matches |
| `subu`, `bgez` and `negu` chain in one guard | That chain is an absolute difference. A magnitude consumed only by its own comparison stays inline: `abs(a - K) > L` through the `<stdlib.h>` `abs` matched a band guard of three such tests, each keeping its transient chain beside one limit constant the whole guard shares. When the magnitude is compared again or used after the test, write `d = a - b; if (d < 0) d = -d;` on an `s32` local and compare that magnitude against the bound. Two magnitudes compared with each other rather than against a bound take one such local each, both computed before either test, so original negates each in place and the compare reads those two registers. Keep each halfword's `<< 16` cell-start term inline in its own subtraction, since original recomputes it per guard. When the magnitude's bound compare is followed by more arm work, write `d = d >= 0 ? d : -d;`: the mirrored `d = d < 0 ? -d : d;` and the `if (d < 0) d = -d;` form leave the negation outside the arm, so a later constant or copy fills the sign branch's delay slot and the body lands one instruction short at equal size. If the copy survives that, `d = __builtin_abs(d);` emits the backend's in-place `bgez`/`nop`/`negu` and shields the branch from the later constant, closing the residual on the compiler-evidence rung after the ternary alone stalled at the same size. Applying that intrinsic at each arm's own negation, rather than once onto one shared magnitude, is what fills both sign-branch delay slots; what still differs then is the bound the arms' shared tail compares, which closes only when that constant gets its own definition inside each arm after the arm's guard, because one literal or one copy assigned after both arms leaves those slots empty and the tail short at original's size. A magnitude that is then doubled and narrowed keeps that doubling inside the abs expression: `(__builtin_abs(v) << 17) >> 16` reproduces the `bgez`/delay-slot copy/in-place `negu`/`sll`/`sra` group, while splitting the abs from the shift, or spelling the abs as a ternary or an `if`/`else`, duplicates the shift into both arms, branches on the copied register with an empty delay slot, and leaves the next call's constant argument after the join instead of hoisted above the branch. Two magnitudes published in turn take one local each: a single local shared by both halves keeps the second magnitude in a callee-saved register and adds a copy |
| `andi 1`, `sll 1` and `addiu -1` ahead of one `mult` | The sign is arithmetic, not a select: write `s = (gate & 1) * 2 - 1;` on an `s32` and multiply the scaled value with it (`(u16)(s * (count >> 1))`), so a value the product consumes carries it instead of a branch on the bit |
| Fixed-point constant minus a record word shifted right; count and size near-equal with the first difference at the `sra` register pair | Form the difference in `u32` from the raw cell word (`(s32)(CONST - word) >> S`) and keep separate signed `value` and `magnitude` locals with `magnitude = (value >= 0) ? value : -value;`. Thirteen declaration-order, `if`/`else`-value and pointer-local variants stayed at 28/37 at the original 148 bytes with that same `sra` first difference, while this shape matched 37/37 and a sibling closed 34/34 on the same shape |
| Boolean result misses the return register; extra return copy | Trace [boolean return expansion](#boolean-return-expansion) before allocation. First verify that the function returns a value. When callers do not consume a result and the reviewed handler table uses `void`, do not invent a return from a constant used only by a store. In one 60-byte handler, value-returning spellings measured 10 or 11 of 15 instructions; the `void` spellings matched 15 of 15. |
| Boolean flag seeded once from a probe and only ever set to `1` by the later arms | Seed the flag with that probe's own comparison (`hit = (probe(x, y, 0) != -1);`) and let the arms overwrite it, so the call's answer is consumed inline and the flag's initial value is the tested boolean rather than an initialised flag the negative path branches away from. Two targets matched that shape on the first gate with no probe-result local |
| Loop topology | Compare while/do/for/guarded loop/explicit labels; matched goto is not style debt. For displaced induction setup or derived narrow counters, inspect [explicit cursors](#explicit-cursors-and-signed-bounds) |
| Global/BSS offsets | Audit COMMON/section/alignment/order/padding and following symbols |
| Phantom read-only object | Local static constant versus existing shared extern ownership |
| Load uses wrong argument register | Verify callee argument consumption and caller setup before allocator probes: where that load's only consumer is the following call, its destination register is that call's argument number, so write the value in the argument list rather than as a body value that lands in a scratch register. A row byte kept as a body value measured 46 of 48 with `first=` at that load, and eight statement-order, local-spelling and guard variants held the same 46 until the byte was passed as the callee's third argument and matched on the next gate; a value the arm also tests still needs its own local |
| A call site fills an argument register the callee's own body never reads | Parameter count belongs to the call site, not the callee. Where every call of a callee sets `$a3` while that callee's own lifted body reads three parameters, this caller declares the fourth argument the original fill needs and the callee's source keeps the three it reads: measured exact on the first gate, with the callee's own row gating unchanged. Read the fills off the `jal` sites, and keep each list in its own source, since a shared header would carry one and conflict. A parameter's width disagrees the same way: one caller's prototype may declare the pair `s16` while the definition takes `u16`, and each file keeps the width its own body measures, because the call crosses the same low half and the definition re-narrows at entry, so no shared header reconciles the two. A donor's widths are the same blind spot in a clone: the copied body gates exact under either width, so the call site's own argument load is the only evidence and the caller's row is the gate that shows a wrong pick (`lhu` where the original has `lh`, 44 of 46, against 46 of 46 once the contract came from the caller's prototypes) |
| One small `li` for an argument sits before the address load another argument needs, instead of after it | Hold the value that fills that slot at the width the call consumes: a `u16` local narrowed it and the compiler hoisted the literal over the `lui`/`lw`, while the same body with an `s32` local emitted source order and matched. Argument-list respellings at that call (an extra local, a cast, an extra zero argument) kept the one-instruction swap, so read the residual as the held value's width, not the call's argument list |
| Body at the original size and a couple of instructions short, first difference inside the entry block's saved-argument copies, and no loop setup in that block | That offset is the width of a local that only forwards an argument into a narrower store: an `s16` holder for a halfword packet field converts the `s32` argument into a second entry value, and declaring the holder `s32` while the store keeps its cast matched as the single change. A forwarded argument is not a computed accumulator, which does take the store's width, so read whether the original computes the value before narrowing it |
| Original stores one cell twice on one path: the same constant, or a second value derived from the first read | Write both stores in original order. The repeat is real bytes: one store leaves build short and puts the first difference in that cell's block, while folding the pair into one expression emits a single store. That covers a byte original adds a second byte to and then masks back through the same cell, and a counter it stores `+1` into before a guard overwrites it with `+2`. The same non-zero constant written to two different cells costs one materialisation, so that body is one `addiu` under a twin whose two stores carry distinct literals: keep the equal literal in both stores, and read an extra `addiu` before the second store as two unequal source values rather than a shape fault |
| Exactly 4 bytes over an exact twin whose bodies differ only in the constants they store | A store of zero reads `$zero` and needs no materialisation, while a store of a non-zero constant costs the `addiu` that produces it, so the twin that stores zero is the shorter one by that instruction and the difference is not a shape fault. Read both stored constants before reshaping, and do not recover the bytes by respelling the store |
| Missing read after a store or an intervening call | Recheck pointer reloads, source qualification and aliasing against original instructions. A call that writes shared state, a formatter writing a shared buffer for instance, does not license holding one loaded cell in a local across it: two loads in original are two accesses, so write the later use through the same address again. A store through a pointer loaded from a second symbol is the harder case: one symbol read twice stays live across it because GCC proves the two objects distinct, so give one of the two reads an indirect form of that same address, a fixed-address dereference or accessor, or give each read its own local: two locals loaded from the one cell stay two `lui`/`lw` pairs where a shared local folds them into one and lands a pair short, with the first difference at the second read. That serves the pair inside a single arm too, where the store between the reads writes another symbol and so forces nothing. Either read may carry it, since what forces the reload is that the pair differ; casting the storing record or spelling its base as a `u32` measured neutral. Where the intervening store writes a named symbol, CSE holds the cell across it and no read-side respelling restores the reload; write that store as a fixed-address lvalue (`PSX_REF(u32, ADDR) = 0;`), which assembles to original's own `lui $at` plus `sw %lo` and is not provably disjoint from the cell, where a named store is. Its divergent pass shows in a `-da` dump as one reference fewer than the source earns, and only the store with no call after it needs the form: a named store followed by a call forces the same reload. When a store through the loaded pointer may alias its cell, write the next access through the cell again. This preserved original reload between two byte stores without a pointer local. A repeated compare chain on the cell, with a named arm store between compares, is the same boundary at every arm: the named stores let CSE hold one load across the whole chain, while the fixed-address arm store re-emits the load after each compare. |
| Second read of one byte missing with no store between the two | That pair needs a volatile pointee on the pointer reaching the byte, keeping the record's word fields on plain typed views; see [representation](#representation-and-volatility) |
| A partial shows an extra copied base register before a guard and a pointer load where the original indexes, with the loop backedge shifted | Split the access by use: compute the pointer before the guard for the comparison only, index the later append separately, and keep the companion byte offset block-local. Sharing one pointer or offset across both uses links their address phases and moves the backedge; the split closed a retained partial only on the stronger rung |
| Second read of one table element scheduled above an intervening store | Write that read as a scalar dereference through its own pointer local (`p = &row[i]; ... return *p;`): a repeated `row[i]` compiles as an array-element reference, which the pre-reload scheduler lifts above the store, moving the store's constant into another register, while the scalar load stays at its statement. One pointer for both uses measured a 48/49 partial with the `addu` operands exchanged, and one value local folded the pair into a single load four bytes short; width, cast and guard respellings held at 46/49 at the original size, so the split of uses is the lever, not another local's width |
| A scalar clear run written through one record or array view leaves the size exact but order wrong, with a pre-reload load hoisted above the run | Write each clear as a scalar dereference through a pointer local typed for that field, and capture the base pointer the post-run code uses before the run: neither the scalarized run alone nor the early capture on the old store shape closed the order, and the pair matched only on the stronger rung |
| CSE drops a reload after a clear; recomputing the field address restores the load but shifts registers | Save the store destination, recompute the field address after the clear, then scale the tail index separately and keep the coordinate sum wide until the store. The last two changes together closed a retained partial on the stronger rung; neither alone matched. |
| Quad or record stores built from a local point array lose a record reload or a recomputed edge term | The array's address escaped to an earlier call, so stores into it may alias the pointer argument and each store through the packet pointer reloads the array: write every record read at its own site (the second read of the record's size halfword after the first point store needs no `volatile`) and leave the repeated edge term (`near - ((s16)w >> 1)` inside the far-edge store) inline, since a scalar local holds it in a register across those stores |
| An indexed load is issued one slot above the load that produces its base, count and size already equal | Split the chain into two statements, base local first and indexed entry second (`base = T[cell]; entry = base + *(u16 *)(arg + OFF);`): one expression over both reads lets the scheduler hoist the dependent load ahead of the base load. Typed record view, `u16 *` view and a hoisted halfword local all measured identical to the unsplit body, so the split is the lever and the load's type is not |
| One extern array covers a run of same-size tables and a later table is reached as `base[i + N]` | Bind that table at its own symbolic address and index it with its own element type (`extern s16 D_A[16][2]; extern s16 D_B[16][2];` then `D_B[i][0]`). The offset form gives both tables one base pseudo and one index quantity: one measured seed spelled the second table as `D_A[i + 16][0]` and held 23 of 46 instructions with a swapped index-register pair (`move a0,v0` against `move a1,v0`), while the two symbolic rows matched on the next gate. Both addresses are the payload's own immediates, so this is a binding split, not a layout change |
| Fixed run of identical calls whose arguments differ only in a constant | Write each call out with its own literal arguments rather than looping over an argument table: the original's run has no latch, and a loop adds the induction, the counter register and the frame bytes the original never had |
| Body draws through the shared GPU packet cursor `g_PrimCursor`; a queued size or the call set differs | Each packet is built in place at the cursor and queued with its own packet size, in original's order: `SetDrawMode((DR_MODE *)g_PrimCursor, ...)` then `GpuAppendPrim(ot_index, 0xC)`, then `SetPolyFT4((POLY_FT4 *)g_PrimCursor)` with the vertex, texture and colour writes, then `GpuAppendPrim(ot_index, 0x28)`. The call set is this span's own `jal` list: a quad whose colour words are all `0x80` carries no `SetSemiTrans`, while the family's translucent members add that call. The texture page is part of the draw-mode call's own argument (`SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, GetTPage(0, 0, X, Y), 0)`), and where the packet's `+0x16` tpage word carries that same page original calls the helper again at that store instead of reusing the first answer, so write the second call and give the page no local. The packet's own fields read back the same way: a field derived from one already stored is written from the packet (`primitive->x2 = primitive->x0;`), which emits original's own `lhu`/`lbu` reload, where the argument expression it derives from emits no load, and a value still live in a saved register is stored straight from it with no reload. Order the colour stores by the source byte each one consumes, not by the packet's field order: where one loaded record byte feeds red and green of the first triangle and a second feeds the remaining blue fields, writing each source byte's group together with its zero fields cleared first matched, while the natural red, green, blue order for all three triangles measured 103 of 113 instructions. Type each packet by the members its stores write, not by colour intent: per-vertex writes (`r1`/`g1`/`b1`, `r2`/`g2`/`b2`) into a `0x1C` packet take `POLY_G3` even when every vertex carries the same colour, because `POLY_F3` has no per-vertex members and cannot compile those stores. Vertex and colour groups carry their own order, and only the struct members hold it. `POLY_F4` members written as the four corners then the colour word matched 72 of 72 at the original 288 bytes, the same members with the colour word first measured 64 of 72, and raw `u32` casts at the winning order measured 58 of 73 and four bytes over. Where a record colour byte feeds a full vertex field and its half feeds both rim vertices, bind that half in one `u8` local per channel and store the local at both fields; a seed writing inline halved channels measured 87.23% and 144 bytes over, while the per-channel `u8` local matched 246/246 at the original 984 bytes |
| Two scaled products of one live value feed stores on both sides of a setup call, four bytes over with the first difference inside the store run | Compute both products once into their own locals above that call. Multiplying at each store measured 102 of 131, and computing the products after the call reproduced that miss, while the hoisted pair matched, so a reused product's phase is set by the call it crosses, not by the store that consumes it |
| Saved-register pair exchanged, or the save group one register short with the body 8 bytes under | Trace real value deaths, later reuse and merged allocator quantities, then order: saved-register numbers follow the order the source first mentions each saved value, so read original's prologue save sequence and mention its values in that order. With the group and the size already restored, a state byte still took `$s3` where original holds `$s2`, and writing that byte's store ahead of the first coordinate word matched. A coordinate left in `$s1` for a later literal 1 to reuse is this same order, seen as the missing save. When the exchange sits where original calls a helper and tests a cell after it, the order the source mentions those values is the lever: bind the call result to its own local on a statement ahead of the test, because that same call left as a later `&&` operand emits after the test and keeps the exchange at original byte size, while hoisting it, with the callee width read off its own argument register, matched. One call answer both stored as its raw byte and used as a signed value is a [value-lifetime](#allocator-sensitive-functions) split into two locals, not another order variant. Numbering also follows the preheader's emitted words, not only the source's mention order: initialising a loop base from a pointer the body already holds emits one `move` where initialising it from its own symbol emits `lui`+`addiu`, and that missing word numbers every loop register one place later, so a permutation at unchanged shape and one word under is that initialiser, which matched once written `= &CELL`. A non-zero counter literal shifts the same way: written in the `for` head it emitted after the pointer initialisations original emits first, so give it its own statement above them and leave the head bare. A zero initialiser written in the head sinks the same way behind the body's first scaling, and its symptom is one prologue save word late rather than a moved body word, so hoist `i = 0;` above that scaling and write `for (; i < N; i++)`. A loop-invariant constant belongs in that chain as its own statement rather than in its declaration: `s32 phase = 0xA0000;` measured 96 of 117 with the first difference at the function's top, where the same literal written after the pointer locals matched all 117. Copies of the incoming arguments are the case with no mention order to give, since every one of them is mentioned at entry: their rotation follows live length, and GCC 2.7.2 weighs a global allocno's references by that length, so the copy whose last consumer sits latest takes the last saved register. Move the stores that consume the early copies ahead of the longer computation that consumes the late one: that closed a three-role permutation measured 54 of 62 at original size, where dropping the named local, re-typing it and reordering declarations each stayed at 54 and masking the third argument reached 56. A pointer-register exchange can also reflect a missing value lifetime. If declaration order, aliases, `const`, offset bases and cell qualification leave it unchanged, give the later countdown-cell read its own pointer local (`count = WORK; if (--count[9] == 0)`). That split closed a 25-of-40 match where those other forms did not |
| Two structurally identical blocks call one helper and consume its answer, or publish a value, and the original assigns them different registers | Keep one local set per block and do not reuse it across the two blocks: a shared pair made the allocator give both blocks the same two registers and moved ten words, while per-block pairs reproduce each block's own load targets. For a published value, split only the local holding the published value per block: splitting the record or slot-offset local instead measured worse or unchanged. This is a value-lifetime lever; statement order inside each block is unchanged. This closed a retained partial only on the stronger rung |
| Direct store swaps `a1` and `a2` at equal size; halfword limit widens | Pair the store with a limit reload before widening. Together they restored `a1` and `v0`; neither alone matched. |
| Two pointer bases read on both sides of a call exchange registers (`$3`/`$4` where the original has `$4`/`$3`) at equal size and count | Split both lifetimes at the call: one local per base before it and a fresh local per base after it. One local per base held across the call keeps each pre-call value live into the join, and the allocator exchanges the two bases there (25 of 33 at the payload size), while splitting one base alone reallocated the whole body (14 of 35); swapping the two post-call reads in source order measured that same 25 because the scheduler keeps the emitted load order, so this is a value-lifetime lever, not representation or statement order. The single-base mirror is a post-call global record pointer whose post-call uses take a non-argument register (`a2` where original has `a0`) at several indices: reload it into a fresh local after the call, or read the global directly at those sites, one reload per post-call path. One separate pointer shared by both post-call paths kept the wrong register, while the fresh post-call reload matched on the stronger rung. |
| Guard load/test displaced around a product/store chain | Trace [guard scheduling and value reuse](#guard-scheduling-and-value-reuse) before changing arithmetic |
| Three adjacent cell stores with one literal in the group; the group's order or size is the residual | Do not write the group in the emitted order: the literal's `li` and `lui $at` hoist between a neighbour's reload and its shifted value, so the literal store's source position decides only where the neighbours land. Ascending cell order with the literal written last matched, where the emitted order in source measured one instruction and four bytes short. A longer run of independent literal stores into distinct cells, with size and count already equal and only a few rows out of place, has no dependency to read the C order from: sweep the statement-order permutations instead of re-deriving the order from the emitted offsets, since a six-store run needed 720 orders before one permutation matched. When that run repeats one literal at two sites around a different literal store, the order is set by the live ranges of both constants. Placing the first repeat before the other literal and the second after it keeps both live in distinct registers. Collapsing the repeats or moving the earlier value store across the zero clears loses that overlap and leaves the body short on a retained partial |
| Entry block: the first difference is the second instruction, a literal store and a following work-object load hoisted above the prologue's `sw ra`, count far short at equal size | Write the table binding before the neighbouring literal store (`handlers = D_table;` then `D_cell = K;`). Literal first let the scheduler lift that store and the load above the frame save; the swapped pair matched at the original bytes |
| One output record filled field by field; first difference is where the computation behind a later field group sits | Write the fields in the original's store order and place a dependent lookup at the field that consumes it: the lookup and the neighbouring store group share scheduler slots, so moving those writes later merges the lookup into the wrong group. One fill measured 75/81 at 328 bytes with the dependent writes moved after a neighbouring field write, and 81/81 at 324 bytes with them at their own fields |
| Several arms of one `switch` each stall a few instructions on their own store order, and reordering one arm at a time leaves the others unchanged | One body writes an arm's independent stores in the same sequence in every arm, so take the sequence from the arm already measured and write it into all of them. A single arm's reordered sequence measured 499 of 519 instructions; the same sequence written into three arms reached 510 and into the fourth 517, where the last two differing instructions were the reviewed table placement rather than the order |
| Repeated record blocks place a store on different sides of their helper calls | Check each record's original store/call order separately. Moving the store in every block measured eight bytes over; changing only the blocks whose original order differed matched. A repeated shape does not prove identical scheduling in every record |
| First difference is a store's `lui` base where the build has the shift or product computing the stored value, and that offset survives every reordering of the block | The original sets that store's base up before computing the value, so store the value back into its cell immediately after the statement that computes it, and let the later copies that read that cell follow in the original's order. Keeping that store at the end of the group measured 120/127, moving it among the neighbouring stores without the adjacency 116/127, and computing, storing, then the neighbouring pair reordered matched: the store's position relative to its own computation is the lever, and the pair's order is a second decision that shows only once the first is in place |
| Byte size equal and the first difference is the register a later call's argument setup leaves a product in (`mflo` into the neighbouring register) | Assign that product's local above the neighbouring record store. Written between that store and the `+=` that consumes it the same body measured 88 of 99 instructions at the original size; the same local assigned before the store matched, so read this signature as statement position, not as a multiply or argument-order defect |
| Four bytes under, first difference the register of a `lui` base, where one masked byte sum is shifted once for a halfword store and once for a call argument | Declare that value local at the store cell's width (`u16` for a halfword cell), not `s32`. The word local collapses the shift pair into one shifted quantity and drops the base the second one materialised; the `u16` local keeps both, one into the argument register and one feeding the store, and matched at original size where `s32`, a second width local, an explicit truncation at the store and an `s16 *` view of that cell each measured the same four bytes short. A single-use value owes that local too: a call-derived colour component given its own byte local ahead of the store closed the last two instructions of a body at its original size. Which side of the shift that local sits on is a second decision: where one shifted byte feeds a byte store and a call argument from an unmasked byte cell, hold the cell's word at word width and repeat the shift at both uses (`s32 dir = work[0xB]; *angle = dir << 9; f((s16)(dir << 9));`), which measured 61 of 61 where an `s16` local of the shifted value held at 58, `u16` at 58, a `u8` feeding both derivations at 52 of 62 four bytes over, and one shared `s32` extension at 52 of 61 four bytes under; with the word local the store's own `(u8)` cast measured neutral, and declaring the callee's parameter `s16` instead fell to 47 of 64, so the argument's narrowing belongs to the cast at the call |
| Body short with the first difference at the point the loop's running value is established | When that value arrives as a parameter and the body only advances it, advance the parameter in place (`phase += K;`) instead of copying it into a local. Four local forms measured the same two instructions short at that same first difference, over both widths (`s32`, `u32`) and either declaration position, with chained and with separate stores, so the copy, not the local's width or position, is the lever. The mirror is a body that stores the incoming value and that value plus a constant: do not advance the parameter there, because the write-back keeps both values live and buys a saved register and frame bytes, while a local holding only the advanced value fuses original's copy and `addiu` into one add. Write each store from the untouched parameter (`p->x0 = x; p->x1 = x + K;`), which matched at original size; original's own copy word tells the two cases apart |
| A run of fixed-offset cell stores original makes once before a loop, spelled through the loop's indexed object | Put them at literal addresses before the loop. Written with the induction subscript each store's address stays loop-relative and costs its own address instruction, so three halfword clears cost three instructions, while the same three written before the loop at literal addresses matched at original size |
| A strided-record loop gains a second address register and loses original's unused frame reservation | Test a cursor anchored at the containing table base, with explicit field offsets. In the measured body, anchoring at the first stored byte kept the base induction variable live and `loop.c` created another address register, as shown in the `-da` dump. The table-base form kept one register and restored original frame. Changing only the fixed-address spelling did not help |
| Body eight bytes over at two extra instructions, first difference a drifted branch target, where the source wraps a `for` loop in an `if` retesting the same bound cell | Drop the outer `if (count != 0)` and leave the count test to the `for` head. The guard emits a second test and branch on the same cell (72 of 76 at 304->312 bytes); the loop alone matched 76 of 76 at the original size |
| A byte counter scaled by a power of two for a byte store comes four bytes short at a branch target, and the build's `sll` has lost the `andi` that masks the counter | Write the stride as a product (`(i * 4) + 1`, `(i & 0xFF) * 4 + 1`), not a shift (`i << 2`, `(u8)i << 2`, `(u16)i << 2`). GCC folded the byte mask away under the shift spellings, while the product spellings kept the `andi` and matched 125 of 125 at the original size |
| A shifted-and-masked condition nibble tested against shifted flags, where CSE masks the flags before the condition's own mask and shift and the result register changes | Bind the extracted nibble to its own `u32` mask local before the AND (`mask = (condition >> 4) & 15;` then `(flags & mask) == (condition & 15)`). Inlining the mask and shift, testing flags first, or moving the flag shift after the condition load kept the same partial; the separate mask restored condition masking, shift order and the result register, closing a retained partial only on the stronger rung |
| Branch delay slot copies one raw input on both paths while the current source clamps or offsets it per arm | Remove the per-arm clamp and assign the shared value before the branch when the delay slot copies the raw input on both paths. Keep both locals at the width their original extensions show; a narrower pair can match the original size with the copy or offset still in the wrong registers, and a mixed pair can keep the size miss, so check width pairing after the hoist. The union closed a retained partial only on the stronger rung |
| A loop updates one fixed-address cell through a pointer local and the only mismatch is a constant-load/move order at unchanged size | Bind the cell's address symbolically at its loop use site after the preceding store group (`p = &CELL;`) instead of reusing an outer pointer or deriving it from another local. Reusing the outer pointer, copying it into the loop local, or deriving the address from another local changes the loop's register web; separate symbolic bindings keep the outer and inner base phases apart and restore the original constant-load/move order. This closed a retained partial only on the stronger rung |
| Comparing a current byte field with a saved previous byte loses the shared address base and exchanges a branch delay-slot move | Keep the previous value in a local at the field's byte width and compare the promoted full-width values. A direct word symbol binding with a `u32` snapshot and word comparison measured four bytes short with the shared address base gone, while a separate previous-byte local around the pad test lost the delay-slot move; the byte snapshot with full-width comparison restored both. This closed a retained partial only on the stronger rung |
| A byte addition clamped to a cap emits an extra move while the sum stays in one narrowed local | Repeat the addition at the store after the cap test instead of sharing one local or chaining the assignment. A shared typed local, inline test and precomputed sum each let CSE merge the byte extensions, while the recomputed form matched. This closed a retained partial only on the stronger rung |
| A record field freshly assigned from a formal equals that formal and two later destinations compute the same difference from it | Use the field at exactly one destination and the formal at the other. Using either value at both sites loses the repeated subtraction, while either single-site split matched; confirm the field equals the formal on every incoming path. This closed a retained partial only on the stronger rung |
| A loop byte index incremented in place lets CSE reuse its pseudo and drop a copy in a call delay slot | Hold the successor in its own narrow local instead of updating the index in place; the in-place latch lets CSE merge the latch with the index pseudo and delete the delay-slot copy, while the separate byte successor restored it. Keep fixed record offsets as named `s32` locals when the address add operands swap. This closed a retained partial only on the stronger rung |
| A straight-line byte initializer's tail store sits at a large offset from the head base and leaves the body one instruction short at the original size | Advance the byte cursor explicitly to the tail offset and store through the advanced pointer (`p += OFF; *p = 0;`) instead of a constant subscript from the head base; the advance reproduces the original address add and keeps the linked store order. When an early shared constant is already CSE'd, move its independent first store earlier and check the linked order. Closed a retained partial only on the stronger rung |
| A word flag assembled from several narrow status loads, where original masks each load separately, leaves the body short | Mask each status load before it joins the word flag; one mask applied to the joined word lets GCC share the mask and drop the per-load `andi`. Closed a retained partial only on the stronger rung |
| A record body emits cursor `addiu` updates and places a companion read ahead of preceding word stores | Address each field at its constant offset from one record base instead of advancing a cursor, and place that read after the preceding word stores; the constant offsets remove the cursor updates and the read position matches the load order. Closed a retained partial only on the stronger rung |
| A pointer load trails a shift and an ordinal byte store, but moving it earlier lets the first coordinate store pass the byte store | Capture the pointer inside each arm before storing the ordinal and read each coordinate triplet at fixed offsets from its record base. Only the pair restored both orders on the stronger rung |
| A near-exact body trades the registers of two locals that share one trailing conversion | Widen one local so both share that conversion; the changed reference counts move GCC's weighted allocation to the original register pair, then order the two assignments as the original schedules to close the remaining immediate. Closed a retained partial only on the stronger rung |
| Nested conditionals select one of two constants for the same destination store, or a four-corner record's coordinate stores follow declaration order | Collapse the tests into one short-circuit `||` expression (`g == 1 || g == 2 ? A : B`) so both comparisons feed one selection, then write each corner's coordinate stores in the order its source operands are read, X before Y per vertex. The short-circuit form removes the repeated selection and the source operand order places the stores; both were needed to close a retained partial at the stronger rung |
| A guarded record field is decremented after two sibling field stores, and the build assigns the field load and a sibling load to the same register | Write the update as a prefix decrement on the field (`--rec->field;`) in its own statement after both stores. Explicit subtraction or a saved old value moved the field load into the wrong register and lost the load schedule, while the prefix decrement keeps the narrow read-modify-write at its original site and restores it. This closed a retained partial at the stronger rung |
| A value selected in one branch arm and consumed after the join: size and count already equal, a few instructions differing only in which registers carry that value's neighbours | Declare the selected offset inside each arm instead of once at function scope. One function-wide local is a single pseudo spanning both blocks, so GCC 2.7.2 local allocation gives the adjacent temporaries each other's registers; the per-arm declarations restored both swapped pairs at the same size and count, and the `-da` local dump showed the shared pseudo and the dying shift register. A wider scope or a reused index local kept the swap, so this is a value-lifetime lever that closed the partial at rung 3, not a representation or statement-order one. |
| Two cells are updated and republished in turn, and the second update's reload of the first cell is missing | Compute both updates before publishing either: the original reads both cells, then stores both. Publishing each field right after its own update lets CSE forward the stored value into the later read and drop the original's reload. Where the later stores re-arm a cell through a pointer the body already holds, give the re-arm its own pointer local instead of reusing the main work pointer; that split plus the publication order closed the partial at the value-lifetime rung. |
| Setter calls take their arguments straight from a record, and the body lands short with the argument setup in another order | Stage each argument in its own local before the call, at the width the callee declares, and order those assignments as the original's stores show, x then y then width then height for a tile setter. Inline field reads at the argument list let the build fold or reorder the setup and leave the body short; staging the signed dimensions restored the original bytes and left only the assignment order, which that stored sequence closed. |

Named extern-array indexing can emit folded `lw table(index)` and assembler
`lui $at; addu $at,$at,index`; fixed-address arithmetic may emit compiler's opposite
operand order. Neither representation universally wins. Known RAM pointer-valued
global needs narrow evidenced local extern, not anonymous macro hiding ownership.

## Sibling seeding and clone proof

When a span can seed from a sibling function, these rules govern the seed, the clone proof and the shape evidence. Classify the span before the first edit; the [eligible-condition levers](match-loop.md#eligible-condition-levers) and [terminal ladder](match-loop.md#terminal-ladder) route the rest:

| Sibling condition | Lever and action |
| --- | --- |
| Byte-identical sibling in another target, already lifted | Route to clone dry-run. |
| Discriminating immediate appears only in this target's own binaries | No byte-identical sibling exists anywhere; decline without an adapter call. |
| Byte-identical twin whose own row is still `asm` | No source to clone: prove the span equality with one payload `cmp`, decline the adapter, and seed from the nearest exact sibling, whose body differs only in that discriminating immediate. |
| Twin inside an uncarved `bin` segment | No function row or asm extract; compare its payload words at `address - load` to establish the family statement order. |
| Near-identical sibling | Supplies shape evidence, not clone proof. |
| Sibling differs only in stored literals, the `sll`/`srl` count of a value expansion, the constants its calls pass, a referenced symbol's address (one `0x8000` page: only that address's `%lo` word differs), a pointer-cell/record byte offset, its test (equality on a re-read cell versus an unsigned bound on the value just stored), or its own `j`/`jal` immediate at another address | Those absolute words differ by exactly the offset delta between the two spans — relative branches and every other word stay equal. Equal deltas across every differing word prove one body; an absolute word that does not shift by the delta names a different callee. Copy its statement order, operand forms, offset-local spelling and declaration style; write this function's own literals, passed constants, shift counts and symbol bindings from the original bytes. |
| Stored handler-address immediates change by different amounts | Verify each reconstructed address against the payload; such installers supply a statement-shape seed, not byte-identity or clone proof. |
| Diff reaches a relative branch, the loop test or the tail | A different walk of the same record; yields shape and naming only. |
| Sibling differs in its returned value, a store's source expression, the order two adjacent stores take, or calls/stores only one side has at their own positions | Take a site's store sequence from this span's own bytes where the sibling's two adjacent stores are swapped; take that one statement in the direction the original shows, adding the call or store it has or dropping the one only the seed carries. |
| Sibling differs only in its frame reservation | Still seeds: transcribe it and restore the size with the one unused local of the missing size. |
| Several siblings each show one region | Take each region from the exact sibling that shows it (a saved-state group from one, a guarded tail from another), writing this function's own literals in both; never force one sibling's whole body. |
| An operation no exact sibling carries | Take it from a sibling still on its `asm` row — that disassembly is original bytes, so its shape is proof rather than a claim, unlike a partial lift whose spelling may be the residual itself. |
| Choosing among donors | Pick by shape at the site that differs, not address proximity. A same-target copy reaching a shared call from the untaken side of the branch while this span takes it is shape evidence only: transcribe the sibling whose arm direction matches; with no matching donor, keep the order and write that one test's polarity from this span's own bytes (the span equality still proves the body; the inverted site bars clone alone). |
| A site's branch triple | `beq`/`beq`/`j` is a two-case `switch`; a lone `bne` is an `if`/`else`. One target can hold both variants and a nearer sibling can carry topology this span does not have. |
| Mirror sibling (inverse operation, inverted constants) | Qualifies on the same terms: copy its statement order, operand forms, offset spelling and declaration style; write this function's own operator and constants from the original bytes. |
| A byte-repeat block reporting every member at function offset 0 with one instruction count equal to the full span, across several targets, with no macro owner | One whole-function candidate family: the exact member is a clone representative, the rest are shape donors, and the members plus support are recorded as a harvest candidate; membership alone is no interior-window evidence and no adapter call is owed on this member alone. |
| Measurements carried in the sibling's own metadata | They are that sibling's: take your own live diff before the first edit and ledger it as the baseline. |
| A sibling comment's list of further carriers | Re-prove each named span with your own payload `cmp` or leave it out; a copied list the bytes contradict costs a comment-only edit and a fresh gate. Verify each cited sibling's branch instructions too. |
| An exported pointer run | Proves entry order, not guard equivalence; a zero test and a comparison against a nonzero literal are different shapes. |
| An exact body whose entry names this span | A seed to prove with one `cmp` of the two spans; a twin that recorded this span supplied the statement order, operand forms and name of a first-gate exact. Write each entry as the `cmp` that proved the spans equal, never as a lift status, which the next lift falsifies and returns as a comment-only edit. |
| A draft calling one callee with two arities | It reports the live registers at the wider site, not parameters: take the narrow arity the exact body declares, because those extra words are values the block already holds and a widened prototype still matches every byte. |

## Control flow

Interpret every delay slot on both paths before changing equal-valued arms; slot
constant may be comparison operand, not selected result. Bounded matrix: ordered
then nested/inverted equality; separate ungrouped cases; duplicated arm stores/
returns; shared locals or labels. Two equality tests on one call result that select
the same value take one disjunction with a single assignment
(`if (f() == A || f() == B) v = C; else v = D;`): the original reuses one assignment
block for both hits and puts `li C` in the branch delay slot, while an `else if`
chain repeating the assignment emits the merged compare form instead. When every arm
re-tests one byte and stores, keep those cases ungrouped: arm stores stop the byte
staying live, so separate `if` statements re-materialise the base and reload it per
arm, while a `switch` or `if`/`else if` chain evaluates it once and drops that
reload. Grouping also decides reach, not only reloads: where a successful arm must still
evaluate the tests below it, those gates are separate `if` statements, because an `else if`
chain sends that arm past them; one such chain measured 252 of 312 instructions in a build
32 bytes short, while the separate-`if` spelling reached 312 at the span's own size. Locals may
change register web. GCC can normalize chain inversion regardless of spelling; another
spelling alone is not new evidence. A test's strictness is that same neutrality: one
arm's byte test written `x > K` and the same arm written `x >= K + 1` measured
identically exact at the original size and count, so spend the variant on the arm
order or the tested value instead.

If shared UV stores tie coordinate registers across a branch, put all UV stores
in each arm to split CSE blocks. On the stronger rung, splitting the `GetClut`
call also removed narrow copies and restored the frame; adding width first
matched the remaining operand order.

When several range tests reach one shared arm body, a single disjunction keeps the
bound live across the joins and shifts that arm's allocation; write each window as
its own guarded `if` carrying the identical body, and the compiler cross-jumps the
bodies into the original's single arm while each guard re-materialises its own bound.

Chain shape is not spelling. A two-case dispatch on a shared state byte whose original
prints two `beq` then one `j` is `switch (state)`. The `if`/`else if` form compiled the
arms `0x14` short, which moved every table word with them and made the reviewed
placement check refuse the section: those words are arm addresses, so this refusal
points at the arms, not at the row. Read the emitted table's words against the
payload's own, and the refused slots become that arm list: slots holding one address
move together, so their count and shared offset name the arms still wrong (25 of 31,
then four, then seven default slots each off by one arm's 4 bytes), and the refusal
turns back into an ordinary instruction diff as those arms reach their length. The
`switch` matched on the first measurement.

Case density decides the same shape again, and the build's own output picks the form:
a build that emits a compare tree where the original has an absolute table holds too
sparse a case list for psyq gcc to build one, so read the payload table's word count
as the case range and write every value in it as its own `case`, including the values
whose only statement is the shared tail. A seed listing only the values that carry
statements left that switch as a compare tree, over the original's size with one
table fewer, while the dense list emitted the original's table and matched. A list
already dense enough needs no filler: sparse cases with no `default` emitted the
original's complete table on the first gate, its unowned slots taking the block after
the switch by themselves, so add a range value only against a measured compare tree,
never against the gap words alone.

Clamping a read value into a two-sided range is topology as well: test the lower
bound first and nest the upper bound inside the taken arm
(`if (v >= LO) { if (v < HI) x = v; else x = HI; } else x = LO;`). Twenty attempts
on one such clamp - ternary chains on either side, a compound `&&` guard, inverted
and swapped arms, the clamp in place and copy-then-test - measured 171 to 184 of 187
instructions, and only this nesting matched. Where the lower bound is a separate
`if` and the upper bound a ternary, test the failing side. `v > HI ? HI : v` held
the original count at the original size, while `v <= HI ? v : HI`,
`if (v > HI) v = HI;` and an `if`/`else if` pair each measured 91 to 98 of 160 at
a shorter size. A nested ternary grew past the original size. A sibling value derived from the same source is an order axis, not part of the clamp. When a call takes one clamped result and one affine sibling, assigning the sibling to its own local before the clamp test matched on a retained partial once the dispatch shape was fixed. Leaving the sibling inline at the call kept the body four bytes over and four instructions short.

Test depth is the same lever one level out. A guard on a shared flag whose taken arm
tests a mode byte around a call run measured 28 of 60 instructions with the frame 16
bytes under when the mode test was written outermost, and 39 of 60 at 12 bytes under
when each test became its own early return, while the original's flag-outermost nesting
with the flag-clear path as the then-block and the flag-set path as the trailing `else`
matched at its 240 bytes. Folding the inner mode test into a range compare and picking
the sub-state into a local each held that same short count at the same size, so the
depth and the single then/else chain are the residual, not the test spelling.

If `x + (test ? 10 : 6)` comes out short, add the common bias before the
conditional increment. `x + 6 + (test ? 4 : 0)` matched;
`x + (test ? 4 : 0) + 6` stayed 24 bytes short. Subtracting the complementary
increment from `x + 10` restored size but not bytes. Keep the base wide until
the final conversion.

Branch calls `if (cond) f(x+A); else f(x+B);` can merge into one `jal` where ternary
argument does not. The same holds for identical argument lists: writing the call in
both arms can produce the single original call site through cross-jumping, and it
keeps the per-arm argument setup the original shows.
The pre-CSE graph matters even when the final calls agree. Branch-local calls
can keep separate joins through CSE and allocation, then merge in a late jump
pass. Those joins can stop pure coordinate sums from surviving across packet
calls, removing saved copies and spills. Compare early dumps with final
instructions before treating the two call spellings as one optimizer class.
The single-call spelling fails at
that join when one arm passes a literal: a conditional expression, or an `if`/`else`
assigning one argument local, hoists the literal above the test, fills the load-delay
slot with it and drops the join's `j`, two instructions short at the original size.
Arms that each pass a
different table base never cross-jump, so a dispatch whose arms differ only in that
base keeps one call site per arm, each with its own setup. Arm stores merge the
same way: two stores into one cell whose constants share a high half cross-jump
into the one join store with that half's `lui` filling the branch delay slot, so keep
the store in each arm rather than selecting into a result local, which holds the
value in a general register and one more register live. A computed value joins the
same way: where the arms differ only in the mask that feeds one shift and one store,
writing the shift into each arm (`(f & 6) << 5 | 0x3F` against
`(~f & 6) << 5 | 0x3F`) reaches original's single store, while choosing the mask
in the `if` and shifting once after the join, or the ternary over one shared shift,
leaves the save group exchanged and the body short at the original byte size.
Keeping the store in both
arms is not enough on its own: a constant stored in one arm and a read-modify-write
of the same cell in the other merge into one join store with a selected value even
when the constants share no high half, which dropped that arm's load and store and
left 28 of 39 instructions at the original size, while a separate pointer base for
the increment arm restored the per-arm store. Read the store count off the
original before choosing that: the cross-jump applies where the original stores once
per arm, while an original that stores once after the branch keeps the store there and
selects in the arms. This also applies when both arms choose the same constant. A literal at the join
left one instruction different; separate arm stores added twelve bytes. Assigning
the constant to a local in each arm, then storing it once after the branch, matched,
and a join that only tests that constant takes the same arm-local bound: leaving the
literal in the shared tail measured 62 of 65 at the original size with the first
difference on the constant's register, while the arm-local form matched 65 of 65.
For a three-way chain over one loaded byte, storing a constant in each arm merged
into the original's single post-branch store and matched. Selecting into a local
instead mismatched at the original size. Reusing the loaded byte's local for the
result put the constant in the wrong register, with the first difference at `li`. A guard that picks the sign of one delta on a shared halfword is
that second case: assign one pointer and one value local in each arm and store once
after the branch, so each arm keeps its own base materialisation and load while the
join holds the single store. That merge also needs each arm
to read the cell's base itself: a pointer loaded once above three arms that write one
byte cell kept all three stores, with the first difference at the extra store, while a
base read inside each arm folded them into the original's single post-branch store.
That merge also costs instructions when one constant reaches one cell from two
nesting depths: an outer arm and an arm inside its `else` chain are identical blocks
to the late jump passes, which merge them, drop the outer arm's own store path and
land short, two instructions in one measured case; the first difference then sits on
that outer arm's own branch, which jumps to the merged block with an unfilled delay
slot instead of reaching the store that carries the constant. Give the inner arm its
own result local at the store width and hand it over with one assignment after the
chain, since that copy coalesces in registration.
The accessor is not the discriminator: the constant slot form and the named cell
measured the same while that read stayed above the arms. Do not route that argument
through one shared constant local: with one call it hoists the fall-through arm's
constant above the test and fills the branch delay slot with `sw $ra`, three
instructions short of the original. A signed pair such as `-1` and `0` fails one step
worse: selecting it into a local drops the branch for a compare-and-negate, so the
duplicated call is the spelling that keeps it. Early returns versus initialized
result changes `$v0` lifetime. Two constants that share no high half still
cross-jump for that call-carrying select, so per-arm stores do not save it: every
function-level spelling, counting a result local, a conditional expression written
into the cell, a store in each arm and either polarity, came out short of the
original. Arms that hold nothing but the constant store are not that case: the plain
`if`/`else` pair matched at the full count, while the ternary folded the pair into one
selected value and inverted the test at equal size, and writing one constant first
for the test to overwrite measured ten instructions further short.
Nesting the select inside the positive guard block that carries the function's own
`return 1` splits the arms again; in that block the arm order is the last variable,
since the correct order leaves the branch delay slot unfilled and the mirrored
nesting stays short at the same size. When the guard wraps calls and stores and each side
ends in a different constant return or constant store, put the work inside the `if`
with the constant arm after the block: the work arm goes out of line behind `beq` while
`j <epilogue>` keeps `move $v0,$zero` in its delay slot. Read the arm order off the
original as well: the arm the function falls into is the `if` body, and the arm the
branch jumps to is the `else` or the block after an early return. Reversed arms that
each end in their own return keep frame and size and only invert the test and its
target, so a `bnez` where the build emits `beqz` is this ordering choice, not a later
rung. Arms that end in no return read the same way, and there the branch opcode is the
whole tell: one arm was a single store and the other a multi-statement chain, the `==`
order with the store first emitted `beq` plus a `j` around the chain, four bytes short,
while the complement test with the chain as the `if` body produced the original's `bne`
and matched. Arms that both end in the same constant return are that case with the shared
constant as the only tell: choose the written order from the arm the branch enters,
because ordering by which arm does more work instead inverts the test and hoists that
constant above the other arm's stores at unchanged size and count. That constant also
fills the branch's delay slot, so write the tested arm as a leading guard whose tail
ends in the `return` and let the fall-through arm reach the same tail: one `return`
after an `if`/`else` leaves a `nop` in that slot and hands the stored constant the
register the answer held. A select between two
constants for one call argument takes that ordering without returns: the original
materialises the constant it keeps before the test (`addiu reg,$zero,C`) and assigns the
other after the branch, so write the polarity whose false arm is that first constant.
The mirrored polarity held frame and size and still mismatched three of 52
instructions, first where the default constant is materialised. When two arms
rejoin a common tail instead, the inverse order is not size-neutral: skipping the arm
written first needs its own `j`, which cost one instruction and four bytes at an
unchanged frame. An `else if` chain whose tail arms already carry their own statements, short by four bytes with the first difference the `j` past the chain landing four bytes early, is the middle test's polarity and not the arm order: negating that one test, with both arm bodies untouched, matched the whole body. A result local live across
the calls cost a saved register and frame bytes, and an early `return B;` before the
block relocated that return out of line instead - `.text` size stayed equal and only the
branch shape differed (`bne` to a trailing `move $v0,$zero`). A guard that returns the
same constant a loop exit holds is that case from the other side: the early-return
spelling needs `bne` plus `j` to reach the shared block, while wrapping the body in the
guard's complement, looping with `for` and keeping the constant arm inside the guard,
matched where the early return and the same wrap under a do-while both stayed short
(43/52 against 51/51, the short forms four bytes over the original at an unchanged
frame). In a `switch` case whose nested guards each return the constant the function's
own tail returns, write `break` at every exit and leave one `return` after the switch:
each `break`'s delay slot then takes the tail's result copy, where the per-site
`return C;` spelling measured 116 of 137 instructions at the payload's size, first
difference the register that holds the arm's loaded value. Early returns elsewhere in
the same function stay, so read the choice at each exit group, not once per body.

Per-arm cleanup is the arm merge in the other direction: when every case of a
`switch` ends with the same block and the original's failure edge lands past it,
write that block inside each case before its `break`. One copy placed after the
switch gives the default edge a block the original never enters, and the first
difference is that branch's target, one instruction away, with a re-arm constant
then hoisted into the case's delay slot. The identical per-arm tails cross-jump
into the one site the original shows, so the cleanup still emits as a single
block. Where two switch arms reach the same guarded tail and the original shares one gate accepting either of two constants, repeat that full two-constant guard in each arm; a partial that gave each arm only the constant its path appears to use splits the gate and stays short, while the identical guards cross-jump into the original shared block. Where the original keeps a call plus two cell clears inline in every arm,
write that tail out per arm and give the cell those tails share a pointer local of
its own, which materialises its address once instead of per arm. One such body
measured 439 of 448 with its tails merged into one site and closed at 448 with both
changes in place. Share that local only across arms that address one cell. Where each arm
seeds its own record, declare the index and the pointer inside its own case block,
because a function-scope declaration is one live range across the arms and gcc then
answers them with a single register set: a first seed that declared both at function
scope measured 555 of 573 with the record-seeding arms the only differing hunks,
summing the address into `$a0` and holding the store constants in `$v1`/`$v0` where the
original sums into `$v0` and keeps them in `$a0`/`$v1`, while the per-arm declarations
matched all 573 at the same size. That is a rung-3 live-range class, not a rung-1
spelling. A pointer local declared at function scope across disjoint case arms can
instead re-materialise the cell address with an extra `lui` where the original stores
through the pointer; declare that pointer inside each arm's case block, and the
store keeps its base and count. The same live-range split applies to sequential
passes in one loop body:
a function-scope value temporary shared by two passes pins the later pass's value
to the earlier pass's register and lets the scheduler hoist it, while declaring
each pass's temporary in its own block scope matches at the original size and
count. The same split covers sequential guarded call-and-store blocks too: a scaled row-offset local
declared once at function scope measured 102 of 123 instructions where one declared
inside each block, or the scaled product inlined at each store, matched 123 of 123.
A route switch that shares one offset local across its arms is that split again: a body
already at the original size and count stalled on a register exchange between a pointer
and the offset local with the offset in a branch delay slot, while declaring the offset
inside each arm's block, or one local per arm, matched exact; statement and declaration
order shuffles held at the same stall and folding the offset into the value expression
measured lower, so the scope is the lever.
Mirror that at the head of an arm: where the original's compare names
the epilogue block, the arm's work is its success path, so write that test as an
arm-leading exit guard (`if (slot == NO_FREE) break;`) and leave the seeding and the
arm's tail after it at the arm's own scope instead of wrapped inside the success branch.
The wrapped form held the payload's size and stayed one instruction short with the first
difference on that compare's target, which pointed inside the arm rather than at the
epilogue; the guard-first form matched at that same size.

The table follows the highest live case, not the number of arms. Where the
original's dispatch table is dense over its index and every unused slot names the
exit, spell a `switch` over the live arms alone and let the compiler pad the table
to the highest label, which keeps the bound and each dead slot's target.

GCC loop rotation can move invariants: assigning inside loop body can permit late
hoisting/preheader copies; moving before loop can lose them. A residual that is one
register-to-register copy of a cell address has the arm as its lever: assign that
address inside the arm that stores through it, because one assignment above the loop
puts the copy ahead of the hoisted invariants. Its position inside the arm is not a
lever: pre-store, post-store and block-scoped forms all measured exact. Keep only measured
semantically correct shape; record negative experiments before trying another shape.
Hoisting also reorders whatever sits beside it: a mask the body re-derives from an
argument each iteration belongs at that use, because assigning it once above the loop
moved the neighbouring entry-block masks and rotated the temporary pool at the same
size. A loop-invariant literal or type constant declared inside the loop body
rematerializes per iteration at the original size; declaring it above the loop holds
it in a saved register and grows the frame.
A loop body's next-step value is the mirror case: keep the current step in one local and
leave the next-step expression inline at each consumer, because a local for the next
step spans the helper calls that consume the current one and measured 156 of 252
instructions, both locals with the last vertex on that local measured 178 of 252, and
the inline-next forms matched 252 of 252. When a loop's phases derive from a step, the
written arithmetic direction decides the last instructions. After every ordering
permutation of the loop's paired new and old value slots plateaued one or two
instructions short, deriving next, previous or both phases from the step and
subtracting the step from the next value each scored lower, while adding the step to
the current value matched, so a stepped loop that exhausts ordering variants takes the
arithmetic-direction rung next.
When the original's entry branch carries the loop index's zeroing in its delay slot,
put the `index = 0;` statement before an explicit `if (count != 0)` guard and keep the
body as `do`/`while`: the count is an unrestricted byte, so the guard is required, and
the `do` supplies the latch compare the original shows. That zeroing also matters when
the counter feeds a scale before the loop: folding `index = 0` into the `for`
initializer moved the first difference to instruction 0 at unchanged size, while `for`,
`do`/`while` and `continue`-per-bound-test spellings of the loop measured identical, so
spend no variant on the loop keyword. That neutrality holds only while the latch
compare is the exit: a counted body whose only exit is a `break` at the top needs the
`for` form, because `do { ... } while (i < N)` re-emits the stop test at the back
edge, measured five instructions and 20 bytes over the original with the first
difference on that back edge. For a capped row walk, test the cap first and
append the live bound with `&&` so the last iteration adds no volatile read.
If `addiu` biases the wrong argument, test the guard with a narrowed row offset
before adding the base. Prove the offset fits; the two changes matched together.
A constant-bound walk can also need a top test. With a zero-initialised
counter and a nonzero constant bound, the original had no entry branch. The
`do`/`while` form peeled the first iteration and duplicated the body, matching
8 of 18 instructions at 116 bytes. Both `for` and `while` matched all 18 at the
original 72 bytes. A terminator walk whose original shares one load
between its top exit test and the byte it stores keeps that test as its own
`if (*p == 0) break;` ahead of the body; the condition spellings (`while (*p)`,
`for (; *p; p++)`) rotate the walk so the store's byte is loaded again after the
store and the advance moves ahead of it. Neutrality also ends where the body closes
with a store group that carries a value read: kept as the `for` increment the
counter schedules after that group and matched, while the same body with `i++`
written among those stores measured three instructions short with the first
difference inside the group, and the same two spellings with no read in the group
measured alike. Read the increment's placement before spending a sweep on the
stores. Keep only the counter increment in the `for` clause when the body must update a
stored value first. Putting both updates in the clause, or both in the body, added
one instruction and four bytes. Incrementing the counter in a `do`/`while` condition
also matched. The guard
applies with no zeroing in play as well: when the original leaves
load-delay `nop`s ahead of the loop's own setup, a plain `while` hoists that setup
into a preheader and fills them, so write an explicit guard with a `do`/`while` body
and keep the bound expression inline in both tests, while the same shape carrying a
declared `end` local measured 125 of 141 instructions. Inline owes each test the
original's own load: one exact body read the entry bound through a hoisted `&cell`
local (`if (i < *count)`) and the bottom bound through the map symbol direct
(`while (i < D_<ADDRESS>)`), so spell each test as its own access instead of forcing
one form on both. One cell word narrowed into a stored byte count and reused as a bound
keeps both spellings at once: the stored byte local plus each bound written as the
inline mask of the source word (`count = word & 0x7F;` with `i < (word & 0x7F)`). A bound
through the count local measured 46 of 64 at 240 bytes, an inline mask with no count
local 47 at 252, every other count width or per-arm spelling 43 to 47 at 236 to 252, and
that pair 62 of 64 at the original 256 bytes.

A shared test after value-producing arms extends a local across the join. Test
per-arm checks branching to the existing common operation. When that common statement
sits behind a further guard that only some paths reach, write it once at a `goto` label
inside that guard and jump there from each arm's own test, so both arms share the one
store the original branches to. For tail-merged stores, express the original
subtraction, saturation and capped paths explicitly; retain sentinel exits and each
path's memory effects. Duplicate no calls or volatile reads.

For indexed fields, match the original calculation's branch boundary. A partial
stride such as `four = slot << 2` before the branch, completed as
`(four + slot) << 6` inside each arm, can preserve folded field addressing where
hoisting the full stride does not. Prove unsigned range, shifts and equivalence to
`slot * 0x140`. Share only until an intervening store/call can change the index;
preserve original post-store rereads. Do not add volatility to force them.

For preheader or delay-slot order, test block-local initialization or evidenced
[operation-scope placement](#operation-scopes-and-loop-note-dependencies). If a constant loads
after the base instead of before it, initialize a byte local for the store and
promote it to a word local for the comparison before assigning the base.

Write a two-sided range guard as the inclusion conjunction the original branches on,
`(x >= lo && x <= hi)`, not the exclusion disjunction `(x < lo || x > hi)`: the
exclusion form emits the inverse test and swaps the arms behind it while size stays
equal, so a wrong tail arm order there is a symptom of the range spelling rather
than a second defect. Masks and a re-typed narrow index on that compared value
measured neutral at the same residue. A conjunction also folds rather than swaps
arms when its low bound is `>= 0`, because that pair is exactly the unsigned bound:
GCC emits one `sltiu` and lands two instructions short of the original's separate
sign and magnitude tests, so write each test as its own early return. Where both
tests guard one shared arm that no return separates, nest them
(`if (x >= 0) { if (x < N) ... }`): the conjunction measured nine instructions and
four bytes short with a single `sltiu` where the original has `bltz` plus `slti`,
its first difference the register of the `lui` that builds a shared cell the
guarded arm writes, and the nested pair matched at the payload's own size while the
compared local's width measured neutral at that spelling. A `lui` register
difference beside one folded compare is therefore that guard, not the address's
build count. A bounded range whose lower bound the original subtracts before a
single `sltiu` is that wrapped unsigned compare, not the two-test conjunction:
write `(u32)(x - lo) >= N`, casting at the compare so a value below `lo` wraps into
the reject range. Two signed compares cannot emit the `addiu`/`sltiu` pair, and the
failure arm stays the early return. A conjunction the original does keep is the
redundant equality: where it compares a value with the bound itself ahead of that
`sltiu`, write `x != K && x < K`. The equality is implied, yet GCC keeps both tests
as written, and the bound alone matched one instruction fewer and emitted four bytes
fewer at the same seed. A pair of adjacent discrete code values is that
same single compare with `N = 2`, so write `((v + 0x100 - lo) & 0xFF) < 2`: the mask
is what keeps the compare `sltiu`, while a lone code value in the same body stays
its own `==` on the byte cast. The wrapped compare and a disjunction of `==` tests
are one spelling only while the compared value is the byte lvalue itself: the
equality run folded into one `addiu`/`andi`/`sltiu` pair per adjacent run plus the
lone code's own compare, so take whichever the seed shows and owe no probe on the
other. A wide local or an explicit cast folds that surviving `andi 0xFF` away, so
the equality run belongs on the cell: ten variants that read the byte into a `u32`,
`s32` or `u8` local all stayed four bytes short at an unchanged count with the first
difference on the missing mask, while the same tests written as repeated reads of the
cell matched at the original size. An `andi .,.,0xFF` directly after an `lbu` plus a
range check marks that lvalue chain, not a source mask.

Each exclusion gate keeps its own constant order: where one body tests the same
cell against two code values in two separate gates, read every gate's own
`li`/`addiu` pair instead of copying the other gate's order. Writing both gates in
one order measured short, and correcting only the gate the diff named moved the
first difference onto that gate's base register, which was then the body's own
residual.

Unrelated reject tests around a block that itself calls are the opposite case: write
them as one conjunction with a single `return 0` after that block. A ladder of early
`return 0`s merges its returns into one block at the first reject position, so that
block takes the slot the accepted block's call needs and the accept arms swap;
measured at unchanged size with the first difference inside the reject region. Where
the accepted block calls nothing further, the early-return ladder is what matches.

A guarded dispatcher (`sltiu` bound, table base, one indexed load, `jr`) gives the
dense switch shape directly: one arm per table word, in order, and the arm an
out-of-range index reaches is the default, so that case carries the default's
statements instead of a duplicate block. Count the labels off that bound: a sparse
`case 0:`/`default:` set builds a comparison chain and emits no table, which surfaces
as a reviewed-`.rodata` placement refusal with no instruction count, so a `sltiu N`
with no MIN subtraction and an N-entry table owes labels 0 through N-1. Sparseness
alone does not decide it: a set that declares no `default` and leaves its
unpopulated slots unwritten built the table with nine of 22 slots populated -
`sltiu`, scaled load, `jr`, those slots sharing the return edge - so read the
original's dispatch before adding empty labels or a chain. The values below an
arm's own case are part of that dispatch: where the original sends two values past
a `case 2` arm together, write them as empty grouped labels on one `break`
(`case 0: case 1: break;` ahead of `case 2:`), which gained four matched
instructions at unchanged size, while the same arm as a lone `case 2:` measured
654 of 686 with the body twenty bytes short. An idle value takes its own empty
case for the same reason: a two-value dispatch whose original compares the
dispatched value itself, then materialises the acting constant and compares
again, sends the first value nowhere, so keep that arm as `case K: break;`
rather than dropping it, because an arm set written as a lone `if (v == K)`
compares a materialised constant with `bne` and loses the direct compare. An arm
set whose
unmatched values leave through the shared epilogue needs its own `default: return;`
when another arm `break`s into a tail after the switch: without it those values
reach that tail too, and the arms measured two instructions short at the original
size. When one arm falls through into that tail, the gate measures its placement as
well. A table-emitting switch with the tail written after it fills the unmatched slots
with the tail's address, so the refusal is a reviewed `.rodata` placement naming the
slots the original points at the epilogue, and a live-range change in the arms does not
move them. Write the tail inside that last arm and reach it with `goto`, which keeps
one copy and measured exact. Such a body's switch operand is the
address-taken byte, read once for the
whole body: a direct `switch` on the named byte measured 51 of 83 with the frame
eight bytes over, and an `if`/`else` chain on a byte copy 41 of 81 with it short.
Label placement is part
of that shape: write `default` first, because with it last the same arms measured
four instructions short at that size, and a middle `default` with the cases
reversed stayed short there too. That placement belongs to the table form: a
sparse `switch` can lay out its comparison chain differently from the written case
order. Keep `default` where the original chain needs it: writing it first added
eight bytes, while an `if`/`else if` chain was twelve bytes short. Sweep case order
when the first difference is an arm's branch target. One three-arm order matched
120 of 120 instructions; the losing orders were 29 to 31 instructions short and
28 to 36 bytes under. Neither ascending order nor the original compare sequence
predicted the winning written order. When a switch returning constants leaves one dispatch branch inverted, group cases by shared returned value and order the groups by that value: separate per-case returns in case-label order kept the branch inverted, while the grouped form matched and restored the shared return edges; this closed a retained partial only on the stronger rung. A case
that carries the default's
body must be numbered below the cluster's lowest real case, where it folds into
that same bound: numbered inside the cluster it measured 150 of 143 instructions
at 600 bytes against 572, and one above the top 144 of 143 at 576, while every
below-cluster value probed, zero included, byte-matched, so take one and spend no
variant on which. A comparison chain needs that pair with no bound to fold into:
both labels on one block (`default: case 0:`) emit the body once, as the chain's
fall-through with its first instruction in the last compare's delay slot, which
measured exact. When the first seed already builds to the original `.text` size
and differs only at address-bearing words, the source shape is settled; finish the
symbol bindings and the reviewed table placement before probing more C. A table
whose entries differ only in which block each case value reaches is part of that
step, because the reviewed `.rodata` compares entry contents: when reshaping the
arms leaves one differing table word at matching `.text` size, move the case labels
and leave the bodies alone.
The dispatch value's own width is part of that placement. A `u8` mask cast on the
loaded mode emits one `andi` the original lacks and shifts the emitted jump table a
word later, which the gate reports as a reviewed `.rodata` placement refusal at the
original instruction count, so test the loaded value at its own width and drop the
cast.
The mirror carries no bound at all: a body that loads a state byte, scales it by
four and adds it to the table base with no `sltiu` in front is one indexed call on
an extern bound at that word, whatever the entry count, so write no clamp, no
bound check and no arms.

A guard whose second operand is a call that reads another cell takes the whole test
as one short-circuit chain (`if (mode != K || wait(cell, id) == 0)`): the second
operand keeps that cell's load and its `jal` on the matching path, where the original
has them, instead of both landing ahead of the first test. Two guards on one byte whose
misses reach a shared arm take the same chain, with the work between the tests written
inline: as two `if` statements the first guard branches to the second test, where the
original branches to that arm. A query the test asks twice (`f() == 1 || f() == 2`) writes
both calls inline, the second behind the first test; the span's two `jal`s are the
evidence that no cached answer local belongs ahead of it. If the following
loop swaps its counter and base registers, try `i = f(); if (i == 1 ||
(i = f()) == 2)` and reuse `i` for the selected page before resetting it.
Keep the second call conditional.

### Operation scopes and loop-note dependencies

Diagnostic history only. Never introduce a loop to generate compiler notes.
The following pass observations explain rejected shapes, not allowed repairs.

An operation scope can change CSE regions before scheduling. A loop-end note can
end a region, allowing dead-copy cleanup to remove a narrow view that would
otherwise serve later stores. Reconstruct the surviving quantity ties and live
intervals before applying the scope's reference weights.

Use when real initialization has the required lifetime but adjacent call arguments
schedule incorrectly. Keep owning compiler/flags fixed; inspect both scheduling
passes before changing scope placement.

Under this MIPS profile, prologue save RTL enters after reload, before the
second scheduling pass. An entry scope can add save dependencies absent
from `.sched` and hold every save ahead of its first instruction. If saves
cluster, inspect the scope edges in `.sched2` and compare compiler assembly
before attributing the order to the assembler. A counter's save follows where its
definition dominates. A loop counter zeroed below the guard that precedes the loop
left its callee-saved `sw` at the wrong prologue slot at the original size (97 of
99), while moving that initializer above the guard restored the original slot and
matched 99 of 99.

After reload, a scope end can attach to a hard call-argument SET when self-copies
disappear, forcing a calculation ahead of that argument. Keep a promoted argument
separate from its derived offset. Offsets from different record families can use
distinct locals and share a saved register on exclusive arms. A single-definition
offset may then receive the scheduling boost before reload. Inspect the actual
boundary receivers, both schedules and the complete native body.

For a load after a store, capture its complete address before a scope around
that store when the original computes the index shift first. Combine can fold
the pointer definition into the later load while leaving the shift before
`LOOP_BEG`; a raw index capture can fold into the later calculation.
Inspect both note receivers and schedules, including neighboring stores.
Use only real later dereferences, preserve memory order, and reject added
address operations, copies, accesses or NOPs before native comparison.

For a scoped multiply, inspect its output after reload. Reload can insert `mflo`
before the loop end, which makes a following load depend on that copy in the
second schedule. The original multiply can precede a load while its result copy
follows it. Check both instructions before accepting the scope boundary.

For a special-register product, inspect preferred and alternate classes after
changing real arithmetic phases. Loop-depth weights can remove a general-register
alternate and make the narrow preferred class eligible for local allocation. If
reload spills that local allocation, it cannot retry it through global allocation
and may create a stack home. Trace output copies after producers separately from
input copies before consumers. Equal producer and consumer depths can restore an
alternate class, but following loop notes can still fence output copies. Check
classes, allocation, notes, frame and both schedules before native comparison.
A reload needed elsewhere in the same block can evict an LO allocation despite
disjoint lifetimes. A general-register alternate does not remove a multiply's
mandatory LO output.

Moving the last statement can make an implicit byte mask receive `LOOP_END` after
reload. A bound reload fenced after that mask can gain a load-delay `nop` even
with unchanged RTL operation counts. Where the same loop test remains valid,
capture its consumed result inside the existing operation scope. The end note
may then attach to the branch, freeing the reload to precede the mask. Verify
both receiver and dependency in `.sched2`, preserve conversions and effects,
and compare complete native output.

In GCC 2.7.2's first schedule, inspect note payloads before interpreting ready
priority. The scheduler removes `REG_DEAD(REG)` notes before adjustment and
reconstructs them after selection. Loop markers use `REG_DEAD(CONST_INT)` and
survive that removal. One or two markers halve priority and skip the birth boost.
Moving a scope boundary therefore changes both dependency edges and priority.
Trace the actual receiver and its surviving notes before predicting instruction
order.

Check block heads when tracing a scope across a guard. GCC 2.7.2 skips leading
labels and notes during scheduling. A scope end before the success label can
change reference weights without fencing that path's first instruction.

1. In GCC 2.7.2 `sched.c::sched_analyze_insn`, trace `LOOP_BEG`/`LOOP_END`
   handling. Loop notes can attach dependencies to the next instruction: pending
   uses/sets gain edges, `reg_pending_sets_all` marks every register set, and
   memory lists flush. An apparent output dependency between unrelated arguments
   may come from this boundary, not ABI or register overlap.
2. Reject artificial loop scopes around initializers, loads, stores and calls.
   The following historical observations describe why these hacks can match.

   Move the intact operation scope across a call only when value independence,
   address escapes and every path permit it. Preserve call, volatile and memory
   effects. Initialization needs a real later consumer. Empty scopes, dummy work,
   extra accesses and barrier substitutes remain forbidden.
   A scope may hold one real store rather than an initializer: its `LOOP_END` note
   flushes the pending memory lists, which keeps a following reload of an earlier-read
   cell after that store, with or without an intervening call. Without the scope the
   bare store lets the reload hoist above it or drop into the first load's delay slot;
   scope the store alone, since wrapping the following cell load instead, or both
   store and load, regressed. A readback of a cell the body has
   just stored is that store's mirror with the containment reversed. The original
   issues the readback ahead of a following load, and its pointee has to stay
   volatile, or CSE forwards the stored word and no load remains to order. Scope the
   readback statement alone, with the store and the value's use left outside; a scope
   that also held the store grew the body four bytes over the original.
   The scope also fences first CSE: when two adjacent stores carry the same computed
   right-hand side and the original emits the computation at both, wrap one store
   alone so the pass keeps them separate (unscoped the merged value measured 300 of
   307 at four bytes under, and `volatile` over the stores left a delay-slot `nop`
   at 301 of 307).
   A load group with no store of its
   own takes the same scope for the mirror residual: when the build is one
   instruction short and the first difference is a filled load delay slot,
   single-definition live loads are being raised by the
   [guard-scheduling](#guard-scheduling-and-value-reuse) boost and sunk past a later
   store. Wrap the real loads in the scope; its `LOOP_END` stays between them and
   that store and holds them ahead of it. Containment is exact, because `LOOP_BEG`
   is a boundary as well: a load the original issues before the prologue save group
   stays outside, with only the group that must clear the later store inside.
   Wrapping that first load with the rest moved the saves ahead of it with `nop` in
   its delay slot and one differing hunk at offset 0, the unscoped body fell five
   instructions further, and the split matched.
   A callee-saved spill is the same boundary: when the body is one instruction
   short and the first difference is the prologue's `sw $ra`, which the build
   emits after the entry stores instead of at the frame adjustment, wrap the
   first real operation - a cell read into its pointer local - in the scope.
   Its `LOOP_BEG` boundary then keeps the spill ahead of that read and of the
   stores that follow it.
   The same note pins a constant rather than a reload: when block order and size
   already match and one branch delay slot holds `nop` where the original loads a
   literal, wrap that literal's real initialization in the scope. Its `LOOP_END`
   then stays ahead of the following cursor reload, so the first scheduling pass
   cannot move the constant above that load and the delay-slot pass fills the
   empty slot with it. A volatile view over the same cursors recovered the block
   order and still left that slot `nop`, and a baseline `.sched2` kept both
   constants in the body while only the delay-slot pass hoisted one, so name the
   pass from its dump. A synthetic `LOOP_END` can also pin an index reset
   below a call. Keep the reset plain; that scheduling trick is prohibited.
   The boundary closes at the scope's own `LOOP_END`, so it must sit past the
   value's last consumer and not only past its definition. A computed value the
   original keeps after two calls that later read it stays hoisted when the scope
   wraps that computation alone, the following stores alone, or the following
   calls alone: those three, and the computation with one store, each measured the
   same one-instruction deficit at the original size, while one scope around the
   whole dependent group - the computation, its stores and the calls between them -
   matched. Name the pass first: `bin/cc -da` showing the hoist already in `.sched`
   while `.loop`, `.cse` and `.combine` still hold the value after those calls
   names the pre-reload scheduler, so neither statement order nor a narrower scope
   is the lever.
   The boundary pins the opposite order too: when the one remaining hunk shows a
   later statement's zeroing (`move r,zero`) ahead of two narrowed conversions
   whose results a following block consumes, one scope around those two
   conversions alone clears it, with the zeroing and its conditional left outside.
   That hunk is the scope rung rather than a lifetime question: on a retained
   representation-level partial whose only difference was that hunk, variants that
   reused a consumed local for the flag measured below the partial, and the scope
   matched.
   If a computation-only scope fixes store order but exchanges locals, retain
   the outer update scope and group the real computations inside it. The inner
   `LOOP_END` can order arithmetic before the first store while the outer one
   keeps stores before the following narrowed comparison during scheduling.
   Verify both receiving instructions, local quantities and final delay slots.
   The later delay-slot pass can move a store past the scheduling boundary.
3. Compare plain initialization, PRE placement and proposed placement through
   `$bof3-harness lift sweep`. Plain form may rematerialize a constant or drop saved registers;
   another placement may retain allocation while freeing argument order. Bind
   `.sched`/`.sched2` to source hashes and verify the dependency change.
4. Check the whole function, frame and readonly bytes with the live gate and
   independent semantic review; freeze during review. Scope necessity or one
   corrected pair alone proves neither admissibility nor exactness. Keep the
   mechanism profile-specific, not proof of original source spelling.

### Explicit cursors and signed bounds

Use when loop accesses match but induction setup, entry guard or bound compare
differs. Diagnose before changing statement order; keep compiler/flags fixed.

1. Bind RTL to source hashes. In GCC 2.7.2, trace `loop.c` strength reduction
   and invariant insertion, then `.sched`/`.sched2`. An index loop can acquire
   pointer setup after another initializer; scheduling may preserve that order.
   When setup instructions fill earlier guard slots out of order, keep the real
   counter, table base and coordinate initializers in their required order in
   the `for` initializer. Moving the counter reset before the guards can retain
   an extra loop-entry test; changing to `do` can alter allocation weights.
   Trace the resulting loop notes and delay-slot output before measuring.
   Keep every dump out of the repository: `cc1 -da`/`-dR` writes `<basename>.*`
   into the compiler's working directory. `-dumpbase` takes a bare base name, so a
   `/tmp/...` path there does not move the files: run the compile from `/tmp`, or
   move the dumps immediately. Four lanes have leaked dumps to the repo root this way.
2. Test an explicit cursor and endpoint. Use `do` only when original control
   flow and the complete input domain prove at least one iteration. Prove
   start, stride, count, final cursor and parallel indices, including exit and
   `continue` paths. Preserve conditional loads, byte truncation and aliases.
   When a byte scan uses a bound counter and an advancing pointer, retain both:
   put the counter increment in the `for` update and the pointer increment at
   the body's end when that matches the original branch-delay slots. When that
   scan's exit is one bound-first short-circuit condition carrying a postincremented
   byte test, write it in the `while` head with the source saved in a local. That form
   closed a scan-exit branch residual at the original count, while an independent
   postincrement cursor with a guarded `break` split the exit, measured lower and
   grew the body. In a strided-record loop where an optional call sits between two
   field loads, keep the pointer un-incremented across the call and advance it after
   the guard before the second load: the early increment emits its own `addiu`, while
   the late advance folds into the second access's displacement. An increment before
   the first guard or at the first load stayed short at the larger size. This closed a
   retained partial only on the stronger rung.
3. If the cursor form loses an original address copy, trace CSE and allocation.
   After deriving accumulator pointers, test reusing the consumed address scalar
   for a real kind value. Preserve every reload; add no dummy use or alias view.
4. Match compare semantics, not just loop length. Pointer `<` may emit `sltu`
   where original cursors use `slt`; `!=` may remove the compare. Test signed
   address casts only after proving target pointer width/conversion, ordered
   endpoints within one signed region, reachable stride progression and no
   wraparound. Re-prove these bounds for relocated copies; never cast solely
   to select an opcode. A wrap test belongs to the compare, not the declaration:
   when the original decrements a counter and branches on a signed below-zero
   result, write `(s16)field < 0` and leave a shared unsigned declaration alone,
   because an unsigned compare never reaches the wrap arm and a signed
   re-declaration re-types every sibling handler. A latch that zero-extends the
   counter with `andi` before an unsigned `sltiu` bound is the same placement. The
   compare reads the counter's low byte, so keep the counter wide and write
   `((u8)i < 10)` at the test. Declare that wide value unsigned: a `u8` local or a
   named masked local folds the `andi` away, and a signed wide local emits `slti`
   for the bound where the original has `sltiu`, one instruction off. A `u8`
   induction variable also emitted `andi` and `sltiu` in an exact free-record scan.
   The mask/compare pair alone does not prove a wide counter; check every use. A bound sampled from a cell is the same split from the
   other side: read the byte cell
   into a word local so the entry zero test compares the word, and take the byte
   copy inside the guard for the latch, because one narrow local narrows the entry
   test too and one word local makes the latch widen the cell. Both single-width
   spellings measured short on a body of the original size; the pair matched.
5. Confirm predicted setup, entry test and compare through `$bof3-harness lift sweep`, then
   full function/readonly-byte gate and independent review. Freeze during review.
   Correct setup alone proves neither semantics nor exactness; this lever does
   not establish original C or universal compiler behavior.

Spell the cursor as one source pointer and let the compiler derive an interior
anchor. A second pointer declared at the record's interior offset added a third
address anchor, an extra literal materialisation and sixteen bytes, while the exact
body keeps the base pointer for the head accesses and reaches the tail group through
the anchor the compiler derives, whose stores then read as negative displacements.
The increment list is order-bearing in the same way: of two updates, the one that
advances the anchor comes first, and the reversed list lost one instruction at the
advance block with size unchanged. Moving the anchor increment from the `for` clause into the loop body after the
exit test matched 32 of 32 instructions where the paired clause had matched 31 of
32, at unchanged size. The loss can land at the loop head instead, with
the reversed step rotated in there and dropped after the last store, and moving the
same two steps to trailing `while` statements reproduces it: the order is the lever
and the loop spelling is not. Separate statements are not order-safe either: at the
original size a loop-body pair of independent updates left the counter's `addiu` in a
later slot and a zeroed call argument's `move` hoisted ahead of it across every
statement-shape variant that reached the original size, while one comma expression in
the original order (`phase += 0x80, i++;`) measured byte-exact. A walk over one
pointer whose last store group also feeds a call keeps that group on the cursor:
hold the pre-step address in a second local for the call, step once more and write
the group through `[0]`. Spelled as a
constant-offset element of the earlier pointer (`p[4]`) the group collapsed to a
fresh fixed base (`lui $at` plus a store off it) where the original stores off the
live cursor, and that store was the first difference, two instructions short at the
original size.

An entry zero-count test and the loop after it can share one scaled offset only as two
values: form the product into its own word for the test (`n = group * 5;` then
`if (table[n] == 0)`), and open the loop's offset variable from it below the branch.
One offset variable serving both measured 125 of 146 instructions, and the original
defines its offset after that test.

## Delay slots and entry copies

- Converted argument value: a value the original builds inside one argument's own
  chain stays in that expression. A heading converted at a single argument site,
  hoisted into its own local, was scheduled ahead of the later argument loads and
  measured 172 of 174 with the first difference at that reorder, while
  `(u16)(angle + 0x400)` written at the argument matched; the same heading read by
  two calls keeps its local, so the form is per value, not per expression class.
- Loop-counter update scheduled above the loop bottom: an `i++` written before the
  loop's last call is hoisted into that call's argument setup, so the first
  difference is a `nop` where the original has the increment and the body is eight
  bytes short at the original count. Write the increment after the call, which puts
  it back at the loop bottom beside the exit test. Three representation rungs on the
  same body left that site standing, so read it as statement position before
  another rewrite.
- Store group across an intervening call: the callee is a scheduling anchor, not an
  ordering fence, so a group written before it lands above it. Three independent
  halfword clears written ahead of the call that computes a neighbouring field were
  scheduled above that call, six instructions short at the payload's own size; moving
  the surrounding setup instead measured ten short, and the same group written after
  the call matched. Read the side off this span's own emission, because a sibling seed
  may hold that group on the other side of the same call. A fixed-address base
  local across a call is placed the same way: written above the call it landed
  ahead of the call's argument setup, leaving the body one instruction short at
  the original size. Moving the direct address assignment below the call matched,
  while reusing the earlier base local inside the loop regressed at a smaller body
  and introducing an explicit pointer local for the call argument regressed at a
  larger body. This closed a retained partial only on the stronger rung.
- Store in a call's own delay slot: a store the original emits as that `jal` word's
  slot instruction is the statement written directly before the call. Left at its
  program-order place inside the neighbouring store group it hands the slot to the
  call's argument constant instead, and the first difference lands there at the
  original byte size. If a pointer reload separates the value computation from the
  call, hold that value in a local and store it after the reload. In one 212-byte
  body this preserved the original call-delay store; inline forms produced both
  larger and smaller bodies. Its mirror is
  the store the original keeps ahead of that same group, the volatile-pointee case
  under [representation and volatility](#representation-and-volatility); the two sit
  on opposite sides of the group's statement order.
- Store in a pointer reload's load-delay slot: stage the stored field in a local, put
  an independent intervening store ahead of the pointer capture, and write the staged
  value after the capture. The pointer reload then lands ahead of the store, which
  fills its load-delay slot; capturing the pointer earlier moves the reload and leaves
  the store out of the slot. Compose it with the nonnegative-first magnitude branch,
  because the capture change alone measured worse and the composed pair closed a
  retained partial only on the stronger rung.
- Same-size branch/`jal`/`j` difference: identify exact instruction, live inputs/
  outputs, value use after transfer. Try branch inversion, early return, independent
  statement order, one local or pointer hoist. When the pair is two neighbouring
  stores with no call between them, the local has to hold the updated value: computing
  the byte update into a local and storing it from there matched, while a copy of the
  old byte taken only for the test left the pair swapped. Where a store of that
  updated cell follows its neighbour, the update's own add belongs above the
  intervening store and only its write below: computing the add after that store
  measured 173 of 179 and the same pair written in the reverse order measured 172,
  while the add above the store with its write deferred matched, so a count deficit
  sited at that store is this position, not another width or cast rung.
- Original `move tN,aN`/`move vN,aN`: prove lifetime across call/branch or overlapping
  temporary, then local copy at that lifetime with bounded declaration/first-use order.
  A `move` that copies a freshly loaded base into a saved register after a store group
  marks a second local's live-range start: one local serving both the store group and
  the loop base keeps that saved register live from the first store on and drops the
  copy, so load the loop base into its own local after the group. Tell the two cases
  apart at the original's own second build: where the loop base repeats a
  `lui`/`addiu` pair, the loop needs `&cell` in its own local; where the loop only
  `move`s the store's register, assign the loop base from the store's pointer local
  instead, because a second `&cell` there builds the address twice and measured four
  instructions short at the original's byte size with that store's `lui` gone. The same copy
  lands on an argument register: with one pointer local spanning an earlier store group
  and the stores that feed a later call's argument, the build emitted `move $a0,$a1`
  and four extra bytes, and giving that second region its own local removed both.
- Entry-block save pair inverted (`sw s0` ahead of `sw ra`) with the first difference
  in those prologue words: that order is post-reload scheduling of the entry block, not
  prologue emission, because GCC 2.7.2 `save_restore_insns` emits saves high-to-low
  through `emit_insn`. Move the statements the first test competes with: one measured
  73/76 body also put a zeroing `move` in the dispatch branch's delay slot instead of
  the pre-test one, and reading the cell into a local and zeroing the flag before that
  test moved both at unchanged size and matched, while the flag's
  declaration-initializer form alone measured neutral.
  If only `ra` and `s8` saves swap and the first call saves `a1` in its delay
  slot, check whether the callee overwrites `a1` before use. Correct a proven
  extra argument in both prototype and call.
- Frame mismatch: solve prototype/width/call/aggregate/address-taking first.
- Relocation/load order: owner, symbol form, offset, pointer-cell volatility and
  cache/reload evidence first.

Preinitialization that fills one slot but damages downstream allocation is rejected.
Sole commutative `$at` operand-order residual may survive representation and
compiler-informed clean-C work. Assembler need not canonicalize operand encoding.
Preserve the unresolved result; opt-in work remains untried, not exhausted.

## Representation and volatility

Volatile store cannot move into jump delay slot. A delay-slot mismatch does not justify accessing a volatile object through an
unqualified pointer. Preserve its qualifier and report a partial if no lawful
form matches. A volatile pointee also forces the post-store test to reload, so a field
the original re-tests from the register it just stored - a saturation arm testing the
sum it wrote - needs the plain view. Without a store to separate them the mirror holds:
a byte the original re-reads for its own decrement after a test already loaded it takes
a volatile pointee on the pointer that reaches it, while that record's word fields stay
plain through typed views whose cast drops the qualifier, so the scheduler still
interleaves them. A lone field store the original keeps ahead of its neighbouring store
group is the mirror of that plain view: qualify that store through the field's own
address. Take it only once the group's own store order and a second alias for the group
each leave the first difference on that store; the qualified store then matched where
every regrouping held the displacement, and the byte-offset spelling matches
identically, so try one spelling rather than a sweep. A call answer narrowed to the
store's width is not that lever: its `andi` takes the call's delay slot. On the shared
scratchpad cell this pointee qualifier sits
beside the `u8* volatile` spelling below, which still governs reloads of the cell
itself. Narrow
volatile pointee may cause `lbu` plus manual sign extension versus original `lb`.
Remove unjustified qualifier only with semantic evidence; reviewed plain view may
restore shape. Volatile pointer cell forces reload without qualifying pointee; use
API reference. Never add volatility as
arbitrary scheduler control. A volatile scalar extern read at several uses also needs
its address in a local: each direct read of the named cell materialises `lui` with a
folded `lbu`, where the original builds the base once with `addiu` and reloads at
`0(base)`, so write `volatile u8 *p = &cell;` and read `p[0]` at each use. One selector
byte feeding three scaled index computations measured all three spellings: the plain
cell folded the reads into one address, the bare volatile cell rebuilt the address per
read, and the local pointer matched. Take that local's pointee qualifier from the
original's own accesses: `volatile` where it re-reads the cell at each use, plain
where it re-materialises the address per site and takes the byte once, because a
volatile pointee then reloads where the original does not. Spell the plain one
`u8 *const p = (u8 *)&CELL;` over every access of that region and leave the header's
declaration alone: volatile pointee forms and a view covering only part of the region
each measured short of the original count, while the plain view matched at the
original size, and a site the original does re-read after a call keeps the named
volatile cell. Place that local at the original's own base
materialisation: where the reads straddle a call and the base is built once after it,
declare `u8 *p = &cell;` after that call and leave the earlier read on the symbol. A
direct-read seed measured eight bytes short with `first=` on the prologue's `sw ra`
slot, one local spanning every use seven instructions and four bytes short, and a
`volatile` cell on the same reads 32 of 65 instructions at 24 bytes over; the split
matched and the local's own slot restored the frame. The same address local covers a
plain scalar extern the body reads and writes once (`u8 *p = &cell; *p = *p + 1;`, or a
halfword countdown `if (--*p != 0u)`): the direct spelling folds the base into `lbu`/`sb`,
while the original builds it once with `lui`/`addiu` and touches `0(base)` at both ends.
Bind it where that build sits, which can be ahead of a store to another extern, so the
cell's load lands above that store. The shared scratchpad work cell is
the one place this is already decided: five byte-exact sources declare it `u8* volatile`,
so when the original
keeps consecutive handoff stores that no call separates, declare that cell volatile rather
than inventing a barrier. Cite the siblings when you do, and leave any other cell alone.
Reading or writing that cell from another target still owes this target its own
`@source`-tagged extern and map row: the no-copy rule bans borrowing a binding, not
re-declaring a cell this target's own bytes show. Another pointer cell earns that qualifier
from its own bytes: where the original writes the cell and then re-reads it before the next
call, `extern u8 *volatile cell;` is the spelling, because without it the compiler forwards
the stored pointer into the following field read and the reload is gone - 99 of 111
instructions at 16 bytes under, 111 of 111 once the cell carried the qualifier.
Original-proven ordering remains explicit evidence. Where a store through the loaded
pointer already separates the reads, the plain spelling measured identical bytes on that
same cell, so the qualifier is not what carries the reload there: a store through the
pointer that cell just supplied may alias the cell, so every access on the plain named
cell re-reads it and the per-access reload comes out unflagged. That alias covers any
pointer cell, not only the scratchpad one: exact bodies reload an in-image cell before
each byte store of a clear run, with every access on the plain named cell and no
pointer local. That alias needs a store through the pointer the cell supplied. Count
the cell's own loads before choosing that form: where the original loads it once and
holds that pointer across the calls that follow, one local assigned at that load
serves every access, and that body matched with the cell never re-read; where the
original loads it again before each later access, spell every access through the
named cell and keep no local. Once a local holds that reloaded pointer, reach the
later fields through it as well: one join store respelled through the named cell
measured 82 instructions and 328 bytes against the original 81 and 324, with the
first difference at that arm. One body can hold both counts: the group the original
loads the cell once for keeps the local, the stores it reloads before each take the
named cell, and the group after that reload starts from a fresh assignment of the
cell to the local, because one spelling for the whole body adds or drops a load at
each boundary. Where
the original loads one fixed-address pointer cell again before each of several copied
fields and only stores through another pointer separate those loads, the plain cell
keeps one loaded value and the body comes out short: one local per read does not
restore the loads, and `u8* volatile` on the cell does. Pick a sibling's cell spelling
by its handoff pattern - consecutive stores that no call separates take the volatile
cell, a reload per store group takes the plain one - and leave a cell that already has
exact siblings on both counts alone.
Two qualifiers can be open at once, and each sits on its own object with its own first
difference. A volatile store cursor pins each store group's loads after the preceding
store but leaves a cell the original re-reads CSE'd, so that build's first difference
stays on the cell load; volatile cells restore those reads and the loads then hoist
across the groups. Measured on one body, cursor-only and cells-only each landed well
under the original's instruction count, and the pair reached its byte count with only
a store order left: read a first difference at a cell load in a body whose cursor is
already volatile as the cells still being plain, not as an ordering failure.
The qualifier is not neutral once the reloads are already forced by an intervening
store or call: the plain cell also leaves a re-arm constant free to fill the delay
slot of the test that follows it, while the volatile spelling keeps that slot `nop`,
so a body one instruction short at a filled branch delay slot on a re-armed cell is
this declaration, not a scheduling rung. If the original reads a shared work pointer
before a setup store, capture it first. When either volatile qualifier alone
fails to preserve that order, test both the pointer cell and the setup store.
Keep later reads plain unless the original requires otherwise.

Signedness belongs to the use site, not the cell: read it off that site's load. One
byte cell can need `*(s8*)&cell` where the original emits `lb` in a branch test and an
unsigned read where another function emits `lbu` on the same address, so a shared
header's `u8` scalar fixes the address without proving the signedness. Declare the
signed view locally at the use that shows `lb`. Width is per target use in the same
way: an address sibling targets declare and access as a `u16` takes a `u32` extern in
the target whose own original compares the whole word, because the declaration picks
the load that compare reads.

Unaligned fields/padding/SDK stack types follow type-application reference. For
pooled member addresses, compare direct access through the existing member with
an initialized pointer local serving one operation. Direct member access can retain
folded offsets where a reused pointer materializes the cell address. If direct
stores to two coordinates leave a `nop` after a pointer reload, try one typed
pointer assigned to each member in turn. Preserve the original load order.
An array of rows
is that same comparison at a wider scale: a per-column `u8*` row-pointer local kept
the narrowed column in a caller-saved register across the row's draw call and cost two
instructions and eight bytes, while declaring the table with its own rank and indexing
`[col][row]` matched, and re-narrowing the column into an `s16` local lost nineteen
instructions. Let the declaration carry the rank. The ranked declaration alone is not
the whole lever when a local row base replaces the index: a typed row pointer
`u8 (*row)[N]` built from the selector hoisted the base and measured 148 of 172
instructions at twelve bytes over the original, the same count and size as a
byte-typed row base, while the direct two-index subscript kept the selector in the
loop and matched 169 of 169. Index the ranked table directly; a second table reached
three indices deep keeps all three ranks in its own declaration. Compare plain and
single-execution scopes; loop notes can change CSE/combine as well as scheduling.
Preserve cell/pointee types, qualifiers, evaluation count, aliases and reloads after
stores. Do not replace the owning aggregate, add cell aliases or qualify accesses
solely for matching. Check the whole function and frame, not the first fixed load.

Match local views to existing storage and consumers. A mutable source view over a
mutable byte table can change read-after-write code generation without adding
volatility. `const` does not imply non-aliasing. A `const volatile` view is a
separate declaration from a mutable `volatile` one: when a partial's view already
re-reads its live fields and a tail of load and store order differences survives,
dropping `const` from both the declaration and the cast leaves every access and store
unchanged and closed that residual at the original size, while qualifier probes on
the individual reads measured neutral. A plain cell takes the same drop without any
volatility: where a byte cell's address is rebuilt at each use instead of staying in a
saved register and one constant rides into the prologue, a `const`-qualified byte cell
measured 164 of 178 instructions at 700 of 712 bytes in two spellings of that read,
while the unqualified array read at its first element matched at 178 of 178 and the
original size, so the declaration's qualifier is the lever there and the reads keep
their own spelling. A pointer-cell reload after a store may
correct an earlier reconstruction rather than preserve PRE under every alias.
Prove original accesses and final linked bytes; make no universal alias guarantee.

Use established halfword/aggregate views when field widths and consumers support
them. Preserve public constness and ABI unless caller/callee evidence supports a
change. Bitfields require target layout and codegen proof, not guessed packing.
Regroup unsigned address sums through a row/base temporary when original addition
order differs; prove value equivalence and preserve all memory events. Declare that
temporary at the narrower unsigned width when two uses narrow it in opposite
directions. A `u16` row that feeds one unsigned and one signed cast keeps the sum
un-narrowed until each use and matched; the inline spelling stayed a couple of
instructions short, an `s16` temporary that narrows at the assignment measured one
instruction worse again, and an `s32` temporary lost the addition chain.

Pin a reload where the original reads it with a typed value local. Reading a cell
straight into the store keeps the load next to that store, while assigning it to a
`u8` local at an earlier statement pins the load at that statement and leaves the
store later, which is the shape a record-arming block shows. That earlier position is
also what lets the store fill a following branch or return delay slot; loading at the
store instead puts the load and its delay `nop` next to it and leaves the slot empty.
A pointer local instead defers the dereference, so choose the local's type by which
side of the load the original fixes. The same pin works for a scalar read from another
symbol. When the original loads one shared halfword ahead of an unrelated store and
consumes it after a pointer-cell reload, bind it to a `u16` local at that earlier
statement. Spelling that consuming store inline measured eight bytes longer with the
first difference in the entry block, because the compiler then reloads the pointer
cell again for the later stores. Two independent loads keep that order too: a build
four bytes over size whose first difference is the record load ahead of the
pointer-cell reload is a statement-order residual, and issuing the reload first
recovered the size. A local for the record base measured the same bytes either way,
while the pinning value local stayed load-bearing: inlining it back cost two
instructions at the original size. Keep that pin at its own statement: moving the
same value's read above the neighbouring store group measured 56 of 76, so the
intervening store fixes that one read's place and leaves its neighbours at theirs.

Keep a narrow parameter narrow. Copying an `s16` argument into an `s32` local moves
the sign extension to the entry block, where the original converts at each use site.
Read the parameter directly and cast at the use instead. The formal's own width
decides this: a wide parameter cast to `s16` at each use is a different shape that
moved the entry block, frame and size, so declare the narrow formal and leave the
body's uses alone. When no statement extends the value, both widths emit the same
body instructions and differ only in where the entry copy of that argument lands:
the wide formal copied it two slots early and measured 114 of 116 at the original
size with its first difference at +0x14, while the narrow formal placed the copy
after the entry's own literal words. Read a prologue-only deficit at unchanged size
as that signature, and take the width from a sibling that hands the identical pair to
the same callee. A seed's formals are a hypothesis, since the ABI encodes no width:
the surplus reads the same way, where a current-side extra word in that entry block at
the original size (`first=+0x0004 [o-/c1]`) is that seed's narrow formal, whose entry
conversion the original never issues, so declare it full width and let the halfword
stores truncate - which closed a body that eleven alias, order, cast, mask and
statement variants held at 92 of 96 or below. Several arguments share that block, and
one mismatched width permutes the whole group. With two narrow formals and one wide
formal whose every use masked it, the copies came out in a different order at the
original size, and shapes that left the body alone kept that order. Declaring the
remaining formal narrow, with the matching prototype, restored it. Read a permuted
copy group as the widths of its arguments, not as their statement order. Count the
narrowings of one incoming register: where the original narrows it at the prologue and
again at later call sites, the narrowed value did not survive the wide path between
them, so keep the wide formal and let those calls convert again while the
entry-narrowed pair stays in locals for the calls it dominates. The mirror case is a
cast used twice: `(s8)value` in both the call and the comparison lets one conversion
serve both, while reassigning `value = (s8)value;` between them duplicates it.

Where the mask sits, not the parameter's name, decides that width. An original that
masks a byte argument once at entry (`andi $a0,$a0,0xff`) and leaves it alone after
has the wide formal with the mask written into the body: the `u8` formal made GCC mask
per use and left the body 68 bytes over at 39 of 60 instructions, while `s32`
parameters with in-place `& 0xFF` matched on the next gate. That in-place form belongs
to an argument whose mask is also its last use: with the raw word still live across a
call, the mask rewrites the argument's home register and every address built after it
lands a register lower, so give each extract its own local after the call
(`id = arg & 0xFF;`), which writes the incoming register and leaves the saved copies
holding the raw words; one measured body differed in its masks and in both addresses
built after them under the in-place form and matched on the next sweep with the locals.
The mirror is the call
site. A truncation this build emits in a `jal` delay slot that the original lacks
means the prototype the body declares for that callee is narrower than the original's,
so widen the declared parameter and re-gate. That declaration belongs to the caller,
because the conversion is the caller's: two exact callers of one helper declared it
`u8` and `s32` and each matched its own call-site bytes, so unifying them into one
declaration owes both call sites a fresh gate.

The formal's width decides the exit the same way. When the original's tail
sign-extends the return value with `sll`/`sra` of `$v0`, that conversion comes from a
narrow declared return type: an `s32` local returned as `return (s16)local;` folds the
cast away and leaves `j $31` plus `move $2,$4`, four bytes short, and widening the
return type to `s32` reproduces the same loss. Declare the narrow return and return
the narrow local plainly. The call site decides that declaration from the other side:
a mask the build adds to the answer at its assignment, where the original carries the
whole answer, means the declared return is narrower than that callee's real one, so
declare the width the site shows - a bare `addu` of the answer into the result
register is a 32-bit return - and leave the body's own exit to narrow what it returns.
A body whose returns are all literals has no exit conversion to reproduce, so its
declared width measures nothing: the same two-return body declared `s32`, `s8` and
`u32` kept one shortfall and one first difference, and the arm and constant shape was
the lever. Read the exit before spending a gate on the width.

Mirror the width rule at the assignment: when a narrow callee return feeds a narrow
cell, keep the accumulator local at the cell's width. A clamp result stored into
several byte fields takes those fields' width too, not the `s16` it was computed from:
the wide local measured two instructions and eight bytes over with the first difference
inside the second clamp group, and the `u8` local left one `andi 0xff` per group.
A wider local converts the return where it is assigned and costs an `sll`/`sra` pair
the original does not have,
while the narrow local leaves the truncation to the store. A callee return used as a
scaled index is the exception, because nothing stores it at the narrow width: the `u8`
local defers the truncation there, so the entry block copies the return register and
every scaled site masks again (sixteen bytes over, first difference the copy where the
original masks once), while the same local declared wide and truncated at that one
assignment (`u32 n; n = (u8)claim(slot);`, then scale `n` at each site) masks once and
every site reuses that masked register. The accumulator's width
also picks the load: scaling a signed byte element by a wider value through an `s8`
local made GCC load it `lbu` and widen with `sll`/`sra` before the multiply, which
overshot that body by eight bytes, while a word-wide `s32` local restored the
original's single `lb` at the original size. Read an `lbu`-plus-widen pair as that
accumulator width rather than the cell's signedness, and set the width by where the
original converts: truncation at the store takes the cell's width, widening at the
multiply takes the wider local. A loop-carried accumulator takes the narrow width too,
with the pack written as one truncating assignment (`packed = (u16)((packed << 5) |
component);`) so the copy back into it stays a real `move`. A wide accumulator emits
the same body but lets the CSE pass after loop optimisation substitute the product
word for its later uses, which rotates the temporary pool at equal size; read that
rotation as this width rather than an allocation residual, and keep the width on the
accumulator, since a second narrow product local measured worse.

A value stored into a byte field takes the field's width for a second reason. When
two such stores take one computed base plus different offsets, halfword locals keep
the second value as an increment of the first, because the store keeps only the low
byte, while word locals let GCC fold both offsets into one base offset and drop that
add. Two `s16` locals measured 119 of 119 instructions, and the same body with `s32`
locals measured 114.

Declare the sum, not its addends. A local holding a published byte plus a signed byte
delta, later passed as a halfword argument and compared, takes `s16` with no cast at
the use. `s32` sums cast at each use built the frame eight bytes short with the entry
pair of callee-saved saves missing, and measured 100 of 138 instructions;
`s16` delta temporaries feeding those `s32` sums, and `u8`, `s8` and shift-pair
spellings of the same loads, stayed at that count.

A narrow value built from a difference wants that split one step further: assign the
base constant, subtract in place, then truncate with a self-assignment
(`w = 0x40; w -= limit; w = (u8)w;`). The one-expression `(u8)(0x40 - limit)` and the
`& 0xFF` respelling both let GCC fold the constant and the mask and stayed two
instructions short at the original size, and an arm-local narrow temporary copied
into the wide local measured the same. A store to another cell written ahead of that
staircase closed the remaining pair, while swapping declarations did not move it.

One argument word that carries a signed cell in its high half and a fraction in its
low half wants that split as well: read the cell out into a narrow local and mask off
the fraction in its own statement, both ahead of the dependent index and the repack.
Respelling that single expression - a cast at each use, a shift-pair cast, narrower
step locals, a by-value struct parameter - stayed short of the original's size or
kept the wrong order, and the split matched at its order and size. A later arm that
tests the same word's low half again needs that word in a second local bound before
the split: one narrow half then claims the word's own register (the original narrows
one half in place and the other into a fresh register), so a single local that is
both split and tested later has no register left for the test.

### Halfword read-modify-write

Use when a scratch halfword is decremented or advanced and then compared, or when
adjacent fields of one record are updated in a row.

1. Address the field through a plain `s16*` and keep the arithmetic in place:
   `*half = (s16)(*half + delta);` then compare `*half`. The add stays on the
   zero-extended load, the store truncates, and the sign extension happens after
   the store. That reproduces the usual `lhu`, `addiu`, `sh`, `sll`/`sra`, `slti`
   sequence. For a fixed-address extern halfword, test
   `p = &CELL; value = *p; ...; *p = value;` when the first mismatch is an extra
   base-building `addiu` before a zero-displacement access. This address form
   improved 9/15 instructions and 64 bytes to 15/15 and the original 60 bytes in
   a read/store pair separated by another store. Keep the value and statement
   order fixed while testing the address form.
2. When the cell is volatile and the original does not reload it, keep the
   decremented value in an `s32` local and cast at both uses:
   `value = *(volatile u16*)(p + n) - delta; *(volatile s16*)(p + n) = (s16)value;`
   then `if ((s16)value < limit)`. The store then precedes the sign extension.
   Widening without the comparison cast, or storing the uncast value, moves the
   extension ahead of the store. An `s16` local is still wrong: GCC copies it with
   `move` and emits a register `slt` instead of `slti`. A plain cell whose stored
   value is tested rather than reloaded takes that same store-then-extend order, and
   its local may sit at the cell's own width:
   `u16 half = *p - delta; *p = half; if ((s16)half < limit)` is what an exact
   handler of that condition wrote, so the volatile qualifier and the wider local
   belong to a cell the body re-reads. An inherited partial that retained
   `volatile` on an ordinary-RAM halfword read-modify-write measured a smaller
   instruction count at a larger frame than the original. An `sh` in the call's
   delay slot, no cell re-read, no async access and no competing declaration show
   the qualifier is unjustified; plain `u16` through one local pointer cleared it
   on the stronger rung.
3. When the original stalls on its first load, or keeps two cursor registers,
   read the cell again into a second pointer variable placed after the first
   store. See [scratch cursor group variables](#scratch-cursor-group-variables).
4. Update adjacent fields with one in-place read-modify-write each, in the
   original store order. Binding every loaded value to a local first measured a
   partial whose first divergence was the first add, because the separate locals
   let GCC hoist all the loads above the whole add chain; the all-in-place form
   matched on the next probe. Once every update is in place, the remaining store
   positions are free: interleaving the countdown store between two updates also
   matched, but that freedom sits between adjacent in-place updates. Where the
   block instead copies a descriptor, advances a field, decrements a counter and
   then decrements-and-tests another, the plain decrement keeps the place the
   original's store sequence gives it, ahead of that test: moving it after the
   test dropped nine instructions at the original size with the first difference
   inside the block, and moving the test earlier cost more.
   Locals win instead when the original groups its own loads above its adds:
   bind both new values and order the two stores so the one the slot carries is
   written last before the test, because a store sitting immediately before a
   test is that slot's own candidate. Both splits are measured: a slot holding
   the tested field's own store writes the other field first, while a slot
   holding the other field's store writes the tested field first and leaves the
   test on its local. Where the original's adds sit tells which side applies.
5. Confirm with live asm-diff and the whole-function gate before retaining.

A tick statement whose value nothing reads takes none of those forms: write the
compound form (`(*p)--`, `++*p`), because the update then fills the branch delay
slot ahead of the next call's argument setup, while `*p = *p - 1`, `*p -= 1` and a
`u16` value local each measured one instruction short at unchanged size.

Byte cells take a `u8` accumulator instead:
`countdown = (u8)(p[n] - 1); p[n] = countdown; if (countdown == 0)` is the form
whose `sb` is followed by `andi 0xff` and `bnez` on that stored register, with no
second load of the cell. The exact countdown handlers across these overlays keep
that shape, so the truncation, not a reload, supplies the compared value. Where
that mask sits picks the form: a byte update whose mask shapes the stored value
stays in place (`p[n] = (p[n] - 1) & 0x1F;` emits `lbu`, `addiu -1`, `andi 0x1F`,
`sb` on one loaded base), while the `sb` an `andi 0xff` follows is this
accumulator, because only the test consumes that mask. The local
itself is not load-bearing: `if (--p[n] == 0)` emits the same `lbu`, `addiu -1`,
`sb`, `andi 0xff` and `bnez` on the stored register. Both spellings reached exact
on that class, so take the one the sibling shows and spend no probe on the other -
unless the same loaded pointer also carries a word update: there the named
accumulator measured a partial at unchanged size with the pointer and that word
holding each other's registers from the first instruction, while the in-place
decrement matched, and rebinding the word's statements, deriving a word view or
swapping the cell spelling all measured that same partial, so remove the
accumulator instead. A volatile pointee is the other exception and keeps the
accumulator: a test written on the cell expression (`if (--*p != 0)`) cannot read
the stored register through the qualifier, so it lands one instruction and four
bytes over, while `v = *p - 1; *p = v;` matched and left the test on the local. Where that accumulator held the cell advanced by the word
beside it, the store takes the sum: a narrow local filled from the cell and
advanced with `+=` measured 15 of 24 with the first difference at the entry `lui`,
while storing `cell + word` and holding that sum in its own narrow local each
matched, and typed views of the pointer, a wider counter, declaration order and
the test's spelling all repeated that partial. The next group's base read can also affect a compound update. One body merged its
base materialization with the next group's read and left a `nop` where the original
loaded that base. Reading the next base into a pointer local before the store
matched; splitting the value loads into typed locals also matched. Test that base
lifetime before changing the accumulator again.
The test's signedness picks that extension: `if ((s8)countdown == 8)` on the same
`u8` accumulator emits `sll`/`sra` of the stored register before the compare, so a
test against a signed-looking channel value takes a cast at the test and leaves the
accumulator `u8`. That cast carries the conversion only against a nonzero constant.
A zero test is sign-agnostic, so `if ((s8)accumulator == 0)` folds back to the `u8`
build and keeps the same one-instruction residual at unchanged size; declare the
accumulator `s8` and store and test it plainly. A cell whose test has its own load
takes the `s8` view on the cell expression at that test instead. An add-then-test
cell takes its spelling from that test: one that re-reads the cell stays in place
(`p[n] += 4; if (p[n] == limit)`), while an unsigned bound on the value just stored
takes the `u8` accumulator. That bound admits the in-place result too:
`if ((p[n] += 0x10) == 0x80)` and `if (++p[n] >= 0x81)` each reached exact on the
first gate, so a body seeded from a sibling that compares its own update owes no
accumulator probe. A guard on the value before the store is neither: when
the original's `andi` tests the loaded byte while the incremented byte's `sb` fills
the branch delay slot, keep the old value (`old = p[n]++; if ((old & 3) == 0)`) rather
than testing the stored byte. Two exact sources on one overlay differ in nothing else,
so the cell's test decides before either form is probed. A countdown the original parks at a sentinel keeps that sentinel's own test in the same condition: `if (p[n] != K && --p[n] == 0)` emits the parked-value load and its skip ahead of the decrement, with the stage block inside that take arm.

### Scratch cursor group variables

Use when a function re-reads or re-derives a base before each store or call group and
the current build keeps one register for all of them, whether that base is a pointer
cell load or a record address computed from a cursor.

1. Read the cell into its own variable at each original reload point. One variable
   reused across groups becomes a single global pseudo, and that pseudo conflicts
   with the registers the original used across its whole range. The same split
   applies to per-group record temporaries: a cursor shared by two store groups
   kept both in one register and left the block's tail mismatched.
   Mutually exclusive arms split the same way: a record pointer declared once and
   used by both arms of an `if`/`else` stays a single quantity, so declare it
   inside each arm. That split made the already-close arm exact at unchanged byte
   count, while sharing the pointer kept that arm mismatched. Arms whose tails are
   identical need the split for a second reason: those tails cross-jump into the one
   site the original keeps only while every arm takes its pointer at the same
   statement position, so moving one arm's pointer after its test measured 472 of 537
   and mirroring the other arm's to that position closed it at 527 of 530, where one
   function-scope pointer for those same arms kept them apart at 459. A switch whose arms each
   test and then write one shared byte takes the same split, and there the
   register class decides it: an arm's own pointer dies inside that arm, so it takes
   a scratch register where its last use precedes the arm's call and a saved one
   where the clear follows, while one function-scope pointer for that cell held
   every arm on the saved register. Reading the named cell straight in each arm is
   not that split: such an arm still needs the address held across its own test and
   clear. Loop counters split the
   same way: one column counter serving two sequential loops put both inductions in
   one register and left the body short, while a distinct counter for the second loop
matched, and a counter the original runs both sequential loops through stays one
local even when the second loop resets it to its own start and bound; reusing one
count local across two sequential loops of different bounds matched at the original
size where a separate index for the second loop left three instructions differing,
so split only the counters whose registers differ.
   Only the reuse is the defect, not the missing variable. A group read once before
   the next reload point measured the same bytes reached through the named cell as
   through its own variable, so split where two groups share one, not every access:
   routing the leading group through the later group's variable merges them into one
   quantity and hands the leading group the later group's register (measured `v1`
   against `a0` at unchanged size). Two reads of one cell inside a single statement
   are separate reload points as well: when the original's two loads land in
   different registers, one local serving both arguments of that one call is a
   single allocno and gives them one register (measured nine instructions short),
   while the inline named-cell spelling and two distinct locals both matched.
2. Read the allocator dump before changing spelling. `.greg` reports the number of
   global pseudos, each conflict set and the register each pseudo receives.
3. Give the variables distinct names. GCC then keeps separate quantities, so each
   can take the register the original used. Renaming one variable in place does not
   split it. Scope is not part of the split: the same second block written as an inner
   scope with shadowed names measured identical to distinct sibling names, so scoping
   owes no variant.
4. Place each reload where the original has it. A second read after the first
   store also reproduces a load-delay `nop` that a merged read removes. Ordering
   against an unrelated store is part of that placement: with the cell read written
   after a halfword store the pointer took the register that store writes, its slot
   stayed empty and the load dropped below the store, eight bytes long at an
   unchanged frame; reading the cell pointer ahead of the store and deriving the
   offset after it restored the original register and both filled slots. Moving the
   index byte ahead instead of the pointer kept the same eight-byte loss, so the
   value moved early is the cell pointer. The other side of that placement is
   forwarding: a second read of the cell written ahead of a store the block also
   makes is folded into the earlier load, so the build is one `lui` short at that
   read and four bytes over. Put the read between the two stores, after the one
   that would forward it and before the store that ends the block, and hold the
   value that store commits in a block-local that dies before the next update.
   Statement order alone does not show which store forwards, so this class goes to
   the compiler-evidence rung for the store its reload depends on, not another
   ordering sweep.
5. Confirm with live asm-diff. Register choice inside later groups can still
   differ; the dump explains which quantity moved.
6. Count the original's groups before naming variables. Splitting groups one at a
   time raised the score at that group's first mismatch and no further. Once every
   group has its own variable, a remaining tail mismatch is usually a value width
   on the indexed row, not another cursor.

This split also repairs a partial, not only a seed. Once the branch layout matches, a
residual that puts one call group's reload cursor in the neighbouring register while
byte count and frame already agree is this lever, not another arm spelling. Splitting
only the mismatching group measured the same bytes as splitting every group, so keep
the narrowest split and spend no variants on the rest.

A reload per iteration is not a group. When the original interleaves a work-pointer
reload between copies of one record's fields, keep those reads inline on the named
cell and give a value local only to the copy whose store the original places later. A
pointer local for that block measured a partial at unchanged size and instruction
order: its reload attached to the preceding field load, and the byte-masked slot index
then took the neighbouring register. Step 1 applies where a reload opens a store or
call group, not between fields of one record. Split by the register the original gives
each reload, not by adjacency: reloads it lands in one register stay one local even
with a whole block between them, and reloads it lands in different registers take one
local each, so count groups from those registers rather than from statement distance.

The walk state itself can be that cell: when the original advances a published cursor
by the record stride and re-materialises the cell's load after each call or iteration,
keep the loop on the cell - advance the cell in place and address the body through it,
or read one fresh local from it per iteration - instead of carrying one pointer local
across the loop, which keeps a single base and drops those reloads. When the base
comes once from a selector byte and the body then branches on that same byte each
iteration, keep the base in its local and spell the test on the named cell, because
one local for both hoists the test's reload out of the loop.

### Shared and branch-local cursor loads

Use when the body and size match but a branch target is off by eight bytes, or when
the original reuses one cursor load across stores that the current build reloads.

1. When a byte store and the following word stores in the original share a single
   cursor load, write both through one local pointer. Reading the volatile pointer
   cell directly reloads it for every use, which adds a `lui`/`lw` pair per store.
   The mirror case is a cell the original reloads per use with an unfilled load
   delay: keep that access inline through the named cell, because a pointer local
   placed ahead of the neighbouring work raises the load, fills the slot the original
   leaves as `nop`, and moves the branch target earlier by one nop per group.
   One function can need both spellings: when the original re-materialises the cell
   for its leading statements and then shares one load for a later run, keep those
   leading statements on the named cell and open the single pointer local at the
   original's first shared load. The switch is a statement in the body, not a
   function-wide choice. Count the cell's loads for the whole span too: one cell load
   with the pointer's register in the frame's save group means one local across
   every call, which is the spelling even in a family whose other members reload
   before every access. The inverse split needs no local at all: when a guard read
   and the arm's first store share one loaded base while later stores re-read the
   cell, write every access on the named cell and the store's own possible aliasing
   of the cell supplies those later reloads. Once a cell is volatile, the number of
   locals carrying it still decides allocation: one local per read and one local for
   every read each put the first cell load in `$a0` where the original has `$v1`
   (27 of 35 at eight bytes under, 21 of 35 at the payload size), while one local per
   read group matched. Reassigning one local in several groups still shares that local's lifetime.
   Two cell locals shared by three store groups measured 7 of 32 instructions,
   with the first difference at the entry `lui`; separate group locals matched.
   With a volatile pointer cell that feeds two store groups, give each group its
   own pointer local. At equal size and count, reusing one local lets CSE redefine
   the shared pseudo ahead of both stores and swap the groups' destination
   registers, while separate captures from the cell keep the original destinations.
   This closed a retained partial only on the stronger rung.
   A low score alone therefore does not prove a structural mismatch.
   Group by the base the payload shares, not by access. Split by
   call, not by block: two blocks with no call between them share one cursor local,
   and giving each its own added a redundant `move` into the just-loaded register at
   four bytes over, while the shared local matched.
2. When a reload runs on one arm only, make it the last statement of that arm.
   Written after the `if`, both arms share it and the branch target lands eight
   bytes before the original target. Size stays equal because the instruction count
   does not change; only the target exposes the difference.
3. Judge argument width from the mask. `andi 0xffff` means a `u16` parameter; a
   cast to `s16` emits `sll`/`sra` instead. Widening a shared prototype is safe when
   the existing exact callers still pass whole-number constants. The same judgement
   reads inside a body you are defining: a residual that survives the statement-order
   probes and sits in the argument's own shift or mask chain is that parameter's
   declared width, so narrow the definition to the byte extent the shift implies. A
   literal argument emits the same caller code under either width, so a caller TU that
   still declares it wider is a separate prototype alignment, not an obstacle to the
   narrower definition.
4. For a run of consecutive word clears that shares one cursor load, take a `u32*`
   local and index by word: `words = (u32*)D_x; words[24] = 0u;`. A `u8*` local with
   byte offsets emits the same stores yet blocks the delay-slot fill of the call
   that follows the run, leaving a `nop` where the original has the last store.
5. Store a negative byte constant through an `s8*` pointer. `(u8)-100` folds to 156
   and emits `li ...,156` where the original has `li ...,-100`. An addend needs the same
   reading: `value - 1` emits `addiu ...,-1` where the original's bytes show
   `addiu ...,0xFF`, and `value + 0xFF` stores the same truncated byte with the
   original immediate.

### Scratchpad cells and record views

A bare constant scratchpad address is CSE'd into one register: `lui` plus `ori` once,
then `lw 0(vN)` per access. When the original re-materialises the constant per access,
name the cell: declare an extern at its fixed address so each access emits its own
`lui 0x1F80` plus `lw 68(vN)`. Applies to any fixed-address data the original reloads
per use; the named symbol in the map restores that repetition. For repeated reads, compare
`SPAD_PTR_SLOT` with a named pointer-cell extern. In one 52-byte body the accessor
materialized the address once with `lui`/`ori` and produced 56 bytes; the extern
restored the original per-read `lui`/`lw` form and matched 13/13 instructions.
Single-read exact bodies also use the accessor, so choose from the original loads. The CSE also holds that
register across an intervening `jal`, so a cell read on both sides of a call costs a
callee-saved register, its save/restore pair and frame bytes: a built `0x20` frame
against the original's `0x10` or `0x18`, first mismatch the prologue's
`addiu sp,sp,-32`. Shorten the live range instead - a single-use store written inline
at its site lets the cell load land after the call, and a cell the original re-reads
around a call takes the pointer-cell extern (`extern u8 *D_<ADDRESS>`) reloaded at
every access. That pair can be the whole delta: equal statement order with +2
instructions and +8 code bytes, first difference at instruction 0 because the
original hoists the cell load above its own frame setup, closes on that named
pointer-cell extern, so read that size as the accessor rather than an allocation
residual. Count the bases as well as the live range: two adjacent field arrays
indexed by one scale are two symbol bases, either of which can stay live across the
call, and the pair costs an extra saved register and its frame slot, sometimes a save
no access reads, while one row struct over the same bytes leaves a single base and
reaches both fields as displacements. The split is the same lever when frame and
count already agree and only the base register of the post-call reload differs: one
pointer local carried across the call keeps that cell live in a callee-saved register
(`lui $s0,$1F80`) where the original builds a call-clobbered base (`lui $v1,$1F80`),
and a second local assigned at the reload matched at unchanged size and count.

Pick the access spelling from the original's hi/lo pair, not from symbol ownership:
`lui` plus `ori` is an integer-constant address, while a map symbol emits
`%hi`/`%lo`, folds into the load when the offset fits and otherwise builds its base
with `addiu`. A lone `lui` is that same integer constant when its low half is zero,
and a symbol bound at such an address still pays its `%lo` addend, so a base the
original builds with one `lui` stays a literal address. A cell that owns a map row
can still need a literal accessor at one use site; the hi/lo pair and base register
in that load separate the two forms before another local arrangement is tried. The
pair also says when to un-fold: when the original builds the cell's base with
`addiu` ahead of the access, a direct access through the named cell folds that
address into the load's 16-bit displacement
(`lbu v0,OFFSET(v0)` where the original has `addiu v0,v0,OFFSET`). Take the cell's
address into a pointer local and access through it (`u8 *flags = &D_<ADDRESS>;
*flags |= 1;`) so the address gets its own register. A byte read-modify-write residual
closed on the next gate with that spelling. A following call is the second trigger
and leaves no `addiu` to read: where the base register the original keeps is the one
that call's first argument takes, the named-symbol form re-materialises through `$at`
at each access and moves that argument's setup with it, so one byte of a flag pair
written by symbol measured 80.00% of the body with only that register and the argument
materialisation differing, while the pointer local matched on its first gate. Where
that access stands beside a branch, the pointer form is what fills the delay slot:
the direct spelling's second `%lo` base in `$at` keeps the store out of it, so an
empty delay slot beside a byte read-modify-write reads as this spelling rather than a
control-flow residual.
Keep the compound form where that access stands alone. Where the original reads the
byte before intervening stores and writes it back after them, `|=` pins the read
beside the write, so read the cell into a local at the original's read and store the
modified value through the same pointer at its write. That split matched where the
folded tail fell well short of the count at the original size.
A store group takes the same choice: three
halfword stores the original keeps as one live base plus constant offsets take cast
arithmetic off that pointer (`*(u16 *)base`, `*(u16 *)((u8 *)base + 8)`), while
spelling one of them as its own fixed address gives that store a separate `lui $at`
pair and shifts the whole block out of the original's order. Which pointer a later
member casts from is part of the spelling, the far one taking the neighbouring vertex
pointer rather than the base. Where the original forms that base only after earlier
calls, no pointer local carries it: one assigned before the group folds the
displacements into the symbol, while a declaration initializer or a per-arm
assignment hoists the base load above the group's first call, and writing each store through
the cast lvalue on the named cell kept both the displacements and the original
base-load point. Order is not the lever here: eight further permutations
of the block measured the same count. Permuting statements is not the only order lever: a store the build issues ahead of its predecessor at the original size, with the count short and each store's own base already right, is the feeding computed local's definition site, and moving that assignment into the gap between the two stores emitted them in the original's order and closed the last six instructions, while re-spelling the whole group on one base with constant offsets left the same first difference. Read each store's own base before choosing: adjacent byte-cell stores whose page pair (`lui $at`, then the `%lo` displacement) is opened at every store stay one named cell each, and one shared base is the miss there, while a group the original drives from one live base plus constant offsets takes the cast form above. Test the pointer type as well as each cast. A word-pointer element form measured
39 of 48 instructions, four bytes short; a shared word temporary measured 33 of 48
at the original size. A `u8 *` working pointer with `*(u32 *)(p + offset)` at each
store matched.

The form is per access, not per family, body or cell, so count the original's cell
loads before copying a sibling's spelling: a member that reads the cell once and
reuses that base for its guard and its store stays exact through the
constant-address accessor, while a member whose original reloads the cell after a
store through the record needs the named extern. Two arms of one exact body can
spell the same cell differently - one publishing through a pointer local whose
every read reloads it, the other indexing the named symbol directly - so read each
arm's base register and never unify them. Two entry-live cell addresses are the one
exception: when the original saves two registers for them, a pointer local for one cell
materialises that base in the entry block and numbers the save pair by that
materialisation, so a pointer local on one cell with the named element form on the
other exchanges the pair where both-pointer and both-named spellings match. Spell both
cells one way and order pointer locals by the original's own save sequence; both the
mixed spelling and the reversed pointer order measured 26 of 37 with `first=` on the
prologue save exchange. Copy a sibling's statement order and
operand forms, not its cell access spelling, but re-read the order inside each store
group from the receiving span's own bytes: that order decides which source load is
issued first, so a twin's adjacent tail stores left in the twin's sequence against
this span's loads measured two instructions short with the first difference on the
load, and swapping the pair closed it at the original size. Once the reload count and
the load's
base register agree, the spelling is free: a displacement that folds makes a named
extern and the
`SPAD_PTR_TABLE` accessor at that cell's own word emit the same `lui`/`lw` pair at
each reload point, so neither spelling is owed a probe and the seeded sibling's form
stands. Check that equivalence in the emitted address sequence. In one two-access body
straddling a call, a constant-address accessor retained the address in a saved
register and measured 15 of 23 instructions, growing from 92 to 108 bytes. A named
pointer cell restored the original reloads and matched; single-access bodies still
matched with the accessor. When
the count agrees and only the base register differs, read it as
volatility: a `volatile` named cell read on both sides of a call puts the post-call
reload's base in `$a0` where the original builds `$v1`, and no regrouping of
named-cell locals moved it (31 or 32 of 40 across three arrangements). The plain
accessor matched, with one `slots = SPAD_PTR_TABLE(u8)` base taken before the call
and `slots[N]` re-indexed after it. A pointer cell outside the scratchpad has no
such accessor and takes the same arrangement through a local bound to the cell's own
address, one indirection deeper than the cell's type (`u8 **cell = &D_<ADDRESS>;`,
then `f(*cell, ...)` at each use): that keeps the base in the saved register across
the call and still re-reads the value, where the named symbol folds the base into
every load and a value local (`u8 *p = D_<ADDRESS>`) replays the first load instead
of re-reading a cell the call may republish. One body can mix both: keep a
read-modify-write pair on one pointer local and re-spell the named cell for each
later access, because a store through that local may alias the cell and the
original re-reads it there. Read each access's own `lui`/`lw` pair; running one
local down the body shares that base and drops the later reloads. An array extern
takes the same test: one local base shared by the stores into the array and by the
pointer arguments of the following call measured 83 of 85 instructions with the body
four bytes over, first difference on the first store, while naming the extern at
every site matched at the original size. For a fixed-address element group read or
written at constant subscripts, that extern-array spelling is the lever when size
already matches and the first difference is a `lui` base register: declare
`extern u16 D_<ADDRESS>[]` and index every constant subscript directly. The typed
pointer local held the same mismatch through declaration and statement-order
variants, while the `SPAD_ADDR` literal pointer and explicit address-of subscript
worsened it. When every access re-reads the cell, a
per-width `u16 *`/`u8 *` local or one pointer per access group
still shares a base within that view; where the view would hide a reload, write that
access as a cast/index expression on the named cell instead. Give each post-alias group
its own local (`step = D_1F800044;`): that statement reproduces the original's cell load
into `$v0` and the copy into the group's register, while one local shared by two such
groups makes GCC load straight into the later group's register, measured 40 of 50
instructions at 196 bytes with the first difference at that load. A group whose only work is
one access through the freshly loaded pointer needs no second work local: indexing the
fresh pointer directly keeps that group's base register, while copying the loaded pointer
into a work local first moved the base and left a retained partial until the direct form
matched on the stronger rung. That assignment stands
where the original's load is, which can be above a store that still writes through the
previous group's base: a fourth cell read whose slot precedes the third group's word
store leaves the store on the older local and the fresh one for the reads after it, so
keep the store on the older base and do not pull the assignment down to its first use.
For a field passed directly to a callee, an inline cell expression can keep the
pointer base out of the argument register. One reused narrow local, two narrow
locals and a wide local narrowed at the call each measured 21 of 27 instructions,
with the first difference at the base's `lui`. The inline expression matched 27 of
27. A loop that reads two adjacent halfwords through one base takes a neighbour
pointer local derived beside it (`p2 = p + 1;`): spelling the neighbour at each
access instead (`p[1]`, a cast on the named cell, the named cell or a byte cast)
measured the same eight bytes over with the first difference at the neighbour's
materialisation, and the derived local matched.

A shared header that maps a cell name to a macro over a constant address
(`#define D_X g_Cell`) folds the same way, once, because the macro hides the
symbol. `#undef` it in the source when the original reloads the cell per access and
read the target-local symbol instead; unconditional `#undef` at outer body level is
admissible for an ordinary function. Sibling sources on more than one target closed
a hoisted-base residual here, so reach for this before allocation work. The
fixed-address accessors of the [memory API](memory-api.md) are that same macro, and
their fold can surface outside the body: a frame eight bytes larger with one extra
saved register and no differing body access is the shared base, not an orphan slot.
The accessor folds only while its address is not shared: a cell read again after a
call keeps the constant live across it, so the base hoists into a callee-saved
register and the frame grows with it, while the named map cell re-materialises at
each reload point, since reads that no call and no aliasing store separate still
share one base. Two accesses to one cell then trade one instruction for one: the
shared base makes the first access `lui`+`ori`+`lw 0(base)` and the second a bare
`lw 0(base)`. When both accesses precede the call that consumes the second, the
shared base also caches the address in that call's argument register and hoists the
frame setup above the loads, so the loss exceeds that trade. A body can keep the
original byte count and still lose matched instructions with the first difference at
instruction 0. That pair is the accessor, not an allocation residual; the named cell
is the lever. A saved register that no pointer in the body explains can
instead be one small literal stored on both sides of a call: the original keeps that
shared constant live in the register, so leave the literal at each store and read that
slot as the constant rather than spending an allocation probe on it. The cost scales
with how many accesses cross the call: a
body whose many cell accesses all follow one `jal` measured 35 of 66 instructions,
first difference in the prologue (`sw s0,16(sp)` where the original materialises the
cell), and both local layouts, each access inline and one local per store group,
measured identically there, so only the cell spelling moves that residual and no
local sweep is owed. With the map's named cell already written and the statement
order equal, that same prologue-first residual is the pointer-local count: one base
shared across reload groups keeps the save group short, while a local per post-alias
group clears it. A body with no map row for the cell has a non-volatile
spelling: build the accessor's base from a non-constant offset (`u32 off = 0x44u;`
then `PSX_REF(u8 *, SPAD_BASE + off)` at each reload point), which measured 28 of 28
instructions where the same accessor with a literal offset hoisted the cell address
into `$s0` and measured 18 of 28. A cell the target's map already names takes the
symbol form instead of an accessor: a pointer-typed `extern` at that address builds
the base once and folds the low half into the load (`lui $v1,0x1F80` then
`lw ...,0x44($v1)`), which matched at 35/35, 40/40 and 64/64 where the accessor left
18/35, 24/40 and 54/64. A second name for that address goes in the map's alias
section, since another definition row at an address the map already carries is
refused as `address collision`. A second width is not a name: a cell the map
declares in bytes and the body stores as words puts the store's cast address in a
saved register the byte-typed symbol never needs, so the prologue carries one more
save and the body runs one instruction short, and `*(s32*)&cell` and the `volatile`
form of that cast measure alike because the address temporary is the cast and not
the qualifier. Bind the width in the map: rename the row to `CELL_WORD = 0xADDRESS;`,
declare the word `extern` beside the byte one, and write the plain symbol, since the
alias spelling `CELL_WORD = CELL;` is refused at splat time
(`splat requires <name> = 0xADDRESS;`).

Stores follow the same rule. Each `sb` to a distinct fixed-address cell carries its own
`lui $at, %hi(sym)`, so declare one named extern per cell. That holds for one cell read
and written back: keep `cell = cell - 1` as the bare symbol expression, which folds the
read into `lui`+`lbu %lo` and re-materialises `$at` for the store, because a pointer
local gives that read and store one shared base instead. A build that holds one base
register across the run instead has a shared base or aggregate view the original
lacked. Read the store's base register to pick the spelling. A store that
re-materialises `$at` wants the bare symbol expression, while a store through the
base the load already left in a saved register wants one pointer local for both
accesses, even when the load sits in a guard test and the store in its arm. A byte
that is one field of a wider cell reaches that shared base by keeping the wider
declaration and casting the one access (`*(u8*)&cell += 1`), which reproduced the
original address computation, while a byte-scalar extern at the same address folded
the load into `$at` and re-materialised `$at` for the store. Inside
one block, stores keep source statement order, and a constant re-materialised into
one register between stores shows where its statement starts. That order holds
within one width: a `sh` pair can land above byte stores written before it, so a
mixed-width run's source order is the `sb` sequence and the constant
materialisations, not the emitted store order. Two adjacent compound stores on one
record that differ in width behave the same way, seen from the loads: their stores
can issue in one order while the operands each one needs load in the other. Source
order sets those loads, so order the two statements by the original's load order,
not by its store order.
A run of stores to one pointer cell that parks a different record and restores the
saved value is real state: keep every publish and restore as a store to the cell and
re-read the cell after the restore, because holding the record in a local drops the run.
The re-read begins at the next call, not at the publish: a field store written between
the publishing store and that call keeps the local that holds the published pointer,
because the original consumes that value in the call's own delay slot, while an access
after the call addresses the named cell, since the callee may republish it and the
original's store then reaches the callee's record. Two exact bodies of one family
differ in nothing but that position, so read where the field store sits before
choosing.

An unrolled repeat over one strided table splits by field, not by record. The
original keeps one base for the field it advances by the stride and re-materialises
`$at` for every other word, so give that field a pointer local advanced between
records and write each remaining word as its own fixed-address dereference
(`p = D_t; *p = K; *PSX_PTR(s32, ADDR) = K2; p += 8;`). Keep the repeat spelled
out, since the original has no latch, and leave out fields it never writes.
Walking a whole record through the one pointer gives those stores the shared base
the original re-materialises.

Reads follow it in the other direction. When the original materialises a fixed-address
symbol once into a saved register and re-reads one byte of it before each call,
declare a local `u8 *` to that symbol so one base serves every read. Passing the symbol
expression to each call instead emits its own `lui %hi`/`lbu %lo` pair and loses the
shared base. A cell that holds a pointer takes the address of the cell: `T **cell =
&sym;` and `*cell` at each use. The value local (`T *p = sym;`) caches the pointee,
so it drops the original's later reload along with the shared base. Losing that local
reads as a frame, not as a load: direct uses of the cell fold each `%hi`/`%lo` into its
own load, so no callee-saved register stays live, the save group loses one word and
the first difference is the prologue's `sw ra` displacement. One local per access
keeps that count and still fails: a body that re-read the cell into a fresh
`u8 *` at each access measured 46 of 78 instructions at the original byte size,
first difference at the cell load's `lui`, while indexing the named extern at each
access matched. An unchanged-size score collapse whose first difference is a cell
load's `lui` is that spelling, not allocation work. Reuse fails at the other end: one
local read in two separate statements is a single allocno, so both cell loads take the
register that local owns (34 of 43, first difference at the entry `lui`, where the
original loads `$a1` then `$a0`), while two distinct locals matched as well as the
inline form. Reusing one local across three published-cell reads measured 35 of 38
instructions at unchanged size, with the first difference on the `lui` destination.
Separate locals for the reads matched 38 of 38. Distinguish that reuse from a local
whose lifetime spans a call. A post-call reload
whose only difference is the register that receives its base (`$v1` where the original
builds `$v0`) is that local's lifetime, not allocation: keep the local for the accesses
ahead of the call and write the post-call test on the named cell, which cleared the
one-register residual. One read needs the same local when a store to another cell sits
between the base and the read: the pointer copy takes the base load early enough to
fill the preceding delay slot, while the inline symbol expression materialises the base
after that store and costs two instructions. A cell that is loaded, stored and
re-armed inside a guard wants it too: one base for all three uses is what lets the
original keep the re-arm constant in both branch delay slots. A fixed address the
original hands to a callee as its destination is this same local from the other side:
take the address once (`screen = &cell;`), pass the local, and read the result back
through it, while a cell of the same pair the body only reads keeps its own symbol
expression. A local that only re-types a promoted value (`u16 row = y;`) folds away
and changes nothing.

Give a work record a word-typed view before chasing pointer roles. A typed pointer over
the same storage fixes which value the pointer holds and where the second cell load
lands; a byte view leaves both ambiguous, so the gap shows up as a displaced load rather
than a wrong one. Check the original access order before widening the view. That type
also picks the register the live pointer gets: over one group of member updates, inline
byte offsets measured 42 of 49 because the `sb` forces a second cell load, a flat `u8 *`
local 41 of 49 because the pointer lands in `$a0` rather than `$v1`, and a struct local
over the evidenced offsets 49 of 49, its members keeping the original's `lbu`/`sb` then
`lhu`/`sh` order. It pays for a group sharing one live pointer, so the single-store case
below still keeps its cast inline.

A displaced store/load pair that keeps its score and its first difference through
reorder variants is the representation, not an ordering residual: give each accessed
field of the record a typed member over its evidenced offset with the unknown gaps
padded, and keep the separately loaded fixed cell on its own local. A member access does not enter the
`sched.c` `true_dependence` test against a standalone fixed cell, so the pair orders
against it where two pointer expressions cannot. A typed member view also changed address-computation order around a fixed-address
table read. Cast stores through a byte pointer left the next index's final `addu`
after the scaled table load. Member stores put it before the load and matched;
statement-order variants alone did not close the mismatch. The mirror reads the other way: when a
representation change agrees the value registers and leaves the same first offset, the
group's statement order is still owed - a word-typed view of the moving words moved 59
to 62 of 66 with `first=` at the same offset, and only the group written in the image's
store order (both word decays, then both integrations, then the byte decay through the
derived view) matched, so a fixed register is not closure. Measured
negatives: reading that cell earlier, binding its value to a local, moving its
read-modify-write above the record's pointer stores, and one pointer local serving
both bases each kept the first difference or lost instructions. A single store can
carry that need with no other member: an inline one-field struct cast at that store
reproduced the original's cursor-load order where the same store through an array
element left that load early, and a struct pointer declared for the one store measured
189 of 203 instructions with a 12-byte larger frame and the first difference in the
prologue, so keep the cast inline and give it no pointer lifetime.

Split record views by access width, not only by type. When word-pair updates match but a
byte cell's load is hoisted above them, keep the word pairs on one word-typed pointer
and reach that byte through a `u8*` derived from it:
`words[13] += words[3]; ((u8 *)words)[9]++; words[14] += words[4];`. Correct store
order alone still hoisted the byte load and kept extra live registers; the split view
closed it, so this drift needs the wider representation change rather than another
reorder. The same accesses read through signed words emit identical bytes, so
signedness is not that lever. The split can also sit inside one store run: a byte
store the original makes through the copy group's base stays on the derived view, and
the next store to that record re-reads the named cell, because a store through the
derived pointer may alias the cell. Two exact bodies reached a byte cell through the
derived view at the end of the word copy and the following byte store of that same
record through the named cell; writing both on the local gives both stores one base and
drops that reload. Two adjacent word updates through one word-typed view also serialise
through one `$v0`, as the original's do, while the same negations written at byte
offsets let the scheduler pair them into `$v0`/`$v1`, measured 44 of 50. A halfword
store off a `u8 *` cursor answers the other way: through a byte-offset `u16` cast it
moved ahead of the next pointer load and left one unfilled load-delay slot per group,
while a `u16` index view of that same base kept the slot and matched, so measure this
spelling per body rather than carrying the word-store result across. A strided
record's halfword load went the other way: a `u8[]` byte view with an `s32`
byte-offset local and a cast at the load (`*(s16 *)&table[offset]`) matched at the
payload's size, while indexing an `s16[]` element view at the halved element stride
measured 75 of 98 instructions and sixteen bytes over with the same hoisted table base.

An SDK packet is the same choice with the opposite answer, because there the typed
member spelling is what displaces the store. Where a libgfx packet body already matches
count and size and one texturing store lands three slots late, write the packet through
a flat `u8 *` with byte offsets: member stores kept the texture-page `sh` late at 118 of
119, inlining the mask at one site or giving that word its own `u16` temporary measured
the same, and assigning the masked value above the primitive load regressed to 115 of
119 and four bytes under, while the byte-offset form matched with the mask's value
consumed where the original stores it.
That lever is about position, not displacement. A packet store that lands at a
different offset instead of late (`sh s6,16(s0)` where the original has `12(s0)`) is
the declaration's field layout, not the statement: a clone written through the SDK
primitive's members measured 59 of 61 that way, and the seed's own `0x10`-byte struct
with its two packet members at `0xC`/`0xE` matched 61 of 61.

A scratchpad block the original addresses through one base register is one object, not
one extern per cell: declare a struct over the whole block at the block's own origin,
take each member's width from the original's own load width, and cast at the member it
loads signed. GCC 2.7.2 then forms the base at the cell the body addresses most and
writes the others as displacements from it, plus a second base at the origin when some
cells are cheaper from there, which per-cell externs cannot produce.

When a fixed-address cell is seeded once before a loop and then read through it, seed
through one pointer local and alias a second pointer local to it after the seed
stores (`cells = radius;`). One pointer for both exchanged the cell base with the
loop counter and left the body four bytes short at 119 of 138 instructions and 548
bytes against the original 552 bytes. Writing the seed through the fixed-address cell
left the seed store's addressing short at the original size, 134 of 138. The two
locals with the repeated literal `1` in one narrow local matched 138 of 138.

### Signed table index feeding a scaled offset

When a signed table load feeds an index multiply, GCC 2.7.2 can allocate the offset and
the value to the opposite registers from the original (`v0`/`v1` exchanged at each
read-modify-write arm) while everything else matches. Three separate lanes reached this
residual from different starting shapes, each retrying lvalue forms and each landing on
the same exchange. Treat it as an allocation fact rather than a source-spelling problem:
record the exchange and the arm count, and do not spend further candidates on it. The
orphan frame that often accompanies it *is* source-shaped - reusing the computed offset
as the next record address, as the exact sibling does, removes it.

## Allocator-sensitive functions

These retained partials closed on the stronger rung:

- If a record cursor and a computed angle trade saved registers, initialize
  the first record through the advancing cursor to restore their allocation.
- If the original masks the offset to `0xff` and reloads a selection byte
  per row, use a `u8` offset to avoid spilling hoisted addresses and test
  selection per row so the ordinal dies before drawing calls. Neither alone matched.
- If only the last saved pair spills and reloads in reverse order, try literal
  `1` instead of a shared unit local **and** name the depth and radius loads.
  The literal alone regressed; naming the loads alone left the pair reversed.

When two adjusted arguments and a loop index rotate among the same three saved
registers at equal size, compute both adjusted values into new locals instead
of updating the arguments. Moving index initialization around the updates did
nothing; separate locals matched on either side of the index declaration and
with the index initialized first or last.

If a scaled offset and work pointer still use the wrong registers after fixing
the slot mask, test where the arms rejoin. Repeating the last record stores
in each arm left the same mismatch. Keeping the following pointer reload in
each arm matched; publication and increment could stay shared. If the slot mask
moves ahead of two pointer stores, compute the slot address and publish both
pointers in each arm. Share only the queue initialization. Moving just one
store into each arm left the mask early.

Same-CFG near match plus narrow probe causing spills/frame/size/save-register/
prologue changes indicates allocation sensitivity. Follow the match-loop ledger
and exhaustion gate. Move intact statements across dependency-safe lifetime
boundaries before expression churn. A store group is one of those statements: when one
register tie survives declaration order, scope and narrowing variants with the same
`first=`, the residual is program order. Move that group to the point the original's
stores show, after the statement that produces the later value; the move alone flipped
the allocated pair and dropped the scheduling drift that followed the tie. Order the
groups inside that block by shared address expression and take their sequence from the
original, never by ascending offset: a block written as one ascending per-store sweep
measured seven instructions short, swapping two of its groups measured three short of
the grouped form, and chained against separate stores inside one group measured
identically, so the grouping and the group order are the levers and the chaining is
free, except over one record's adjacent byte fields: there a chain emits their stores
in reverse, so the separate ascending form is that run's lever
([first difference](#first-diff-decisions)). Classify
retained improvement, retained frontier, reverted neutral/local regression/structural
regression. Rank exact bytes, matched
instructions, later first mismatch, fewer hunks, unchanged size/count/frame, then
least source disturbance. Frontier alone is not completion; keep it separately and
combine with best strict improvement only with semantic evidence and live comparison.

Unexpected frame/size/spill/multi-block/prologue drift means restore, unless predicted
by original diff. Ledger retains source parent, moved statement/crossed lifetime,
score/first mismatch/hunks/size/count/frame, retained changes and interaction result.
Reopen rejected shape only with changed definition/last use, overlapping call,
interfering saved value/frame/residual block. Equivalent emitted forms share
one optimizer class; retry only when representation, lifetime or supported access
evidence changes. Chained assignments and local reuse change lifetimes.
Unsupported probes/compile failures never prove exhaustion.

Preserve original surviving calculations even if analyzer calls them dead. Caller
`andi v0,v0,0xFF` proves low-byte consumption, not narrow callee ABI; retain evidenced
full-width return and explicit caller cast, verify both. Boolean spelling can alter
narrow-type code. Local representation view may yield memory `lhu` instead of
register `andi`; no generic punning framework.

Trace each local from definition through its final consumer and address escapes.
After its value is consumed, test reusing it for a later real helper result or
calculation with a compatible type. Preserve call order, signed multiplication,
shifts and narrowing. The new result must have a genuine consumer. One pointer and
one value local serving two arms of a `switch` measured short of the count at the
original size, with the operands the original keeps elsewhere pushed out of their
registers, while binding and reading the pair inside each arm matched at the same
function-scope declarations. Mutually exclusive arms gain nothing from a shared
value. When the residual
is a tail register exchange, write that result back into the same local before its
consumer: a fresh local leaves both quantities live and the exchange survives, while
the self-assignment merges them. Where the later result is a product of a
separately loaded value, assign the product into the dead local and leave that
load in its own scalar. Mask, shift and operand-order spellings of that tail
stall at one hunk with the size already exact, so the residual belongs to this rung,
not to another shaping attempt. A copy is not that rung: copying a consumed operand
into fresh locals tied at every placement attempted, while defining the value a later
consumer needs into that same formal closed a size-and-saved-register residual,
because the original keeps two live phases of the operand and only a later real
definition keeps them apart. Reusing the dead formal for an unrelated quantity can
restore that pair and still leave a residual. Read a copy-only sweep that ties
everywhere as the operand being a formal, not a missing placement. Never add dummy
uses to inflate liveness. Compatible locals can also serve mutually exclusive arms
when each arm defines before use and no
value escapes the join. Split phase values when their interference differs; share a
consumed scalar only with a real later consumer. Review the whole allocator output,
not one register pair.

A pointer base is a phase value too. When two arms derive the same two bases and one
arm re-derives a base after a call, declare and initialize each base inside the block
that uses it (`u8 *record = D_<CELL>; u8 *work = g_Cell;` at that arm's top) instead
of assigning one function-scope base. A function-scope base reused for the post-call
reseed measured 51 of 59 instructions eight bytes over, first difference in the
prologue's save group; giving the reseed its own base took it to 55, and both arms
owning both bases reached 59 of 59 at the original size, while the same spelling
owning only the record base measured 45 of 59 at that size. Both bases are owed, not
one as a partial gain. Hoisting both source loads above both stores is not part of it:
two live values for the copied pair measured 50 of 59 and four bytes short.

A head exchange is the same rung with the opposite fix. When size, frame, memory
events and every instruction agree except that two locals of one type hold each
other's adjacent registers from the first divergent instruction, treat it as a
reference-count ordering fact: read `.lreg` counts and `.greg` order, then give the
local that must take the earlier register a second genuine use - load the raw narrow
value into that same local and compute the widened result from it - so its count
rises and the allocation order reverses. One lane spent its whole shape sweep on
this exchange and closed it on the compiler-evidence rung alone with that one change.
Declaration-order swaps, a named limit constant and respelled clamps measured neutral
at the same score, so they are not candidates for it. The same count lever reaches a
call result: when a masked call result is compared against a loaded table byte and
the two trade registers mid-body at equal size and frame, write the mask as its own
statement on the same local (`v = draw(); v &= MASK;`). The folded
`v = draw() & MASK` put the result in `$a0` and the byte in `$v1`, the reverse of the
original's `.greg` order, and the split statement restored the pair; the same split on
a table-read mask (`flag = table[i]; flag &= K;`) restored a switch-arm temporary
swap against a sibling operand at equal size. Width, cast and
declaration-order spellings of that local measured identical there, so the statement
count is the lever and the type is not.

The count runs the other way for a value the body reads once: naming a sampled call
answer that has a single consumer adds a pseudo whose allocation order stands ahead of
the pointer's web, so the answer leaves `$v0` and the pointer lands a register off, and
every later read group drifts with it. Fold that sample into the statement that
consumes it and both come back to the original registers.

One call answer read two ways takes two locals at the call. When the first difference
at the original size and frame is the register that answer's `move` targets, define a
raw-width local and a wider signed view of it rather than casting at each use: the
signed local then stays live as the sentinel the later arm tests, and the raw local
takes the next answer of the same class. Casting at each use, naming the view and
reordering declarations measured 121-122 of 147; access-shape and sibling-body
variants plateaued at 132-133 at the original size and prototype variants at 125-148,
four bytes over. Reusing that raw local for a claim's status byte instead measured two
instructions and 8 bytes over the original. The split is the lever, not another
spelling.

A narrowed induction temporary needs a complete reachable-range proof, including
the final endpoint. A higher score at the same size can be a retainable partial
while introducing a different residual. More matched instructions with missing
original bytes is not exactness; inspect conversion, mask, frame and flow changes.

### Orphan stack slots

Use this lever when the body matches but the frame differs, with no emitted body
access to the extra bytes. First exclude ABI, call, aggregate and address-escape
errors. A slot the body writes once immediately before a call is that call's own
outgoing argument: a callee declared with more than four parameters puts its fifth
at `0x10($sp)`. Declare those parameters and pass the values rather than reading the
slot as frame growth, because the shorter prototype drops that store and leaves the
bytes unexplained. An indexed access to a strided record type is
no aggregate error and can
reserve that frame on its own, so try the record spelling before declaring a
padding local, and let the original's stride words pick the form: where the index is
a stored byte scaled by the record stride, the flat byte array with a computed byte
offset reserves more frame and lands short, 54 of 60 instructions behind a 0x28
frame with the first difference the entry `addiu sp,sp,-40` against the original's
`-24`, while the strided record type matched all 60 at that 0x18 frame. Two
indexed tables owe both spellings together: with either one typed, the frame stayed
0x30 against the original's 0x18 at 70 of 76, and only both at their proven strides
reached 76 of 76 at that frame, so a frame residual over several indexed tables
closes on the last one typed, not on the likeliest one. It cuts the other way on a frame-less leaf over a strided table: a
record-typed view of three byte fields reserved a 16-byte frame the original does
not have, while the same statements as byte arrays with a computed byte offset
matched on the first gate, so read the original's frame before choosing the view.
A record stride belongs in the declaration too. `extern u8 table[][STRIDE]`
keeps each step's address a folded `lui`/`addu` on the original's form, where a flat
byte array with `i * STRIDE`, a scalar extern with `(&sym)[i * STRIDE]`, cast pointer
arithmetic and a wide-typed base each hoisted the base into a general register and
grew the span four bytes. A struct view of those records matched and is still the
wrong install, because it asserts field widths the span never reads.
In GCC 2.7.2, a folded address can leave an internal `USE` of a
pseudo whose definition disappeared. Reload may allocate a slot for that pseudo
even though the `USE` emits no instruction. When the pseudo is a record view the
declaration is the lever and the expression is not: a cast at each use, and the same
access through a raw fixed-address reference, each left the `USE` standing with
`vars` non-zero and the frame 8 bytes over the original at an equal instruction
count, while one declaration of the table as an array of the matching element type
keeps the base in the load's symbol displacement, leaves no address pseudo behind
to hold a death note, and lets the signed sites cast `(s8)` for free.

Before treating an internal `USE` as a register reservation, follow combine's
backward search for the removed consumer's death note. In GCC 2.7.2, a prior
surviving reference or definition can receive the note; combine inserts a label
`USE` only if neither provides a location before the label. Giving an orphan a
real earlier producer can therefore remove the orphan and shorten its live
interval. Check post-combine death notes and allocation intervals; a usable
register class alone does not prove occupancy at a later operation.

An original frame larger than this body's own locals is a second cause: the
reservation comes from a declaration the original translation unit carried that
emitted no code. Read that gap off the rows that name `sp`, not off the entry
`addiu` alone: with saved registers present it shows as the reservation, each save
offset and each restore differing together while every other row and both counts
stay equal, which is this lever and not a save-group ordering. One declared local of
the missing size restores the frame, and it must take no use: a used array keeps its own
stores and measured 44 of 49 at 12 bytes over, while the same declaration unused matched
46 of 46. Type and position at that size are free: `u8` and `u32`, first slot and last,
all matched. That size must be the whole gap: a local larger than the missing
bytes reopened the entry difference. That holds
when an exact sibling hands the same callee its own scratch region: the region stays a
declaration and the call stays argless, because passing it measured one instruction
over the original, the region's address copied into the argument register in the
call's delay slot. The bytes constrain only that size, so the name and type are a
reconstruction choice rather than recovered source: flag the declaration for review
and record what removing it leaves, which is the frame and offset residual with the
body otherwise matching.
An empty body is that cause at its limit: original bytes of only a prologue,
`jr $ra` and a `nop` still take one declared local of the frame's size, so a frame
on a function that reads and writes no state is this lever, not a missing call or
a wrong boundary.

A local the body already uses bounds the frame the same way. When an aggregate it
passes to a callee sets the frame and the frame still falls short by a fixed gap,
widen that aggregate's declared extent rather than adding an unused local beside it:
every access and offset stays as written and the gap closes. Only the bytes the
callee reads evidence that type, so the wider extent is shape evidence, not a
recovered declaration.

1. Bind before/after dumps to the source and unchanged compiler settings. Trace
   the address definition, its death note and surviving `USE` through combine,
   allocation and reload. Confirm a stack-slot `USE` and the extra frame bytes;
   a frame-size difference alone does not establish this cause.
2. Reuse one compatible scalar after each value's final consumer, for example
   store address, next store address, then a later real row index. Preserve each
   original reload, store and call. For address/index reuse through `u32`, prove
   the target's pointer width, lossless round-trip, alignment and unsigned offset
   arithmetic. Do not narrow an address or invent an aggregate to steer aliasing.
3. Check whether the later numeric consumer gives the local a hard register.
   An internal `USE` may remain; it must no longer require an orphan stack slot.
   Pointer-only reuse may reduce slots without removing the last one. Typed
   indexing can instead change alias analysis, reloads and the instruction body.
4. Measure through `$bof3-harness lift sweep`, then the owning live gate and independent review.
   Require the original frame, complete function bytes and reviewed readonly data
   for exact acceptance. Preserve semantic and memory-event equivalence; smaller
   frames or fewer `USE`s alone are not acceptance evidence.

### Named scale products

Use this lever when a repeated index scale such as `span * 3` sits inline in a load
and an address, and the difference is outside the body you are shaping: a larger
frame, a saved register or hoisted base, or a shifted induction setup. The unnamed
product can force a temporary that widens the frame without any body access to the
extra bytes. That lever belongs to the product, not to the read feeding it: a cell
read once into a scaled offset stays inline (`(s8)D_cell * 16` as the offset term),
because a local for that read, at either width, moves the load's destination
register at equal size, and taking it above the preceding call adds body and frame
bytes. Read the original's load register before naming either quantity.
A scaled call answer is the same lever: write the small factor on the answer and the
shift as its own operation (`(sample * 3) << 4`), because the folded constant
(`* 0x30`), its split factors (`* 3 * 16`, `* 16 * 3`) and a `scale` local each let
the frontend move the constant onto the neighbouring record load, and every one of
those spellings lost the same ten instructions at the original size.

1. Bind both forms before and after to the same source and compiler settings.
   Confirm the mismatch is the prologue/epilogue, the base materialisation or the
   preheader, not the instruction body. One occurrence is enough and no loop is
   needed: an inline `((cell * 2) + 1) * 32` offset in a single load came out a few
   bytes short with two saved registers exchanged because GCC folded the `+0x20` into
   the load displacement, while naming that offset as an `s32` or `u32` local restored
   the separate base, and three algebraic respellings of the same inline constant
   measured identically. A repeated product that reserves unused word temporaries has a
   second spelling when its value range is narrow: casting the subscript to that width
   (`(u16)(byte * 3)`) kept every consuming instruction identical and removed the three
   unused 8-byte stack temporaries the word spelling reserved, which restored the frame
   where the other probe spellings had not. When the loop head's first divergence is
   its constant `li` emitted ahead of the hoisted `sll` products of the enclosing
   index, name each product as a local and assign it before that constant init;
   moving the init against a neighbouring zero assignment alone kept the same
   one-instruction swap at unchanged size.
2. Name the product once as a scalar local and index the same array symbol through
   it in both places: `offset = span * 3;` then `D_x[offset + 2]` and
   `&D_x[offset]`. Keep the symbol name on both uses; a pointer local used for both
   changes the base materialisation order and emits the base late. Name nothing
   else in that store: a second local for the record pointer, or for the pointer
   difference the stored value computes, took the register the offset held in every
   measured shape, so leave the difference inline in the store's operand. A
   subscript that carries a real row stride needs the named offset and a
   byte-typed base: naming the product alone left the base hoisted
 as `lui`/`addiu` plus `lw|sw 0(reg)`, and re-typing the base to `u8 *` with the
   byte sum still inline measured the same, each 20 bytes short with the first
   divergence at the base materialisation. The exception is an index term that is
   itself a cell read: a store run whose original re-reads that cell at every store
   keeps the product inline (`D_row[(u32)cell[b] * 0x74u] = 1u;` at each store),
   because a named offset also hands every store one shared cell load and drops the
   reloads the original shows, the same miss as a cached record-byte subscript
   ([cache nothing](#repeated-literals-through-one-narrow-value-local)).
   Write the byte offset as its own local
   against the byte view
   (`offset = slot * 152; ((u8 *)D_x)[offset] += ...;`) so every access re-derives
   the base. Five respellings of the word-scaled subscript, including a named
   `slot * 38` and a separate load/store value local, measured identical. A
   parameter the original re-adds on every pass belongs outside that offset: name
   the scaled row offset and add the parameter at the use
   (`dy = j * 0x10 + 0x10; y = arg1 + dy;`). Every single-expression form
   initialises the induction variable at the parameter plus the constant and drops
   the per-pass add, so fourteen spellings of a 139-instruction body held 83 to 126
   instructions, from 12 bytes under to 20 over, while the named offset matched at
   the payload's own size with the parameter re-added each pass. An exact
   body that already indexes the same table settles that local's declared width
   and signedness along with the rest of the record's spelling: keeping the scale
   inline in the subscript and holding the lookup result in its own `u8` measured
   4 bytes short, while the sibling's `s32` offset local and the existing `u8`
   carrying that result closed it at unchanged size. Width and signedness are that
   same choice, and signedness is not free: where the original re-adds a row
   coordinate and subtracts 2 from it for a second call, a `u16` local measured 172
   of 178 at the original size, the `u32` spelling 144 and 153, and an `s16` one 144 at
   sixteen bytes short, so the gain belongs to the narrow unsigned width and not to
   narrowness alone.
   The same named product covers an input that also feeds a predicate: keep the
   input unmodified and give the scaled row an offset local, because in-place
   scaling (`x *= 4`) swaps the zeroing and count-copy registers, while inlining
   the scale at each lookup grew the body by eight bytes and lost instructions.
   This closed a retained partial only on the stronger rung.
3. An inline scale inside a fixed-address array subscript makes the whole symbol
   address loop-invariant. GCC hoists that base into a saved register before the
   loop and indexes from it, one instruction more than the original's per-iteration
   `lui $at,%hi(X)` + `addu $at,$at,offset` + `lbu %lo($at)` fold; the named offset
   restores the fold. That hoist counts per symbol. Four fixed-address tables
   subscripted inline in one loop each kept a hoisted base (`$s1` through `$s4`),
   with the frame at `0x28` against the original `0x20` and the body `0x30` bytes
   over at 372 of 444 instructions, and the one reused offset local removed all
   four. A bare-index subscript such as `D_y[i]` already folds, so leave that one
   inline. That hoist is not generic: with the stride in its own register - a
   separate counting index feeding the bound compare and the stride's
   `addiu` in the latch delay slot - an inline `D_x[index << 3]` keeps the per-access
   fold and takes no saved base, so read the original's base register before naming
   an offset. Naming it sets the hoisting depth as well, because the declaration site
   bounds how far the base moves: on a row-and-column block the declared offset kept
   the per-access fold for the two byte-table lookups it served, while the destination
   address folded into the preheader and the preheader copies reordered at unchanged
   size, and moving that same declaration into the inner body let GCC hoist it one
   level and cleared both. When body size is already exact and the first divergence is
   the base materialisation, sweep the declaration site before another spelling.
   Where that hoist does happen, the gate reports it as a placement refusal: with the
   field offset folded into one flat byte extern's scaled subscript
   (`D_x[i * 0x74 + 5]`), the build held the table base in a saved register, widened
   the frame, moved every table entry, and the gate stopped at reviewed `.rodata`
   placement with no instruction count, while the target's own per-field fixed-address
   symbols matched 244 of 244 at the original size. Read the emitted `.text` and
   `.rodata` from the owning compiler under the target's canonical flags to tell the
   two causes apart: entries that moved together with a wider frame are that base,
   while entries pointing at an arm's epilogue are the switch label topology.
   Conversely, if CSE hoists `field_symbol + index` and shifts the backedge,
   try `descriptor[index + field_offset]` on the proven byte base. On the stronger
   rung this restored the per-iteration `$at` load sequence after the preceding store.
4. Two passes need one offset local per pass, whether they walk one table on one
   stride or two tables on different strides. A shared local ties the second pass'
   product to the first pass' quantity, so the scale stops being block-local: one
   shared `u32` offset over two strided loops measured two instructions short at the
   original byte size with the first difference the destination register of the second
   pass' scale add, while one offset local per pass matched at the original count, and
   reversing the declaration order, block-scoping the locals or declaring the count
   first all stayed exact once separated. Keep each pass' own index reset and multiply.
   The cursor splits the same way: when each pass publishes its record pointer into
   one shared cell, the second pass keeps its own pointer local, because reusing the
   first pass' record pointer, or chaining the publish store with the record pointer,
   left the second base folded and three instructions differing at the original size.
5. Measure. Require the original frame, the original base load position and the
   complete function bytes before accepting.

`func_801D41E4` (47/47, 188 B) needed this after four forms: branch polarity first,
array symbol for both row uses, then the named product. The named product also
shrank the frame from 32 to the original 24 bytes, which no body instruction had
shown.

When the name is already right and the residual is the register that carries the
product rather than the frame or the base, sweep the constant's own decomposition
before the declaration. A named stride of the form `(2^k - 1) << j` measured short at
the original size as one `x * STRIDE`, as `(x * m) << j`, and with that product
written inside the consuming call, while one statement per shift
(`x <<= k; x -= x; x <<= j;`) matched. That chain is the pseudo set GCC 2.7.2 lowers
the multiply to, and the `.lreg` dump names the accumulator each spelling allocates.
The rule is about the constant, not that form: a stride that is not a power of two
took the same sweep when that product's own fresh local measured one
copy and four bytes over the original with the first difference on the copy, and the
one-statement-per-shift chain on that same local matched, so a lone copied product is
this decomposition class and not a declaration-site fault.

The mirror is not a lever: a sum the original recomputes at each use stays inline.
One local both edge stores read measured a hunk short at a wider frame, rewriting
the parameter in place measured eight bytes over with an extra saved register, and
writing the sum out at each store matched, because GCC still copies the parameter
and adds into that copy per site. Before naming, find the original's own separate
materialisation; a name serving only two existing uses widens a live range without
adding an instruction the original has. A narrow local for a parameter-plus-constant
sum shared by two field stores shows the same miss as a scheduling slot: the
pre-reload scheduler hoists its single `addiu` above an intervening store at equal
size. Inline the sum at each field store and keep the original field order, since
placing both inline stores after that intervening store measured worse; this also
closed a retained partial only on the stronger rung.

If `bgez` for signed division precedes the parity mask instead of following it,
repeat the complete parity and division expression at each byte store. Sharing
even just the dividend left four texture-coordinate stores 12 bytes short;
computing parity first in a local also stayed short.

A named offset and a field reload are one rung in two halves. When the original
stores a context pointer, reloads the field it just wrote, then stores again, write
both the local that reloads that field and the offset in `index * stride + stride`
form: the reload alone measured 18 of 34, that same reload with
`(index + 1) * stride` measured 30, and both halves reached 34, while every
expression, summation-order or store-order spelling missing a half stayed between 11
Read a store, reload, store sequence as that condition and write the pair
in one edit.

A folded non-power-of-two stride on a returned row product is the same named-product
choice: put the small product in the returned value local and leave the power-of-two
scale at the subscript (`result = row * 5; table[result * 4]`). The folded stride from
a partial sibling, separate row and offset locals, and shift/add decompositions all
kept the index and offset registers exchanged; either operator at the final scale
(`* 4` or `<< 2`) matched, so the named product is the lever. This closed a retained
partial only on the stronger rung.

### Repeated literals through one narrow value local

Use when a constant load occupies the register the original keeps for reloaded cell
pointers and the same value is stored at several sites or compared in a test. Write
those stores through one narrow value local - assign, store, reassign, store - so
the literals become a single multi-definition quantity. Read `.lreg`/`.greg`/`.cse2`
first: an inline constant can surface as its own quantity with several references,
allocated over a pointer reload, and routing the writes through one `s8` local
merges them into the earlier write's quantity and frees that register. Keep every
store site, order and value exact; one different literal or an extra store splits
the quantity again. Confirm with the complete live gate, and keep this as the
matching form: restoring inline literals re-opens the exchange. That local covers
one literal: a second, different constant in the same block takes none of its own.
The test that compares a value against that constant belongs to the same local: a
body that stores the constant into several fields and tests a call answer against it
matched once the test named the local, while a local serving the stores alone with
the literal left inline in the test measured four instructions short at a frame four
bytes over. The operand position takes the same local: two wide bit-clear constants
written inline at consecutive `&=` sites on one record word left the record pointer
and the mask in each other's registers while size, frame and count already agreed,
respellings of those constants measured neutral, and one `u32` local assigned at each
store matched, so read a pointer/constant register exchange at unchanged size as
that inline constant and not as an allocation residual. Where the original loads
one constant into a register and re-uses it for two stores before loading a second
constant into that same register for a three-store triplet, keep the repeated
literal on its narrow local and write the triplet inline at each store through the
signed view of the cell (`((s8 *)cell)[N] = -0x40;`). Naming the triplet in an `s8` local of its
own measured 51 of 61 at unchanged bytes with the first difference the seeded
pointer-local spelling already showed, an unsigned `0xC0` spelling 60 of 61, and the
inline signed stores matched. The access type carries that sign too when the literal
is already negative: one constant stored through an unsigned view of the cell
materialises zero-extended (`li v0,0xfca6` where the original keeps `li v0,-858`), so
declare the pointer that reaches that store signed at that cell's own width. The
arm-and-merged-tail form is worth trying
before any dump: when one constant is stored inside a switch arm and again at the
tail after the switch, assign it in each arm to one arm-local of the store width and
store that local at both sites. Without the local the compiler loads the constant
twice, and the first mismatch then sits at the case compare's target because the
storing arm grew by that load, not at either store, so read that signature as this
lever rather than as an arm-order defect. The inverse takes a real field, not a
literal: when the original loads one record byte once per subscripted table
statement, name the field inside each subscript and cache nothing, because a hoisted
`u8` local lets CSE share the two loads and the span measures short by that one
narrow load (23 of 33 instructions at 128 bytes, first difference the second `lbu`).
The trigger is the repeated re-read, not a subscript. When the original re-reads the
cell and its source field before each of several plain stores into one record, write
every store inline and recompute the value there; a value local assigned once drops
those narrow loads even when the expression is the same at every store.
A constant local's assignment site can control where its load appears. An inline
`0xFF` loop store measured 26 of 27 instructions at 108 bytes, with the load after
two zero initialisations. Assigning a local between those initialisations moved
the load there and matched 27 of 27. The slot holds among pointer initialisers
too: a repeated literal stored at three loop sites through one local assigned
before the loop matched only with that assignment between two pointer locals,
while placing it before both or after both left one instruction unmatched at
original size with the first difference moving between two offsets. That
one-instruction residual persisted through repeated sweeps until the slot moved.
Width and declaration form measured neutral. When the literal's `li` schedules
ahead of an earlier guard load, assign the first narrow sample after the literal's
stores into that same local; the chained lifetime restores the guard load before
the literal, while reusing it for a later sample regresses.

## Permuter input safety

`perm_expand_expr` follows lexical assignments without proving dominance or
unchanged operands. It can substitute a conditional write into a later return and
bypass the condition. `perm_split_assignment` can turn `x = a * x` into
`x = a; x = x * x`. Disable these passes for such inputs. For a finite search,
`PERM_GENERAL` selects reviewed alternatives and `PERM_LINESWAP` permutes complete
physical lines. Group dependent statements on one line and swap only independent
groups. Disable every random pass when using only explicit choices. Require
semantic review and the complete owning native gate.

## Compiler evidence

Keep assembler mode directives when comparing compiler output. Identical opcode
order can encode different delay slots: `.dbr` can put a branch and its following
copy in an explicit `SEQUENCE`, which the compiler wraps in `.set noreorder`.
Without that wrapper the assembler can insert a NOP. Compare `.dbr`, directives
and linked words before treating the body as unchanged. Move only a genuine
capture whose semantics permit both paths; verify accesses, allocation and the
complete native result.

A narrow capture shared by mutually exclusive paths can become global before
combine removes one definition. The classification can survive that removal and
change another path's registers. Separate only genuine captures of distinct memory
reads. Preserve signed word consumers before narrowing, then check both CSE
passes, flow, the complete register graph and native output.

A word result captured into a halfword after a join can leave a copy because
GCC's combine links do not cross blocks. Keep the actual arithmetic and its
narrowing capture in the producing branch, then check that combine absorbs the
capture. Preserve signed word arithmetic until the capture and inspect the
complete register graph, assembler directives and native result.

Before attributing an invariant-address hoist to allocation, reconstruct its
lifetime from the pre-loop instruction IDs. GCC 2.7.2 counts non-line notes,
including markers left when declaration-free compound blocks are discarded.
Unnecessary braces around single statements can therefore change loop-motion
profitability without emitting an instruction. Remove only those unneeded blocks;
preserve real scopes, declarations, operations and access domains. Verify the
changed lifetime and profitability test, which inputs still hoist, both schedules
and the complete native image. A single-iteration operation group is not a
selective loop-motion fence: the optimizer can reject it as a phony loop.

A literal scan bound that folds into an immediate can belong to a real bound
quantity shared across dispatch arms. Reuse only those upper limits, preserving
the scan start and success calculations. GCC 2.7.2 can shorten two zero-extended
byte operands to an unsigned comparison before RTL; inspect the first dump before
blaming CSE or combine. A bound stored in its proven signed-word domain can
retain the original literal plus register comparison. Verify every definition,
read bound, initialization order, other arm and complete native result.

A volatile symbol access can retain a register address while a neighboring offset
folds into the memory operand. Trace address selection: CSE may prefer a bare
register by cost, but fold its non-register offset in the later pass. Struct
membership alone does not bypass that address-selection rule. Choose volatility from the access
contract; any revised view must preserve every original memory event and pass the
complete native check. Do not add address aliases to evade the selection rule.

A `const` pointee view can set `RTX_UNCHANGING_P` in GCC 2.7.2,
suppressing dependencies on mutable stores. Check the RTL flag and the storage's
writers before choosing the access view. An ordinary view of mutable storage can
restore those dependencies. Preserve the original capture and publication order,
then recheck every affected load and the complete native image.

A missing delay-slot store can begin as a common-tail merge in `.jump2`.
Trace `.dbr` separately. GCC 2.7.2 treats volatile memory as a resource conflict,
which can prevent the delay-slot scan from crossing a pointer-cell load to reach
an independent value or store. Loop notes do not protect a common suffix from
jump optimization. Choose qualifiers from the access contract and use the
existing memory API. Preserve every original conditional read and store, then
require the complete native gate.

If CSE deletes a named narrow arithmetic input, trace the surviving word quantity
and result chain through local allocation. A cursor reused in several blocks can
die more than once and reach global allocation after an anonymous result chain
has claimed its registers. Give each actual cursor sample its own local and retain
shared word inputs and results when the arithmetic already uses that width.
Check CSE survival, deaths and allocation classes. Preserve the byte loads and
stores, unsigned wrap and reloads before requiring the complete native gate.

When classification precedes a saved byte copy, keep the word sample and narrow
snapshot as distinct quantities. Assign the snapshot after the rejecting guards.
Check whether the sample stays live across index and category temporaries and
whether the saved copy fits the original branch delay slot. Preserve the byte
load, guard outcomes and reloads after helpers. Trace deaths and register conflicts
before measuring the complete native body.

If a comparison result uses a fresh register where the original overwrites its
bound, check the bound's local-allocation eligibility. Reusing one local for a raw
input and a later bound can give its pseudo two deaths and exclude it from local
allocation. Separate those real quantities, then check that the bound stays in
one block and dies once. Inspect operand/result quantity tying and overlapping
address temporaries before measuring the complete native body. A boolean
assignment that CSE deletes does not by itself explain the register choice.

When the original keeps a clamp's raw sample and selected result in separate
registers, give those real quantities separate locals and keep the explicit
in-range assignment. Initializing the result to a bound before the test can merge
that bound with the comparison constant. Check both quantities in CSE and the
complete register web before retaining the change.
A copy that survives CSE can move ahead of a comparison during scheduling.
Local allocation may then replace the raw comparison input with the result.
Trace both passes, keep the assignment in its real arm and derive guard
polarity from the original control flow.

If one fade arm uses the wrong clamp register and the other emits a channel
`sb` early, isolate the first arm's scaled product. The stronger rung fixed
store order by sharing a byte local across the other arm's clamp and saturated
channel stores. Keep the final scratchpad read separate: capturing it in that
byte local narrowed `lw` to `lbu`.

If CSE reverses a definition and its following copy, inspect its adjacent-copy
optimization. An existing independent initialization between them can preserve
which real quantity receives the result. Preserve effects and inspect both CSE
passes, scheduling and allocation; never add dummy work to retain a copy.

A loop end can make the first CSE pass prefer a copy whose last use lies beyond
its block. The later pass ignores that note, so inspect both representatives
and the surviving seed before attributing the copy's direction.

For a signed-byte sample used in comparisons and a byte result, trace the
named byte quantity and its anonymous promotion through CSE and combine.
The declared copy may disappear while combine creates the required word-to-byte
copy. Check global allocation priorities and compiler-generated stack uses
before explaining register or frame changes. Preserve the signed-byte domain
and the original load and conversion sequence.

When a raw word feeds a selected byte result, keep the raw arithmetic and the
consumed byte as separate quantities. An explicit keep-value capture before a
guard can retain the original copy. If the raw word and pointer exchange
registers, check the pointer's earlier definitions and weighted references.
An already consumed record pointer can carry an earlier field-address phase
without adding a local. Verify loop-invariant motion, stack homes and every
earlier instruction before retaining the complete native result.

A classification with a proven byte result can preserve the comparison's word
result separately from the byte local. Trace that word-to-byte capture through
combine and allocation when the original copies the result into a saved register.
Prove the complete result range and every promoted consumer before narrowing.

Trace a pointer-cell sample separately from the later pointee read. If the
original samples the cell before destination stores and reads the field after
them, snapshot only the pointer before those stores. Prove the stores cannot
change the pointer cell itself. Keep the field read after them, since the pointee
may still alias the destination. Check both memory events and the native body.

When a copied halfword store sinks below a fixed scalar read, inspect the
owning scheduler's memory-dependence rules. GCC 2.7.2 can treat a varying
`MEM_IN_STRUCT` halfword access as nonaliasing with a fixed scalar access while
keeping byte accesses conservative. A scalar pointer to the actual compatible
halfword field can retain the original dependency. The same rule decides a store: a
fixed cell written as a raw dereference keeps a true-dependence edge against a
neighbouring cell load, which then stays after the store, while the identical write
through a typed array element (`D[offset / sizeof(u16)] = 0u`) leaves the emitted
store order and its byte width alone and lets that load schedule first. Both forms
build at the original size, so the residual is a count deficit alone, and no
store-order or slot-expression variant moves it: read the `.sched` edge before
spending another shape. One body held 50 of 53 that way and closed on the access
form alone. Preserve alignment, access
width and every memory event; inspect both scheduling passes and require the
complete native gate.

After loop motion, inspect the next CSE pass for lost reloads. An ordinary
pointer-cell sample moved into a loop can be hoisted yet make later pointer
and pointee reloads redundant. Matching access widths alone does not preserve
the original memory events.

If a scope forces a store ahead of copy reads that should precede it, trace its
first real input load as well as its last operation. Including that load makes
`LOOP_BEG` attach there rather than to the store. An existing intervening store
can invalidate CSE availability and preserve a later reload; ending the scope
before the following arithmetic then orders that arithmetic after the whole
group. Confirm the reload in CSE and the boundary dependencies in scheduling.
Moving the scope alone does not establish either effect.

Loop-note dependencies can carry a load's latency even when the following
operation does not consume its value. Read the scheduler's ready and queue trace.
A one-cycle shift can sink past loads queued by that boundary despite equal
scheduler priorities. Check the scope's first active instruction before moving it.

Classify true, anti and output dependencies before comparing boundary costs.
The pinned GCC 2.7.2 MIPS scheduler uses effective cost 1 for anti/output
edges, while a true R3000 MULT edge can cost 12. Moving a real normalization
before the scope can therefore raise one path's priority alone. Recheck loop
motion, spill homes and call delay slots; the same change can fix load order
while displacing a store.

Trace the instruction receiving a scope's `LOOP_END` dependency. A real constant
initialization followed by a store can force an independent address definition
after that store. When the original orders constant, address, store, put the
existing address initialization immediately after the scope and leave the store
after it. Preserve memory events and constrain the required definition.

For a pseudo reused in separate phases, trace hard-register conflicts in each
interval. A literal in a later phase can exclude its register from an earlier
calculation carried by the same pseudo. Give the earlier real calculation its own
local when that removes the proved conflict, then check the later phase and the
complete body. Disjoint live intervals do not guarantee independent allocation.

When pure arithmetic shares an expression with a call, check expansion order
before scheduler tuning. A negation written left of a subtraction can still expand
after the right operand calls a function. Assign the real negative accumulator in
a preceding statement when the original computes it before the call. Verify that
the CSE definition moves, then check its allocation and the complete native body.

When a byte-backed index gains a redundant mask after an operation scope, trace
its narrow-variable conversion. A word local can carry the already zero-extended
byte into later index arithmetic without that mask. Keep the original byte load
and verify the complete body; a local width change alone proves no access width.

When a running coordinate's original copy follows the loop-entry guard, check
whether it is a derived induction variable. Writing the coordinate as base plus
index times stride lets loop reduction create the running value and place its
initialization in the loop preheader. A hand-carried cursor initialized before the
guard may keep the same arithmetic but place the copy too early. The index-derived
form also closes a loop delay-slot residual. A carried seed advanced before its
consumer held short, while deriving the seed as `base + (i << shift)` from the loop
index restored the literal into the loop's delay slot and matched at the original
count. Confirm the reduction in the loop dump and
require the complete native gate.

For nested scans, resetting the selected outer index in the inner loop can
invalidate an existing element address. Keep separate counters when the inner
scan does not advance that selection. Derive the selected pointer in the inner
body: loop motion can hoist it after the entry guard, where CSE2 can reuse the
outer address. Verify that the inner counter disappears, no second address
calculation survives and the copy leaves the predecessor block. Inspect delay
filling and require the complete native gate.

Before deriving one narrow counter from another, check `.loop` for recognition
of the base induction variable and reduction of the new expression. GCC 2.7.2
explicitly unwraps SUBREGs marked `SUBREG_PROMOTED_VAR_P` and follows
`SIGN_EXTEND`; ordinary narrowing and `ZERO_EXTEND` do not receive that handling.
Preserve unsigned wrap and verify emitted code: algebraic equivalence alone does
not remove extra arithmetic.

When an absolute-value guard copies an input and negates the copy in place,
check whether expansion uses `ABS_EXPR`. A conditional absolute-value expression
can reach that backend pattern while a manual branch keeps the original input as
the negation operand. Confirm `abs:SI` in RTL and preserve the input for its later
consumer; source equivalence alone does not establish the emitted branch shape.

For a shift/add or shift/subtract scale, trace the intermediate destinations before
allocation. An expression can introduce unnamed temporaries where the original
accumulates each real intermediate in one register. Assign those consumed
intermediates to the accumulator and check whether their definitions survive CSE.
Operation scopes can then order independent results, but moving a scope also
changes loop-depth reference weights. Recheck both the scheduler dependencies and
local/global allocation before the complete native gate.

Casting a word through a signed halfword can create a shift temporary that takes
the pointer's register. An explicit unsigned left shift followed by a signed right
shift can retain that intermediate in the real word quantity. Prove the target's
conversion semantics and group only actual inputs. Check that CSE and combine
preserve the phases. Require unchanged reloads and the complete native gate.

If an operation scope fixes allocation but disturbs an independent input load,
inspect the new scheduler edges before changing more source. A scope around a
pointer definition can constrain later reads as well as raise its weighted
reference count. A scope around another existing use may preserve the needed
allocation without that earlier dependency. Keep independent updates outside
that scope unless their allocation also needs the weight. Trace both passes and
measure the complete body; neither matching registers nor a matching prologue
proves a match.

When a narrow coordinate addition hoists but its word form ties the input to the
saved result, inspect both CSE passes. GCC 2.7.2's first CSE stops at `LOOP_END`;
its post-loop CSE ignores that note. A scope around the real input capture can
leave two nonconsecutive definitions for loop optimization, keeping the addition
in its branch. Later CSE can forward the input and remove the capture after the
only hoisting pass. Place that capture before an existing independent call when
permitted: a boundary after the call can force the addition ahead of unrelated
arguments. Prove the value, access and call independence before moving it.

Check existing input sharing across the new boundary. If it separates an indexed
argument from its guard, first CSE may retain a duplicate address computation.
Loop optimization can then reduce the extra use into a carried pointer and change
the whole register allocation. Sample the existing input once for its real guard
and argument when no intervening effect can change it. Preserve its range and
signedness, then check CSE, loop motion, both schedulers and the complete native
gate. A correct local register change alone is insufficient.

When a call answer needs an initial word copy and a saved masked value, inspect
CSE's width conversions. A word local for the first guard and a narrow local for
later masks can remain distinct without an added conversion instruction. Prove
that every later consumer observes only the retained bits for every input value;
require the complete native gate.

A source range proof does not itself supply an RTL known-bit fact. A 32-bit left
shift by 15 retains only the low 17 input bits. Zero-extending a 16-bit value
clears a bit that still affects output bit 31, so require compiler range or
known-bit evidence before predicting removal of that conversion.

A clamp can need a raw word and two narrow quantities: the saved input and the
selected result. Compute and classify the raw word while preserving the saved
byte for the keep arm. A separate narrow result can retain the byte copy where
selecting into a word adds a sign extension. Trace the first copy, the guard's
narrowing and the join, then require the complete native gate.

A consumed address word can become a real arithmetic input after its last
load. Reusing that scalar for the subsequently loaded factor separates the byte
load from the dying pointer quantity and can retain the original register pair.
Prove the 32-bit address round trip and unchanged multiplication, then inspect
CSE and allocation. A separate byte local alone can instead move the whole
division register group.

For a local constant/pointer exchange, distinguish local quantity priority from
global allocation. A pointer already used for the same field in a mutually
exclusive arm can own both reloaded phases. Define it before every use, preserve
each reload and access, and trace conflicts in both phases before measuring the
complete body.

A pointer local spanning separate real captures shares their allocation conflicts.
When the original uses different registers, split the later capture and its
consumers into their own local. Preserve every reload; check cross-block lifetime,
local/global allocation and the complete output. Removing earlier conflicts can
free the required register, but changed priorities can also move other quantities.

A captured literal can stay live across later independent publications when first
scheduling delays its store. Trace that store before changing priorities. Group
only the real publication and its next mode input when the original order supports
that boundary; recheck literal intervals, pointer conflicts and both scheduling
passes before the complete native gate.

When lookup setup hoists before input arithmetic, inspect its address temporaries.
A locally allocated table base can conflict with an earlier scalar and move its
later phase to another register. Scope only the real arithmetic operation, then
check that both schedulers remove the overlap and preserve the complete output.

Successive definitions of real arithmetic intermediates can preserve grouping
lost by folding. An assignment destination may remain a register operand that
CSE does not substitute with its nonconstant definition. Check both CSE passes
and combine; preserved grouping does not establish allocation or native improvement.

When initial RTL already has the wrong addition order, inspect frontend folding
before CSE. Parentheses and equal-mode conversions may be reassociated. Signed
and unsigned locals of one machine mode can take different narrowing and
refolding paths. A coordinate at its consumer width can preserve the intended
phase without extra shifts. Prove its range or low-bit equivalence at every
consumer, retain the final conversion and inspect the complete native diff.
The intermediate type needs a representation reason.

Trace a packed value's final conversion before blaming allocation. A redundant
halfword cast can create a fresh word result, letting combine move the OR into
that result instead of the real accumulator. Remove it only after proving the
packed range and the destination conversion equivalent. Check both CSE passes,
combine, access order and the complete native gate. Restoring the destination
does not establish the OR operand order or an exact match. A command word built as
one bit-OR fixes its own order: write the shifted term first, the constant next and
the narrow field last (`(v << S) | K | FIELD_REF(s16, p, o)`). With the field first
or the operands cast to `u32` the body stayed at the original byte size and lost
nine instructions, first difference the tail's pointer register, while the ordered
expression matched exact.

Consumer width can change sign-extension lowering. In a measured low-byte-only
coordinate loop, a halfword carrier retained the QI-to-HI shift pair where a word
carrier folded it into a signed load. Signed word use of the other path's base
still retained LH. This is a measured lowering, not a general effect of `u16`.
Prove wrapping equivalence at every observation and check both paths, loads,
masks, spills and the complete native gate.

Distinguish frontend narrowing from RTL constant folding. A nonconst binding
shared by real arithmetic consumers can defer constant discovery until CSE and
change a byte-result subtraction's immediate. Readonly initializers can fold
earlier. Verify that the initializer disappears and the result keeps its direct
word mode, masks and register web. Compare the complete native image; a named
binding alone proves no improvement.

A new local hard-register assignment can change reload scratch choices throughout
a function. Compare local assignments and whole-function spill ranking before
attributing distant entry or multiply changes to scheduling. Require the complete
native result.

A small body change can exchange saved loop registers by changing live length,
even when their weighted references stay fixed. Trace both values through
`.flow`, `.sched` and `.lreg`, then compare global-allocation priorities. A
redundant `for` initializer can overwrite an earlier initialization that flow
then deletes. Keep the earlier real initialization and remove the duplicate when
its longer lifetime explains the original allocation. Recheck every saved role.

A real consumer can make a saved input copy precede its calculation without a
scope boundary. Trace that dependency through CSE, combine and both schedulers.
The longer interval can offset an added reference in global priority, so
calculate both changes before predicting allocation. An earlier failed form with
different scope weights does not establish the result in the current body.

When a count becomes a last index used by a store and a zero guard, name that
consumed result once. A repeated expression such as `count - 1 != 0` can fold to
`count != 1` before allocation and introduce a literal load. Check initial RTL,
the retained store value and the branch operand before the complete native gate.

For local allocation, use the quantity's birth and death in the scheduled
instruction stream. The earlier flow dump's live-length statistic can be stale
after scheduling, and a quantity may combine several real values. Trace those
combinations and weighted references before predicting a register exchange.

When an array cell address becomes an unwanted carried pointer, inspect CSE and
loop reduction together. An existing first store through the frame base and
index can precede the local's transition to the cell address used by later
consumers. CSE may share that address while keeping the base and cell as separate
quantities. Confirm that the loop retains its original counter and require the
complete native gate.

Before more allocator/scheduler probes, inspect the actual compiler build recipe,
relevant patches and source version. Bind diagnostic dumps to the source image,
effective compiler and unchanged codegen flags. Locate the first differing pass:
parameter expansion, combine, scheduling, jump optimization and delay-slot filling
(`reorg.c`), local/global allocation or reload. Debug dumps and assembly-only
diagnostics are not linked acceptance evidence.

In GCC 2.7.2, an output reload followed by an allocated GPR copy need not
coalesce. A plain hard-register move with move cost 2 bypasses reload emission.
Previous-SET retargeting runs for an input reload whose source remains a pseudo.
Trace the reload trigger and output destination before predicting a direct
`mflo`. Reload does not generally eliminate redundant arithmetic. Verify the
complete native output.

Parameter setup can break apparent load/copy adjacency. GCC 2.7.2 appends
deferred parameter conversions after copying incoming arguments. A narrow formal
can place a real SET between the final stack-argument load and the first body
assignment. Inspect initial RTL before relying on adjacent-producer retargeting.
Changing a formal type still requires ABI and consumption evidence, consistent
declarations and complete caller preservation.

For an aggregate copy followed by a scratch-word reload, inspect the copy RTL
before adding a qualifier. An opaque `mem:BLK` copy can survive both CSE passes
and split after reload, leaving the ordinary word read intact. Check the owning
backend's size and alignment path and the complete native result. A private
scratch reload alone does not justify `volatile`.

A halfword field reached through a raw byte-offset cast enters CSE as `mem:HI`;
the same field through its typed struct member over the evidenced offset enters as
`mem/s:HI`, which moves a surviving reload or pointer exchange to the original
site. When the original samples that record pointer between two field stores, bind
it in its own local at that statement.

When CSE forwards a seeded word that the original reloads, inspect real
copy phases. For proven disjoint words, interleaving existing read/store pairs
can break memory equivalences at varying addresses. Preserve access counts
and store order. Check both CSE passes: a loop end stops the first pass, but
the later pass can still forward the value. Require the complete native gate.

A conditional branch whose delay slot holds one arm's constant while the `j` over
the other arm is gone, with the build short by that `j` and its `nop`, is `reorg.c`:
`fill_slots_from_thread` steals the branch's own fall-through arm constant, then
`relax_delay_slots` inverts the branch onto the join and deletes the `j`. That fill
tests the candidate with `insn_sets_resource_p` against what stays live on the
opposite thread, and a bare arm constant writes only the return register, so every
arm spelling passes the test. No spelling of the arms refuses the steal: put the
select inside a positive guard that owns the `return` so the arms have no shared
join behind one branch, per [control flow](#control-flow).

For GCC 2.7.2, inspect `local-alloc.c` quantity membership, births/deaths, classes,
call crossings and hard-register suggestions. Its `combine_regs` can tie a dying
input to a result and sum reference counts. Ordinary priority uses merged references,
register size and lifetime, with suggested-register allocation first. `flow.c`
weights references by loop depth; even single-execution loop notes can matter.
Individual pseudo counts or declaration order alone do not explain allocation.

Splitting a shift by a constant into in-place stages can survive CSE's
self-source guard and merge in combine. The deleted stage's reference weight
can still reach local allocation, changing priority without another native
instruction. Compare complete quantities and intervals: a plain accumulator may
already tie into the same quantity. Use only actual scaling or narrowing phases,
prove shift and conversion equivalence, reject extra operations and require the
complete native gate.

For global priorities, use the reference counts and live lengths that reach
`allocno_compare`. Local allocation can change them through copy optimization
and discounts for recorded equivalences, including doubled live lengths.
Earlier `.flow` statistics may predict the wrong order. Check the post-local
values, conflicts and final assignments.

For a block with exactly three local quantities, trace `block_alloc`'s direct
sorting path before assuming priority order. Its comparisons use literal quantity
indices while exchanges modify `qty_order`, so the two orders can differ.
Check hard-register suggestions first. Recalculate complete tied references and
half-instruction intervals after scope or schedule changes.

Assigning a product before accumulating its origin can change the destination
pseudo from initial RTL onward. Compare that real phase with the compound sum
through CSE and both schedules. GCC 2.7.2's `birthing_insn_p` requires one
definition, so accumulation can remove its scheduling priority boost. Reusing a
consumed input for its difference can then break a local quantity chain.
Preserve arithmetic types and execution paths. Post-flow cleanup can change
commutative operand order while retaining earlier SET counts. Check the resulting
operands and allocation.
Local allocation requires one block and one death, not one definition. Flow omits
a `REG_DEAD` when the same instruction also sets the register, so actual in-place
updates can retain one final death. Count surviving SETs and deaths separately;
multiple definitions alone do not prove that a pseudo needs global allocation.

Reusing a pointer for initial publication and later record work can exclude it
from local allocation. Separate the initial selection when only those publications
consume it. The new local may tie to a dying address input and change post-reload
store order without loop notes. A do-while-zero group is a separate change: its
`LOOP_END` splits first CSE, and CSE2 may then reuse a live base for later symbol
accesses. Check both CSE passes, allocation, call delays and the complete native body.

In GCC 2.7.2, `birthing_insn_p` requires a direct `REG` destination; a `SUBREG`
misses that birth boost even with one definition. Trace adjusted priority and
local intervals: a local crossing no calls can still change global hard conflicts
and reload temporaries elsewhere. Compare call edges after reload. The pinned
hard-SET loop indexes call-used flags by word offset without adding the destination
register number, so a callee-saved destination can depend on the latest call.
Verify both schedules, allocation and the complete native body; types still
require representation evidence.

An internal width rewrite needs proof of its conversions on every baseline-defined
path, with accesses and ABI preserved. It need not recover the original local
declarations. Trace tree folding and partial-register liveness: a narrowed sum
can become word arithmetic while its separate wide capture still emits a
high-word fill and occupies a pair. A lowpart use alone does not prove that
upper-word work is dead.

A projection local can start with its actual shared multiplier, then hold its
product and coordinate. A copy supplying the other projection can survive CSE
and keep the first quantity born before its origin addition. Local allocation
then cannot absorb that established destination into the origin input. Verify
the copy's real consumers, quantity deaths and origin-load assignments. Consuming
the final difference into that same local can also tie its absolute-value result,
change quantity priority and undo the gain. Check the complete register web.

A statement `if (distance < 0) distance = -distance;` can retain a branch,
negation and join where the equivalent ternary folds to `ABS_EXPR`. The join
changes local allocation eligibility. Check load sharing and quantity classes
again; a surviving global distance does not establish its register.

A magnitude assignment can still take an anonymous local difference as its
operand. When one word local represents successive real values, start with the
actual signed sample, then apply its subtraction and magnitude. Confirm the load
and arithmetic destinations after CSE; block membership and deaths, rather than
declaration spelling, determine local eligibility.

If an output initializer hoists across local arithmetic, inspect its hard-register
conflicts. A single-execution scope around the real producer group through its
consumed predicate can keep the initializer after that work. Check `LOOP_END`,
both schedulers and global conflicts; an old result overwritten on success may
already be dead on that path. Confirm the return register and guarded returns in
complete native output.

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
rematerialization at the original consumers and the second schedule. The binding
must supply real consumers. Check the complete native diff.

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
combine `LOG_LINK`. Loop notes alone do not create that basic-block boundary.
Check last-value propagation too: single-definition registers can remain valid
across labels. A surviving copy can become local and change input-register
preferences; inspect the entry and complete register web before the native gate.

Distinguish initially ready instructions from newly released predecessors in the
backward scheduler. A single-definition destination does not alone prove a birth
boost. At equal priority and dependence class, GCC 2.7.2 uses stable instruction
order. GCC 2.7.2 then checks potential hazards and can override that order.
Follow the ready list through hazard selection before predicting a changed
lifetime. Moving an existing pure binding across tied initializations can change
which predecessor is released first. The second schedule rebuilds that order from
the first schedule's output. Verify both ready queues, the complete register web
and the native gate before retaining an order change.

A later source redefinition can release a copy through an anti-dependence
and trigger its destination's birth boost before reload. Check which
definitions survive flow and combine before using real value phases to change
that priority.

Flow precedes combine in GCC 2.7.2. Retargeting a self-source update into a later
real snapshot can leave its old SET count and weighted references, even when the
copy disappears. A surviving load can therefore miss its birth boost yet outrank
another local quantity. CSE may remove an adjacent snapshot before flow, so check
both CSE passes and the actual combine route. Derive ready priorities and
quantity weights from the dumps; counting surviving definitions is insufficient.
Require the complete register web and native gate.

Check simplifier entry conditions before predicting an algebraic fold. Equivalent
consumed arithmetic phases can reach different rules in a different order. A later
substitution may also cross an operand overwrite. Require the removed operations,
surviving counts, actual intervals and complete native output. Do not add
disposable arithmetic to alter allocation.

When packing disappears during combine, inspect surviving `USE` instructions.
GCC 2.7.2 can preserve death notes this way. Register-class analysis skips their
costs, but reload can still allocate stack homes. A `USE(MEM)` may emit nothing
while its frame remains. Check the final frame and surviving producer before
claiming that deleted packing preserves a useful scheduling quantity.

Check the source pseudo's `reg_n_calls_crossed` before predicting initial
readiness. GCC 2.7.2 orders reads of a pseudo with zero calls crossed before
the next call. That call can release the copy and trigger its destination's
birth boost. Moving an existing last use past the call can change this
dependency. After rescheduling, a block-local pseudo's count can become zero.
For `REG_BLOCK_GLOBAL` pseudos, the scheduler retains the previous count when
the new count is zero. The retained count can exclude call-used registers
during allocation. A stack store created by reload does not establish a memory
dependency in the first schedule. Trace the earlier pseudo's call crossings and
dependencies, then check the reloaded access and second schedule.

When a pointer copy survives CSE but a later store uses the copied base, trace
GCC 2.7.2 `optimize_reg_copy_1`. It forwards source uses through the source's
full-mode death. Definitions of either copied register and control or loop
boundaries stop the scan. Preserve the raw source through CSE2 and compare both
schedules. A copy can stay after the store through local allocation, then move
earlier only after reload. Before reload, one surviving SET and liveness at block
exit can give the copy birth priority that keeps it late. Separating actual pointer
capture phases can supply that condition while preserving every access. Check the
complete register web as well as copy timing, then run the native gate. If the copy
already precedes the store during allocation, require a real stopping condition
before its source dies. Source order or qualifiers alone do not stop forwarding.

Global allocation also reserves preferences. In GCC 2.7.2, `prune_preferences`
collects lower-priority conflicting pseudos' preferred hard registers in
`regs_someone_prefers`; `find_reg` avoids them on its first pass. A raw value
can outrank a narrow copy and still avoid its argument register. Inspect both
preferences and conflicts in `.greg` before changing reference weights.
`set_preference` looks through one operation and a `SUBREG`, so a promoted
narrow argument can give its source that preference. Trace the argument SET
through combine; a direct memory-to-argument load gives a removed local no
preference. Use real value phases; never add a consumer or extend a lifetime
to create a preference.

Local allocation uses interval hard-register occupancy without
`regs_someone_prefers`. A local can take an incoming argument register after
its entry use ends, then create a hard conflict for the overlapping global
argument value. Reusing the local for later real phases can make it global
and remove that conflict. The argument may then retain its preference even
when the new global has higher priority. Compare `.lreg` assignments and
`.greg` conflicts after changing allocation classes.

A pseudo's own preference can cancel a same-size reservation in
`prune_preferences` without guaranteeing allocation. Reuse only nonoverlapping
real value phases and trace the later argument that supplies that preference.
Pointer/numeric reuse can weaken signed-byte facts across labels. Keep the actual
signed-byte sample separate from its word argument when that restores the original
extension and register web. Reusing another byte local can change loads at its
other consumers. Check complete combine/allocation output and the native body
before applying the frame lever.

Trace the consumer when a narrow snapshot disappears in CSE. A signed
comparison can use a paradoxical `SUBREG` that CSE replaces with the raw word;
a direct unsigned call argument can use `ZERO_EXTEND` and retain the snapshot.
Check the argument preferences after combine as well. A conversion next to its
call can fold into the hard argument, while a real argument calculation before
an existing guard can keep its pseudo and preference. Preserve the actual value
phases and inspect conflicts, reserved registers and the complete native output.

A full-word capture can keep a signed halfword comparison and a halfword store
on one pseudo. A cast at the call assignment can leave the narrow snapshot and
CSE's raw-word substitution intact. Check initial RTL and both CSE passes; preserve
the callee's return width and each consumer's retained bits.

`expand_preferences` also propagates preferences through a non-copy SET
when its destination and dying source are nonconflicting global pseudos.
This includes a load from a dying pointer. Trace those links before
`prune_preferences`, which can remove a preference from the value while
leaving it on the pointer.

Calculate local priority for the complete tied quantity. GCC 2.7.2 uses
`floor_log2(refs) * refs * size / (death - birth)`, so crossing a power of two
can change allocation more than the added reference suggests. A real coordinate
operation that includes its final origin bias can cross that threshold without
adding an instruction. Keep the initial width and later upper bound separate
when a CSE boundary otherwise leaves two definitions on one pseudo and excludes
it from local allocation. Check the merged quantities again after every scope
change; a correct schedule can still exchange the byte and position registers.
If the following real operation already orders an input capture, remove the
capture's redundant scope before adding another boundary. Keeping the input
outside that operation can preserve the required order without inflating its
quantity's references. Check both interval lengths and weighted counts again.

Sharing a word result at its stores can remove a narrow copy without changing
allocation. Reordering proven independent stores can lengthen one quantity's
interval and shorten another enough to reverse allocation priority.
Check both schedules. GCC 2.7.2 rebuilds LUIDs from the order entering each
scheduling pass; a source reorder erased by the first schedule cannot change a
later LUID tie. A store moved later to extend a quantity's interval before
allocation can move earlier after reload. Compare ready priorities and per-pass
LUIDs of surrounding independent stores. Reordering those stores can preserve the
longer interval while restoring publication order; require the complete native
comparison.

Use the allocator's half-instruction intervals. A normal `SET` births its output
at `2 * instruction_number`; `CLOBBER` uses the preceding half-slot. An address
that dies at a load therefore does not by itself exclude that register from the
load's result. Reconcile births, deaths and tie order before predicting a register
from an apparent address overlap. Preserve real operations and require the
complete native gate.

At a narrow capture, trace later uses of its word producer. A calculation held
beyond a scope boundary can keep that word live and prevent coalescing. Keep
related calculations together when their dependencies permit it, then verify the
death note, allocated registers and native load delays.

For a raw bound and a selected narrow copy, trace their overlap at the
comparison. Capturing the existing comparison result before the copy can let
the raw source die at that copy. Global allocation processes source deaths
before destination births. Preserve branch polarity and effects, then inspect
scheduling, interference and both selections in the complete native gate.

For division, include unused remainder outputs in the allocation trace even when
no `mfhi` survives. CSE can forward a quotient and delete its copy back to a
source local, leaving the sample and divisor on a pseudo with two deaths. The
local allocator then excludes that pseudo. Split those real phases and inspect
its eligibility again. A later sample can also reserve an earlier global word
against the numerator; a separate local lets the allocator place that short sample
first. Assign a consumed mask result back to its real result variable when the
original masks in place, then check the removed temporary and hard-register
conflicts. Require the complete native gate; each split can change the other path.

An operation scope also changes register-class costs. A product can become a
local LO-only quantity and remain live through the next multiply. Reload can then
spill it to a stack home, even when the following arithmetic still uses the MFLO
temporary and no load from that home survives. Inspect preferred and alternate
classes, the hard-LO assignment and reload spills before attributing a larger
frame to address-taking. Preserve arithmetic and require the complete native gate.

In a sentinel loop, distinguish a loop-owned `break` from `return` before tracing
rotation. GCC 2.7.2 can rotate an exit to the loop's own end label; a return targets
the function epilogue. Duplicating the entry test can preserve a named address
calculation that CSE2 then forwards into a reduced loop cursor. The two quantities
need not coalesce, leaving an extra copy. When that pointer has no independent
consumer, direct record-relative dereferences can remove the duplicate quantity.
Check the chosen displacements, empty-table exit, allocation and both schedules,
then require the complete native gate.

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

Read `expr.c` for promoted-variable conversions and `combine.c`/`loop.c` for known
bits and induction rewrites. Predict which temporary survives and which instruction
changes. Verify that prediction in before/after RTL and a supported live comparison.
Do not infer exact allocator causality from matching scores, debug-register names
or source formulas without accounting for suggestions and interference. Keep flags
fixed; no automatic flag catalogs or compiler-variant batches.

When a halfword store/readback becomes an `andi`, inspect the stored value's
CSE quantity. Separate pending and sampled locals can still forward that value.
Reusing the consumed pending word for the next real slot read can end that
availability and restore the load. Preserve every memory event and check the
subtraction range before removing a narrowing conversion.

When strength reduction removes a real record-pointer capture, inspect GIV
replaceability in `.loop`. GCC 2.7.2 requires an unconditional definition or
all uses after it in one basic block. Capturing after an existing length guard
can fail that test and retain the cursor copy when uses cross blocks. Preserve
empty-record handling and inspect CSE2, allocation and the complete native gate.
Do not add a guard or consumer solely to preserve a copy.

A consumed definition before the loop can also prevent whole-GIV replacement:
GCC checks that the GIV definition is the register's first recorded reference. Reuse only
real phases, such as the table head and later selected record. Strength reduction
can still introduce a cursor-initialization copy across a guard. Placing the real
initialization after the existing guard can put its arithmetic and that copy in
one basic block, enabling combine to retarget the producer. Verify both stages,
iteration counts, terminal address arithmetic and the complete native gate.

When loop motion hoists a table base into an extra saved register, source
parentheses may leave the same canonical address tree. Trace the invariant in
`.loop`. A cursor that consumes the table base and selected-row address before
its later work-record phase can keep the base inside the loop. Check its actual
definitions and every later use before accepting the allocation change.

GCC 2.7.2 `make_regs_eqv` ranks equivalent pseudos by their whole first/last
UIDs. Reusing a raw address for a later value can make CSE prefer that address
for earlier loop accesses. Shortening it can instead leave a single-use
load/copy pair that `combine` folds into one load. Trace both passes. Neither
result justifies adding a consumer, access or unrelated value phase to keep
the copy.
The longer-lived equivalent pseudo becomes canonical only when its first or last
reference lies outside the current CSE scan range. GCC 2.7.2 ignores `LOOP_END`
in the second pass and can scan a larger path, leaving both references inside
and restoring the older representative. Compare the `Processing block` ranges
and first/last UIDs in both dumps. Block skipping can cross a branch around NEG
without invalidating an unchanged pointer equivalence.

Use the reference bounds scanned before each CSE pass. CSE can introduce later
consumers without refreshing those bounds. A reused pseudo may then become
canonical and acquire a later call argument, extending its lifetime across a
call. Check later call arguments before assuming the phase ends at its first call.

For a promoted narrow read, track its `QI` or `HI` memory value separately
from the `SI` result. With `flag_force_mem`, overwriting the promoted index
can leave the narrow memory equivalence available. Moving a later read before
the intervening store can then merge the samples. Verify invalidation of the
memory representative in both CSE passes; a later combine fold cannot undo
earlier sharing.

An intervening word or halfword store need not invalidate a fixed scalar read.
GCC 2.7.2 CSE classifies a varying `PLUS` address like a struct access when
deciding which memory values to invalidate. Clearing `MEM_IN_STRUCT` alone
does not change that rule. Preserve known members; hiding their address or
adding volatility is not a repair.

Prove a scratch-record view from original accesses for each phase. A member read
can lose its CSE equivalence after intervening stores where a fixed scalar read
survives. Do not infer a permanent record from adjacent fields. If a new base copy
survives, trace whether one pointer serves the real phase while independent
accesses retain their original address forms. Check both CSE passes, sample order,
relocation pairs, frame and the complete native body.

Recheck those lifetimes before CSE2. The driver rescans register references
after loop and jump optimization. A later phase canonicalized away during
the first CSE no longer extends the pseudo for the second pass. Check
adjacent-copy reversal when the load moves into the retained quantity.
Use RTL arm order for this comparison. The first jump pass can invert a
two-return conditional and exchange its arms before CSE, making the later
source return an earlier reference.

An intervening real instruction can prevent adjacent producer retargeting
without preserving the copy. CSE can replace every copied use with the
equivalent source, leaving an unused SET in `.cse2` that flow deletes before
combine. Trace the consumers and `.flow` before assigning the removal to combine.

A consumed source can take a real helper answer or later sample before its
snapshot is used. Early dead-CSE counts uses across the whole pseudo; later
cleanup can remove the phase after it has preserved the copy. Canonical
selection also compares last references against the scan boundary. A shorter
scan can promote the snapshot, forward earlier consumers and remove interference
while the copy SET survives. Later real result or Boolean phases can keep the
original carrier live beyond snapshot consumers and prevent that promotion.
Verify actual consumers in both CSE passes, global conflicts and the pass that
removes each phase; require no extra operations.

Preserving a handoff can require two real value changes. An operand overwrite
between producer and capture can block moving the producer. Overwriting the
producer's result between capture and consumer can block forwarding that result.
Use only consumed value phases and verify both overwrites survive CSE. Inspect
deaths, register classes and emitted lowword extraction. A surviving wide carrier
does not establish correct narrowing.

After CSE preserves the copy, recheck deaths and allocation. Several real
phases can exclude local allocation and change global priority, conflicts and
preferences. Inspect the complete register web before a native probe.

A shared return join can preserve a helper-answer phase that combine would
fold into a same-block return mask. A surviving snapshot can still become a
self-copy after allocation. GCC 2.7.2 `expand_preferences` merges preferences
between nonconflicting quantities when one dies as the other is set. Check
source deaths, destination births and full conflict sets before expecting
a separate handoff.

When CSE removes a copy into an increment result, capture the existing predicate
before that copy. An earlier real sample of the same field can preserve the result
quantity through CSE2. Keep the predicate and copy after the preceding publication
operation's END, where first CSE would otherwise drop the comparison equivalence.
Include only the operation's real inputs. Check both scheduling passes, reference
thresholds, conflicts and the complete native output. A preserved copy alone does
not establish a gain.

If the first initialization store is distinct from later reduction stores,
let it consume the loaded address before capturing the retained loop cursor.
That real consumer can preserve the load/copy pair through combine. Inspect
later jump optimization for store merging and verify every executed access
and post-loop reload.

### Signed division expansion

When division arithmetic and allocation agree but the linked body lacks the
original `break 7` and `break 6` checks, compare compiler assembly with linked
output and trace the effective assembler settings. Maspsx `--expand-div` can
account for the nine missing check words and resulting branch offsets without
a C change. Matching keeps the owning profile fixed; an assembler-profile
repair needs explicit authority, both pipeline suites in their required order,
and complete live comparisons for every affected function. When only one object
lacks the checks, scope the repair to that object's own `-Wa,--expand-div` entry in
`config/compiler/object-flags.cmake`; the lane requests it and the parent edits the
shared config. Re-gate after the object rebuilds, because a cached object still
measures the old expansion.

### Boolean return expansion

Trace both jump passes when literal return arms become Boolean arithmetic. In
GCC 2.7.2, a real shared success exit can prevent the first pass from hoisting a
literal out of a local diamond. The later pass can still merge a final zero
assignment with an earlier zero followed by a jump. A label with multiple
predecessors does not prevent that merge. Share only real outcome exits; check
whether the duplicate disappears, both guard polarities survive and delay-slot
reorganization preserves the complete result.

Where two independent table tests feed one boolean result and the original
branches to a shared zero exit, keep each test's mask in its own comparison and
share only that zero exit. Sharing the success path shrinks the body and drifts
the guard target; the independent tests with one shared zero exit restore that
target and remove the materialised `sltu` result. This closed a retained partial
only on the stronger rung.

If the last equality folds to `xor`/`sltiu` and a failure branch lands one
word past the expected epilogue target, try `if (a && b && c) return 1;`
followed by `return 0;`. Combined failure tests kept the extra word; a shared
failure label restored size but not the match.

For join-spanning booleans or extra return copies, inspect initial RTL before
blaming CSE or allocation.

A narrow cast around a comparison need not create a narrow result phase. GCC
2.7.2 `convert.c` changes the comparison's type directly; assigning it to a word
local changes it back before expansion. Trace the assignment type and
`do_store_flag` target before predicting an anonymous temporary or preference.

Trace a boolean's RTL mode through branch combination. GCC 2.7.2 can rewrite
integer-mode `EQ(result, 0)` for a known zero/one result as `XOR(result, 1)`.
That later canonicalization can undo an earlier comparison simplification and
leave a condition the branch pattern rejects. Follow the transformation through
backend recognition before predicting that an inversion disappears.

GCC 2.7.2 searches before a branch for a delay-slot instruction before
eagerly scanning its arms. A real result assignment before the branch can
therefore determine the fill before fall-through work is considered. A target
zero inside a jump-delay sequence can still be stolen. Check shared labels,
known bits, return conversions and allocation. At a shared narrow return,
multiple zero definitions alone can leave known bits unknown. A real comparison
definition can establish 0/1 bounds. Require the complete native gate and add no
artificial definition.

An early return graph can still change during delay-slot reorganization. If a
constant return value is unused on the other path because a later call overwrites
the return register, GCC 2.7.2 can move it into the guard's delay slot and invert
the branch around an unconditional jump. Compare `.sched2` with `.dbr` before
trying another spelling of the same guard graph. Early branch agreement alone
does not establish the final return layout.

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
3. Measure with `$bof3-harness lift sweep`; require complete live byte equality and owning
   review. Restore neutral/regressive forms. Keep the conclusion profile-specific,
   not recovered source spelling or a universal CSE/allocation rule. Add no pins,
   dummy work or accesses.

Where guards share a rejecting outcome, literal zero/one returns can let GCC
2.7.2 hoist the default zero SET before the guard chain. A computed comparison
arm can fail the required single-SET shape. Trace the resulting hard-return-register
interference through allocation.

For promoted byte operands, XOR order can first reverse during combine's
complex-before-primitive substitution, even when initial RTL and both CSE passes
retain source order. Swapping the operands of `==` or `!=` between already
evaluated scalar locals can change this order. Preserve memory-read order and
require the complete native gate.

For a narrow boolean return, keep a word local whose only definitions are zero
and the final comparison. Reusing it for arithmetic can preserve a narrowing mask
or add a return copy. A separate arithmetic local can still share the return
register when their intervals do not overlap. Check both expansion and allocation
before changing the return declaration.

If that flag still misses the return register, trace hard-register conflicts from
other value phases. Reusing real guard samples and comparison results can remove
short-lived temporaries that occupy the preferred register. Splitting an inline
field load from its subtraction can remove one such conflict. Preserve each read
and calculation; require the whole-function gate rather than treating the desired
register assignment as acceptance.

### Guard scheduling and value reuse

Use when guard loads/tests and a product/store chain have correct operations but
wrong order. Keep compiler/flags fixed; prove the first divergent pass.

1. In GCC 2.7.2 `sched.c`, inspect `birthing_insn_p` and `adjust_priority`.
   Before reload, a live destination with `reg_n_sets[i] == 1` can receive
   `max_priority` when `n_deaths == 0`. Scheduling runs backwards: a boosted
   guard can land late in forward order. Check adjusted ready-list priorities,
   not raw priorities alone.
2. Test count-to-boolean reuse with two real consumers:

   ```c
   count_or_ready = stage[2];
   count_or_ready = i < count_or_ready;
   ```

   Use the result as the guard; repeat at the original latch. Preserve guard
   reads, paths and call/store order, including `continue` paths. Confirm both
   definitions survive optimization and remove the observed boost. Count them
   immediately before scheduling. A narrow final update can survive CSE as a
   named assignment while its consumer already reads the word temporary.
   Combine then removes the unused capture, leaving the scheduling boost.
   Dummy assignments, duplicate reads and invented dependencies remain forbidden.
3. Separate scheduling from allocation. Correct order can still use wrong
   registers. Trace `.lreg`/`.greg`, block-local versus global allocation,
   suggestions and conflicts. After consumption, test a sample local reused for
   a real loop-scale operand; a shared sample-result local may instead force
   both results into one wrong register. Every value needs a genuine consumer.
4. Bind before/after dumps to source hashes. Verify predicted order and register
   changes, then full function/readonly bytes through `$bof3-harness lift sweep`, live gate
   and independent review. Freeze the candidate during review. This lever is
   profile-specific evidence, not a universal spelling or proof of original C.

When a guard skips a loop's offset setup, bind the loop-invariant step and count to
locals before the guarded offset initialization. Moving only the offset
initialization under the guard left one instruction short; capturing those values
before the guard closed a retained partial on the stronger rung.

When a shared phase local restores a loop's frame but leaves a loop-invariant
literal's load at a later index, define the loop counter ahead of that phase and
size the shared local to its real quantity: narrow for a narrow scaled offset, word
for a sample. Phase sharing, counter position and the shared local's width closed
three separate residuals in one retained partial; phase sharing restored the frame,
counter-first fixed the literal index, and the matching width closed the remaining
registers. The partial reached exact only with all three on the stronger rung.

### CSE lifetimes and commutative targets

Use for an early saved-argument copy or a persistent commutative operand swap.
Keep owning settings fixed; inspect that compiler version, recipe and patches.
Nearby-version source supports a hypothesis, not owning-compiler proof.

For an inline indexed address, inspect initial RTL before blaming CSE. GCC 2.7.2
`expr.c` can expand multiplication under `EXPAND_SUM` but emit a shift separately.
Equivalent power-of-two indices can therefore start with opposite `PLUS` operands.
Prove the promoted index range and inspect the complete output before retention.
When the first difference is a mask destination or a shift that lands after the
symbol's low-part add, keep the fixed base in its own word local, widen the masked
column, shift it, then add the shifted value into that base in place. Folding base,
mask and scale into one indexed lvalue lets the shift follow the symbol add and
trades the mask register; pointer locals measured worse. The separated form closed
a retained partial only after those three changes composed on the stronger rung.

If a shared record stride forces an early argument copy across conditional field
accesses, recompute `record * stride` inside each field's offset scope. Separate
scopes alone kept the copy; per-field multiplication removed it on the stronger rung.

If both axis biases and the next call's argument setup differ, check for fresh
halfword loads between lookup and linking. On the stronger rung, scoping each
`s16` origin to its axis lookup and using separate link locals restored all three.

1. For entry copies, trace `cse.c::make_regs_eqv` and `canon_reg`, then scheduler
   and allocator output. GCC 2.6.3 can prefer an equivalent pseudo whose lifetime
   extends further beyond the block. After the argument's final consumer, test
   reusing the formal for a later real index or control value, beyond the saved
   copy's last use. Preserve the saved value, ABI, signed indexing and conversions
   on every path. Confirm canonicalization and call-delay placement in RTL;
   source assignment order alone does not establish the cause.
2. For operand swaps, inspect `optabs.c::expand_binop`. GCC 2.6.3 can swap
   commutative operands when `target == op1`; reversing source operands alone
   can normalize back. Test a distinct genuine result before consuming it:

   ```c
   product = channel * fade;
   fade = product;
   ```

   Preserve signedness, product range, shifts and rounding. Keep both assignments
   only when the product and copied value have real consumers. Confirm RTL avoids
   the swap and allocation coalesces the copy without extra instructions. Byte
   equality alone does not justify an unsigned product or changed narrowing. Two sums
   in one body each need their own destination: splitting only the first or only the
   second measured 75 of 76 with that swap still open, and the two splits matched
   only with the index expression written inline; a named index local beside them
   let the loads hoist into the delay slots, six instructions worse and eight bytes
   short. Source-operand reversals, offset locals, in-place arithmetic and cast
   spellings measured neutral at the same count, so the destinations and the inline
   index are the shape.
   Pointer addition can canonicalize the base first even when the source writes
   the offset first. For a proven 32-bit PSX address calculation, an explicit
   word-address expression can retain the original operand order. Verify the
   pointer round trip, offset bounds and both RTL operands. Keep the evidenced
   base and do not claim the cast is portable.
3. Measure each predicted effect and their interaction through `$bof3-harness lift sweep`.
   Bind dumps to source hashes; inspect the complete register web and memory
   events. Require full function/readonly bytes, live gate and independent review;
   freeze during review. Treat success as profile-specific, not original-source
   recovery or permission to add dummy uses, aliases, pins or barriers.

### Narrow load sharing and real value reuse

Use for `lh` plus `lhu` from one address where original uses one signed load and
a register copy, often in a branch delay slot. Keep declarations and flags fixed.

1. Bind `.cse`/`.combine`/`.lreg`/`.greg` to source/compiler hashes. Trace narrow
   `HI` value, signed `SI` consumer and all later definitions. GCC 2.7.2
   `combine.c::try_combine` can split a narrow-load/sign-extension `PARALLEL` into
   signed load plus copy. Its `reg_nonzero_bits` guard rejects a narrow destination
   assumed zero-extended. Later definitions can change this global fact despite
   nonoverlapping runtime lifetimes.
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

   This replaces `records[*selected].status &= ~0x10`, not an extra operation.
   For unsigned `u8` on the 32-bit target, the promoted complement ranges from
   -256 through -1 and fits `s16`; `~(~status | mask)` equals `status & ~mask`.
   Re-prove widths, promotions and narrowing for other fields/masks. Evaluate the
   original index once; preserve status read/store and ordering. Require the old
   value dead on every incoming path and a definition before every later use.
3. Subtraction-result reuse can clear duplicate loads but tie output to the input
   register. Constants/booleans/masks may fold away without changing known bits.
   Word promotion can remove internal `USE`s and change frame size; trace
   [orphan slots](#orphan-stack-slots), never pad. Identical emitted forms share one
   optimizer class; retry only with changed compiler evidence.
4. Use `$bof3-harness lift sweep`; require predicted load/copy change and inspect full frame,
   CFG, register web and memory events. Confirm current dumps before causal claims;
   a compiler rule plus exact bytes does not prove every intermediate fact. Finish
   with live whole-function byte gate and required semantic review. No dummy
   complements, discarded values, duplicate accesses, new volatility, pins or
   barriers. Treat as profile-specific hypothesis, not preferred spelling or
   recovered original source.

## Runtime evidence

Use `psx-rizin` for original call/access questions and `psx-emulator` for a bounded
behavior question. Define inputs, selected PCs or writes, stop and coverage before
execution. Natural observations and host-directed calls are different evidence.
For controlled calls, verify original overlay/helper residency, code identities,
register/stack setup and every host edit. Compare original and candidate from the
same supplied state. Keep proprietary captures local.

Check maintained receipts and current/staged input hashes. Version scripts before
changing them; an old receipt with a changed original script path is historical
staged-script evidence, not a current-input pass. Exec snapshots are pre-instruction
observations. Compare actual arguments, helper returns, memory events and outputs;
classify code, saved-return stack, timing and device differences separately.
A passed mission, sampled equality or narrower argument range cannot replace full
source-domain reasoning or live byte equality. Runtime can expose wrong behavior
labels; it does not prove an allocator explanation.

## Storage and analysis context

Pad/layout checks include real field offsets, size, BSS order, GP reach and following
symbols. Prefer owning explicit padding symbol, not universal macro. COMMON may
reorder by name. Prove the owning storage declaration and linker placement under
the attached profile; a layout discrepancy grants no flag changes. Shared
strings/tables need existing extern ownership, not phantom local static `.rodata`.
A count-prefixed row list that continues a count at +1 spells its rows as a
one-element array member (`u8 count; Row rows[1];`), the C89 way to keep the rows'
offset a folded displacement.

Separate Splat code/read-only jump-table objects can obscure m2c flow. Inspect label
resolution through owning generated-layout tooling; no handwritten assembly workaround
or unreviewed boundary change. m2ctx needs declarations/types/prototypes/macros/helpers,
not unrelated bodies/static data that shift rodata. GNU assembler GTE spelling may
use exact `.word` only in generated/SDK assembly, never C matching technique.

A reviewed manifest placement row is comparison-link evidence only: payload address
comes from the generated `linker.ld`, which can still group `.rodata` per segment, so
when a compiler-emitted table sits inside a `bin` span, check the generated placement
with the parent instead of reading payload placement from the row. A switch jump table
the original placed in leading table data is the case that row is for: write
`[[matching.section_placements]]` with the function, the section, the original's own
address and the table size, and the comparator lowers only that section's alignment to
the largest power of two dividing that address before it compares the emitted table
against the payload words. With the row the gate read every case word in its original
slot, including the slots no case owns. Recognise that case before the first gate: a
switch whose build reaches the original `.text` size at a short instruction count,
first difference the `lui` that forms the table base, is the missing row and not arm
spelling, because the emitted table sits at another section address and its words
compare as instructions. The row also clears a first difference on the `lw` that loads
a case word, its offset naming the other table address, with `.text` size already equal
and no arm change. Declaring the row in the same edit as the C measured exact on
the first gate; the same body without it measured short of count on that `lui` until
the row existed. When that base `lui` is the first difference and an arm length is
also wrong, add the row before shaping any arm: the base mismatch cascades every
branch displacement, and only with the row present does the arm residual collapse
into one attributable hunk. The row's check compares the emitted table words against the payload, so it also refuses while an arm block still differs, and that refusal is arm residual rather than a wrong address or size: put the row back once the arms measure equal, where the restored row closed the last four instructions of a body already at the original size.

Read the effective address of a dense symbol load, not the printed base. A
`lui at,0x8015` with the displacement `0x930C` resolves to `0x8014930C` because the
displacement is sign-extended, while `0x8015930C` would need the base `0x8016`. The
same displacement therefore appears under two different bases, and a misnamed symbol
still builds and links; the map and binding addresses are what settle it. A dispatched
handler table follows that rule too: bind the symbol at the word its scaled index is
added to, which can be an entry inside a longer in-image pointer run rather than the
run's first word. Two exact dispatchers of one overlay differed only in that table
immediate, so a run base is not automatically the table symbol. If the indexed word
already has a reviewed data-row name, use that name for the extern rather than
adding a second map binding. Recheck this address in the receiving payload; a donor
may index the run's first word while this member indexes an interior word. A run can also cross
a reviewed data-row boundary; that is no reason to split or extend a row, so declare
the extern at the indexed word and leave both rows as reviewed. A word the body
stores as a value binds the same way: take the
address of that interior word and leave the row whole, since a published address
needs no row boundary. An indexed record view over such an interior base puts the
accessed field at the base's own element offset: declare it at element offset 0 when
the symbol already
names where the loop's access starts. Folding the displacement into the declared
field adds it again, measured as the `addiu` that builds the element address larger
by exactly that displacement while size stayed equal.

Verify each claimed handler-table entry against original words and its resolved code
owner. A packed literal after local handler pointers does not become another handler
just because it shares their data block. Tables can also contain external pointers or
null sentinels; consumers, not payload range alone, establish their extent.

A Splat `asm` span is not automatically code. Disassemble the span against the target
binary before treating it as a lift target:
`bin/objdump -D -b binary -m mips:isa32 -EL --adjust-vma=<segment va>
--start-address=<lo> --stop-address=<hi> out/binaries/<target>.bin`. Text and table
spans disassemble as `.word` runs or implausible instructions and belong to a data or
rodata segment change instead. Measure span sizes from the segment list rather than
assuming a symbol name marks a function start: one `asm` span can hold several
functions, and its first entry can begin mid-function.

An address whose only in-image references are words of a code-pointer run has no
`jal` caller; that is the dispatch shape, not missing evidence. Read its prototype
off the code that consumes the run - the argument registers it fills and whether it
reads the result - because the body can ignore arguments its caller still passes.
The store that publishes a code address reads the same way from the other side: bind
the slot at the type its indirect call consumes and cast each stored callee whose own
prototype differs; a slot whose call passes an index or discards a result needs no
wrapper and no per-callee slot type.
An entry with no in-image reference at all is ordinary in an overlay, which is
entered from outside its payload: its prologue and return paths prove the boundary,
so a missing `jal` or table word is no reason to hold the lift. A verified area descriptor can hold an entry pointer beside its textbin pointer
and handler-table base. That registration supports the entry role, but does not
prove a caller or argument contract. Keep argument roles structural until a
consumer establishes them.

When several dispatchers share one run, the word order names the caller. Number the
entries from the run base, then compare each candidate dispatcher's base entry with
the entry holding the function's own address: only a base at or below that entry can
reach it, because a dispatcher indexes forward from its base. Narrow that set by the
indices each reader actually uses: a reader whose only
access is the base word, with no scaled index, reaches that one entry, so its base
below the entry proves nothing. One surviving candidate is the caller, so no `jal`
search is owed. A run word no reader's index range reaches is still that run's
handler: when the only consumer's index comes from a bounded or clamped value, the
entry keeps the role its table position gives it and its argument roles stay
structural, so read those and stop instead of searching for a caller.

## Failure and capture

Compile failure is not diff or exhaustion. Compare known same-target function to
separate candidate from workspace/toolchain failure. Preserve last verified diff;
regenerate compile database when selected source settings are missing or stale.
Known sandbox i386 failure uses native-execution route, never C/flag churn.

Record reviewed reusable residual class, decisive clean-C shape, before/after and
eligibility in this skill's references through authorized writer. Function-specific
selectors/scores stay mission evidence; source retains required metadata and rationale
for opaque clean-C shapes, not campaign journal. Partial evidence is not universal
rule. Reviewer proposes wording; approval precedes durable rule promotion.
