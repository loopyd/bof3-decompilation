#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */
extern s32 GetGraphType(void);
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 @kind function */
extern void seedTrianglePrimitive(void *primitive); /* @source 0x8017A97C @kind function */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 @kind function */

/* @source 0x801EFB2C
 * @behavior Draw thirty-two semi-transparent Gouraud fan triangles. Seed the
 *           scratchpad radius with sampler 0x801783C8 at phase 0x800 times
 *           thirty times work byte 9, shifted right twelve. Seed the prior
 *           rim point at phase zero and advance by 0x100 per triangle. Clear
 *           all vertex depths. Submit draw-mode and triangle packets with
 *           kind 2 at work words 0x34 and 0x38 plus the signed rim coordinates
 *           shifted right nine. Select page 0xA5 for graph types 1 and 2,
 *           otherwise 0x35. The origin colour is (64,64,1), or
 *           (65 - 8 * work byte A, 65 - 8 * work byte A, 1) in work state 3;
 *           both rim colours are (1,1,1). Restore page 0x25 for graph types
 *           1 and 2, otherwise 0x15, and append a slot-5 draw-mode packet.
 *           No incoming argument is read and no return value is produced.
 *           Work-field roles remain offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderThirtyTrianglesSampled(void)
{
    u16 *radius;
    u16 *next;
    u16 *cells;
    u16 *tint;
    SVECTOR *shape;
    POLY_G3 *prim;
    u8 *work;
    long depth;
    long flag;
    s32 unit;
    s32 graph;
    s32 phase;
    s32 i;
    s32 x;
    s32 y;
    s32 sample;
    s16 rimY;

    radius = &scratchpadTypeFlagsTable;
    sample = mathCosineFixed(0x800) * 30;
    *radius = (sample * g_battle_work[9]) >> 12;
    next = &D_1F800024;
    *next = (mathSineFixed(0) * *(s16 *)radius) >> 12;
    SPAD_REF(u16, 0x26u) = (mathCosineFixed(0) * *(s16 *)radius) >> 12;
    i = 1;
    shape = (SVECTOR *)(next - 8);
    unit = 1;
    cells = radius;
    tint = cells + 3;
    do {
        phase = i << 8;
        shape[0].vx = 0;
        shape[0].vy = 0;
        shape[0].vz = 0;
        shape[1].vz = 0;
        shape[1].vx = shape[2].vx;
        shape[1].vy = shape[2].vy;
        shape[2].vx = (mathSineFixed(phase) * *(s16 *)cells) >> 12;
        rimY = (mathCosineFixed(phase) * *(s16 *)cells) >> 12;
        shape[2].vy = rimY;
        shape[2].vz = 0;
        work = g_battle_work;
        x = (shape[2].vx >> 9) + FIELD_REF(s32, work, 0x34);
        y = (rimY >> 9) + FIELD_REF(s32, work, 0x38);
        if (GetGraphType() == unit || GetGraphType() == 2) {
            graph = 0xA5;
        } else {
            graph = 0x35;
        }
        SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
        linkGridPrimitive(x, y, 2, 0xC);
        prim = (POLY_G3 *)g_PrimCursor;
        seedTrianglePrimitive(prim);
        SetSemiTrans(prim, 1);
        if (g_battle_work[2] == 3) {
            *tint = 65 - (g_battle_work[0xA] << 3);
            prim->r0 = *tint;
            prim->g0 = *tint;
            prim->b0 = unit;
        } else {
            prim->r0 = 64;
            prim->g0 = 64;
            prim->b0 = unit;
        }
        prim->r1 = unit;
        prim->g1 = unit;
        prim->b1 = unit;
        prim->r2 = unit;
        prim->g2 = unit;
        prim->b2 = unit;
        RotTransPers3(shape, shape + 1, shape + 2, (long *)&prim->x0,
                     (long *)&prim->x1, (long *)&prim->x2, &depth, &flag);
        linkGridPrimitive(x, y, 2, 0x1C);
        i++;
    } while (i < 0x21);
    if (GetGraphType() == 1 || GetGraphType() == 2) {
        graph = 0x25;
    } else {
        graph = 0x15;
    }
    SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
    GpuAppendPrim(5, 0xC);
}
