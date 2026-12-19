#include "bof3/world/area03004_internal.h"

/* @source 0x801E0124
 * @behavior AREA030 work-record entry-phase start (handler 0 of the 0x801E2348 table
 * dispatched through scratch work-record byte 2): it clears the 32-bit record
 * word at 0x3C and queues cue 0x206 through queueFrontendCue, then loads the
 * entry halfword at 0x12 of the areaScaleRecordTable scale record selected by record
 * byte 0x06 through applyMainLookupRecord; next it clears bit 5 of record byte
 * 0 and zeroes record byte 0x2A, zeroes record byte 0x48 and selects
 * active-work sequence 0 through selectActiveWorkSequence, and finally
 * advances the phase byte 0x02 that selects the next handler of the same
 * table.
 * @status exact
 * @match 100.00
 * @residual none
 * One cursor variable per reload point is deliberate: a single variable reused
 * across the four scratch-cursor reads makes one quantity for the whole body and
 * collects all four reads into $v1, while the original gives the first and the
 * entry-0 group $v0 and the flag and phase groups $v1. Naming each read
 * separately reproduces the original register assignment.
 */
void stateStartEntryPhase(void) {
  u8* cue;
  u8* flags;
  u8* entry;
  u8* phase;

  cue = scratchpadWorkPointer;
  *(u32*)(cue + 0x3C) = 0;
  queueFrontendCue(0x206);

  applyMainLookupRecord(areaScaleRecordTable[scratchpadWorkPointer[6]].entry_12);

  flags = scratchpadWorkPointer;
  flags[0] = (u8)(flags[0] & 0xDF);
  scratchpadWorkPointer[0x2A] = 0;

  entry = scratchpadWorkPointer;
  entry[0x48] = 0;
  selectActiveWorkSequence(0);

  phase = scratchpadWorkPointer;
  phase[2] = (u8)(phase[2] + 1u);
}
