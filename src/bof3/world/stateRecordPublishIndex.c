#include "bof3/bof3.h"

/* Opaque 0x98-byte work-record view. The shared game work-area header declares
 * the record array at 0x80146888 as an array of the 0x98-byte record, and the
 * original publishes the index of a record as a pointer difference between
 * records, which GCC 2.7.2 turns into that stride's exact division. The field
 * roles at the offsets this body touches are not established, so they stay
 * offset-anchored. */
typedef struct WorkRecordBytes {
  u8 bytes[0x98];
} WorkRecordBytes;

/* Pointer cell publishing the active work record; every record access below
 * re-reads it because a record store may alias the cell. */
extern WorkRecordBytes *workRecordPointerState; /* @source 0x80148208 @kind data */
extern WorkRecordBytes workRecordTable[]; /* @source 0x80146888 @kind data */
extern u8 D_80146867; /* @source 0x80146867 @kind data */
extern s8 uiMode; /* @source 0x801448EB @kind data */
extern s8 fairySlotIndexState; /* @source 0x801448ED @kind data */

void startFrontendSession(void);

/* @source 0x801F3F48
 * @behavior Overlay entry handler: runs the shared front-end startup helper at
 *           0x8015C088, then resets three fields of the work record published
 *           through the pointer cell 0x80148208 by storing 4 into its byte at
 *           +1, 5 into its byte at 0x77 and 0 into its halfword at 0x7E. It then
 *           publishes into the shared byte 0x80146867 the position of that
 *           record inside the 0x98-byte record array based at 0x80146888, and
 *           finally writes 4 into the shared front-end state byte 0x801448EB and
 *           3 into the shared state byte 0x801448ED, leaving the middle byte
 *           0x801448EC untouched. Takes no arguments and returns 0.
 * @status partial
 * @match 51.28
 * @residual 20/39 instructions match at 156 bytes. The shared 4 uses a1
 *           instead of a2. The final pointer uses a0 instead of a1, the
 *           halfword clear moves past the index calculation, and the last
 *           two state stores are reversed. The logical instead of arithmetic
 *           shift leaves the published low byte unchanged.
 *
 * The index store is the original's element difference between two 0x98-byte
 * record pointers, so the stride division appears as the multiply, negate and
 * arithmetic shift GCC 2.7.2 emits for that exact division; the same sequence
 * publishes a record index in emi/world00/area032/13 at 0x801F3C18 and in
 * emi/world00/area008/13 at 0x801F4424, both of which spell it as a pointer
 * difference of that record type. The nearest shape sibling is
 * emi/world02/area098/13 at 0x801F5EBC, the same 156 bytes with 0 into byte 0x77
 * and 9 into 0x801448ED, which is still unlifted (its own Splat row is `asm`), so
 * this body is seeded here rather than cloned.
 */
s32 stateRecordPublishIndex(
    void) {
  u8 index;

  startFrontendSession();
  ((u8 *)workRecordPointerState)[1] = 4;
  ((u8 *)workRecordPointerState)[0x77] = 5;
  index = workRecordPointerState - workRecordTable;
  *(u16 *)((u8 *)workRecordPointerState + 0x7E) = 0;
  D_80146867 = index;
  uiMode = 4;
  fairySlotIndexState = 3;
  return 0;
}
