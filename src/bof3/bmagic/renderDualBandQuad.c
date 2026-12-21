#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Record table at 0x801F09B0 in this overlay's trailing read-only block: four
 * bytes per record, 32 records per 128-byte row, the row pitch this body forms
 * as the sll 7 of work byte 0x4 and the record offset as the sll 2 of the
 * record index. A record is the halfword pair the band follows, so its two
 * members stay address-anchored and the base auto-binds through the generated
 * undefined-symbol table (D_801F09B0) with no map row of its own; the
 * same-target lifts renderAlongQuarterGreen, stateSeedWorkMotion and
 * stateInsertRecordRow read the same table. */
typedef struct BmagicMagic17303PairRecord {
  u16 unk_00;
  u16 unk_02;
} BmagicMagic17303PairRecord;

extern BmagicMagic17303PairRecord D_801F09B0[][32]; /* @source 0x801F09B0 @kind data */

/* Scratchpad band record at 0x1F800000, the eight halfwords this body drives.
 * The original forms one base register at the 0xC cell so the cells below it
 * become negative displacements of that base, and one second base (addiu $s3,
 * $s1, -0xC) for the two cells that are cheaper from 0x0, the radius and the
 * shade at 0x6. Both bases address the same eight cells, so the record is one
 * object and the widths are the load widths the original picks: the radius with
 * lh for the scale products, the angle with lhu for the 0x400 turn, the turned
 * angle with lh as the rotator argument, the shade with lhu for the colour
 * reads and the four point cells with lhu for the vertex stores and with lh for
 * the heading difference, so those cells take an explicit (s16) cast at the
 * heading. The cells at 0x2, 0x4 and 0x6 are the band steering state: the
 * heading of the current record step, the same heading a quarter turn further
 * on, and the shade value the two colour runs of one quad read back. The point
 * cells 0x8/0xA are the record the loop is on and 0xC/0xE the record before
 * it. */
typedef struct BandScratch {
  s16 radius;    /* 0x0000 */
  u16 angle;     /* 0x0002 */
  s16 angleTurn; /* 0x0004 */
  u16 shade;     /* 0x0006 */
  u16 pointX;    /* 0x0008 */
  u16 pointY;    /* 0x000A */
  u16 priorX;    /* 0x000C */
  u16 priorY;    /* 0x000E */
} BandScratch;

extern BandScratch scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. This body never keeps the pointer in a local: every
 * row selector and every loop test re-reads the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared graphic-type query used for the two draw-mode page selectors. */
s32 GetGraphType(void);

/* Shared screen-heading helper at 0x8017A138: the 12-bit heading of the vector
 * (arg0, arg1). This body publishes its answer in the steering cell 0x1F800002
 * once per band pass and once per record step. */
s32 func_8017A138(s32 arg0, s32 arg1);

/* Shared rotator pair at 0x801782FC and 0x801783C8, the samples the two bodies
 * of this family shift right 12 over the published radius. This body takes the
 * 0x801782FC sample for the x displacement and the 0x801783C8 sample for the y
 * displacement of both vertex pairs. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801EFA34
 * @behavior Gouraud band emitter of this overlay's byte-4 draw group. Its only
 *           in-image reference is the jal at 0x801EEED4 inside
 *           dispatchStepSelectDraw, taken while work byte 4 is zero and bytes 0
 *           and 2 are non-zero; the body reads no incoming register, so it
 *           takes no arguments and returns nothing.
 *           It selects the draw-mode texture page 0xA5 when the shared graphic
 *           type is 1 or 2 and 0x35 otherwise, links a 0xC-byte draw-mode packet
 *           through SetDrawMode at g_PrimCursor with dfe 0 and dtd 1, and seeds
 *           the band radius cell 0x1F800000 with 0xC.
 *           The band runs along the record row of the pair table at 0x801F09B0
 *           that work byte 0x4 selects, from the first record at or after work
 *           byte 0xB whose leading halfword is not the 0xFFFF sentinel up to the
 *           record before work byte 0xA. The starting record is published as the
 *           prior point, the record after it as the current point, the heading of
 *           (current - prior) as the band heading, and the starting record again
 *           as the current point, so each pass then emits one quad per record
 *           step.
 *           A quad has the corners prior+offset, current+offset, prior and
 *           current, where the offset is the rotator sample of the band heading
 *           turned a quarter turn (0x400 of the 0x1000 circle), scaled by the
 *           radius and shifted right 12. The heading is re-derived from the
 *           published point cells before each vertex pair, so the offset follows
 *           the record polyline; because the primitive stores may alias those
 *           cells the original re-reads them with a signed halfword load, which
 *           is why the heading arguments carry their own (s16) casts. Both
 *           passes start from the same record and emit the same number of
 *           quads, drawing the band on the two sides of the polyline: the first
 *           pass turns the heading towards the left and gives corners 0 and 1
 *           the colour 1 in all three channels and corners 2 and 3 the shade
 *           0x61 - 12 (i - 1) and 0x61 - 12 i, the second turns it towards the
 *           right and gives the same corners the shade 0x81 - 16 (i - 1) and
 *           0x81 - 16 i. The shade is published in the scratch halfword
 *           0x1F800006 and read back for the three channels of its corner, so
 *           the primitive stores force the reloads the original shows. Every
 *           vertex and colour write goes through a fresh g_PrimCursor POLY_G4
 *           load, each pass ends by linking a 0x24-byte primitive, and the body
 *           closes by selecting the draw-mode page 0x25 for graphic type 1 or 2
 *           and 0x15 otherwise and linking a 0xC-byte draw-mode packet at
 *           g_PrimCursor. The row selector, the loop bound and the band cells
 *           are re-read after each link. The 0x40-byte frame holds $ra and all
 *           eight $s registers.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderDualBandQuad(void) {
  POLY_G4 *primitive;
  s32 i;
  s32 graph;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0xA5;
  } else {
    graph = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(3, 0xC);

  scratchpadTypeFlagsTable.radius = 0xC;
  i = g_battle_work[0xB];
  while ((s16)D_801F09B0[g_battle_work[4]][i].unk_00 == -1) {
    i++;
  }
  scratchpadTypeFlagsTable.priorX = D_801F09B0[g_battle_work[4]][i].unk_00;
  scratchpadTypeFlagsTable.priorY = D_801F09B0[g_battle_work[4]][i].unk_02;
  scratchpadTypeFlagsTable.pointX = D_801F09B0[g_battle_work[4]][i + 1].unk_00;
  scratchpadTypeFlagsTable.pointY = D_801F09B0[g_battle_work[4]][i + 1].unk_02;
  scratchpadTypeFlagsTable.angle = func_8017A138(
      (s16)scratchpadTypeFlagsTable.pointX - (s16)scratchpadTypeFlagsTable.priorX,
      (s16)scratchpadTypeFlagsTable.pointY - (s16)scratchpadTypeFlagsTable.priorY);
  scratchpadTypeFlagsTable.pointX = D_801F09B0[g_battle_work[4]][i].unk_00;
  scratchpadTypeFlagsTable.pointY = D_801F09B0[g_battle_work[4]][i].unk_02;

  for (i = i + 1; i < g_battle_work[0xA]; i++) {
    scratchpadTypeFlagsTable.priorX = scratchpadTypeFlagsTable.pointX;
    scratchpadTypeFlagsTable.priorY = scratchpadTypeFlagsTable.pointY;
    scratchpadTypeFlagsTable.pointX = D_801F09B0[g_battle_work[4]][i].unk_00;
    scratchpadTypeFlagsTable.pointY = D_801F09B0[g_battle_work[4]][i].unk_02;
    primitive = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(primitive);
    SetSemiTrans(primitive, 1);

    scratchpadTypeFlagsTable.angleTurn = (scratchpadTypeFlagsTable.angle + 0x400) & 0xFFF;
    primitive->x0 =
        scratchpadTypeFlagsTable.priorX +
        ((mathSineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->y0 =
        scratchpadTypeFlagsTable.priorY +
        ((mathCosineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->x2 = scratchpadTypeFlagsTable.priorX;
    primitive->y2 = scratchpadTypeFlagsTable.priorY;

    scratchpadTypeFlagsTable.angle = func_8017A138(
        (s16)scratchpadTypeFlagsTable.pointX - (s16)scratchpadTypeFlagsTable.priorX,
        (s16)scratchpadTypeFlagsTable.pointY - (s16)scratchpadTypeFlagsTable.priorY);
    scratchpadTypeFlagsTable.angleTurn = (scratchpadTypeFlagsTable.angle + 0x400) & 0xFFF;
    primitive->x1 =
        scratchpadTypeFlagsTable.pointX +
        ((mathSineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->y1 =
        scratchpadTypeFlagsTable.pointY +
        ((mathCosineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->x3 = scratchpadTypeFlagsTable.pointX;
    primitive->y3 = scratchpadTypeFlagsTable.pointY;

    scratchpadTypeFlagsTable.shade = 0x61 - 12 * (i - 1);
    primitive->r0 = 1;
    primitive->g0 = 1;
    primitive->b0 = 1;
    primitive->r2 = scratchpadTypeFlagsTable.shade;
    primitive->g2 = scratchpadTypeFlagsTable.shade;
    primitive->b2 = scratchpadTypeFlagsTable.shade;
    scratchpadTypeFlagsTable.shade = 0x61 - 12 * i;
    primitive->r1 = 1;
    primitive->g1 = 1;
    primitive->b1 = 1;
    primitive->r3 = scratchpadTypeFlagsTable.shade;
    primitive->g3 = scratchpadTypeFlagsTable.shade;
    primitive->b3 = scratchpadTypeFlagsTable.shade;

    GpuAppendPrim(3, 0x24);
  }

  i = g_battle_work[0xB];
  while ((s16)D_801F09B0[g_battle_work[4]][i].unk_00 == -1) {
    i++;
  }
  scratchpadTypeFlagsTable.priorX = D_801F09B0[g_battle_work[4]][i].unk_00;
  scratchpadTypeFlagsTable.priorY = D_801F09B0[g_battle_work[4]][i].unk_02;
  scratchpadTypeFlagsTable.pointX = D_801F09B0[g_battle_work[4]][i + 1].unk_00;
  scratchpadTypeFlagsTable.pointY = D_801F09B0[g_battle_work[4]][i + 1].unk_02;
  scratchpadTypeFlagsTable.angle = func_8017A138(
      (s16)scratchpadTypeFlagsTable.pointX - (s16)scratchpadTypeFlagsTable.priorX,
      (s16)scratchpadTypeFlagsTable.pointY - (s16)scratchpadTypeFlagsTable.priorY);
  scratchpadTypeFlagsTable.pointX = D_801F09B0[g_battle_work[4]][i].unk_00;
  scratchpadTypeFlagsTable.pointY = D_801F09B0[g_battle_work[4]][i].unk_02;

  for (i = i + 1; i < g_battle_work[0xA]; i++) {
    scratchpadTypeFlagsTable.priorX = scratchpadTypeFlagsTable.pointX;
    scratchpadTypeFlagsTable.priorY = scratchpadTypeFlagsTable.pointY;
    scratchpadTypeFlagsTable.pointX = D_801F09B0[g_battle_work[4]][i].unk_00;
    scratchpadTypeFlagsTable.pointY = D_801F09B0[g_battle_work[4]][i].unk_02;
    primitive = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(primitive);
    SetSemiTrans(primitive, 1);

    scratchpadTypeFlagsTable.angleTurn = (scratchpadTypeFlagsTable.angle - 0x400) & 0xFFF;
    primitive->x0 =
        scratchpadTypeFlagsTable.priorX +
        ((mathSineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->y0 =
        scratchpadTypeFlagsTable.priorY +
        ((mathCosineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->x2 = scratchpadTypeFlagsTable.priorX;
    primitive->y2 = scratchpadTypeFlagsTable.priorY;

    scratchpadTypeFlagsTable.angle = func_8017A138(
        (s16)scratchpadTypeFlagsTable.pointX - (s16)scratchpadTypeFlagsTable.priorX,
        (s16)scratchpadTypeFlagsTable.pointY - (s16)scratchpadTypeFlagsTable.priorY);
    scratchpadTypeFlagsTable.angleTurn = (scratchpadTypeFlagsTable.angle - 0x400) & 0xFFF;
    primitive->x1 =
        scratchpadTypeFlagsTable.pointX +
        ((mathSineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->y1 =
        scratchpadTypeFlagsTable.pointY +
        ((mathCosineFixed(scratchpadTypeFlagsTable.angleTurn) * scratchpadTypeFlagsTable.radius) >> 12);
    primitive->x3 = scratchpadTypeFlagsTable.pointX;
    primitive->y3 = scratchpadTypeFlagsTable.pointY;

    scratchpadTypeFlagsTable.shade = 0x81 - 16 * (i - 1);
    primitive->r0 = 1;
    primitive->g0 = 1;
    primitive->b0 = 1;
    primitive->r2 = scratchpadTypeFlagsTable.shade;
    primitive->g2 = scratchpadTypeFlagsTable.shade;
    primitive->b2 = scratchpadTypeFlagsTable.shade;
    scratchpadTypeFlagsTable.shade = 0x81 - 16 * i;
    primitive->r1 = 1;
    primitive->g1 = 1;
    primitive->b1 = 1;
    primitive->r3 = scratchpadTypeFlagsTable.shade;
    primitive->g3 = scratchpadTypeFlagsTable.shade;
    primitive->b3 = scratchpadTypeFlagsTable.shade;

    GpuAppendPrim(3, 0x24);
  }

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0x25;
  } else {
    graph = 0x15;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(3, 0xC);
}
