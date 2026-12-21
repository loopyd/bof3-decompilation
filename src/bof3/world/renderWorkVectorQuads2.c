#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Shared frame counter of the main executable; its low bits select the phase
 * and colour progression of the sixteen quads. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared rotation matrix the record vector is combined with. */
extern MATRIX workRotationMatrix; /* @source 0x801492E8 @kind data */

/* Scratchpad vectors the four projected quad corners occupy. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

/* Scratchpad work-record pointer cell of this overlay. */
extern u8* scratchWorkCursor; /* @source 0x1F800044 @kind unknown */

/* Shared main-executable helpers of the record drawer. */
s32 GetGraphType(void);
void func_8017A9E0(POLY_GT4* arg0);
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* @source 0x801F34A0
 * @behavior Overlay record drawer run by statePositionClearDraw after that
 *           step seeds the work record position words at +0x34, +0x38 and
 *           +0x3C: it pushes the GTE matrix stack, chooses the draw-mode
 *           texture page 0x225 for graph types 1 and 2 and 0x95 otherwise,
 *           installs it through SetDrawMode on g_PrimCursor with dfe 0, dtd 1
 *           and a zero fifth argument, queues the 0xC-byte draw-mode packet
 *           under ordering-table slot 4, and loads the work record pointer from
 *           the scratchpad cell 0x1F800044. It zeroes a rotation triple,
 *           truncates the record words +0x34, +0x38 and +0x3C into the three
 *           halfwords of the translation source vector, projects that vector
 *           into the matrix translation through RotTrans, turns the zero
 *           rotation into the same matrix through RotMatrix, composes the
 *           shared rotation matrix workRotationMatrix through MulMatrix2 and publishes
 *           the result through SetRotMatrix and SetTransMatrix. It then emits
 *           sixteen textured Gouraud quads at the primitive cursor: each stamps
 *           the fresh POLY_GT4 through func_8017A9E0, clears its shade-texture
 *           bit with SetShadeTex, stores tpage 0x2B for graph types 1 and 2 and
 *           0x1B otherwise, sets UV lanes u0 and u2 to 0x28 - i * 2 - i / 2 and
 *           u1 and u3 to 0x28 - i / 2 - i * 2 - ((i & 1) + 2), with v0 and v1
 *           0x70 and v2 and v3 0x90, holds CLUT 0x78CF, and fills the colour
 *           groups from the frame-counter phases: the first group stores 0x80
 *           for index zero and otherwise 0x80 plus the cosine of the shifted
 *           phase scaled by the previous index, while the second and third
 *           groups take the cosine of the phase shifted by the index and scaled
 *           by it, minus 0x80. It then writes the four scratch vectors at
 *           0x1F800014: the x lanes are 16 * i for the leading pair and
 *           16 * (i + 1) for the trailing pair; the y lane of the leading half
 *           is zero for index zero and otherwise the sine of the shifted phase
 *           scaled by the previous index, the next two are the same sine
 *           scaled by the index and its successor, all shifted right twelve;
 *           and the z lanes are -0xC0 for the leading two vectors and 0 for the
 *           trailing two. RotTransPers4 projects the four vectors into the
 *           packet vertex pairs at 0x08, 0x14, 0x20 and 0x2C and the packet is
 *           queued at ordering-table slot 4 with size 0x34. After sixteen quads
 *           it repeats the graph-type page selection with dtd 0, queues the
 *           0xC-byte draw-mode packet and pops the matrix. Takes no arguments,
 *           returns nothing and keeps a 0x88-byte frame holding the outgoing
 *           stack arguments, the source and rotation triples, the 0x20-byte
 *           matrix, the projection scratch words and $ra with $s0-$s7.
 *
 * Evidence: the statement order, operand forms, offset spelling and declaration
 * style come from the shape donor renderWorkVectorQuads at 0x801F2D44 of
 * world00/area037/13 (src/bof3/world/renderWorkVectorQuads.c, a partial lift),
 * whose own constants and rotation formula differ. A payload scan for the
 * 1108-byte span over out/binaries returned only this target at offset 0x8A0,
 * so the clone lever is declined. The data lever is declined because the range
 * opens with `addiu $sp, $sp, -0x88`, holds twenty-seven `jal` sites and closes
 * with `jr $ra`; the carve lever is declined because the span is one declared
 * row from offset 0x8A0 to the next declared entry stateChannelPairWorld at
 * 0xCF4. The only in-payload caller is statePositionClearDraw at 0x801F3448,
 * which seeds the three record words and calls this drawer with no arguments.
 * The live measurement is 249 of 277 instructions with 1104 of the original
 * 1108 bytes; the residual classes are the prelude scheduling order, the
 * colour phase mask immediates, the colour0 result register and its store
 * sequence, the x-lane scheduling and the second sine call index order.
 * @status partial
 * @match 89.89
 * @residual 249/277 instructions and 1108->1104 bytes; first difference is the
 *           prelude scheduling order, with the phase mask immediates, colour0
 *           result register and store order, x-lane schedule and second sine
 *           index order still open.
 */
void renderWorkVectorQuads(void) {
  u8* work;
  POLY_GT4* prim;
  SVECTOR src;
  SVECTOR rotation;
  MATRIX matrix;
  SVECTOR* v;
  s16* y0;
  s16* y1;
  long flag;
  long p;
  s32 tpage;
  s32 i;
  s32 c;
  s32 c3;
  s32 p2;
  s32 raw0;
  s32 p0;
  s32 y0v;
  s32 phase0;
  s32 phase1;
  s32 base;
  s32 uvBase;
  s32 uvFront;
  s32 nexti;

  PushMatrix();
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  uvBase = 0x28;
  uvFront = 0x70;
  v = scratchpadVectors;
  y0 = (s16*)&v[0].vy;
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(4, 0xC);
  y1 = (s16*)&v[1].vy;
  work = scratchWorkCursor;
  rotation.vx = rotation.vy = rotation.vz = 0;
  src.vx = FIELD_REF(s32, work, 0x34);
  src.vy = FIELD_REF(s32, work, 0x38);
  src.vz = FIELD_REF(s32, work, 0x3C);
  RotTrans(&src, (VECTOR*)matrix.t, &flag);
  RotMatrix(&rotation, &matrix);
  MulMatrix2(&workRotationMatrix, &matrix);
  SetRotMatrix(&matrix);
  SetTransMatrix(&matrix);
  for (i = 0; i < 16; i++) {
    prim = (POLY_GT4*)g_PrimCursor;
    func_8017A9E0(prim);
    SetShadeTex(prim, 0);
    {
      s32 page;
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        page = 0x2B;
      } else {
        page = 0x1B;
      }
      prim->tpage = page;
    }
    prim->u0 = uvBase - i * 2 - i / 2;
    prim->v0 = uvFront;
    base = uvBase - i / 2;
    prim->u1 = base - i * 2 - ((i & 1) + 2);
    prim->v1 = uvFront;
    prim->u2 = uvBase - i * 2 - i / 2;
    prim->v2 = 0x90;
    prim->u3 = base - i * 2 - ((i & 1) + 2);
    prim->v3 = 0x90;
    prim->clut = 0x78CF;
    phase0 = D_80143E6C << 9;
    if (i == 0) {
      raw0 = mathCosineFixed(phase0 & 0xFFF);
    } else {
      phase1 = phase0 + ((i - 1) << 9);
      raw0 = mathCosineFixed(phase1 & 0xFFF);
    }
    if (i == 0) {
      p0 = 0x80;
    } else {
      p0 = ((raw0 * (i - 1)) >> 11) + 0x80;
    }
    prim->b0 = p0;
    prim->g0 = prim->b0;
    prim->r0 = prim->b0;
    p2 = ((mathCosineFixed(((i + D_80143E6C) << 9) & 0xE00) * i) >> 11) - 0x80;
    prim->b2 = p2;
    prim->g2 = p2;
    prim->r2 = p2;
    prim->b1 = p2;
    prim->g1 = p2;
    prim->r1 = p2;
    nexti = i + 1;
    c3 = ((mathCosineFixed(((nexti + D_80143E6C) << 9) & 0xE00) * nexti) >> 11) -
        0x80;
    prim->b3 = c3;
    prim->g3 = c3;
    prim->r3 = c3;
    v[2].vx = 16 * i;
    v[0].vx = 16 * i;
    v[3].vx = 16 * nexti;
    v[1].vx = 16 * nexti;
    phase0 = D_80143E6C << 9;
    if (i == 0) {
      y0v = mathSineFixed(phase0 & 0xFFF);
    } else {
      phase1 = phase0 - ((i - 1) << 9);
      y0v = mathSineFixed(phase1 & 0xFFF);
    }
    if (i == 0) {
      *y0 = 0;
    } else {
      *y0 = (y0v * (i - 1)) >> 12;
    }
    c = (mathSineFixed(((D_80143E6C - i) << 9) & 0xE00) * i);
    y1[4] = (u32)c >> 12;
    y1[0] = (u32)c >> 12;
    y1[8] =
        (mathSineFixed(((D_80143E6C - (i + 1)) << 9) & 0xE00) * (i + 1)) >> 12;
    y1[1] = -0xC0;
    y1[-3] = -0xC0;
    y1[9] = 0;
    y1[5] = 0;
    RotTransPers4((SVECTOR*)(y1 - 5), (SVECTOR*)(y1 - 1),
                  (SVECTOR*)(y1 + 3), (SVECTOR*)(y1 + 7),
                  (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                  (long*)&prim->x3, &p, &flag);
    GpuAppendPrim(4, 0x34);
  }
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  GpuAppendPrim(4, 0xC);
  PopMatrix();
}
