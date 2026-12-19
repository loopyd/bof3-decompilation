#include "bof3/bof3.h"

void queueBlockElementsSize(
    u8 arg0);

/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x80148210 @kind unknown */
extern u16* workCounterRecordState;

/* @source 0x801F4F0C
 * @behavior Overlay gate: when the shared mode byte at 0x80143BB0 equals 5
 *           (`lbu`/`li 5`/`bne`) the handler at 0x801F55F0 runs with 0
 *           (`addu a0,zero,zero` in the `jal` delay slot) and jumps to the
 *           epilogue. Every other value loads the record published through the
 *           global pointer cell 0x80148210 (`lw v1,%lo(workCounterRecordState)`) and
 *           subtracts 2 from its +0x0A halfword (`lhu`/`addiu -2`/`sh`), with
 *           the record address rematerialised once and the halfword read and
 *           written back through that same register. Takes no arguments and
 *           returns nothing; the roles of the record and of the callee stay
 *           anchored to their addresses.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateGateRecordDecrement(void) {
  if (D_80143BB0 == 5) {
    queueBlockElementsSize(0);
  } else {
    workCounterRecordState[5] -= 2;
  }
}
