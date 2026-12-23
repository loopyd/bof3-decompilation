#include "bof3/battle/battle15_internal.h"

/* @source 0x8009B03C
 * @behavior Writes fixed byte and halfword fields around 0x80148570 and stores
 * 0x800B6F50 at 0x801485D8. Copies byte +0x05 through the pointer loaded from
 * 0x801EBF08 to 0x801485C4, and rereads that byte for 0x80148656. Saves the
 * halfwords at 0x80148574/0x80148576 into 0x80148598/0x8014859A and sets the
 * halfword at 0x80148574 to 0x140.
 * @status partial
 * @match 95.95
 * @residual 71/74 instructions, 296 bytes versus 292. At +0x0C the first
 * enable store precedes the span constant. The second store uses a separate
 * addiu v1,v1,-36 and sb a0,0(v1) instead of sb a0,-36(v1).
 */
void resetPanelBandPosition(void) {
  u8 *work;
  u8 config;
  volatile u8 *base;

  base = &battleSelectionState.unk_16[0x32];
  *base = 1;
  work = battleMessageSlotState;
  panelBandSpanState = 8;
  panelBandStepState = 3;
  panelPresetStepState = 2;
  panelPresetOffsetState = 0;
  panelPresetMaskState = 0xFF;
  config = work[5];
  panelBandPointerState = (u32)panelBandState;
  panelStartXState = -0xAA;
  panelBandIndexState = 1;
  panelStartYState = 0x3F;
  panelConfigValueState = config;
  base -= 0x24;
  *base = 1;
  selectionSubstepState = 1;
  {
    u16 old_x;
    u16 old_y;

    panelResetSpanState = 8;
    panelResetStepState = 4;
    old_x = panelBandX;
    old_y = panelBandY;
    panelResetMaskState = 0;
    panelResetDeltaState = 0;
    panelResetGateState = 0;
    panelResetTargetState = 0;
    panelResetTailState = 0;
    panelResetOriginState = 0;
    battleSelectionState.first = 0;
    panelBandX = 0x140;
    panelSavedXState = old_x;
    panelSavedYState = old_y;
    shopWorkBlockState = work[5];
  }
}
