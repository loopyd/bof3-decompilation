#include "bof3/bof3.h"
#include <rand.h>

extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 *workRecordCursor;     /* @source 0x801181DC @kind data */

s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

typedef struct {
  u8 claim;
  u8 handler;
  u8 step;
  u8 color;
  s32 x;
  s32 y;
  s32 z;
  s32 unk_10;
  s32 vx;
  s32 vy;
  s32 unk_1c;
  s32 unk_20;
  u16 size;
  u8 flag;
  u8 unk_27;
} WorkRecord;

/* @source 0x801172D0
 * @behavior Work-table seed of this overlay: publishes the 0x800E4800 record
 * table base into workRecordCursor and rewrites all sixteen 0x28-byte records
 * from the shared scratchpad work object at 0x1F800044. Each record takes the
 * work object's position triple 0x34/0x38/0x3C at +0x04/+0x08/+0x0C, draws a
 * random velocity pair at +0x14/+0x18 from rand(): the first angle is
 * (rand() & 0x7F) shifted left two and the second is (rand() & 0x3FF) + 0x200
 * kept to 16 bits, and each velocity is the product with the shared angular
 * helpers mathCosineFixed and mathSineFixed shifted right seven. It then sets
 * the claim byte +0 to 1, the handler byte +1 to 0, the halfword at +0x24 to
 * 0, byte +3 to 0x40, byte +0x26 to 7 and byte +2 to 4. The walk is a
 * bottom-tested loop with an unsigned byte counter compared below 0x10,
 * advancing workRecordCursor by one stride per record; the cursor cell is
 * re-read at each use because the record stores can alias it. Takes no
 * arguments, returns nothing and its 0x20-byte frame keeps $ra and $s0-$s2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedWorkRecordTable(void) {
  u8 *work;
  s32 angle;
  u16 span;
  u8 count;

  workRecordCursor = PSX_PTR(u8, 0x800E4800u);
  count = 0u;
  do {
    work = scratchpadWorkPointer;
    ((WorkRecord *)workRecordCursor)->x = *(u32 *)(work + 0x34);
    ((WorkRecord *)workRecordCursor)->y = *(u32 *)(work + 0x38);
    ((WorkRecord *)workRecordCursor)->z = *(u32 *)(work + 0x3C);

    angle = rand() & 0x7F;
    span = (u16)((rand() & 0x3FF) + 0x200);
    ((WorkRecord *)workRecordCursor)->vx =
        ((angle << 2) * mathCosineFixed(span)) >> 7;
    ((WorkRecord *)workRecordCursor)->vy =
        ((angle << 2) * mathSineFixed(span)) >> 7;

    ((WorkRecord *)workRecordCursor)->claim = 1;
    ((WorkRecord *)workRecordCursor)->handler = 0;
    ((WorkRecord *)workRecordCursor)->size = 0;
    ((WorkRecord *)workRecordCursor)->color = 0x40;
    ((WorkRecord *)workRecordCursor)->flag = 7;
    ((WorkRecord *)workRecordCursor)->step = 4;
    workRecordCursor += 0x28u;
    count++;
  } while (count < 0x10u);
}
