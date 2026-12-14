#include "bof3/bof3.h"

extern u16 areaStepCounter; /* @source 0x8014932A @kind unknown */
extern u8 D_80149333;

/* @source 0x801F48E0
 * @behavior Overlay counter step: reads the shared halfword counter at
 * 0x8014932A, stores the constant 2 into the shared status byte at 0x80149333,
 * then writes the counter back advanced by 0x02. It is the load-first mirror of
 * the adjacent retreatCounter2By2 in this same
 * payload: identical idiom on the same counter halfword with the immediate
 * negated. The address appears as a .word entry at 0x801F67B8, between
 * func_801F4840 (0x801F67B4) and retreatCounter2By2
 * (0x801F67BC), in the payload's handler pointer table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceCounter2By2(void) {
  u16 count_;

  count_ = areaStepCounter;
  D_80149333 = 2;
  areaStepCounter = (u16)(count_ + 0x02);
}
