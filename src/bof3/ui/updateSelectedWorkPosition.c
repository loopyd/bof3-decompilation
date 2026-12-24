#include "bof3/ui/game00_internal.h"

/* @behavior Copies coordinate pairs into per-record slots and publishes selected slot position delta.
 * @source 0x801BF8E0
 * @status partial
 * @match 71.07
 * @residual Selected-coordinate registers and zero test differ; division lacks the original trap checks.
 */
void updateSelectedWorkPosition(void) {
  s32 i;
  u8 count;
  s32 off8;
  s32 offset;
  u32 selectedX;
  u32 selectedY;
  s32 dx;
  s32 dy;
  s32 sample;
  u32 dist;

  count = D_80146254;
  i = 0;
  if (i < count) {
    s32 limit = count;

    off8 = 0;
    offset = 0;
    do {
      *(u32*)((u8*)&sharedPositionXState + offset) = *(u32*)((u8*)&D_80143F2C + off8);
      *(u32*)((u8*)&sharedPositionYState + offset) = *(u32*)((u8*)&D_80143F2C[1] + off8);
      i++;
      off8 += 8;
      offset += 0x140;
    } while (i < limit);
  }
  for (i = 0; i < D_80146254; i++) {
    offset = i * 0x140;
    if (D_80144F5A[0] == workRecordField79Table[offset]) {
      break;
    }
  }
  if ((D_80146325 & 2) == 0) {
    u32 *renderX = &renderPairXState;
    u32 *renderY = &D_8014930C;

    selectedX = *(u32*)((u8*)&sharedPositionXState + i * 0x140);
    selectedY = *(u32*)((u8*)&sharedPositionYState + i * 0x140);
    dx = *renderX - selectedX;
    dy = *renderY - selectedY;
    viewScaleState = 0x20;
    *renderX = selectedX;
    if (dx < 0) {
      dx = -dx;
    }
    if (dy < 0) {
      dy = -dy;
    }
    *renderY = *(u32*)((u8*)&sharedPositionYState + i * 0x140);
    dist = dx;
    if ((s32)dist < dy) {
      dist = dy;
    }
    sample = (s16)(sampleMapHeight(renderPairXState, D_8014930C) - viewStepState);
    dist >>= 13;
    dist &= 0xff;
    if (dist != 0) {
      viewDeltaState = sample / (s32)dist;
    } else {
      viewDeltaState = 0;
    }
  }
}
