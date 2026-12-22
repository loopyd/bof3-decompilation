#include "bof3/bof3.h"

/* Shaded-rectangle filler of the resident executable. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Text submitter of the resident executable. */
/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3,
                          u32 arg4);

/* Cursor submitter of the resident executable. */
/* @source 0x801647C4 @kind function */
extern void drawCursorMarker(u16 arg0, u16 arg1,
                          s32 arg2);

/* Shared clut byte of the panels the resident executable paints. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Four five-byte label cells: Next, Back, Quit and End. */
typedef struct {
  u8 name[4][5];
} LabelCells;

extern LabelCells thresholdIconTable; /* @source 0x801D0C3C @kind table */

/* The selected 96-cell byte table base of this overlay. */
extern u8 D_801DAAAC[]; /* @source 0x801DAAAC @kind data */

/* @source 0x801D94D0
 * @behavior Draws the 0x110 by 0x7B card grid panel at (x, y) with shade zero
 *           and the shared clut byte 0x80144952. It copies the four five-byte
 *           button labels at 0x801D0C3C, then walks the eight rows and twelve
 *           columns of the 96-byte table selected by the record byte from
 *           0x801DAAAC starting at x plus 4 and y plus 6 with row stride 14.
 *           Every ordinary cell submits its one-byte text cell through
 *           drawEncodedTextAt with mask 1, the eleventh column is skipped past the
 *           third row, and column ten past the third row instead switches on
 *           the cell byte to draw the Next, Back, Quit or End labels with
 *           masks 4, 4, 2 and 2. After columns four and nine the cursor advances
 *           0x1C instead of 0x14. A final marker is placed through
 *           drawCursorMarker at x plus 6 plus twenty per column, plus eight past
 *           column five and plus another eight past column ten, minus twenty on
 *           column eleven past row two, on y plus 8 plus fourteen per row.
 *           Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCardGridPanel(u8 record, s16 x, s16 y, u8 cursor_col,
                         u8 cursor_row) {
  LabelCells labels;
  u8 *cell;
  u16 row;
  u16 col;
  s16 px;
  s16 py;

  labels = thresholdIconTable;
  drawFramedTexturedPanel((u16)x, (u16)y, 0x110, 0x7B, 0, clutBank);
  cell = D_801DAAAC + record * 96;
  py = y + 6;
  for (row = 0; row < 8; row++) {
    px = x + 4;
    for (col = 0; col < 12; col++) {
      if (col == 10 && row >= 3) {
        switch (*cell) {
        case 1:
          drawEncodedTextAt((s16)px, (s16)py, 4, 5, (u32)labels.name[0]);
          break;
        case 2:
          drawEncodedTextAt((s16)px, (s16)py, 4, 5, (u32)labels.name[1]);
          break;
        case 3:
          drawEncodedTextAt((s16)px, (s16)py, 2, 5, (u32)labels.name[2]);
          break;
        case 4:
          drawEncodedTextAt((s16)px, (s16)py, 2, 5, (u32)labels.name[3]);
          break;
        }
      } else if (col != 11 || row < 3) {
        drawEncodedTextAt((s16)px, (s16)py, 0, 1, (u32)cell);
      }
      if (col == 4 || col == 9) {
        px += 0x1C;
      } else {
        px += 0x14;
      }
      cell++;
    }
    py += 14;
  }
  px = x + 6;
  py = y + 8;
  px += cursor_col * 20;
  py += cursor_row * 14;
  if (cursor_col >= 5) {
    px += 8;
  }
  if (cursor_col >= 10) {
    px += 8;
  }
  if (cursor_col == 11 && cursor_row >= 3) {
    px -= 20;
  }
  drawCursorMarker((u16)px, (u16)py, 0);
}
