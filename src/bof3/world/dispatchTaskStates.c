#include "bof3/bof3.h"

extern u8 D_801448EB;
extern s8 D_801448EC;
extern u8 D_80144F28[];
extern u8 D_80146867;
extern u8 D_80147A61;
extern u8 D_80147AF9;

s32 func_8015B5D4(u32 arg0, s32 arg1);
void func_8015C058(void);
void func_8015DF18(u16 arg0);
void queueTaskFacingMarkers(void);
void armTaskRecordVariant(u8 index, u8 level);

/* @source 0x801F34A0
 * @behavior Steps the shared area task state byte D_801448EC through this
 *           overlay's twenty-one-word jump table at 0x801F2C04, reading the
 *           mode byte D_80146867 once at entry into its low two bits and its
 *           bits 4-5. State 0 waits on event flag 0x16 of the D_80144F28 flag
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
 *           State 20 clears D_801448EB and the state byte and runs the shared
 *           release helper func_8015C058; every state the table does not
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

  switch (D_801448EC) {
  case 0:
    if (choice == 0) {
      if (func_8015B5D4((u32)D_80144F28, 0x16) == 0) {
        D_801448EC = 10;
        break;
      }
      armTaskRecordVariant(3, 0);
      func_8015DF18(0x201);
      {
        u8 *gate;
        u8 byte;

        gate = &D_80146867;
        byte = *gate;
        D_801448EC = 1;
        *gate = (byte & 0xF0) | 1;
      }
      break;
    }
    if (choice == 1) {
      if (func_8015B5D4((u32)D_80144F28, 0x16) != 0) {
        D_801448EC = 10;
        break;
      }
      armTaskRecordVariant(7, 0);
      func_8015DF18(0x201);
      {
        u8 *gate;
        u8 byte;

        gate = &D_80146867;
        byte = *gate;
        D_801448EC = 1;
        *gate = byte & 0xF0;
      }
      break;
    }
    D_801448EC = 10;
    break;
  case 1:
    if (D_80147A61 != 0) {
      break;
    }
    queueTaskFacingMarkers();
    /* fall through */
  case 10:
    if (level == 0) {
      if (func_8015B5D4((u32)D_80144F28, 0x16) != 0) {
        armTaskRecordVariant(1, 1);
        if (D_801448EC == 1) {
          func_8015DF18(0x20E);
        } else {
          func_8015DF18(0x201);
        }
        {
          u8 *gate;
          u8 byte;

          gate = &D_80146867;
          byte = *gate;
          D_801448EC = 0xB;
          *gate = (byte & 0xF) | 0x10;
        }
      }
    } else if (level == 1) {
      if (func_8015B5D4((u32)D_80144F28, 0x16) == 0) {
        armTaskRecordVariant(5, 1);
        if (D_801448EC == level) {
          func_8015DF18(0x20E);
        } else {
          func_8015DF18(0x201);
        }
        {
          u8 *gate;
          u8 byte;

          gate = &D_80146867;
          byte = *gate;
          D_801448EC = 0xB;
          *gate = byte & 0xF;
        }
      }
    }
    state = &D_801448EC;
    if (*state != 0xB) {
      if (*state == 1) {
        func_8015DF18(0x202);
      }
      *state = 0x14;
    }
    break;
  case 11:
    if (D_80147AF9 != 0) {
      break;
    }
    queueTaskFacingMarkers();
    func_8015DF18(0x202);
    D_801448EC = 0x14;
    break;
  case 19:
    break;
  case 20:
    D_801448EB = 0;
    D_801448EC = 0;
    func_8015C058();
    break;
  }
}
