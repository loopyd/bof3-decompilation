#include "bof3/world/area03004_internal.h"

/* @source 0x801DD7CC
 * @behavior AREA030 pad handler (entry 2 of the 0x801E22E4 dispatch table selected by
 * the shared byte handlerSelectorState): it first submits the fixed drawEncodedTextAt
 * call (0x1D, 0x14, 0, 0xFF, 0x80010000 + the main-executable halfword
 * indexTextOffsetState). Then, only while the shared state byte panelPhaseState holds 0x0E
 * and the shared pad gate byte 0x80144288 is clear, it reacts to the shared
 * pad state GAME_FRONT_PAD_STATE: a bit shared with the pressed mask padCancelMaskState
 * dispatches cue 0x106, clears byte 4 of the work record published at the
 * scratchpad cursor 0x1F800044 and decrements that record's dispatch byte 3;
 * the Cross bit 0x4000 publishes 0xFF into the gate byte and steps the shared
 * index sharedIndexState up over the 0..5 range; the Triangle bit 0x1000 publishes 1
 * into the gate byte and steps that index down, wrapping to 5 below zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepSharedIndexLatch(void) {
    u8* work;

    drawEncodedTextAt(0x1D, 0x14, 0, 0xFFu, 0x80010000u + (u32)indexTextOffsetState);
    if (panelPhaseState != 0x0E || padIndexGate != 0) {
        return;
    }
    if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
        queueFrontendCue(0x106);
        scratchpadWorkPointer[4] = 0;
        work = scratchpadWorkPointer;
        work[3] = work[3] - 1;
    } else if (GAME_FRONT_PAD_STATE & 0x4000) {
        padIndexGate = 0xFF;
        sharedIndexState++;
        if (sharedIndexState >= 6) {
            sharedIndexState = 0;
        }
    } else if (GAME_FRONT_PAD_STATE & 0x1000) {
        padIndexGate = 1;
        sharedIndexState--;
        if ((s16)sharedIndexState < 0) {
            sharedIndexState = 5;
        }
    }
}
