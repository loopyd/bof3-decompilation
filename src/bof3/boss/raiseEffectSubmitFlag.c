#include "bof3/bof3.h"

extern u8 battlePhaseFlagState;

/* @source 0x800C2160
 * @behavior Raises bit 0x20 of the global flag byte at 0x801462ED (the flag
 * byte five above the shared battle flag halfword 0x801462E8 that the sibling
 * lifts in this overlay read) and returns; it reads and writes no other state.
 * The sibling hook accumulateCountersFlagsHook (0x800C2760) submits effect 8
 * through claimFreeActionSlot only while this bit is clear and raises it right
 * after, and raiseFlagsStartHook (0x800C2B98) drops this bit together with bit
 * 0x8 when it was set, so the bit records that the effect request was placed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void raiseEffectSubmitFlag(void) {
  u8* flags;

  flags = &battlePhaseFlagState;
  *flags |= 0x20;
}
