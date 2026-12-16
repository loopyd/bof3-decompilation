#include "bof3/bof3.h"

/* Graphics-type query of the running executable. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Six-byte entries of the overlay tile atlas, one per piece: the atlas cell
 * u and v, the sprite width and height, the palette column scaled by 16 and
 * the palette row offset. Pieces 6 through 13 are the 8x8 window tiles that
 * drawWindowFrame, drawSmallWindowFrame and renderActiveSlotBar repeat around
 * their frames. */
extern u8 D_801DAE88[]; /* @source 0x801DAE88 @kind data */

/* @source 0x801D875C
 * @behavior Emits one atlas piece of this overlay as a free-size sprite at
 *           (x, y) into the shared primitive cursor. GetGraphType selects the
 *           draw-mode texture page, keeping 0x2E when a query answers 1 or a
 *           second query answers 2 and 0x1E otherwise; the page is installed
 *           with dfe 0, dtd 0 and no texture window, and that 0xC-byte
 *           draw-mode packet is appended at ordering-table slot 1. SetSprt
 *           then initialises the 0x14-byte sprite at the advanced cursor,
 *           which takes the position from the two coordinates and the six
 *           bytes of entry piece of D_801DAE88 as its cell u and v, its width
 *           and height and its CLUT, the CLUT being the palette row offset
 *           plus 0x1E0 shifted up by six and ORed with the palette column
 *           shifted down by four. All three colour bytes are the neutral gray
 *           0x80 and the sprite is appended at slot 1 as 0x14 bytes. The
 *           0x30-byte frame keeps $s0 through $s3 and $ra across the five
 *           calls. Its in-image callers drawWindowFrame, drawSmallWindowFrame
 *           and renderActiveSlotBar pass pieces 6 through 13, the corner and
 *           edge tiles of their frames.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawWindowTilePiece(s16 x, s16 y, u8 piece) {
  s32 offset;
  s32 page;
  SPRT *sprite;

  if (GetGraphType() == 1) {
    page = 0x2E;
  } else if (GetGraphType() == 2) {
    page = 0x2E;
  } else {
    page = 0x1E;
  }

  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, page, 0);
  appendRenderPrim(1, 0xC);

  sprite = (SPRT *)g_PrimCursor;
  SetSprt(sprite);

  offset = piece * 6;
  sprite->x0 = x;
  sprite->y0 = y;
  sprite->u0 = D_801DAE88[offset + 0];
  sprite->v0 = D_801DAE88[offset + 1];
  sprite->w = D_801DAE88[offset + 2];
  sprite->h = D_801DAE88[offset + 3];
  sprite->clut = ((D_801DAE88[offset + 5] + 0x1E0) << 6) |
                 (D_801DAE88[offset + 4] >> 4);
  sprite->r0 = 0x80;
  sprite->g0 = 0x80;
  sprite->b0 = 0x80;
  appendRenderPrim(1, 0x14);
}
