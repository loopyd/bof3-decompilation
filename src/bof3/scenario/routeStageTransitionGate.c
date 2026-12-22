#include "bof3/bof3.h"

extern u16 D_80143F00; /* @source 0x80143F00 @kind data */
extern u8 frontSideRouteState; /* @source 0x80143F03 @kind data */
extern u32 D_8014686C; /* @source 0x8014686C @kind data */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */
extern u8 D_80146874; /* @source 0x80146874 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */

s32 testSharedFlagBit(u32 arg0, s32 arg1);
void startFrontendSession(void);

/* @source 0x801FE024
 * @behavior Stage-transition gate of this overlay: it inspects the shared
 * stage word D_80143F00 and substate byte frontSideRouteState and arms the overlay
 * state tuple on matching packed position words. While the stage word reads
 * 0xAD, substate 1 waits on testSharedFlagBit(D_8014686C, 1) and then arms
 * D_80146874 to 3 and D_80146875 to 0xF when the second argument is greater
 * than 0x470000; substate 2 waits on testSharedFlagBit of the shared bank at
 * exeFlagBank with flag 0x81 and arms D_80146874 to 3 and D_80146875 to 0 when
 * the first argument's high half reads at least 0x2D and the second argument's
 * high half lies in 0x78..0x7F. While the stage word reads 0xAE and substate
 * reads 0, a first argument equal to 0x418000 and a second argument whose high
 * half lies in 0x22..0x24 run startFrontendSession, arm D_80146874 to 4 with
 * D_80146875 cleared and answer 1; every other path answers 0. Both arms call
 * startFrontendSession before storing the state bytes, both arguments are saved in
 * $s1/$s0 across the calls and the 0x20-byte frame keeps $ra, $s0 and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 routeStageTransitionGate(s32 arg0, s32 arg1) {
  if (D_80143F00 == 0xAD) {
    if (frontSideRouteState == 1) {
      if (testSharedFlagBit(D_8014686C, 1) == 0 && arg1 > 0x470000) {
        startFrontendSession();
        D_80146874 = 3;
        D_80146875 = 0xF;
      }
    }
    if (frontSideRouteState == 2) {
      if (testSharedFlagBit((u32)&exeFlagBank, 0x81) == 0 &&
          (arg0 >> 16) >= 0x2D && (u32)((arg1 >> 16) - 0x78) < 8u) {
        startFrontendSession();
        D_80146874 = 3;
        D_80146875 = 0;
      }
    }
  }
  if (D_80143F00 == 0xAE) {
    if (frontSideRouteState == 0 && arg0 == 0x418000 &&
        (u32)((arg1 >> 16) - 0x22) < 3u) {
      startFrontendSession();
      D_80146874 = 4;
      D_80146875 = 0;
      return 1;
    }
  }
  return 0;
}
