#include "bof3/bof3.h"

/* Shared front-end entry byte this overlay steps. The dispatch reads it with
 * lb, so it is declared signed here while every arm stores it with a plain
 * byte store. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared state-entry selector byte the release arms clear. */
extern u8 uiMode; /* @source 0x801448EB @kind data */

/* Shared phase byte the entry and release arms wait on and latch to 2. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Shared main-RAM flag bank outside this payload and the second shared bank
 * the last arm clears flags in. */
extern u8 exeFlagBank[]; /* @source 0x80144F28 @kind data */
extern u8 D_80144EF8[]; /* @source 0x80144EF8 @kind data */

/* Shared front-state cells the case 12 release arm resets. */
extern u8 D_8014504B;  /* @source 0x8014504B @kind data */
extern u8 D_80144F57;  /* @source 0x80144F57 @kind data */
extern u16 D_80144F54; /* @source 0x80144F54 @kind data */
extern u8 D_80144F56;  /* @source 0x80144F56 @kind data */
extern u8 D_80146880;  /* @source 0x80146880 @kind data */
extern u8 D_80146881;  /* @source 0x80146881 @kind data */
extern u8 sharedFrontFlagState;  /* @source 0x80146871 @kind data */

/* Shared world flags halfword and effect bank byte the release arms touch. */
extern u16 D_8014625A; /* @source 0x8014625A @kind data */
extern u8 D_8014832E;  /* @source 0x8014832E @kind data */

/* Shared scenario progress byte stamped by the last arm. */
extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */

void startFrontendAction(s32 action_id); /* @source 0x80150224 */
void clearSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void func_801C16B8(void);
void func_801636A0(u32 arg0, u32 arg1);
u32 func_80163EA0(void);
void func_80161B24(u8 selection_id, s32 cue_level, s32 cue_shape);
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */

/* @source 0x801F2EA0
 * @behavior Steps the shared front-end entry byte fairyProgress through this
 *           overlay's 23-slot jump table at 0x801F2C14, whose slots 0..9, 11,
 *           13, 15 and 17..19 return untouched and whose cases 10, 12, 14, 16,
 *           20, 21 and 22 carry bodies. Case 10 runs startFrontendAction(0x1C),
 *           latches the shared phase byte D_80143BB0 to 2 and advances
 *           fairyProgress to 0xB. Cases 12 and 14 return while D_80143BB0 reads
 *           2; otherwise both clear flag 0x77 of the main-RAM flag bank
 *           exeFlagBank through clearSharedFlagBit and run releaseFrontendOverlay. Case 12
 *           then requests the front context 0xBD with 0x12000000 and
 *           0x17FF0000 as kind 2 through func_8019FA28, sets D_8014504B to 2
 *           and D_80144F57 to 0xF0, clears D_80144F54, D_80144F56, D_80146880,
 *           D_80146881, uiMode and fairyProgress, raises bit 0x40 of the
 *           shared world flags D_8014625A and sets bit 0 of the state byte
 *           sharedFrontFlagState; case 14 requests the context 0x97 with 0x160000 and
 *           0x150000 as kind 3 and then clears uiMode and fairyProgress and
 *           raises the same world flag bit. Case 16 returns while D_80143BB0
 *           reads 2, otherwise runs
 *           releaseFrontendOverlay and clears uiMode and fairyProgress. Case 20 returns
 *           while D_80143BB0 is nonzero, probes flag 3 of D_80144EF8 through
 *           testSharedFlagBit, requests action 0x25 through startFrontendAction when the
 *           probe is nonzero or 0x20 otherwise, latches D_80143BB0 to 2 and
 *           advances fairyProgress to 0x15. Case 21 returns while D_80143BB0 reads
 *           2, otherwise runs func_801C16B8, arms func_801636A0(0, 1) and
 *           advances fairyProgress to 0x16. Case 22 polls
 *           func_80163EA0 and returns when its low byte is zero; otherwise it
 *           stamps g_ScenarioProgress with 1, runs func_80161B24(0x95, 0x64,
 *           0x10) and setFrontLocalMode(1), sets D_8014832E to 0x1F, clears flags 3
 *           and 0x8A of D_80144EF8 through clearSharedFlagBit, and clears uiMode
 *           and fairyProgress. Takes no arguments and returns nothing; the
 *           0x18-byte frame keeps $ra at 0x14 and $s0 at 0x10 for the
 *           D_80144EF8 address the last arm holds across two calls.
 *
 * Name evidence: the body is the shared front-end entry dispatcher of this
 *           overlay family, selected by the signed byte fairyProgress which the
 *           neighbouring exact lifts of this tree read through an entry-mode
 *           dispatch. It uses the same 23-word jump table shape and the same
 *           shared tuple bytes uiMode/fairyProgress and phase byte D_80143BB0
 *           as the accepted exact siblings named dispatchEntryMode in the
 *           world03 and world04 overlays, and the same helpers clearSharedFlagBit,
 *           releaseFrontendOverlay and func_8019FA28 those siblings call, so the role
 *           keeps that shared entry-mode spelling while its own case values,
 *           constants and helpers stay anchored to this payload.
 *
 * Shape: the bytes at 0x801F2EA0 come from the original payload; the jump
 *           table is the 23-word run at 0x801F2C14, whose slot order the
 *           switch reproduces through the reviewed rodata placement. The
 *           range is a complete function with its own 0x18-byte frame and
 *           jr $ra epilogue at the next declared start, so the carve lever
 *           does not apply, and no duplicate group exists for this target.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryMode(
    void) {
  switch (fairyProgress) {
  case 0:
    break;
  case 10:
    startFrontendAction(0x1C);
    D_80143BB0 = 2;
    fairyProgress = 0xB;
    break;
  case 12:
    {
      u8* state;

      if (D_80143BB0 == 2) {
        break;
      }
      clearSharedFlagBit(exeFlagBank, 0x77);
      releaseFrontendOverlay();
      func_8019FA28(0xBD, 0x12000000, 0x17FF0000, 2);
      D_8014504B = 2;
      D_80144F57 = 0xF0;
      D_8014625A |= 0x40;
      state = &sharedFrontFlagState;
      D_80144F54 = 0;
      D_80144F56 = 0;
      D_80146880 = 0;
      D_80146881 = 0;
      uiMode = 0;
      fairyProgress = 0;
      *state |= 1;
    }
    break;
  case 14:
    if (D_80143BB0 == 2) {
      break;
    }
    clearSharedFlagBit(exeFlagBank, 0x77);
    releaseFrontendOverlay();
    func_8019FA28(0x97, 0x160000, 0x150000, 3);
    uiMode = 0;
    fairyProgress = 0;
    D_8014625A |= 0x40;
    break;
  case 16:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 20:
    if (D_80143BB0 != 0) {
      break;
    }
    startFrontendAction(testSharedFlagBit((u32)D_80144EF8, 3) != 0 ? 0x25 : 0x20);
    D_80143BB0 = 2;
    fairyProgress = 0x15;
    break;
  case 21:
    if (D_80143BB0 == 2) {
      break;
    }
    func_801C16B8();
    func_801636A0(0, 1);
    fairyProgress = 0x16;
    break;
  case 22:
    if ((u8)func_80163EA0() == 0) {
      break;
    }
    g_ScenarioProgress = 1;
    func_80161B24(0x95, 0x64, 0x10);
    setFrontLocalMode(1);
    D_8014832E = 0x1F;
    clearSharedFlagBit(D_80144EF8, 3);
    clearSharedFlagBit(D_80144EF8 + 0x30, 0x8A);
    uiMode = 0;
    fairyProgress = 0;
    break;
  }
}
