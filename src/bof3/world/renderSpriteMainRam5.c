#include "bof3/bof3.h"

/* Shared display-enable byte whose bits 0x1B gate the whole body.
 * @source 0x8014832E @kind unknown */
extern u8 D_8014832E;

/* Local semi-transparent sprite emitter at 0x801F453C. */
void emitSemiTransparentSprite(s16 arg0, s16 arg1, u8 arg2);
/* @source 0x8014F800 */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3, u32 arg4);

/* @source 0x801F4C28
 * @behavior Draws the two-entry sprite frame unless the shared display-enable
 *           byte 0x8014832E holds none of bits 0x1B: entry 4 of the local
 *           semi-transparent sprite emitter 0x801F453C at the two signed
 *           arguments and entry 5 at x + 0x80 with the same y, then the texture
 *           whose handle is the 0x80010000 main-RAM base plus offset-table
 *           entry 0, at (x + 4, y + 4) with colour 0 and flag 0xFF through
 *           drawEncodedTextAt. The three state-byte-3 handlers 0x801F42B4,
 *           0x801F438C and 0x801F448C pass mode 0x5C and the signed work
 *           halfword 0x30 as the two arguments. Takes x and y and returns
 *           nothing.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The 0xB0 bytes at payload offset 0x2028 equal the exact renderSpriteMainRam
 * span at payload offset 0x14DC of emi/world03/area121/14 apart from the two
 * `jal` words at body offsets 0x40 and 0x58, which encode this overlay's own
 * emitter address 0x801F453C instead of that sibling's 0x801F39F0; each
 * differing word shifts by the 0xB4C delta between the two spans, so the
 * sibling is a shape seed rather than a clone candidate and supplied the
 * statement order, operand forms and declaration style with this target's
 * own emitter binding.
 */
void renderSpriteMainRam(
    s16 arg0, s16 arg1) {
  s16 y;

  if ((D_8014832E & 0x1bu) != 0u) {
    y = arg1;
    emitSemiTransparentSprite(
        arg0, y, 4u);
    emitSemiTransparentSprite(
        (s16)(arg0 + 0x80), y, 5u);
    drawEncodedTextAt((s16)(arg0 + 4), (s16)(arg1 + 4), 0, 0xffu,
                  0x80010000u + PSX_PTR(u16, 0x80010000u)[0]);
  }
}
