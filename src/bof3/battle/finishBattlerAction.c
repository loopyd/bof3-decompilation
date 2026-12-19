#include "bof3/battle/battle03_internal.h"

void submitBattleRecord(void* arg0); /* @source 0x80196718 */
void stateClearWorkHead(void); /* @source 0x800ACFF4 */

/* @source 0x801E51DC
 * @behavior Clears the scratch work battler's action flags, decrements byte
 * remainingBattlerCountState and sets battleStateFlags bit 1 when it reaches zero, submits the work
 * through submitBattleRecord, clears the battler's pending bit, stores 2 in
 * battleEffectModeState, deactivates dispatch slots and calls stateClearWorkHead.
 * @status exact
 * @match 100.00
 * @residual none
 */
void finishBattlerAction(void)
{
    u8* counter;

    clearBattlerActionFlags(D_1F800044->unk_05);
    counter = &remainingBattlerCountState;
    if (--*counter == 0) {
        battleStateFlags |= 2;
    }
    submitBattleRecord(D_1F800044);
    clearPendingBit(D_1F800044->unk_05);
    battleEffectModeState = 2;
    deactivateBattleDispatchSlots();
    stateClearWorkHead();
}
