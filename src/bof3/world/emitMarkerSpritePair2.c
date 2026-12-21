#include "bof3/bof3.h"

extern u8 D_8014832E; /* @source 0x8014832E @kind unknown */
extern u16 D_80010004; /* @source 0x80010004 @kind unknown */

/* Local semi-transparent sprite emitter at 0x801F39D8: its third argument
 * selects one four-byte entry of the target sprite table. */
void emitSemiTransparentSprite(s16 arg0, s16 arg1, u8 arg2);

/* Shared main-executable text and texture submitter at 0x8014F800. */
void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3, u32 arg4); /* @source 0x8014F800 */

/* @source 0x801F40C4
 * @behavior Returns immediately unless the shared display-enable byte at
 *           0x8014832E holds one of bits 0x1B. Otherwise emits local
 *           semi-transparent sprite layer 4 at (x, y) and layer 5 at
 *           (x + 0x80, y), then submits the main-RAM texture handle
 *           0x80010000 plus the shared halfword at 0x80010004 at (x + 4,
 *           y + 4) with colour 0 and flag 0xFF through drawEncodedTextAt. Takes
 *           two signed halfword coordinates and returns nothing. The 0xB4
 *           original bytes are byte-identical to the span at 0x801F40C4 in
 *           emi/world00/area016/13 apart from the referenced halfword-address
 *           immediate (0x80010004 here versus 0x80010008 there), and to the
 *           span at 0x801F40FC in emi/world01/area065/13 apart from the two
 *           internal jal words that carry the local emitter address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitMarkerSpritePair(s16 arg0, s16 arg1) {
  s16 y;

  if ((D_8014832E & 0x1bu) != 0u) {
    y = arg1;
    emitSemiTransparentSprite(arg0, y, 4u);
    emitSemiTransparentSprite((s16)(arg0 + 0x80), y, 5u);
    drawEncodedTextAt((s16)(arg0 + 4), (s16)(arg1 + 4), 0, 0xffu,
                  0x80010000u + (u32)D_80010004);
  }
}
