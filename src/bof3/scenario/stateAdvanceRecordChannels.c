#include "bof3/scenario/scena00_internal.h"

/**
 * @source 0x801FC3A0
 * @behavior Advances twelve fixed-point channels for each active scenario record and subtracts their per-channel offsets from a companion record.
 * @status partial
 * @match 99.63
 * @residual The loop index initialization precedes the count load instead of filling the entry branch delay slot.
 */
void stateAdvanceRecordChannels(void)
{
    s8 i;
    s16* output;
    u16* companion;
    u8* outputs = channelRecordPointerState;
    u8* companions = companionRecordPointerState;

#define UPDATE_CHANNEL(n) \
    { \
        s32 value = route63LookupTable[i][n] + recordChannelDeltaTable[i][n]; \
        route63LookupTable[i][n] = value; \
        output[(n) + 1] = value >> 16; \
    }
#define SUBTRACT_CHANNEL(n) \
    companion[(n) + 1] -= recordChannelOffsetTable[i][n]

    for (i = 0; i < *activeRecordCountState; i++) {
        output = (s16*)(i * 0x28 + (u32)outputs);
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
        companion = (u16*)(i * 0x28 + (u32)companions);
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
