#include "bof3/bof3.h"

/* Graphics-type query of the running executable. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Main-executable sprite emitter whose body fills one GT quad from the sprite
 * record table entry the id selects and appends it at slot 1 as 0x14 bytes. */
extern void func_801AF2A0(s16 x, s16 y, u8 sprite_id,
                          u8 flags); /* @source 0x801AF2A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* @source 0x801D9B80
 * @behavior Draws a textured window frame at (x, y) sized by the cell counts
 *           cellW and cellH: five stretched sprites are each preceded by their
 *           own draw mode at g_PrimCursor whose texture page is 0x2D when the
 *           first GetGraphType query answers 1 or the second answers 2 and
 *           0x1D otherwise, with dfe 0 and dtd 0, an 8-by-8 texture window RECT
 *           and a 0xC-byte append at ordering-table slot 1. The first sprite
 *           is the top edge with window (0x70, 0x98) at (x + 0x10, y), width
 *           (cellW - 4) * 8 and height 8; the second the bottom edge with
 *           window (0x98, 0xA0) at (x + 0x10, y + (cellH - 1) * 8) and the same
 *           width; the third the left edge with window (0xB0, 0x98) at (x, y +
 *           0x10) and width 8 with height (cellH - 4) * 8; the fourth the right
 *           edge with window (0xB0, 0xA0) at (x + (cellW - 1) * 8, y + 0x10)
 *           and the same height; and the fifth the inner area with window
 *           (0x70, 0xA0) at (x + 8, y + 8), width (cellW - 2) * 8 and height
 *           (cellH - 2) * 8. Every sprite is stamped by SetSprt, carries CLUT
 *           GetClut(0xB0, 0x1E1), cell 0,0 and gray 0x80 in its three colour
 *           bytes, and is appended at slot 1 as 0x14 bytes. A sixth draw mode
 *           restores the whole-page window (0, 0, 0x100, 0x100) and appends its
 *           0xC-byte packet. The four corners then follow through
 *           func_801AF2A0 with flags 1: 0x23 at (x, y), 0x26 at (x + (cellW - 2)
 *           * 8, y), 0x27 at (x, y + (cellH - 2) * 8) and 0x29 at both offsets.
 *           Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTiledPanelFrame(s16 x, s16 y, u8 cellW, u8 cellH) {
  SPRT *prim;
  RECT texture_window;
  /* Keeps the original 0x48 stack frame layout. */
  RECT extra_window;

  texture_window.x = 0x70;
  texture_window.y = 0x98;
  texture_window.h = 8;
  texture_window.w = 8;
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0,
              (GetGraphType() == 1 || GetGraphType() == 2) ? 0x2D : 0x1D,
              &texture_window);
  appendRenderPrim(1, 0xC);
  prim = (SPRT *)g_PrimCursor;
  SetSprt(prim);
  prim->x0 = x + 0x10;
  prim->y0 = y;
  prim->u0 = 0;
  prim->v0 = 0;
  prim->w = ((cellW & 0xFF) - 4) * 8;
  prim->h = 8;
  prim->clut = GetClut(0xB0, 0x1E1);
  prim->r0 = 0x80;
  prim->g0 = 0x80;
  prim->b0 = 0x80;
  appendRenderPrim(1, 0x14);

  texture_window.x = 0x98;
  texture_window.y = 0xA0;
  texture_window.h = 8;
  texture_window.w = 8;
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0,
              (GetGraphType() == 1 || GetGraphType() == 2) ? 0x2D : 0x1D,
              &texture_window);
  appendRenderPrim(1, 0xC);
  prim = (SPRT *)g_PrimCursor;
  SetSprt(prim);
  prim->x0 = x + 0x10;
  prim->y0 = y + ((cellH & 0xFF) - 1) * 8;
  prim->u0 = 0;
  prim->v0 = 0;
  prim->w = ((cellW & 0xFF) - 4) * 8;
  prim->h = 8;
  prim->clut = GetClut(0xB0, 0x1E1);
  prim->r0 = 0x80;
  prim->g0 = 0x80;
  prim->b0 = 0x80;
  appendRenderPrim(1, 0x14);

  texture_window.x = 0xB0;
  texture_window.y = 0x98;
  texture_window.h = 8;
  texture_window.w = 8;
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0,
              (GetGraphType() == 1 || GetGraphType() == 2) ? 0x2D : 0x1D,
              &texture_window);
  appendRenderPrim(1, 0xC);
  prim = (SPRT *)g_PrimCursor;
  SetSprt(prim);
  prim->x0 = x;
  prim->y0 = y + 0x10;
  prim->u0 = 0;
  prim->v0 = 0;
  prim->w = 8;
  prim->h = ((cellH & 0xFF) - 4) * 8;
  prim->clut = GetClut(0xB0, 0x1E1);
  prim->r0 = 0x80;
  prim->g0 = 0x80;
  prim->b0 = 0x80;
  appendRenderPrim(1, 0x14);

  texture_window.x = 0xB0;
  texture_window.y = 0xA0;
  texture_window.h = 8;
  texture_window.w = 8;
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0,
              (GetGraphType() == 1 || GetGraphType() == 2) ? 0x2D : 0x1D,
              &texture_window);
  appendRenderPrim(1, 0xC);
  prim = (SPRT *)g_PrimCursor;
  SetSprt(prim);
  prim->x0 = x + ((cellW & 0xFF) - 1) * 8;
  prim->y0 = y + 0x10;
  prim->u0 = 0;
  prim->v0 = 0;
  prim->w = 8;
  prim->h = ((cellH & 0xFF) - 4) * 8;
  prim->clut = GetClut(0xB0, 0x1E1);
  prim->r0 = 0x80;
  prim->g0 = 0x80;
  prim->b0 = 0x80;
  appendRenderPrim(1, 0x14);

  texture_window.x = 0x70;
  texture_window.y = 0xA0;
  texture_window.h = 8;
  texture_window.w = 8;
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0,
              (GetGraphType() == 1 || GetGraphType() == 2) ? 0x2D : 0x1D,
              &texture_window);
  appendRenderPrim(1, 0xC);
  prim = (SPRT *)g_PrimCursor;
  SetSprt(prim);
  prim->x0 = x + 8;
  prim->y0 = y + 8;
  prim->u0 = 0;
  prim->v0 = 0;
  prim->w = ((cellW & 0xFF) - 2) * 8;
  prim->h = ((cellH & 0xFF) - 2) * 8;
  prim->clut = GetClut(0xB0, 0x1E1);
  prim->r0 = 0x80;
  prim->g0 = 0x80;
  prim->b0 = 0x80;
  appendRenderPrim(1, 0x14);

  texture_window.y = 0;
  texture_window.x = 0;
  texture_window.h = 0x100;
  texture_window.w = 0x100;
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0,
              (GetGraphType() == 1 || GetGraphType() == 2) ? 0x2D : 0x1D,
              &texture_window);
  appendRenderPrim(1, 0xC);

  func_801AF2A0((s16)x, (s16)y, 0x23, 1);
  func_801AF2A0((s16)(x + ((cellW & 0xFF) - 2) * 8), (s16)y, 0x26, 1);
  func_801AF2A0((s16)x, (s16)(y + ((cellH & 0xFF) - 2) * 8), 0x27, 1);
  func_801AF2A0((s16)(x + ((cellW & 0xFF) - 2) * 8),
                (s16)(y + ((cellH & 0xFF) - 2) * 8), 0x29, 1);
}
