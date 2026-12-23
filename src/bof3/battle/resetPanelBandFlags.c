#include "bof3/battle/battle15_internal.h"

/* @behavior Initializes a battle panel state from the active work record.
 * @source 0x8009B160
 * @status partial
 * @match 83.72
 * @residual same-CFG allocator/scheduling residual from +0x0000 (live
 *   byte-match DIFFER): the instruction sequence matches but the two short
 *   constants swap registers -- original holds 1 in $a0 and 3 in $v1, this
 *   shape holds 1 in $v1 and 3 in $a0. Rejected variants: literal 1/3 without
 *   a constant local and a named three = 3 local both measure 34/43 (worse
 *   than 36/43). The 52-profile canonical flag catalog returns no exact match
 *   (best 83.72).
 */
void resetPanelBandFlags(void) {
  u8 *work;
  u8 value;
  u8 *work_cell;
  int trailing_value;
  u8 one;

  one = 1;
  panelBandSpanState = 8;
  work_cell = battleMessageSlotState;
  work = work_cell;
  panelBandEnableState = one;
  panelBandStepState = 3;
  panelPresetStepState = 3;
  panelPresetOffsetState = 0;
  panelPresetMaskState = 0xff;
  value = work[5];
  panelBandPointerState = (u32)panelBandState;
  panelStartXState = -0xaa;
  panelStartYState = 0x3f;
  panelBandIndexState = one;
  selectionStreamState = 4;
  panelConfigValueState = value;
  trailing_value = work[5];
  panelBandIndexState = 3;
  one = trailing_value;
  shopWorkBlockState = one;
}
