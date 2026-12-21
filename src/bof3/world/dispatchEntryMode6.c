#include "bof3/bof3.h"

/* Shared front-end mode byte this overlay steps. The dispatch reads it with `lb`,
 * so it is declared signed here while every arm stores it with a plain byte
 * store. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared phase byte the waiting arms compare against 2 and latch back to 2. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Shared progress byte the last two arms gate on. */
extern u8 D_80146867; /* @source 0x80146867 @kind data */

/* Shared state-entry tuple the release arms reset. */
extern u8 uiMode; /* @source 0x801448EB @kind data */
extern u8 fairySlotIndexState; /* @source 0x801448ED @kind data */

/* Shared main-RAM flag bank the mode-10 arm sets bit 0x29 of. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Shared scenario flag word the mode-10 and mode-13 arms pass to the shared
 * main-executable flag helpers. */
extern u32 D_8014686C; /* @source 0x8014686C @kind data */

u32 querySharedSelector(u32 arg0); /* @source 0x80166140 */
void startFrontendAction(s32 action_id); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void func_8015B5F4(void* flag_bank, u8 bit_index);
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void func_801BE1B0(u32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind. */
extern void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801F3198
 * @behavior Steps the shared front-end mode byte 0x801448EC through this
 *           overlay area-entry sequence, selecting the arm from the 14-slot
 *           jump table the payload keeps at 0x801F2C04. Modes 0, 1, 2, 10, 11,
 *           12 and 13 have bodies and the remaining slots return untouched.
 *           Mode 0 queries the shared selector predicate 0x80166140 with 6 and
 *           advances to 10 when its answer is nonzero, else to 1. Mode 1
 *           waits until the shared phase byte 0x80143BB0 differs from 2,
 *           requests master action 0x83 through 0x80150224, latches that phase
 *           byte to 2 and advances to 2. Mode 2 waits for the same phase
 *           difference and then resets the shared state-entry tuple: byte
 *           0x801448EB, the mode byte and byte 0x801448ED all clear before the
 *           shared front-end step 0x8015C058 runs. Mode 10 sets flag 0x2E of
 *           the shared scenario flag word 0x8014686C through 0x8015B580, then
 *           waits for the phase byte 0x80143BB0 to differ from 2, requests
 *           action 0x82, latches the phase byte to 2, sets bit 0x29 of the
 *           shared main-RAM flag bank 0x80144F28 through 0x8015B5F4 and
 *           advances to 11. Mode 11 waits for the phase difference and runs the
 *           shared helper 0x801BE1B0 with 0 before advancing to 12. Mode 12
 *           waits for the shared byte 0x80146867 to read 0x28 and then requests
 *           a front selector context through 0x8019FA28 with 0x88 as the
 *           selection seed: when the shared byte 0x801448ED is zero it passes
 *           0x330000 and 0x470000 as kind 0x81, otherwise 0x80000 and 0x220000
 *           as kind 0x82; it advances to 13. Mode 13 waits for 0x80146867 to
 *           read zero, runs 0x8015C058, clears the same three state-entry bytes
 *           and clears flag 0x2E of 0x8014686C through 0x8015B5A8.
 *
 * Name evidence: 0x801448EC is the shared front-end mode byte the whole
 * dispatchEntryMode family steps, and 0x801F2C04 is the same leading table-data
 * base those overlays dispatch through, so this body takes the family's own
 * spelling with this overlay's suffix and the in-payload address:
 * dispatchEntryMode. The 14 table words all point inside this 0x224-byte span,
 * so the range is one function and its table is data, not a second entry point.
 *
 * Shape: 0x801F3198-0x801F33BB is one complete function - a 0x18-byte frame
 * that saves $ra at 0x14 and $s0 at 0x10, one body and the one `jr $ra`
 * epilogue - not a fragment. The dispatch prologue (`lb` of the signed mode
 * byte, `sltiu` bound, `sll`/`lui %hi(jtbl)`/`addu`/`lw`/`jr`) reproduces the
 * family's reviewed switch form, with the `sw $s0,0x10($sp)` fill in the bound
 * branch delay slot. The byte-wise pointer forms of modes 1 and 10 (address of
 * the phase byte held in $s0 across the action request) and the direct
 * `lui`/`lbu` reads of modes 2, 11 and 13 follow the original access counts:
 * the arms that write the phase byte keep one address materialisation, the arms
 * that only read it reload it inline. Mode 12 tests the zero case first so the
 * 0x330000 arm stays the fall-through of `bnez` with its `j` over the 0x80000
 * arm, which is the branch the original bytes carry. The 0x38-byte jump table
 * is placed at 0x801F2C04 by this target's reviewed section-placement row. No
 * in-image `jal` reaches 0x801F3198 and no payload word names its entry; the 14
 * table words all point to case arms inside this span, so the dispatch index
 * stays external and every role word stays structural. The nearest sibling body is the
 * exact dispatchEntryMode of emi/world04/area188/13 at 0x801F4B80, which shares
 * the table base and mode byte but differs in its mode-10 flag helper bit,
 * mode-11 argument, mode-12 seed and kind literals, and its mode-13 flag clear,
 * so it supplies shape evidence only. A scan of the extracted payloads under
 * out/binaries found only this target's own copy of the 0x224-byte span, so no
 * byte-identical sibling exists and the clone lever does not apply.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryMode(void) {
  switch (fairyProgress) {
  case 0:
    if (querySharedSelector(6) != 0) {
      fairyProgress = 10;
      break;
    }
    fairyProgress = 1;
    break;
  case 1:
    {
      u8* phase;

      phase = &D_80143BB0;
      if (*phase == 2) {
        break;
      }
      startFrontendAction(0x83);
      *phase = 2;
      fairyProgress = 2;
    }
    break;
  case 2:
    if (D_80143BB0 == 2) {
      break;
    }
    uiMode = 0;
    fairyProgress = 0;
    fairySlotIndexState = 0;
    releaseFrontendOverlay();
    break;
  case 10:
    {
      u8* phase;

      setSharedFlagBit(D_8014686C, 0x2E);
      phase = &D_80143BB0;
      if (*phase == 2) {
        break;
      }
      startFrontendAction(0x82);
      *phase = 2;
      func_8015B5F4(&exeFlagBank, 0x29);
      fairyProgress = 11;
    }
    break;
  case 11:
    if (D_80143BB0 == 2) {
      break;
    }
    func_801BE1B0(0);
    fairyProgress = 12;
    break;
  case 12:
    if (D_80146867 != 0x28) {
      break;
    }
    if (fairySlotIndexState == 0) {
      func_8019FA28(0x88, 0x330000, 0x470000, 0x81);
    } else {
      func_8019FA28(0x88, 0x80000, 0x220000, 0x82);
    }
    fairyProgress = 13;
    break;
  case 13:
    if (D_80146867 != 0) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    fairySlotIndexState = 0;
    clearSharedFlagBit(D_8014686C, 0x2E);
    break;
  }
}
