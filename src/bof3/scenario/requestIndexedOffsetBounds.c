#include "bof3/bof3.h"

/* @source 0x80143F03 @kind unknown */
extern u8 frontSideRouteState;
/* @source 0x801468BC @kind unknown */
extern s32 scenarioBandBoundTable[];
/* @source 0x801468C0 @kind unknown */
extern s32 D_801468C0[];
/* @source 0x80145EC4 @kind unknown */
extern s32 sharedPositionXState;
/* @source 0x80145EC8 @kind unknown */
extern s32 sharedPositionYState;
extern void stateRequestPrimary(void);

/* @source 0x801FC044
 * @behavior When frontSideRouteState is zero, test the shared signed word pair against
 * bounds from the selected 152-byte-stride record. sharedPositionXState must lie between
 * the indexed word at 0x801468BC minus 0x40000 and that word, inclusively.
 * sharedPositionYState must lie within 0x18000 of the indexed word at 0x801468C0.
 * If all tests pass, call the helper that sets progress 0x1F and requests
 * primary state 7. The caller passes index 0; only its low byte is consumed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestIndexedOffsetBounds(u8 index) {
    s32 offset;
    s32 bound;
    s32 current;
    s32 second_current;
    s32 second_bound;

    if (frontSideRouteState != 0) {
        return;
    }
    offset = index * 38;
    bound = scenarioBandBoundTable[offset];
    current = sharedPositionXState;
    if (current < bound - 0x40000 || bound < current) {
        return;
    }
    second_bound = D_801468C0[offset];
    second_current = sharedPositionYState;
    if (second_current < second_bound - 0x18000 || second_bound + 0x18000 < second_current) {
        return;
    }
    stateRequestPrimary();
}
