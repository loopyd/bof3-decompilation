#include "bof3/ui/shop00_internal.h"

/* @source 0x801E0968
 * @behavior decrements phaseTimer; on wrap, initializes panel state and
 *           advances the UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void wrapPanelInitStep(void) {
  volatile u8* p = &phaseTimer;
  u8 val = *p - 1;

  *p = val;
  if (val == 0) {
    commandRowCountState = 7;
    commandRowPitchState = 14;
    shopCommandModeState = 1;
    commandSelectorFlagState = 0xFF;
    commandOriginXState = 200;
    commandRowIndexState = 0;
    commandOriginYState = 63;
    D_80148652++;
  }
}
