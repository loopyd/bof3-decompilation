#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D3390
 * @behavior when the alternateEntryState byte is set, starts the selected master's +4
 *           action through startFrontendAction, writes the phase byte D_80143BB0 as 2,
 *           sets modeIndex to 6 and clears the handler index handlerIndexState;
 *           otherwise copies the first five bytes of the record selected by the
 *           entryCursorStepState step through characterIndexTable into the itemNameStrings work buffer
 *           and clears its terminator, sets that record's owner byte masterRecordOwnerTable
 *           to 0xFF and clears the seven bytes at record offsets 0x84..0x8A,
 *           then starts the selected master's +0xC action through startFrontendAction,
 *           writes the phase byte as 2 and advances the handler index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void releaseSelectedEntry(void) {
  s32 index;
  s32 offset;
  s32 record_offset;

  if (alternateEntryState != 0) {
    startFrontendAction((s16)(masterActionBaseTable[masterIndex] + 4));
    D_80143BB0 = 2;
    modeIndex = 6;
    handlerIndexState = 0;
    return;
  }
  for (index = 0; index < 5; index++) {
    u8* source;

    offset = entryCursorStepState * 0x140;
    source = characterRecordTable + (characterIndexTable[offset] * 164);
    itemNameStrings[index] = source[index];
  }
  itemNameStrings[5] = 0;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  masterRecordOwnerTable[record_offset] = 0xFF;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x84] = 0;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x85] = 0;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x86] = 0;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x87] = 0;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x88] = 0;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x89] = 0;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x8A] = 0;
  startFrontendAction((s16)(masterActionBaseTable[masterIndex] + 0xC));
  D_80143BB0 = 2;
  handlerIndexState = handlerIndexState + 1;
}
