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
 * @behavior Overlay record draw routine called at the end of the five byte-2
 *           state handlers of the handler table based at 0x801F3424 (entries 0
 *           to 4 call it directly). It chooses the draw-mode depth from
 *           GetGraphType (0x225 for graph types 1 and 2, 0x95 otherwise), arms
 *           SetDrawMode on g_PrimCursor with both dither arguments zero and a
 *           fifth stack argument of zero, and links a 0xC-byte draw-mode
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
 *           RotTransPers4 projects the deck into the primitive vertex pairs.
 *           func_80155560 then fills its texture state from a reloaded record
 *           pointer with (route byte << 21) | 0x0150010F, additionally setting
 *           bit 0x10000 when the route byte is zero, and a 0x28-byte packet is
 *           linked through GpuAppendPrim. Takes no arguments and returns
 *           nothing; the 0x48-byte frame keeps $ra at 0x40 and $s0 through $s3
 *           below it, with the projection depth and flag results at stack
 *           slots 0x28 and 0x2C.
 *
 *           Name evidence: the same-address spans of the sibling overlays
 *           area158, area160, area162, area163, area164, area165 and area166
 *           bind 0x801F30D4 as renderRecordTexturedQuad, and this body is the
 *           POLY_FT4 record draw the overlay handlers call.
 *
 *           Shape evidence: this 0x350-byte span matches the area158, area162
 *           and area166 spans word for word up to offset 0x2F0; the tail from
 *           0x801F33C4 differs, carrying the 0x0150010F texture command with
 *           its conditional 0x10000 bit instead of their route expressions, so
 *           those spans are shape donors rather than clone sources. A scan of
 *           all extracted payloads under out/binaries, including a masked pass
 *           over jump and call targets, finds this span only in its own
 *           payload, so no byte-identical twin exists and clone was declined.
 *           Statement order, operand forms, offset spelling and declaration
 *           style follow the exact sibling renderRecordTexturedQuad while the
 *           texture-command tail is written from this span's own bytes.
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
  u32 command;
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
  command = (tailWork[8] << 21) | 0x0150010Fu;
  if (tailWork[8] == 0) {
    command |= 0x10000u;
  }
  func_80155560(command, (void*)prim, 1);
  GpuAppendPrim(6, 0x28);
}
