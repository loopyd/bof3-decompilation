#include "bof3/scenario/sce10eff_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @behavior advances scratch byte 11 and counts down scratch byte 10.
 * When that countdown reaches zero it advances byte 11 of the object cached at
 * 0x801D2744 and calls stateClearWorkHead.
 * @source 0x801D11A0
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickScratchProgressAdvance(void) {
  u8* work;
  u32 slot_offset;

  slot_offset = 0x44u;
  work = PSX_REF(u8*, SPAD_BASE + slot_offset);
  work[0x0b]++;

  work = PSX_REF(u8*, SPAD_BASE + slot_offset);
  work[0x0a]--;
  if (work[0x0a] == 0u) {
    work = orbitOriginPointerState;
    work[0x0b]++;
    stateClearWorkHead();
  }
}
