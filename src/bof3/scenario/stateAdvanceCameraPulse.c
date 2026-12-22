#include "bof3/bof3.h"

extern u16 frontStepCountdownState;
/* @source 0x80145ECE @kind data */
extern u16 sharedPositionDistanceState;
/* @source 0x8014600E @kind data */
extern u16 progressMapHeightState;
/* Signed steps -1, 0, 1, 0 at indices 0 through 3.
 * @source 0x801FD004 @kind table
 */
extern s8 signedStepTable[];

/* @source 0x801FC3B4
 * @behavior Indexes the four signed bytes at 0x801FD004 with the low two
 * bits of frontStepCountdownState. Adds sixteen times the selected byte to the halfword
 * at 0x80145ECE, then rereads the table entry and adds sixteen times that
 * byte to the halfword at 0x8014600E. Both stores wrap modulo 65536.
 * Takes no arguments and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceCameraPulse(void) {
    u32 index;
    u16* first;

    index = frontStepCountdownState & 3;
    first = &sharedPositionDistanceState;
    *first += signedStepTable[index] * 16;
    progressMapHeightState += signedStepTable[index] * 16;
}
