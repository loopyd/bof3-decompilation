#include "bof3/bof3.h"

u8 setSlotGroupValue(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x801665A0 */

/* @source 0x801F5BAC
 * @behavior Calls setSlotGroupValue(1, 71, 1, 0) to subtract one from the count
 *           for entry 71 in category 1. The callee scans up to 128 IDs,
 *           clears the ID if its count reaches zero and leaves the lists
 *           unchanged if the entry is absent or its count is insufficient.
 *           This wrapper ignores the result, takes no arguments and returns
 *           nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementCategoryEntry(void) {
  setSlotGroupValue(1, 71, 1, 0);
}
