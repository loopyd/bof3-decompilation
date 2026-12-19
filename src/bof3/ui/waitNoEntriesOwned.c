#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D2A4C
 * @behavior when the phase byte D_80143BB0 is not 2, switches modeIndex to 4
 *           and clears the handler index handlerIndexState as soon as one of the
 *           D_80146254 0x140-byte-stride records at characterIndexTable selects a
 *           164-byte record whose owner byte in masterRecordOwnerTable equals
 *           masterIndex; only when no visible record belongs to the selected
 *           master does it start that master's +9 action through
 *           startFrontendAction, write the phase byte as 2 and advance the handler
 *           index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void waitNoEntriesOwned(void) {
  s32 index;

  if (D_80143BB0 == 2) {
    return;
  }
  for (index = 0; index < D_80146254; index++) {
    s32 offset;
    s32 record_offset;

    offset = index * 0x140;
    record_offset = characterIndexTable[offset] * 164;
    if (masterRecordOwnerTable[record_offset] == masterIndex) {
      break;
    }
  }
  if (index < D_80146254) {
    modeIndex = 4;
    handlerIndexState = 0;
    return;
  }
  startFrontendAction((s16)(masterActionBaseTable[masterIndex] + 9));
  D_80143BB0 = 2;
  handlerIndexState = handlerIndexState + 1;
}
