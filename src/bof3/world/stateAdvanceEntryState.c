#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior AREA030 work-record step handler: calls the shared helper
 * advanceFrontWorkSequence; then, when the halfword at offset 0x58 of the work record
 * published at the scratchpad cursor 0x1F800044 equals 6, increments the shared
 * byte counter entryStateTable, clears record bytes 0x0B and 0x07 and stores 3 in
 * record byte 0x03.
 * @source 0x801DA714
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceEntryState(void) {
  u8* work;

  advanceFrontWorkSequence();
  work = scratchpadWorkPointer;
  if (*(u16*)(work + 0x58) == 6) {
    u8* counter = &entryStateTable;

    *counter = (u8)(*counter + 1u);
    work[0x0B] = 0;
    scratchpadWorkPointer[0x07] = 0;
    scratchpadWorkPointer[0x03] = 3;
  }
}
