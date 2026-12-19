#include "bof3/battle/battle03_internal.h"

/* @source 0x801E9390
 * @behavior Ages the seven per-actor countdown bytes at 0x801462FC: for each
 * index below seven, when the selected-actor byte 0x801462F4 equals that index
 * the countdown is raised by two while it is below eight, otherwise it is
 * lowered by two while it is non-zero; afterwards forwards the two signed panel
 * halfwords +4/+6 of the object at 0x80148648 to drawBattlerCountdownEntries.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAgeActorCountdowns(void) {
  u8 index = 0u;
  u8* selected = &selectedActorIndexState;

  do {
    if (*selected == index) {
      if (actorCountdownTable[index] < 8u) {
        actorCountdownTable[index] = actorCountdownTable[index] + 2u;
      }
    } else if (actorCountdownTable[index] != 0u) {
      actorCountdownTable[index] = actorCountdownTable[index] - 2u;
    }
    index += 1u;
  } while (index < 7u);

  drawBattlerCountdownEntries(*(s16*)&((u8*)battlePanelRoot)[4], *(s16*)&((u8*)battlePanelRoot)[6]);
}
