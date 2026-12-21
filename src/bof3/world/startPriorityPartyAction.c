#include "bof3/bof3.h"

/* Shared live count of the 0x140-byte-stride local work records.
 * @source 0x80146254 @kind unknown
 */
extern u8 D_80146254;
/* Party byte (+0x79) of the 0x140-byte-stride local work records based at
 * 0x80145E90. The original rebuilds the row base for this access, so the byte
 * keeps its own absolute symbol instead of a record view.
 * @source 0x80145F09 @kind unknown
 */
extern u8 workRecordField79Table[]; /* @source 0x80145F09 */
/* Shared front-end phase byte.
 * @source 0x80143BB0 @kind unknown
 */
extern u8 D_80143BB0;

/* Four candidate party bytes compared against the work-record party byte.
 * @source 0x801F5CA8 @kind table
 */
extern u8 actionPartyCandidates[];
/* Four action halfwords started for the candidate that matched.
 * @source 0x801F5CAC @kind table
 */
extern s16 partyCandidateActionTable[];

/* Shared front-end action starter of the main executable, outside this payload:
 * it starts the action whose id it is given. Prototype form and argument type
 * follow the exact sibling that reaches it from the same family. */
void startFrontendAction(s32 arg0); /* @source 0x80150224 */

/* @source 0x801F4100
 * @behavior Checks party IDs 5, 8, 2 and 4 in that order against the live
 * records at 0x80145E90. On the first match, starts the corresponding
 * action (5, 6, 7 or 8) and sets the phase to 2. With no match it returns
 * without writing. The pointer at 0x801F5C38 selects this handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void startPriorityPartyAction(void) {
  u8 i;
  u8 j;
  u32 offset;

  for (i = 0; i < 4; i++) {
    for (j = 0; j < D_80146254; j++) {
      offset = j * 0x140;
      if (workRecordField79Table[offset] ==
          actionPartyCandidates[i]) {
        startFrontendAction(partyCandidateActionTable[i]);
        D_80143BB0 = 2;
        return;
      }
    }
  }
}
