#include "bof3/battle/battle15_internal.h"

/* @source 0x800A1B38
 * @behavior Runs the selection roll func_800A3C9C for the current battler byte
 *   actingBattlerWorkIndex and selection byte damageTargetIndexState. When the roll accepts, copies the
 *   selected battler's leading halfword - read from the 0x140-stride party work
 *   record above 0x80145F18 for selection bytes below 3, otherwise from the
 *   0x118-stride enemy work record above 0x801EB6C4 rebased by -3 - into the
 *   signed halfword at byte +0x04 of the selection record pointer
 *   selectionRecordPointerState.record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSelectedValueRoll(void)
{
    u32 index;
    u32 enemy_index;

    if ((u8)func_800A3C9C(actingBattlerWorkIndex, damageTargetIndexState) != 0) {
        return;
    }
    /* Non-volatile view: stateHalvedRollAccepted and
     * storeNegatedSelection read the same cell through it, which keeps the widening
     * from adding a trailing `andi` to the load. */
    index = *(u8*)&damageTargetIndexState;
    if (index < 3) {
        selectionRecordPointerState.record[2] = *(u16*)(partyCurrentHpTable + index * 0x140);
    } else {
        enemy_index = index - 3;
        selectionRecordPointerState.record[2] = *(u16*)(enemyHpTable + enemy_index * 0x118);
    }
}
