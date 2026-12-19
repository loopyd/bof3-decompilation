#include "bof3/battle/battle03_internal.h"

/* @behavior queues the selected 13-byte battle script record and updates its selector byte.
 * @source 0x801DE94C
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueScriptRecord(u32 arg0, s8 arg1) {
  copyBoundedString(&D_801492B8, D_801EB000 + ((arg0 & 0xffu) * 0xdu), 0xcu);
  D_801EB4F2 = arg1;
}
