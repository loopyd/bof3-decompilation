#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u16 scratchpadParamState; /* @source 0x1F800002 @kind data */
extern u16 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern u16 scratchpadExtentState; /* @source 0x1F800006 @kind data */
extern u16 scratchpadWidthState; /* @source 0x1F800008 @kind data */
extern u16 scratchpadCentreXState; /* @source 0x1F80000A @kind data */
extern u16 scratchpadCentreYState[1]; /* @source 0x1F80000C @kind data */
extern u16 D_1F80000E[1]; /* @source 0x1F80000E @kind data */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */
extern s32 func_8017A138(s32 x, s32 y); /* @source 0x8017A138 */

/* @source 0x801EF54C
 * @behavior Draws four translucent Gouraud quads per work-byte-A segment,
 * following work words 0x0C and 0x10 from the screen pair at 0x2E and 0x30.
 * Perturbs each point using phase samples of the segment index, work byte B
 * and work word 0x14. Scratchpad halfwords retain the current and previous
 * points, radii and headings. The four layers use opposite quarter-turn
 * offsets, an eight-unit edge and a sampled-width edge. Colours use fifteen,
 * twelve and six times signed work byte 0x5D, with RGB 1 on the outer edges
 * and the first and last segment ends. Brackets the quads with graph-type
 * draw modes and appends all packets to ordering-table index 2. Called at
 * 0x801EF040 without arguments; returns nothing.
 * @status partial
 * @match 97.02
 * @residual Colour arithmetic uses different registers. The initial Y store
 * materializes an address, shifting branch targets by eight bytes. Quad three
 * reads two coordinates through the point cursor instead of fixed addresses.
 */
void renderLayerRibbonAlong(void) {
    POLY_G4 *prim;
    u16 *seed;
    u16 *point;
    u8 *work;
    u8 *segment_work;
    s32 mode;
    s32 red;
    s32 intensity;
    s32 green;
    s32 blue;
    s32 blue_edge;
    s32 phase;
    u16 edge_phase;
    s32 sample;
    s32 segment;
    s32 step;
    s16 radius;
    u8 i;
    u16 start_x;
    u16 start_y;

    if (GetGraphType() == 1 || GetGraphType() == 2) {
        mode = 0xA5;
    } else {
        mode = 0x35;
    }
    SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, mode, 0);
    GpuAppendPrim(2, 0xC);
    i = 1;
    work = g_battle_work;
    seed = &scratchpadParamState;
    intensity = FIELD_REF(s8, work, 0x5D);
    *seed = 8;
    step = intensity * 16;
    red = step - intensity;
    scratchpadExtentState = (FIELD_REF(s32, work, 0x14) + 0x800) & 0xFFF;
    green = intensity * 12;
    blue = intensity * 6;
    start_x = FIELD_REF(u16, work, 0x2E);
    start_y = FIELD_REF(u16, work, 0x30);
    scratchpadWidthState = start_x;
    scratchpadCentreXState = start_y;
    blue_edge = red;
    if (i >= g_battle_work[0xA] + 1) {
        goto finish;
    }
    point = seed - 1;
    do {
        segment = i;
        step = segment << 7;
        point[0] = point[1];
        sample = mathSineFixed(step);
        point[1] = ((sample << 5) >> 12) + 8;
        point[6] = point[4];
        point[7] = point[5];
        segment_work = g_battle_work;
        point[4] = FIELD_REF(u16, segment_work, 0x2E) + FIELD_REF(s32, segment_work, 0x0C) * segment;
        point[5] = FIELD_REF(u16, segment_work, 0x30) + FIELD_REF(s32, segment_work, 0x10) * segment;
        phase = (FIELD_REF(s32, segment_work, 0x14) + 0x400) & 0xFFF;
        radius = (mathSineFixed(step) * 48) >> 12;
        radius = (mathSineFixed(((segment + g_battle_work[0xB]) & 0x3F) << 6) * radius) >> 12;
        point[4] += (mathSineFixed(phase) * radius) >> 12;
        sample = mathCosineFixed(phase);
        point[2] = point[3];
        point[5] += (sample * radius) >> 12;
        point[3] = func_8017A138((s16)point[6] - (s16)point[4],
                               (s16)point[7] - (s16)point[5]) & 0xFFF;

        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        edge_phase = (point[2] + 0x400) & 0xFFF;
        prim->x1 = point[6] + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y1 = point[7] + ((mathCosineFixed(edge_phase) << 3) >> 12);
        edge_phase = (point[3] + 0x400) & 0xFFF;
        prim->x3 = point[4] + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y3 = point[5] + ((mathCosineFixed(edge_phase) << 3) >> 12);
        prim->x0 = point[6];
        prim->y0 = point[7];
        prim->x2 = point[4];
        prim->y2 = point[5];
        prim->r0 = red;
        prim->g0 = red;
        prim->b0 = red;
        prim->r2 = red;
        prim->g2 = red;
        prim->b2 = red;
        prim->r1 = green;
        prim->g1 = blue;
        prim->b1 = blue_edge;
        prim->r3 = green;
        prim->g3 = blue;
        prim->b3 = blue_edge;
        if (segment == g_battle_work[0xA]) {
            prim->r2 = 1;
            prim->g2 = 1;
            prim->b2 = 1;
            prim->r3 = 1;
            prim->g3 = 1;
            prim->b3 = 1;
        }
        if (segment == 1) {
            prim->r0 = 1;
            prim->g0 = 1;
            prim->b0 = 1;
            prim->r1 = 1;
            prim->g1 = 1;
            prim->b1 = 1;
        }
        GpuAppendPrim(2, 0x24);

        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        edge_phase = (point[2] + 0x400) & 0xFFF;
        prim->x1 = scratchpadCentreYState[0] + ((mathSineFixed(edge_phase) * (s16)point[0]) >> 12);
        prim->y1 = D_1F80000E[0] + ((mathCosineFixed(edge_phase) * (s16)point[0]) >> 12);
        prim->x0 = scratchpadCentreYState[0] + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y0 = D_1F80000E[0] + ((mathCosineFixed(edge_phase) << 3) >> 12);
        edge_phase = (*(s16 *)&scratchpadExtentState + 0x400) & 0xFFF;
        prim->x3 = scratchpadWidthState + ((mathSineFixed(edge_phase) * (s16)scratchpadParamState) >> 12);
        prim->y3 = *(volatile u16 *)&scratchpadCentreXState + ((mathCosineFixed(edge_phase) * (s16)scratchpadParamState) >> 12);
        prim->x2 = scratchpadWidthState + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y2 = *(volatile u16 *)&scratchpadCentreXState + ((mathCosineFixed(edge_phase) << 3) >> 12);
        prim->r0 = green;
        prim->g0 = blue;
        prim->b0 = blue_edge;
        prim->r2 = green;
        prim->g2 = blue;
        prim->b2 = blue_edge;
        prim->r1 = 1;
        prim->g1 = 1;
        prim->b1 = 1;
        prim->r3 = 1;
        prim->g3 = 1;
        prim->b3 = 1;
        if (segment == g_battle_work[0xA]) {
            prim->r2 = 1;
            prim->g2 = 1;
            prim->b2 = 1;
            prim->r3 = 1;
            prim->g3 = 1;
            prim->b3 = 1;
        }
        if (segment == 1) {
            prim->r0 = 1;
            prim->g0 = 1;
            prim->b0 = 1;
            prim->r1 = 1;
            prim->g1 = 1;
            prim->b1 = 1;
        }
        GpuAppendPrim(2, 0x24);

        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        edge_phase = (scratchpadAngleState - 0x400) & 0xFFF;
        prim->x0 = scratchpadCentreYState[0] + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y0 = D_1F80000E[0] + ((mathCosineFixed(edge_phase) << 3) >> 12);
        edge_phase = (*(s16 *)&scratchpadExtentState - 0x400) & 0xFFF;
        prim->x2 = scratchpadWidthState + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y2 = *(volatile u16 *)&scratchpadCentreXState + ((mathCosineFixed(edge_phase) << 3) >> 12);
        prim->x1 = scratchpadCentreYState[0];
        *(volatile s16 *)&prim->y1 = D_1F80000E[0];
        prim->x3 = scratchpadWidthState;
        prim->y3 = *(volatile u16 *)&scratchpadCentreXState;
        prim->r1 = red;
        prim->g1 = red;
        prim->b1 = red;
        prim->r3 = red;
        prim->g3 = red;
        prim->b3 = red;
        prim->r0 = green;
        prim->g0 = blue;
        prim->b0 = blue_edge;
        prim->r2 = green;
        prim->g2 = blue;
        prim->b2 = blue_edge;
        if (segment == g_battle_work[0xA]) {
            prim->r2 = 1;
            prim->g2 = 1;
            prim->b2 = 1;
            prim->r3 = 1;
            prim->g3 = 1;
            prim->b3 = 1;
        }
        if (segment == 1) {
            prim->r0 = 1;
            prim->g0 = 1;
            prim->b0 = 1;
            prim->r1 = 1;
            prim->g1 = 1;
            prim->b1 = 1;
        }
        GpuAppendPrim(2, 0x24);

        prim = (POLY_G4 *)g_PrimCursor;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        edge_phase = (scratchpadAngleState - 0x400) & 0xFFF;
        prim->x0 = scratchpadCentreYState[0] + ((mathSineFixed(edge_phase) * (s16)point[0]) >> 12);
        prim->y0 = D_1F80000E[0] + ((mathCosineFixed(edge_phase) * (s16)point[0]) >> 12);
        prim->x1 = scratchpadCentreYState[0] + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y1 = D_1F80000E[0] + ((mathCosineFixed(edge_phase) << 3) >> 12);
        edge_phase = (*(s16 *)&scratchpadExtentState - 0x400) & 0xFFF;
        prim->x2 = scratchpadWidthState + ((mathSineFixed(edge_phase) * (s16)scratchpadParamState) >> 12);
        prim->y2 = *(volatile u16 *)&scratchpadCentreXState + ((mathCosineFixed(edge_phase) * (s16)scratchpadParamState) >> 12);
        prim->x3 = scratchpadWidthState + ((mathSineFixed(edge_phase) << 3) >> 12);
        prim->y3 = *(volatile u16 *)&scratchpadCentreXState + ((mathCosineFixed(edge_phase) << 3) >> 12);
        prim->r1 = green;
        prim->g1 = blue;
        prim->b1 = blue_edge;
        prim->r3 = green;
        prim->g3 = blue;
        prim->b3 = blue_edge;
        prim->r0 = 1;
        prim->g0 = 1;
        prim->b0 = 1;
        prim->r2 = 1;
        prim->g2 = 1;
        prim->b2 = 1;
        if (segment == g_battle_work[0xA]) {
            prim->r2 = 1;
            prim->g2 = 1;
            prim->b2 = 1;
            prim->r3 = 1;
            prim->g3 = 1;
            prim->b3 = 1;
        }
        if (segment == 1) {
            prim->r0 = 1;
            prim->g0 = 1;
            prim->b0 = 1;
            prim->r1 = 1;
            prim->g1 = 1;
            prim->b1 = 1;
        }
        GpuAppendPrim(2, 0x24);
        i++;
    } while (i < g_battle_work[0xA] + 1);
finish:
    if (GetGraphType() == 1 || GetGraphType() == 2) {
        mode = 0x25;
    } else {
        mode = 0x15;
    }
    SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, mode, 0);
    GpuAppendPrim(2, 0xC);
}
