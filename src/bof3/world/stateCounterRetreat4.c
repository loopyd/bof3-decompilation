#include "bof3/bof3.h"

extern u16 areaStepCounter; /* @source 0x8014932A @kind unknown */
extern u8 D_80149333;

/* @source 0x801F3700
 * @behavior Reads the halfword counter at 0x8014932A, writes 2 to the status
 *           byte at 0x80149333, then stores the counter minus 4 modulo 65536.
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
