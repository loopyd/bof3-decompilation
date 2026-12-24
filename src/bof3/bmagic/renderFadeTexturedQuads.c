#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern s16 scratchpadWidthState; /* @source 0x1F800008 @kind data */
extern s16 scratchpadMidYState; /* @source 0x1F80001E @kind data */
extern s16 scratchpadFarYState; /* @source 0x1F80002E @kind data */
extern s16 scratchpadExtentState; /* @source 0x1F800006 @kind data */
extern SVECTOR D_1F80001C; /* @source 0x1F80001C @kind data */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */
extern s16 D_1F800020; /* @source 0x1F800020 @kind data */
extern SVECTOR scratchpadFarXState; /* @source 0x1F80002C @kind data */
extern s16 D_1F800028; /* @source 0x1F800028 @kind data */
extern s16 D_1F800030; /* @source 0x1F800030 @kind data */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 @kind function */
extern void linkGridPrimitive(s32 x, s32 y, s32 list, s32 size); /* @source 0x80155A08 @kind function */
extern void func_8017A9E0(POLY_GT4 *primitive); /* @source 0x8017A9E0 @kind function */
extern s32 GetGraphType(void);

/* @source 0x801EF1D8
 * @behavior Draw eight bands of 32 semi-transparent textured Gouraud quads.
 *           Band angles descend from 24 through 17 in steps of 0x80, with
 *           longitude samples 1 through 32 at the same spacing. Scratchpad
 *           halfword zero supplies the radius. Fade the two edges from 129
 *           toward 1 using work byte 9 minus 16 and consecutive band counts.
 *           Project four scratchpad vectors and link draw-mode and 0x34-byte
 *           quad packets to list 2 at the fourth vector times 512 plus work
 *           words 0x34 and 0x38. Texture rows descend eight per band, offset
 *           by four times work byte A; texture columns advance eight per quad.
 *           Use tpage (0,1,0x340,0x100), clut (0,0x1FA), and draw mode 0xA5
 *           for graph types 1 and 2, otherwise 0x35. The caller at 0x801EEF74
 *           supplies no arguments and consumes no return value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFadeTexturedQuads(void)
{
    s16 *extent;
    SVECTOR *edge;
    s16 *shade;
    s16 *radii;
    SVECTOR *shape;
    POLY_GT4 *prim;
    u8 *work;
    s32 band;
    s32 count;
    s32 saved_row;
    s32 row;
    s32 lower_row;
    s32 lower_phase;
    s32 top_row;
    s32 i;
    s32 u;
    s32 phase;
    s32 sample;
    s32 x;
    s32 y;
    s32 upper;
    s32 lower;
    s32 graph;
    long depth;
    long flag;

    band = 24;
    count = 1;
    extent = &scratchpadExtentState;
    edge = &D_1F80001C;
    do {
        shade = extent + 1;
        radii = extent - 2;
        shape = edge - 1;
        lower_phase = (band - 1) << 7;
        *extent = 129;
        scratchpadWidthState = 129;
        if (count - 1 < g_battle_work[9] - 16) {
            scratchpadExtentState = g_battle_work[9] - 15 - count;
            upper = scratchpadExtentState;
            if (upper < 17) {
                scratchpadExtentState = 129 - (upper << 3);
            } else {
                scratchpadExtentState = 1;
            }
        }
        if (count < g_battle_work[9] - 16) {
            shade[0] = g_battle_work[9] - 16 - count;
            lower = shade[0];
            if (lower < 17) {
                shade[0] = 129 - (lower << 3);
            } else {
                shade[0] = 1;
            }
        }
        radii[0] = (mathCosineFixed(lower_phase) * radii[-1]) >> 12;
        radii[1] = (mathCosineFixed(band << 7) * radii[-1]) >> 12;
        edge->vx = (mathSineFixed(0) * radii[0]) >> 12;
        scratchpadMidYState = (mathCosineFixed(0) * radii[0]) >> 12;
        D_1F800020 = scratchpadEdgeZState = (u32)(mathSineFixed(lower_phase) * radii[-1]) >> 12;
        scratchpadFarXState.vx = (mathSineFixed(0) * radii[1]) >> 12;
        scratchpadFarYState = (mathCosineFixed(0) * radii[1]) >> 12;
        D_1F800030 = D_1F800028 = (u32)(mathSineFixed(band << 7) * radii[-1]) >> 12;
        row = (band - 12) << 3;
        lower_row = (band - 16) << 3;
        saved_row = lower_row;
        top_row = row;
        i = 1;
        u = 16;
        do {
            phase = i << 7;
            shape[0].vx = shape[1].vx;
            shape[0].vy = shape[1].vy;
            shape[1].vx = (mathSineFixed(phase) * radii[0]) >> 12;
            sample = mathCosineFixed(phase) * radii[0];
            shape[2].vx = shape[3].vx;
            shape[2].vy = shape[3].vy;
            shape[1].vy = sample >> 12;
            shape[3].vx = (mathSineFixed(phase) * radii[1]) >> 12;
            shape[3].vy = (mathCosineFixed(phase) * radii[1]) >> 12;
            work = g_battle_work;
            x = (shape[3].vx << 9) + FIELD_REF(s32, work, 0x34u);
            y = (shape[3].vy << 9) + FIELD_REF(s32, work, 0x38u);
            if (GetGraphType() == 1 || GetGraphType() == 2) {
                graph = 0xA5;
            } else {
                graph = 0x35;
            }
            SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
            linkGridPrimitive(x, y, 2, 0xC);
            prim = (POLY_GT4 *)g_PrimCursor;
            func_8017A9E0(prim);
            SetSemiTrans(prim, 1);
            RotTransPers4(shape, shape + 1, shape + 2, shape + 3,
                         (long *)&prim->x0, (long *)&prim->x1,
                         (long *)&prim->x2, (long *)&prim->x3, &depth, &flag);
            prim->tpage = GetTPage(0, 1, 0x340, 0x100);
            prim->clut = GetClut(0, 0x1FA);
            prim->u0 = i << 3;
            prim->v0 = top_row + (g_battle_work[0xA] << 2);
            prim->u1 = u;
            prim->v1 = top_row + (g_battle_work[0xA] << 2);
            prim->u2 = i << 3;
            prim->v2 = (g_battle_work[0xA] << 2) + saved_row + 40;
            prim->u3 = u;
            prim->v3 = (g_battle_work[0xA] << 2) + saved_row + 40;
            prim->r0 = shade[0];
            prim->g0 = shade[0];
            prim->b0 = shade[0];
            prim->r1 = shade[0];
            prim->g1 = shade[0];
            prim->b1 = shade[0];
            prim->r2 = shade[-1];
            prim->g2 = shade[-1];
            prim->b2 = shade[-1];
            prim->r3 = shade[-1];
            prim->g3 = shade[-1];
            prim->b3 = shade[-1];
            linkGridPrimitive(x, y, 2, 0x34);
            i++;
            u += 8;
        } while (i < 33);
        band--;
        count++;
    } while (band >= 17);
}
