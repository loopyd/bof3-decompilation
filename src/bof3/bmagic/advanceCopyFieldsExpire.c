#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern void stateClearWorkHead(void); /* @source 0x801F0BF0 @kind function */

/* @source 0x801F068C
 * @behavior Entry index 0x13 of the work handler table based at 0x801F0C40
 *           that callWorkStepTable indexes with work byte 1, so no jal word in
 *           this payload names it. It increments unsigned work byte 9 and then
 *           subtracts two from unsigned work byte 0xA, re-reading the
 *           scratchpad pointer cell at 0x1F800044 before each of those two
 *           byte store groups. It then reads the shared battle work record
 *           pointer at 0x801EB4E0 and the cell once more, copies record words
 *           0x34 and 0x38 into the work record, subtracts work word 0x14 from
 *           work word 0x3C, and returns while the work byte 0xA it just
 *           re-read is nonzero. When that countdown reached zero it decrements
 *           record byte 4 and calls stateClearWorkHead (0x801F0BF0) with no
 *           arguments, the decrement store filling the call delay slot. Takes
 *           no arguments and returns nothing; the 0x18-byte frame only keeps
 *           $ra across that call. The roles of work bytes 9 and 0xA and of
 *           record bytes 4, 0x34, 0x38 and 0x3C are not established, so they
 *           stay offset-anchored. Statement order is the measured form: doing
 *           the 0x3C subtraction before the 0x38 copy measured 27/39
 *           instructions and 156 bytes with the first difference at the
 *           0x801EB4E0 pointer load, while copying 0x34 then 0x38 before that
 *           subtraction measured 38/38 instructions and 152 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceCopyFieldsExpire(void) {
  u32 *record;
  u32 *work;

  g_battle_work[9]++;
  g_battle_work[0xA] -= 2;
  record = (u32 *)battleCurrentLocalWork;
  work = (u32 *)g_battle_work;
  work[13] = record[13];
  work[14] = record[14];
  work[15] = work[15] - work[5];
  if (((u8 *)work)[0xA] == 0) {
    ((u8 *)record)[4]--;
    stateClearWorkHead();
  }
}
