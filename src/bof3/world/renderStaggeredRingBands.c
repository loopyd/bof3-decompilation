#include "bof3/bof3.h"

extern u8* scratchpadWorkRecord; /* @source 0x1F800044 @kind data */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

extern void activateCellPrimitives(s32 arg0, s32 arg1); /* @source 0x8015507C @kind function */

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F3584 @kind function */
extern void draw32TexturedRingStrips(s32 inner, s32 outer, s32 texture);

/* @source 0x801F3304
 * @behavior Overlay ring-band emitter and step completion, entry 2 of the
 *           three-entry work-byte-2 dispatch table at 0x801F4314 after the
 *           handlers at 0x801F3230 and 0x801F3278. It takes no arguments and
 *           returns nothing. It loads the scratchpad work record published at
 *           0x1F800044, reads word 0x3C, adds 8, stores the sum back into that
 *           word and caps the new value at 0x100 as the outer radius. From the
 *           old value it derives five more radii by subtracting 0x18, 0x38,
 *           0x58, 0x78 and 0x98 and clamping each to 0..0x100. It then reloads
 *           the pointer cell and the stored word and derives three more radii
 *           by subtracting 0xC0, 0xE0 and 0x100, clamped to 0..0x100. It passes
 *           the nine radii in consecutive pairs to draw32TexturedRingStrips at
 *           0x801F3584 with texture arguments 1, 0, 1, 0, 1, 0, 1 and 0. While
 *           the first radius has reached 0x100 and work byte 0xB is zero it
 *           requests activateCellPrimitives(0xB, 0x22) and sets work byte 0xB to 1. When
 *           the last radius has reached 0x100 it stores 2 into the shared
 *           overlay state byte overlayDrawMode and calls stateClearWorkHead at
 *           0x80196070. Its 0x38-byte frame saves $ra, $fp and $s7 through $s0.
 *           Name evidence: the body is the second continuation of the
 *           staggered ring ramp at 0x801F3278 and drives eight staggered
 *           textured ring bands. Levers: data and carve are ineligible because
 *           the row opens on its own prologue and closes on jr $ra at the next
 *           declared entry; clone is ineligible because a payload scan of 398
 *           extracted payloads found only the self match both unmasked and with
 *           its 6 jal words masked.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderStaggeredRingBands(void) {
  s32 old;
  s32 radius0;
  s32 radius1;
  s32 radius2;
  s32 radius3;
  s32 radius4;
  s32 radius5;
  s32 radius6;
  s32 radius7;
  s32 radius8;

  old = *(s32*)(scratchpadWorkRecord + 0x3C);
  *(s32*)(scratchpadWorkRecord + 0x3C) = old + 8;
  radius0 = old + 8 > 0xFF ? 0x100 : old + 8;

  radius1 = old - 0x18;
  if (radius1 < 0) radius1 = 0;
  radius1 = radius1 > 0xFF ? 0x100 : radius1;

  radius2 = old - 0x38;
  if (radius2 < 0) radius2 = 0;
  radius2 = radius2 > 0xFF ? 0x100 : radius2;

  radius3 = old - 0x58;
  if (radius3 < 0) radius3 = 0;
  radius3 = radius3 > 0xFF ? 0x100 : radius3;

  radius4 = old - 0x78;
  if (radius4 < 0) radius4 = 0;
  radius4 = radius4 > 0xFF ? 0x100 : radius4;

  radius5 = old - 0x98;
  if (radius5 < 0) radius5 = 0;
  radius5 = radius5 > 0xFF ? 0x100 : radius5;

  radius6 = *(s32*)(scratchpadWorkRecord + 0x3C) - 0xC0;
  if (radius6 < 0) radius6 = 0;
  radius6 = radius6 > 0xFF ? 0x100 : radius6;

  radius7 = *(s32*)(scratchpadWorkRecord + 0x3C) - 0xE0;
  if (radius7 < 0) radius7 = 0;
  radius7 = radius7 > 0xFF ? 0x100 : radius7;

  radius8 = *(s32*)(scratchpadWorkRecord + 0x3C) - 0x100;
  if (radius8 < 0) radius8 = 0;
  radius8 = radius8 > 0xFF ? 0x100 : radius8;

  draw32TexturedRingStrips(radius0, radius1, 1);
  draw32TexturedRingStrips(radius1, radius2, 0);
  draw32TexturedRingStrips(radius2, radius3, 1);
  draw32TexturedRingStrips(radius3, radius4, 0);
  draw32TexturedRingStrips(radius4, radius5, 1);
  draw32TexturedRingStrips(radius5, radius6, 0);
  draw32TexturedRingStrips(radius6, radius7, 1);
  draw32TexturedRingStrips(radius7, radius8, 0);

  if (radius0 >= 0x100) {
    if (*(u8*)(scratchpadWorkRecord + 0xB) == 0) {
      activateCellPrimitives(0xB, 0x22);
      *(u8*)(scratchpadWorkRecord + 0xB) = 1;
    }
  }
  if (radius8 >= 0x100) {
    overlayDrawMode = 2;
    stateClearWorkHead();
  }
}
