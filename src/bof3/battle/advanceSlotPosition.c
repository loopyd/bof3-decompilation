#include "bof3/battle/battle03_internal.h"

/* @source 0x801E6154
 * @behavior Advances the queued-slot position or marks its state when the target is reached.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceSlotPosition(void) {
    Battle03QueuedSlot *work;
    Battle03QueuedSlot *new_var;

    work = queuedSlotState;
    if ((FIELD_REF(s16, work, 0x3a) >= FIELD_REF(s32, work, 0x1c)) &&
        (FIELD_REF(s32, work, 0x18) != FIELD_REF(s16, work, 0x36))) {
        work->unk_09 = 10;
        queuedSlotState->unk_01++;
    } else {
        work = new_var = queuedSlotState;
        FIELD_REF(s32, work, 0x34) += FIELD_REF(s32, work, 0x0c);
        FIELD_REF(s32, new_var, 0x38) += FIELD_REF(s32, new_var, 0x10);
        FIELD_REF(s32, new_var, 0x10) += 0x14000;
    }
}
