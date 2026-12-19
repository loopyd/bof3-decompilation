#include "bof3/bof3.h"

typedef void (*Boss02513StepHandler)(u8 index);

/* The two data pointers this publisher installs both point into this payload's
 * 0x800C3174 data row, the reviewed Splat `textbin` row that fills the last
 * 0x148 bytes of the segment: 0x800C3174 is that row's own label and
 * 0x800C318C is the byte at its +0x18, the same pair the exact sibling
 * publishDataBattlerFields installs. */
extern u8 stateStepDataTable; /* @source 0x800C3174 @kind data */
extern u8 D_800C318C; /* @source 0x800C318C @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Scratchpad work-record pointer cell. The original re-loads it before the
 * byte stores that follow the call, so the source keeps the named cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* SCENA06 seeds the shared active stat triplets at 0x80144E00, 0x80144E04 and
 * 0x80144E06; this handler copies them into the record's three stat runs. */
extern u16 sharedMaxHp; /* @source 0x80144E00 @kind data */
extern u16 sharedPower; /* @source 0x80144E04 @kind data */
extern u16 sharedDefense; /* @source 0x80144E06 @kind data */

/* This payload's byte-indexed overlay dispatcher at 0x800C1D2C: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C3238
 * handler run it selects. */
void callIndexedHandler21(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup; it takes no arguments and returns none here. */
void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1BB0
 * @behavior Entry 0 of this overlay handler run 0x800C31F0, the run that the
 *           sibling dispatcher 0x800C1B6C indexes with work-record byte 1. It
 *           publishes three words into the current enemy work record loaded
 *           from 0x801EB4E8: the data row pointer 0x800C3174 into +0xEC, the
 *           byte-indexed dispatcher callIndexedHandler21 into +0xE4 and the
 *           in-row pointer 0x800C318C into +0xE8. It then stores 2 into the
 *           state byte at +1 of the work record the main program publishes at
 *           the scratchpad pointer cell 0x1F800044, calls the shared
 *           main-program helper advanceFrontWorkSequence and, after re-reading
 *           the cell, stores 1 into that work record byte at +8. It then
 *           stores 1 into byte +0x7F of the current enemy work record and loads
 *           that record pointer once more to copy the shared halfword triplets
 *           0x80144E00/0x80144E04/0x80144E06 into the record +0x94 and the two
 *           runs at +0xA0/+0xA4/+0xA6 and +0xC0/+0xC4/+0xC6, in the same store
 *           order as the exact sibling publishDataBattlerFields. The 0x18-byte
 *           frame only keeps $ra at 0x10 across the call; it takes no
 *           arguments and returns nothing. The only in-image word naming this
 *           address is 0x800C31F0, the run base itself, and no jal in the
 *           payload reaches it. Same publisher shape as the exact sibling
 *           0x800C1DCC of this overlay, which installs a different row and
 *           dispatcher pair and carries no stat copy.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishStepDataStats(void) {
  u8 *work;

  work = battleCurrentEnemyWork;
  FIELD_REF(void *, work, 0xECu) = &stateStepDataTable;
  FIELD_REF(Boss02513StepHandler, work, 0xE4u) = callIndexedHandler21;
  FIELD_REF(void *, work, 0xE8u) = &D_800C318C;
  g_battle_work[1] = 2;
  advanceFrontWorkSequence();
  g_battle_work[8] = 1;
  battleCurrentEnemyWork[0x7F] = 1;
  work = battleCurrentEnemyWork;
  FIELD_REF(u16, work, 0x94u) = sharedMaxHp;
  FIELD_REF(u16, work, 0xC0u) = sharedMaxHp;
  FIELD_REF(u16, work, 0xA0u) = sharedMaxHp;
  FIELD_REF(u16, work, 0xC4u) = sharedPower;
  FIELD_REF(u16, work, 0xA4u) = sharedPower;
  FIELD_REF(u16, work, 0xC6u) = sharedDefense;
  FIELD_REF(u16, work, 0xA6u) = sharedDefense;
}
