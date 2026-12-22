#include "bof3/bof3.h"

/* Shared front-end progress byte this overlay steps. The dispatch reads it
 * with lb, so it is declared signed here while every arm stores it with a
 * plain byte store.
 * @source 0x801448EC @kind data
 */
extern s8 fairyProgress; /* @source 0x801448EC */

/* Shared front-end entry byte cleared beside the progress byte. */
/* @source 0x801448EB @kind data */
extern u8 uiMode; /* @source 0x801448EB */

/* Shared phase byte and halfword the entry arms wait on. */
/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80143C40 @kind data */
extern u16 frontModeGateState; /* @source 0x80143C40 */

/* Shared front-side byte that gates the first arm. */
/* @source 0x80143F03 @kind data */
extern u8 frontSideRouteState;

/* Shared flag byte that gates the mode-0xB arm. */
/* @source 0x80145FBB @kind data */
extern u8 workRecordKindTable; /* @source 0x80145FBB */

/* Shared main-RAM flag bank the mode-3 arm clears bit 0x74 of. */
/* @source 0x80144F28 @kind data */
extern u8 exeFlagBank; /* @source 0x80144F28 */

/* Shared front-end helpers of the main executable, outside this payload; this
 * target's generated undefined_funcs_auto.txt binds their addresses. */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
void queueFrontendCue(u16 arg0);
void func_801C16B8(void);
void startFrontendAction(s32 action_id); /* @source 0x80150224 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void setSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B580 */
void func_801BE1B0(u32 arg0);

/* @source 0x801F3B4C
 * @behavior Steps the shared front-end progress byte 0x801448EC through this
 *           overlay's 22-slot jump table at 0x801F2C04. Modes 0, 1, 2, 3, 10,
 *           20 and 21 have bodies and every other slot returns untouched.
 *           Mode 0 runs setFrontLocalMode(8) and advances to 1 when the shared
 *           front-side byte 0x80143F03 reads 3, and otherwise runs the shared
 *           release helper releaseFrontendOverlay and clears uiMode and the mode
 *           byte. Mode 1, while the shared halfword 0x80143C40 reads zero,
 *           queues cue 0x202 through queueFrontendCue, runs func_801C16B8,
 *           requests local mode 9 through setFrontLocalMode and advances to 2.
 *           Mode 2, while that halfword reads zero, requests area action 1
 *           through startFrontendAction, latches the shared phase byte 0x80143BB0 to
 *           2 and advances to 3. Mode 3, while that phase byte differs from 2,
 *           releases the overlay, clears flag 0x74 of the shared flag bank
 *           0x80144F28 through setSharedFlagBit and clears uiMode and the mode
 *           byte. Mode 10, while the shared byte 0x80145FBB reads zero,
 *           releases the overlay, runs func_801BE1B0(0) and clears that byte
 *           pair. Mode 20 requests action 2, latches the phase byte to 2 and
 *           advances to 21. Mode 21, while the phase byte differs from 2,
 *           releases the overlay and clears the byte pair. Takes no arguments
 *           and returns nothing; the 0x18-byte frame only keeps $ra at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape evidence: the switch form, shared progress/entry pair stores, phase
 * and flag gates, and the entry/release helper call order follow the exact
 * dispatchers dispatchEntryMode and dispatchEntryMode3 of neighbouring areas,
 * which are relocation- and value-different and supply shape only.
 */
void dispatchEntryStages(void) {
  switch (fairyProgress) {
  case 0:
    if (frontSideRouteState == 3) {
      setFrontLocalMode(8);
      fairyProgress = 1;
    } else {
      releaseFrontendOverlay();
      uiMode = 0;
      fairyProgress = 0;
    }
    break;
  case 1:
    if (frontModeGateState != 0) {
      break;
    }
    queueFrontendCue(0x202);
    func_801C16B8();
    setFrontLocalMode(9);
    fairyProgress = 2;
    break;
  case 2:
    if (frontModeGateState != 0) {
      break;
    }
    startFrontendAction(1);
    D_80143BB0 = 2;
    fairyProgress = 3;
    break;
  case 3:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    setSharedFlagBit(&exeFlagBank, 0x74);
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 10:
    if (workRecordKindTable != 0) {
      break;
    }
    releaseFrontendOverlay();
    func_801BE1B0(0);
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 20:
    startFrontendAction(2);
    D_80143BB0 = 2;
    fairyProgress = 21;
    break;
  case 21:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    break;
  }
}
