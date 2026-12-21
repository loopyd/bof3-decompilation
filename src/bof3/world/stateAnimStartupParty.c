#include "bof3/bof3.h"

/* @source 0x80145F09 @kind unknown - party byte (+0x79) of the 0x140-byte
 * stride local work records based at 0x80145E90, so this reads record 0. */
extern u8 workRecordField79Table;
extern u8* workRecordCursorState; /* @source 0x80146884 @kind data */
extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind unknown */
/* @source 0x80146865 @kind unknown */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind unknown */
extern u8 D_80146866;
/* @source 0x80146867 @kind unknown */
extern u8 D_80146867;
/* @source 0x80146874 @kind unknown */
extern s8 D_80146874;
/* @source 0x80146875 @kind unknown */
extern u8 D_80146875;

void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F451C
 * @behavior Clears bit 0 of the byte at offset 0x74 of the work record
 *           published at 0x80146884 with an `andi 0xFE` read-modify-write. When
 *           the party byte of local work record 0 (0x80145F09, byte +0x79) holds
 *           6, it runs the shared front-end startup helper 0x8015C088 after the
 *           masked read, clears the shared scenario progress byte 0x80146864
 *           together with the shared state bytes 0x80146865..0x80146867, and
 *           then requests primary state 4 with substate 0 through
 *           0x80146874/0x80146875; otherwise it only performs the
 *           read-modify-write. The pointer cell 0x80146884 is re-read in both
 *           arms, so one load pair per path. Takes no arguments and returns
 *           nothing. The 0x18-byte frame keeps only $ra, whose spill fills the
 *           delay slot of the `bne` on the party byte, and the masked byte store
 *           fills the delay slot of the startup call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAnimStartupParty(
    void) {
  if (workRecordField79Table == 6) {
    workRecordCursorState[0x74] &= 0xFE;
    startFrontendSession();
    g_ScenarioProgress = 0;
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146874 = 4;
    D_80146875 = 0;
  } else {
    u8* record;

    record = workRecordCursorState;
    record[0x74] &= 0xFE;
  }
}
