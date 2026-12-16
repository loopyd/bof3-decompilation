#include "bof3/bof3.h"
#include <rand.h>

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */

/* @source 0x801F83D0
 * @behavior Seeds the work record it receives in $a0: it stores 1 in the
 * record's claim byte at offset 0, 0 in its state byte at offset 1, 8 in its
 * countdown byte at offset 2, 0 in its byte at offset 3, 0x40 in its re-arm
 * byte at offset 4 and clears its word at offset 8. It then copies the
 * scratchpad work object into the record's position triple: word 0x0C takes
 * the work word 0x34, word 0x10 the work word 0x38 and word 0x14 the work word
 * 0x3C unchanged, while the two scattered words add ((rand() & 0xFF) << 11) and
 * subtract 0x40000. The work-pointer cell is read once per scattered word, so
 * the object is picked up afresh after each rand() call. It takes one argument,
 * returns nothing, and its 0x20-byte frame saves $ra, $s0, $s1 and $s2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClaimedRecordObject(u8* record) {
  s32 scatter;
  u8* work;
  u8* next;

  record[0] = 1;
  record[2] = 8;
  record[1] = 0;
  record[3] = 0;
  *(u32*)(record + 0x8) = 0;
  record[4] = 0x40;
  scatter = (rand() & 0xFF) << 11;
  work = workPointerCell;
  *(u32*)(record + 0xC) = *(u32*)(work + 0x34) + scatter - 0x40000;
  scatter = (rand() & 0xFF) << 11;
  next = workPointerCell;
  *(u32*)(record + 0x10) = *(u32*)(next + 0x38) + scatter - 0x40000;
  *(u32*)(record + 0x14) = *(u32*)(next + 0x3C);
}
