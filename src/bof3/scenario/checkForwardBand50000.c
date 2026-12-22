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

/* @source 0x801FC688
 * @behavior When frontSideRouteState is zero, test the shared signed word pair against
 * bounds from the selected 152-byte-stride record. sharedPositionXState must lie within
 * 0x10000 below or above the indexed word at 0x801468BC. sharedPositionYState must lie
 * between the indexed word at 0x801468C0 and that word plus 0x50000. All bounds
 * are inclusive. If all tests pass, call the helper that sets progress 0x1F and
 * requests primary state 7. The jal at 0x801F7BE0 passes index 8; only its low
 * byte is consumed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void checkForwardBand50000(u8 index) {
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
    if (bound + 0x10000 < current || current < bound - 0x10000) {
        return;
    }
    second_current = sharedPositionYState;
    second_bound = D_801468C0[offset];
    if (second_current < second_bound || second_bound + 0x50000 < second_current) {
        return;
    }
    stateRequestPrimary();
}
