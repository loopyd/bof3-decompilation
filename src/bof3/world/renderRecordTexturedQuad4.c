#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad vector deck the four quad corners are built in and handed to
 * RotTransPers4, at the four 8-byte vectors starting at 0x1F800014.
 * @source 0x1F800014 @kind unknown
 */
extern SVECTOR scratchpadVectors[];

/* Graph-type selector of the main executable: the draw-mode depth is 0x225
 * for graph types 1 and 2 and 0x95 otherwise. */
extern s32 GetGraphType(void);

/* Shared distance helper of the main executable: returns the projected signed
 * distance of the coordinate pair. */
s16 sampleMapHeight(s32 coord_x, s32 coord_y); /* @source 0x8015477C */

/* Shared primitive texture-state filler of the main executable. */
void func_80155560(u32 command, void* primitive, s32 mode); /* @source 0x80155560 */

/* Shared primitive linker of the main executable: links the packet at the
 * record position pair 0x34/0x38 with the given kind and advances by the
 * given size. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F3F84
 * @behavior Overlay record draw routine called by the byte-2 state handlers of
 *           this payload at 0x801F3AD0, 0x801F3C68, 0x801F3DA8 and
 *           0x801F3E04. It probes GetGraphType twice and picks draw-mode
 *           texture depth 0x225 for types 1 and 2 and 0x95 otherwise, arms
 *           SetDrawMode on the shared primitive cursor g_PrimCursor with both
 *           dither arguments zero, and links a 0xC-byte packet at the record
 *           position words 0x34 and 0x38 through linkGridPrimitive with kind -2.
 *           It seeds the cursor as a POLY_FT4 through SetPolyFT4 and
 *           SetShadeTex, then fills the four scratchpad vectors at 0x1F800014
 *           from the work record published at scratchpad pointer cell
 *           0x1F800044. Route byte 0x08 selects the shared column: nonzero puts
 *           ((halfword 0x3A - 0x80) << 7) | 0x40 into all four y cells and zero
 *           puts ((halfword 0x36 - 0x80) << 7) | 0x40 into all four x cells.
 *           The remaining axis then takes (base -/+ (unsigned halfword 0x30
 *           -/+ 0x40)) on the nonzero route and (base + (unsigned halfword
 *           0x30 +/- 0x40)) on the zero route, with base ((halfword - 0x7F) <<
 *           7) for corners 0 and 2 and ((halfword - 0x80) << 7) for corners 1
 *           and 3. Each corner depth takes -sampleMapHeight((x + 0x4000) << 9,
 *           (y + 0x4000) << 9) / 2 plus 0x40 for corners 0 and 1 and plus
 *           0x180 for corners 2 and 3, the first pair using deck vector 0 and
 *           the second pair deck vector 1. RotTransPers4 projects the deck into
 *           the primitive vertex pairs, func_80155560 fills its texture state
 *           from (route byte << 21) | 0x01500000 | (signed halfword 0x2E)
 *           through a reloaded record pointer, and a 0x28-byte packet is linked
 *           at the same record position words through linkGridPrimitive with kind
 *           -2. Takes no arguments and returns nothing; the 0x48-byte frame
 *           keeps $ra at 0x40 and $s0 through $s3 below it, with the
 *           projection depth and flag results at stack slots 0x28 and 0x2C.
 *
 *           Name evidence: the same-shape spans of the sibling overlays
 *           area158, area160, area162, area163, area164, area165 and area166
 *           bind 0x801F30D4 as renderRecordTexturedQuad, and area157 binds its
 *           similar record draw as renderRecordQuad; this body is the POLY_FT4
 *           record draw the overlay handlers call. Clone declined: a
 *           little-endian word compare of this 0x370-byte span against every
 *           payload under out/binaries, masking lui and jump words, finds this
 *           span only in its own payload, so no byte-identical twin exists.
 *
 *           Shape evidence: the exact sibling renderRecordTexturedQuad of
 *           area158 supplied the standard statement order, the scratchpad deck
 *           fills, the pointer-local reload points and the depth expressions;
 *           the exact sibling renderRecordQuad of area157 supplied the
 *           GetGraphType branch layout, the linkGridPrimitive append calls with
 *           kind -2 and the reloaded texture-command pointer. Both spans differ
 *           in their helper words and texture command, so they are shape donors
 *           rather than clone sources, and every literal, passed constant and
 *           operand form here follows this span's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordTexturedQuad(
    void) {
  POLY_FT4* prim;
  u8* setupWork;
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
  tailWork = SPAD_ADDR(u8, 0x44u);
  tailWork = *(u8**)tailWork;
  func_80155560((tailWork[8] << 21) | 0x01500000 |
                    FIELD_REF(s16, tailWork, 0x2E),
                (void*)prim, 1);
  tailWork = SPAD_ADDR(u8, 0x44u);
  tailWork = *(u8**)tailWork;
  linkGridPrimitive(FIELD_REF(s32, tailWork, 0x34),
                FIELD_REF(s32, tailWork, 0x38), -2, 0x28);
}
