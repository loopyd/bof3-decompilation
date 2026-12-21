#include "bof3/world/area03213_internal.h"
void submitBattleRecord(void* arg0); /* @source 0x80196718 */

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F35B4
 * @behavior Submits the 0x98-byte work record of 0x80146888 selected by byte
 *           0x03 of the scratch cursor record at 0x1F800044 through
 *           submitBattleRecord, submits the record selected by cursor byte 0x04 the
 *           same way, then runs the shared tick stateClearWorkHead.
 * @status exact
 * @match 100.00
 * @residual none
 */
void submitWorkRecordPair(void) {
  submitBattleRecord(&((World00Area032WorkRecord*)workRecordTable)[scratchpadWorkPointer[3]]);
  submitBattleRecord(&((World00Area032WorkRecord*)workRecordTable)[scratchpadWorkPointer[4]]);
  stateClearWorkHead();
}
