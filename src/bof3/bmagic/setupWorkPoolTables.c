#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 D_801F0C90[]; /* @source 0x801F0C90 @kind data */
extern u8 D_801F0C91[]; /* @source 0x801F0C91 @kind data */
extern u8 D_801F0C92[]; /* @source 0x801F0C92 @kind data */
extern u8 D_80146384; /* @source 0x80146384 @kind data */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind data */
extern u8 *D_8014637C; /* @source 0x8014637C @kind data */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */
extern void func_800AFD9C(void); /* @source 0x800AFD9C */
extern void updateBattleWorkPass(void); /* @source 0x800AF764 */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EED18
 * @behavior Initial work handler of this overlay: word 0 of the three-word code
 *           pointer run at 0x801EEC04 that dispatchWorkState copies into its
 *           frame and indexes with work byte 1, so the payload holds no jal to
 *           it. It first clears bytes 0, 1 and 2 of each of the 0x30 records of
 *           this overlay's 0x78-byte-stride pool at 0x801F0C90, then calls the
 *           shared helpers 0x800AFD9C and 0x800AF764. It copies record byte 8
 *           from the pointer at 0x8014637C into work byte 8 when flag 0x40 at
 *           0x80146384 is set and byte 0x80146374 is at least 3, or when that
 *           flag is clear and the byte is below 3; otherwise it XORs the copied
 *           byte with 2. It clears work byte 0xB, seeds work byte 9 with 0x10
 *           and increments work byte 1 through the scratchpad pointer cell at
 *           0x1F800044. It claims one action slot with (1, 0x5F), truncates the
 *           returned index to a byte and scales it by the 0x78-byte slot
 *           stride, clears that slot's state byte at 0x801EC331, publishes the
 *           work pointer in its +0x74 word at 0x801EC3A4 and increments work
 *           byte 0xB. It then requests resource 0x100 through 0x8015D71C and
 *           rewrites two halfword spans with the high bit set: 256 halfwords
 *           from 0x80036C00 into 0x8003AC00 and 16 halfwords from 0x80033C00
 *           into 0x80037C00, each as src | 0x8000, republishes the first
 *           halfword of each source span at the head of its destination span,
 *           and sets the flag byte at 0x80145988 to 1. Takes no arguments,
 *           returns nothing and reads or writes no other state. The 0x18-byte
 *           frame keeps only $ra at 0x10. The pool clear, slot-claim, 0x78
 *           stride and halfword-span pairs follow the exact siblings
 *           stateResetSlotsTables and initWorkSlotTables, and the record-byte
 *           selection follows the exact sibling setupActionSlotPool.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupWorkPoolTables(void) {
  u8 *published;
  u8 *queued;
  u16 *source;
  u16 *target;
  u32 slotOffset;
  s32 count;
  s32 offset;
  u8 slot;

  for (count = 0; count < 0x30; count++) {
    offset = count * 0x78;
    D_801F0C90[offset] = 0;
    D_801F0C91[offset] = 0;
    D_801F0C92[offset] = 0;
  }

  func_800AFD9C();
  updateBattleWorkPass();
  if (D_80146384 & 0x40) {
    if (actingBattlerIndexState >= 3) {
      g_battle_work[8] = D_8014637C[8];
    } else {
      g_battle_work[8] = D_8014637C[8] ^ 2;
    }
  } else {
    if (actingBattlerIndexState < 3) {
      g_battle_work[8] = D_8014637C[8];
    } else {
      g_battle_work[8] = D_8014637C[8] ^ 2;
    }
  }
  g_battle_work[0xB] = 0;
  g_battle_work[9] = 0x10;
  g_battle_work[1]++;
  slot = (u8)func_801E590C(1u, 0x5Fu);
  slotOffset = slot << 4;
  slotOffset -= slot;
  slotOffset <<= 3;
  published = g_battle_work;
  D_801EC331[slotOffset] = 0;
  queued = g_battle_work;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
  queued[0xB]++;
  requestResourceSelector(0x100);

  count = 0;
  target = (u16 *)0x8003AC00;
  source = (u16 *)0x80036C00;
  do {
    *target++ = *source++ | 0x8000;
    count++;
  } while (count < 0x100);
  count = 0;
  target = (u16 *)0x80037C00;
  source = (u16 *)0x80033C00;
  do {
    *target++ = *source++ | 0x8000;
    count++;
  } while (count < 0x10);
  *(u16 *)0x8003AC00 = *(u16 *)0x80036C00;
  *(u16 *)0x80037C00 = *(u16 *)0x80033C00;
  *(u8 *)0x80145988 = 1;
}
