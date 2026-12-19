#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 battleCounterRecordTable[]; /* @source 0x80145BD6 @kind table */
extern u8 D_80145BD7[]; /* @source 0x80145BD7 @kind table */
extern u8 D_80145BD8[]; /* @source 0x80145BD8 @kind table */
extern void func_80196670(u8 kind); /* @source 0x80196670 @kind function */
extern void markBattlerTargetReady(u8 target); /* @source 0x800A9820 @kind function */

/* @source 0x801EF348
 * @behavior Work-byte-1 handler entry 3 of the run based at 0x801EF8A0. It
 *           decrements the leading three bytes of the 12-byte counter record
 *           selected by scratchpad work byte 0x0A, re-reading the work pointer
 *           cell at 0x1F800044 and the selector for each decrement: the bytes at
 *           0x80145BD6, 0x80145BD7 and 0x80145BD8. It then re-reads the cell and
 *           selector once more and tests the selected record's signed leading
 *           counter at 0x80145BD6. Only when that byte reads zero does it invoke
 *           the shared effect helper func_80196670 with work byte 0x0A, forward
 *           work byte 0x04 to the shared helper markBattlerTargetReady, and increment
 *           work byte 0x02 through a fresh read of the work pointer cell. The
 *           0x18-byte frame keeps only ra at 0x10 across the calls. Takes no
 *           arguments, returns nothing and reads or writes no other state; the
 *           counter table and the two shared helpers stay address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementRecordCountersExpire(void) {
  u32 offset;

  offset = g_battle_work[0xA] * 12;
  battleCounterRecordTable[offset]--;
  offset = g_battle_work[0xA] * 12;
  D_80145BD7[offset]--;
  offset = g_battle_work[0xA] * 12;
  D_80145BD8[offset]--;

  if ((s8)battleCounterRecordTable[g_battle_work[0xA] * 12] == 0) {
    func_80196670(g_battle_work[0xA]);
    markBattlerTargetReady(g_battle_work[4]);
    g_battle_work[2]++;
  }
}
