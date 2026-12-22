#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Shared graphics-mode probe; the shipped PsyQ headers omit its prototype. */
s32 GetGraphType(void);

extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern s32 renderPairXState; /* @source 0x80149308 @kind data */
extern s16 renderCellYState; /* @source 0x8014930E @kind data */
extern u16 D_801F3338[]; /* @source 0x801F3338 @kind data */
extern u8 D_801F3344[]; /* @source 0x801F3344 @kind data */
extern u8 D_801F3345[]; /* @source 0x801F3345 @kind data */
extern void appendCurrentBufferChain(u32 primitive_size); /* @source 0x801F3288 */

/* @source 0x801F2C90
 * @behavior Overlay work-step draw handler: taking the shared primitive cursor
 *           it builds a texture-window RECT at x 0xE0, y 0, w 0x20, h 0x20,
 *           arms SetDrawMode with dfe 0, dtd 0, the GetGraphType texture page
 *           (0x225 on types 1 and 2, 0x95 otherwise) and that window, appends
 *           the 0xC-byte mode to ordering table 7 and builds a 0x28-byte
 *           textured quad over x 0..0x140, y 0x38..0x58 with texture corners
 *           0..0xFF and 0..0x40, clut 0x7900 and the same page choice, then
 *           appends it to table 7. It repeats the window as 0..0x100 in both
 *           axes, arms the same page choice with dtd 0 and builds three
 *           0x28-byte textured quads of full texture extent at y 0..0x40 whose
 *           x span starts at the low byte of shared counter D_80143E6C
 *           shifted right 3, biased by -0x100 and advanced by 0x100 for each
 *           quad, with page 0x229 on types 1 and 2 and 0x99 otherwise and clut
 *           0x7980, linking each through appendCurrentBufferChain with size
 *           0x28. It then arms a dtd 1 draw mode with page 0x2A5 on types 1 and
 *           2 and 0xB5 otherwise and no texture window, links a 0xC-byte mode,
 *           computes the vertical bias -((renderPairXState - 0x2D0000) >> 15) and
 *           walks four 0x24-byte Gouraud quads over the five x coordinates at
 *           0x801F3338 and the byte tables 0x801F3344/0x801F3345: y0 and y1
 *           are 0x40, y2 and y3 are the table bytes plus that bias, the top
 *           two vertices are white 0xFF and the bottom two black, and each quad
 *           links through appendCurrentBufferChain with size 0x24. A final
 *           dtd 0 draw mode with the same page choice and a 0xC-byte mode link
 *           precede two cell-stamping loops over columns 0x2D..0x30 of the
 *           dword cell array at 0x80104030 with row stride byte 0x80104000:
 *           the first walks rows 0..9, storing 0x20202020 in row renderCellYState+3
 *           and a gradient word built from ((row+1)/2+0x20) in the high
 *           channels and (row/2+0x20) in the low channels in row
 *           renderCellYState+row+4; the second walks rows 0..13 and mirrors that
 *           around renderCellYState with the two channel values swapped and rows
 *           renderCellYState-3 and renderCellYState-row-4. Takes no arguments and returns
 *           nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderMapScrollBands(void) {
  RECT* window;
  POLY_FT4* prim;
  POLY_G4* quad;
  s32 i;
  s32 adjust;
  s32 col;
  s32 width;
  s32 base;
  s32 row0;
  s32 row1;
  s16* focus;
  s32 x;

  window = (RECT*)g_PrimCursor;
  g_PrimCursor = (u8*)(window + 1);
  window->x = 0xE0;
  window->y = 0;
  window->h = 0x20;
  window->w = 0x20;
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
              GetGraphType() == 1 || GetGraphType() == 2 ? 0x225 : 0x95,
              window);
  appendRenderPrim(7, 0xC);

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 1);
  prim->x0 = 0;
  prim->y0 = 0x38;
  prim->x1 = 0x140;
  prim->y1 = 0x38;
  prim->x2 = 0;
  prim->y2 = 0x58;
  prim->x3 = 0x140;
  prim->y3 = 0x58;
  prim->u0 = 0;
  prim->v0 = 0;
  prim->u1 = 0xFF;
  prim->v1 = 0;
  prim->u2 = 0;
  prim->v2 = 0x40;
  prim->u3 = 0xFF;
  prim->v3 = 0x40;
  prim->tpage =
      GetGraphType() == 1 || GetGraphType() == 2 ? 0x225 : 0x95;
  prim->clut = 0x7900;
  appendRenderPrim(7, 0x28);

  window = (RECT*)g_PrimCursor;
  g_PrimCursor = (u8*)(window + 1);
  window->x = 0;
  window->y = 0;
  window->h = 0x100;
  window->w = 0x100;
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
              GetGraphType() == 1 || GetGraphType() == 2 ? 0x225 : 0x95,
              window);
  appendRenderPrim(7, 0xC);

  for (i = 0; i < 3; i++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 1);
    x = ((D_80143E6C >> 3) & 0xFF) + (i - 1) * 0x100;
    prim->y0 = 0;
    prim->y1 = 0;
    prim->y2 = 0x40;
    prim->y3 = 0x40;
    prim->u0 = 0;
    prim->v0 = 0;
    prim->u1 = 0xFF;
    prim->v1 = 0;
    prim->u2 = 0;
    prim->v2 = 0x40;
    prim->u3 = 0xFF;
    prim->v3 = 0x40;
    prim->x0 = x;
    prim->x1 = x + 0x100;
    prim->x2 = x;
    prim->x3 = x + 0x100;
    prim->tpage =
        GetGraphType() == 1 || GetGraphType() == 2 ? 0x229 : 0x99;
    prim->clut = 0x7980;
    appendCurrentBufferChain(0x28);
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1,
              GetGraphType() == 1 || GetGraphType() == 2 ? 0x2A5 : 0xB5,
              0);
  appendCurrentBufferChain(0xC);

  adjust = -((renderPairXState - 0x2D0000) >> 15);
  quad = (POLY_G4*)g_PrimCursor;
  for (i = 0; i < 4; i++) {
    SetPolyG4(&quad[i]);
    SetSemiTrans(&quad[i], 1);
    quad[i].x0 = D_801F3338[i];
    quad[i].y0 = 0x40;
    quad[i].x1 = D_801F3338[i + 1];
    quad[i].y1 = 0x40;
    quad[i].x2 = D_801F3338[i];
    quad[i].y2 = D_801F3344[i] + adjust;
    quad[i].x3 = D_801F3338[i + 1];
    quad[i].y3 = D_801F3345[i] + adjust;
    quad[i].r0 = 0xFF;
    quad[i].g0 = 0xFF;
    quad[i].b0 = 0xFF;
    quad[i].r1 = 0xFF;
    quad[i].g1 = 0xFF;
    quad[i].b1 = 0xFF;
    quad[i].r2 = 0;
    quad[i].g2 = 0;
    quad[i].b2 = 0;
    quad[i].r3 = 0;
    quad[i].g3 = 0;
    quad[i].b3 = 0;
    appendCurrentBufferChain(0x24);
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
              GetGraphType() == 1 || GetGraphType() == 2 ? 0x2A5 : 0xB5,
              0);
  appendCurrentBufferChain(0xC);

  for (i = 0, focus = &renderCellYState; i < 10; i++) {
    base = *focus;
    row0 = base + 3;
    row1 = base + 4 + i;
    for (col = 0x2D; col < 0x31; col++) {
      width = PSX_PTR(u8, 0x80104000u)[0];
      *(u32*)(0x80104030u + col * 4u + (row0 * width) * 4u) = 0x20202020u;
      *(u32*)(0x80104030u + col * 4u + (row1 * width) * 4u) =
          ((i + 1) / 2 + 0x20) << 24 | ((i + 1) / 2 + 0x20) << 16 |
          (i / 2 + 0x20) << 8 | (i / 2 + 0x20);
    }
  }

  for (i = 0, focus = &renderCellYState; i < 0xE; i++) {
    base = *focus;
    row0 = base - 3;
    row1 = base - 4 - i;
    for (col = 0x2D; col < 0x31; col++) {
      width = PSX_PTR(u8, 0x80104000u)[0];
      *(u32*)(0x80104030u + col * 4u + (row0 * width) * 4u) = 0x20202020u;
      *(u32*)(0x80104030u + col * 4u + (row1 * width) * 4u) =
          (i / 2 + 0x20) << 24 | (i / 2 + 0x20) << 16 |
          ((i + 1) / 2 + 0x20) << 8 | ((i + 1) / 2 + 0x20);
    }
  }
}
