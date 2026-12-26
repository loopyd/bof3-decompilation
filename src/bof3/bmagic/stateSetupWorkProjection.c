#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern void func_801DD350(u8 *work); /* @source 0x801DD350 @kind function */
extern void selectActiveWorkSequence(s32 resource); /* @source 0x8014D6B8 @kind function */

/* @source 0x801EF10C
 * @behavior Per-frame work handler of this overlay, entry one of the
 *           six-word handler table at 0x801F0C40 that callWorkStepTable
 *           indexes with work byte 1, so the payload holds no jal to it.
 *           It copies the shared battle work record's words 0x34 and 0x38 and
 *           byte 8 through the pointer at 0x801EB4E0 into the work object
 *           reached through the scratchpad pointer cell at 0x1F800044, seeds
 *           the work delta words 0xC, 0x10 and 0x14 with 0x20000, 0 and
 *           0x9000000, and hands the object to the motion setup helper at
 *           0x801DD350. It reloads the work cell and the record pointer,
 *           accumulates the work words 0xC and 0x10 into words 0x34 and 0x38,
 *           stores record word 0x3C plus work word 0x14 into work word 0x3C,
 *           seeds the delta words 0xC, 0x10 and 0x20 with -0x1000, 0 and
 *           0x300000 and calls 0x801DD350 again.
 *           It then seeds the work header from the cell: byte 0x25 = 0x1D,
 *           byte 0x26 = 0, byte 0x27 = 0x1A, byte 0x28 = 1, byte 0x48 = 0,
 *           words 0x40 and 0x44 = 0x10000, clears tint bytes 0x5D, 0x5E, 0x5F
 *           and 0x5C and byte 0x2A, sets byte 0x29 = 4, clears byte 0x2B and
 *           the halfword at 0x2C and clears byte 0x24. It requests resource 0
 *           through 0x8014D6B8, then re-reads the cell to clear work bytes 4
 *           and 0xB, seed bytes 9 and 0xA with 0x20 and 0x10 and advance work
 *           byte 2 by one, which moves the dispatcher to the next byte-2 step.
 *           Takes no arguments, returns nothing and reads or writes no other
 *           state. The 0x18-byte frame keeps only $ra at 0x10. The work
 *           words at +0x34 and +0x38 receive their sums directly. Between
 *           those stores, currentRecord captures the local record pointer
 *           used to read the third coordinate at +0x3C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSetupWorkProjection(void) {
  u8 *work;
  u8 *record;
  u8 *work2;
  u8 *work3;
  u8 *work4;
  u8 *work5;
  u8 *work6;
  u8 *clear;
  u8 *currentRecord;

  record = battleCurrentLocalWork;
  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(record + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(record + 0x38);
  work[8] = record[8];
  work2 = g_battle_work;
  *(u32 *)(work2 + 0xC) = 0x20000;
  *(u32 *)(work2 + 0x10) = 0;
  *(u32 *)(work2 + 0x14) = 0x9000000;
  func_801DD350(work2);
  work3 = g_battle_work;
  *(s32 *)(work3 + 0x34) = *(s32 *)(work3 + 0x34) + *(s32 *)(work3 + 0xC);
  currentRecord = battleCurrentLocalWork;
  *(s32 *)(work3 + 0x38) = *(s32 *)(work3 + 0x38) + *(s32 *)(work3 + 0x10);
  *(s32 *)(work3 + 0x3C) = *(s32 *)(currentRecord + 0x3C) + *(s32 *)(work3 + 0x14);
  *(s32 *)(work3 + 0xC) = -0x1000;
  *(s32 *)(work3 + 0x10) = 0;
  *(s32 *)(work3 + 0x20) = 0x300000;
  func_801DD350(work3);
  g_battle_work[0x25] = 0x1D;
  g_battle_work[0x26] = 0;
  g_battle_work[0x27] = 0x1A;
  g_battle_work[0x28] = 1;
  work4 = g_battle_work;
  work4[0x48] = 0;
  clear = g_battle_work;
  *(u32 *)(work4 + 0x40) = 0x10000;
  *(u32 *)(work4 + 0x44) = 0x10000;
  clear[0x5D] = 0;
  g_battle_work[0x5E] = 0;
  g_battle_work[0x5F] = 0;
  g_battle_work[0x5C] = 0;
  g_battle_work[0x2A] = 0;
  g_battle_work[0x29] = 4;
  work5 = g_battle_work;
  work5[0x2B] = 0;
  work6 = g_battle_work;
  *(u16 *)(work5 + 0x2C) = 0;
  work6[0x24] = 0;
  selectActiveWorkSequence(0);
  g_battle_work[4] = 0;
  g_battle_work[0xB] = 0;
  g_battle_work[9] = 0x20;
  g_battle_work[0xA] = 0x10;
  g_battle_work[2]++;
}
