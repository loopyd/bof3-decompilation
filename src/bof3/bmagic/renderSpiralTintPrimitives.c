#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad scalar cells around the phase cell at 0x1F80000C. The original
 * holds one base pointer at 0x1F80000C across the pass loop and reaches the
 * radius cell 0x1F800000 and the depth cell 0x1F800008 through its negative
 * displacements; the tint cell 0x1F800004 keeps its own address forms. */
extern s32 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern s32 scratchpadCentreYState; /* @source 0x1F80000C @kind data */

/* Scratchpad projection vector at 0x1F800014. The body keeps its address in a
 * saved register and a second pointer to its vy halfword for the origin
 * calculation, then re-materialises the base symbol for RotTransPers. */
extern SVECTOR scratchpadVectors; /* @source 0x1F800014 @kind data */

/* Shared sampler, linker and primitive preparer of the main executable. */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 @kind function */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 @kind function */
extern void prepareCursorPrimitive(void *prim); /* @source 0x8017AA30 @kind function */

/* @source 0x801F05C8
 * @behavior Spiral tinted primitive sweep called by callInvokePairPop with
 *           argument 2 and argument 3 after the work record transform is
 *           installed. The loop index starts at one, advances by that argument
 *           and runs while it stays below 0x18, exiting early when the
 *           scratchpad work object's byte 9 is not above it. When work byte 2
 *           is 3 it exits unless work byte 0xA plus the index stays below 0x19,
 *           then seeds the tint cell at 0x1F800004 with 0x80 minus five times
 *           that sum and the pass offset with that sum times the mode plus two
 *           plus the low two bits of rand. Every other work byte 2 value seeds
 *           the tint cell with 0x80 minus five times the index and the pass
 *           offset with the index times the mode plus two plus the low two bits
 *           of rand. It publishes the phase cell 0x1F80000C as the low five bits
 *           of work byte 0xB minus the index shifted left seven, the radius cell
 *           0x1F800000 as 0xC0 minus twice the difference of work byte 9 and the
 *           index, and the depth cell 0x1F800008 as minus twelve times that
 *           difference. The projection vector at 0x1F800014 takes the sampler
 *           results scaled by the radius shifted right twelve, with its z
 *           halfword the depth plus the pass offset plus eight, zeroed when that
 *           halfword is positive. It computes the origin pair from those x and y
 *           coordinates shifted left nine plus work words 0x34 and 0x38, selects
 *           the draw-mode page 0xA5 for graph types 1 and 2 and 0x35 otherwise,
 *           links a 0xC-byte packet with kind zero, prepares and marks the cursor
 *           primitive semi-transparent, projects the vector into its first corner
 *           pair, stores the tint cell into colour bytes 4, 5 and 6, and links a
 *           0x24-byte packet at the same origin. Takes one mode argument and
 *           returns nothing, keeping a 0x48-byte frame with $ra, $s6..$s0 at
 *           0x40..0x20 and the two projection scratch words at 0x18 and 0x1C.
 *           The mode steps, exit bounds, tint formula and jitter sums are this
 *           span's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderSpiralTintPrimitives(s32 mode) {
    s32 *cells;
    u8 *work;
    SVECTOR *shape;
    s16 *shapeY;
    s32 *tint;
    u8 *prim;
    s32 jitter;
    s32 index;
    s32 offset;
    s32 phase;
    s32 originX;
    s32 originY;
    s32 graph;
    s32 i;
    long projected;
    long flags;

    i = 1;
    cells = &scratchpadCentreYState;
    shape = &scratchpadVectors;
    shapeY = &shape->vy;
    do {
        if (!(i < g_battle_work[9])) {
            break;
        }
        if (g_battle_work[2] == 3) {
            if (g_battle_work[0xA] + i >= 0x19) {
                break;
            }
            jitter = rand();
            index = g_battle_work[0xA] + i;
            scratchpadAngleState = 0x80 - index * 5;
            offset = index * (mode + 2) + (jitter & 3);
        } else {
            jitter = rand();
            index = i;
            scratchpadAngleState = 0x80 - index * 5;
            offset = index * (mode + 2) + (jitter & 3);
        }
        work = g_battle_work;
        phase = ((work[0xB] - i) & 0x1F) << 7;
        cells[0] = phase;
        cells[-3] = 0xC0 - ((work[9] - i) << 1);
        cells[-1] = -((work[9] - i) * 12);
        shape->vx = (mathSineFixed(phase) * cells[-3]) >> 12;
        shape->vy = (mathCosineFixed(cells[0]) * cells[-3]) >> 12;
        shape->vz = cells[-1] + offset + 8;
        if (shape->vz > 0) {
            shape->vz = 0;
        }
        originX = (shape->vx << 9) + *(s32 *)(g_battle_work + 0x34);
        originY = (*shapeY << 9) + *(s32 *)(g_battle_work + 0x38);
        if (GetGraphType() == 1 || GetGraphType() == 2) {
            graph = 0xA5;
        } else {
            graph = 0x35;
        }
        SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
        linkGridPrimitive(originX, originY, 0, 0xC);
        prim = g_PrimCursor;
        prepareCursorPrimitive(prim);
        SetSemiTrans(prim, 1);
        RotTransPers(&scratchpadVectors, (long *)(prim + 8), &projected, &flags);
        tint = &scratchpadAngleState;
        prim[4] = *tint;
        prim[5] = *tint;
        prim[6] = *tint;
        linkGridPrimitive(originX, originY, 0, 0x24);
        i += mode;
    } while (i < 0x18);
}
