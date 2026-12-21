#include "bof3/ui/game00_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);
extern void clearSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */

/* @behavior Decrements the scratch work-area countdown byte at 0x09 while it is
 *           nonzero; once the countdown has already reached zero it clears bit
 *           0x1C of the shared main-RAM flag bank at 0x80144F28 through the
 *           shared bit-clear service clearSharedFlagBit and then clears the work-area
 *           flags through stateClearWorkHead.
 * @source 0x8019AB5C
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlagsCountdownExpires(void) {
  struct GameWorkArea* work;
  u8 count;

  work = g_game_work;
  count = work->pad_09[0];
  if (count == 0) {
    clearSharedFlagBit(&exeFlagBank, 0x1C);
    stateClearWorkHead();
  } else {
    work->pad_09[0] = count - 1;
  }
}
