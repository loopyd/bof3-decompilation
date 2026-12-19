#include "bof3/ui/game00_internal.h"

/* @source 0x801C0F9C
 * @behavior commits the pending front-end local-work request held at cursor
 * pendingRequestCursorState. The request is rejected (0) unless the world flags D_80146258
 * carry no bit for the cursor and either the previous cursor bit is set or the
 * previous 0x140-byte work record's gate byte (workRecordGateTable) reads 1; a cursor of
 * 2 additionally requires record 0's gate byte to read 1. An accepted request
 * clears the cursor bit of the world flags D_8014625A, and when the cursor's own
 * D_80146258 bit is clear it fills the cursor's work record (bytes 0..4 from the
 * four-byte mode record workModeRecordTable + mode * 4, byte 0 masked with 0xBF, and byte
 * 0x12C masked with 0xFD), then advances pendingRequestCursorState. 1 is returned for an
 * ordinary advance; reaching the record count D_80146254 clears the active flag
 * pendingRequestActiveState and request bit 4 of D_8014625A and returns 2.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 commitPendingWorkRequest(s32 arg0) {
  s32 mode_index;
  s32 offset;
  s32 prev;
  u8  next;
  u16 flags;
  u8* cursor;

  if (pendingRequestCursorState != 0) {
    if (((D_80146258 >> pendingRequestCursorState) & 1) == 0) {
      prev = pendingRequestCursorState - 1;
      if (((D_80146258 >> prev) & 1) != 0) {
        goto check_two;
      }
      if (workRecordGateTable[prev * 0x140] != 1) {
        return 0;
      }
    }
  }
  if ((D_80146258 >> (pendingRequestCursorState - 1)) & 1) {
check_two:
    if (pendingRequestCursorState == 2) {
      if (workRecordGateTable[0] != 1) {
        return 0;
      }
    }
  }
  if (pendingRequestCursorState != 0) {
    if (((D_80146258 >> pendingRequestCursorState) & 1) == 0) {
      prev = pendingRequestCursorState - 1;
      if (((D_80146258 >> prev) & 1) == 0) {
        if (workRecordGateTable[prev * 0x140] != 1) {
          return 0;
        }
      }
    }
    D_8014625A &= ~(1 << pendingRequestCursorState);
  }
  cursor = &pendingRequestCursorState;
  if (((D_80146258 >> *cursor) & 1) == 0) {
    mode_index = (u8)arg0 * 4;
    offset = *cursor * 0x140;
    partyWorkRecordTable[offset] &= 0xBF;
    workRecordGateTable[*cursor * 0x140] = workModeRecordTable[mode_index];
    workRecordTypeTable[*cursor * 0x140] = workModeRecordTable[mode_index + 1];
    frontendRequestSelectorState[*cursor * 0x140] = workModeRecordTable[mode_index + 2];
    workRecordModeTable[*cursor * 0x140] = workModeRecordTable[mode_index + 3];
    offset = *cursor * 0x140;
    partyStatModifiers[offset] &= 0xFD;
  }
  next = *cursor + 1;
  *cursor = next;
  if (next != D_80146254) {
    return 1;
  }
  flags = D_8014625A;
  pendingRequestActiveState = 0;
  D_8014625A = flags & 0xFFEF;
  return 2;
}
