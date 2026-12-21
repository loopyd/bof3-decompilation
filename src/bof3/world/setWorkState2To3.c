#include "bof3/bof3.h"

/* @source 0x801454F2 @kind unknown */
extern u8 workGateModeState; /* @source 0x801454F2 */

void drawMaskedMarkerLayers(s16 arg0, s16 arg1);

/* @source 0x801F35D0
 * @behavior When the shared byte at 0x801454F2 is 2, writes 3 to byte 0x02 of
 * the work record published at the scratchpad pointer slot 0x44. Then reloads
 * that record and calls the local 0x801F3B18 drawer with 0x10 and the signed
 * halfword at record offset 0x2E. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setWorkState2To3(void) {
  u8* record;

  if (workGateModeState == 2) {
    SPAD_PTR_SLOT(u8, 0x44)[2] = 3;
  }
  record = SPAD_PTR_SLOT(u8, 0x44);
  drawMaskedMarkerLayers(0x10, FIELD_REF(s16, record, 0x2E));
}
