#include "bof3/bof3.h"

extern u8 D_80146254; /* @source 0x80146254 @kind data */
extern u8 workRecordField79Table[]; /* @source 0x80145F09 @kind data */

void func_801C1ABC(s32 arg0);
void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void tearEffectById(s32 arg0); /* @source 0x801C187C */
void func_801C1630(void);

/* @source 0x801FE3C8
 * @behavior Snapshots the party byte of the live 0x140-byte-stride local work
 * records, re-invokes the party helper for the first three snapshot slots and
 * then arms the shared effect group. It walks the D_80146254 live records and
 * for each record copies the party byte at offset 0x79 (workRecordField79Table) into an
 * eight-byte stack snapshot, re-reading the count on every iteration, then
 * walks the first three snapshot bytes and calls func_801C1ABC with each one
 * unconditionally, calls armEffectGroup with the id triple 7, 4, 2 and a zero
 * fourth argument, clears the live count D_80146254, runs the per-id teardown
 * helper tearEffectById with id 7 and finishes with the reset call
 * func_801C1630. It takes no arguments and returns nothing; the 0x28-byte frame
 * holds the eight-byte snapshot at $sp+0x10 plus $ra at 0x20 and $s0/$s1 at
 * 0x18/0x1C, the count load precedes the frame creation and the scaled stride
 * sits in its own offset local so the workRecordField79Table base folds into $at per
 * iteration. No in-image jal or image data word of this payload reaches the
 * address, so the overlay invokes it through the pointer table in its trailing
 * data block.
 * @status exact
 * @match 100.00
 * @residual none
 */
void snapshotPartyEffectGroup(void) {
  u8 slots[8];
  u8 i;
  u32 offset;

  i = 0;
  if (D_80146254 != 0) {
    do {
      offset = i * 0x140;
      slots[i] = workRecordField79Table[offset];
      i++;
    } while (i < D_80146254);
  }
  for (i = 0; i < 3; i++) {
    func_801C1ABC(slots[i]);
  }
  armEffectGroup(7, 4, 2, 0);
  D_80146254 = 0;
  tearEffectById(7);
  func_801C1630();
}
