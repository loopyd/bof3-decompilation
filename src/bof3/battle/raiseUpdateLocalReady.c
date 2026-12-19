#include "bof3/battle/battle03_internal.h"

/* @source 0x801DFB64
 * @behavior When the second local readiness helper (localReadyOrHelper2)
 * reports ready, re-allocates one free queued slot with mode bytes 0/2 through
 * claimFreeActionSlot while the battle global halfword BATTLE_GLOBAL_HALF_62E8
 * already has bit 0x80 set, forwards the battle byte battleTargetCode to
 * markBattlerTargetReady, raises bit 0x4 of BATTLE_GLOBAL_HALF_62E8 and dispatches the
 * local work reset/update resetLocalWorkState; otherwise it does nothing. Handler
 * index 1 of the local byte-2 handler table localSubmissionHandlers dispatched by
 * dispatchLocalSubmission.
 * @status exact
 * @match 100.00
 * @residual none
 */
void raiseUpdateLocalReady(void) {
    u16* flags;

    if (localReadyOrHelper2() != 0) {
        flags = (u16*)&BATTLE_GLOBAL_HALF_62E8;
        if ((*flags & 0x80u) != 0u) {
            claimFreeActionSlot(0u, 2u);
        }
        markBattlerTargetReady(battleTargetCode);
        *flags |= 0x4u;
        resetLocalWorkState();
    }
}
