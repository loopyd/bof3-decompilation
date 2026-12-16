#include "bof3/scenario/sce10eff_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @behavior clears the shared scratchpad work-area header when byte 11 of the
 * scratchpad-resident state object equals 9.
 * @source 0x801D0E64
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateWorkFlagsWork(void) {
  u8* work;

  work = PSX_REF(u8*, SPAD_BASE + 0x44u);
  if (work[0x0b] == 9) {
    stateClearWorkHead();
  }
}
