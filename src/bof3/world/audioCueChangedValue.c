#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801DDD4C
 * @behavior When selected value byte selectedValueState differs from saved previous
 * selection byte savedSelectionValueState, calls queueFrontendCue with cue 0x203 for
 * value 0, 0x202 for value 1 or 0x205 for value 2. Other values stay
 * silent. Does not write the saved selection byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void audioCueChangedValue(void) {
  u8 selectedValue;

  selectedValue = selectedValueState;
  if (selectedValue != savedSelectionValueState) {
    switch (selectedValue) {
    case 0:
      queueFrontendCue(0x203);
      break;
    case 1:
      queueFrontendCue(0x202);
      break;
    case 2:
      queueFrontendCue(0x205);
      break;
    }
  }
}
