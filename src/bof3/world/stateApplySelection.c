#include "bof3/bof3.h"

/* Shared active-work resource selector of the resident executable. It takes the
 * resource id formed from the masked work level and bit 0x08 and returns
 * nothing. */
extern void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* Shared work-record arming helper of the resident executable. It takes the
 * record published through 0x80148210 and the selected work level byte and
 * returns nothing. */
extern void armFrontendRecord(u8* record, u8 level); /* @source 0x801ABBA8 */

/* Pointer cell of the shared work record armed by this handler. The cells at
 * +0, +4 and +7 are handled as unsigned bytes. */
extern u8* workCounterRecordState; /* @source 0x80148210 @kind data */

/* Scratchpad pointer cell holding the work record whose bytes +7 and +8 this
 * handler reads and updates. Every access re-loads the pointer from its fixed
 * cell, so the source keeps the named symbol form. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* @source 0x801F33E0
 * @behavior Step handler that arms the shared work record at 0x80148210 and
 *           reselects the scratchpad work level. It stores 1 into shared record
 *           byte +4, masks work byte +8 to three bits as the level, raises bit
 *           0x40 of shared record byte +0, raises bit 0x08 of work byte +7 and
 *           requests level | 8 through selectActiveWorkSequence. It then stores 2 into
 *           shared record byte +7, selects 3 when the saved work level equals
 *           7 and 7 otherwise, arms the shared record through armFrontendRecord
 *           with that selection in each selection arm, and writes the
 *           selection back to work byte +8. Takes no arguments and returns
 *           nothing; the 0x18-byte frame saves only the return address and the
 *           callee-saved register holding the saved level and its replacement
 *           selection. The sibling body at 0x801F3450 of emi/world02/area095/13
 *           is byte-identical except for the internal jump target word, which
 *           differs by that sibling's 0x70 address delta, so it supplied the
 *           statement shape and name stateApplySelection as shape evidence,
 *           not clone proof.
 *
 * Representation notes: a direct seed that updated the shared record byte +0
 * before reading the work level and made one arming call after the branch
 * measured 35 of 51 instructions and 188 bytes; reading the work level before
 * the shared record byte +0 update and placing the arming call inside each
 * selection arm measured the original 51 of 51 instructions and 204 bytes. A
 * literal-argument call spelling measured the same exact 51 of 51 and 204.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateApplySelection(void) {
  u8 level;

  workCounterRecordState[4] = 1;
  level = D_1F800044[8] & 7;
  workCounterRecordState[0] |= 0x40;
  D_1F800044[7] |= 8;
  selectActiveWorkSequence(level | 8);
  workCounterRecordState[7] = 2;
  if (level == 7) {
    level = 3;
    armFrontendRecord(workCounterRecordState, level);
  } else {
    level = 7;
    armFrontendRecord(workCounterRecordState, level);
  }
  D_1F800044[8] = level;
}
