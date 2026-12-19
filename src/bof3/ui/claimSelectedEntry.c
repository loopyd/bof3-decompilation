#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D2CA4
 * @behavior when the alternateEntryState byte is set, starts the selected master's +4
 *           action through startFrontendAction, writes the phase byte D_80143BB0 as 2,
 *           sets modeIndex to 6 and clears the handler index handlerIndexState;
 *           otherwise copies the first five bytes of the record selected by the
 *           entryCursorStepState step through characterIndexTable into the itemNameStrings work buffer
 *           and clears its terminator, sets that record's owner byte masterRecordOwnerTable
 *           to masterIndex, copies that record's own byte +6 into record offset
 *           0x84, copies the six per-master bytes masterClaimFieldTable[masterIndex*6 .. +5]
 *           into record offsets 0x85..0x8A, then starts the selected master's
 *           +0xA action through startFrontendAction, writes the phase byte as 2 and
 *           advances the handler index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimSelectedEntry(void) {
  s32 index;
  s32 offset;
  s32 record_offset;
  u8* master;
  s32 cell;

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
  master = &masterIndex;
  masterRecordOwnerTable[record_offset] = *master;
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  characterRecordTable[record_offset + 0x84] = characterRecordTable[record_offset + 6];
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  cell = *master * 6;
  characterRecordTable[record_offset + 0x85] = masterClaimFieldTable[cell];
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  cell = *master * 6;
  characterRecordTable[record_offset + 0x86] = masterClaimFieldTable[cell + 1];
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  cell = *master * 6;
  characterRecordTable[record_offset + 0x87] = masterClaimFieldTable[cell + 2];
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  cell = *master * 6;
  characterRecordTable[record_offset + 0x88] = masterClaimFieldTable[cell + 3];
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  cell = *master * 6;
  characterRecordTable[record_offset + 0x89] = masterClaimFieldTable[cell + 4];
  offset = entryCursorStepState * 0x140;
  record_offset = characterIndexTable[offset] * 164;
  cell = *master * 6;
  characterRecordTable[record_offset + 0x8A] = masterClaimFieldTable[cell + 5];
  startFrontendAction((s16)(masterActionBaseTable[*master] + 0xA));
  D_80143BB0 = 2;
  handlerIndexState = handlerIndexState + 1;
}
