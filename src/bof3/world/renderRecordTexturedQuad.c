#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad vector deck the four quad corners are built in and handed to
 * RotTransPers4, at the four 8-byte vectors starting at 0x1F800014.
 * @source 0x1F800014 @kind unknown
 */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 */

/* Graph-type selector of the main executable: the draw-mode depth is 0x225
 * for graph types 1 and 2 and 0x95 otherwise. */
extern s32 GetGraphType(void);

/* Shared distance helper of the main executable: returns the projected signed
 * distance of the coordinate pair. */
s16 sampleMapHeight(s32 coord_x, s32 coord_y); /* @source 0x8015477C */

/* Shared primitive texture-state filler of the main executable. */
void func_80155560(u32 command, void* primitive, s32 mode); /* @source 0x80155560 */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F30D4
 * @behavior Overlay record draw routine called by the step handlers of this
 *           payload (the word at 0x801F3744 is entry 3 of the handler run
 *           based at 0x801F3738). It chooses the draw-mode depth from
 *           GetGraphType (0x225 for graph types 1 and 2, 0x95 otherwise),
 *           arms SetDrawMode on g_PrimCursor with both dither arguments zero
 *           and a fifth stack argument of zero, and links a 0xC-byte draw-mode
 *           packet through GpuAppendPrim. It then seeds g_PrimCursor as a
 *           POLY_FT4 through SetPolyFT4 and SetShadeTex and fills the four
 *           scratchpad vectors at 0x1F800014 from the work record published at
 *           the scratchpad pointer cell 0x1F800044. Route byte 0x08 selects the
 *           shared deck column: nonzero puts ((halfword 0x3A - 0x80) << 7) |
 *           0x40 into all four y cells and zero puts ((halfword 0x36 - 0x80) <<
 *           7) | 0x40 into all four x cells. The remaining axis then takes
 *           (base -/+ (unsigned halfword 0x30 -/+ 0x40)) on the nonzero route
 *           and (base + (unsigned halfword 0x30 +/- 0x40)) on the zero route,
 *           with base ((halfword - 0x7F) << 7) for corners 0 and 2 and
 *           ((halfword - 0x80) << 7) for corners 1 and 3. Each corner depth
 *           takes -sampleMapHeight((x + 0x4000) << 9, (y + 0x4000) << 9) / 2 plus
 *           0x40 for corners 0 and 1 and plus 0x180 for corners 2 and 3, the
 *           first pair using deck vector 0 and the second pair deck vector 1.
 *           RotTransPers4 projects the deck into the primitive vertex pairs,
 *           func_80155560 fills its texture state from 0x0151010F |
 *           (record route byte << 21) through a reloaded record pointer, and a
 *           0x28-byte packet is linked through GpuAppendPrim. Takes no
 *           arguments and returns nothing; the 0x48-byte frame keeps $ra at
 *           0x40 and $s0 through $s3 below it, with the projection depth and
 *           flag results at stack slots 0x28 and 0x2C.
 *
 *           Name evidence: the same-address spans of the sibling overlays
 *           area160, area162, area163, area164 and area165 bind 0x801F30D4 as
 *           renderRecordTexturedQuad, and this body is the POLY_FT4 record draw
 *           the overlay handlers call. The payload reaches it through the
 *           handler-table word at 0x801F3744 and through the direct calls of
 *           the state handlers.
 *
 *           Shape evidence: the spans at 0x801F30D4 of those five sibling
 *           overlays are identical to this one except the single `lui` word at
 *           0x801F33C4 (0x151 here, 0x150 there), so they are relocation- and
 *           value-different shape evidence rather than clone sources. A scan of
 *           every payload under out/binaries, including a validated masked pass
 *           over the jump and call words, finds this 0x344-byte body only at
 *           its own offset, so no byte-identical twin exists and clone is
 *           declined. Statement order, operand forms, offset spelling and
 *           declaration style follow the exact sibling sources
 *           renderDistanceSizedQuad and renderRecordQuad while every literal,
 *           table binding and deformation constant is written from this span's
 *           own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordTexturedQuad(
    void) {
  POLY_FT4* prim;
  u8* work;
  s16 cx;
  s16 cy;
  s16 hx;
  s16 hy;
  s32 tpage;
  s32 value;
  s32 offset;
  u8* tailWork;
  long depth;
  long flag;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  GpuAppendPrim(6, 0xC);

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);

  work = SPAD_ADDR(u8, 0x44u);
  work = *(u8**)work;
  if (work[8] != 0) {
    value = ((FIELD_REF(s16, work, 0x3A) - 0x80) << 7) | 0x40;
    SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x1Eu) = SPAD_REF(s16, 0x26u) =
        SPAD_REF(s16, 0x2Eu) = value;
    value = ((FIELD_REF(s16, work, 0x36) - 0x7F) << 7);
    offset = FIELD_REF(u16, work, 0x30) - 0x40;
    value -= offset;
    SPAD_REF(s16, 0x14u) = SPAD_REF(s16, 0x24u) = value;
    value = ((FIELD_REF(s16, work, 0x36) - 0x80) << 7);
    offset = FIELD_REF(u16, work, 0x30) + 0x40;
    value -= offset;
    SPAD_REF(s16, 0x1Cu) = SPAD_REF(s16, 0x2Cu) = value;
  } else {
    value = ((FIELD_REF(s16, work, 0x36) - 0x80) << 7) | 0x40;
    SPAD_REF(s16, 0x14u) = SPAD_REF(s16, 0x1Cu) = SPAD_REF(s16, 0x24u) =
        SPAD_REF(s16, 0x2Cu) = value;
    value = ((FIELD_REF(s16, work, 0x3A) - 0x7F) << 7);
    offset = FIELD_REF(u16, work, 0x30) + 0x40;
    value += offset;
    SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x26u) = value;
    value = ((FIELD_REF(s16, work, 0x3A) - 0x80) << 7);
    offset = FIELD_REF(u16, work, 0x30) - 0x40;
    value += offset;
    SPAD_REF(s16, 0x1Eu) = SPAD_REF(s16, 0x2Eu) = value;
  }

  cx = scratchpadVectors[0].vx;
  cy = FIELD_REF(s16, scratchpadVectors, 2);
  SPAD_REF(s16, 0x18u) =
      -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2 + 0x40;
  SPAD_REF(s16, 0x28u) =
      -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2 + 0x180;
  hx = scratchpadVectors[1].vx;
  hy = FIELD_REF(s16, scratchpadVectors, 0x0A);
  SPAD_REF(s16, 0x20u) =
      -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2 + 0x40;
  SPAD_REF(s16, 0x30u) =
      -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2 + 0x180;

  RotTransPers4(scratchpadVectors, scratchpadVectors + 1, scratchpadVectors + 2,
                scratchpadVectors + 3, (long*)&prim->x0, (long*)&prim->x1,
                (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
  tailWork = *(u8**)SPAD_ADDR(u8, 0x44u);
  func_80155560((tailWork[8] << 21) | 0x0151010Fu, (void*)prim, 1);
  GpuAppendPrim(6, 0x28);
}
