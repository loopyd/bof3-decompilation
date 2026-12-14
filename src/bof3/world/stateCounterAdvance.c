#include "bof3/bof3.h"

extern u16 areaStepCounter; /* @source 0x8014932A @kind unknown */
extern u8 D_80149333;

/* @source 0x801F2D3C
 * @behavior Overlay counter step: reads the shared halfword counter at
 * 0x8014932A, marks the counter active by storing 2 into the area status byte
 * at 0x80149333, then writes the counter back advanced by 0x0F. Its retreat half,
 * the adjacent retreatCounterStep at 0x801F2D14 in this
 * same payload, carries the identical 40-byte body with the step immediate
 * negated (0x000F against 0xFFF1), which was the only word the two spans differed
 * in.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCounterAdvance(void) {
  u16 count_;

  count_ = areaStepCounter;
  D_80149333 = 2;
  areaStepCounter = (u16)(count_ + 0x0F);
}
