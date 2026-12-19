#include "bof3/battle/battle15_internal.h"

/* @source 0x800A250C
 * @behavior Runs the selection-input pass stateRefreshFlagStatus, then, when the
 *   selection roll func_800A3B6C returns zero for (actingBattlerWorkIndex, damageTargetIndexState,
 *   0x80), applies the 0x8 input mask to the byte damageTargetIndexState through
 *   func_800A31E0.
 * @status exact
 * @match 100.00
 * @residual none
 */
/* The two pre-call argument reads use non-volatile views of the declared
 * volatile bytes: the volatile publication would place the 0x80 argument
 * constant before them, leaving a nop in the closing jal delay slot. The
 * post-call read keeps the volatile symbol so the byte is re-read after the
 * call rather than kept in a callee-saved register. */
void runPassApplyRoll(void) {
  stateRefreshFlagStatus();
  if ((u8)func_800A3B6C(*(u8 *)&actingBattlerWorkIndex, *(u8 *)&damageTargetIndexState, 0x80) == 0) {
    func_800A31E0(damageTargetIndexState, 8);
  }
}
