#include "bof3/bof3.h"

extern u8 recordGameModeTable;
extern u8 scenarioWindowState;

/* @source 0x801F2DBC
 * @behavior Overlay copier: publishes the leading mode byte of the current
 * game-mode record at 0x80145E98 into the area status byte at 0x80146865.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCopyMode(void) {
  scenarioWindowState = recordGameModeTable;
}
