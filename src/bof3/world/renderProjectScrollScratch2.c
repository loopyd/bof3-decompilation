#include "bof3/bof3.h"

typedef void (*RenderProjectScrollScratchHandler)(void);

typedef struct RenderProjectScrollScratchState {
  u8  unk_00;
  u8  mode;
  u8  state_02;
  u8  state_03;
  u8  unk_04[0x07];
  u8  unk_0b;
  u32 unk_0c;
  u32 unk_10;
} RenderProjectScrollScratchState;

/* @source 0x1F800044 @kind unknown */
extern volatile RenderProjectScrollScratchState* D_1F800044;
/* @source 0x80145E99 @kind unknown */
extern u8 workRecordScaleState;
/* @source 0x80145E9C @kind unknown */
extern s32 scaledPositionXState;
/* @source 0x80145EA0 @kind unknown */
extern s32 scaledPositionYState;
/* @source 0x80145EC4 @kind unknown */
extern s32 sharedPositionXState;
/* @source 0x80145EC8 @kind unknown */
extern s32 sharedPositionYState;
/* @source 0x8014625A @kind unknown */
extern u16 D_8014625A;
/* @source 0x801F4F64 @kind unknown */
extern RenderProjectScrollScratchHandler D_801F4F64[];

extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F2E20
 * @behavior Projects the shared scroll offsets at 0x80145E9C and 0x80145EA0,
 *           scaled by the shared byte at 0x80145E99, onto the scratch words at
 *           offsets 0x0C and 0x10, then selects the scratch byte at offset 0x0B
 *           from the probe helper's code (0xA1, 0xA0, 0xAE, otherwise 4 when
 *           the shared flag word at 0x8014625A has bit 0x1000 set, otherwise
 *           0), and finally dispatches the scratch mode byte at offset 0x01
 *           through the local handler table at 0x801F4F64.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderProjectScrollScratch(void) {
  RenderProjectScrollScratchState* scratch;
  RenderProjectScrollScratchState* state;
  s32 scale;
  s16 x;
  s16 y;
  u8 code;

  scale = workRecordScaleState;
  x = (sharedPositionXState + scaledPositionXState * scale) >> 16;
  y = (sharedPositionYState + scaledPositionYState * scale) >> 16;

  scratch = D_1F800044;
  scratch->unk_0c = x;
  scratch->unk_10 = y;

  code = (u8)readMapCellCode(x, y);
  if (code == 0xA1) {
    state = D_1F800044;
    state->unk_0b = 1;
  } else {
    code = (u8)readMapCellCode(x, y);
    if (code == 0xA0) {
      state = D_1F800044;
      state->unk_0b = 2;
    } else {
      code = (u8)readMapCellCode(x, y);
      if (code == 0xAE) {
        state = D_1F800044;
        state->unk_0b = 3;
      } else if (D_8014625A & 0x1000) {
        state = D_1F800044;
        state->unk_0b = 4;
      } else {
        D_1F800044->unk_0b = 0;
      }
    }
  }

  D_801F4F64[D_1F800044->mode]();
}
