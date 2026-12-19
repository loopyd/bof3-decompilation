#include "bof3/bof3.h"

/* Current work-record cursor of this overlay. The dispatcher publishes the
 * main-RAM 16-record work table base 0x800E4800 into the cell at 0x801F63EC
 * and then walks it one 0x28-byte record per iteration, so the cell always
 * holds the record being shaped. The cell is outside this overlay's image and
 * is bound by this target's map row. */
extern u8* workRecordCursor; /* @source 0x801F63EC @kind data */

/* Local work-record handler table based at 0x801F56F4 inside this payload's
 * trailing data run: entry 0 is 0x801F30FC, entry 1 is 0x801F3198 and the
 * remaining entries are the overlay's other byte-1 state steps. The table word
 * is reached by raw address; no map row is needed. */
extern void (*D_801F56F4[])(void);

/* Shared per-frame sketch initialiser at 0x801AFE18, called with the 0x20-byte
 * local scratch area at frame +0x10; its result is discarded. */
void func_801AFE18(void* arg0);

/* This target's quad drawer, the flushed lift of 0x801F2D40. */
void renderProjectedRecordQuad(const void* record);

/* @source 0x801F3034
 * @behavior Overlay work-table dispatcher called from this payload's state-step
 *           0x801F2CC8 with no arguments. It first hands a 0x20-byte
 *           local scratch area to the shared initialiser func_801AFE18 and
 *           clears the result flag and byte counter. It then publishes the
 *           main-RAM work-table base 0x800E4800 into the cursor cell
 *           0x801F63EC and walks the table's 16 records of 0x28-byte stride: a
 *           record whose active byte +0x00 is non-zero has the handler
 *           function pointer at index byte +0x01 of the local table
 *           0x801F56F4 called with no arguments, then re-reads the cursor cell
 *           and passes the record to this target's quad drawer 0x801F2D40,
 *           and sets the result flag to 1. Every record advances the cell
 *           pointer by one stride, and the walk repeats while the byte-width
 *           counter stays below 0x10. It returns the result flag (1 when at
 *           least one record was active, 0 otherwise) in $v0 and its
 *           0x40-byte frame holds the scratch area at +0x10, $s0 at +0x30,
 *           $s1 at +0x34 and $ra at +0x38.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * First-seed shape: written directly from the original bytes with the
 * statement order of the shape sibling at 0x801F30EC in emi/world00/area024/14,
 * which shares the body apart from the table and cursor addresses, the callee
 * address and the record count. Matched on the first gate.
 */
s32 dispatchWorkRecordHandlers(void) {
  u8  scratch[0x20];
  u8  i;
  s32 result;

  func_801AFE18(scratch);
  result = 0;
  workRecordCursor = PSX_PTR(u8, 0x800E4800u);
  i = 0u;
  do {
    if (workRecordCursor[0] != 0u) {
      D_801F56F4[workRecordCursor[1]]();
      renderProjectedRecordQuad(workRecordCursor);
      result = 1;
    }
    workRecordCursor += 0x28u;
    i += 1u;
  } while (i < 0x10u);
  return result;
}
