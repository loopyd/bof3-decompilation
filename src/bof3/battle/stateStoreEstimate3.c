#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F7EC
 * @behavior Forwards request kind 3 to the battle selection query
 * func_800A4294 and stores the signed halfword result in the active selection
 * record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreEstimate3(void) {
  selectionRecordPointerState.record[2] = func_800A4294(3);
}
