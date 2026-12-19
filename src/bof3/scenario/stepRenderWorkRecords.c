#include "bof3/bof3.h"

extern void func_801AFE18(void* arg0); /* @source 0x801AFE18 @kind function */
extern void renderProjectedRecordTile(u8* record); /* @source 0x801D1758 @kind function */

/* @source 0x801D18CC
 * @behavior Per-frame pass over the 0x100-entry 0x18-byte-stride work table
 * at 0x800E4800. It walks the table with an unsigned 16-bit counter and for
 * every entry whose lead byte at offset 0 reads non-zero: adds 0x20000 to the
 * word at +0x14, toggles the low bit of the byte at +0x03, adds the updated
 * +0x14 word to the word at +0x0C, emits the entry through the tile renderer
 * at 0x801D1758, and decrements the byte at +0x02; when that countdown
 * reaches zero it clears the entry bytes at offsets 0 and 1. It returns 1 if
 * any entry was active and 0 otherwise. It takes no arguments and its
 * 0x48-byte frame holds the 0x20-byte projection scratch at $sp+0x10 and
 * saves $ra and $s0-$s3.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stepRenderWorkRecords(void) {
  u8 scratch[0x20];
  s32 active;
  u8* record;
  u16 i;
  s32 advance;

  active = 0;
  func_801AFE18(scratch);
  record = PSX_PTR(u8, 0x800E4800u);
  i = 0;
  do {
    if (record[0] != 0) {
      advance = *(s32*)(record + 0x14) + 0x20000;
      *(s32*)(record + 0x14) = advance;
      *(s32*)(record + 0x0C) = *(s32*)(record + 0x0C) + advance;
      record[3] ^= 1;
      renderProjectedRecordTile(record);
      record[2]--;
      if (record[2] == 0) {
        record[0] = 0;
        record[1] = 0;
      }
      active = 1;
    }
    record += 0x18;
    i++;
  } while (i < 0x100u);
  return active;
}
