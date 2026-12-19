#include "bof3/bof3.h"

extern u16 D_80143F00; /* @source 0x80143F00 @kind data */
extern u32 D_8014686C; /* @source 0x8014686C @kind data */
extern u8 D_80146874; /* @source 0x80146874 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */

s32 testSharedFlagBit(u32 arg0, s32 arg1);
void startFrontendSession(void);

/* @source 0x801FE18C
 * @behavior Stage-transition wait chain of this overlay: while the shared
 * stage word D_80143F00 reads 0xAE it walks three ordered wait arms and a
 * five-wait tail, arming the overlay state tuple on matching packed position
 * words and answering 0 in every case. The first wait, testSharedFlagBit of the
 * shared bank D_8014686C with id 2, arms D_80146874 to 3 and D_80146875 to
 * 0x14 when the first argument exceeds 0x43FFFF and the second argument's high
 * half lies in 3..4; the second wait with id 4 arms 3 and 0x1E when the first
 * argument does not exceed 0x530000 and the second argument's high half lies in
 * 0x2E..0x30; the third wait with id 5 arms 3 and 0x28 when the second
 * argument does not exceed 0x3A0000 and the first argument's high half lies in
 * 0x23..0x26. When all three waits report busy, a first argument equal to
 * 0x310000 and a second argument whose high half lies in 0x27..0x28 enter the
 * five-wait tail on ids 0xC, 0xE, 0xD, 0xF and 0x10: if any wait reports ready
 * the body runs startFrontendSession and arms D_80146874 to 5 with D_80146875
 * cleared, otherwise it runs the same helper and arms D_80146874 and
 * D_80146875 both to 5. Every arm runs startFrontendSession before the stores; both
 * arguments stay in $s0/$s1 across the calls and the 0x20-byte frame keeps $ra,
 * $s0 and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 routeStageWaitChain(s32 arg0, s32 arg1) {
  if (D_80143F00 == 0xAE) {
    if (testSharedFlagBit(D_8014686C, 2) == 0) {
      if (arg0 > 0x43FFFF && (u32)((arg1 >> 16) - 3) < 2u) {
        startFrontendSession();
        D_80146874 = 3;
        D_80146875 = 0x14;
      }
    } else if (testSharedFlagBit(D_8014686C, 4) == 0) {
      if (arg0 <= 0x530000 && (u32)((arg1 >> 16) - 0x2E) < 3u) {
        startFrontendSession();
        D_80146874 = 3;
        D_80146875 = 0x1E;
      }
    } else if (testSharedFlagBit(D_8014686C, 5) == 0) {
      if (arg1 <= 0x3A0000 && (u32)((arg0 >> 16) - 0x23) < 4u) {
        startFrontendSession();
        D_80146874 = 3;
        D_80146875 = 0x28;
      }
    } else if (arg0 == 0x310000 && (u32)((arg1 >> 16) - 0x27) < 2u) {
      if (testSharedFlagBit(D_8014686C, 0xC) != 0 &&
          testSharedFlagBit(D_8014686C, 0xE) != 0 &&
          testSharedFlagBit(D_8014686C, 0xD) != 0 &&
          testSharedFlagBit(D_8014686C, 0xF) != 0 &&
          testSharedFlagBit(D_8014686C, 0x10) != 0) {
        startFrontendSession();
        D_80146874 = 5;
        D_80146875 = 5;
      } else {
        startFrontendSession();
        D_80146874 = 5;
        D_80146875 = 0;
      }
    }
  }
  return 0;
}
