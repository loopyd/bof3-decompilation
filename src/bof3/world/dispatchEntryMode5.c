#include "bof3/bof3.h"

/* Shared front-end mode byte this overlay steps. The dispatch reads it with
 * lb, so the array base is read through a signed byte pointer while the
 * advance arm reloads it unsigned before incrementing. */
extern u8 fairyProgress[]; /* @source 0x801448EC @kind data */

/* Shared phase byte the advance arm latches to 2 and the release arm tests. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Shared state-entry tuple bytes the release arm clears. */
extern u8 uiMode; /* @source 0x801448EB @kind data */
extern u8 fairySlotIndexState; /* @source 0x801448ED @kind data */

/* Shared context seed compared with the local action table. */
extern u16 selectionContextSeedState; /* @source 0x80143F10 @kind data */

/* Local four-entry halfword action table at 0x801F67BC. */
extern u16 D_801F67BC[]; /* @source 0x801F67BC @kind table */

void startFrontendAction(s32 action_id); /* @source 0x80150224 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F2E1C
 * @behavior Steps the shared front-end mode byte 0x801448EC through this
 *           overlay's two-mode entry sequence. Mode 0 runs the shared
 *           front-end startup helper startFrontendSession, scans the four halfword
 *           action ids at 0x801F67BC for the entry equal to the shared context
 *           seed 0x80143F10, starts action (index + 1) through startFrontendAction,
 *           latches the shared phase byte 0x80143BB0 to 2 and increments the
 *           mode byte. Mode 1, while the phase byte no longer reads 2, runs the
 *           shared release helper releaseFrontendOverlay and clears the state-entry
 *           bytes 0x801448EB, 0x801448EC and 0x801448ED in that order. Every
 *           other mode value returns untouched. Takes no arguments and returns
 *           nothing; the 0x18-byte frame keeps ra and the mode-byte base.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryMode(void) {
  s32 index;

  switch (*(s8*)fairyProgress) {
  case 0:
    startFrontendSession();
    for (index = 0; index < 4; index++) {
      if (selectionContextSeedState == D_801F67BC[index]) {
        break;
      }
    }
    startFrontendAction((s16)(index + 1));
    D_80143BB0 = 2;
    fairyProgress[0] = fairyProgress[0] + 1;
    break;
  case 1:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress[0] = 0;
    fairySlotIndexState = 0;
    break;
  }
}
