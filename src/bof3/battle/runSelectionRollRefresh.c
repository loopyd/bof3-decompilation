#include "bof3/battle/battle15_internal.h"

void func_800AAC88(s16 arg0, u8 arg1); /* @source 0x800AAC88 */

/* @source 0x800A0564
 * @behavior Runs the battle selection roll querySelectionChance for the acting
 *   battler byte actingBattlerWorkIndex and selected battler byte damageTargetIndexState. A nonzero
 *   roll stores 1 in byte +0x08 of the selection record pointer
 *   selectionRecordPointerState.record and calls func_800AAC88 with effect kind 0 and the
 *   selected battler byte. A zero roll instead raises bit 0x2000 in the flag
 *   word at 0x80145FB8 (stride 0x140) when the selected battler index is
 *   below three, or at 0x801EB734 (stride 0x118) rebased by -3 otherwise, and
 *   then calls func_800A9BD8 with the selected battler byte. Both paths finish
 *   with the selection refresh pass stateRefreshFlagStatus.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSelectionRollRefresh(void)
{
  u32 index;
  union {
    s32 roll;
    s16 *record;
  } selection;

  selection.roll = querySelectionChance(actingBattlerWorkIndex, damageTargetIndexState);
  if ((u8)selection.roll == 0) {
    /* Non-volatile view: the roll call above already read the cell and
     * widening the volatile u8 costs an extra `andi` on the load, the same
     * remedy stateValueRollRejected uses. */
    index = *(u8 *)&damageTargetIndexState;
    if (index < 3) {
      battlerFlagRecords[index].flags_00 |= 0x2000;
    } else {
      enemyStatusFlagsTable[index - 3].word_00 |= 0x2000;
    }
    func_800A9BD8(damageTargetIndexState);
  } else {
    selection.record = selectionRecordPointerState.record;
    ((u8 *)selection.record)[8] = 1;
    func_800AAC88(0, damageTargetIndexState);
  }
  stateRefreshFlagStatus();
}
