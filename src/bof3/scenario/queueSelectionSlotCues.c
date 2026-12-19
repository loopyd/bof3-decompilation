#include "bof3/bof3.h"

/* @source 0x80146875 @kind unknown */
extern u8 D_80146875;
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x80144F5A @kind unknown */
extern u8 D_80144F5A[];

void startFrontendAction(s32 arg0);

/* @source 0x801FBC88
 * @behavior Overlay subsegment reached by the single in-image jal of
 *           runPrimaryState14Phases at 0x801FB9E0; it takes no arguments and
 *           returns nothing. It walks the three-byte shared selection array
 *           D_80144F5A three times, queueing front-end action 0x16 for each
 *           slot holding 2, action 0x15 for each slot holding 1 and action
 *           0x14 for each slot holding 5 through startFrontendAction, then latches
 *           the shared phase byte D_80143BB0 to 2 and arms secondary state
 *           0x0C in D_80146875. Each walk is a byte counter bounded by three
 *           with an unsigned compare, so the entry byte load and counter are
 *           hoisted; the 0x20-byte frame keeps $ra, $s1 and $s0 across the
 *           three calls, with the compared slot value held in $s1 and the
 *           counter in $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueSelectionSlotCues(void) {
  u8 i;

  for (i = 0; i < 3u; i++) {
    if (D_80144F5A[i] == 2u) {
      startFrontendAction(0x16);
    }
  }
  for (i = 0; i < 3u; i++) {
    if (D_80144F5A[i] == 1u) {
      startFrontendAction(0x15);
    }
  }
  for (i = 0; i < 3u; i++) {
    if (D_80144F5A[i] == 5u) {
      startFrontendAction(0x14);
    }
  }
  D_80143BB0 = 2u;
  D_80146875 = 0xCu;
}
