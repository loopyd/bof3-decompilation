#include "bof3/bof3.h"

extern u8 overlayDrawMode; /* @source 0x8014933B @kind unknown */

void renderTexturedLinkedGrid(void);

/* @source 0x801F5374
 * @behavior Reads the state byte at 0x8014933B. If nonzero, increments
 *           byte +2 of the work record at scratchpad pointer cell 0x1F800044.
 *           Always calls the local panel update at 0x801F54B8 afterward.
 *           Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void incrementStepStateNonzero(void) {
  u8* work;

  if (overlayDrawMode != 0) {
    work = SPAD_PTR_SLOT(u8, 0x44);
    work[2]++;
  }
  renderTexturedLinkedGrid();
}
