#include "bof3/battle/battle03_internal.h"

/* @source 0x801DD760
 * @behavior Selects the local work array for selectors below three and the alternate region otherwise.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8* selectWorkRecordBase(u8 arg0) {
  if (arg0 < 3u) {
    return (u8*)&partyWorkRecordTable[arg0];
  }

  return battlerWorkRecordsTable + ((arg0 * 36u - arg0) * 8u);
}
