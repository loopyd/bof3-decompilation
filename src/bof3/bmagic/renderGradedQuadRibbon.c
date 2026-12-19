#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s32 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern s32 scratchpadWidthState; /* @source 0x1F800008 @kind data */
extern s32 scratchpadCentreYState; /* @source 0x1F80000C @kind data */

extern u16 scratchpadVectors; /* @source 0x1F800014 @kind data */
extern u16 scratchpadEdgeYState; /* @source 0x1F800016 @kind data */
extern u16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */
extern u16 D_1F80001C; /* @source 0x1F80001C @kind data */
extern u16 scratchpadMidYState; /* @source 0x1F80001E @kind data */
extern u16 D_1F800020; /* @source 0x1F800020 @kind data */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */
extern u16 scratchpadBandYState; /* @source 0x1F800026 @kind data */
extern u16 D_1F800028; /* @source 0x1F800028 @kind data */
extern u16 scratchpadFarXState; /* @source 0x1F80002C @kind data */
extern u16 scratchpadFarYState; /* @source 0x1F80002E @kind data */
extern u16 D_1F800030; /* @source 0x1F800030 @kind data */

extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 @kind function */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 @kind function */

/* @source 0x801EFC44
 * @behavior Layered translucent Gouraud ribbon drawn by callInvokePairPop when
 *           work bytes 0 and 2 are nonzero and work byte 2 is below three,
 *           after renderWorkObjectMatrix has installed the work record's
 *           transform. It reads the work object through the pointer cell at
 *           0x1F800044 once per access group. Before the pass loop it publishes
 *           phase ((u8)work byte 0xB & 0x1F) << 7 into 0x1F80000C, radius
 *           0xC0 - 2 * work byte 9 into 0x1F800000 and depth -12 * work byte 9
 *           into 0x1F800008, keeps the work byte 0xA doubled as the carried
 *           width, and samples phase zero through both samplers at that radius
 *           into the seed vector at frame halfwords 0x28, 0x2A and 0x2C. The
 *           loop index runs from one while below the unsigned work byte 0xA;
 *           each pass recomputes the three scalar cells from the differences of
 *           work bytes 0xB and 9 against the index, keeps the far quad edge at
 *           the saved seed vector with z offsets from the previous width, and
 *           samples the near edge at the recomputed phase and radius. It draws
 *           four translucent POLY_G4 quads through SetPolyG4, SetSemiTrans and
 *           RotTransPers4, linking a 0xC-byte draw-mode packet before the first
 *           and before the fourth quad and a 0x24-byte packet after each quad,
 *           all at the origin formed from the far edge's x and y shifted left
 *           nine plus work words 0x34 and 0x38. The tint byte takes 0xC0 minus
 *           twelve times a clamped counter and the shade cell takes 0x30 minus
 *           three times that counter when work byte 2 is 2, otherwise the tint
 *           is 0xC0 minus twelve times the index and the shade cell is 0x30
 *           minus three times the index; the four quads distribute those two
 *           values and white one across their corners, with the trailing pairs
 *           white on the first pass. Every pass updates the far seed vector, the
 *           seed z and the carried width for the next pass. Takes no arguments,
 *           returns nothing and keeps an 0x88-byte frame with $ra, $fp, $s7..$s0,
 *           the three seed halfwords, the projection depth and flag words, the
 *           carried width and the two origin words. The tint branch points,
 *           depth offsets, clamp bounds and quad layout come from this span's own
 *           bytes; statement order and operand forms follow the family lift
 *           renderTintedQuadRibbon, a partial lift recorded at 72.41 percent
 *           whose four-quad pass layout and first-pass white rule share this shape.
 *           The matched-instruction residual is
 *           the loop-frame and pass scheduling order: the carried previous
 *           width update sits after the fourth link instead of before the
 *           fourth near-vertex copy, and the opening scalar stores and tint
 *           branch schedule in a different instruction order at the same
 *           2436-byte size.
 * @status partial
 * @match 87.68
 * @residual 534 of 609 instructions match at the original 2436-byte size;
 *           first difference at +0x84 where the opening width computation and
 *           loop guard schedule differently, with the remaining differences
 *           in pass-frame register order and the tint branch layout.
 */
void renderGradedQuadRibbon(void) {
    s32 i;
    s32 *cells;
    s32 *firstCells;
    SVECTOR *far;
    POLY_G4 *prim;
    u8 *work;
    SVECTOR seed;
    s32 oldWidth;
    s32 newWidth;
    s32 phase;
    s32 depthA;
    s32 depthB;
    s32 depthC;
    s32 depthD;
    s32 tint;
    s32 originX;
    s32 originY;
    s32 tpage;
    s32 one;
    long depth;
    long flag;

    firstCells = &scratchpadCentreYState;
    firstCells[0] = (g_battle_work[0xB] & 0x1F) << 7;
    scratchpadTypeFlagsTable = 0xC0 - (g_battle_work[9] << 1);
    scratchpadWidthState = -(g_battle_work[9] * 12);
    seed.vx = (mathSineFixed(firstCells[0]) * scratchpadTypeFlagsTable) >> 12;
    seed.vy = (mathCosineFixed(firstCells[0]) * scratchpadTypeFlagsTable) >> 12;
    seed.vz = scratchpadWidthState;
    oldWidth = g_battle_work[0xA] << 1;
    far = (SVECTOR *)&D_1F80001C;
    one = 1;
    cells = firstCells;
    for (i = 1; i < g_battle_work[0xA]; i++) {
        work = g_battle_work;
        phase = ((work[0xB] - i) & 0x1F) << 7;
        cells[0] = phase;
        cells[-3] = 0xC0 - ((work[9] - i) << 1);
        cells[-1] = -((work[9] - i) * 12);
        newWidth = work[0xA] * 3 - i / 2;
        {
            u16 qx;
            u16 qy;
            u16 qz;
            qx = seed.vx;
            qy = seed.vy;
            qz = seed.vz;
            far[0].vx = qx;
            far[0].vy = qy;
            far[2].vx = qx;
            far[2].vy = qy;
            far[0].vz = qz - oldWidth;
            far[2].vz = qz - oldWidth / 2;
        }
        far[-1].vx = (mathSineFixed(phase) * cells[-3]) >> 12;
        far[-1].vy = (mathCosineFixed(cells[0]) * cells[-3]) >> 12;
        far[1].vx = far[-1].vx;
        far[1].vy = far[-1].vy;
        depthA = cells[-1];
        far[-1].vz = depthA - newWidth;
        far[2].vz = depthA - newWidth / 2;
        originX = (far[2].vx << 9) + *(s32 *)(g_battle_work + 0x34);
        originY = (far[2].vy << 9) + *(s32 *)(g_battle_work + 0x38);
        if (GetGraphType() == 1 || GetGraphType() == 2) {
            tpage = 0xA5;
        } else {
            tpage = 0x35;
        }
        SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
        linkGridPrimitive(originX, originY, 0, 0xC);
        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        RotTransPers4((SVECTOR *)&scratchpadVectors, (SVECTOR *)&scratchpadVectors + 1,
                      (SVECTOR *)&scratchpadVectors + 2,
                      (SVECTOR *)&scratchpadVectors + 3, (long *)&prim->x0,
                      (long *)&prim->x1, (long *)&prim->x2,
                      (long *)&prim->x3, &depth, &flag);
        if (g_battle_work[2] == 2) {
            tint = (i - 0x18) + g_battle_work[9];
            scratchpadAngleState = tint;
            if (tint >= 0x11) {
                tint = 0xF;
                scratchpadAngleState = tint;
            }
            tint = 0xC0 - tint * 12;
            scratchpadAngleState = 0x30 - scratchpadAngleState * 3;
            prim->r0 = one;
        } else {
            scratchpadAngleState = 0x30 - i * 3;
            tint = 0xC0 - i * 12;
            prim->r0 = one;
        }
        prim->g0 = one;
        prim->b0 = one;
        prim->r1 = one;
        prim->g1 = one;
        prim->b1 = one;
        prim->r2 = tint;
        prim->g2 = scratchpadAngleState;
        prim->b2 = scratchpadAngleState;
        if (i == one) {
            prim->r3 = i;
            prim->g3 = i;
            prim->b3 = i;
        } else {
            prim->r3 = tint;
            prim->g3 = scratchpadAngleState;
            prim->b3 = scratchpadAngleState;
        }
        linkGridPrimitive(originX, originY, 0, 0x24);

        {
            u16 qx;
            u16 qy;
            u16 qz;
            qx = seed.vx;
            qy = seed.vy;
            qz = seed.vz;
            far[0].vx = qx;
            far[0].vy = qy;
            far[2].vx = qx;
            far[2].vy = qy;
            far[0].vz = qz - oldWidth / 2;
            far[2].vz = qz;
        }
        far[-1].vx = (mathSineFixed(cells[0]) * cells[-3]) >> 12;
        far[-1].vy = (mathCosineFixed(cells[0]) * cells[-3]) >> 12;
        depthB = cells[-1];
        far[-1].vz = depthB - newWidth / 2;
        far[1].vz = depthB;
        far[1].vx = far[-1].vx;
        far[1].vy = far[-1].vy;
        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        RotTransPers4((SVECTOR *)&scratchpadVectors, far, (SVECTOR *)&D_1F800024,
                      (SVECTOR *)&scratchpadFarXState, (long *)&prim->x0,
                      (long *)&prim->x1, (long *)&prim->x2,
                      (long *)&prim->x3, &depth, &flag);
        prim->r0 = tint;
        prim->g0 = cells[-2];
        prim->b0 = cells[-2];
        prim->r1 = tint;
        prim->g1 = cells[-2];
        prim->b1 = cells[-2];
        prim->r2 = tint;
        prim->g2 = tint;
        prim->b2 = tint;
        prim->r3 = tint;
        prim->g3 = tint;
        prim->b3 = tint;
        linkGridPrimitive(originX, originY, 0, 0x24);

        {
            u16 qx;
            u16 qy;
            u16 qz;
            qx = seed.vx;
            qy = seed.vy;
            qz = seed.vz;
            far[0].vx = qx;
            D_1F800020 = qz;
            scratchpadMidYState = qy;
            scratchpadFarXState = qx;
            scratchpadFarYState = qy;
            D_1F800030 = qz + oldWidth / 2;
        }
        scratchpadVectors = (mathSineFixed(cells[0]) * cells[-3]) >> 12;
        scratchpadEdgeYState = (mathCosineFixed(cells[0]) * cells[-3]) >> 12;
        depthC = cells[-1];
        scratchpadEdgeZState = depthC;
        D_1F800024 = scratchpadVectors;
        D_1F800028 = depthC + newWidth / 2;
        scratchpadBandYState = scratchpadEdgeYState;
        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        RotTransPers4((SVECTOR *)&scratchpadVectors, far, (SVECTOR *)&D_1F800024,
                      (SVECTOR *)&scratchpadFarXState, (long *)&prim->x0,
                      (long *)&prim->x1, (long *)&prim->x2,
                      (long *)&prim->x3, &depth, &flag);
        prim->r0 = tint;
        prim->g0 = tint;
        prim->b0 = tint;
        prim->r1 = tint;
        prim->g1 = tint;
        prim->b1 = tint;
        prim->r2 = tint;
        prim->g2 = cells[-2];
        prim->b2 = cells[-2];
        prim->r3 = tint;
        prim->g3 = cells[-2];
        prim->b3 = cells[-2];
        linkGridPrimitive(originX, originY, 0, 0x24);

        {
            u16 qx;
            u16 qy;
            u16 qz;
            qx = seed.vx;
            qy = seed.vy;
            qz = seed.vz;
            far[0].vx = qx;
            scratchpadMidYState = qy;
            D_1F800020 = qz + oldWidth / 2;
            scratchpadFarXState = qx;
            scratchpadFarYState = qy;
            D_1F800030 = qz + oldWidth;
        }
        scratchpadVectors = (mathSineFixed(cells[0]) * cells[-3]) >> 12;
        scratchpadEdgeYState = (mathCosineFixed(cells[0]) * cells[-3]) >> 12;
        D_1F800024 = scratchpadVectors;
        seed.vx = scratchpadVectors;
        depthD = cells[-1];
        scratchpadEdgeZState = depthD + newWidth / 2;
        D_1F800028 = depthD + newWidth;
        seed.vz = depthD;
        scratchpadBandYState = scratchpadEdgeYState;
        seed.vy = scratchpadEdgeYState;
        if (GetGraphType() == 1 || GetGraphType() == 2) {
            tpage = 0xA5;
        } else {
            tpage = 0x35;
        }
        SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
        linkGridPrimitive(originX, originY, 0, 0xC);
        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        RotTransPers4((SVECTOR *)&scratchpadVectors, (SVECTOR *)&scratchpadVectors + 1,
                      (SVECTOR *)&scratchpadVectors + 2,
                      (SVECTOR *)&scratchpadVectors + 3, (long *)&prim->x0,
                      (long *)&prim->x1, (long *)&prim->x2,
                      (long *)&prim->x3, &depth, &flag);
        if (i == one) {
            prim->r1 = i;
            prim->g1 = i;
            prim->b1 = i;
        } else {
            prim->r1 = tint;
            prim->g1 = scratchpadAngleState;
            prim->b1 = scratchpadAngleState;
        }
        prim->r0 = tint;
        prim->g0 = scratchpadAngleState;
        prim->b0 = scratchpadAngleState;
        prim->r2 = one;
        prim->g2 = one;
        prim->b2 = one;
        prim->r3 = one;
        prim->g3 = one;
        prim->b3 = one;
        linkGridPrimitive(originX, originY, 0, 0x24);
        oldWidth = newWidth;
    }
}
