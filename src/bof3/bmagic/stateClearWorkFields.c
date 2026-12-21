#include "bof3/bof3.h"

extern u8 *stateActiveRecordPointer; /* @source 0x801F24E0 @kind data */

/* @source 0x801F1AC4
 * @behavior Clears record bytes 0 through 4, reloading the pointer cell at
 * 0x801F24E0 before each byte store. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearWorkFields(void) {
  stateActiveRecordPointer[0] = 0;
  stateActiveRecordPointer[1] = 0;
  stateActiveRecordPointer[2] = 0;
  stateActiveRecordPointer[3] = 0;
  stateActiveRecordPointer[4] = 0;
}
