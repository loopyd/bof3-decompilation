#include "bof3/ui/shop00_internal.h"

/* @source 0x801D81B4
 * @behavior shop work-block step counter shared by the phase steps
 *           commitSlotRowFlag, rollbackSlotRowStep and retreatSlotRowStep: submits the
 *           texture row 0x1C at row 0x14 through drawEncodedTextAt, passing the
 *           value returned by resolveTextHandle(work byte + 0x63) as its fifth
 *           argument, then counts the shared frame timer phaseTimer down by
 *           one. When that countdown reaches zero, or the shared pad state
 *           GAME_FRONT_PAD_STATE is nonzero, it re-arms phaseTimer with 0x3C, advances
 *           the work byte by one and reports whether the advanced byte now
 *           equals the limit argument by returning 1, and otherwise reports 0;
 *           a countdown that is still running with a clear pad state leaves
 *           both cells untouched.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The timer is reached through a local pointer, as in the sibling
 * tickPhaseTimer: the original materializes the phaseTimer address once into
 * one register and uses that base for the countdown load, its store and the
 * re-arm store, so the re-arm constant is left in the two branch delay slots.
 */
u32 tickPhaseTimerAdvance(u8* arg0, u8 arg1) {
  volatile u8* timer;
  u8           value;

  drawEncodedTextAt(0x1C, 0x14, 0, 0xFF, resolveTextHandle(*arg0 + 0x63));
  timer = &phaseTimer;
  value = *timer - 1;
  *timer = value;
  if (value == 0 || GAME_FRONT_PAD_STATE != 0) {
    *timer = 0x3C;
    if (++*arg0 == arg1) {
      return 1;
    }
  }
  return 0;
}
