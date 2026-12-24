#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern s16 scratchpadParamState; /* @source 0x1F800002 @kind data */
extern s16 D_1F80000E; /* @source 0x1F80000E @kind data */
extern s16 scratchpadVectors; /* @source 0x1F800014 @kind data */
extern u8 tablePaletteColorRamp[]; /* @source 0x801F0C9C @kind data */
extern u8 D_801F0C9D[]; /* @source 0x801F0C9D @kind data */
extern u8 D_801F0C9E[]; /* @source 0x801F0C9E @kind data */
extern u8 D_801F0CCC[]; /* @source 0x801F0CCC @kind data */
extern u8 D_801F0CCD[]; /* @source 0x801F0CCD @kind data */
extern u8 D_801F0CCE[]; /* @source 0x801F0CCE @kind data */
extern s32 GetGraphType(void);
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */
extern void seedTrianglePrimitive(void *primitive); /* @source 0x8017A97C */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 */
extern void renderLinkCellPackets(u32 x, u32 y, s32 *keys, u8 *packets,
                         u8 count, u8 stride, u8 extra); /* @source 0x800AF0F8 */

/* @source 0x801F03E0
 * @behavior Draw two four-triangle Gouraud fans with radius 48, centred at
 *           depths 80 and -80. Step the phase by eight modulo 32 from work
 *           byte 9. Select each triangle's RGB from the work-byte-4 palette
 *           row, using tables at 0x801F0C9C and 0x801F0CCC respectively.
 *           Project each fan with RotAverage3, retain its four depth keys and
 *           submit its four 28-byte packets through helper 0x800AF0F8 at
 *           work words 0x34 and 0x38. Seed one draw-mode packet with tpage
 *           0x25 for graph types 1 and 2, otherwise 0x15. Takes no arguments;
 *           callers at 0x801EFEF4, 0x801EFFE8, 0x801F00DC and 0x801F0260
 *           consume no result. Shared helper roles remain address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFansOppositeDepths(void) {
  s32 keys[16];
  long depth;
  long flag;
  POLY_G3 *primitive;
  u8 *packets;
  u32 x, y;
  u8 *work;
  s16 *scratch;
  s16 *radius;
  SVECTOR *shape, *back;
  s16 height;
  s32 backHeight;
  s32 startAngle;
  s32 nextAngle;
  s32 blue;
  s32 backBlue;
  s32 horizontal;
  s32 angle;
  s32 vertical;
  s32 sector;
  s32 delta;
  s32 phase;
  s32 basePhase;
  s32 nextPhase;
  s32 tpage;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x25;
  } else {
    tpage = 0x15;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                FIELD_REF(s32, g_battle_work, 0x38u), 2, 0xC);
  packets = g_PrimCursor;
  work = g_battle_work;
  for (phase = work[9]; phase < work[9] + 32;
       phase = nextPhase) {
    height = 80;
    scratch = &scratchpadParamState;
    radius = scratch - 1;
    shape = (SVECTOR *)&scratchpadVectors;
    scratch[0] = height;
    scratch[-1] = 48;
    delta = phase - work[9];
    if (delta >= 0) {
      sector = delta >> 3;
    } else {
      sector = (delta + 7) >> 3;
    }
    scratch[6] = sector;
    scratch[3] = tablePaletteColorRamp[work[4] * 12 + (s16)sector * 3];
    scratch[4] = D_801F0C9D[work[4] * 12 + (s16)sector * 3];
    blue = D_801F0C9E[work[4] * 12 + (s16)sector * 3];
    shape[0].vx = 0;
    shape[0].vy = 0;
    shape[0].vz = height;
    scratch[1] = (phase & 31) << 7;
    startAngle = scratch[1];
    scratch[5] = blue;
    horizontal = (mathSineFixed(startAngle) * *radius) >> 12;
    angle = scratch[1];
    shape[1].vx = horizontal;
    vertical = (mathCosineFixed(angle) * *radius) >> 12;
    nextPhase = phase + 8;
    shape[1].vz = 0;
    scratch[1] = (nextPhase & 31) << 7;
    nextAngle = scratch[1];
    shape[1].vy = vertical;
    horizontal = (mathSineFixed(nextAngle) * *radius) >> 12;
    angle = scratch[1];
    shape[2].vx = horizontal;
    shape[2].vy = (mathCosineFixed(angle) * *radius) >> 12;
    primitive = (POLY_G3 *)g_PrimCursor;
    shape[2].vz = 0;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 0);
    keys[(phase - g_battle_work[9]) / 8] =
        RotAverage3(shape, shape + 1, shape + 2, (long *)&primitive->x0,
                    (long *)&primitive->x1, (long *)&primitive->x2, &depth, &flag);
    primitive->r0 = (u16)scratch[3];
    primitive->g0 = (u16)scratch[4];
    primitive->b0 = (u16)scratch[5];
    primitive->r1 = (u16)scratch[3];
    primitive->g1 = (u16)scratch[4];
    primitive->b1 = (u16)scratch[5];
    primitive->r2 = (u16)scratch[3];
    primitive->g2 = (u16)scratch[4];
    primitive->b2 = (u16)scratch[5];
    g_PrimCursor += 0x1C;
    work = g_battle_work;
  }
  x = FIELD_REF(u32, g_battle_work, 0x34u);
  y = FIELD_REF(u32, g_battle_work, 0x38u);
  renderLinkCellPackets(x, y, keys, packets, 4, 0x1C, 2);
  packets = g_PrimCursor;
  work = g_battle_work;
  basePhase = work[9];
  for (phase = basePhase; phase < basePhase + 32;
       phase = nextPhase) {
    scratch = &D_1F80000E;
    back = (SVECTOR *)&scratchpadVectors;
    delta = phase - work[9];
    if (delta >= 0) {
      sector = delta >> 3;
    } else {
      sector = (delta + 7) >> 3;
    }
    scratch[0] = sector;
    scratch[-3] = D_801F0CCC[work[4] * 12 + (s16)sector * 3];
    scratch[-2] = D_801F0CCD[work[4] * 12 + (s16)sector * 3];
    backBlue = D_801F0CCE[work[4] * 12 + (s16)sector * 3];
    backHeight = (u16)scratch[-6];
    back[0].vx = 0;
    back[0].vy = 0;
    back[0].vz = -backHeight;
    scratch[-5] = (phase & 31) << 7;
    startAngle = scratch[-5];
    scratch[-1] = backBlue;
    horizontal = (mathSineFixed(startAngle) * scratch[-7]) >> 12;
    angle = scratch[-5];
    back[1].vx = horizontal;
    vertical = (mathCosineFixed(angle) * scratch[-7]) >> 12;
    nextPhase = phase + 8;
    back[1].vz = 0;
    scratch[-5] = (nextPhase & 31) << 7;
    nextAngle = scratch[-5];
    back[1].vy = vertical;
    horizontal = (mathSineFixed(nextAngle) * scratch[-7]) >> 12;
    angle = scratch[-5];
    back[2].vx = horizontal;
    back[2].vy = (mathCosineFixed(angle) * scratch[-7]) >> 12;
    primitive = (POLY_G3 *)g_PrimCursor;
    back[2].vz = 0;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 0);
    keys[(phase - g_battle_work[9]) / 8] =
        RotAverage3(back, back + 1, back + 2, (long *)&primitive->x0,
                    (long *)&primitive->x1, (long *)&primitive->x2, &depth, &flag);
    primitive->r0 = (u16)scratch[-3];
    primitive->g0 = (u16)scratch[-2];
    primitive->b0 = (u16)scratch[-1];
    primitive->r1 = (u16)scratch[-3];
    primitive->g1 = (u16)scratch[-2];
    primitive->b1 = (u16)scratch[-1];
    primitive->r2 = (u16)scratch[-3];
    primitive->g2 = (u16)scratch[-2];
    primitive->b2 = (u16)scratch[-1];
    g_PrimCursor += 0x1C;
    work = g_battle_work;
    basePhase = work[9];
  }
  x = FIELD_REF(u32, g_battle_work, 0x34u);
  y = FIELD_REF(u32, g_battle_work, 0x38u);
  renderLinkCellPackets(x, y, keys, packets, 4, 0x1C, 2);
}
