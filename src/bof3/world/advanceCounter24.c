#include "bof3/bof3.h"
#include "game/counter_step.h"

extern u16 areaStepCounter; /* @source 0x8014932A @kind unknown */
extern u8 D_80149333;

/* @source 0x801F33E8
 * @behavior Reads the 16-bit overlay counter areaStepCounter, writes the constant
 *           0x02 into the area status byte D_80149333, and stores the
 *           counter advanced by 0x14 back into areaStepCounter.
 * @status exact
 * @match 100.00
 * @residual none
 */
COUNTER_ADVANCE(advanceCounter2, areaStepCounter, D_80149333)
