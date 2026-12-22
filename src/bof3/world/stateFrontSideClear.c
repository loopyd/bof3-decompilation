#include "bof3/bof3.h"

/* Shared main-executable cells of the front-end state block. All of them lie
 * outside this overlay's payload; this target's generated undefined-syms map
 * binds them, so no target-map row is needed. */
/* @source 0x80143F03 @kind data */
extern u8 frontSideRouteState;
/* @source 0x80144F28 @kind data */
extern u8 exeFlagBank[]; /* @source 0x80144F28 */
/* @source 0x801448EB @kind data */
extern u8 uiMode; /* @source 0x801448EB */
/* @source 0x801448EC @kind data */
extern u8 fairyProgress; /* @source 0x801448EC */

/* Shared flag tester and UI refresh of the main executable. */
/* @source 0x8015B5D4 @kind function */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
/* @source 0x8015C088 @kind function */
extern void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F3A28
 * @behavior Requires the shared front-side byte frontSideRouteState to read 1 and flag
 *           0x74 of the main-RAM flag bank exeFlagBank to be clear, which it
 *           reads through the shared flag tester testSharedFlagBit. Only on that
 *           path it runs the shared UI refresh startFrontendSession once, writes 0x2F
 *           to the shared state-entry byte uiMode and clears the shared
 *           progress byte fairyProgress, then returns 1; a front-side byte other
 *           than 1 or a set flag returns 0 and touches nothing else. Takes no
 *           arguments; the 0x18-byte frame keeps only the return address and
 *           both reject paths return through the single shared epilogue.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stateFrontSideClear(
    void) {
  if (frontSideRouteState != 1) {
    return 0;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, 0x74) != 0) {
    return 0;
  }
  startFrontendSession();
  uiMode = 0x2F;
  fairyProgress = 0;
  return 1;
}
