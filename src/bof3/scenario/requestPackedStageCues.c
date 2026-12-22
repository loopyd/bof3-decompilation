#include "bof3/bof3.h"

extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 D_80143F00;
extern u8 recordGameModeTable; /* @source 0x80145E98 */
extern u32 D_8014686C;
extern s8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 g_ScenarioProgress;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void setSharedFlagBit(u32 arg0, s32 arg1);
void startFrontendSession(void); /* @source 0x8015C088 */
extern void dispatchSoundCue(u32 cue_id);

/* @source 0x801FE2A0
 * @behavior Entry 50 (the last word at 0x801FE95C) of the fifty-one-entry
 * work-state handler run at 0x801FE894, so the work-byte-1 dispatcher reaches
 * it with no arguments of its own and the two packed record words stay in
 * $a0 and $a1. It gates four route-word arms on those two words and the shared
 * flag helper testSharedFlagBit(D_8014686C, id): route word 1 accepts a clear
 * flag 5 with the packed words' high halves in 0x1C..0x1D and 0x2B..0x2C,
 * switching to handler 4 sub-state 0 through startFrontendSession; route word 0xC
 * accepts clear flags 0xB and 0xD and runs a chain of packed-word arms that
 * either sets handler 8 with sub-state 0xA and countdown 0x14 or sets flag
 * bits 0x18/0x19/0x1A while dispatching sound cues 0x201/0x202/0x203, with a
 * final 0x70000/0x130000 arm dispatching cue 0x204 and switching to handler 8
 * sub-state 0x14; route word 0xD accepts clear flag 0x10 with set flag 0xF
 * and switches to handler 9 sub-state 5; route word 0x23 accepts clear flag 8
 * with both packed high halves in 0x45..0x47 and 0x37..0x39, publishes
 * recordGameModeTable at scratchpad 0x1F800000 and switches to handler 6 sub-state 0
 * unless that byte is 0, 6 or 7; route word 0x2B accepts clear flags 0x14 and
 * 0x15 and switches to handler 0xB sub-state 0 while clearing the shared
 * progress byte. Returns 1 on every accepted transition and 0 otherwise.
 * Name evidence: the packed-word gate shape follows the exact sibling
 * requestClearedPackedMatch at 0x801FE170 (entry 49 of the same run); the
 * route word D_80143F00 and helper testSharedFlagBit are the sibling's accepted
 * bindings, and the stored handler/sub-state values and sound cues are this
 * span's own immediates.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 requestPackedStageCues(s32 arg0, s32 arg1) {
  s8* handler;
  u32 value;

  if (D_80143F00 == 1) {
    if (testSharedFlagBit(D_8014686C, 5) == 0 &&
        (u32)((arg0 >> 16) - 0x1c) < 2u &&
        (u32)((arg1 >> 16) - 0x2b) < 2u) {
      D_80146874 = 4;
      D_80146875 = 0;
      startFrontendSession();
      return 1;
    }
  }

  if (D_80143F00 == 0xc) {
    if (testSharedFlagBit(D_8014686C, 0xb) != 0 &&
        testSharedFlagBit(D_8014686C, 0xd) == 0) {
      if (arg0 == 0x2f0000 && !(0x1f0000 < arg1)) {
        handler = &D_80146874;
        if (*handler != 8) {
          startFrontendSession();
          *handler = 8;
          D_80146875 = 0xa;
          frontStepCountdownState = 0x14;
          return 1;
        }
      }

      if (arg0 == 0x1b0000 && arg1 == 0x110000 &&
          testSharedFlagBit(D_8014686C, 0x18) == 0) {
        setSharedFlagBit(D_8014686C, 0x18);
        dispatchSoundCue(0x201);
      }

      if (arg0 == 0x160000 && arg1 == 0xd0000 &&
          testSharedFlagBit(D_8014686C, 0x19) == 0) {
        setSharedFlagBit(D_8014686C, 0x19);
        dispatchSoundCue(0x202);
      }

      if (arg0 == 0x110000 && arg1 == 0x130000 &&
          testSharedFlagBit(D_8014686C, 0x1a) == 0) {
        setSharedFlagBit(D_8014686C, 0x1a);
        dispatchSoundCue(0x203);
      }

      if (arg0 == 0x70000 && arg1 == 0x130000) {
        dispatchSoundCue(0x204);
        startFrontendSession();
        D_80146874 = 8;
        D_80146875 = 0x14;
        return 1;
      }
    }
  }

  if (D_80143F00 == 0xd) {
    if (testSharedFlagBit(D_8014686C, 0x10) == 0 &&
        testSharedFlagBit(D_8014686C, 0xf) != 0 &&
        !(0x38000 < arg1) && (u32)((arg0 >> 16) - 0x1c) < 2u) {
      startFrontendSession();
      D_80146874 = 9;
      D_80146875 = 5;
      return 1;
    }
  }

  if (D_80143F00 == 0x23) {
    if (testSharedFlagBit(D_8014686C, 8) == 0 &&
        (u32)((arg0 >> 16) - 0x45) < 3u &&
        (u32)((arg1 >> 16) - 0x37) < 3u) {
      value = recordGameModeTable;
      scratchpadTypeFlagsTable = value;
      if (!((u32)(value - 6) < 2u) && value != 0) {
        D_80146874 = 6;
        D_80146875 = 0;
        startFrontendSession();
        return 1;
      }
    }
  }

  if (D_80143F00 == 0x2b) {
    if (testSharedFlagBit(D_8014686C, 0x14) != 0 &&
        testSharedFlagBit(D_8014686C, 0x15) == 0 &&
        0xeffff < arg1 && (u32)((arg0 >> 16) - 0x20) < 6u) {
      startFrontendSession();
      D_80146874 = 0xb;
      D_80146875 = 0;
      g_ScenarioProgress = 0;
      return 1;
    }
  }

  return 0;
}
