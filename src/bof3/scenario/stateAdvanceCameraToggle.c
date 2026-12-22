#include "bof3/bof3.h"

extern u16 frontStepCountdownState;
/* @source 0x80145ECE @kind data */
extern u16 sharedPositionDistanceState;
/* @source 0x8014600E @kind data */
extern u16 progressMapHeightState;
/* Signed steps -1 and 1 at indices 0 and 1.
 * @source 0x801FD008 @kind table
 */
extern s8 alternatingSignedStepTable[];

/* @source 0x801FC410
 * @behavior Indexes the two signed bytes at 0x801FD008 with the low bit
 * of frontStepCountdownState. Adds sixteen times the selected byte to the halfword at
 * 0x80145ECE, then rereads the table entry and adds sixteen times that byte
 * to the halfword at 0x8014600E. Both stores wrap modulo 65536.
 * Takes no arguments and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceCameraToggle(void) {
    u32 index;
    u16* first;

    index = frontStepCountdownState & 1;
    first = &sharedPositionDistanceState;
    *first += alternatingSignedStepTable[index] * 16;
    progressMapHeightState += alternatingSignedStepTable[index] * 16;
}
