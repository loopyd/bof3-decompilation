#include "bof3/world/area02613_internal.h"

/* @source 0x801F32B8
 * @behavior publishes the partyWorkRecordTable work base as the scratchpad work cursor and stores the helper result byte at cursor+0xB unless it reports 0xFF.
 * @status exact
 * @match 100.00
 * @residual none
 * Live audit: 32/32 instructions, 128 bytes, live byte match. The helper is
 * called with (1, 0, partyRecordValueTable[D_80144F5A], recordPosXTable, recordPosYTable); the
 * cursor is re-read from 0x1F800044 after the call so the byte lands in the
 * published helper-visible record.
 */
void publishFromModeTable(void) {
  u8 result;

  scratchpadWorkPointer = partyWorkRecordTable;
  result = seedFrontendRecord(1, 0, partyRecordValueTable[D_80144F5A], recordPosXTable, recordPosYTable);
  if (result != 0xFF) {
    scratchpadWorkPointer[0xB] = result;
  }
}
