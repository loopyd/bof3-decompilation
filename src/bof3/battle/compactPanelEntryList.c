#include "bof3/battle/battle15_internal.h"

/* @source 0x8009CFEC
 * @behavior Compacts the local panel entry list: for each of the panelEntryCountState
 *   entries at localPanelEntryTable it searches the kept prefix for an entry whose
 *   0x118-byte owner record (localPanelRecordTable, selected by the entry's owner index)
 *   has the same kind byte and the same panel id, drops the entry when one is
 *   found, otherwise appends it to the kept prefix; the kept count is written
 *   back to panelEntryCountState and the kept entries are copied down over the list.
 * @status exact
 * @match 100.00
 * @residual none
 */
void compactPanelEntryList(void) {
  BattleLocalPanelEntry buf[8];
  u8 i;
  u8 j;
  u8 n = 0;
  u8 found = 0;

  for (i = 0; i < panelEntryCountState; i++) {
    for (j = 0; j < n; j++) {
      if (localPanelRecordTable[localPanelEntryTable[i].owner_index].kind ==
              localPanelRecordTable[buf[j].owner_index].kind &&
          localPanelEntryTable[i].panel_id == buf[j].panel_id) {
        found = 1;
        break;
      }
    }
    if (found == 0) {
      buf[n] = localPanelEntryTable[i];
      n++;
    }
    found = 0;
  }
  panelEntryCountState = n;
  for (i = 0; i < panelEntryCountState; i++) {
    localPanelEntryTable[i] = buf[i];
  }
}
