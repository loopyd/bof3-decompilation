#include "bof3/bof3.h"

extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146874;
extern u8 D_80146875;

void startFrontendSession(void);

/* @source 0x801FD9E4
 * @behavior Calls the resident helper at 0x8015C088, sets sub-state byte
 * D_80146875 to 5, clears the shared bytes at 0x80146865 and 0x80146866,
 * then requests primary scenario state 0x11 in D_80146874. Ignores incoming
 * arguments and has no consumed return value. This is entry 16 of the record
 * callback table at 0x801FE308, between 0x801FD9A0 (entry 15) and
 * 0x801FDA2C (entry 17).
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestState17Sub5(void) {
  startFrontendSession();
  D_80146875 = 5;
  scenarioWindowState = 0;
  D_80146866 = 0;
  D_80146874 = 0x11;
}
