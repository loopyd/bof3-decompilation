#include "bof3/world/area01613_internal.h"
u8 findFreeRecord(void); /* @source 0x8019601C */
s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

extern int rand(void);

/* @source 0x801F41BC
 * @behavior When bit `0` of the shared byte at `0x80146871` is set it runs the
 * shared `0x80196070` helper and returns; otherwise, while the low ten bits of
 * the shared frame counter at `0x80143E6C` are clear, it fills a random number
 * of front-end records: the count is `rand() & 3` and the field it stores at
 * record offset `0x08` is `(rand() & 0x33) >> 4`; each iteration takes the next
 * free record index from the allocator `findFreeRecord` and returns as soon as
 * that index is `0xFF`, otherwise it marks the record at `0x80143FC8` selected
 * by that index (`0x74` bytes per record) with the occupancy byte `0x00` = 1,
 * the selector `0x16` at offset `0x05`, the byte at `0x01` = 1, the loop
 * counter at offset `0x06` and the random field at offset `0x08`, and finally
 * stores the shared cursor pair `0x80145EC4`/`0x80145EC8` passed through the
 * shared `sampleMapHeight` distance helper, biased by `0x400`, into the signed
 * timer at record offset `0x3E`.
 * @status partial
 * @match 88.61
 * @residual Cursor setup precedes the loop guard, the cursor and occupancy registers are exchanged, and the allocator limit uses sltiu/beqz instead of li/beq.
 */
void claimRandomFrontRecords(void) {
  u8 index;
  s32 i;
  u32 value;
  u32 masked;
  u32 shaped;
  s16 count;
  s32* source;

  if ((sharedFrontFlagState & 1) != 0) {
    stateClearWorkHead();
    return;
  }
  if ((D_80143E6C & 0x3FF) != 0) {
    return;
  }

  value = (u32)rand();
  masked = value & 0x33;
  count = (s32)(value & 3);
  shaped = masked >> 4;
  source = &sharedPositionXState;

  for (i = 0; i < count; i++) {
    index = findFreeRecord();
    if (index > 0xFE) {
      return;
    }
    recordTable[index].flags_00 = 1;
    recordTable[index].unk_05 = 0x16;
    recordTable[index].unk_01 = 1;
    recordTable[index].unk_06 = i;
    recordTable[index].unk_08 = shaped;
    recordTable[index].timer_3E = sampleMapHeight(source[0], source[1]) + 0x400;
  }
}
