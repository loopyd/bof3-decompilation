#include "bof3/bof3.h"

/* Shared front-end mode byte this overlay steps. The dispatch reads it with lb,
 * so it is declared signed here while every arm stores it with a plain byte
 * store. */
extern s8 D_801448EC; /* @source 0x801448EC @kind data */

/* Shared state-entry selector byte the release arms clear and the mode-1 arm
 * offsets by 0x63D to reach the shared main-RAM flag bank 0x80144F28. */
extern u8 D_801448EB; /* @source 0x801448EB @kind data */

/* Shared halfword countdown the mode-5 arm arms and the mode-6 and mode-32
 * arms tick; the mode-32 arm offsets it by 0x63A to reach the same bank. */
extern u16 D_801448EE; /* @source 0x801448EE @kind data */

/* Shared main-RAM flag bank of the main executable, outside this payload. */
extern u8 D_80144F28[]; /* @source 0x80144F28 @kind data */

/* Shared bytes the mode-12 and mode-24 arms clear, the mode-11 and mode-24
 * arms read, and the mode-32 arm sets bit 0x40 of the shared world flags. */
extern u8 D_80146866; /* @source 0x80146866 @kind data */
extern u8 D_80146867; /* @source 0x80146867 @kind data */
extern u16 D_8014625A; /* @source 0x8014625A @kind data */

/* Shared front-side byte the mode-11, mode-12 and mode-24 arms gate on. */
extern u8 D_80143F03; /* @source 0x80143F03 @kind data */

/* Shared gate halfword the mode-31 arm waits on and shared overlay state byte
 * it arms with 0x20. */
extern u16 D_80143C40; /* @source 0x80143C40 @kind data */
extern u8 D_8014933B; /* @source 0x8014933B @kind data */

/* Shared services of the main executable, outside this payload. */
extern void func_801BE1B0(u32 arg0); /* @source 0x801BE1B0 */
extern void func_8015DF18(u32 arg0); /* @source 0x8015DF18 */
extern void func_8015C058(void); /* @source 0x8015C058 */
extern void func_8015B580(void* flag_bank, u8 bit_index); /* @source 0x8015B580 */
extern void func_8015B5A8(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */
extern void func_8015B5F4(void* flag_bank, u8 bit_index); /* @source 0x8015B5F4 */
extern void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind); /* @source 0x8019FA28 @kind function */

/* @source 0x801F4494
 * @behavior Steps the shared state-entry progress byte D_801448EC through this
 *           overlay's 33-slot jump table at 0x801F2C04, whose slots 2..4,
 *           7..9, 13..19, 22, 23 and 25..29 return untouched. Progress 0 runs
 *           func_801BE1B0(0) and advances to 1. Progress 1 waits for
 *           D_80146867 to read 0x18, clears D_801448EB and the progress byte,
 *           raises flag 0x46 of the bank reached as D_801448EB + 0x63D through
 *           func_8015B580 and requests the front selector context through
 *           func_8019FA28 with 0x95, 0x80000, 0xC0000 and kind 0x81. Progress 5
 *           queues cue 0x204 through func_8015DF18, advances to 6 and arms the
 *           halfword countdown D_801448EE with 0xA; progress 6 ticks that
 *           countdown and at zero runs func_8015C058 and clears D_801448EB and
 *           D_801448EC. Progress 10 waits for D_80146867 to read 0x64, runs
 *           func_801BE1B0(5) and advances to 0xB. Progress 11 waits for
 *           D_80146867 to read 0x74, requests one of two front contexts
 *           through func_8019FA28 with selection 0xA7: when D_80143F03 reads 2
 *           it passes 0x130000, 0x9A0000 and kind 0x87, otherwise 0xA0000,
 *           0x1E0000 and kind 0x86; it then sets flag 0x4B through
 *           func_8015B5F4, sets flag 0x4C through func_8015B580 and advances to
 *           0xC. Progress 12 waits for D_80146867 to read zero, queues cue
 *           0x206 when D_80143F03 reads zero, clears D_80146866 and then the
 *           shared state pair D_801448EB and D_801448EC. Progress 20 waits for
 *           D_80146867 to read 0x44 and runs func_801BE1B0(2); progress 21 runs
 *           func_801BE1B0(8); both advance to 0x18. Progress 24 waits for
 *           D_80146867 to read 0x54, then branches on D_80146866: value 0
 *           clears D_80146867, runs func_8015C058, requests the context 0xA7
 *           with 0x1A8000, 0x560000 and kind 5, clears flags 0x48 and 0x49;
 *           value 1 requests 0x200000, 0xF0000 and kind 0x83, sets flag 0x48
 *           and clears 0x49; value 2 requests 0x290000, 0x8B0000 and kind 0x84
 *           and clears flag 0x48 then sets 0x49, while every other value
 *           touches neither bit. All three then queue cue 0x205 when
 *           D_80143F03 reads zero, set flag 0x4A of the shared bank and
 *           advance to 0xC. Progress 30 stores 0x1F into D_801448EC. Progress
 *           31 waits for the shared gate halfword D_80143C40 to clear and then
 *           stores 0x20 into D_8014933B, 0x1E into D_801448EE and 0x20 into
 *           D_801448EC. Progress 32 ticks the halfword countdown D_801448EE
 *           and, at zero, runs func_8015C058, sets flag 0x90 of the bank
 *           reached 0x63A bytes past that halfword through func_8015B580,
 *           requests the context 0xA8 with 0x150000, 0x40000 and kind 7,
 *           clears D_801448EB and D_801448EC and raises bit 0x40 of the shared
 *           world flags D_8014625A. Takes no arguments and returns nothing; the
 *           0x18-byte frame keeps $ra at 0x14 and $s0 at 0x10 for the addresses
 *           the countdown and flag arms hold across their calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryProgress(
    void) {
  switch (D_801448EC) {
  case 0:
    func_801BE1B0(0);
    D_801448EC = 1;
    break;
  case 1:
    {
      u8* state;

      if (D_80146867 != 0x18) {
        break;
      }
      state = &D_801448EB;
      *state = 0;
      D_801448EC = 0;
      func_8015B580(state + 0x63D, 0x46);
      func_8019FA28(0x95, 0x80000, 0xC0000, 0x81);
    }
    break;
  case 5:
    func_8015DF18(0x204);
    D_801448EC = 6;
    D_801448EE = 0xA;
    break;
  case 6:
    {
      u16* counter;

      counter = &D_801448EE;
      if (--*counter != 0) {
        break;
      }
      func_8015C058();
    }
    D_801448EB = 0;
    D_801448EC = 0;
    break;
  case 10:
    if (D_80146867 != 0x64) {
      break;
    }
    func_801BE1B0(5);
    D_801448EC = 0xB;
    break;
  case 11:
    {
      u8* bank;

      if (D_80146867 != 0x74) {
        break;
      }
      if (D_80143F03 == 2) {
        func_8019FA28(0xA7, 0x130000, 0x9A0000, 0x87);
      } else {
        func_8019FA28(0xA7, 0xA0000, 0x1E0000, 0x86);
      }
      bank = D_80144F28;
      func_8015B5F4(bank, 0x4B);
      func_8015B580(bank, 0x4C);
      D_801448EC = 0xC;
    }
    break;
  case 12:
    if (D_80146867 != 0) {
      break;
    }
    if (D_80143F03 == 0) {
      func_8015DF18(0x206);
    }
    D_80146866 = 0;
    D_801448EB = 0;
    D_801448EC = 0;
    break;
  case 20:
    if (D_80146867 != 0x44) {
      break;
    }
    func_801BE1B0(2);
    D_801448EC = 0x18;
    break;
  case 21:
    func_801BE1B0(8);
    D_801448EC = 0x18;
    break;
  case 24:
    {
      u8* progress;
      u8 mode;

      progress = &D_80146867;
      if (*progress != 0x54) {
        break;
      }
      mode = D_80146866;
      if (mode == 0) {
        *progress = 0;
        func_8015C058();
        func_8019FA28(0xA7, 0x1A8000, 0x560000, 5);
        func_8015B5A8(D_80144F28, 0x48);
        func_8015B5A8(D_80144F28, 0x49);
      } else if (mode == 1) {
        func_8019FA28(0xA7, 0x200000, 0xF0000, 0x83);
        func_8015B580(D_80144F28, 0x48);
        func_8015B5A8(D_80144F28, 0x49);
      } else if (mode == 2) {
        func_8019FA28(0xA7, 0x290000, 0x8B0000, 0x84);
        func_8015B5A8(D_80144F28, 0x48);
        func_8015B580(D_80144F28, 0x49);
      }
      if (D_80143F03 == 0) {
        func_8015DF18(0x205);
      }
      func_8015B580(D_80144F28, 0x4A);
      D_801448EC = 0xC;
    }
    break;
  case 30:
    D_801448EC = 0x1F;
    break;
  case 31:
    if (D_80143C40 != 0) {
      break;
    }
    D_8014933B = 0x20;
    D_801448EE = 0x1E;
    D_801448EC = 0x20;
    break;
  case 32:
    {
      u16* counter;

      counter = &D_801448EE;
      if (--*counter != 0) {
        break;
      }
      func_8015C058();
      func_8015B580((u8*)counter + 0x63A, 0x90);
      func_8019FA28(0xA8, 0x150000, 0x40000, 7);
      D_801448EB = 0;
      D_801448EC = 0;
      D_8014625A |= 0x40;
    }
    break;
  }
}
