#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <inline_c.h>

/* Shared effect gate byte: bit 2 keeps this overlay's tile field active. */
extern u8 D_8014832E; /* @source 0x8014832E @kind data */

/* Shared focus coordinate pair of the main executable. */
extern s16 renderCellXState; /* @source 0x8014930A @kind data */
extern s16 renderCellYState; /* @source 0x8014930E @kind data */

/* Shared frame counter of the main executable, read for the cell colour and
 * phase offsets. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Scratchpad pair holding the fixed centre offsets this field adds to the
 * projected vector. */
extern u16 focusTileOrigin[]; /* @source 0x1F800034 @kind data */

/* Scratchpad vector at 0x1F800014 projected by the inline rtps step. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

/* Scratchpad work-record pointer cell. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared main-executable helpers of the tile field. */
s32 GetGraphType(void);
void prepareCursorPrimitive(TILE_1* arg0); /* @source 0x8017AA30 */
s32 mathSineFixed(s32 arg0);
s32 mathCosineFixed(s32 arg0);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F31B0
 * @behavior Overlay tile-field emitter gated by bit 2 of the shared effect byte
 *           D_8014832E and by the shared focus pair renderCellXState/renderCellYState
 *           lying within 11 of the fixed point (0x2D, 0x23). It arms the
 *           scratchpad fixed pair at 0x1F800034 with (-0x2980, -0x2E80), then
 *           walks eight rows and thirty-two columns. Every fourth row first
 *           selects the draw-mode texture page 0x2A5 for graph types 1 and 2
 *           and 0xB5 otherwise, arms SetDrawMode at the primitive cursor, and
 *           links a kind-1, 0xC-class cell at the work record pair 0x34/0x38.
 *           Every cell takes a TILE_1 at g_PrimCursor, seeds it through
 *           0x8017AA30, marks it semi-transparent, and derives its red/green
 *           and blue bytes from 0x17F minus the column-scaled frame-counter
 *           phase. It then builds the scratch vector at 0x1F800014 from the
 *           fixed pair plus the sine and cosine of the row angle scaled by the
 *           column offset, sets its z from -0x140 minus the sine of five times
 *           the column offset shifted right five, projects it through the
 *           inline rtps step into the packet position pair, and links the cell
 *           again at the work record pair. Takes no arguments and returns
 *           nothing; its 0x40-byte frame saves $ra and all eight saved
 *           registers.
 * @status partial
 * @match 98.83
 * @residual 169/171 instructions and 692->692 bytes. The first difference at
 *           +0x88 is the angle initialisation li s6,-256 scheduled before the
 *           fixed-pair base pointers; the other difference is the inline rtps
 *           step, which the PsyQ inline_c macro assembles as .word 0x7f while
 *           the original encodes 0x4A180001.
 */
void renderFocusTileField(
    void) {
  TILE_1* prim;
  s32 row;
  s32 col;
  s32 angle;
  s32 phase;
  s32 shade;
  s32 tpage;

  if ((D_8014832E & 4) == 0) {
    return;
  }
  if (__builtin_abs(renderCellXState - 0x2D) >= 0xB) {
    return;
  }
  if (__builtin_abs(renderCellYState - 0x23) >= 0xB) {
    return;
  }
  row = 0;
  angle = -0x100;
  *(s16*)&focusTileOrigin[0] = -0x2980;
  *(s16*)&focusTileOrigin[1] = -0x2E80;
  do {
    if ((row & 3) == 0) {
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0x2A5;
      } else {
        tpage = 0xB5;
      }
      SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
      linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                    FIELD_REF(s32, scratchpadWorkPointer, 0x38),
                    (row >> 3) == 0, 0xC);
    }
    col = 0;
    phase = angle;
    do {
      prim = (TILE_1*)g_PrimCursor;
      prepareCursorPrimitive(prim);
      SetSemiTrans(prim, 1);
      shade = (u32)(0x17F - ((col << 3) + (D_80143E6C & 7))) >> 1;
      prim->r0 = shade / 4;
      prim->g0 = shade / 4;
      prim->b0 = shade;
      scratchpadVectors[0].vx =
          focusTileOrigin[0] +
          (((u32)(mathSineFixed(phase) *
                  ((col << 4) + (D_80143E6C & 0xF))) * 5u) >> 16);
      scratchpadVectors[0].vy =
          focusTileOrigin[1] +
          (((u32)(mathCosineFixed(phase) *
                  ((col << 4) + (D_80143E6C & 0xF))) * 5u) >> 16);
      scratchpadVectors[0].vz =
          -0x140 - (mathSineFixed(((col << 4) + (D_80143E6C & 0xF)) * 5) >> 5);
      gte_ldv0(&scratchpadVectors[0]);
      gte_rtps();
      gte_stsxy(&prim->x0);
      linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                    FIELD_REF(s32, scratchpadWorkPointer, 0x38),
                    (row >> 3) == 0, 0xC);
      col++;
    } while (col < 32);
    row++;
    angle += 0x200;
  } while (row < 8);
}
