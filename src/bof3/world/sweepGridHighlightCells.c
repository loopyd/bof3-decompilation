#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801D6684
 * @behavior AREA030 grid handler, index 1 of the work-byte-3 dispatch table 0x801E2048:
 * work byte 0xA of the record published at the scratchpad cursor 0x1F800044 is
 * a countdown and work byte 9 a phase counter whose twelfth part is the grid
 * column and whose remainder of 12 gates a ten-frame highlight. While the
 * countdown runs it queues the icon strip at (0xD4, 0x8A) with the work byte
 * 0xB row plus one as the second sprite index; while the countdown is zero it
 * advances the phase by one and, once the cell of the four-by-eight row table
 * 0x801E2050 at that row and column is the 0xFF end marker, arms the countdown
 * with 0x32. With the countdown still zero and that cell holding 1 it runs the
 * shared advanceFrontWorkSequence helper on the highlight frames. It then draws every
 * cell of the table: the highlighted cell through the shaded text request
 * drawEncodedTextAt three pixels above its row at the shade equal to the cell
 * value, and every other cell through the text drawer drawStyledTextRun at the
 * shade three times the cell value inside the selected row or 7 minus the cell
 * value elsewhere, each as the one-character run of the two-entry run table
 * 0x801E2070 indexed by that value. Columns step 0x0C0000 and rows 0x0D0000 of
 * the fixed origin 0x840000 at 0x9E, the highlighted row at 0x9B. After the
 * shared queueUnprojectedActiveWork update it decrements the countdown and,
 * when that expires, clears the phase and advances the work byte 0xB row,
 * wrapping to zero at four.
 * @status exact
 * @match 100.00
 * @residual none
 */
void sweepGridHighlightCells(void) {
  u8* work;
  u8* state;
  u8* queuedState;
  u8* rowWork;
  u8 (*runs)[2];
  u8* rowStart;
  u8* cell;
  u8 value;
  u8 col;
  s32 row;
  s32 column;
  s32 xpos;
  s32 ypos;
  s32 highlightYpos;

  work = scratchpadWorkPointer;
  if (work[0xA] != 0) {
    value = work[0xB];
    value++;
    queueIconStrip(0xD4, 0x8A, 0, value);
    queuedState = scratchpadWorkPointer;
    col = (u8)(queuedState[9] / 12);
  } else {
    work[9] = work[9] + 1;
    state = scratchpadWorkPointer;
    col = (u8)(state[9] / 12);
    if (D_801E2050[state[0xB]][col] != 0xFF) {
      goto phase_ready;
    }
    state[0xA] = 0x32;
  }

  state = scratchpadWorkPointer;
phase_ready:
  if (state[0xA] == 0) {
    if (D_801E2050[state[0xB]][col] == 1) {
      if ((u8)(state[9] % 12) < 10) {
        advanceFrontWorkSequence();
      }
    }
  }

  for (row = 0, runs = D_801E2070, ypos = 0x9E0000, highlightYpos = 0x9B0000,
       rowStart = D_801E2050[0]; row < 4; row++) {
    column = 0;
    xpos = 0x840000;
    cell = rowStart;
    for (; column < 8; column++) {
      value = *cell;
      if (value == 0xFF) {
        break;
      }
      work = scratchpadWorkPointer;
      if (row == work[0xB]) {
        if (((u8)(work[9] % 12) < 10) && (column == col)) {
          drawEncodedTextAt(xpos >> 16, highlightYpos >> 16, value, 1,
                        (u32)(u8*)((value * 2) + (u32)runs));
        } else {
          drawStyledTextRun(xpos >> 16, ypos >> 16, (u8)(*cell * 3), 1,
                        (u8*)((*cell * 2) + (u32)runs));
        }
      } else {
        drawStyledTextRun(xpos >> 16, ypos >> 16, (u8)(7 - value), 1,
                      (u8*)((value * 2) + (u32)runs));
      }
      xpos = xpos + 0xC0000;
      cell = cell + 1;
    }
    ypos = ypos + 0xD0000;
    highlightYpos = highlightYpos + 0xD0000;
    rowStart = rowStart + 8;
  }

  queueUnprojectedActiveWork();
  work = scratchpadWorkPointer;
  if (work[0xA] != 0) {
    work[0xA] = work[0xA] - 1;
    work = scratchpadWorkPointer;
    if (work[0xA] == 0) {
      work[9] = 0;
      rowWork = scratchpadWorkPointer;
      rowWork[0xB] = rowWork[0xB] + 1;
      work = scratchpadWorkPointer;
      if (work[0xB] >= 4) {
        work[0xB] = 0;
      }
    }
  }
}
