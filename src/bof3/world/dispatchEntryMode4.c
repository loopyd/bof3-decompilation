#include "bof3/bof3.h"

/* Shared front-end mode byte this overlay steps. The dispatch reads it with
 * `lb`, so it is declared signed here while every arm stores it as a plain
 * byte.
 * @source 0x801448EC @kind data */
extern s8 fairyProgress;

/* Shared progress byte the release arms clear beside the mode byte.
 * @source 0x801448EB @kind data */
extern u8 uiMode;

/* Shared phase byte the wait arms compare against 2 and the step arms latch.
 * @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;

/* Shared main-RAM flag bank the mode-0 and mode-7 arms submit to the flag
 * helpers.
 * @source 0x80144F28 @kind data */
extern u8 exeFlagBank;

/* Shared word pair byte the mode-2 arm masks and rotates through the local
 * nibble table.
 * @source 0x80145AA4 @kind data */
extern u16 D_80145AA4;

/* Shared record flag byte the mode-0 arm raises and mode-7 arm clears.
 * @source 0x80145ED8 @kind data */
extern u8 D_80145ED8;

/* Shared world flag halfword the mode-0 arm raises bits 0x1270 of and the
 * mode-7 arm masks with 0xED8F.
 * @source 0x80146258 @kind data */
extern u16 D_80146258;

/* Shared progress byte the mode-5 arm publishes and the mode-0 arm tests
 * through the parent front-end. Its role matches the shared state-entry
 * tuple named by sibling world handlers.
 * @source 0x80146867 @kind data */
extern u8 D_80146867;

/* Shared halfword channel value the mode-1 and mode-6 arms step toward the
 * 0x680 boundary.
 * @source 0x8014932C @kind data */
extern s16 D_8014932C;

/* Shared counter byte the mode-1 and mode-6 arms publish as 2.
 * @source 0x80149333 @kind data */
extern u8 D_80149333;

/* Local nibble remap table the mode-2 arm indexes with the high nibble of
 * the shared word pair byte.
 * @source 0x801F4A74 @kind table */
extern u8 D_801F4A74[];

/* Shared front-end helpers of the main executable, all outside this payload
 * and bound through this target's generated undefined function map. */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void startFrontendSession(void); /* @source 0x8015C088 */
void func_801BE1B0(u32 arg0);
void setSharedFlagBit(void *flag_bank, u8 bit_index); /* @source 0x8015B580 */
void clearSharedFlagBit(void *flag_bank, u8 bit_index); /* @source 0x8015B5A8 */
void func_801B3CCC(s32 arg0);
void startFrontendAction(s32 action_id); /* @source 0x80150224 */

/* @source 0x801F40C0
 * @behavior Overlay entry-mode dispatcher: switches on the signed shared mode
 *           byte 0x801448EC through this payload's twelve-word jump table at
 *           0x801F2C04, returning untouched for the empty slots 3, 4, 8, 9
 *           and every value outside 0..11. Mode 0 runs releaseFrontendOverlay,
 *           func_801BE1B0(0), sets 0x80145ED8, raises bits 0x1270 of
 *           0x80146258, submits flag 0x66 of bank 0x80144F28 through
 *           setSharedFlagBit and advances to mode 1. Mode 1 adds 0x40 to the
 *           shared halfword 0x8014932C until it reaches 0x680, then advances
 *           to mode 2; both paths store 2 into 0x80149333. Mode 2, while
 *           0x80143BB0 is zero, saves the original 0x80145AA4 halfword to
 *           scratchpad 0x1F800000, masks the low twelve bits, shifts the high
 *           nibble through 0x801F4A74 and stores the composed halfword back.
 *           Mode 5 sets 0x80146867 and advances to mode 6. Mode 6 subtracts
 *           0x40 from 0x8014932C until it reaches zero, then advances to mode
 *           7, runs startFrontendSession and stores 2 into 0x80149333 on both paths.
 *           Mode 7 runs releaseFrontendOverlay, clears 0x80145ED8, masks 0x80146258
 *           with 0xED8F, clears flag 0x66 of bank 0x80144F28 through
 *           clearSharedFlagBit, runs func_801B3CCC(0) and clears 0x801448EB and
 *           the mode byte. Mode 10 submits action 1 through startFrontendAction,
 *           latches 0x80143BB0 to 2 and advances to mode 11. Mode 11 waits
 *           until 0x80143BB0 differs from 2, then runs releaseFrontendOverlay and
 *           clears 0x801448EB and the mode byte. Takes no arguments and
 *           returns nothing; the 0x28-byte frame keeps ra and s0 only.
 *
 *           Name evidence: the body is the same-input sibling of the reviewed
 *           dispatchEntryMode lifts of world03/area148, world04/area188 and
 *           world04/area191; all four switch on 0x801448EC through the same
 *           0x801F2C04 table base, and this payload's twelve words all point
 *           inside this 0x234-byte span, so the table is data for one
 *           dispatcher and not a second entry point. No in-image jal reaches
 *           0x801F40C0 and the body is reached only from the table, leaving
 *           every role word structural.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryMode(void) {
  switch (fairyProgress) {
  case 0:
    releaseFrontendOverlay();
    func_801BE1B0(0);
    D_80145ED8 = 1;
    D_80146258 |= 0x1270;
    setSharedFlagBit(&exeFlagBank, 0x66);
    fairyProgress = 1;
    break;
  case 1:
    if (D_8014932C != 0x680) {
      D_8014932C = D_8014932C + 0x40;
    } else {
      fairyProgress = 2;
    }
    D_80149333 = 2;
    break;
  case 2:
    if (D_80143BB0 == 0) {
      u16 *cell;
      u16 value;

      cell = &D_80145AA4;
      value = *cell;
      PSX_REF(u16, 0x1F800000u) = value;
      *cell = value & 0xFFF;
      *cell |= D_801F4A74[value >> 12] << 12;
    }
    break;
  case 5:
    D_80146867 = 1;
    fairyProgress = 6;
    break;
  case 6:
    if (D_8014932C != 0) {
      D_8014932C = D_8014932C - 0x40;
    } else {
      fairyProgress = 7;
    }
    startFrontendSession();
    D_80149333 = 2;
    break;
  case 7:
    releaseFrontendOverlay();
    D_80145ED8 = 0;
    D_80146258 &= 0xED8F;
    clearSharedFlagBit(&exeFlagBank, 0x66);
    func_801B3CCC(0);
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 10:
    startFrontendAction(1);
    D_80143BB0 = 2;
    fairyProgress = 0xB;
    break;
  case 11:
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      uiMode = 0;
      fairyProgress = 0;
    }
    break;
  }
}
