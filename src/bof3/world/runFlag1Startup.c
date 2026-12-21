#include "bof3/world/area02713_internal.h"
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void startFrontendSession(void); /* @source 0x8015C088 */

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind);

/* @source 0x801F37E4
 * @behavior Drives the shared front-end mode byte at 0x801448EC through this
 *           area's five-step startup. Mode 0 waits until the shared phase byte
 *           at 0x80143BB0 differs from 2, then runs the shared startFrontendSession
 *           helper, sets bit 1 at 0x80144F28 through
 *           setSharedFlagBit and advances the mode to 1. Mode 1 runs the shared
 *           func_801BE1B0(1) helper and advances to 2. Mode 2 waits for the
 *           shared counter byte at 0x80146867 to read 0x20, seeds the shared
 *           halfword at 0x801448EE with 0x10 and advances to 3. Mode 3 counts
 *           that halfword down and, once it reaches zero, requests the shared
 *           front selector context (0x1B, 0x4B0000, 0x380000, 0x8F) through
 *           resolveFrontSelection, advances to 4 and increments the counter byte. Mode
 *           4, when the counter byte reaches 0x31, clears it, releases the area
 *           through the shared releaseFrontendOverlay helper, clears bit 1 of the shared
 *           0x80144F28 block through clearSharedFlagBit and resets the shared flag
 *           0x801448EB together with the mode byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runFlag1Startup(void) {
  switch (fairyProgress) {
  case 0:
    if (D_80143BB0 == 2) {
      break;
    }
    startFrontendSession();
    setSharedFlagBit(&exeFlagBank, 1);
    fairyProgress = 1;
    break;
  case 1:
    func_801BE1B0(1);
    fairyProgress = 2;
    break;
  case 2:
    if (D_80146867 != 0x20) {
      break;
    }
    frontendCountdownState = 0x10;
    fairyProgress = 3;
    break;
  case 3:
    {
      u16* countdown = &frontendCountdownState;

      *countdown = *countdown - 1;
      if (*countdown != 0) {
        break;
      }
    }
    resolveFrontSelection(0x1B, 0x4B0000, 0x380000, 0x8F);
    fairyProgress = 4;
    {
      u8* counter = &D_80146867;

      *counter = *counter + 1;
    }
    break;
  case 4:
    {
      u8* counter = &D_80146867;

      if (*counter == 0x31) {
        *counter = 0;
        releaseFrontendOverlay();
        clearSharedFlagBit(&exeFlagBank, 1);
        uiMode = 0;
        fairyProgress = 0;
      }
    }
    break;
  }
}
