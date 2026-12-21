#include "bof3/bof3.h"

extern u8 workGateModeState; /* @source 0x801454F2 */

/* Draws the work halfword as a signed 16-bit screen coordinate. */
void drawMaskedMarkerLayers(s16 arg0, s16 arg1);

/* @source 0x801F35B8
 * @behavior When the shared mode byte 0x801454F2 reads 2, writes 3 to byte 0x02
 *           of the work record published at the scratchpad pointer slot 0x44.
 *           Then reloads that cell and calls the local drawer at 0x801F3B00 with
 *           0x10 and the signed halfword at record offset 0x2E. Takes no
 *           arguments, uses no result and saves only the return address.
 *           The 0x50 bytes at payload offset 0x9B8 differ from the exact
 *           setWorkState2To3When454f2Is2ThenDrawHalfword2eWorld03Area11513_801F35BC
 *           in emi/world03/area115/13 in one byte, the low byte of the internal
 *           `jal` word that encodes that overlay's own drawer address, so this
 *           body follows the reviewed sibling's statement order with this
 *           target's drawer. That drawer's span at 0x801F3B00 differs from the
 *           exact drawer body at 0x801F3B04 in emi/world03/area115/13 in one
 *           relocated byte over its first 0x100 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceState02Step(
    void) {
  u8* record;

  if (workGateModeState == 2) {
    SPAD_PTR_SLOT(u8, 0x44)[2] = 3;
  }
  record = SPAD_PTR_SLOT(u8, 0x44);
  drawMaskedMarkerLayers(0x10, FIELD_REF(s16, record, 0x2E));
}
