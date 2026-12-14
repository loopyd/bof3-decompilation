#include "bof3/bof3.h"

extern u16 areaStepCounter; /* @source 0x8014932A @kind unknown */
extern u8 D_80149333;

/* @source 0x801F3658
 * @behavior Overlay counter step: marks the shared counter active by storing 2
 *           into the area status byte at 0x80149333, then retreats the halfword
 *           counter at 0x8014932A by 0x04.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCounterRetreat4(void) {
  u16 count_;

  count_ = areaStepCounter;
  D_80149333 = 2;
  areaStepCounter = (u16)(count_ - 0x04);
}
