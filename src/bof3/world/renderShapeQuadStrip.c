#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell of the overlay run.
 * @source 0x1F800044 @kind data */
extern u16 *scratchpadWorkRecord;

/* Shape-corner table of this overlay, twelve signed bytes per index: the
 * three bytes of each corner are the signed x, y and z offsets around the
 * common 0x80 origin. The body reads the three columns at their own symbol
 * bases with a `lb`, so the columns stay separate bindings.
 * @source 0x801F4800 @kind table */
extern s8 D_801F4800[];
/* @source 0x801F4801 @kind table */
extern s8 D_801F4801[];
/* @source 0x801F4802 @kind table */
extern s8 D_801F4802[];

/* Six-quad descriptor run of this overlay, four bytes per quad: byte 0 is the
 * column offset, byte 1 the row offset, byte 2 the shape-corner index and
 * byte 3 the low byte of the texture command. The arguments 0 and 1 select
 * the two six-entry halves. Each descriptor byte is reloaded at its own use,
 * so the four columns stay volatile bindings.
 * @source 0x801F4824 @kind table */
extern volatile u8 D_801F4824[];
/* @source 0x801F4825 @kind table */
extern volatile u8 D_801F4825[];
/* @source 0x801F4826 @kind table */
extern volatile u8 D_801F4826[];
/* @source 0x801F4827 @kind table */
extern volatile u8 D_801F4827[];

/* Two-entry halfword depth table of this overlay, one entry per descriptor
 * half, loaded as the base depth of every corner.
 * @source 0x801F4854 @kind table */
extern volatile u16 D_801F4854[];

/* Texture command high-byte table indexed by the descriptor shape byte.
 * @source 0x801F4858 @kind table */
extern volatile u8 D_801F4858[];

/* Graph-type selector of the main executable: the draw-mode depth is 0x225
 * for graph types 1 and 2 and 0x95 otherwise. */
extern s32 GetGraphType(void);

/* Shared primitive texture-state filler of the main executable. */
void func_80155560(u32 command, void *primitive, s32 mode); /* @source 0x80155560 */
/* Grid-cell primitive linker of the main executable. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F3950
 * @behavior Overlay draw routine called by the state-byte +0x02 handlers
 *           with the work record byte at +0x08 and the signed halfword at
 *           +0x3E. The first argument selects one of the two six-entry
 *           descriptor halves of 0x801F4824 (24 bytes) and the matching
 *           halfword of 0x801F4854; the second is subtracted from the depth
 *           of every corner. For each of the six descriptors it adds the
 *           work record halfwords +0x36 and +0x3A to the descriptor byte
 *           offsets 0 and 1, shifts both sums into the high halves of the
 *           primitive positions, picks the draw-mode depth 0x225 when
 *           GetGraphType answers 1 or 2 and 0x95 otherwise, arms SetDrawMode
 *           on g_PrimCursor with both dither flags zero and links a 0xC-byte
 *           packet through 0x80155A08. It then seeds g_PrimCursor as a
 *           POLY_FT4 through SetPolyFT4 and SetShadeTex, builds the four
 *           scratchpad vectors at 0x1F800014 from the descriptor byte 2
 *           selected twelve-byte shape entry and the byte 0/1 offsets,
 *           projects them with RotTransPers4 into the primitive vertex pairs,
 *           fills the texture state through 0x80155560 with 0x12000000 plus
 *           the descriptor byte 3 and the high byte of 0x801F4858 indexed by
 *           that shape byte, and links the 0x28-byte packet through
 *           0x80155A08. Takes the descriptor index and depth offset, returns
 *           nothing; the 0x50-byte frame keeps ra and the six saved
 *           registers, and the work pointer is reloaded after the draw calls
 *           before the corner walk.
 *
 *           Name evidence: the descriptor run selects a six-quad textured
 *           strip per half and the body renders each quad through
 *           SetPolyFT4, RotTransPers4 and the texture filler; its shape is
 *           the reviewed renderCellTexturedQuad and renderRecordTexturedQuad
 *           draw form of this overlay family.
 * @status partial
 * @match 58.64
 * @residual Allocated saved-register roles and schedule: the prologue save
 *           group and body roles differ (arg1, depthBase, base, offset), and
 *           the RotTransPers4 deck address still materialises as four literal
 *           lui/ori pairs instead of one symbol base plus offsets.
 */
void renderShapeQuadStrip(s32 arg0, s32 arg1) {
  POLY_FT4 *prim;
  SVECTOR *v;
  u16 *work;
  volatile u16 *depthBase;
  s32 tpage;
  s32 base;
  s32 offset;
  s32 colPos;
  s32 rowPos;
  s32 i;
  s32 shapeIndex;
  s32 shapeValue;
  s32 vertex;
  long depth;
  long flag;

  depthBase = &D_801F4854[arg0];
  base = arg0 * 0x18;
  offset = base;
  do {
    work = scratchpadWorkRecord;
    colPos = (FIELD_REF(s16, work, 0x36) + D_801F4824[offset]) << 16;
    rowPos = (FIELD_REF(s16, work, 0x3A) + D_801F4825[offset]) << 16;
    if (GetGraphType() == 1 || GetGraphType() == 2) {
      tpage = 0x225;
    } else {
      tpage = 0x95;
    }
    SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, tpage, 0);
    linkGridPrimitive(colPos, rowPos, 1, 0xC);
    prim = (POLY_FT4 *)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    work = scratchpadWorkRecord;
    for (i = 0; i < 4; i++) {
      shapeIndex = D_801F4826[offset] * 12 + i * 3;
      shapeValue = D_801F4800[shapeIndex];
      vertex = FIELD_REF(s16, work, 0x36) + D_801F4824[offset] +
               (shapeValue - 0x80);
      SPAD_REF(s16, 0x14u + i * 8) = (vertex << 7) - 0x40;
      shapeIndex = D_801F4826[offset] * 12 + i * 3;
      shapeValue = D_801F4801[shapeIndex];
      vertex = FIELD_REF(s16, work, 0x3A) + D_801F4825[offset] +
               (shapeValue - 0x80);
      SPAD_REF(s16, 0x16u + i * 8) = (vertex << 7) - 0x40;
      shapeIndex = D_801F4826[offset] * 12 + i * 3;
      shapeValue = D_801F4802[shapeIndex];
      SPAD_REF(s16, 0x18u + i * 8) =
          *depthBase + (shapeValue << 7) - arg1;
    }
    do {
      v = SPAD_ADDR(SVECTOR, 0x14u);
      RotTransPers4(v, v + 1, v + 2, v + 3, (long *)&prim->x0,
                    (long *)&prim->x1, (long *)&prim->x2, (long *)&prim->x3,
                    &depth, &flag);
    } while (0);
    func_80155560(((u32)D_801F4858[D_801F4826[offset]] << 16) +
                      0x12000000u + D_801F4827[offset],
                  (void *)prim, 1);
    offset += 4;
    linkGridPrimitive(colPos, rowPos, 1, 0x28);
  } while (offset < base + 0x18);
}
