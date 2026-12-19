#include "bof3/world/area03004_internal.h"

/* @source 0x801DD664
 * @behavior AREA030 pad handler (entry 1 of the 0x801E22E4 dispatch table selected by
 * the shared byte handlerSelectorState): it first submits the fixed drawEncodedTextAt
 * call (0x1D, 0x14, 0, 0xFF, 0x80010000 + the main-executable halfword
 * D_800100C2). Then, only while the shared state byte panelPhaseState holds 8, it
 * reacts to the shared pad state GAME_FRONT_PAD_STATE: the Up bit 0x2000 dispatches cue
 * 0x102, publishes the halfword at D_801442BE plus one into the shared index
 * sharedIndexState, wraps that index to 0 above 0x16, publishes 0 into the shared
 * pad gate byte 0x80144288 and advances the state byte; the Down bit 0x8000
 * dispatches cue 0x102, publishes that halfword minus one into sharedIndexState,
 * wraps the index to 0x16 below zero, publishes 1 into the gate byte and
 * advances the state byte; otherwise a bit shared with the pressed mask
 * padCancelMaskState dispatches cue 0x106, clears byte 4 of the work record published
 * at the scratchpad cursor 0x1F800044 and decrements that record's dispatch
 * byte 3.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepIndexLatchPad(
    void) {
    u8* work;
    u8* state;

    drawEncodedTextAt(0x1D, 0x14, 0, 0xFFu, 0x80010000u + (u32)D_800100C2);
    state = &panelPhaseState;
    if (*state != 8) {
        return;
    }
    if (GAME_FRONT_PAD_STATE & 0x2000) {
        queueFrontendCue(0x102);
        sharedIndexState = D_801442BE + 1;
        if (sharedIndexState >= 0x17) {
            sharedIndexState = 0;
        }
        padIndexGate = 0;
        *state = *state + 1;
    } else if (GAME_FRONT_PAD_STATE & 0x8000) {
        queueFrontendCue(0x102);
        sharedIndexState = D_801442BE - 1;
        if ((s16)sharedIndexState < 0) {
            sharedIndexState = 0x16;
        }
        padIndexGate = 1;
        *state = *state + 1;
    } else if (GAME_FRONT_PAD_STATE & padCancelMaskState) {
        queueFrontendCue(0x106);
        scratchpadWorkPointer[4] = 0;
        work = scratchpadWorkPointer;
        work[3] = work[3] - 1;
    }
}
