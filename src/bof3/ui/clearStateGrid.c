#include "bof3/ui/game00_internal.h"

/* @behavior clears all nine bytes in the three-by-three state table.
 * @source 0x801C1840
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearStateGrid(void) {
  s32 outer;
  s32 inner;

  for (outer = 0; outer < 3; outer++) {
    for (inner = 2; inner >= 0; inner--) {
      selectionGridBandTable[outer][inner] = 0;
    }
  }
}
