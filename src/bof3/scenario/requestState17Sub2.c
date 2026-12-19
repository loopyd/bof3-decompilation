#include "bof3/bof3.h"

extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146874;
extern u8 D_80146875;

void startFrontendSession(void);

/* @source 0x801FD5C4
 * @behavior Calls the resident helper at 0x8015C088, sets sub-state byte
 * D_80146875 to 2, clears the shared bytes at 0x80146865 and 0x80146866,
 * then requests primary scenario state 0x11 in D_80146874. Ignores incoming
 * arguments and has no consumed return value. Its address is entry 5 of the
 * record callback table at 0x801FE308.
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestState17Sub2(void) {
  startFrontendSession();
  D_80146875 = 2;
  scenarioWindowState = 0;
  D_80146866 = 0;
  D_80146874 = 0x11;
}
