#include "bof3/battle/battle03_internal.h"

/* @source 0x801E06EC
 * @behavior Increments scratchpad work byte +3 and calls forwardSelectedPresentationOffset unless local-work flags +0x80 contain bit 2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceSubstateUnlessFlag(void) {
    Battle03LocalWork* work;

    work = SPAD_PTR_SLOT(Battle03LocalWork, 0x44);
    work->unk_03++;
    if (!(publishedWorkRecordState->unk_80 & 4)) {
        forwardSelectedPresentationOffset();
    }
}
