#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * because the original re-materialises its address for every access with a
 * `lui %hi` plus `%lo` load pair instead of keeping one base live. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared overlay-focus halfwords at 0x8014930A/0x8014930E, the point the
 * sibling lifts compare against the work record halfwords 0x36/0x3A. The
 * original reads each once with a `lui`/`lh` pair. */
extern s16 renderCellXState; /* @source 0x8014930A @kind unknown */
extern s16 renderCellYState; /* @source 0x8014930E @kind unknown */

/* Shared frame counter at 0x80143E6C, read once per projected axis. This body
 * takes its low byte after a left shift by four and scales it by the overlay
 * parity byte pair, which is the sine/cosine phase step it feeds the angular
 * helpers below. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind unknown */

/* Overlay byte pair at 0x801F47F4: two signed phase scales selected by the row
 * parity of the grid walk and read with `lb` off a `%hi`/`%lo` base plus the
 * parity register. The pair sits inside the overlay's trailing data span, whose
 * table base 0x801F47D4 Splat already publishes, so it binds as an interior
 * word of that run with no second map row. */
extern s8 D_801F47F4[]; /* @source 0x801F47F4 @kind data */

/* Scratchpad projection vector at 0x1F800014, the three halfwords RotTransPers
 * reads here. The original materialises its address as a value (lui plus
 * addiu %lo) and keeps it live across the grid walk, so it is taken by name. */
extern s16 scratchpadVectors; /* @source 0x1F800014 @kind data */

/* Shared grid-cell primitive linker: takes the cell origin pair, the kind and
 * the size class. This body links kind-1, 0xC-class cells. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared primitive helpers: prepareCursorPrimitive prepares the primitive just taken
 * from g_PrimCursor, mathSineFixed/mathCosineFixed return the sine and cosine of
 * a 12-bit phase in the same fixed-point scale the >> 6 products below reduce,
 * and sampleMapHeight answers the seeded depth word from the record cursor pair. */
void prepareCursorPrimitive(void* arg0); /* @source 0x8017AA30 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */

s32 GetGraphType(void);

/* @source 0x801F3234
 * @behavior Overlay warp-grid drawer. On the record's first step (byte +2
 *           zero) it seeds record word 0x3C with the signed halfword answer of
 *           the shared helper 0x8015477C taken over the record cursor pair
 *           words 0x34/0x38, then advances byte +2 by one. It then measures the
 *           record read through the pointer cell at 0x1F800044 against the
 *           shared point at 0x8014930A/0x8014930E: the halfwords at record
 *           offsets 0x36 and 0x3A are subtracted from those two shared
 *           halfwords, each difference is replaced by its magnitude, and the
 *           body returns as soon as their sum is not below 0x15. Otherwise it
 *           advances the record step byte at 0x09 by two, picks the draw-mode
 *           tpage argument by re-reading GetGraphType for graphics types 1 and
 *           2 (0x2A5) and falling back to 0xB5, arms the shared cursor with
 *           SetDrawMode(g_PrimCursor, 0, 1, tpage, 0), and links a kind-1,
 *           0xC-class grid-cell primitive at the record cursor pair 0x34/0x38.
 *           It then walks a sixteen by sixteen grid. The row loop re-reads the
 *           record once for the row tint, which is the complement of the step
 *           byte minus the row times sixteen, and takes the row parity as the
 *           selector into the overlay byte pair at 0x801F47F4. Every cell takes
 *           the primitive cursor, seeds it with prepareCursorPrimitive, marks it
 *           semi-transparent and paints its colour bytes 0x04/0x05/0x06 with
 *           the row tint. The cell phase is the column shifted left by eight,
 *           offset by the low byte of the shared frame counter at 0x80143E6C
 *           shifted left by four and multiplied by the selected signed parity
 *           byte; the sine of that phase, reduced by six and tripled, biased by
 *           -0x4000 and added to record word 0x34 shifted right by nine, becomes
 *           the scratch vector x, its cosine in the same form over record word
 *           0x38 becomes y, and z is minus half the seeded record word 0x3C less
 *           twice the cell tint. RotTransPers projects the scratch vector into
 *           the primitive halfwords at 0x08 through two address-taken locals,
 *           the cell is linked again at 0xC, and the walk advances the column
 *           until sixteen, then the row until sixteen with the row bias grown by
 *           sixteen. The trailing epilogue re-runs the same tpage selection,
 *           arms SetDrawMode with dtd 0 and links the cursor once more. Takes no
 *           arguments and returns nothing; its 0x48-byte frame keeps ra and the
 *           eight saved registers, and the first record-pointer load precedes
 *           the frame creation.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWarpSeededDepth(
    void) {
  u8* prim;
  SVECTOR* vtx;
  s32 graph_value;
  s32 row;
  s32 column;
  s32 tint;
  s32 parity;
  s32 row_bias;
  s32 phase;
  s32 projected;
  s32 depth;

  if (D_1F800044[2] == 0) {
    FIELD_REF(s32, D_1F800044, 0x3c) =
        (s16)sampleMapHeight(FIELD_REF(s32, D_1F800044, 0x34),
                           FIELD_REF(s32, D_1F800044, 0x38));
    D_1F800044[2]++;
  }

  if (abs(renderCellXState - FIELD_REF(s16, D_1F800044, 0x36)) +
          abs(renderCellYState - FIELD_REF(s16, D_1F800044, 0x3a)) >= 0x15) {
    return;
  }

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph_value = 0x2a5;
  } else {
    graph_value = 0xb5;
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, graph_value, 0);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                FIELD_REF(s32, D_1F800044, 0x38), 1, 0xc);

  D_1F800044[9] += 2;

  row = 0;
  vtx = (SVECTOR*)&scratchpadVectors;
  row_bias = 0;
  do {
    column = 0;
    tint = ~(D_1F800044[9] - row_bias) & 0xff;
    parity = row & 1;
    do {
      prim = g_PrimCursor;
      prepareCursorPrimitive(prim);
      SetSemiTrans(prim, 1);
      prim[4] = tint;
      prim[5] = tint;
      prim[6] = tint;

      phase = column << 8;
      vtx->vx = (FIELD_REF(s32, D_1F800044, 0x34) >> 9) - 0x4000 +
                (mathSineFixed(phase + (((D_80143E6C << 4) & 0xff) *
                                        D_801F47F4[parity])) >>
                 6) *
                    3;
      column++;
      vtx->vy = (FIELD_REF(s32, D_1F800044, 0x38) >> 9) - 0x4000 +
                (mathCosineFixed(phase + (((D_80143E6C << 4) & 0xff) *
                                        D_801F47F4[parity])) >>
                 6) *
                    3;
      vtx->vz = -FIELD_REF(s32, D_1F800044, 0x3c) / 2 -
                (((D_1F800044[9] - row_bias) & 0xff) * 2);

      RotTransPers(vtx, (long*)(prim + 8), (long*)&projected,
                   (long*)&depth);

      linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                    FIELD_REF(s32, D_1F800044, 0x38), 1, 0xc);
    } while (column < 0x10);
    row++;
    row_bias += 0x10;
  } while (row < 0x10);

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph_value = 0x2a5;
  } else {
    graph_value = 0xb5;
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, graph_value, 0);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                FIELD_REF(s32, D_1F800044, 0x38), 1, 0xc);
}
