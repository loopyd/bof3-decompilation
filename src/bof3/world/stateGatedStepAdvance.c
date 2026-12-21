#include "bof3/bof3.h"

extern u8 scenarioWindowState; /* @source 0x80146865 */
extern u8 D_80146866;

/* @source 0x801F3C98
 * @behavior Overlay step handler, entry 18 (state 0x12) of the byte-1 handler
 * table based at 0x801F57A4 that the dispatcher 0x801F3560 indexes with the
 * work record's byte at +1. It reads the work pointer published at the
 * scratchpad pointer cell 0x1F800044, takes the record byte at offset 0x02,
 * stores that byte plus one back to offset 0x02 (the counter store fills the
 * guard branch's delay slot in the original), and then splits on the previous
 * counter value. Once that value had reached 0x0F it arms the record state byte
 * at offset 0x01 with 0x0D through a fresh read of the scratchpad pointer cell
 * and returns. While the value was below 0x0F it tests the shared area status
 * byte 0x80146865 and the shared mode byte 0x80146866: when the status byte
 * reads its 0xFF end marker or the mode byte reads 0x80 it arms the state byte
 * with 0x17 (state 23), otherwise it clears the status byte and arms the state
 * byte with 0; both arms then re-read the scratchpad pointer cell once more and
 * clear the record's counter byte at offset 0x02 to zero. Takes no arguments,
 * carries no frame and returns nothing. Its first eight instructions match the
 * exact same-target sibling advanceWorkStepCount at 0x801F3370 word for word,
 * and its status/mode gate reproduces the exact gating shape of that run; the
 * status byte and the counter clear belong to this handler's own lower arm.
 * @status partial
 * @match 90.00
 * @residual 40 instructions and 160 bytes on both sides with no frame. Only the
 * 0x17 arm differs: its pointer load and its constant 0x17 land in $v1 and $v0
 * where the original has them in $v0 and $v1, so rows 25, 26, 27 and 29 differ;
 * every other instruction, the counter store delay slot, both state arms and
 * all four scratchpad pointer reloads match.
 */
void stateGatedStepAdvance(void) {
  u8** slots;
  u8* work;
  u8* status;
  u8 value;
  u8* next;
  u8* cleared;

  slots = SPAD_PTR_TABLE(u8);
  work = slots[0x11];
  value = work[0x02];
  work[0x02] = value + 1;
  if (value >= 0x0F) {
    slots = SPAD_PTR_TABLE(u8);
    slots[0x11][0x01] = 0x0D;
  } else {
    status = &scenarioWindowState;
    if (*status == 0xFF || D_80146866 == 0x80) {
      next = SPAD_PTR_SLOT(u8, 0x44);
      next[1] = 0x17;
    } else {
      cleared = SPAD_PTR_SLOT(u8, 0x44);
      *status = 0;
      cleared[1] = 0;
    }
    SPAD_PTR_SLOT(u8, 0x44)[2] = 0;
  }
}
