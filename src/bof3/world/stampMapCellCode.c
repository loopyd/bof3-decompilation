#include "bof3/world/area01613_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F4610
 * @behavior When the shared byte at `0x8014496D` is `9`, or bit `0` of the
 * shared byte at `0x80146871` is set, calls the shared `0x80196070` helper and
 * returns; otherwise calls the shared `0x8019A194` helper, requests resource
 * `0x205` through the shared `applyMainLookupRecord` helper, clears the scratch bytes at
 * offsets `0x48`, `0x24`, `0x2A` and `0x5D`..`0x5F`, then stamps `0xA0` into the
 * map byte at the column and row held by the four-byte record at `0x801F4DA0`
 * selected by the scratch byte at offset `0x0B` (`0x8014931C + row *
 * 0x80104000 + column`, the map base and width used by `readMapCellCode`), calls
 * the shared `selectActiveWorkSequence` helper with `0` and finally sets the mode byte at
 * offset `0x01` to `1`.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stampMapCellCode(void) {
  u8 index;

  if (stampGateRecordId == 9 || (sharedFrontFlagState & 1) != 0) {
    stateClearWorkHead();
    return;
  }

  queryWorldSlotIndex();
  applyMainLookupRecord(0x205);
  scratchpadWorkPointer->unk_48 = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x24u) = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x2Au) = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x5Du) = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x5Eu) = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x5Fu) = 0;

  index = scratchpadWorkPointer->unk_0b;
  *(u8*)(stampMapBase + mapCellOffsetTable[index][1] * stampRowStride +
         mapCellOffsetTable[index][0]) = 0xA0;

  selectActiveWorkSequence(0);
  FIELD_REF(u8, scratchpadWorkPointer, 0x01u) = 1;
}
