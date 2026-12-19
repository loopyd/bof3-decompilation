#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The body reads the work words 0x34 and 0x38 for the
 * two links, then the work byte 9 and halfwords 0x2E and 0x30 for the quad. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad shade halfword at 0x1F800006. The original keeps a pointer to the
 * cell in a saved register across the primitive calls, publishes work byte 9
 * shifted left three through it and reads the cell back through that pointer
 * for each of the three colour bytes because the primitive stores may alias
 * the cell. */
extern u16 scratchpadExtentState; /* @source 0x1F800006 @kind data */

/* Shared primitive linker at 0x80155A08, called with the work object's
 * projection words 0x34 and 0x38, kind 1 and packet sizes 0xC and 0x28. */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 */

/* Shared graphic-type query feeding the draw-mode texture-page argument. The
 * original calls it once unconditionally and a second time only when the
 * first answer is not 1. */
s32 GetGraphType(void);

/* @source 0x801EF070
 * @behavior Called by dispatchWorkState with no arguments once work bytes 0
 *           and 1 are both nonzero, after the shared helper at 0x800AF764.
 *           It reads the shared graphic type twice and selects draw-mode
 *           texture page 0x2A5 when either answer is 1 or 2, else 0xB5; it
 *           arms SetDrawMode on the shared primitive cursor at 0x8014598C with
 *           dfe 0, dtd 1 and a null texture window, then links a 0xC-byte
 *           draw-mode packet through linkGridPrimitive at the work object words
 *           0x34 and 0x38 with kind 1. It takes a fresh g_PrimCursor POLY_FT4,
 *           publishes work byte 9 shifted left three into scratchpad halfword
 *           0x1F800006, reads the work object's screen halfwords 0x2E and 0x30,
 *           seeds the primitive through SetPolyFT4 and marks it semi-transparent
 *           with a fixed 1. The four corners span work halfword 0x2E minus
 *           0x38 through plus 0x38 and work halfword 0x30 minus 0x60 through
 *           the centre value. The texture is tpage GetTPage(1, 1, 0x340, 0x100)
 *           and clut GetClut(0, 0x1FA), the uv rectangle is u 8 through 0x78
 *           and v 8 through 0x68, and the flat colour reads scratchpad halfword
 *           0x1F800006 back for each of red, green and blue. It closes with a
 *           0x28-byte quad link through linkGridPrimitive at the same work words
 *           with kind 1. Takes no arguments and returns nothing; the 0x30-byte
 *           frame keeps $ra at 0x28 and $s3 through $s0 at 0x24 through 0x18.
 *           Shape evidence: the statement order follows the exact family
 *           sibling renderGreyTexturedQuad for the corner block around work
 *           halfwords 0x2E and 0x30, with the draw-mode selection, projection
 *           links, tpage, clut and uv fields taken from the family draw
 *           siblings. The payload comparison of all 398 binaries under
 *           out/binaries found only this target's own offset 0x470, so the
 *           span has no byte-identical twin and the clone route was declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderShadedTexturedQuad(void) {
    POLY_FT4 *primitive;
    s32 graph;
    u16 x;
    u16 y;
    u16 *shade;

    if (GetGraphType() == 1 || GetGraphType() == 2) {
        graph = 0x2A5;
    } else {
        graph = 0xB5;
    }
    SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
    linkGridPrimitive(*(s32 *)(g_battle_work + 0x34), *(s32 *)(g_battle_work + 0x38), 1, 0xC);

    shade = &scratchpadExtentState;
    primitive = (POLY_FT4 *)g_PrimCursor;
    *shade = g_battle_work[9] << 3;
    x = *(u16 *)(g_battle_work + 0x2E);
    y = *(u16 *)(g_battle_work + 0x30);
    SetPolyFT4(primitive);
    SetSemiTrans(primitive, 1);

    primitive->x0 = x - 0x38;
    primitive->y0 = y - 0x60;
    primitive->x1 = x + 0x38;
    primitive->y1 = y - 0x60;
    primitive->x2 = x - 0x38;
    primitive->y2 = y;
    primitive->x3 = x + 0x38;
    primitive->y3 = y;

    primitive->tpage = GetTPage(1, 1, 0x340, 0x100);
    *(volatile u16 *)&primitive->clut = GetClut(0, 0x1FA);

    primitive->u0 = 8;
    primitive->v0 = 8;
    primitive->u1 = 0x78;
    primitive->v1 = 8;
    primitive->u2 = 8;
    primitive->v2 = 0x68;
    primitive->u3 = 0x78;
    primitive->v3 = 0x68;

    primitive->r0 = *shade;
    primitive->g0 = *shade;
    primitive->b0 = *shade;

    linkGridPrimitive(*(s32 *)(g_battle_work + 0x34), *(s32 *)(g_battle_work + 0x38), 1, 0x28);
}
