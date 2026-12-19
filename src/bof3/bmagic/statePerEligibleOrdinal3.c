#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 D_80146384; /* @source 0x80146384 @kind data */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */
extern u8 D_801EF9F4[]; /* @source 0x801EF9F4 @kind data */
extern u8 D_801EF9F5[]; /* @source 0x801EF9F5 @kind data */
extern u8 D_801EF9F6[]; /* @source 0x801EF9F6 @kind data */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC334[]; /* @source 0x801EC334 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */
extern u32 func_801DB524(u32 arg0); /* @source 0x801DB524 @kind function */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */

/* @source 0x801EED18
 * @behavior Work byte 1 state 0 of this overlay: entry 0 of the three-word code
 *           pointer run at 0x801EEC04 (0x801EED18, 0x801EEFD0, 0x801EF004)
 *           that dispatchWorkState at 0x801EEC10 copies into its frame and
 *           calls through work object byte 1, so no jal word in the payload
 *           reaches this span. It first clears bytes 0x00, 0x01 and 0x02 of all
 *           64 records of the overlay work slot pool at 0x801EF9F4, computing
 *           each record offset as the record counter times the 0x78 stride. It
 *           then reads the scratchpad work pointer cell at 0x1F800044 to clear
 *           work byte 0xB, re-reads the cell to seed work byte 9 with 8, and
 *           re-reads the cell a third time to increment work byte 1 so the
 *           dispatcher moves to entry 1. It reads the shared battle flag byte
 *           at 0x80146384 and, with bit 0x40 set, walks the eight enemy
 *           selectors 3 through 10, otherwise the three party selectors 0
 *           through 2. A selector is skipped when the shared battler helper at
 *           0x801DB524 returns nonzero for the masked selector. Every other
 *           selector claims an action slot through 0x801E590C with class 1 and
 *           mode 0x6D, scales the returned byte by the 0x78 slot stride, clears
 *           slot state byte 0x01 at 0x801EC331, stores the selector into slot
 *           byte 0x04 at 0x801EC334, publishes the work pointer read from
 *           0x1F800044 into slot word 0x74 at 0x801EC3A4, copies work byte 0xB
 *           into slot byte 0x0B at 0x801EC33B, stores (work byte 0xB << 4) + 1
 *           into slot byte 0x09 at 0x801EC339, and increments work byte 0xB.
 *           It then copies entries 1 through 15 of the shared halfword row at
 *           0x80036C00 offset 0x20 into the row at 0x8003AC00 offset 0x20 with
 *           bit 0x8000 set, clears the row head at 0x8003AC40, and stores 1
 *           into the shared flag byte at 0x80145988. Takes no arguments,
 *           returns nothing and writes no other state; the 0x20-byte frame
 *           keeps $ra at 0x18, $s1 at 0x14 and $s0 at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePerEligibleOrdinal(void) {
  u8 index;
  u8 slot;
  u8 *published;
  u8 *record;
  u32 offset;
  u32 slotOffset;
  u16 *source;
  u16 *target;

  for (index = 0; index < 0x40; index++) {
    offset = index * 0x78;
    D_801EF9F4[offset] = 0;
    D_801EF9F5[offset] = 0;
    D_801EF9F6[offset] = 0;
  }

  g_battle_work[0xB] = 0;
  g_battle_work[9] = 8;
  g_battle_work[1]++;

  if (D_80146384 & 0x40) {
    for (index = 0; index < 8; index++) {
      if ((u8)func_801DB524((u8)(index + 3)) == 0) {
        slot = (u8)func_801E590C(1u, 0x6Du);
        slotOffset = slot << 4;
        slotOffset -= slot;
        slotOffset <<= 3;
        published = g_battle_work;
        D_801EC331[slotOffset] = 0;
        D_801EC334[slotOffset] = (u8)(index + 3);
        record = g_battle_work;
        *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
        actionSlotSelectorTable[slotOffset] = record[0xB];
        D_801EC339[slotOffset] = (g_battle_work[0xB] << 4) + 1;
        g_battle_work[0xB]++;
      }
    }
  } else {
    for (index = 0; index < 3; index++) {
      if ((u8)func_801DB524(index) == 0) {
        slot = (u8)func_801E590C(1u, 0x6Du);
        slotOffset = slot << 4;
        slotOffset -= slot;
        slotOffset <<= 3;
        published = g_battle_work;
        D_801EC331[slotOffset] = 0;
        D_801EC334[slotOffset] = index;
        record = g_battle_work;
        *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
        actionSlotSelectorTable[slotOffset] = record[0xB];
        D_801EC339[slotOffset] = (g_battle_work[0xB] << 4) + 1;
        g_battle_work[0xB]++;
      }
    }
  }

  index = 1;
  target = (u16 *)0x8003AC00;
  source = (u16 *)0x80036C00;
  for (; index < 0x10; index++) {
    target[index + 0x20] = source[index + 0x20] | 0x8000;
  }
  PSX_PTR(u16, 0x8003AC40u)[0] = 0;
  paletteStageSerialState = 1;
}
