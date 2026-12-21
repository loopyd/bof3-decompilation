#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkRecord; /* @source 0x1F800044 @kind data */

/* Scratchpad vector anchor at 0x1F800018. The four corner depths are stored
 * directly at 0x1F800018, 0x1F800020, 0x1F800028 and 0x1F800030, and the
 * corner vector deck at 0x1F800014 is derived from this anchor. */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */

/* Signed one-byte scale table of this overlay's own data run at 0x801F3920:
 * the record byte at offset 0x0A indexes its nonzero sign entries to scale the
 * unsigned width halfword at offset 0x30. The original reloads the table byte
 * for each of the four corner expressions and keeps the unsigned byte load
 * followed by its own sign extension. */
extern volatile u8 D_801F3920[]; /* @source 0x801F3920 @kind data */

/* Graph-type selector of the main executable: the draw-mode depth is 0x225
 * for graph types 1 and 2 and 0x95 otherwise. */
/* @source 0x8017B2B4 @kind function */
extern s32 GetGraphType(void);

/* Texture-state filler of the main executable: it completes the primitive
 * packet with the packed texture-state word in its first argument. */
/* @source 0x80155560 @kind function */
extern void func_80155560(u32 arg0, void* arg1, s32 arg2);

/* Primitive linker of the main executable: it links the packet at the record
 * position pair 0x34/0x38 with the given kind and advances by the given size. */
/* @source 0x80155A08 @kind function */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F3108
 * @behavior Overlay record draw routine called by the byte-2 state handlers at
 *           0x801F2C48, 0x801F2F2C, 0x801F2F88 and 0x801F3098. It probes
 *           GetGraphType twice and picks draw-mode texture depth 0x225 for
 *           types 1 and 2 and 0x95 otherwise, arms SetDrawMode on the shared
 *           primitive cursor g_PrimCursor with both dither arguments zero, and
 *           links a 0xC-byte packet at the record position words 0x34 and 0x38
 *           through linkGridPrimitive with kind -2. It seeds the cursor as a
 *           POLY_FT4 through SetPolyFT4 and SetShadeTex, then fills the four
 *           scratchpad vectors at 0x1F800014 from the work record published
 *           at scratchpad cell 0x1F800044. Route byte 0x08 selects the shared
 *           column: nonzero puts ((halfword 0x3A - 0x80) << 7) | 0x40 into
 *           all four y cells, zero puts ((halfword 0x36 - 0x80) << 7) | 0x40
 *           into all four x cells. On the nonzero route the x cells subtract
 *           the product of unsigned width halfword 0x30 and the signed byte
 *           D_801F3920[record byte 0x0A] from ((halfword 0x36 - 0x7F) << 7) or
 *           from the next column base for corners 1 and 3; on the zero route
 *           the y cells add that product to the same bases from halfword 0x3A.
 *           The four depths take unsigned halfword 0x3E less 0x140 for corners
 *           0 and 1 and the halfword unchanged for corners 2 and 3.
 *           RotTransPers4 projects the deck into the primitive's four corner
 *           pairs, func_80155560 fills the packet texture state from
 *           0x01500117 | (route << 21) | (mode << 16) with the record byte
 *           0x0A complemented when the route byte is zero, and a 0x28-byte
 *           packet is linked at the same record position words through
 *           linkGridPrimitive with kind -2. Takes no arguments and returns nothing;
 *           the 0x38-byte frame keeps $ra at 0x34 and $s0 at 0x30, with the
 *           RotTransPers4 depth and flag results at stack slots 0x28 and 0x2C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordQuad(void) {
  u8* setupWork;
  u8* work;
  u8* depthWork;
  u8* tailWork;
  s16* vx;
  s16* vz;
  POLY_FT4* prim;
  s32 tpage;
  s32 offset;
  s32 value;
  s32 depthA;
  s32 depthB;
  s32 route;
  s32 mode;
  long depth;
  long flag;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  setupWork = SPAD_ADDR(u8, 0x44u);
  setupWork = *(u8**)setupWork;
  linkGridPrimitive(FIELD_REF(s32, setupWork, 0x34),
                FIELD_REF(s32, setupWork, 0x38), -2, 0xC);

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);

  work = SPAD_ADDR(u8, 0x44u);
  work = *(u8**)work;
  if (work[8] != 0) {
    value = ((FIELD_REF(s16, work, 0x3A) - 0x80) << 7) | 0x40;
    SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x1Eu) = SPAD_REF(s16, 0x26u) =
        SPAD_REF(s16, 0x2Eu) = value;
    offset = FIELD_REF(u16, work, 0x30) * (s8)D_801F3920[work[0x0A]] - 0x40;
    value = ((FIELD_REF(s16, work, 0x36) - 0x7F) << 7) - offset;
    SPAD_REF(s16, 0x14u) = SPAD_REF(s16, 0x24u) = value;
    offset = FIELD_REF(u16, work, 0x30) * (s8)D_801F3920[work[0x0A]] + 0x40;
    value = ((FIELD_REF(s16, work, 0x36) - 0x80) << 7) - offset;
    SPAD_REF(s16, 0x1Cu) = SPAD_REF(s16, 0x2Cu) = value;
  } else {
    value = ((FIELD_REF(s16, work, 0x36) - 0x80) << 7) | 0x40;
    SPAD_REF(s16, 0x14u) = SPAD_REF(s16, 0x1Cu) = SPAD_REF(s16, 0x24u) =
        SPAD_REF(s16, 0x2Cu) = value;
    offset = FIELD_REF(u16, work, 0x30) * (s8)D_801F3920[work[0x0A]] + 0x40;
    value = ((FIELD_REF(s16, work, 0x3A) - 0x7F) << 7) + offset;
    SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x26u) = value;
    offset = FIELD_REF(u16, work, 0x30) * (s8)D_801F3920[work[0x0A]] - 0x40;
    value = ((FIELD_REF(s16, work, 0x3A) - 0x80) << 7) + offset;
    SPAD_REF(s16, 0x1Eu) = SPAD_REF(s16, 0x2Eu) = value;
  }

  vz = &scratchpadEdgeZState;
  vx = (s16*)((u8*)vz - 4);
  depthWork = SPAD_ADDR(u8, 0x44u);
  depthWork = *(u8**)depthWork;
  depthA = FIELD_REF(u16, depthWork, 0x3E) - 0x140;
  SPAD_REF(s16, 0x20u) = depthA;
  *vz = depthA;
  depthB = FIELD_REF(u16, depthWork, 0x3E);
  SPAD_REF(s16, 0x30u) = depthB;
  SPAD_REF(s16, 0x28u) = depthB;

  RotTransPers4((SVECTOR*)&vx[0], (SVECTOR*)&vx[4], (SVECTOR*)&vx[8],
                (SVECTOR*)&vx[0xC], (long*)&prim->x0, (long*)&prim->x1,
                (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);

  route = FIELD_REF(u8, scratchpadWorkRecord, 0x08);
  mode = FIELD_REF(u8, scratchpadWorkRecord, 0x0A);
  func_80155560((0x01500117 | (route << 21)) |
                    ((route == 0 ? (mode ^ 1) : mode) << 16),
                (void*)prim, 1);

  tailWork = SPAD_ADDR(u8, 0x44u);
  tailWork = *(u8**)tailWork;
  linkGridPrimitive(FIELD_REF(s32, tailWork, 0x34),
                FIELD_REF(s32, tailWork, 0x38), -2, 0x28);
}
