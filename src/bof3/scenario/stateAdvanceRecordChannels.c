#include "bof3/scenario/scena00_internal.h"

/**
 * @source 0x801FC3A0
 * @behavior Advances twelve fixed-point channels for each active scenario record and subtracts their per-channel offsets from a companion record.
 * @status partial
 * @match 68.03
 * @residual Register-allocation permutation (class 1): the original keeps the i*0x28 row stride in $a2, the channel value in $v1 and the output pointer in $a1; this build keeps the stride in $a1, the value in $v0 and the output pointer in $a2, and therefore hoists move a3,zero out of the blez delay slot (269 vs 268 instructions). Eight measured clean-C shapes (operand swap, symbol pointers, shared row offset, declaration-init loop, both pointers early, in-place accumulation, first-operand local, narrowed output store) moved the score only downward (74-171/269).
 */
void stateAdvanceRecordChannels(void)
{
    s8 i;
    s32 value;
    s16* output;
    u16* companion;
    u8* outputs = channelRecordPointerState;
    u8* companions = companionRecordPointerState;

#define UPDATE_CHANNEL(n) \
    value = route63LookupTable[i][n] + recordChannelDeltaTable[i][n]; \
    route63LookupTable[i][n] = value; \
    output[(n) + 1] = value >> 16
#define SUBTRACT_CHANNEL(n) \
    companion[(n) + 1] -= recordChannelOffsetTable[i][n]

    for (i = 0; i < *activeRecordCountState; i++) {
        output = (s16*)(outputs + i * 0x28);
        UPDATE_CHANNEL(0);
        UPDATE_CHANNEL(1);
        UPDATE_CHANNEL(2);
        UPDATE_CHANNEL(3);
        UPDATE_CHANNEL(4);
        UPDATE_CHANNEL(5);
        UPDATE_CHANNEL(6);
        UPDATE_CHANNEL(7);
        UPDATE_CHANNEL(8);
        UPDATE_CHANNEL(9);
        UPDATE_CHANNEL(10);
        companion = (u16*)(companions + i * 0x28);
        UPDATE_CHANNEL(11);
        SUBTRACT_CHANNEL(0);
        SUBTRACT_CHANNEL(1);
        SUBTRACT_CHANNEL(2);
        SUBTRACT_CHANNEL(3);
        SUBTRACT_CHANNEL(4);
        SUBTRACT_CHANNEL(5);
        SUBTRACT_CHANNEL(6);
        SUBTRACT_CHANNEL(7);
        SUBTRACT_CHANNEL(8);
        SUBTRACT_CHANNEL(9);
        SUBTRACT_CHANNEL(10);
        SUBTRACT_CHANNEL(11);
    }

#undef SUBTRACT_CHANNEL
#undef UPDATE_CHANNEL
}
