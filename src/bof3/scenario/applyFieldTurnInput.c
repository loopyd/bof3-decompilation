#include "bof3/scenario/scena00_internal.h"

/**
 * @source 0x801FBE88
 * @behavior Points the scratchpad delta cell at 0x1F800010 at the delta pair
 * of the current world record, clears the first axis delta, folds the held
 * face-button bits of GAME_FRONT_PAD_STATE into the two signed halfwords of that pair,
 * steps the turn accumulator of the matching axis (turnAccumulatorXState / turnAccumulatorYState)
 * by 0x40, and queues frontend cue 0x204.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the delta cell reloads on every
 * evaluation immediately after its store (volatile cell), the pad word is read
 * through one materialized base, and each axis accumulator is addressed
 * through its own local to keep the address in a register across the
 * load/add/store triple.
 */
void applyFieldTurnInput(void)
{
    u16 *pad = &GAME_FRONT_PAD_STATE;

    turnDeltaPointerState = (u16 *)(*(u8 **)((u8 *)selectedRecordPointerTable[D_80143F00] + 0xC) + 0x12);
    turnDeltaPointerState[0] = 0;

    if (*pad & 0x2000) {
        s32 *turn_x = &turnAccumulatorXState;

        turnDeltaPointerState[0] += 2;
        *turn_x += 0x40;
    }
    if (*pad & 0x8000) {
        s32 *turn_x = &turnAccumulatorXState;

        turnDeltaPointerState[0] -= 2;
        *turn_x -= 0x40;
    }

    turnDeltaPointerState[1] = 0;

    if (*pad & 0x4000) {
        s32 *turn_y = &turnAccumulatorYState;

        turnDeltaPointerState[1] += 2;
        *turn_y += 0x40;
    }
    if (*pad & 0x1000) {
        s32 *turn_y = &turnAccumulatorYState;

        turnDeltaPointerState[1] -= 2;
        *turn_y -= 0x40;
    }

    game_queue_frontend_cue(0x204);
}
