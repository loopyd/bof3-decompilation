#include "bof3/bof3.h"

extern u8 D_8014832E; /* @source 0x8014832E @kind unknown */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind unknown */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind bss */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind unknown */

s32 GetGraphType(void);
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
void func_80155560(u32 arg0, void* arg1, s32 arg2);
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 */

/* @source 0x801F381C
 * @behavior Overlay record draw routine called by this target's byte-1 state
 *           handlers (0x801F3058, 0x801F33A4, 0x801F3534, 0x801F36B4,
 *           0x801F3748, 0x801F3C54, 0x801F3EEC and 0x801F3FD0) with a mode
 *           argument of 0 or 1. It returns without drawing unless bit 0x04 of
 *           the shared effect byte 0x8014832E is set. It chooses the draw-mode
 *           texture page from GetGraphType (0x225 for graph types 1 and 2, 0x95
 *           otherwise), arms SetDrawMode on the shared primitive cursor
 *           g_PrimCursor with both dither arguments zero, appends a 0xC-byte
 *           draw-mode packet at ordering index 6, then seeds the cursor as a
 *           POLY_FT4 through SetPolyFT4 and SetShadeTex and fills the four
 *           scratchpad vectors at 0x1F800014 from the work record published at
 *           the scratchpad pointer cell 0x1F800044. Work byte 0x08 selects the
 *           orientation: nonzero puts ((halfword 0x3A - 0x80) << 7) | 0x40 into
 *           all four y cells and zero puts ((halfword 0x36 - 0x80) << 7) | 0x40
 *           into all four x cells. The remaining axis then takes base minus
 *           (unsigned halfword 0x30 minus 0x40) for corners 0 and 2 and base
 *           minus (halfword 0x30 plus 0x40) for corners 1 and 3 on the nonzero
 *           orientation, and base plus (halfword 0x30 plus 0x40) for corners 0
 *           and 2 and base plus (halfword 0x30 minus 0x40) for corners 1 and 3
 *           on the zero orientation, with base ((halfword - 0x7F) << 7) for
 *           the first and third corners and ((halfword - 0x80) << 7) for the
 *           second and fourth. When the mode argument is nonzero, the first
 *           and fourth corner depths take -sampleMapHeight((x + 0x4000) << 9,
 *           (y + 0x4000) << 9) / 2 minus the record unsigned halfword 0x3E minus
 *           0x140, while the second and third take that expression without the
 *           0x140 term, the first pair using the deck word 0 and the second
 *           pair deck word 1. When the mode argument is zero, the first and
 *           second corner depths take the record unsigned halfword 0x32 minus
 *           0x140 and the third and fourth take that halfword directly.
 *           RotTransPers4 projects the deck into the primitive vertex pairs,
 *           func_80155560 fills its texture state from ((work byte 0x08 * 0x29)
 *           << 16) | 0x26500000 | the record signed halfword 0x2E, and a
 *           0x28-byte packet is appended at ordering index 6 through
 *           0x8014E5A0. Takes one argument and returns nothing; the 0x40-byte
 *           frame keeps $ra at 0x3C and $s0 through $s2 below it, with the
 *           projection depth and flag results at stack slots 0x28 and 0x2C.
 *
 *           Shape evidence: the gate, graph-type selection, draw-mode packet,
 *           POLY_FT4 seeding and appended 0x28-byte packet follow the exact
 *           sibling renderDistanceSizedQuad at 0x801F314C, and the orientation
 *           and axis fill follow the exact sibling renderRecordTexturedQuad at
 *           0x801F30D4 of world04. This span differs from both in its mode
 *           argument depth branch, its record halfword 0x3E and 0x32 depth
 *           terms, its 0x140 depth offsets and its 0x26500000 texture command,
 *           so those siblings are shape evidence and not clone sources.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCellOrientedQuad(s32 arg0) {
  POLY_FT4* prim;
  u8* work;
  u8* tailWork;
  s16 cx;
  s16 cy;
  s16 hx;
  s16 hy;
  s32 tpage;
  s32 value;
  s32 offset;
  long depth;
  long flag;

  if ((D_8014832E & 4) == 0) {
    return;
  }
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  appendRenderPrim(6, 0xC);

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);

  work = scratchpadWorkPointer;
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

  if (arg0 != 0) {
    cx = scratchpadVectors[0].vx;
    cy = FIELD_REF(s16, scratchpadVectors, 0x02u);
    SPAD_REF(s16, 0x18u) =
        -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2 -
        FIELD_REF(u16, scratchpadWorkPointer, 0x3Eu) - 0x140;
    SPAD_REF(s16, 0x28u) =
        -sampleMapHeight((cx + 0x4000) << 9, (cy + 0x4000) << 9) / 2 -
        FIELD_REF(u16, scratchpadWorkPointer, 0x3Eu);
    hx = scratchpadVectors[1].vx;
    hy = FIELD_REF(s16, scratchpadVectors, 0x0Au);
    SPAD_REF(s16, 0x20u) =
        -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2 -
        FIELD_REF(u16, scratchpadWorkPointer, 0x3Eu) - 0x140;
    SPAD_REF(s16, 0x30u) =
        -sampleMapHeight((hx + 0x4000) << 9, (hy + 0x4000) << 9) / 2 -
        FIELD_REF(u16, scratchpadWorkPointer, 0x3Eu);
  } else {
    SPAD_REF(s16, 0x18u) = SPAD_REF(s16, 0x20u) =
        FIELD_REF(u16, scratchpadWorkPointer, 0x32u) - 0x140;
    SPAD_REF(s16, 0x28u) = SPAD_REF(s16, 0x30u) =
        FIELD_REF(u16, scratchpadWorkPointer, 0x32u);
  }

  RotTransPers4(scratchpadVectors, scratchpadVectors + 1, scratchpadVectors + 2,
                scratchpadVectors + 3, (long*)&prim->x0, (long*)&prim->x1,
                (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
  tailWork = scratchpadWorkPointer;
  func_80155560(((tailWork[8] * 0x29) << 16) | 0x26500000 |
                    FIELD_REF(s16, tailWork, 0x2Eu),
                (void*)prim, 1);
  appendRenderPrim(6, 0x28);
}
