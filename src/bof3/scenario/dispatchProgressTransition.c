#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u8 recordGameModeTable; /* @source 0x80145E98 */
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_80143BB0;
extern u16 D_80146258;
extern u8 g_ScenarioProgress;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
s32 queryRecordsParty(void);
void startFrontendSession(void); /* @source 0x8015C088 */
void startFrontendAction(s32 action_id);

/* @source 0x801FD67C
 * @behavior Progress-event handler taking the two packed event words in $a0
 * and $a1. For event 0x4A it requires testSharedFlagBit(D_8014686C, 4) non-zero and
 * mode 7 clear, the first word equal to 0x348000 and the second word's high
 * half in 0x13..0x16, then runs startFrontendSession and arms D_80146874 to 5 with
 * D_80146875 cleared, returning 1. For event 0x52 with the second word's high
 * half in 0x3C..0x40 and the first word's high half in 0x22..0x25 it proceeds
 * when mode 4 is clear or queryRecordsParty's low byte is zero: it publishes
 * recordGameModeTable at scratchpad 0x1F800000 and, unless that byte is 2, 3, 4 or 5,
 * sets g_ScenarioProgress to 0x10, runs startFrontendSession and returns 1. For event
 * 0x55 with the second word equal to 0x1C8000, the first word's high half in
 * 0x25..0x26 and mode 9 clear it runs startFrontendAction(2), sets D_80143BB0 to 2,
 * D_80146874 to 6, D_80146875 to 5 and raises bit 0x100 of D_80146258, returning
 * 1. For event 0x69 it publishes recordGameModeTable at scratchpad 0x1F800000 and, when
 * that byte is at least 3 and the second word's high half is at least 0x1E,
 * runs startFrontendSession, startFrontendAction(1), sets D_80143BB0 to 2, D_80146874 to 8
 * and clears D_80146875, returning 1. For event 0xAF it requires mode 0 set and
 * mode 1 clear, the second word's high half in 0x20..0x24 and the first word's
 * high half below 0x2E, then runs startFrontendSession and sets D_80146874 to 2 with
 * D_80146875 cleared, returning 1. Every other event returns 0 without touching
 * state; its 0x20-byte frame keeps $ra, $s0 and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 dispatchProgressTransition(u32 arg0, u32 arg1) {

  if (D_80143F00 == 0x4A) {
    if (testSharedFlagBit(D_8014686C, 4) != 0 &&
        testSharedFlagBit(D_8014686C, 7) == 0 && arg0 == 0x348000 &&
        (u32)(((s32)arg1 >> 16) - 0x13) < 4) {
      startFrontendSession();
      D_80146874 = 5;
      D_80146875 = 0;
      return 1;
    }
  }

  if (D_80143F00 == 0x52) {
    if ((u32)(((s32)arg1 >> 16) - 0x3C) < 5 &&
        (u32)(((s32)arg0 >> 16) - 0x22) < 4) {
      if (testSharedFlagBit(D_8014686C, 4) == 0 ||
          (queryRecordsParty() & 0xFF) == 0) {
        PSX_REF(u8, 0x1F800000u) = recordGameModeTable;
        if (recordGameModeTable != 5 && recordGameModeTable != 6 && recordGameModeTable != 4) {
          g_ScenarioProgress = 0x10;
          startFrontendSession();
          return 1;
        }
      }
    }
  }

  if (D_80143F00 == 0x55) {
    if (arg1 == 0x1C8000 && (u32)(((s32)arg0 >> 16) - 0x25) < 2 &&
        testSharedFlagBit(D_8014686C, 9) == 0) {
      startFrontendAction(2);
      D_80143BB0 = 2;
      D_80146874 = 6;
      D_80146875 = 5;
      D_80146258 |= 0x100;
      return 1;
    }
  }

  if (D_80143F00 == 0x69) {
    PSX_REF(u8, 0x1F800000u) = recordGameModeTable;
    if (recordGameModeTable >= 2 && recordGameModeTable != 2 && ((s32)arg1 >> 16) >= 0x1E) {
      startFrontendSession();
      startFrontendAction(1);
      D_80143BB0 = 2;
      D_80146874 = 8;
      D_80146875 = 0;
      return 1;
    }
  }

  if (D_80143F00 == 0xAF) {
    if (testSharedFlagBit(D_8014686C, 0) != 0 &&
        testSharedFlagBit(D_8014686C, 1) == 0 &&
        (u32)(((s32)arg1 >> 16) - 0x20) < 5 &&
        (u32)(((s32)arg0 >> 16) - 0x18) < 0x16) {
      startFrontendSession();
      D_80146874 = 2;
      D_80146875 = 0;
      return 1;
    }
  }

  return 0;
}
