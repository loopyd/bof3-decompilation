#include "bof3/battle/battle15_internal.h"

/* @behavior Initializes a battle panel state from the active work record.
 * @source 0x8009B160
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetPanelBandFlags(void) {
  u8 *work;
  u8 configValue;
  u8 *messageSlot;
  int trailingValue;
  int panelValue;
  u8 step;

  panelValue = 1;
  messageSlot = battleMessageSlotState;
  work = messageSlot;
  panelBandEnableState = panelValue;
  panelBandSpanState = 8;
  step = 3;
  panelBandStepState = step;
  panelPresetStepState = step;
  panelPresetOffsetState = 0;
  panelPresetMaskState = 0xff;
  configValue = work[5];
  panelBandPointerState = (u32)panelBandState;
  panelStartXState = -0xaa;
  panelStartYState = 0x3f;
  panelBandIndexState = panelValue;
  selectionStreamState = 4;
  panelConfigValueState = configValue;
  trailingValue = work[5];
  panelBandIndexState = step;
  step = trailingValue;
  panelValue = step;
  shopWorkBlockState = panelValue;
}
