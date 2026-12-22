#include "bof3/bof3.h"

/* Shared front-end state-entry progress byte of the main executable. Other
 * world and scenario overlays drive the same byte through their own startup
 * sequences; this body reads it with lb and dispatches its four states. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared front-end mode byte the sequence waits on. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Shared gate halfword the release state waits to clear. */
extern u16 frontModeGate; /* @source 0x80143C40 @kind data */

/* Shared effect tint byte the context-request state arms with 0xFE. */
extern u8 frontRequestKindState; /* @source 0x80143F1D @kind data */

/* Shared front-end selector byte cleared together with the progress byte. */
extern u8 uiMode; /* @source 0x801448EB @kind data */

/* Shared effect bank byte the third state arms with 0x1F. */
extern u8 D_8014832E; /* @source 0x8014832E @kind data */

/* Shared counter byte cleared by the release state. */
extern u8 D_80146867; /* @source 0x80146867 @kind data */

/* Shared main-executable helpers of the release sequence. */
void setSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B580 */
void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
void startFrontendAction(s32 action_id); /* @source 0x80150224 */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */

/* @source 0x801F38DC
 * @behavior Four-state front-end startup sequence of this overlay keyed by the
 *           shared progress byte fairyProgress. State 0 returns while the shared
 *           mode byte D_80143BB0 reads 2; otherwise it raises flag 0x72 of the
 *           main-executable flag bank reached 0x63C bytes past that progress
 *           byte, requests front selector context seed 0x25 with context words
 *           0x2C8000 and 0x270000 and kind 1, arms the shared effect byte
 *           frontRequestKindState with 0xFE and advances the progress byte by one. State 1
 *           returns while D_80143BB0 is nonzero; otherwise it runs helper
 *           0x80150224 with 0xB5, parks D_80143BB0 at 2 and advances. State 2
 *           returns while D_80143BB0 still reads 2; otherwise it selects local
 *           mode 1 through 0x8014ECAC, arms the shared effect bank byte
 *           D_8014832E with 0x1F and advances. State 3 returns while the shared
 *           gate halfword frontModeGate is nonzero; once it clears it runs the
 *           front-end release helper 0x8015C058 and zeroes uiMode,
 *           fairyProgress and D_80146867 in that order. Takes no arguments and
 *           returns nothing; its 0x20-byte frame saves $ra, $s0 and $s1, with
 *           $s0 holding the progress-byte address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFrontendSequence(
    void) {
  s8* state;
  u8* mode;

  state = &fairyProgress;
  switch (*state) {
  case 0:
    if (D_80143BB0 != 2) {
      setSharedFlagBit((u8*)state + 0x63C, 0x72);
      func_8019FA28(0x25, 0x2C8000, 0x270000, 1);
      frontRequestKindState = 0xFE;
      *state = *state + 1;
    }
    break;
  case 1:
    mode = &D_80143BB0;
    if (*mode == 0) {
      startFrontendAction(0xB5);
      *mode = 2;
      *state = *state + 1;
    }
    break;
  case 2:
    if (D_80143BB0 != 2) {
      setFrontLocalMode(1);
      D_8014832E = 0x1F;
      *state = *state + 1;
    }
    break;
  case 3:
    if (frontModeGate == 0) {
      releaseFrontendOverlay();
      uiMode = 0;
      *state = 0;
      D_80146867 = 0;
    }
    break;
  }
}
