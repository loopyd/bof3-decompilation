#include "bof3/bof3.h"

/* @source 0x1F800044 @kind unknown */
extern u8* scratchpadWorkRecord;
/* @source 0x801454F2 @kind unknown */
extern u8 workGateModeState; /* @source 0x801454F2 */

void drawMaskedMarkerLayers(s16 arg0, s16 arg1);

/* @source 0x801F3620
 * @behavior Byte-2 state handler 3 of the byte-2 handler table 0x801F67E0 for
 * the work record published at the scratchpad pointer cell 0x1F800044.
 * Subtracts 0x10 from the signed halfword at record offset 0x2E and stores the
 * truncated halfword, then clears state byte 0x02 while the stored value stays
 * below -0x2F. Unless the shared byte 0x801454F2 is 2 it writes 1 to state byte
 * 0x02 through a second read of the pointer cell. Finally it reads the cell
 * again and calls the local drawer at 0x801F3B18 with 0x10 and the signed
 * halfword at offset 0x2E. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateDescendDraw(
    void) {
  u8* record;
  u8* draw;
  s16* half;

  record = scratchpadWorkRecord;
  half = (s16*)(record + 0x2E);
  *half = (s16)(*half - 0x10);
  if (*half < -0x2F) {
    record[2] = 0;
  }
  if (workGateModeState != 2) {
    scratchpadWorkRecord[2] = 1;
  }
  draw = scratchpadWorkRecord;
  drawMaskedMarkerLayers(0x10, FIELD_REF(s16, draw, 0x2E));
}
