#include "bof3/bof3.h"

/* Graphics-type query of the running executable. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* @source 0x801D2CF8
 * @behavior Draws one 0x20 by 0x28 card face at (x, y). It first installs a
 *           draw mode at g_PrimCursor whose texture page is 0x2E when the first
 *           GetGraphType query answers 1 or the second answers 2 and 0x1E
 *           otherwise, appends that 0xC-byte packet at ordering-table slot 1,
 *           and initialises the 0x14-byte sprite packet through SetSprt. The
 *           sprite carries the two coordinates, the neutral gray colour 0x80
 *           in all three colour bytes and tile 0xFF as the card back with
 *           cell (0, 0) and CLUT 0x7BC8; any other tile takes its cell u from
 *           bits 0 through 2 of the tile byte scaled by 32, its cell v from
 *           bits 3 through 7 scaled by 40, and CLUT 0x7BC9. The sprite is
 *           appended at slot 1 as 0x14 bytes. Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawCardFaceTile(s16 x, s16 y, u8 tile) {
  SPRT *sprite;
  s32 page;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    page = 0x2E;
  } else {
    page = 0x1E;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, page, 0);
  appendRenderPrim(1, 0xC);
  sprite = (SPRT *)g_PrimCursor;
  SetSprt(sprite);
  sprite->x0 = x;
  sprite->y0 = y;
  sprite->w = 0x20;
  sprite->h = 0x28;
  sprite->r0 = 0x80;
  sprite->g0 = 0x80;
  sprite->b0 = 0x80;
  if ((u8)tile == 0xFF) {
    sprite->u0 = 0;
    sprite->v0 = 0;
    sprite->clut = 0x7BC8;
  } else {
    sprite->u0 = ((u8)tile & 7) << 5;
    sprite->v0 = (((u8)tile >> 3) * 5) << 3;
    sprite->clut = 0x7BC9;
  }
  appendRenderPrim(1, 0x14);
}
