#include "bof3/bof3.h"

/* Shaded-rectangle filler of the resident executable. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Text drawer of the resident executable. */
/* @source 0x8014FC90 @kind function */
extern void drawStyledTextRun(s16 arg0, s16 arg1, s32 arg2, u32 arg3,
                          const u8 *arg4);

/* Text submitter of the resident executable. */
/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3,
                          u32 arg4);

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Sprite-record stream drawer of the resident executable. */
/* @source 0x801AF390 @kind function */
extern void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8 *arg2,
                          u8 arg3);

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shared clut byte of the panels the resident executable paints. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Eight pointer cells of the command label run. */
extern u8 *D_801DB038[]; /* @source 0x801DB038 @kind table */

/* Last pointer cell of that run, the one-character marker. */
extern u8 *D_801DB054; /* @source 0x801DB054 @kind table */

/* Sprite-record stream of the command panel background. */
extern u8 D_801DAFA4[]; /* @source 0x801DAFA4 @kind data */

/* Panel icon primitive emitter of this overlay, at 0x801D9AC8. */
extern void emitPanelIconPrim(u16 arg0, u16 arg1, s32 arg2, s32 arg3,
                              u16 arg4, u8 arg5);

/* @source 0x801D97C8
 * @behavior Draws the 0x4D by 0x2F command menu panel at (x, y), ignoring its
 *           first argument: it paints the backing rectangle at (x plus 3, y
 *           plus 3) through drawFramedTexturedPanel with shade zero and clut byte
 *           0x80144952, then submits the five label cells of D_801DB038 at
 *           (x plus 0x2A, y plus 6 plus eight per row) with mask 0x10 through
 *           drawStyledTextRun and draws the three-column marker cell D_801DB054 on
 *           each of those five rows at x plus 0x1A in four-pixel steps with
 *           mask 1. It installs a GetGraphType-selected draw mode whose page is
 *           0x8F when a query answers 1 or 2 and 0x2F otherwise, appends it at
 *           ordering-table slot 1 and emits six 8-byte panel icons through
 *           emitPanelIconPrim: sprites 0x1D, 0x1C, 0x1B and 0x1E at x plus 0xE
 *           on y plus 6, 0xE, 0x16 and 0x1E with the CLUT of (0x30, 0x1E0), and
 *           sprites 4 and 5 at x plus 0xA and x plus 0x12 on y plus 0x26 with
 *           the CLUT of (0, 0x1E0), all with colour 0x7F. Finally it draws the
 *           sprite stream at 0x801DAFA4 through drawSpriteRecordTable at (x, y).
 *           Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCommandMenuPanel(u8 pageIndex, s16 x, s16 y) {
  u16 i;
  u16 j;
  s32 page;

  (void)pageIndex;
  drawFramedTexturedPanel((u16)(x + 3), (u16)(y + 3), 0x4D, 0x2F, 0, clutBank);
  for (i = 0; i < 5; i++) {
    drawStyledTextRun((s16)(x + 0x2A), (s16)(y + i * 8 + 6), 0, 0x10,
                  D_801DB038[i]);
  }
  for (i = 0; i < 5; i++) {
    for (j = 0; j < 3; j++) {
      drawStyledTextRun((s16)(x + j * 4 + 0x1A),
                    (s16)(y + i * 8 + 6), 0, 1, D_801DB054);
    }
  }
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    page = 0x8F;
  } else {
    page = 0x2F;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, page, 0);
  appendRenderPrim(1, 0xC);
  emitPanelIconPrim((u16)(x + 0xE), (u16)(y + 6), 0x1D, 0,
                    (u16)GetClut(0x30, 0x1E0), 0x7F);
  emitPanelIconPrim((u16)(x + 0xE), (u16)(y + 0xE), 0x1C, 0,
                    (u16)GetClut(0x30, 0x1E0), 0x7F);
  emitPanelIconPrim((u16)(x + 0xE), (u16)(y + 0x16), 0x1B, 0,
                    (u16)GetClut(0x30, 0x1E0), 0x7F);
  emitPanelIconPrim((u16)(x + 0xE), (u16)(y + 0x1E), 0x1E, 0,
                    (u16)GetClut(0x30, 0x1E0), 0x7F);
  emitPanelIconPrim((u16)(x + 0xA), (u16)(y + 0x26), 4, 2,
                    (u16)GetClut(0, 0x1E0), 0x7F);
  emitPanelIconPrim((u16)(x + 0x12), (u16)(y + 0x26), 5, 2,
                    (u16)GetClut(0, 0x1E0), 0x7F);
  drawSpriteRecordTable((s16)x, (s16)y, D_801DAFA4, 0);
}
