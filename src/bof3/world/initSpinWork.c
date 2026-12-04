#include "bof3/world/area02414_internal.h"

/* @behavior called from the overlay init entry initOverlayTables: seeds the local
 * 16-entry spin-work table at `0x800e5000` by calling
 * the per-entry initializer on each `0x2c`-byte slot.
 * @source 0x801F3D0C
 * @status exact
 * @match 100.00
 * @residual none
 */
void initSpinWork(void) {
  u8* work;
  u8  i;

  work = WORLD00_AREA024_SPIN_WORK_BASE;
  i = 0u;

  do {
    initSpinWorkEntry(work);
    work += 0x2cu;
    i += 1u;
  } while (i < 0x10u);
}
