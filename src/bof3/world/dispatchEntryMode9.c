#include "bof3/bof3.h"

extern u8 fairyProgress; /* @source 0x801448EC @kind data */
extern u8 uiMode; /* @source 0x801448EB @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */
extern u8 D_80144EF8[]; /* @source 0x80144EF8 @kind data */
extern u8 D_8014504B; /* @source 0x8014504B @kind data */
extern u8 D_80144F57; /* @source 0x80144F57 @kind data */
extern u16 D_80144F54; /* @source 0x80144F54 @kind data */
extern u8 D_80144F56; /* @source 0x80144F56 @kind data */
extern u8 D_80146880; /* @source 0x80146880 @kind data */
extern u8 D_80146881; /* @source 0x80146881 @kind data */
extern u8 sharedFrontFlagState; /* @source 0x80146871 @kind data */
extern u16 D_8014625A; /* @source 0x8014625A @kind data */
extern u8 D_8014832E; /* @source 0x8014832E @kind data */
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

/* @source 0x801F2D0C
 * @behavior Steps the shared front-end entry byte fairyProgress through this
 *           overlay's 13-slot jump table at 0x801F2C04. The entry byte is read
 *           unsigned, 0xA is subtracted and the difference is sign-extended
 *           before the bound check, so the table covers the adjusted values
 *           0..12 (entry modes 0xA..0x16) and every out-of-range value returns
 *           untouched. Adjusted slot 0 (mode 0xA) requests action 0x2D through
 *           startFrontendAction, latches the shared phase byte D_80143BB0 to 2 and
 *           advances fairyProgress to 0xB. Slot 2 (mode 0xC) returns while
 *           D_80143BB0 reads 2; otherwise it runs releaseFrontendOverlay, requests the
 *           front selector context 0xBD with 0x17800000 and 0x0F000000 as kind
 *           0xA through func_8019FA28, sets D_8014504B to 0xA and D_80144F57 to
 *           0xF0, raises bit 0x40 of the shared flags halfword D_8014625A,
 *           clears D_80144F54, D_80144F56, D_80146880, D_80146881, uiMode
 *           and fairyProgress, and sets bit 0 of the state byte sharedFrontFlagState. Slot 4
 *           (mode 0xE) returns while D_80143BB0 reads 2; otherwise it runs
 *           releaseFrontendOverlay and clears uiMode and fairyProgress. Slot 10 (mode
 *           0x14) returns while D_80143BB0 is nonzero; otherwise it probes
 *           flag 3 of D_80144EF8 through testSharedFlagBit, requests action 0x25
 *           through startFrontendAction when the probe is nonzero or 0x20 otherwise,
 *           latches D_80143BB0 to 2 and advances fairyProgress to 0x15. Slot 11
 *           (mode 0x15) returns while D_80143BB0 reads 2; otherwise it runs
 *           func_801C16B8, arms func_801636A0(0, 1) and advances fairyProgress to
 *           0x16. Slot 12 (mode 0x16) polls func_80163EA0 and returns when its
 *           low byte is zero; otherwise it stamps g_ScenarioProgress with 1,
 *           runs func_80161B24(0x95, 0x64, 0x10) and setFrontLocalMode(1), sets
 *           D_8014832E to 0x1F, clears flags 3 and 0x8A of D_80144EF8 through
 *           clearSharedFlagBit, and clears uiMode and fairyProgress. Takes no
 *           arguments and returns nothing; the 0x18-byte frame keeps $ra at
 *           0x14 and $s0 at 0x10 for the D_80144EF8 address the last arm holds
 *           across two calls.
 *
 * Name evidence: the body is the shared front-end entry dispatcher of this
 *           overlay family, selected by the signed-adjusted entry byte
 *           fairyProgress and using the shared tuple bytes uiMode/fairyProgress
 *           and phase byte D_80143BB0 together with the shared helpers
 *           clearSharedFlagBit, releaseFrontendOverlay, func_8019FA28 and startFrontendAction that
 *           the accepted exact dispatchEntryMode siblings name. This overlay's
 *           case constants and helpers come from its own original bytes.
 *
 * Shape: transcribed from the original bytes at 0x801F2D0C in the statement
 *           order of the exact sibling dispatchEntryMode7 at 0x801F2EA0 in
 *           emi/world04/area193/13, which has this 13-slot table shape shifted
 *           to 23 slots; this span differs in its slot range, its passed
 *           constants and a missing exeFlagBank flag clear, so it is a shape
 *           donor rather than a byte-identical clone. The range is a complete
 *           function with its own 0x18-byte frame and jr $ra epilogue at the
 *           next declared start, so neither data nor carve applies, and the
 *           target's duplicate query is empty.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryMode(void) {
  s8 state;

  state = fairyProgress - 0xA;
  switch (state) {
  case 0:
    startFrontendAction(0x2D);
    D_80143BB0 = 2;
    fairyProgress = 0xB;
    break;
  case 2:
    {
      u8* state_byte;

      if (D_80143BB0 == 2) {
        break;
      }
      releaseFrontendOverlay();
      func_8019FA28(0xBD, 0x17800000, 0x0F000000, 0xA);
      D_8014504B = 0xA;
      D_80144F57 = 0xF0;
      D_8014625A |= 0x40;
      state_byte = &sharedFrontFlagState;
      D_80144F54 = 0;
      D_80144F56 = 0;
      D_80146880 = 0;
      D_80146881 = 0;
      uiMode = 0;
      fairyProgress = 0;
      *state_byte |= 1;
    }
    break;
  case 4:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 10:
    if (D_80143BB0 != 0) {
      break;
    }
    startFrontendAction(testSharedFlagBit((u32)D_80144EF8, 3) != 0 ? 0x25 : 0x20);
    D_80143BB0 = 2;
    fairyProgress = 0x15;
    break;
  case 11:
    if (D_80143BB0 == 2) {
      break;
    }
    func_801C16B8();
    func_801636A0(0, 1);
    fairyProgress = 0x16;
    break;
  case 12:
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
