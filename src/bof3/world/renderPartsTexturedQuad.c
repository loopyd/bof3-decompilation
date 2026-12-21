#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell this overlay publishes. The original
 * materializes the cell with a fresh lui/lw pair at each of its three use
 * groups, so the body takes one pointer local per group. */
extern u8* workRecordSlot; /* @source 0x1F800044 @kind data */

/* Scratchpad deck of the four 8-byte vectors the quad corners are built in and
 * handed to RotTransPers4, based at 0x1F800014. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind unknown */

/* Graphics-type query of the resident executable. */
extern s32 GetGraphType(void);

/* Shared primitive linker and texture-state filler of the resident executable. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
void func_80155560(u32 arg0, void* arg1, s32 arg2);

/* @source 0x801F3244
 * @behavior Overlay draw routine that raises the textured work-record parts
 *           quad. It chooses the draw-mode depth from GetGraphType (0x225 for
 *           graph types 1 and 2, 0x95 otherwise), installs that draw mode on
 *           g_PrimCursor through SetDrawMode with both dither arguments zero,
 *           and links a 0xC-byte draw-mode cell at the work-record position
 *           pair 0x34/0x38 through the shared primitive linker 0x80155A08.
 *           It then seeds g_PrimCursor as a POLY_FT4 through SetPolyFT4 and
 *           SetShadeTex, fills the four scratchpad vectors at 0x1F800014 as a
 *           quad whose x corners are the unsigned work halfword 0x30 less
 *           0x37C0 for corners 0 and 2 and less 0x36C0 for corners 1 and 3,
 *           whose y is 0x16C0 for all four corners and whose depths are 0x140
 *           for corners 0 and 1 and 0x280 for corners 2 and 3, projects the
 *           four corners into the primitive vertex pairs through
 *           RotTransPers4, fills the texture state from the packed word
 *           0x2378013D through func_80155560 and links the 0x28-byte quad at
 *           the same position pair through 0x80155A08. Takes no arguments and
 *           returns nothing; the 0x38-byte frame keeps $ra and $s0 and the two
 *           projection output words at 0x28 and 0x2C.
 *
 * Name evidence: the position pair 0x34/0x38 is the work-record parts block
 *           origin, the halfword 0x30 is the parts extent the neighbouring
 *           handler 0x801F2CFC advances and 0x801F2CA8 arms, and the
 *           POLY_FT4 packet with texture state word 0x2378013D and 0x28-byte
 *           link identifies a textured quad. The draw-mode selection and deck
 *           construction follow the exact same-target and sibling draw
 *           routines renderDistanceSizedQuad and renderSizedCenterPage.
 *
 * Shape: no byte-identical or near-identical twin exists. A scan of all 398
 *           extracted payloads under out/binaries found only this payload at
 *           offset 0x644 for the full 0x18C-byte span, and a second scan with
 *           every jal word masked found only the same self-hit. The range
 *           opens with its own addiu sp and closes with jr ra, so the data and
 *           carve levers are ineligible, and the target-wide data-candidates
 *           report ranked no candidate. The body is seeded from the original
 *           bytes; the two GetGraphType arms follow the exact
 *           emitSemiTransSprite shape and the scratchpad deck stores follow
 *           the exact renderDistanceSizedQuad chained-store order.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPartsTexturedQuad(void) {
  POLY_FT4* prim;
  long depth;
  long flag;
  s32 mode;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    mode = 0x225;
  } else {
    mode = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, mode, 0);
  linkGridPrimitive(*(s32*)(workRecordSlot + 0x34), *(s32*)(workRecordSlot + 0x38), 0, 0xC);
  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);
  scratchpadVectors[0].vx = scratchpadVectors[2].vx = *(u16*)(workRecordSlot + 0x30) - 0x37C0;
  scratchpadVectors[1].vx = scratchpadVectors[3].vx = *(u16*)(workRecordSlot + 0x30) - 0x36C0;
  SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x1Eu) = SPAD_REF(s16, 0x26u) =
      SPAD_REF(s16, 0x2Eu) = 0x16C0;
  SPAD_REF(s16, 0x18u) = SPAD_REF(s16, 0x20u) = 0x140;
  SPAD_REF(s16, 0x28u) = SPAD_REF(s16, 0x30u) = 0x280;
  RotTransPers4(scratchpadVectors, scratchpadVectors + 1, scratchpadVectors + 2, scratchpadVectors + 3,
                (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                (long*)&prim->x3, &depth, &flag);
  func_80155560(0x2378013D, (void*)prim, 1);
  linkGridPrimitive(*(s32*)(workRecordSlot + 0x34), *(s32*)(workRecordSlot + 0x38), 0, 0x28);
}
