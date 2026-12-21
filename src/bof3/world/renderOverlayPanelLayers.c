#include "bof3/bof3.h"

#include <stdlib.h>

/* Scratchpad work-record pointer cell at 0x1F800044. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared overlay state byte at 0x8014933B, bound by this target's map. This
 * panel layer drawer returns immediately while the byte is zero and draws
 * both translucent layer passes otherwise. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* Shared primitive cursor published by the main executable; the pointer is
 * read and republished for every primitive this body emits. */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shared work-area reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area header fields when the counter
 * byte wraps to zero. */
extern void stateClearWorkHead(void); /* @source 0x80196070 */

/* Shared primitive-append helper at 0x8014E5A0, outside this overlay: it
 * queues a primitive of the given size at the ordering-table index. */
void appendRenderPrim(u8 arg0, u8 arg1);

/* Shared fixed-point cosine sampler at 0x801783C8, used by the second half
 * size branch. */
/* @source 0x801783C8 */
s32 mathCosineFixed(s32 arg0);

/* Shared graphic-type query used for the texture page selection. */
s32 GetGraphType(void);

/* @source 0x801F38C0
 * @behavior Overlay translucent panel layer drawer. It returns at once while
 *           the shared overlay state byte at 0x8014933B reads zero. Otherwise
 *           it loads the scratch work record through the pointer cell
 *           0x1F800044 and builds four 32-bit values on its frame: the first
 *           is half of 0x80 minus the absolute difference of 0x80 and the
 *           record counter byte +0x09; the second is half of ((0x60 plus the
 *           signed cosine sample of the counter byte minus 0x40 shifted left
 *           five, the sample shifted right seven) when that absolute
 *           difference is below 0x41, and is 0x80 minus the absolute
 *           difference otherwise; the third is the negated counter byte masked
 *           to 0x3F; the fourth is the negated counter byte shifted left one
 *           and masked to 0x3F. It then runs two layer passes indexed from
 *           four bytes apart across those values. Each pass first reserves an
 *           8-byte RECT at g_PrimCursor and advances the cursor by eight,
 *           writing the texture-window rectangle (0, 0, 0x40, 0x40), then
 *           takes the fresh cursor as a DR_MODE and installs SetDrawMode with
 *           dfe 0, dtd 1 and texture page 0x227 for graphic types 1 and 2 and
 *           0x97 otherwise, pointing at that rectangle, and queues the 0xC-byte
 *           draw-mode packet through appendRenderPrim with ordering index 4.
 *           It then emits four 0x28-byte POLY_FT4 quads through the same cursor:
 *           each is seeded with SetPolyFT4, SetShadeTex cleared, marked
 *           semi-transparent after its four corner pairs are written from the
 *           pass's stored offset, filled with the fixed UV rectangle 0/0,
 *           0xFF/0, 0/0xFF and 0xFF/0xFF, coloured with the pass's stored tint
 *           byte in all three channels, given tpage 0x1AB for graphic types 1
 *           and 2 and 0x7B otherwise and clut 0x78C0, and queued through
 *           appendRenderPrim with ordering index 4. The corner pair formulas
 *           place the four quads as a two by two panel block around the screen
 *           origin with signs (-0x80, 0x80) and (0x80, 0x180) for x and
 *           0x80/0x180 plus and minus the stored offset for y. After the four
 *           quads the pass reserves another 8-byte RECT at the cursor and
 *           advances by eight, writes the rectangle (0, 0, 0x100, 0x100), and
 *           calls SetDrawMode on the fresh cursor with dfe 0, dtd 0 and the
 *           same graphic-type texture page, then queues the 0xC-byte packet
 *           through appendRenderPrim with ordering index 4. When both passes
 *           finish it loads the work record again, advances its byte +0x09 by
 *           four, and when that byte becomes zero calls the shared work-area
 *           reset helper 0x80196070. Takes no arguments and returns nothing; its
 *           0x50-byte frame keeps $ra at +0x4C, $fp at +0x48 and $s0 through
 *           $s7 at +0x28 through +0x44.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderOverlayPanelLayers(void) {
  POLY_FT4* prim;
  RECT* rect;
  s32 values[4];
  s32 d;
  s32 h;
  s32 i;

  if (overlayDrawMode == 0) {
    return;
  }
  values[0] = (0x80 - abs(0x80 - D_1F800044[9])) >> 1;
  h = D_1F800044[9];
  d = abs(0x80 - h);
  if (d >= 0x41) {
    values[1] = 0x80 - d;
  } else {
    values[1] =
        (((mathCosineFixed((h - 0x40) << 5) >> 7) + 0x60) >> 1);
  }
  values[2] = -(D_1F800044[9] & 0x3F);
  values[3] = -((D_1F800044[9] << 1) & 0x3F);
  for (i = 0; i < 2; i++) {
    rect = (RECT*)g_PrimCursor;
    g_PrimCursor = (u8*)rect + 8;
    rect->x = 0;
    rect->y = 0;
    rect->h = 0x40;
    rect->w = 0x40;
    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1,
                GetGraphType() == 1 || GetGraphType() == 2 ? 0x227 : 0x97,
                rect);
    appendRenderPrim(4, 0xC);

    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    SetSemiTrans(prim, 1);
    prim->x0 = (s16)(-0x80 - values[i + 2]);
    prim->y0 = (s16)(values[i + 2] - 0x80);
    prim->x1 = (s16)(0x80 - values[i + 2]);
    prim->y1 = (s16)(values[i + 2] - 0x80);
    prim->x2 = (s16)(-0x80 - values[i + 2]);
    prim->y2 = (s16)(values[i + 2] + 0x80);
    prim->x3 = (s16)(0x80 - values[i + 2]);
    prim->y3 = (s16)(values[i + 2] + 0x80);
    prim->u0 = 0;
    prim->v0 = 0;
    prim->u1 = 0xFF;
    prim->v1 = 0;
    prim->u2 = 0;
    prim->v2 = 0xFF;
    prim->u3 = 0xFF;
    prim->v3 = 0xFF;
    prim->r0 = values[i];
    prim->g0 = values[i];
    prim->b0 = values[i];
    prim->tpage = GetGraphType() == 1 || GetGraphType() == 2 ? 0x1AB : 0x7B;
    prim->clut = 0x78C0;
    appendRenderPrim(4, 0x28);

    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    SetSemiTrans(prim, 1);
    prim->x0 = (s16)(0x80 - values[i + 2]);
    prim->y0 = (s16)(values[i + 2] - 0x80);
    prim->x1 = (s16)(0x180 - values[i + 2]);
    prim->y1 = (s16)(values[i + 2] - 0x80);
    prim->x2 = (s16)(0x80 - values[i + 2]);
    prim->y2 = (s16)(values[i + 2] + 0x80);
    prim->x3 = (s16)(0x180 - values[i + 2]);
    prim->y3 = (s16)(values[i + 2] + 0x80);
    prim->u0 = 0;
    prim->v0 = 0;
    prim->u1 = 0xFF;
    prim->v1 = 0;
    prim->u2 = 0;
    prim->v2 = 0xFF;
    prim->u3 = 0xFF;
    prim->v3 = 0xFF;
    prim->r0 = values[i];
    prim->g0 = values[i];
    prim->b0 = values[i];
    prim->tpage = GetGraphType() == 1 || GetGraphType() == 2 ? 0x1AB : 0x7B;
    prim->clut = 0x78C0;
    appendRenderPrim(4, 0x28);

    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    SetSemiTrans(prim, 1);
    prim->x0 = (s16)(-0x80 - values[i + 2]);
    prim->y0 = (s16)(values[i + 2] + 0x80);
    prim->x1 = (s16)(0x80 - values[i + 2]);
    prim->y1 = (s16)(values[i + 2] + 0x80);
    prim->x2 = (s16)(-0x80 - values[i + 2]);
    prim->y2 = (s16)(values[i + 2] + 0x180);
    prim->x3 = (s16)(0x80 - values[i + 2]);
    prim->y3 = (s16)(values[i + 2] + 0x180);
    prim->u0 = 0;
    prim->v0 = 0;
    prim->u1 = 0xFF;
    prim->v1 = 0;
    prim->u2 = 0;
    prim->v2 = 0xFF;
    prim->u3 = 0xFF;
    prim->v3 = 0xFF;
    prim->r0 = values[i];
    prim->g0 = values[i];
    prim->b0 = values[i];
    prim->tpage = GetGraphType() == 1 || GetGraphType() == 2 ? 0x1AB : 0x7B;
    prim->clut = 0x78C0;
    appendRenderPrim(4, 0x28);

    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    SetSemiTrans(prim, 1);
    prim->x0 = (s16)(0x80 - values[i + 2]);
    prim->y0 = (s16)(values[i + 2] + 0x80);
    prim->x1 = (s16)(0x180 - values[i + 2]);
    prim->y1 = (s16)(values[i + 2] + 0x80);
    prim->x2 = (s16)(0x80 - values[i + 2]);
    prim->y2 = (s16)(values[i + 2] + 0x180);
    prim->x3 = (s16)(0x180 - values[i + 2]);
    prim->y3 = (s16)(values[i + 2] + 0x180);
    prim->u0 = 0;
    prim->v0 = 0;
    prim->u1 = 0xFF;
    prim->v1 = 0;
    prim->u2 = 0;
    prim->v2 = 0xFF;
    prim->u3 = 0xFF;
    prim->v3 = 0xFF;
    prim->r0 = values[i];
    prim->g0 = values[i];
    prim->b0 = values[i];
    prim->tpage = GetGraphType() == 1 || GetGraphType() == 2 ? 0x1AB : 0x7B;
    prim->clut = 0x78C0;
    appendRenderPrim(4, 0x28);

    rect = (RECT*)g_PrimCursor;
    g_PrimCursor = (u8*)rect + 8;
    rect->x = 0;
    rect->y = 0;
    rect->h = 0x100;
    rect->w = 0x100;
    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
                GetGraphType() == 1 || GetGraphType() == 2 ? 0x227 : 0x97,
                rect);
    appendRenderPrim(4, 0xC);
  }
  D_1F800044[9] += 4;
  if (D_1F800044[9] == 0) {
    stateClearWorkHead();
  }
}
