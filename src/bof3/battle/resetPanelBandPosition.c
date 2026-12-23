#include "bof3/battle/battle15_internal.h"

/* @source 0x8009B03C
 * @behavior Writes fixed byte and halfword fields around 0x80148570 and stores
 * 0x800B6F50 at 0x801485D8. Copies byte +0x05 through the pointer loaded from
 * 0x801EBF08 to 0x801485C4, and rereads that byte for 0x80148656. Saves the
 * halfwords at 0x80148574/0x80148576 into 0x80148598/0x8014859A and sets the
 * halfword at 0x80148574 to 0x140.
 * @status partial
 * @match 73.97
 * @residual 54/73 instructions, 292 bytes matching the original's 292; first
 * mismatch at +0x0000. The original materialises one 0x801485B8 base register
 * across the whole initialisation (`sb a0,0(v1)` and `sb a0,-36(v1)`); this
 * candidate's base does not survive allocation, so both of those stores
 * rematerialise as absolute `lui $at; sb`, and the non-volatile stores are
 * emitted in a different order. Measured shapes: the previous
 * `(u8 *)&panelBandEnableState` base with `base - 0x24` matched 54 of 74 at 296 bytes;
 * the 0x80148570 base with 0x48/0x24 offsets used here matches 54 of 73 at 292
 * bytes; the same base as a plain `u8 *` with explicit volatile casts matches
 * 54 of 73 at 292 bytes. Nine earlier shapes with different store orders,
 * constant/value locals and pointer locals all measured 54 of 74 at 296
 * bytes, so the residual is allocator/scheduling of a 26-store sequence, not
 * source shape.
 */
void resetPanelBandPosition(void) {
  u8 *work;
  volatile u8 *base;

  base = BATTLE_UNK_80148570_BASE;
  base[0x48] = 1;
  work = battleMessageSlotState;
  panelBandStepState = 3;
  panelPresetStepState = 2;
  panelBandSpanState = 8;
  panelPresetOffsetState = 0;
  panelPresetMaskState = 0xFF;
  panelBandPointerState = (u32)panelBandState;
  panelStartXState = -0xAA;
  panelBandIndexState = 1;
  panelStartYState = 0x3F;
  panelConfigValueState = work[5];
  base[0x24] = 1;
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
