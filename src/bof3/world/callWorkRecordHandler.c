#include "bof3/world/area03004_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @behavior dispatches the scratch work-record index at offset 1 through the handler
 * table at 0x801E1F44 while the record published at the scratchpad cursor is the
 * shared record at 0x80144124 or the shared mode byte has already reached four;
 * otherwise it runs the shared stateClearWorkHead helper.
 * @source 0x801D35CC
 * @status exact
 * @match 100.00
 * @residual none
 */
void callWorkRecordHandler(void) {
  if ((scratchpadWorkPointer != sharedWorkRecordTable) && (selectionMode < 4u)) {
    stateClearWorkHead();
  } else {
    panelMessageHandlerTable[scratchpadWorkPointer[1u]]();
  }
}
