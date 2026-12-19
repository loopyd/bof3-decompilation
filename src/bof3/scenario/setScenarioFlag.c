#include "bof3/bof3.h"

extern u8 scenarioWindowState;

/* @source 0x801FD254
 * @behavior Overlay setter: writes the constant 0x01 to the byte at 0x80146865.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setScenarioFlag(void) {
  scenarioWindowState = 0x01;
}
