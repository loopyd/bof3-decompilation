#include "bof3/bof3.h"

/* Shared battle target byte at 0x80146384 in main RAM, outside this overlay
 * image. Values below three select the party record array and larger values
 * the enemy record array; the same byte is also the argument passed to the
 * shared battler status helper. Bound through this target's generated
 * undefined-syms map, so no target-map row is added. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Party action record array at 0x80145E90 in main RAM, outside this overlay
 * image, with 0x140-byte entries; the first three target values index it. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */

/* Enemy action record base at 0x801EB2E8 in main RAM, outside this overlay
 * image, with 0x118-byte entries; the other target values index it. */
extern u8 battlerWorkRecordsTable[]; /* @source 0x801EB2E8 @kind unknown */

/* Shared battle global halfword at 0x801462E8 in main RAM, outside this
 * overlay image; this body raises bit 0x4 with a load/or/store sequence. */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* Shared battler status helper of the battle image at 0x801DB524, outside this
 * overlay image and bound through this target's generated undefined-funcs map.
 * It answers in a word but this call site consumes the low byte. */
extern u32 func_801DB524(u32 arg0); /* @source 0x801DB524 @kind function */

/* Shared queued-slot clear helper at 0x801E5988, bound by this target's own
 * map row; declared with no arguments and its result is discarded. */
void clearQueuedSlotState(void); /* @source 0x801E5988 */

/* @source 0x801EF3E0
 * @behavior Work-byte-1 handler of this overlay, entry index 4 of the
 *           five-entry code pointer table at 0x801EEC04 (0x801EEC98,
 *           0x801EEF8C, 0x801EF158, 0x801EF1F0, this address) that
 *           dispatchWorkStep copies into its frame and selects with the
 *           scratchpad work-object byte 1, so no jal in this payload names it.
 *           It reads the shared battle target byte at 0x80146384 and selects
 *           the party action record at 0x80145E90 scaled by 0x140 when the byte
 *           is below three, or the enemy record at 0x801EB2E8 scaled by 0x118
 *           otherwise. It passes the same target byte to the shared battler
 *           status helper 0x801DB524, consuming the low byte of its answer,
 *           and returns when that status is zero and byte 1 of the selected
 *           record equals six. Otherwise it raises bit 0x4 of the shared
 *           battle halfword at 0x801462E8 and invokes the shared queued-slot
 *           clear helper at 0x801E5988. It takes no arguments, returns
 *           nothing, and the 0x18-byte frame keeps $ra at 0x14 and $s0 at
 *           0x10 across the calls. Record fields and helper roles remain
 *           offset- and address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCheckBattlerState(void) {
  u8 *record;

  if (D_80146384 < 3u) {
    record = (u8 *)partyWorkRecordTable + D_80146384 * 0x140u;
  } else {
    record = battlerWorkRecordsTable + D_80146384 * 0x118u;
  }
  if (((u8)func_801DB524(D_80146384) == 0u) && (record[1] == 6u)) {
    return;
  }
  battleFlagsState |= 4;
  clearQueuedSlotState();
}
