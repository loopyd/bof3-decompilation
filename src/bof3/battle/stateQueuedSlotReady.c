#include "bof3/battle/battle03_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */
extern void queueUnprojectedActiveWork(void); /* @source 0x8014D4E0 */

/* @behavior clears the current queued-slot bytes once the shared battle
 * readiness predicate reports ready, otherwise leaves the frame's remaining work
 * to the shared idle helper. Handler index 1 of the two-entry table dispatched by
 * dispatchFlaggedDisplayPair through scratch work byte +0x01.
 * @source 0x801E68EC
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateQueuedSlotReady(void) {
  if ((u8)advanceFrontWorkSequence() != 0u) {
    clearQueuedSlotState();
  } else {
    queueUnprojectedActiveWork();
  }
}
