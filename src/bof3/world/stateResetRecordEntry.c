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
extern WorkRecordBytes *workRecordPointerState; /* @source 0x80148208 */
extern WorkRecordBytes workRecordTable[]; /* @source 0x80146888 */
extern u8 D_80146867;
extern u8 uiMode; /* @source 0x801448EB */
extern u8 fairySlotIndexState; /* @source 0x801448ED */

void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F5EBC
 * @behavior Overlay entry handler: runs the shared front-end startup helper at
 *           0x8015C088, then resets the work record published through the
 *           pointer cell 0x80148208 by storing 4 into its byte at +1, 0 into
 *           its byte at 0x77 and 0 into its halfword at 0x7E. It then
 *           publishes into the shared byte 0x80146867 the position of that
 *           record inside the 0x98-byte record array based at 0x80146888, and
 *           finally writes 4 into the shared state entry byte 0x801448EB and 9
 *           into the shared substate byte 0x801448ED, leaving the middle byte
 *           0x801448EC untouched. Takes no arguments and returns 0.
 * @status partial
 * @match 58.97
 * @residual 23/39 at 156 bytes. First li a1,4 not a2. Third reload and halfword clear use a0, scale registers and clear schedule differ, srl instead of sra, mode store uses a1.
 *
 * The record index is an element difference between 0x98-byte record pointers.
 * The corresponding sequence in emi/world00/area032/13 at 0x801F3C18 and
 * emi/world00/area008/13 at 0x801F4424 uses the same pointer-difference form.
 * The nearest shape siblings are emi/world01/area068/13 at 0x801F3F48 and
 * emi/world01/area059/13 at 0x801F2F34. Their stored literals differ; this body
 * uses the literals encoded in its own span.
 */
s32 stateResetRecordEntry(
    void) {
  u8 index;
  u8 state;

  startFrontendSession();
  state = 4;
  workRecordPointerState->bytes[1] = state;
  state = 0;
  workRecordPointerState->bytes[0x77] = state;
  index = (u8)(workRecordPointerState - workRecordTable);
  *(u16 *)((u8 *)workRecordPointerState + 0x7E) = state;
  D_80146867 = index;
  state = 4;
  uiMode = state;
  index = 9;
  fairySlotIndexState = index;
  return 0;
}
