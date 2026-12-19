#include "bof3/bof3.h"

/* Scratchpad pointer cell 0x1F800044 holding the active work record. The cell is
 * a variable rather than a constant address so that the read of byte 0x09 and
 * the countdown store each reload it, as the original does.
 * @source 0x1F800044 @kind unknown
 */
extern u8* scratchpadWorkRecord;

/* Record pointer cell of the shared main executable whose byte 0x12B this state
 * handler raises and the reseed probe at 0x801F5380 lowers. Its role beyond that
 * byte is not established.
 * @source 0x80146250 @kind unknown
 */
extern u8* publishedWorkRecordState;

void probeReseedBumpTurn(
    void);
void func_801B0DFC(void);

/* @source 0x801F5324
 * @behavior Byte-1 state handler 3 of the handler table 0x801F6894 and byte-2
 * state handler 1 of the overlapping table 0x801F689C, so the overlay step
 * dispatches at 0x801F45E0 and 0x801F4B00 both reach it with no arguments. It
 * raises byte 0x12B of the record published at 0x80146250 and then reads work
 * byte 0x09 of the scratchpad pointer cell 0x1F800044: a zero byte runs the
 * map-code reseed probe at 0x801F5380, while any other value stores that byte
 * minus one and runs the shared update at 0x801B0DFC. Takes no arguments and
 * returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlagCountdownReseed(
    void) {
  publishedWorkRecordState[0x12B] = 1;
  if (scratchpadWorkRecord[9] == 0) {
    probeReseedBumpTurn();
  } else {
    scratchpadWorkRecord[9] -= 1;
    func_801B0DFC();
  }
}
