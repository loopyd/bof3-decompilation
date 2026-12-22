#include "bof3/bof3.h"

extern u16 frontStepCountdownState;
extern u8 D_80149333;
/* @source 0x8014932A @kind data */
extern u16 areaStepCounter;
/* Four bytes: 0, 1, 0, -1 when interpreted as signed steps.
 * @source 0x801FE430 @kind table
 */
extern u8 signedStepTable[];

/* @source 0x801FC590
 * @behavior Selects a byte from the four-entry table at 0x801FE430 using
 * frontStepCountdownState & 3, publishes mode 2 in D_80149333, then adds four times
 * the signed byte to halfword areaStepCounter, wrapping modulo 65536.
 * @status exact
 * @match 100.00
 * @residual none
 */
void signedTableStep(void) {
    u8 step;

    step = signedStepTable[frontStepCountdownState & 3];
    D_80149333 = 2;
    areaStepCounter = (u16)(areaStepCounter + (s32)(s8)step * 4);
}
