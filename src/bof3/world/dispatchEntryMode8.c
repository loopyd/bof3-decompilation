#include "bof3/bof3.h"

/* Shared front-end mode byte this overlay steps. The dispatch reads it with lb,
 * so it is declared signed here while every arm stores it with a plain byte
 * store. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared flag byte and phase halfword the entry arms wait on. */
extern u8 D_80143BB0;  /* @source 0x80143BB0 @kind data */
extern u16 frontModeGateState; /* @source 0x80143C40 @kind data */

/* Shared selector byte the record step clears and the shared flag byte the
 * release arms zero. */
extern u8 frontSelectionState; /* @source 0x80145029 @kind data */
extern u8 D_8014832E; /* @source 0x8014832E @kind data */

extern u8 uiMode; /* @source 0x801448EB @kind data */

/* Shared main-RAM flag bank the release steps clear bits of. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Shared front state the record step resets. */
extern u16 D_80144F54; /* @source 0x80144F54 @kind data */
extern u8 sharedFrontFlagState;  /* @source 0x80146871 @kind data */
extern u8 D_80146880;  /* @source 0x80146880 @kind data */
extern u8 D_80146881;  /* @source 0x80146881 @kind data */

/* Shared front selector bundle the release steps request. */
extern u16 D_80145048; /* @source 0x80145048 @kind data */
extern u32 D_80145040; /* @source 0x80145040 @kind data */
extern u32 D_80145044; /* @source 0x80145044 @kind data */
extern u8 D_8014504A;  /* @source 0x8014504A @kind data */
extern u16 D_8014625A; /* @source 0x8014625A @kind data */

void startFrontendAction(s32 action_id); /* @source 0x80150224 */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void func_80161D20(s32 arg0);
void func_801636A0(u32 arg0, u32 arg1);
u32 func_80163EA0(void);
void setSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B580 */
void clearSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
void stateFieldFillRecords(void);

/* @source 0x801F2E98
 * @behavior Steps the shared front-end mode byte 0x801448EC through this
 *           overlay area-entry sequence, selecting the arm from the 31-slot
 *           jump table the payload keeps at 0x801F2C04. Modes 0, 2, 3, 4, 10,
 *           20 and 30 have bodies and every other slot returns untouched.
 *           Mode 0 requests the area action 0x6D through startFrontendAction, latches
 *           the shared phase byte 0x80143BB0 to 2 and advances the mode to 1.
 *           Mode 2 waits until that phase byte differs from 2, sets the shared
 *           front-end mode to 0 through setFrontLocalMode and advances to 3. Mode 3
 *           waits until the shared halfword 0x80143C40 reads zero, clears the
 *           byte 0x8014832E, passes the shared byte 0x80145029 to the shared
 *           helper 0x80161D20, fills the overlay field records through
 *           stateFieldFillRecords, re-arms the shared frame timer through
 *           0x801636A0 with the pair 0 and 1, and advances to 4. Mode 4 waits
 *           for the shared predicate 0x80163EA0, raises bit 0x82 of the shared
 *           bank 0x80144F28 through 0x8015B580, stamps the shared front
 *           halfword 0x80144F54 with 0x1E0, clears the bytes 0x80146880 and
 *           0x80146881, advances the mode to 10 and clears bit 0 of the state
 *           byte 0x80146871. Mode 10 releases the overlay through 0x8015C058,
 *           requests the front selector context from the halfword 0x80145048
 *           with 0x80145040 and 0x80145044 as kind 4 through 0x8019FA28, clears
 *           the byte 0x8014504A, raises bit 0x40 of the halfword 0x8014625A,
 *           clears flag 0x77 of the shared bank through 0x8015B5A8 and drops
 *           the shared flag byte 0x801448EB and the mode byte to zero. Mode 20
 *           only releases the overlay and clears that pair. Mode 30 does the
 *           same release and bank clear, requests the context 0x96 with
 *           0x180000 and 0x300000 as kind 1, clears the byte 0x8014504A, raises
 *           bit 0x40 of the halfword 0x8014625A, clears the shared flag and
 *           mode bytes and clears bit 0 of the state byte 0x80146871.
 *           Both release arms reach the shared flag bank 0x80144F28 through a
 *           pointer to the neighbouring bundle cells, which the original also
 *           uses to compute the bank base: mode 10 keeps the address of the
 *           selector halfword 0x80145048 live across the context call in $s0
 *           and subtracts 0x120 from it, mode 30 does the same with the flag
 *           byte 0x8014504A and 0x122, so the base is one register add and not
 *           a second symbol materialisation.
 *
 * Name evidence: this body is the same area-entry mode dispatcher as the
 * reviewed exact sibling dispatchEntryMode at emi/world04/area191/13
 * 0x801F33C8; both switch the shared front-end mode byte fairyProgress through
 * the 31-slot table at 0x801F2C04 with the same mode set and the same shared
 * cells and helpers. Mode 4 differs: this span stamps D_80144F54 with 0x1E0
 * and clears bit 0 of sharedFrontFlagState where the sibling increments D_80144F56,
 * clears D_80144F54 and sets bit 0.
 *
 * Shape notes from the original bytes: an exact-span scan of the extracted
 * payloads under out/binaries found only this range for the 0x280-byte body,
 * so the clone lever is ineligible. The nearest shape donor is
 * emi/world04/area191/13 0x801F33C8, which matches this span word for word
 * outside the shorter mode 4 arm and the relative branch, in-payload jump and
 * in-payload call displacements, so this file copies that sibling's statement
 * order and writes this span's own mode 4 statements from the original bytes.
 * The range has its own prologue and `jr $ra` epilogue at the payload's
 * declared boundaries (664 through 1304), so the data and carve levers are
 * ineligible. The reviewed switch table placement at 0x801F2C04 (0x7C bytes)
 * is declared through the matching section-placement row in this target's
 * manifest.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryMode(void) {
  switch (fairyProgress) {
  case 0:
    startFrontendAction(0x6D);
    D_80143BB0 = 2;
    fairyProgress = 1;
    break;
  case 2:
    if (D_80143BB0 == 2) {
      break;
    }
    setFrontLocalMode(0);
    fairyProgress = 3;
    break;
  case 3:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    func_80161D20(frontSelectionState);
    stateFieldFillRecords();
    func_801636A0(0, 1);
    fairyProgress = 4;
    break;
  case 4:
    if ((u8)func_80163EA0() == 0) {
      break;
    }
    setSharedFlagBit(&exeFlagBank, 0x82);
    {
      u8* state;

      state = &sharedFrontFlagState;
      D_80144F54 = 0x1E0;
      D_80146880 = 0;
      D_80146881 = 0;
      fairyProgress = 10;
      *state &= 0xFE;
    }
    break;
  case 10:
    {
      u16* selector;

      if (D_80143BB0 == 2) {
        break;
      }
      releaseFrontendOverlay();
      selector = &D_80145048;
      resolveFrontSelection(*selector, D_80145040, D_80145044, 4);
      D_8014504A = 0;
      D_8014625A |= 0x40;
      clearSharedFlagBit((u8*)selector - 0x120, 0x77);
      uiMode = 0;
      fairyProgress = 0;
    }
    break;
  case 20:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 30:
    {
      u8* flag;
      u8* state;

      if (D_80143BB0 == 2) {
        break;
      }
      releaseFrontendOverlay();
      resolveFrontSelection(0x96, 0x180000, 0x300000, 1);
      flag = &D_8014504A;
      D_8014625A |= 0x40;
      *flag = 0;
      clearSharedFlagBit(flag - 0x122, 0x77);
      state = &sharedFrontFlagState;
      uiMode = 0;
      fairyProgress = 0;
      *state &= 0xFE;
    }
    break;
  }
}
