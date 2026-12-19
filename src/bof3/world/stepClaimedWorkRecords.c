#include "bof3/bof3.h"

void func_801AFE18(void* arg0);
u16 mathHeadingBetweenPoints(u8* from, u8* to);
void renderRotatedRecordFan(
    u8* point, s16 width, s16 height, u16 rotation, u8 shade0, u8 shade1);

/* Published scratchpad work-record pointer cell. The body reads this cell
 * inside the occupied-record arm only, so the read stays at the pointer cell and
 * no copy is carried across the loop.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* @source 0x80147A8C @kind data
 * Resident position word in main RAM. This body compares the record position
 * word at +0x0C with that word minus 0x10000: a record whose first position
 * word is not below that bound is treated like an expired countdown and loses
 * its occupancy byte at +3.
 */
extern s32 D_80147A8C;

/* @source 0x801F2EC4
 * @behavior Per-frame pass over the 0x20 records of the 0x2C-byte-stride work
 *           table at 0x800E4800. It primes the shared projection through
 *           func_801AFE18 on a 0x20-byte stack scratch and then walks the table
 *           with an unsigned 16-bit counter. For every record whose occupancy
 *           byte at +3 reads nonzero it reads the work object through the
 *           scratchpad pointer cell 0x1F800044, adds the step triple at
 *           +0x1C/+0x20/+0x24 into the position triple at +0x0C/+0x10/+0x14,
 *           stores the answer of the heading helper 0x801F3320 - computed
 *           between the work position triple at +0x34 and the work target
 *           triple at +0x0C - into the halfword at +0x06, decrements the
 *           countdown byte at +5, and clears occupancy +3 when that countdown
 *           reaches zero or when the position word at +0x0C is not below the
 *           resident word 0x80147A8C minus 0x10000. Every occupied record then
 *           reaches the quad emitter 0x801F2FEC with its position pointer at
 *           +0x0C as the first argument, the size pair at +0x08/+0x0A as the
 *           second and third, the heading halfword at +0x06 as the fourth, and
 *           the shades 0x80 and 0 as the two stack arguments. The answer is 1
 *           whenever any record of the table read occupied during the pass and
 *           0 when the whole table read free. Takes no arguments and returns
 *           that flag; its 0x50-byte frame holds the 0x20-byte projection
 *           scratch at 0x18 and saves $ra and $s0-$s3.
 *
 * Name evidence: the target's neighbouring annotations call this span the
 * record stepper of the work-byte-1 state machine, its claim scan
 * findFreeWorkRecord and seeder 0x801F3378 name the same 0x20-entry table, and
 * the step words it adds into every claimed record position fix the stepping
 * role together with the claim flag it returns.
 *
 * Shape evidence: the body opens on its own prologue and closes on jr $ra
 * inside its declared boundary, so the data and carve levers are declined, and
 * a byte scan of out/binaries finds its 0x128-byte span only at offset 0x2C4
 * of this target's own binary, so the clone lever is declined. The statement
 * order and loop form follow the exact per-record pass stepRenderWorkRecords of
 * emi/scenario/sce15ef3/00: primes the projection with func_801AFE18 on a
 * stack scratch, walks the shared table with an unsigned halfword counter and
 * a bottom test, accumulates its flag in a saved register and returns it.
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 stepClaimedWorkRecords(void) {
  u8 scratch[0x20];
  u8* record;
  u8* work;
  u16 count;
  u32 any;

  any = 0;
  func_801AFE18(scratch);
  record = PSX_PTR(u8, 0x800E4800u);
  count = 0;
  do {
    if (record[3] != 0) {
      work = scratchpadWorkPointer;
      *(s32*)(record + 0xC) += *(s32*)(record + 0x1C);
      *(s32*)(record + 0x10) += *(s32*)(record + 0x20);
      *(s32*)(record + 0x14) += *(s32*)(record + 0x24);
      *(u16*)(record + 0x6) = mathHeadingBetweenPoints(work + 0x34, work + 0xC);
      record[5] -= 1;
      any = 1;
      if (record[5] == 0 || *(s32*)(record + 0xC) >= D_80147A8C - 0x10000) {
        record[3] = 0;
      }
      renderRotatedRecordFan(record + 0xC, *(s16*)(record + 0x8),
          *(s16*)(record + 0xA), *(u16*)(record + 0x6), 0x80, 0);
    }
    record += 0x2Cu;
    count++;
  } while (count < 0x20u);
  return any;
}
