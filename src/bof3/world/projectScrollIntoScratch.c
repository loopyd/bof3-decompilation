#include "bof3/bof3.h"

/* Live work record published by the scratchpad pointer cell 0x1F800044. Only
 * the bytes this step touches are named; the cell is addressed as a symbol, not
 * as a literal constant, because the original forms the cell address again for
 * every access instead of keeping it in a saved register.
 * @source 0x1F800044 @kind unknown
 */
typedef struct World03Area11513Scratch {
  u8  unk_00;
  u8  state_01;
  u8  unk_02[0x09];
  u8  unk_0b;
  u32 unk_0c;
  u32 unk_10;
} World03Area11513Scratch;

extern volatile World03Area11513Scratch* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared scroll fraction: the 16.16 scale both scroll words below are
 * multiplied by before the product is rounded to a halfword.
 * @source 0x80145E99 @kind unknown
 */
extern u8 workRecordScaleState;

/* First scroll word, scaled by the shared fraction above.
 * @source 0x80145E9C @kind unknown
 */
extern s32 scaledPositionXState;

/* Second scroll word, scaled by the same fraction.
 * @source 0x80145EA0 @kind unknown
 */
extern s32 scaledPositionYState;

/* Scroll base the first scaled word is added to.
 * @source 0x80145EC4 @kind unknown
 */
extern s32 sharedPositionXState;

/* Scroll base the second scaled word is added to.
 * @source 0x80145EC8 @kind unknown
 */
extern s32 sharedPositionYState;

/* Shared flag halfword whose bit 0x1000 selects the fourth state value.
 * @source 0x8014625A @kind unknown
 */
extern u16 D_8014625A;

/* Local handler table indexed by the work-record byte at offset 0x01.
 * @source 0x801F4F48 @kind unknown
 */
extern void (*D_801F4F48[])(void);

/* Resident map probe: takes the projected scroll position and returns the map
 * byte under it, which the original always masks to eight bits.
 * @source 0x80166CB0
 */
extern u8 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F2EF0
 * @behavior Projects the shared scroll offsets at 0x80145E9C and 0x80145EA0,
 *           scaled by the shared byte at 0x80145E99, onto the scratch words at
 *           offsets 0x0C and 0x10 of the work record published at the
 *           scratchpad pointer cell 0x1F800044, then selects the record byte at
 *           offset 0x0B from three successive probe readings of that projected
 *           position (0xA1, 0xA0 and 0xAE), otherwise 4 when bit 0x1000 of the
 *           shared flag halfword 0x8014625A is set, otherwise 0, and finally
 *           dispatches the record byte at offset 0x01 through the local handler
 *           table based at 0x801F4F48. Every record access follows a fresh read
 *           of the pointer cell. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectScrollIntoScratch(
    void) {
  World03Area11513Scratch* scratch;
  World03Area11513Scratch* state;
  s32 scale;
  s16 x;
  s16 y;
  u8 code;

  scale = workRecordScaleState;
  x = (sharedPositionXState + scaledPositionXState * scale) >> 16;
  y = (sharedPositionYState + scaledPositionYState * scale) >> 16;

  scratch = scratchpadWorkPointer;
  scratch->unk_0c = x;
  scratch->unk_10 = y;

  code = (u8)readMapCellCode(x, y);
  if (code == 0xA1) {
    state = scratchpadWorkPointer;
    state->unk_0b = 1;
  } else {
    code = (u8)readMapCellCode(x, y);
    if (code == 0xA0) {
      state = scratchpadWorkPointer;
      state->unk_0b = 2;
    } else {
      code = (u8)readMapCellCode(x, y);
      if (code == 0xAE) {
        state = scratchpadWorkPointer;
        state->unk_0b = 3;
      } else if (D_8014625A & 0x1000) {
        state = scratchpadWorkPointer;
        state->unk_0b = 4;
      } else {
        scratchpadWorkPointer->unk_0b = 0;
      }
    }
  }

  D_801F4F48[scratchpadWorkPointer->state_01]();
}
