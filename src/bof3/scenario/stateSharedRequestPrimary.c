#include "bof3/bof3.h"

extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146874;
extern u8 D_80146875;

void startFrontendSession(void);

/* @source 0x801FD0CC
 * @behavior Runs startFrontendSession, sets the shared substate byte D_80146875
 * to 7, clears the shared bytes at 0x80146865 and 0x80146866, and requests
 * primary scene state 0x0B through D_80146874. The roles of the cleared
 * bytes remain unknown. Takes no arguments and exposes no return value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSharedRequestPrimary(void) {
  startFrontendSession();
  D_80146875 = 7;
  scenarioWindowState = 0;
  D_80146866 = 0;
  D_80146874 = 0xB;
}
