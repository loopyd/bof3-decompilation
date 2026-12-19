#include "bof3/world/area01613_internal.h"

extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F2EEC
 * @behavior Projects the shared scroll offsets at 0x80145E9C and 0x80145EA0,
 * scaled by the shared byte at 0x80145E99, onto the scratch words at offsets
 * `0x0C` and `0x10`, then selects the scratch byte at offset `0x0B` from the
 * probe helper's code (`0xA1`, `0xA0`, `0xAE`, otherwise `4` when the shared
 * flag word at 0x8014625A has bit `0x1000` set, otherwise `0`), and finally
 * dispatches the scratch mode byte at offset `0x01` through the local handler
 * table at 0x801F5100.
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS renderProjectScrollScratch(void) {
  World00Area016Scratch* scratch;
  World00Area016Scratch* state;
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

  scratchModeHandlerTable[WORLD00_AREA016_SCRATCH_PTR->mode]();
}
