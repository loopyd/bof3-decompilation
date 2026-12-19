#include "bof3/battle/battle15_internal.h"

/* The selection handler clears the party counter at flag word +0x0F.
 * The original indexes it through a separate address pair. */
extern u8 partyInputCounter[]; /* @source 0x80145FC7 @kind unknown */

/* @source 0x800A02E8
 * @behavior Applies the 0x800 input mask to the battle selection for the
 *   selected battler byte damageTargetIndexState when that battler's flag word at
 *   0x80145FB8 (stride 0x140) has neither low bit set. On that path it first
 *   clears byte +0x0F of the record when the selection byte is below three
 *   (party side only). querySelectionApplyInput reports whether the mask was
 *   applied; when it was not, the handler runs the selection refresh pass
 *   stateRefreshFlagStatus and returns. Otherwise, and whenever the flag word carries a
 *   low bit, it stores 1 in byte +0x08 of the selection record pointer
 *   selectionRecordPointerState.record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateApplyInputRefresh(void)
{
  u32 index;

  /* Non-volatile view: widening the volatile cell costs an extra `andi` on
   * the load the original does not have. */
  index = *(u8 *)&damageTargetIndexState;
  if ((battlerFlagRecords[index].flags_00 & 3) == 0) {
    if (index < 3) {
      partyInputCounter[index * 0x140] = 0;
    }
    if ((u8)querySelectionApplyInput(0x800) == 0) {
      stateRefreshFlagStatus();
      return;
    }
  }
  ((u8 *)selectionRecordPointerState.record)[8] = 1;
}
