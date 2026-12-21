#include "bof3/bof3.h"

/* Shared published work-pointer cell: retain each original handoff and reload. */
extern u8* volatile D_1F800044; /* @source 0x1F800044 @kind data */
extern u8 workRecordTable[]; /* @source 0x80146888 */
extern s32 scenarioBandBoundTable; /* @source 0x801468BC */
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 */
extern u8* publishedWorkRecordState; /* @source 0x80146250 */
extern u8 D_80146875;

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F34DC
 * @behavior Work-state handler: saves the work pointer published at scratchpad
 * pointer slot 0x1F800044, reads the current work-record coordinate word
 * 0x801468BC, publishes the work record at 0x80146888 into the slot, publishes
 * the shared position object 0x80145E90 at 0x80146250 and stores the signed gap
 * sharedPositionXState - 0x801468BC into the saved record's coordinate word at offset
 * 0x34, so the record is re-aimed from its stored coordinate to the shared
 * coordinate published at 0x80145EC4. It then restores the saved pointer,
 * briefly republishes 0x80145E90 and restores the saved pointer again; all
 * three stores go through the volatile slot so each one survives, and the
 * pointer stays restored on exit. Finally it selects the shared sub-state byte
 * 0x80146875 = 0x1E and invokes the shared reset helper stateClearWorkHead through a
 * 24-byte frame that homes $ra at +0x10. Word 23 of the state-byte-1 handler
 * table D_801F5744, which the dispatcher at 0x801F2C04 indexes, holds this
 * address, so it is that table's work-state 0x17 handler; the neighbouring
 * same-frame handler at 0x801F3440 selects the same 0x1E sub-state from the
 * same table run. Takes no arguments and returns nothing.
 * @status partial
 * @match 87.88
 * @residual Size 132->132 and the same 24-byte frame. The saved pointer is in
 * $a0 and the position object in $v1, as in the original. Scheduling differs:
 * the $ra save and position-address setup occur early, and the 0x1E constant
 * is loaded after the first saved-pointer restore rather than before it.
 */
void stateCoordinateGapSelect(void) {
  u8* saved;
  s32 current;

  saved = D_1F800044;
  current = scenarioBandBoundTable;
  D_1F800044 = workRecordTable;
  do {
    publishedWorkRecordState = partyWorkRecordTable;
    FIELD_REF(s32, saved, 0x34) = sharedPositionXState - current;
  } while (0);
  D_1F800044 = saved;
  D_1F800044 = partyWorkRecordTable;
  D_1F800044 = saved;
  D_80146875 = 0x1E;
  stateClearWorkHead();
}
