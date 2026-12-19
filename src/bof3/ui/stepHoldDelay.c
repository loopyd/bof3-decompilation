#include "bof3/ui/game00_internal.h"

/* @behavior While the input record selected by work byte 0x13C carries flag bit
 * 5 in its inputRecordFlagTable flags word, decrements the input hold-delay byte at
 * work+0x119 and, when that byte reaches zero, clears bit 5 in the same indexed
 * record's flags word.
 * @source 0x801C3598
 * @status exact
 * @match 100.00
 * @residual none
 * Live audit is instruction- and byte-exact: 45/45 instructions, 180 bytes.
 * The first seed reloaded the work pointer into the local (`work = publishedWorkRecordState;`)
 * before reading byte 0x119, which put the reloaded pointer in `$a0` (register
 * reuse via the block-local first pointer) and left the reload in `$a0` where
 * the original has `$v1`; indexing the global directly at the reload points
 * (`publishedWorkRecordState[0x119]` / `publishedWorkRecordState[0x13C]`) allocates that cross-block value
 * to `$v1` and closes the last four instructions.
 */
void stepHoldDelay(void)
{
  u8* work;
  u8 index;

  work = publishedWorkRecordState;
  index = work[0x13C];
  if ((inputRecordFlagTable[index].flags & 0x20) == 0) {
    return;
  }

  work[0x119]--;
  if (publishedWorkRecordState[0x119] != 0) {
    return;
  }

  index = publishedWorkRecordState[0x13C];
  inputRecordFlagTable[index].flags &= 0xFFDF;
}
