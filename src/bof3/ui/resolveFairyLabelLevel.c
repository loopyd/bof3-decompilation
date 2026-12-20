#include "bof3/ui/commu00_internal.h"

/* @source 0x801F205C
 * @behavior Reads the high nibble of the fairy slot's stride-8 active-record
 * state byte to pick the local 6-byte label record. While that record's gate
 * word is clear it selects the record's first label and, for level 0 only,
 * resets the fairy progress byte to 2 instead of advancing it. While the gate
 * word is set it copies the record's twelve-byte item name through the local
 * label helper, clears that record's state bytes when the helper reports the
 * record as consumed, selects one of the two record labels, and advances the
 * fairy progress byte. Every path starts the selected action through
 * startFrontendAction and latches the shared phase byte to 2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resolveFairyLabelLevel(void) {
  u8 *name;
  u8 *slot;
  s16 label;
  u8 state;
  u8 level;
  s32 i;

  state = fairyRecords[fairySlotIndex].unk_03;
  level = state >> 4;

  if (fairyLevelLabelTable[level].unk_04 == 0) {
    label = fairyLevelLabelTable[level].unk_00;
    if (level == 0) {
      fairyProgress[0] = 2;
    } else {
      fairyProgressScalarState += 1;
    }
  } else {
    name = getEquipRecordBase(state & 0xF,
                         fairyRecords[fairySlotIndex].record_state);
    for (i = 0; i < 12; i++) {
      itemNameStrings[i] = name[i];
    }
    slot = &fairySlotIndex;
    itemNameTerminator[0] = 0;
    if (addGroupedEntryQuantity(fairyRecords[*slot].unk_03 & 0xF,
                      fairyRecords[*slot].record_state,
                      (u8)fairyLevelLabelTable[level].unk_04, 0) != 0) {
      fairyRecords[*slot].record_state = 0;
      fairyRecords[*slot].unk_03 = 0;
      do {
        label = fairyLevelLabelTable[level].unk_00;
      } while (0);
    } else {
      label = fairyLevelLabelTable[level].unk_02;
    }
    fairyProgress[0] += 1;
  }

  startFrontendAction(label);
  D_80143BB0 = 2;
}
