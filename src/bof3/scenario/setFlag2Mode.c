#include "bof3/bof3.h"

/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind data */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x80146867 @kind data */
extern u8 D_80146867;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801FCAA0
 * @behavior Shared-state reset callback of this overlay's record-callback run:
 * it first tests bit 2 of the shared flag word D_8014686C through the bit-test
 * helper testSharedFlagBit, and only while that test answers zero it clears the
 * same bit through setSharedFlagBit(D_8014686C, 2), runs the shared front-end
 * startup helper startFrontendSession, clears the shared progress byte
 * g_ScenarioProgress and the shared main-RAM state bytes scenarioWindowState,
 * D_80146866, D_80146867 and D_80146875, and finally requests primary scene
 * state 0x15 in D_80146874. When the flag test answers non-zero the whole body
 * is skipped and it returns immediately. It takes no arguments and returns
 * nothing; the 0x18-byte frame only keeps $ra across the three calls, the 0x15
 * immediate is materialised once in $v0 after the last call and feeds the final
 * `sb`, and the store order g_ScenarioProgress, 0x80146865, 0x80146866,
 * 0x80146867, D_80146875, D_80146874 is the source statement order. Its 124
 * bytes take the helper-and-clear store sequence of the exact sibling
 * stateFlagClearProgress (0x801FCB1C), which runs the same two helpers and the
 * same six stores with its own bit index and stored primary state, wrapped in
 * this span's own flag test. The name is this target's existing map row for the
 * address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setFlag2Mode(void) {
  if (testSharedFlagBit(D_8014686C, 2) == 0) {
    setSharedFlagBit(D_8014686C, 2);
    startFrontendSession();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0x15;
  }
}
