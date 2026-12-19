#include "bof3/battle/battle03_internal.h"

/* @behavior Copies the five queued-slot handlers off 0x801D0EF4 to the stack and
 * dispatches the one selected by the current queued slot byte +0x01; when
 * scratch work flag bit 0 is set it then dispatches again on queued slot byte
 * +0x07: state 0 forwards slot byte +0x27 to renderRollDigitRun unless slot byte
 * +0x01 has reached 3, in which case it forwards the recomputed halfword +0x36,
 * the signed halfword +0x3A, byte +0x27 and halfword +0x60 to renderDecimalDigits,
 * while states 1..3 draw the icon strip at the signed slot halfwords +0x36/+0x3A
 * with delay 2, 1 and 0.
 * @source 0x801E5CA4
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS renderQueuedSlotEntry(void) {
  Battle03FiveDispatchTable table;

  table = queuedEntryHandlersTable;
  table.handlers[FIELD_REF(u8, queuedSlotState, 0x01u)]();

  if ((D_1F800044->flags_00 & 1u) == 0u) {
    return;
  }

  switch (FIELD_REF(u8, queuedSlotState, 0x07u)) {
  case 0: {
    Battle03QueuedSlot* slot;

    slot = queuedSlotState;
    if (FIELD_REF(u8, slot, 0x01u) < 3u) {
      renderRollDigitRun(FIELD_REF(u8, slot, 0x27u));
    } else {
      renderDecimalDigits((s16)(FIELD_REF(u16, slot, 0x36u) - 12),
                    FIELD_REF(s16, slot, 0x3au), FIELD_REF(u8, slot, 0x27u),
                    FIELD_REF(u16, slot, 0x60u));
    }
    break;
  }
  case 1: {
    Battle03QueuedSlot* slot;

    slot = queuedSlotState;
    renderIconCell(FIELD_REF(s16, slot, 0x36u), FIELD_REF(s16, slot, 0x3au),
                      FIELD_REF(u8, slot, 0x27u), 2);
    break;
  }
  case 2: {
    Battle03QueuedSlot* slot;

    slot = queuedSlotState;
    renderIconCell(FIELD_REF(s16, slot, 0x36u), FIELD_REF(s16, slot, 0x3au),
                      FIELD_REF(u8, slot, 0x27u), 1);
    break;
  }
  case 3: {
    Battle03QueuedSlot* slot;

    slot = queuedSlotState;
    renderIconCell(FIELD_REF(s16, slot, 0x36u), FIELD_REF(s16, slot, 0x3au),
                      FIELD_REF(u8, slot, 0x27u), 0);
    break;
  }
  case 4:
    break;
  }
}
