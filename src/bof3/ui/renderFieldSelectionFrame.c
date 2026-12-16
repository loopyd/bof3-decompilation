#include "bof3/bof3.h"

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shared frame counter of the main executable. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* @source 0x801D9348
 * @behavior Draws the animated field selection frame at (x, y) as two flat
 *           primitives at the shared primitive cursor. The colour byte is
 *           0xFF when toggle is zero and otherwise bits 1 and 2 of the shared
 *           frame counter 0x80143E6C shifted up by five and ORed with 0x3F,
 *           inverted while bit 3 is clear; the three colour bytes are
 *           assembled from the low three bits of mask, taking the colour byte
 *           when the corresponding bit is set and zero otherwise, and are
 *           stored in reverse order into r0, g0 and b0. SetLineF3 then draws
 *           the corner polyline through (x + 6, y), (x + 2, y + 4) and
 *           (x + 2, y + 0x34) as a 0x18-byte packet, and SetLineF4 draws the
 *           quadrangle through (x + 6, y), (x + 0x80, y), (x + 0x80, y + 0x34)
 *           and (x + 2, y + 0x34) as a 0x1C-byte packet; both are appended at
 *           ordering-table slot 1. Nothing is returned.
 * @status partial
 * @match 79.59
 * @residual 78 of 98 instructions match at 388 of 392 bytes. The colour loop
 *           and both line packets agree; parameter register homes are swapped
 *           between x and y, and the coordinate base shares the x-plus-2 and
 *           x-plus-0x80 additions differently from the original's split copies.
 */
void renderFieldSelectionFrame(s16 x, s16 y, u8 toggle, u8 mask) {
  LINE_F3 *prim3;
  LINE_F4 *prim4;
  u32 flags;
  u8 rgb[3];
  u8 i;

  if (toggle != 0) {
    flags = D_80143E6C;
    if (flags & 8) {
      toggle = ((flags & 6) << 5) | 0x3F;
    } else {
      toggle = ((~flags & 6) << 5) | 0x3F;
    }
  } else {
    toggle = 0xFF;
  }
  for (i = 0; i < 3; i++) {
    if ((mask >> i) & 1) {
      rgb[i] = toggle;
    } else {
      rgb[i] = 0;
    }
  }
  prim3 = (LINE_F3 *)g_PrimCursor;
  SetLineF3(prim3);
  prim3->x0 = x + 6;
  prim3->y0 = y;
  prim3->x1 = x + 2;
  prim3->y1 = y + 4;
  prim3->x2 = x + 2;
  prim3->y2 = y + 0x34;
  prim3->r0 = rgb[2];
  prim3->g0 = rgb[1];
  prim3->b0 = rgb[0];
  appendRenderPrim(1, 0x18);
  prim4 = (LINE_F4 *)g_PrimCursor;
  SetLineF4(prim4);
  prim4->x0 = x + 6;
  prim4->y0 = y;
  prim4->x1 = x + 0x80;
  prim4->y1 = y;
  prim4->x2 = x + 0x80;
  prim4->y2 = y + 0x34;
  prim4->x3 = x + 2;
  prim4->y3 = y + 0x34;
  prim4->r0 = rgb[2];
  prim4->g0 = rgb[1];
  prim4->b0 = rgb[0];
  appendRenderPrim(1, 0x1C);
}
