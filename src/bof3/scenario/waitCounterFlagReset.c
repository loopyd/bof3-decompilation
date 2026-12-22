#include "bof3/bof3.h"

extern u8 uiMode; /* @source 0x801448EB */
extern u8 fairyProgress; /* @source 0x801448EC */
extern u16 frontendCountdownState; /* @source 0x801448EE */
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_80147ACF;
extern u16 D_80147AD6;

void setSharedFlagBit(u32 arg0, s32 arg1);

/* @source 0x801FB168
 * @behavior Overlay frame handler and entry 2 of the handler-pointer table at
 * D_801FE970, which callProgressHandler2 indexes
 * with the signed shared byte D_80146874; it drives the shared sub-state byte
 * D_80146875 through a three-step sequence. Sub-state 0 stores 3 in
 * D_80147ACF, clears the shared halfword D_80147AD6 and advances to 1.
 * Sub-state 1 waits until the shared counter byte D_80146867 reads 0x12, then
 * arms the shared countdown halfword frontStepCountdownState with 0x10 and advances to 2.
 * Sub-state 2 post-decrements that countdown and, when the pre-decrement value
 * reads 0, sets scenario flag bit 3 through setSharedFlagBit(D_8014686C, 3), seeds
 * frontendCountdownState = 1, uiMode = 5 and fairyProgress = 3, and returns the overlay to
 * handler 0 by clearing D_80146874 together with the sub-state byte. Any other
 * sub-state value falls through to the exit without touching memory. It reads
 * and writes no other memory and returns nothing; the 0x18-byte frame only
 * keeps $ra across setSharedFlagBit. D_80146875 is reached through one byte
 * pointer, so the initial load and the three stores share the base the
 * prologue leaves in $s0, while every other cell materialises its own
 * 0x8014/0x8015 page in $at per access.
 *
 * Name evidence: entry 2 of the table at D_801FE970 is this address (the word
 * at 0x801FE978 reads 0x801FB168) and callProgressHandler2
 * selects it from D_80146874, so the function runs as that byte's value-2
 * handler. "waitForSharedCounter" is the accepted wording of the exact
 * func_801F394C lift in world/area027 for the same D_80146867 test ("waits for
 * the shared counter byte at 0x80146867 to read"), "ArmCountdown" covers
 * frontStepCountdownState = 0x10, "SetFlagBit3" covers the setSharedFlagBit(D_8014686C, 3) call
 * that the exact scena08 siblings describe as a scenario flag bit, and
 * "ResetHandler" covers the closing D_80146874 = 0 that reselects entry 0
 * (noopHandler) plus the D_80146875 clear.
 * @status exact
 * @match 100.00
 * @residual none
 */
void waitCounterFlagReset(void) {
  u8* state;

  state = &D_80146875;
  switch (*state) {
    case 0:
      D_80147ACF = 3;
      D_80147AD6 = 0;
      *state = 1;
      break;

    case 1:
      if (D_80146867 == 0x12) {
        frontStepCountdownState = 0x10;
        *state = 2;
      }
      break;

    case 2:
      if (frontStepCountdownState-- == 0) {
        setSharedFlagBit(D_8014686C, 3);
        frontendCountdownState = 1;
        uiMode = 5;
        fairyProgress = 3;
        D_80146874 = 0;
        *state = 0;
      }
      break;
  }
}
