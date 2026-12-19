#include "bof3/bof3.h"

void clearQueuedSlotState(void);

extern u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* @source 0x801EFCFC
 * @behavior Raises bit 0x4 of the shared battle global halfword at 0x801462E8
 * and then invokes the helper at 0x801E5988 unconditionally. This entry is
 * selected by work byte 1 through the code pointer at 0x801EEC48. Its bytes
 * are identical to the entries at 0x801EEFDC, 0x801EF728 and 0x801EFA40.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRaiseFlagCall4(void) {
  u16 *flags = &battleFlagsState;

  *flags |= 4;
  clearQueuedSlotState();
}
