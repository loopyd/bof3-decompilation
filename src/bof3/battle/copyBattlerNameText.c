#include "bof3/battle/battle03_internal.h"

/* @behavior copies the selected local battler's name into text substitution slot
 * 0, taking at most five source bytes and appending a NUL terminator.
 * @source 0x801DE9A8
 * @status exact
 * @match 100.00
 * @residual none
 */
void copyBattlerNameText(u32 arg0) {
  copyBoundedString(itemNameStrings,
                (void*)&characterRecordTable[fieldRecordIndexTable[
                    partyWorkRecordTable[arg0 & 0xffu].unk_79]],
                5u);
}
