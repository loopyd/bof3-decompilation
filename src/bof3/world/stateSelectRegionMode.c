#include "bof3/bof3.h"

/* Shared main-RAM bytes this body reads and writes. None of them is named by
 * the composed shared map, so each binding keeps the raw address placeholder
 * and carries its own origin tag. */
extern u8 frontSideRouteState;  /* @source 0x80143F03 @kind data */
extern u8 uiMode;  /* @source 0x801448EB @kind data */
extern u8 fairyProgress;  /* @source 0x801448EC @kind data */
extern u8 D_80146874;  /* @source 0x80146874 @kind data */
extern u8 D_80146875;  /* @source 0x80146875 @kind data */

u32 querySharedSelector(u32 arg0); /* @source 0x80166140 */
void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F41F4
 * @behavior Overlay region gate over one coordinate pair. It reads the shared
 *   mode byte 0x80143F03 and returns 0 unless that byte reads 4. With the mode
 *   byte at 4 it tests the pair (arg0, arg1) against four fixed regions: the
 *   pair matches when arg1 equals 0x708000 or 0x738000 while the signed high
 *   half of arg0 lies in 3 to 5, or when arg0 equals 0x28000 or 0x58000 while
 *   the signed high half of arg1 lies in 0x71 to 0x73, or when arg0 equals
 *   0xD8000 while that high half lies in 0x71 or 0x72. For the first three
 *   regions it calls the shared flag tester querySharedSelector with 0xD: when that
 *   tester reports nonzero it refreshes the front end through startFrontendSession,
 *   stores 0x33 in the shared state byte 0x801448EB and 0 in the shared
 *   progress byte 0x801448EC, and returns 1. For the 0xD8000 region it returns
 *   0 when the tester reports nonzero. Both of the remaining paths, and the
 *   three-region path where the tester reports zero, refresh the front end
 *   through startFrontendSession, store 5 in the shared byte 0x80146874 and 0x14 in
 *   the shared byte 0x80146875, and return 1. A pair outside every region
 *   returns 0 without calling anything else. No jal immediate and no payload
 *   word names 0x801F41F4, so the overlay loader reaches it and both argument
 *   roles stay structural; the 0x18-byte frame holds only the outgoing
 *   argument words and $ra.
 *
 * Name evidence: the two outcomes this body arms are both mode selections of
 *   the shared front end: 0x801448EC is the progress byte the reviewed
 *   stepSharedStartSelector of this target reads as the front-end mode, and
 *   0x801448EB is the state entry the reviewed advanceFrontendMode drives, so
 *   the 0x33 / 0 branch selects the mode-0x33 state and returns 1. The other
 *   branch stores 5 and 0x14 in the shared 0x80146874 / 0x80146875 pair that
 *   the reviewed boss mode-tuple helpers write, so it selects that mode
 *   tuple. Both branches are gated by the same tester querySharedSelector(0xD) and
 *   selected by the coordinate pair, so the name states the state handler
 *   role that selects a mode from a region test. The immediates 0x708000,
 *   0x738000, 0x28000, 0x58000, 0xD8000 and the 3 / 0x71 bounds have no
 *   reviewed game meaning, so the prose keeps the numbers.
 *
 * Shape evidence: a payload scan over all 398 extracted binaries under
 *   out/binaries found this 296-byte body once, at file offset 0x15F4 of this
 *   target, so no byte-identical sibling exists and the clone lever is
 *   declined. A second pass that compares the opcode and register fields of
 *   every instruction against every payload found no other member within four
 *   words, so no sibling supplied a statement order and the body was written
 *   directly from the original bytes of this span. The review of 0x80143F03
 *   at 4 and the shared flag tester querySharedSelector (0x80166140) take the same
 *   argument shape the reviewed callers of that tester use.
 *
 *   Probes kept the losing spellings: opening with an early
 *   `if (frontSideRouteState != 4) return 0;` and testing the tester with `!= 0` on
 *   both arms measured 68/74 instructions with the first difference at offset
 *   0x10, the return-0 branch target: the compiler laid the shared tail block
 *   out last and emitted an extra jump for the 0xD8000 arm. Wrapping the body
 *   in `if (frontSideRouteState == 4)` and leaving `return 0;` as the final statement
 *   measured 74/74 exact, and so did the same shape with that trailing return
 *   in an `else` arm; folding the 0xD8000 arm into a chained
 *   `else if (querySharedSelector(0xD) != 0) return 0;` measured 68/74 with the same
 *   first difference.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stateSelectRegionMode(
    s32 arg0, s32 arg1) {
  if (frontSideRouteState == 4) {
    if (((arg1 == 0x708000 || arg1 == 0x738000) &&
         ((u32)(arg0 >> 16) - 3u) < 3u) ||
        (arg0 == 0x28000 && ((u32)(arg1 >> 16) - 0x71u) < 3u) ||
        (arg0 == 0x58000 && ((u32)(arg1 >> 16) - 0x71u) < 3u)) {
      if (querySharedSelector(0xD) != 0) {
        startFrontendSession();
        uiMode = 0x33;
        fairyProgress = 0;
        return 1;
      }
    } else if (arg0 == 0xD8000 && ((u32)(arg1 >> 16) - 0x71u) < 2u) {
      if (querySharedSelector(0xD) != 0) {
        return 0;
      }
    } else {
      return 0;
    }
    startFrontendSession();
    D_80146874 = 5;
    D_80146875 = 0x14;
    return 1;
  }
  return 0;
}
