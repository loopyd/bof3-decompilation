#include "bof3/battle/battle03_internal.h"
/* @source 0x801E925C
 * @behavior increments byte three of one fixed battle-state object.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceTaskState(void) {
  *(u8*)(((u8*)battlePanelRoot) + 3) += 1;
}
