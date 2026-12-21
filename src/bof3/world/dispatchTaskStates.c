#include "bof3/bof3.h"

extern u8 uiMode; /* @source 0x801448EB */
extern s8 fairyProgress; /* @source 0x801448EC */
extern u8 exeFlagBank[]; /* @source 0x80144F28 */
extern u8 D_80146867;
extern u8 D_80147A61;
extern u8 D_80147AF9;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */
void queueTaskFacingMarkers(void);
void armTaskRecordVariant(u8 index, u8 level);

/* @source 0x801F34A0
 * @behavior Steps the shared area task state byte fairyProgress through this
 *           overlay's twenty-one-word jump table at 0x801F2C04, reading the
 *           mode byte D_80146867 once at entry into its low two bits and its
 *           bits 4-5. State 0 waits on event flag 0x16 of the exeFlagBank flag
 *           bank: a zero choice that sees the flag set arms variant 3 at level 0,
 *           sets the mode byte low nibble to 1 over the kept high nibble and
 *           queues cue 0x201, a choice of 1 that sees the flag clear arms variant
 *           7 at level 0, clears the low nibble and queues cue 0x201, and every
 *           other choice or flag answer latches state 10. State 1 returns while
 *           record gate byte D_80147A61 is set, otherwise ticks the animation
 *           records through queueTaskFacingMarkers and falls through into state
 *           10, which dispatches on the mode level field: level 0 arms variant 1
 *           at level 1, sets bit 0x10 over the kept low nibble and queues cue
 *           0x20E while the state byte still reads 1 and 0x201 otherwise; level
 *           1 arms variant 5 at level 1, clears the low nibble and queues the
 *           same state-dependent cue; every armed arm latches state 0xB, and
 *           any state outside 0xB advances to 0x14 with cue 0x202 when it reads
 *           1. State 11 returns while record gate byte D_80147AF9 is set,
 *           otherwise ticks the records, queues cue 0x202 and latches 0x14.
 *           State 20 clears uiMode and the state byte and runs the shared
 *           release helper releaseFrontendOverlay; every state the table does not
 *           dispatch returns immediately.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchTaskStates(void) {
  u8 mode;
  u8 choice;
  u8 level;
  s8 *state;

  mode = D_80146867;
  choice = mode & 3;
  level = (u8)((mode & 0x30) >> 4);

  switch (fairyProgress) {
  case 0:
    if (choice == 0) {
      if (testSharedFlagBit((u32)exeFlagBank, 0x16) == 0) {
        fairyProgress = 10;
        break;
      }
      armTaskRecordVariant(3, 0);
      queueFrontendCue(0x201);
      {
        u8 *gate;
        u8 byte;

        gate = &D_80146867;
        byte = *gate;
        fairyProgress = 1;
        *gate = (byte & 0xF0) | 1;
      }
      break;
    }
    if (choice == 1) {
      if (testSharedFlagBit((u32)exeFlagBank, 0x16) != 0) {
        fairyProgress = 10;
        break;
      }
      armTaskRecordVariant(7, 0);
      queueFrontendCue(0x201);
      {
        u8 *gate;
        u8 byte;

        gate = &D_80146867;
        byte = *gate;
        fairyProgress = 1;
        *gate = byte & 0xF0;
      }
      break;
    }
    fairyProgress = 10;
    break;
  case 1:
    if (D_80147A61 != 0) {
      break;
    }
    queueTaskFacingMarkers();
    /* fall through */
  case 10:
    if (level == 0) {
      if (testSharedFlagBit((u32)exeFlagBank, 0x16) != 0) {
        armTaskRecordVariant(1, 1);
        if (fairyProgress == 1) {
          queueFrontendCue(0x20E);
        } else {
          queueFrontendCue(0x201);
        }
        {
          u8 *gate;
          u8 byte;

          gate = &D_80146867;
          byte = *gate;
          fairyProgress = 0xB;
          *gate = (byte & 0xF) | 0x10;
        }
      }
    } else if (level == 1) {
      if (testSharedFlagBit((u32)exeFlagBank, 0x16) == 0) {
        armTaskRecordVariant(5, 1);
        if (fairyProgress == level) {
          queueFrontendCue(0x20E);
        } else {
          queueFrontendCue(0x201);
        }
        {
          u8 *gate;
          u8 byte;

          gate = &D_80146867;
          byte = *gate;
          fairyProgress = 0xB;
          *gate = byte & 0xF;
        }
      }
    }
    state = &fairyProgress;
    if (*state != 0xB) {
      if (*state == 1) {
        queueFrontendCue(0x202);
      }
      *state = 0x14;
    }
    break;
  case 11:
    if (D_80147AF9 != 0) {
      break;
    }
    queueTaskFacingMarkers();
    queueFrontendCue(0x202);
    fairyProgress = 0x14;
    break;
  case 19:
    break;
  case 20:
    uiMode = 0;
    fairyProgress = 0;
    releaseFrontendOverlay();
    break;
  }
}
