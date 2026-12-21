#include "bof3/bof3.h"

extern u8 D_80144EB8[];
extern u8 scenarioWindowState; /* @source 0x80146865 */
extern u8 D_80146866;
extern u8 D_80146867;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 g_ScenarioProgress;

void startFrontendSession(void); /* @source 0x8015C088 */
s32 testSharedFlagBit(void* arg0, s32 arg1); /* @source 0x8015B5D4 */

/* @source 0x801FD5A0
 * @behavior Front-end flag-35 selector: it runs startFrontendSession and clears
 * g_ScenarioProgress and the shared bytes scenarioWindowState, D_80146866 and D_80146867.
 * It then asks testSharedFlagBit whether flag 0x23 is set for the shared mode record
 * at 0x80144EB8, storing 0x14 into D_80146875 when it is set and 0x0A otherwise,
 * and stores 7 into D_80146874. It takes no arguments, returns nothing, and its
 * 0x18-byte frame keeps only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectFlag35Mode(void) {
  startFrontendSession();
  g_ScenarioProgress = 0;
  scenarioWindowState = 0;
  D_80146866 = 0;
  D_80146867 = 0;
  if (testSharedFlagBit(D_80144EB8, 0x23) != 0) {
    D_80146875 = 0x14;
  } else {
    D_80146875 = 0xA;
  }
  D_80146874 = 7;
}
