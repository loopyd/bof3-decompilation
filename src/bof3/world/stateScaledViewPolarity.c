#include "bof3/bof3.h"

/* Work record published through the scratchpad pointer cell at 0x1F800044. The
 * original loads the cell once for the +0x34 word read and the byte +0x08
 * level store, and re-reads it inside the arming branch for the level byte it
 * hands to the shared helper, because the stores through the loaded pointer
 * may alias the cell itself. The same cell is declared this way by the exact
 * World03 area144 lifts stateScaledViewBand and stateScaledViewMode.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Record published behind the pointer cell at 0x80148210. The original
 * re-reads the cell after storing byte +0x07, so the read-back test and the
 * arming call's record argument share that second load; this body reaches
 * only byte +0x07, so the byte view is declared here.
 * @source 0x80148210 @kind unknown
 */
extern u8* workCounterRecordState;

/* Shared main-executable helper that arms the published record for the level
 * byte passed as its second argument. The exact World01 area048 and World03
 * area144 lifts call the same helper.
 * @source 0x801ABBA8 @kind function
 */
extern void armFrontendRecord(u8* record, u8 level);

/* @source 0x801F2CEC
 * @behavior Overlay handler reached from the pointer run based at 0x801F42E0,
 *           whose sixth word at 0x801F42F4 holds this address, so it takes no
 *           arguments and returns nothing. It loads the work record published
 *           at the scratchpad pointer cell 0x1F800044, forms the signed
 *           difference between the fixed-point constant 0x1C8000 and the
 *           record's word at +0x34, and stores level 3 into work-record byte
 *           +0x08 when that difference is nonnegative and level 7 when it is
 *           negative. It then takes the magnitude of the difference and stores
 *           the signed division of that magnitude by 0x8000 into byte +0x07 of
 *           the record published at 0x80148210. When that byte reads nonzero it
 *           re-reads the scratchpad cell and calls the shared arming helper
 *           armFrontendRecord with the published record and a fresh load of work
 *           byte +0x08 as the level. It reserves 0x18 bytes of frame with $ra
 *           at +0x10. The span 0x801F2CEC-0x801F2D88 is one complete function
 *           with its own prologue and one jr $ra epilogue, so it is neither
 *           data nor a fragment; an exact, masked-call and opcode/register
 *           scan of the 398 extracted payloads under out/binaries found no
 *           twin, so the clone lever was declined.
 *
 * Naming evidence: byte +0x07 of the record published at 0x80148210 is the
 *   scaled view value the exact World01 area048 and World03/World04 area lifts
 *   write before calling armFrontendRecord (stateScaledViewBand, stateScaledViewMode,
 *   stateScaledViewStatic, stateScaledViewFacing and stateScaledViewLevel),
 *   and work-record byte +0x08 is the level index those lifts pass to the same
 *   helper, with 0x801F2E18 cycling it 0..7. The +0x34 word is the record's
 *   coordinate word stateScaledViewStatic remaps. This member's own
 *   discriminating shape is the sign-selected pair of levels 3 and 7, so the
 *   family's scaled-view role carries the polarity distinction of its name.
 *
 * Shape evidence: the skip of the two-instruction 0x1C8000 constant and the
 *   shared head order follow stateScaledViewBand, whose exact body opens with
 *   the same cell load, fixed-point difference and record write. The tail from
 *   the absolute-value guard through the re-read byte +0x07 test and arming
 *   call is the same statement sequence the still-assembled neighbour
 *   publishVerticalDistance at 0x801F2D88 shows in this payload, which stores
 *   level 1 unconditionally where this body selects 3 or 7 by the difference's
 *   sign.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateScaledViewPolarity(void) {
  s32 difference;
  s32 magnitude;

  difference = (s32)(0x1C8000u - FIELD_REF(u32, D_1F800044, 0x34));
  D_1F800044[8] = (difference >= 0) ? 3 : 7;
  magnitude = (difference >= 0) ? difference : -difference;
  workCounterRecordState[7] = magnitude / 0x8000;
  if (workCounterRecordState[7] != 0) {
    armFrontendRecord(workCounterRecordState, D_1F800044[8]);
  }
}
