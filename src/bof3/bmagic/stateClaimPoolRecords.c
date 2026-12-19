#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell at each access group
 * (lui $vN,0x1F80 / lw $vN,0x44($vN)), because a store through the loaded
 * pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Record pool of this overlay at 0x801F050C: 48 records of stride 0x78 that
 * resourceClaimFreeRecord claims from. The original reaches each stamped field
 * through its own flat symbol - lui $at,%hi(SYM), addu $at,$at,offset, store
 * %lo(SYM)($at) - with the scaled index in one register shared by every access,
 * so every addressed field keeps its own address-anchored name. These rows
 * arrive from this target's generated undefined_syms_auto.txt. */
extern u8 D_801F050C[]; /* @source 0x801F050C @kind data */
extern u8 D_801F050D[]; /* @source 0x801F050D @kind data */
extern u8 D_801F050E[]; /* @source 0x801F050E @kind data */
extern u8 D_801F0517[]; /* @source 0x801F0517 @kind data */
extern u8 D_801F0580[]; /* @source 0x801F0580 @kind data */

/* This overlay's pool allocator at 0x801F046C, defined in
 * src/bof3/bmagic/resourceClaimFreeRecord3.c: it returns the index of the first
 * record whose flags byte has bit 0 clear and sets that bit, or 0xFF when every
 * record is taken. */
extern u8 resourceClaimFreeRecord(void); /* @source 0x801F046C @kind function */

/* Shared main-executable helper at 0x8015D71C, called once after the claim
 * loop with the selector 0x100. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C @kind function */

/* @source 0x801EEF68
 * @behavior Work-byte-1 handler entry 1 of the fifteen-entry handler-pointer
 *           run based at 0x801F04D0: the word at 0x801F04D4 is the only word in
 *           this payload that holds this address, so no jal names this body and
 *           the table row proves the entry boundary and the no-argument ABI. It
 *           clears work-object byte 9 and byte 0xB through the pointer cell at
 *           0x1F800044, each clear materialising the cell again. It then runs
 *           three claim passes: each calls this overlay's pool allocator at
 *           0x801F046C, masks the returned index to a byte and skips the pass
 *           when the index is 0xFF. For a claimed record it scales the index by
 *           the 0x78-byte record stride and, through the per-field flat symbols
 *           D_801F050C, D_801F050D, D_801F050E, D_801F0517 and D_801F0580,
 *           reads the flags byte at +0, stores the unsigned zero test of the
 *           loop ordinal into +0x01, clears +0x02, stores the loop ordinal into
 *           +0x0B, stores the flags byte OR 0x41 back to +0, publishes the work
 *           pointer read from 0x1F800044 into the word at +0x74 over a second
 *           cell read, and increments work-object byte 0xB through that reloaded
 *           pointer. After the loop it calls the shared main-executable helper
 *           at 0x8015D71C with selector 0x100 and increments work-object byte 2
 *           through its own cell read. Takes no arguments, returns nothing, and
 *           the 0x20-byte frame keeps $ra at 0x18, $s1 at 0x14 and $s0 at 0x10
 *           across the call; the 0xFF sentinel lives in $s1 and the loop
 *           counter in $s0. Work-object bytes and pool fields stay
 *           offset-anchored. Entry order, statement order, operand forms and
 *           declaration style follow the exact sibling queuePoolRecords of
 *           emi/bmagic/magic225/03 (0x801EEE8C), whose loop differs in its claim
 *           count and per-record stamps while keeping the same stride, the same
 *           two cell reload groups and the same work byte 0xB increment.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClaimPoolRecords(void) {
  u8 *published;
  u8 *queued;
  u8 index;
  u8 flags;
  u8 i;
  u32 offset;

  g_battle_work[9] = 0;
  g_battle_work[0xB] = 0;
  for (i = 0; i < 3; i++) {
    index = resourceClaimFreeRecord();
    if (index == 0xFF) {
      continue;
    }
    offset = index * 0x78;
    published = g_battle_work;
    flags = D_801F050C[offset];
    D_801F050D[offset] = i != 0;
    D_801F050E[offset] = 0;
    D_801F0517[offset] = i;
    D_801F050C[offset] = flags | 0x41;
    queued = g_battle_work;
    *(u32 *)&D_801F0580[offset] = (u32)published;
    queued[0xB]++;
  }
  requestResourceSelector(0x100);
  g_battle_work[2]++;
}
