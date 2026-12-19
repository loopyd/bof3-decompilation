#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern s16 scratchpadParamState[]; /* @source 0x1F800002 @kind data */
extern s16 D_1F80000E[]; /* @source 0x1F80000E @kind data */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */
extern u8 tablePaletteColorRamp[]; /* @source 0x801F0E74 @kind data */
extern u8 D_801F0E75[]; /* @source 0x801F0E75 @kind data */
extern u8 D_801F0E76[]; /* @source 0x801F0E76 @kind data */
extern u8 D_801F0EA4[]; /* @source 0x801F0EA4 @kind data */
extern u8 D_801F0EA5[]; /* @source 0x801F0EA5 @kind data */
extern u8 D_801F0EA6[]; /* @source 0x801F0EA6 @kind data */
extern s32 GetGraphType(void);
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */
extern void seedTrianglePrimitive(void *primitive); /* @source 0x8017A97C */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 */
extern void renderLinkCellPackets(u32 x, u32 y, s32 *keys, u8 *packets,
                         u8 count, u8 stride, u8 extra); /* @source 0x800AF0F8 */

/* @source 0x801F050C
 * @behavior Draws two four-triangle Gouraud fans with radius 48, centred at
 *           depths 80 and -80. Steps the phase by eight modulo 32 from work
 *           byte 9. Selects each triangle's RGB from the work-byte-4 palette
 *           row, using the tables at 0x801F0E74 and 0x801F0EA4 respectively.
 *           Projects each fan with RotAverage3, retains its four depth keys and
 *           submits its four 28-byte packets through helper 0x800AF0F8 at work
 *           words 0x34 and 0x38 with extra zero. Seeds one draw-mode packet with
 *           tpage 0x25 for graph types 1 and 2, otherwise 0x15, and links the
 *           0xC-byte cell with kind zero. Takes no arguments; callers
 *           renderRandomizedRateFinish and renderRandomizedIntegrateMotion
 *           consume no result. The helper roles remain address-anchored.
 * @status partial
 * @match 99.29
 * @residual Only three first-loop preheader instructions differ: the scratchpadParamState base and radius setup are emitted in reverse order with the constant 80 scheduled after them.
 */
void renderFansOppositeDepths(void) {
  s32 keys[16];
  long depth;
  long flag;
  POLY_G3 *primitive;
  u8 *packets;
  s16 *radius;
  s32 phase;
  s32 next_phase;
  s32 tpage;
  u8 *palette;
  u32 x;
  u32 y;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x25;
  } else {
    tpage = 0x15;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                FIELD_REF(s32, g_battle_work, 0x38u), 0, 0xC);
  packets = g_PrimCursor;
  phase = g_battle_work[9];
  if (phase < g_battle_work[9] + 32) {
  radius = &scratchpadParamState[-1];
  for (; phase < g_battle_work[9] + 32; phase = next_phase) {
    scratchpadParamState[0] = 80;
    scratchpadParamState[-1] = 48;
    scratchpadParamState[6] = (phase - g_battle_work[9]) / 8;
    scratchpadParamState[3] = tablePaletteColorRamp[g_battle_work[4] * 12 + scratchpadParamState[6] * 3];
    scratchpadParamState[4] = D_801F0E75[g_battle_work[4] * 12 + scratchpadParamState[6] * 3];
    scratchpadParamState[5] = D_801F0E76[g_battle_work[4] * 12 + scratchpadParamState[6] * 3];
    scratchpadVectors[0].vx = 0;
    scratchpadVectors[0].vy = 0;
    scratchpadVectors[0].vz = 80;
    scratchpadParamState[1] = (phase & 31) << 7;
    scratchpadVectors[1].vx = (mathSineFixed(scratchpadParamState[1]) * *radius) >> 12;
    scratchpadVectors[1].vy = (mathCosineFixed(scratchpadParamState[1]) * *radius) >> 12;
    next_phase = phase + 8;
    scratchpadVectors[1].vz = 0;
    scratchpadParamState[1] = (next_phase & 31) << 7;
    scratchpadVectors[2].vx = (mathSineFixed(scratchpadParamState[1]) * *radius) >> 12;
    scratchpadVectors[2].vy = (mathCosineFixed(scratchpadParamState[1]) * *radius) >> 12;
    primitive = (POLY_G3 *)g_PrimCursor;
    scratchpadVectors[2].vz = 0;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 0);
    keys[(phase - g_battle_work[9]) / 8] =
        RotAverage3(scratchpadVectors, scratchpadVectors + 1, scratchpadVectors + 2, (long *)&primitive->x0,
                    (long *)&primitive->x1, (long *)&primitive->x2, &depth, &flag);
    primitive->r0 = (u16)scratchpadParamState[3];
    primitive->g0 = (u16)scratchpadParamState[4];
    primitive->b0 = (u16)scratchpadParamState[5];
    primitive->r1 = (u16)scratchpadParamState[3];
    primitive->g1 = (u16)scratchpadParamState[4];
    primitive->b1 = (u16)scratchpadParamState[5];
    primitive->r2 = (u16)scratchpadParamState[3];
    primitive->g2 = (u16)scratchpadParamState[4];
    primitive->b2 = (u16)scratchpadParamState[5];
    g_PrimCursor += 0x1C;
  }
  }
  x = FIELD_REF(u32, g_battle_work, 0x34u);
  y = FIELD_REF(u32, g_battle_work, 0x38u);
  renderLinkCellPackets(x, y, keys, packets, 4, 0x1C, 0);
  packets = g_PrimCursor;
  phase = g_battle_work[9];
  if (phase < g_battle_work[9] + 32) {
  for (; phase < g_battle_work[9] + 32; phase = next_phase) {
    D_1F80000E[0] = (phase - g_battle_work[9]) / 8;
    palette = D_801F0EA4;
    D_1F80000E[-3] = palette[g_battle_work[4] * 12 + D_1F80000E[0] * 3];
    palette = D_801F0EA5;
    D_1F80000E[-2] = palette[g_battle_work[4] * 12 + D_1F80000E[0] * 3];
    palette = D_801F0EA6;
    D_1F80000E[-1] = palette[g_battle_work[4] * 12 + D_1F80000E[0] * 3];
    scratchpadVectors[0].vx = 0;
    scratchpadVectors[0].vy = 0;
    scratchpadVectors[0].vz = -(u16)D_1F80000E[-6];
    D_1F80000E[-5] = (phase & 31) << 7;
    scratchpadVectors[1].vx = (mathSineFixed(D_1F80000E[-5]) * D_1F80000E[-7]) >> 12;
    scratchpadVectors[1].vy = (mathCosineFixed(D_1F80000E[-5]) * D_1F80000E[-7]) >> 12;
    next_phase = phase + 8;
    scratchpadVectors[1].vz = 0;
    D_1F80000E[-5] = (next_phase & 31) << 7;
    scratchpadVectors[2].vx = (mathSineFixed(D_1F80000E[-5]) * D_1F80000E[-7]) >> 12;
    scratchpadVectors[2].vy = (mathCosineFixed(D_1F80000E[-5]) * D_1F80000E[-7]) >> 12;
    primitive = (POLY_G3 *)g_PrimCursor;
    scratchpadVectors[2].vz = 0;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 0);
    keys[(phase - g_battle_work[9]) / 8] =
        RotAverage3(scratchpadVectors, scratchpadVectors + 1, scratchpadVectors + 2, (long *)&primitive->x0,
                    (long *)&primitive->x1, (long *)&primitive->x2, &depth, &flag);
    primitive->r0 = (u16)D_1F80000E[-3];
    primitive->g0 = (u16)D_1F80000E[-2];
    primitive->b0 = (u16)D_1F80000E[-1];
    primitive->r1 = (u16)D_1F80000E[-3];
    primitive->g1 = (u16)D_1F80000E[-2];
    primitive->b1 = (u16)D_1F80000E[-1];
    primitive->r2 = (u16)D_1F80000E[-3];
    primitive->g2 = (u16)D_1F80000E[-2];
    primitive->b2 = (u16)D_1F80000E[-1];
    g_PrimCursor += 0x1C;
  }
  }
  x = FIELD_REF(u32, g_battle_work, 0x34u);
  y = FIELD_REF(u32, g_battle_work, 0x38u);
  renderLinkCellPackets(x, y, keys, packets, 4, 0x1C, 0);
}
