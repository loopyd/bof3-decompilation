#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map as g_battle_work. The original re-reads the cell with a fresh lui / lw
 * pair for each access group because the stores it makes through the loaded
 * pointer may alter the cell itself. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM outside this overlay image,
 * bound by the generated undefined-symbol map. Byte 8 and words 0x34, 0x38 and
 * 0x3C are copied into the work object, and the cell is re-read between the
 * byte group and the word group because the byte store may alias it. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Record pool of this overlay at 0x801EFC60: 64 records of stride 0x78 that
 * resourceClaimFreeRecord scans. The original reaches each field through its
 * own flat symbol - lui $at,%hi(ADDR), addu $at,$at,offset, then the store or
 * load with %lo(ADDR)($at) - so every addressed byte keeps its own anchored
 * name: the flags byte at +0x00, the bytes at +0x01 and +0x02 the head sweep
 * clears, the word at +0x74 that receives the work pointer, and the claim
 * counter at +0x0B. */
extern u8 D_801EFC60[]; /* @source 0x801EFC60 @kind data */
extern u8 D_801EFC61[]; /* @source 0x801EFC61 @kind data */
extern u8 D_801EFC62[]; /* @source 0x801EFC62 @kind data */
extern u8 D_801EFC69[]; /* @source 0x801EFC69 @kind data */
extern u8 D_801EFC6B[]; /* @source 0x801EFC6B @kind data */
extern u8 D_801EFCD4[]; /* @source 0x801EFCD4 @kind data */

/* Action-slot pool at 0x801EC330 in main-executable RAM, scaled by the
 * 0x78-byte slot stride. This body clears the slot byte at +0x01 and publishes
 * the work pointer into the slot word at +0x74 through its own flat symbol. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-RAM byte at 0x80145988, stored as one through its own lui / sb
 * pair at the end of the step. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Action-slot allocator of the shared main executable at 0x801E590C, called
 * with class 1 and mode 0x63; this body truncates the answer to a byte and
 * never tests a failure code. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable helper at 0x8015D71C, called once with the selector
 * 0x100 after the table copy. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* This overlay's pool allocator at 0x801EFB78, lifted exact as
 * resourceClaimFreeRecord: it returns the index of the first record whose
 * flags byte has bit 0 clear and sets that bit, or 0xFF when the pool is full. */
extern u8 resourceClaimFreeRecord(void); /* @source 0x801EFB78 */

/* PsyQ libc random source at 0x8017E3D4, whose low four bits seed the byte at
 * +0x09 of every claimed record. */
extern int rand(void);

/* @source 0x801EED18
 * @behavior Work byte 1 state 0 of this overlay: word 0 of the leading
 *           three-word code-pointer run at 0x801EEC04 that the entry at
 *           0x801EEC10 copies into its frame and calls through work-object
 *           byte 1, so no jal in the payload names this span. It first clears
 *           bytes 0x00, 0x01 and 0x02 of all 64 records of the pool at
 *           0x801EFC60, computing each record offset as the recorded counter
 *           times 0x78. It then publishes the work object from the scratchpad
 *           cell 0x1F800044: copies byte 8 of the battle record reached through
 *           0x801EB4E0 into work byte 8, copies record words 0x34, 0x38 and
 *           0x3C into the same work words, seeds work byte 9 with 8, clears
 *           work byte 0x0B after a second cell read and increments work byte 1
 *           so the dispatcher moves to entry 1. It claims one action slot
 *           through 0x801E590C with class 1 and mode 0x63, truncates the
 *           returned byte and scales it by the 0x78-byte stride without a
 *           failure test, clears slot byte 0x01, publishes the scratchpad work
 *           pointer read from 0x1F800044 into slot word 0x74 over a second cell
 *           read, and counts that claim in work byte 0x0B. Next it runs 48
 *           iterations that each claim one record through resourceClaimFreeRecord
 *           and skip a 0xFF answer; for every claimed record it clears record
 *           byte 0x01, stamps the iteration counter into record byte 0x0B,
 *           publishes the work pointer read from 0x1F800044 into record word
 *           0x74, stamps ((counter >> 3) << 4) + (rand() & 0xF) + 1 into
 *           record byte 0x09, and counts the claim in work byte 0x0B through a
 *           fresh cell read. It then fills two sixteen-entry halfword rows of
 *           the table at 0x8003AC00: entries 1 through 15 of row 0 and of row
 *           1 at 0x8003AC20 take the matching halfwords of 0x80036C00 and
 *           0x80036C20 with bit 15 set, entry 0 of both rows is cleared, and
 *           the shared byte 0x80145988 is set to 1. Finally it calls
 *           0x8015D71C with selector 0x100. The 0x20-byte frame keeps $ra at
 *           0x1C, $s2 at 0x18, $s1 at 0x14 and $s0 at 0x10 across the calls.
 *           Takes no arguments and returns nothing. The roles of the pool
 *           fields beyond the published pointer and of the counter stamps are
 *           not established, so they stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInitRecordPool(void) {
  u8 *published;
  u8 *queued;
  u8 *source;
  u8 *work;
  u8 *next;
  u8 *loopWork;
  u16 *dst;
  u16 *src;
  u32 value;
  u32 slot;
  u32 count;
  u32 slotOffset;
  u32 offset;

  for (count = 0; count < 0x40; count++) {
    offset = count * 0x78;
    D_801EFC60[offset] = 0;
    D_801EFC61[offset] = 0;
    D_801EFC62[offset] = 0;
  }
  g_battle_work[8] = battleCurrentLocalWork[8];
  source = battleCurrentLocalWork;
  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(source + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(source + 0x38);
  value = *(u32 *)(source + 0x3C);
  work[9] = 8;
  next = g_battle_work;
  *(u32 *)(work + 0x3C) = value;
  next[0xB] = 0;
  g_battle_work[1]++;
  slot = (u8)func_801E590C(1u, 0x63u);
  slotOffset = slot * 0x78;
  published = g_battle_work;
  D_801EC331[slotOffset] = 0;
  queued = g_battle_work;
  count = 0;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
  queued[0xB]++;
  for (; count < 0x30; count++) {
    slot = resourceClaimFreeRecord();
    if (slot != 0xFF) {
      offset = slot * 0x78;
      loopWork = g_battle_work;
      D_801EFC61[offset] = 0;
      D_801EFC6B[offset] = count;
      *(u32 *)&D_801EFCD4[offset] = (u32)loopWork;
      D_801EFC69[offset] = ((count >> 3) << 4) + (rand() & 0xF) + 1;
      g_battle_work[0xB]++;
    }
  }
  count = 1;
  dst = (u16 *)0x8003AC02;
  src = (u16 *)0x80036C02;
  for (; count < 0x10; count++) {
    dst[0] = src[0] | 0x8000;
    dst[0x10] = src[0x10] | 0x8000;
    src++;
    dst++;
  }
  PSX_PTR(u16, 0x8003AC00u)[0] = 0;
  PSX_PTR(u16, 0x8003AC20u)[0] = 0;
  paletteStageSerialState = 1;
  requestResourceSelector(0x100);
}
