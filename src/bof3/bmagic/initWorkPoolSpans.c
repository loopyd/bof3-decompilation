#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other lifts of this overlay declare it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Record pool based at 0x801F03BC inside this overlay image: 32 records of
 * 0x78-byte stride, the pool resourceClaimFreeRecord scans. This body clears
 * bytes 0x00, 0x01 and 0x02 of every record; the original reaches each field
 * as `lui $at,%hi(ADDR)` plus `addu $at,$at,index*0x78` and one shared scaled
 * index register, so every addressed field keeps its own flat symbol. */
extern u8 D_801F03BC[]; /* @source 0x801F03BC @kind data */
extern u8 D_801F03BD[]; /* @source 0x801F03BD @kind data */
extern u8 D_801F03BE[]; /* @source 0x801F03BE @kind data */

/* Action-slot pool at 0x801EC330 in main-executable RAM, whose 0x78-byte stride
 * the claimed slot index scales: the state byte at +0x01 and the word +0x74
 * that holds the published work pointer. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-executable helpers. 0x800AFD9C is the no-argument helper the
 * sibling lifts initWorkSlotTables and stateResetSlotsTables call first, and
 * 0x801E590C is the slot allocator those siblings name claimFreeActionSlot;
 * 0x8015D71C is the one-code helper they invoke with 0x100, here with 0x101. */
extern void func_800AFD9C(void); /* @source 0x800AFD9C */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EED28
 * @behavior Work-byte-1 state 0 of this overlay: entry 0 of the four-word code
 *           pointer run at 0x801EEC04 (0x801EED28, 0x801EEE8C, 0x801EEF8C,
 *           0x801EF278) that the dispatcher at 0x801EEC14 copies into its own
 *           frame and calls through work-object byte 1, so no jal word in the
 *           payload names this span. It first clears the first three bytes of
 *           all 32 records of the pool at 0x801F03BC, computing the record
 *           offset as the recorded counter times 0x78. It then calls the pinned
 *           helper func_800AFD9C with no arguments, clears work byte 0xB, seeds
 *           work byte 9 with 0x18 through a second cell read and increments work
 *           byte 1 so the dispatcher moves to entry 1. It claims one action slot
 *           through 0x801E590C with class 1 and mode 0x65, scales the
 *           zero-extended returned byte by the 0x78-byte slot stride without
 *           testing a failure code, stamps slot byte 0x01 with zero and
 *           publishes the work-object pointer into slot word 0x74 over a second
 *           cell read, and counts the claim in work byte 0xB. It then rewrites
 *           two halfword spans in one loop of 256 halfwords: 0x80033C00 into
 *           0x80037C00 and 0x80036C00 into 0x8003AC00, each copied unchanged.
 *           Finally it raises the flag byte at 0x80145988 to 1 and calls
 *           0x8015D71C with the selector 0x101. Takes no arguments, returns
 *           nothing and writes no other state. The 0x18-byte frame keeps only
 *           $ra at 0x10 across the three calls.
 *           Representation notes: the pool clear with the record offset spelled
 *           inline in all three subscripts measured 60 of 89 instructions and
 *           368 bytes, because the compiler hoisted the three flat symbols into
 *           registers and moved the stores ahead of the loop test; keeping the
 *           offset in its own local measured 83 of 89 and 356 bytes because the
 *           three `lui $at` address sequences then stay per store. Direct
 *           `g_battle_work[...]` accesses for the work-byte group measured 86
 *           of 89, and additionally zeroing the span counter right after the
 *           claim call measured 89 of 89 and 356 of 356 bytes, which is this
 *           candidate.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initWorkPoolSpans(void) {
  u8 *published;
  u8 *queued;
  u16 *source;
  u16 *target;
  u16 *source2;
  u16 *target2;
  u32 slot;
  u32 slotOffset;
  u32 poolOffset;
  u16 count;

  for (count = 0; count < 0x20; count++) {
    poolOffset = count * 0x78;
    D_801F03BC[poolOffset] = 0;
    D_801F03BD[poolOffset] = 0;
    D_801F03BE[poolOffset] = 0;
  }

  func_800AFD9C();
  g_battle_work[0xB] = 0;
  g_battle_work[9] = 0x18;
  g_battle_work[1]++;

  slot = (u8)func_801E590C(1u, 0x65u);
  count = 0;
  slotOffset = slot * 0x78;
  published = g_battle_work;
  D_801EC331[slotOffset] = 0;
  queued = g_battle_work;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
  queued[0xB]++;

  target = (u16 *)0x80037C00;
  source = (u16 *)0x80033C00;
  target2 = (u16 *)0x8003AC00;
  source2 = (u16 *)0x80036C00;
  for (; count < 0x100; count++) {
    target[count] = source[count];
    target2[count] = source2[count];
  }
  *(u8 *)0x80145988 = 1;
  requestResourceSelector(0x101);
}
