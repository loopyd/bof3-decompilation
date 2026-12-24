#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared frame counter of the main executable; its low bits select the phase
 * and colour progression of the sixteen quads. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared rotation matrix the record vector is combined with. */
extern MATRIX workRotationMatrix; /* @source 0x801492E8 @kind data */

/* Scratchpad vectors the four projected quad corners occupy. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

/* Scratchpad work-record pointer cell. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared main-executable helpers of the record drawer. */
s32 GetGraphType(void);
void func_8017A9E0(POLY_GT4* arg0);
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F2D44
 * @behavior Record drawer called by stateVectorRunsFocus when the shared focus
 *           point lies near the work record vector. It pushes the GTE matrix,
 *           selects the draw-mode texture page 0x225 for graph types 1 and 2
 *           and 0x95 otherwise, queues the 0xC-byte draw-mode packet at
 *           ordering-table index 4, and builds a local rotation matrix whose z
 *           component is 0x40 minus the distance of the low byte of twice the
 *           shared frame counter D_80143E6C from 0x80. It reads the work record
 *           vector at offsets 0x34/0x38/0x3C, fills matrix translation through
 *           RotTrans, combines it with the shared rotation matrix
 *           workRotationMatrix through MulMatrix2, and installs the result for the GTE.
 *           It then emits sixteen textured Gouraud quads at the primitive
 *           cursor. Every quad selects tpage 0x2B for graph types 1 and 2 and
 *           0x1B otherwise, sets its UV lanes from the quad index, clut 0x78CF,
 *           and fills its vertex colours and four scratch vectors at
 *           0x1F800014 from the frame-counter phases: the x lanes advance by
 *           twelve per corner, the y lanes take the sine of the index-shifted
 *           phase scaled by the corner index, the z lanes are -0x90 for the
 *           front pair and 0 for the back pair, and the red/green/blue groups
 *           step around the shared frame counter. Each quad is projected
 *           through RotTransPers4 into its screen vertex pair and queued at
 *           ordering-table index 4 with size 0x34. After sixteen quads it
 *           repeats the graph-type page selection with dtd 0, queues the
 *           0xC-byte draw-mode packet and pops the matrix. Takes no arguments
 *           and returns nothing; its 0x80-byte frame keeps $ra and $s0-$s5
 *           above the source vector, rotation vector, matrix and projection
 *           scratch.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWorkVectorQuads(
    void) {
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
  s32 next;
  u32 row;
  s16 height;
  s16 left;
  s16 right;
  u8 shade;
  s32 intensity;
  s32 phase0;
  s32 phase1;

  PushMatrix();
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(4, 0xC);
  work = scratchpadWorkPointer;
  rotation.vy = 0;
  rotation.vx = 0;
  rotation.vz =
      0x40 - __builtin_abs(0x80 - ((D_80143E6C << 1) & 0xFF));
  src.vx = FIELD_REF(s32, work, 0x34);
  src.vy = FIELD_REF(s32, work, 0x38);
  src.vz = FIELD_REF(s32, work, 0x3C);
  RotTrans(&src, (VECTOR*)matrix.t, &flag);
  RotMatrix(&rotation, &matrix);
  MulMatrix2(&workRotationMatrix, &matrix);
  SetRotMatrix(&matrix);
  SetTransMatrix(&matrix);
  for (i = 0; i < 16; i++) {
    v = scratchpadVectors;
    y0 = (s16*)&v[0].vy;
    y1 = (s16*)&v[1].vy;
    prim = (POLY_GT4*)g_PrimCursor;
    func_8017A9E0(prim);
    SetShadeTex(prim, 0);
    prim->tpage = (GetGraphType() == 1 || GetGraphType() == 2) ? 0x2B : 0x1B;
    prim->u0 = 0x20 - i * 2;
    prim->v0 = 0xC0;
    prim->u1 = 0x1E - i * 2;
    prim->v1 = 0xC0;
    prim->u2 = 0x20 - i * 2;
    prim->v2 = 0xD8;
    prim->u3 = 0x1E - i * 2;
    prim->v3 = 0xD8;
    prim->clut = 0x78CF;
    phase0 = D_80143E6C << 9;
    c = mathCosineFixed(i == 0 ? phase0 & 0xFFF :
                        (phase0 + ((i - 1) << 9)) & 0xFFF);
    if (i == 0) {
      prim->b0 = 0x80;
    } else {
      intensity = ((c * (i - 1)) >> 11) + 0x80;
      prim->b0 = intensity;
    }
    c = prim->b0;
    prim->r0 = prim->g0 = prim->b0 = c;
    c = ((mathCosineFixed(((i + D_80143E6C) << 9) & 0xE00) * i) >> 11) - 0x80;
    shade = c;
    prim->b2 = shade;
    prim->g2 = shade;
    prim->r2 = shade;
    prim->b1 = shade;
    prim->g1 = shade;
    prim->r1 = shade;
    next = i + 1;
    c3 = ((mathCosineFixed(((next + D_80143E6C) << 9) & 0xE00) * next) >> 11) - 0x80;
    prim->b3 = c3;
    prim->g3 = c3;
    prim->r3 = c3;
    left = -i * 12;
    right = -next * 12;
    v[2].vx = left;
    v[0].vx = left;
    v[3].vx = right;
    v[1].vx = right;
    phase1 = D_80143E6C << 9;
    c = mathSineFixed(i == 0 ? phase1 & 0xFFF :
                      (phase1 - ((i - 1) << 9)) & 0xFFF);
    if (i == 0) {
      *y0 = 0;
    } else {
      *y0 = (c * (i - 1)) >> 13;
    }
    height = (u32)(mathSineFixed(((D_80143E6C - i) << 9) & 0xE00) * i) >> 13;
    y1[4] = height;
    y1[0] = height;
    row = i + 1;
    y1[8] = (mathSineFixed(((D_80143E6C - row) << 9) & 0xE00) * (s32)row) >> 13;
    y1[1] = -0x90;
    y1[-3] = -0x90;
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
