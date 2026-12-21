#include "bof3/bof3.h"

extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */
extern u16 projectedScreenPairState[]; /* @source 0x1F800034 @kind data */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind unknown */

s32 GetGraphType(void);
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
void func_8017AA80(void* arg0);

/* @source 0x801F3AF8
 * @behavior Overlay flat-line emitter called by this target's second-table
 *           handler at 0x801F36CC after its quad draw. It chooses the draw-mode
 *           texture page from GetGraphType (0x225 for types 1 and 2, 0x95
 *           otherwise), arms SetDrawMode on the shared primitive cursor
 *           g_PrimCursor with the first dither argument zero and the second
 *           one, and links a 0xC-byte draw-mode packet at the record position
 *           pair 0x34/0x38 through linkGridPrimitive with kind 1. It then seeds the
 *           cursor as a LINE_F2 through func_8017AA80, marks the packet
 *           semi-transparent, and writes (D_80143E6C & 1) << 7 into its red,
 *           green and blue bytes. It writes the depth of the first two
 *           scratchpad vectors at 0x1F800014 from
 *           -sampleMapHeight((vx + 0x4000) << 9, (vy + 0x4000) << 9) / 2 + 4 +
 *           (D_80143E6C % 48) * 2, projecting the three vectors into the line
 *           screen pair, a second screen pair, and the scratchpad pair at
 *           0x1F800034 through RotTransPers3, and links the 0x10-byte line
 *           packet at the same position pair with kind 1. Finally it re-arms
 *           SetDrawMode on the shared cursor with both dither arguments zero
 *           and links a further 0xC-byte draw-mode packet at the same position
 *           pair with kind 1. Takes no arguments and returns nothing; the
 *           0x38-byte frame keeps $ra at 0x34 and $s0 through $s2 below it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPhasedFlatLine(void) {
  SVECTOR* v;
  SVECTOR* w;
  LINE_F2* prim;
  s32 mode;
  long depth;
  long flag;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    mode = 0x225;
  } else {
    mode = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, mode, 0);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                FIELD_REF(s32, D_1F800044, 0x38), 1, 0xC);

  prim = (LINE_F2*)g_PrimCursor;
  func_8017AA80(prim);
  SetSemiTrans(prim, 1);
  prim->r0 = prim->g0 = prim->b0 = (D_80143E6C & 1) << 7;

  v = scratchpadVectors;
  w = v + 1;
  SPAD_REF(s16, 0x18u) =
      -sampleMapHeight((v[0].vx + 0x4000) << 9,
                     (SPAD_REF(s16, 0x16u) + 0x4000) << 9) / 2 + 4 +
      (D_80143E6C % 48) * 2;
  SPAD_REF(s16, 0x20u) =
      -sampleMapHeight((w->vx + 0x4000) << 9,
                     (SPAD_REF(s16, 0x1eu) + 0x4000) << 9) / 2 + 4 +
      (D_80143E6C % 48) * 2;

  RotTransPers3(v, v + 1, v + 2, (long*)&prim->x0, (long*)&prim->x1,
                (long*)projectedScreenPairState, &depth, &flag);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                FIELD_REF(s32, D_1F800044, 0x38), 1, 0x10);

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    mode = 0x225;
  } else {
    mode = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, mode, 0);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                FIELD_REF(s32, D_1F800044, 0x38), 1, 0xC);
}
