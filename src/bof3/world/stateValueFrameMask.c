#include "bof3/world/area03004_internal.h"

/**
 * @source 0x801DB0AC
 * @behavior Clears or invalidates the active slot state according to a frame-mask bit.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateValueFrameMask(void) {
  if ((D_80143E6C & (3 >> ((u8*)setupFrontScriptHooks)[3])) == 0) {
    workSlotValueTable[activeRecordIndexState].value = -1;
  } else {
    workSlotValueTable[activeRecordIndexState].value = 0;
  }
}
