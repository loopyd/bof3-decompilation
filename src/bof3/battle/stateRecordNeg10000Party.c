#include "bof3/battle/battle15_internal.h"

/* @source 0x8009E98C
 * @behavior Reads the active battler index byte damageTargetIndexState and, for an index
 *   below 3 whose 0x140-stride party-record halfword at 0x80145F10 carries bit
 *   0x4000, stores -10000 in the halfword at byte +0x04 of the record pointed
 *   to by selectionRecordPointerState.record, advances the byte count at 0x801462F1 and clears
 *   that 0x4000 bit from the battler through stateClearStatusBits. An index below 3
 *   without the bit clears the record halfword to zero; indexes 3 and above
 *   leave the record and the count untouched.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRecordNeg10000Party(void) {
  u8* state;

  /* Non-volatile view: one address register serves both the guard read and the
   * reloaded call argument, and the cast below re-reads through it. */
  state = (u8*)&damageTargetIndexState;
  if (*state < 3) {
    if ((*(u16*)(partyStatusFlagsTable + *state * 0x140) & 0x4000) != 0) {
      selectionRecordPointerState.record[2] = -10000;
      /* Single-execution scope around the real counter update: its LOOP_END
       * note flushes the pending memory lists, which keeps the argument reload
       * after the 0x801462F1 store rather than in the counter load's delay
       * slot. Moving the bare increment back into the block loses that order. */
      do {
        partyCounter++;
      } while (0);
      stateClearStatusBits(*(volatile u8*)state, 0x4000);
    } else {
      selectionRecordPointerState.record[2] = 0;
    }
  }
}
