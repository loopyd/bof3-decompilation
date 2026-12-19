#include "bof3/bof3.h"

extern u8 g_ScenarioProgress;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u8 D_80146874;
extern u8 D_80146875;

void startFrontendSession(void);

/* @source 0x801FD948
 * @behavior Entry 14 of this overlay's record callback table at 0x801FE308,
 * whose pointer word sits at 0x801FE340; the overlay dispatcher
 * callSelectedRecordCallback (0x801FD444)
 * selects it with unsigned byte 0x7A of a record, handing that record in $a0
 * and the address of D_80144E90 in $a1, so the overlay reaches this handler
 * only indirectly and it reads neither argument. It runs the shared front-end
 * startup helper startFrontendSession (0x8015C088), requests secondary sub-state 0x28
 * in the shared sub-state byte D_80146875, clears the shared progress byte
 * g_ScenarioProgress (0x80146864) and the shared state bytes 0x80146865,
 * 0x80146866 and 0x80146867, then requests primary scene state 9 through
 * D_80146874. Takes no arguments and returns nothing. The 0x18-byte frame only
 * keeps $ra across the call, and every byte store materialises the 0x8014 page
 * in $at on its own, which is how the psyq compiler emits separate shared-byte
 * stores. The constant 0x28 is materialised in $v0 straight after the call and
 * the constant 9 reaches $v0 before the four clearing stores, so the store
 * order D_80146875, g_ScenarioProgress, 0x80146865, 0x80146866, 0x80146867,
 * D_80146874 is the source statement order. Neither a jal nor a j in the image
 * targets the address. SCENA06's stateEnterSubstate1 at 0x801FD014
 * differs only in the two request constants. The next table entry,
 * requestState17Clear at 0x801FD9A0, clears 0x80146865, 0x80146866 and
 * the substate without writing the progress byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearProgressRequestState(void) {
  startFrontendSession();
  D_80146875 = 0x28;
  g_ScenarioProgress = 0;
  scenarioWindowState = 0;
  D_80146866 = 0;
  D_80146867 = 0;
  D_80146874 = 9;
}
