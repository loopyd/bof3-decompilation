#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared frame counter of the main executable, read for the cell shade and
 * phase offsets. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Scratchpad pair holding the fixed centre offsets this field adds to the
 * projected vector. */
extern u16 focusTileOrigin[]; /* @source 0x1F800034 @kind data */

/* Scratchpad vector at 0x1F800014 projected with RotTransPers. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

/* Scratchpad work-record pointer cell. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared main-executable helpers of the tile field. */
extern s32 GetGraphType(void);
extern void prepareCursorPrimitive(TILE_1* arg0); /* @source 0x8017AA30 @kind function */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 @kind function */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 @kind function */

/* @source 0x801F3474
 * @behavior Emits a thirty-two-column by eight-phase field of 0xC-byte TILE_1
 *           primitives. It first stores the fixed scratchpad origin pair
 *           (-0x3100, -0x3A00) at 0x1F800034 and 0x1F800036, picks the
 *           draw-mode texture page 0x2A5 when GetGraphType returns 1 or 2 and
 *           0xB5 otherwise, arms SetDrawMode on g_PrimCursor with dtd 1, and
 *           links one kind-1 cell at the work record pair 0x34/0x38. Every
 *           column then walks eight phases starting at 0x100 in steps of
 *           0x200: each cell takes a TILE_1 at g_PrimCursor, prepares it
 *           through 0x8017AA30, marks it semi-transparent, sets red and green
 *           to one quarter and blue to the full value of 0x17F minus the
 *           column-scaled frame-counter phase shifted right once, fills the
 *           scratchpad vector at 0x1F800014 from the fixed origin plus scaled
 *           sine and cosine samples and a depth of -0x340 minus a sine sample
 *           shifted right five, projects that vector through RotTransPers into
 *           the packet position pair at offset 8, and links the cell again at
 *           the work record pair. After the loops it repeats the graph-type
 *           draw-mode selection with dtd 0 and links one final cell. Takes no
 *           arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRadialTileField(void) {
  TILE_1* prim;
  s32 row;
  s32 col;
  s32 phase;
  s32 shade;
  s32 tpage;
  s32 shadeStep;
  s32 radialStep;
  s32 depth;
  s32 flag;

  *(s16*)&focusTileOrigin[0] = -0x3100;
  *(s16*)&focusTileOrigin[1] = -0x3A00;
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x2A5;
  } else {
    tpage = 0xB5;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                FIELD_REF(s32, scratchpadWorkPointer, 0x38), 1, 0xC);
  col = 0;
  do {
    row = 0;
    shadeStep = col << 3;
    radialStep = col << 4;
    phase = 0x100;
    do {
      prim = (TILE_1*)g_PrimCursor;
      prepareCursorPrimitive(prim);
      SetSemiTrans(prim, 1);
      shade = (u32)(0x17F - (shadeStep + (D_80143E6C & 7))) >> 1;
      prim->r0 = shade / 4;
      prim->g0 = shade / 4;
      prim->b0 = shade;
      scratchpadVectors[0].vx =
          focusTileOrigin[0] +
          (((u32)(mathSineFixed(phase) *
                  (radialStep + (D_80143E6C & 0xF))) * 5u) >> 16);
      scratchpadVectors[0].vy =
          focusTileOrigin[1] +
          (((u32)(mathCosineFixed(phase) *
                  (radialStep + (D_80143E6C & 0xF))) * 5u) >> 16);
      scratchpadVectors[0].vz =
          -0x340 -
          (mathSineFixed((radialStep + (D_80143E6C & 0xF)) * 5) >> 5);
      RotTransPers(&scratchpadVectors[0], (long*)((u8*)prim + 8),
                   (long*)&depth, (long*)&flag);
      linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                    FIELD_REF(s32, scratchpadWorkPointer, 0x38), 1, 0xC);
      phase += 0x200;
      row++;
    } while (row < 8);
    col++;
  } while (col < 32);
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x2A5;
  } else {
    tpage = 0xB5;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                FIELD_REF(s32, scratchpadWorkPointer, 0x38), 1, 0xC);
}
