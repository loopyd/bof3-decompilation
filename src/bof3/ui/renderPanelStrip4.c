#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Graphics-type query of the running executable. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Flat-rectangle emitter of the resident executable. */
extern void fillFlatRectangle(s16 arg0, s16 arg1, s16 arg2, s16 arg3,
                          s32 arg4); /* @source 0x801AEBA0 */

/* @source 0x801D8A40
 * @behavior Draws the shared translucent panel strip at the masked coordinates
 *           (arg0, arg1) sized arg2 by arg3. It reserves the 0x10-by-0x10
 *           texture window at (0, 0xF0) at g_PrimCursor, then builds four
 *           textured quads around the rectangle: the left edge, the top and
 *           bottom span, the right-inner span at the horizontal midpoint of
 *           arg2 and the right edge. Every quad has CLUT column arg4 * 32 +
 *           0x10, flat colour 0xAC, texture page 0xF after a GetGraphType
 *           query and is appended at ordering-table slot 1 as 0x28 bytes.
 *           Finally it reserves a 0x100-by-0x100 texture window, installs its
 *           draw mode and fills the inner rectangle from (arg0 + 2, arg1 + 2)
 *           with width arg2 - 4 and height arg3 - 4 through fillFlatRectangle.
 *           The 0x54C bytes equal the partial lifts at 0x801D6090 in
 *           emi/etc/shisu/00 and 0x801D1E54 in emi/etc/sisyou/00, so the body
 *           carries no target-specific literal and keeps their statement order
 *           and spelling.
 * @status partial
 * @match 92.92
 * @residual 315 of 339 instructions match at the exact 0x54C-byte size and the
 *           original 0x78 frame. The six remaining regions are scheduling: the
 *           first quad materialises the GetClut row constant 0x1E1 five
 *           instructions early and defers the left-edge add and the arg1/arg3
 *           reloads past the colour stores; the third quad hoists the
 *           right-inner edge chain, the clut argument and the odd-width load
 *           above its y0 store; and the fourth quad forwards the y2/v2 stores
 *           without the two reloads the original emits.
 */
void renderPanelStrip(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4)
{
    RECT*     texture_window;
    POLY_FT4* primitive;
    s32       x;
    s32       bottom_y;
    s32       half_copy;
    s32       sy;
    s32       clut_x;
    s32       left_x;
    s32       bottom_v;
    u8        strip_v;
    u16       odd16;
    u16       narrow_width;
    s32       y2_read;
    u16       v2_read;
    s32       width_plus_1;
    s32       odd_width;
    s32       right_base;
    s32       two;
    s32       sx;

    texture_window = (RECT*)g_PrimCursor;
    g_PrimCursor = (u8*)(texture_window + 1);
    texture_window->y = 0xf0;
    texture_window->x = 0;
    texture_window->w = 0x10;
    texture_window->h = 0x10;

    sx = (s32)(u16)arg0;
    sy = (s32)(u16)arg1;

    if (GetGraphType() != 1) {
        GetGraphType();
    }

    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, 0xf, texture_window);
    appendRenderPrim(1u, 0x0cu);

    primitive = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(primitive);
    SetSemiTrans(primitive, 1);
    clut_x = ((s32)arg4 << 5) + 0x10;
    two = 2;
    primitive->x0 = (s16)sx;
    primitive->y0 = (s16)sy;
    primitive->y1 = (s16)sy;
    primitive->x2 = (s16)sx;
    left_x = arg0 + two;
    primitive->x1 = (s16)left_x;
    primitive->x3 = (s16)left_x;
    primitive->u0 = 0u;
    primitive->v0 = 0u;
    primitive->v1 = 0u;
    primitive->u2 = 0u;
    primitive->r0 = 0xacu;
    primitive->g0 = 0xacu;
    primitive->b0 = 0xacu;
    bottom_v = arg3 + 1;
    bottom_y = arg1 + bottom_v;
    strip_v = (u8)bottom_v;
    primitive->y2 = (s16)bottom_y;
    primitive->y3 = (s16)bottom_y;
    primitive->u1 = 2u;
    primitive->v2 = strip_v;
    primitive->u3 = 2u;
    primitive->v3 = strip_v;
    primitive->y0 += two;
    primitive->y2 -= 3;
    primitive->v0 += two;
    primitive->v2 -= 3;
    primitive->clut = GetClut(clut_x, 0x1e1);

    width_plus_1 = arg2 + 1;
    narrow_width = (u16)width_plus_1;

    if (GetGraphType() != 1) {
        GetGraphType();
    }

    primitive->tpage = 0x0fu;
    appendRenderPrim(1u, 0x28u);
    x = ((s32)narrow_width - 4) >> 1;

    odd_width = (arg2 - 3) & 1;
    odd16 = (u16)odd_width;
    primitive = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(primitive);
    SetSemiTrans(primitive, 1);
    primitive->x0 = (s16)left_x;
    primitive->y0 = (s16)sy;
    primitive->x1 = (s16)(x + left_x);
    half_copy = x;
    primitive->y1 = (s16)sy;
    primitive->x2 = (s16)left_x;
    primitive->y2 = (s16)bottom_y;
    primitive->x3 = (s16)(x + left_x);
    primitive->y3 = (s16)bottom_y;
    primitive->u0 = 0u;
    primitive->v0 = 0u;
    primitive->u1 = (u8)half_copy;
    primitive->v1 = 0u;
    primitive->u2 = 0u;
    primitive->v2 = strip_v;
    primitive->u3 = (u8)half_copy;
    primitive->v3 = strip_v;
    primitive->r0 = 0xacu;
    primitive->g0 = 0xacu;
    primitive->b0 = 0xacu;
    primitive->clut = GetClut(clut_x, 0x1e1);

    if (GetGraphType() != 1) {
        GetGraphType();
    }

    primitive->tpage = 0x0fu;
    appendRenderPrim(1u, 0x28u);

    primitive = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(primitive);
    SetSemiTrans(primitive, 1);
    right_base = arg0 + half_copy;
    primitive->y0 = (s16)sy;
    primitive->x0 = (s16)(right_base + two);
    x = half_copy + odd_width;
    primitive->x1 = (s16)(right_base + (x + two));
    primitive->y1 = (s16)sy;
    primitive->x2 = (s16)(right_base + two);
    primitive->y2 = (s16)bottom_y;
    primitive->x3 = (s16)(right_base + (x + two));
    primitive->y3 = (s16)bottom_y;
    primitive->u0 = 0u;
    primitive->v0 = 0u;
    primitive->u1 = (u8)(half_copy + odd16);
    primitive->v1 = 0u;
    primitive->u2 = 0u;
    primitive->v2 = strip_v;
    primitive->u3 = (u8)(half_copy + odd16);
    primitive->v3 = strip_v;
    primitive->r0 = 0xacu;
    primitive->g0 = 0xacu;
    primitive->b0 = 0xacu;
    primitive->clut = GetClut(clut_x, 0x1e1);

    if (GetGraphType() != 1) {
        GetGraphType();
    }

    primitive->tpage = 0x0fu;
    appendRenderPrim(1u, 0x28u);

    primitive = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(primitive);
    SetSemiTrans(primitive, 1);
    primitive->y2 = (s16)bottom_y;
    y2_read = primitive->y2;
    primitive->v2 = strip_v;
    v2_read = primitive->v2;
    primitive->x0 = (s16)(arg0 + width_plus_1 - two);
    primitive->x2 = (s16)(arg0 + width_plus_1 - two);
    primitive->x1 = (s16)(arg0 + width_plus_1);
    primitive->y1 = (s16)sy;
    primitive->x3 = (s16)(arg0 + width_plus_1);
    primitive->y3 = (s16)bottom_y;
    primitive->y0 = (s16)sy;
    primitive->u0 = 0u;
    primitive->v0 = 0u;
    primitive->u1 = 2u;
    primitive->v1 = 0u;
    primitive->u2 = 0u;
    primitive->u3 = 2u;
    primitive->v3 = strip_v;
    primitive->r0 = 0xacu;
    primitive->g0 = 0xacu;
    primitive->b0 = 0xacu;
    primitive->y1 += two;
    primitive->y3 -= 3;
    primitive->y2 = (s16)(y2_read - 1);
    primitive->v1 += two;
    primitive->v2 = (u8)(v2_read - 1);
    primitive->v3 -= 3;
    primitive->clut = GetClut(clut_x, 0x1e1);

    if (GetGraphType() != 1) {
        GetGraphType();
    }

    primitive->tpage = 0x0fu;
    appendRenderPrim(1u, 0x28u);

    texture_window = (RECT*)g_PrimCursor;
    g_PrimCursor = (u8*)(texture_window + 1);
    texture_window->x = 0;
    texture_window->y = 0;
    texture_window->w = 0x100;
    texture_window->h = 0x100;

    if (GetGraphType() != 1) {
        GetGraphType();
    }

    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, 0xf, texture_window);
    appendRenderPrim(1u, 0x0cu);
    fillFlatRectangle((s16)left_x, (s16)(arg1 + two), (s16)(arg2 - 4), (s16)(arg3 - 4), 0);
}
