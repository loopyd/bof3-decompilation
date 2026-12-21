#include "bof3/bof3.h"

extern u8 overlayDrawMode; /* @source 0x8014933B @kind unknown */

/* @source 0x801F3CA0
 * @behavior Overlay state handler: clears the shared overlay state byte at
 *           0x8014933B to zero; takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearOverlayState(void) {
  overlayDrawMode = 0;
}
