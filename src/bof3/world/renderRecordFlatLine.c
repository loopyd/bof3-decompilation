#include "bof3/bof3.h"

extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind bss */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind unknown */
extern u16 projectedScreenPairState[]; /* @source 0x1F800034 @kind data */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind unknown */

s32 GetGraphType(void);
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void func_8017AA80(void* arg0);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F48E0
 * @behavior Overlay record flat-line emitter called at the end of this
 *           target's byte-2 state handlers 0x801F4278, 0x801F4340 and
 *           0x801F447C. It chooses the draw-mode texture page from GetGraphType
 *           (0x225 for graph types 1 and 2, 0x95 otherwise), arms SetDrawMode
 *           on the shared primitive cursor g_PrimCursor with the first dither
 *           argument zero and the second one, and links a 0xC-byte draw-mode
 *           packet at the work record position pair 0x34/0x38 through
 *           linkGridPrimitive with kind 1. It then seeds the cursor as a LINE_F2
 *           through func_8017AA80, marks the packet semi-transparent, and writes
 *           (D_80143E6C & 1) << 7 into its red, green and blue bytes. It writes
 *           the depth of the first two scratchpad vectors at 0x1F800014 from
 *           -sampleMapHeight((vx + 0x4000) << 9, (vy + 0x4000) << 9) / 2 minus
 *           the work record unsigned halfword 0x3E plus 0xFFC4 plus
 *           (D_80143E6C % 48) * 2, projecting the three vectors into the line
 *           screen pair, a second screen pair, and the scratchpad pair at
 *           0x1F800034 through RotTransPers3, and links the 0x10-byte line
 *           packet at the same position pair with kind 1. Finally it re-arms
 *           SetDrawMode on the shared cursor with both dither arguments zero and
 *           links a further 0xC-byte draw-mode packet at the same position pair
 *           with kind 1. Takes no arguments and returns nothing; the 0x40-byte
 *           frame keeps $ra at 0x38 and $s0 through $s3 below it.
 *
 *           Shape evidence: the statement order, draw-mode sequence and line
 *           projection follow the exact sibling renderPhasedFlatLine at
 *           0x801F3AF8 of world03/area117/13; this span instead subtracts the
 *           work record halfword 0x3E and adds 0xFFC4 where the sibling adds 4,
 *           which also raises its frame and saved-register set, so the sibling
 *           is shape evidence and not a clone source.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordFlatLine(void) {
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
  linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                FIELD_REF(s32, scratchpadWorkPointer, 0x38), 1, 0xC);

  prim = (LINE_F2*)g_PrimCursor;
  func_8017AA80(prim);
  SetSemiTrans(prim, 1);
  prim->r0 = prim->g0 = prim->b0 = (D_80143E6C & 1) << 7;

  v = scratchpadVectors;
  w = v + 1;
  SPAD_REF(s16, 0x18u) =
      -sampleMapHeight((v[0].vx + 0x4000) << 9,
                     (SPAD_REF(s16, 0x16u) + 0x4000) << 9) / 2 -
      FIELD_REF(u16, scratchpadWorkPointer, 0x3Eu) + 0xFFC4 +
      (D_80143E6C % 48) * 2;
  SPAD_REF(s16, 0x20u) =
      -sampleMapHeight((w->vx + 0x4000) << 9,
                     (SPAD_REF(s16, 0x1Eu) + 0x4000) << 9) / 2 -
      FIELD_REF(u16, scratchpadWorkPointer, 0x3Eu) + 0xFFC4 +
      (D_80143E6C % 48) * 2;

  RotTransPers3(v, v + 1, v + 2, (long*)&prim->x0, (long*)&prim->x1,
                (long*)projectedScreenPairState, &depth, &flag);
  linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                FIELD_REF(s32, scratchpadWorkPointer, 0x38), 1, 0x10);

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    mode = 0x225;
  } else {
    mode = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, mode, 0);
  linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                FIELD_REF(s32, scratchpadWorkPointer, 0x38), 1, 0xC);
}
