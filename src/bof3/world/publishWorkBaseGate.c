#include "bof3/world/area03213_internal.h"
void selectActiveWorkSequence(u32 flag); /* @source 0x8014D6B8 */

/* @source 0x801F363C
 * @behavior Stores 0xFFFF at the shared flag areaStatusCode; when the gate byte
 * areaMode equals 1, publishes the partyWorkRecordTable work base as the scratchpad
 * cursor at 0x1F800044, requests resource 0x80 through selectActiveWorkSequence, and
 * restores the previously published cursor.
 * @status exact
 * @match 100.00
 * @residual none
 * Live audit: 25/25 instructions, 100 -> 100 bytes, exact on the first live
 * diff. The shared flag/gate pair mirrors the exact sibling setProgress5GateClear
 * (0x801F36A0): the gate byte load is hoisted above the 0x801490A8 store, and
 * the cursor is read through the named scratchpad cell before the work base is
 * published, so the restore keeps its value in $s0.
 */
void publishWorkBaseGate(void) {
  u8* previous;

  areaStatusCode = 0xFFFF;
  if (areaMode == 1) {
    previous = scratchpadWorkPointer;
    scratchpadWorkPointer = partyWorkRecordTable;
    selectActiveWorkSequence(0x80);
    scratchpadWorkPointer = previous;
  }
}
