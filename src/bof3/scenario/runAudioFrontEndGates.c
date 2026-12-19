#include "bof3/bof3.h"

extern u8 g_ScenarioProgress;
extern u8 D_80143BB0;
extern u8 D_80143F1F;
extern u8 D_80144F5A;
extern u16 D_80145EC6;
extern s16 D_80145ECA;
extern u8 D_80145EDB;
extern u8 D_80145E98;
extern u16 D_80146258;
extern u8 D_80146865;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;

/* Shared audio front-end release helper of this overlay. */
void audioFrontEndRelease(void);
/* Shared front-end action dispatcher of the main executable. */
void func_80150224(u32 arg0);
/* Shared scenario flag bit-set helper of the main executable. */
void func_8015B580(u32 arg0, s32 arg1);
/* Shared scenario flag bit-clear helper of the main executable. */
void func_8015B5A8(u32 arg0, s32 arg1);
/* Shared scenario flag-word tester of the main executable. */
s32 func_8015B5D4(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void func_8015C058(void);
/* Shared front-end startup helper of the main executable. */
void func_8015C088(void);
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801C601C(u32 arg0);
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801C7A54(s32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801F8740
 * @behavior Primary state 8 handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * twelve-word absolute case table at 0x801F6D24, bounded by sltiu against 0xC,
 * so sub-states 0 through 0xB select a case and larger values return through
 * the single epilogue. Sub-state 0, on progress 3, runs func_801C601C(4) and
 * advances to 1. Sub-state 1, on progress 8, runs func_801BFE34(0x70000, 0xE0000,
 * 0xE) and advances to 2. Sub-state 2, on progress 0xB, runs func_801C7A54(0xE)
 * and advances to 3. Sub-state 3, on progress 0xC, stores 1 in D_80146866, runs
 * func_801BE1B0(0x12), advances to 4, sets flags 7 and 0x3E of D_8014686C,
 * seeds resolveFrontSelection(0x1A, 0x340000, 0x80000, 0x84) and writes 0x1F to
 * D_80143F1F. Sub-state 4, on progress 0x31, sets flag 0xC and clears flags 0x2C
 * and 0x2B of D_8014686C, releases the overlay and clears D_80146865, D_80146866,
 * D_80146867, D_80146875 and D_80146874. Sub-state 5, on progress 1, releases the
 * overlay, clears D_80146865, D_80146866 and D_80146867 and sets D_80146875 and
 * D_80146874 to 8. Sub-state 6 dispatches action 0x9A, arms D_80143BB0 with 2 and
 * advances to 7. Sub-state 7, while D_80143BB0 differs from 2, releases the
 * overlay and sets D_80146875 and D_80146874 to 8. Sub-state 8, while
 * D_80144F5A is zero, runs three flag-gated record checks: for bit 9 clear with
 * (u16)(D_80145EC6 - 4) < 2, D_80145ECA < 5, D_80145EDB == 0x42 and
 * D_80145E98 == 1 it runs func_8015C088, stores 1 in D_80146867, sets flag 9 and
 * advances to 9; for bit 0xA clear with (u16)(D_80145EC6 - 8) < 2, D_80145ECA < 9,
 * D_80145EDB == 0x42 and D_80145E98 == 1 it stores 5, sets flag 0xA and advances
 * to 0xA; for bit 0xB clear with (u16)(D_80145EC6 - 0xC) < 2, D_80145ECA < 5,
 * D_80145EDB == 0x42 and D_80145E98 == 1 it stores 0xA, sets flag 0xB and
 * advances to 0xB. It then, when D_80146866 reads 3, releases the overlay, sets
 * flags 0x35 and 0x3E and clears flags 0x34, 0x2B and 0x2C of D_8014686C, clears
 * progress, D_80146865, D_80146866, D_80146867, D_80146875 and D_80146874.
 * Sub-states 9, 10 and 11 call audioFrontEndRelease when D_80146867 reads 2, 6
 * and 0xB respectively. It takes no arguments and returns nothing; its
 * 0x18-byte frame keeps $ra and $s0. The span is a complete function with its
 * own prologue and one jr $ra, holds no byte-identical copy in the payload set,
 * and was written directly from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runAudioFrontEndGates(void) {
  switch (D_80146875) {
  case 0:
    if (g_ScenarioProgress == 3) {
      func_801C601C(4);
      D_80146875 = 1;
    }
    break;
  case 1:
    if (g_ScenarioProgress == 8) {
      func_801BFE34(0x70000, 0xE0000, 0xE);
      D_80146875 = 2;
    }
    break;
  case 2:
    if (g_ScenarioProgress == 0xB) {
      func_801C7A54(0xE);
      D_80146875 = 3;
    }
    break;
  case 3:
    if (g_ScenarioProgress == 0xC) {
      D_80146866 = 1;
      func_801BE1B0(0x12);
      D_80146875 = 4;
      func_8015B580(D_8014686C, 7);
      func_8015B580(D_8014686C, 0x3E);
      resolveFrontSelection(0x1A, 0x340000, 0x80000, 0x84);
      D_80143F1F = 0x1F;
    }
    break;
  case 4:
    if (g_ScenarioProgress == 0x31) {
      func_8015B580(D_8014686C, 0xC);
      func_8015B5A8(D_8014686C, 0x2C);
      func_8015B5A8(D_8014686C, 0x2B);
      func_8015C058();
      D_80146865 = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 5:
    if (g_ScenarioProgress == 1) {
      func_8015C058();
      D_80146865 = 0;
      D_80146866 = 0;
      D_80146867 = 0;
      D_80146875 = 8;
      D_80146874 = 8;
    }
    break;
  case 6:
    func_80150224(0x9A);
    D_80143BB0 = 2;
    D_80146875 = 7;
    break;
  case 7:
    if (D_80143BB0 != 2) {
      func_8015C058();
      D_80146875 = 8;
      D_80146874 = 8;
    }
    break;
  case 8: {
    u8 *mode;

    if (D_80144F5A == 0) {
      if (func_8015B5D4(D_8014686C, 9) == 0 &&
          (u16)(D_80145EC6 - 4) < 2 &&
          D_80145ECA < 5 &&
          D_80145EDB == 0x42 &&
          D_80145E98 == 1) {
        func_8015C088();
        D_80146867 = 1;
        func_8015B580(D_8014686C, 9);
        D_80146875 = 9;
      }
      if (func_8015B5D4(D_8014686C, 0xA) == 0 &&
          (u16)(D_80145EC6 - 8) < 2 &&
          D_80145ECA < 9 &&
          D_80145EDB == 0x42 &&
          D_80145E98 == 1) {
        func_8015C088();
        D_80146867 = 5;
        func_8015B580(D_8014686C, 0xA);
        D_80146875 = 0xA;
      }
      if (func_8015B5D4(D_8014686C, 0xB) == 0 &&
          (u16)(D_80145EC6 - 0xC) < 2 &&
          D_80145ECA < 5 &&
          D_80145EDB == 0x42 &&
          D_80145E98 == 1) {
        func_8015C088();
        D_80146867 = 0xA;
        func_8015B580(D_8014686C, 0xB);
        D_80146875 = 0xB;
      }
    }
    mode = &D_80146866;
    if (*mode == 3) {
      func_8015C058();
      func_8015B580(D_8014686C, 0x35);
      func_8015B580(D_8014686C, 0x3E);
      func_8015B5A8(D_8014686C, 0x34);
      func_8015B5A8(D_8014686C, 0x2B);
      func_8015B5A8(D_8014686C, 0x2C);
      g_ScenarioProgress = 0;
      D_80146865 = 0;
      *mode = 0;
      D_80146867 = 0;
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
  case 9:
    if (D_80146867 == 2) {
      audioFrontEndRelease();
    }
    break;
  case 10:
    if (D_80146867 == 6) {
      audioFrontEndRelease();
    }
    break;
  case 11:
    if (D_80146867 == 0xB) {
      audioFrontEndRelease();
    }
    break;
  }
}
