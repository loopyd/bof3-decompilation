#include "bof3/bof3.h"

/* Shared published work-pointer cell: retain each original handoff and reload. */
extern u8* volatile D_1F800044; /* @source 0x1F800044 @kind data */
extern u8 workRecordTable[]; /* @source 0x80146888 */
extern s32 scenarioBandBoundTable; /* @source 0x801468BC */
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 */
extern u8* publishedWorkRecordState; /* @source 0x80146250 */
extern u8 scenarioWindowState; /* @source 0x80146865 */
extern u8 D_80146866;

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F35D4
 * @behavior Overlay step handler, entry 1 of the byte-1 handler table based at
 * 0x801F57A4 that the dispatcher 0x801F3560 indexes with the work record's byte
 * at +1. It first performs the shared work-record handoff: saves the scratchpad
 * work pointer published at pointer cell 0x1F800044, publishes the work record
 * base 0x80146888 there and the position record 0x80145E90 at the shared
 * pointer cell 0x80146250, compares the signed coordinate word 0x801468BC (the
 * record base's word at +0x34) against the shared signed limit word
 * 0x80145EC4, then restores the saved pointer, briefly republishes 0x80145E90
 * and restores the saved pointer again, so the saved record is current on exit.
 * When that coordinate word is not smaller than the limit it arms the saved
 * record's state byte at +0x01 with 0x16 (state 22). Next, when the shared mode
 * byte 0x80146866 reads 0x80, it re-reads the scratchpad pointer cell and arms
 * the published record's state byte with 0x17 (state 23). Finally it dispatches
 * on the shared area status byte 0x80146865: status 3 arms state 6, status 4
 * arms state 4, status 5 arms state 2, each through a fresh read of the
 * scratchpad pointer cell and one shared store of the selected state; status
 * 0xFF invokes the shared work-area reset helper stateClearWorkHead at
 * 0x80196070 without touching the state byte; any other status leaves both
 * untouched. Takes no arguments and returns nothing; the 0x18-byte frame holds
 * $ra at +0x10 across the helper call. Its complete span differs from the
 * same-target sibling selectStatusWorkState at 0x801F2C78 in the four absolute
 * jump words alone, each shifted by that span's own 0x95C address delta.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectStatusWorkState2(void) {
  u8* saved;
  s32 smaller;

  saved = D_1F800044;
  D_1F800044 = workRecordTable;
  smaller = scenarioBandBoundTable < sharedPositionXState;
  publishedWorkRecordState = partyWorkRecordTable;
  D_1F800044 = saved;
  D_1F800044 = partyWorkRecordTable;
  D_1F800044 = saved;
  if (!smaller) {
    saved[1] = 0x16;
  }
  if (D_80146866 == 0x80) {
    SPAD_PTR_SLOT(u8, 0x44)[1] = 0x17;
  }
  switch (scenarioWindowState) {
  case 0xFF:
    stateClearWorkHead();
    break;
  case 5:
    SPAD_PTR_SLOT(u8, 0x44)[1] = 2;
    break;
  case 4:
    SPAD_PTR_SLOT(u8, 0x44)[1] = 4;
    break;
  case 3:
    SPAD_PTR_SLOT(u8, 0x44)[1] = 6;
    break;
  }
}
