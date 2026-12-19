#include "bof3/bof3.h"

extern int rand(void);

/* Scratchpad work-object pointer cell. Every access re-materialises the cell,
 * because the original loads it with its own `lui`/`lw` pair before each of the
 * three record accesses. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */
/* Shared frame counter; the original reads it once into a saved register and
 * keeps only bit 1. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
/* Two-entry, two-byte-wide selection record run between the step and the
 * sequence handler tables of this payload: the first byte of each record is the
 * sequence id and the second byte rides along into work byte 0x2A. Splat names
 * the two columns as separate byte bases. */
extern u8 D_801F40F8[]; /* @source 0x801F40F8 @kind data */
extern u8 D_801F40F9[]; /* @source 0x801F40F9 @kind data */
/* Shared record pointer whose +0x0A halfword is this step's countdown. */
extern u16* workCounterRecordState; /* @source 0x80148210 @kind unknown */

/* Shared work-sequence selector of the resident EXE image. */
u32 func_8014D8D4(u8 arg0);

/* @source 0x801F2DBC
 * @behavior Overlay step handler and entry 0 of the two-word handler table at
 *           0x801F40F0 that the dispatcher callStepTableHandler indexes with
 *           work byte 0x04; entry 1 of that table is advanceSelectionCountdown.
 *           The body reads the shared frame counter at 0x80143E6C once, keeps
 *           bit 0x2 of it and shifts that bit down to 0 or 1, then doubles the
 *           result into the byte offset of the two-entry selection record run
 *           at 0x801F40F8 whose records are (sequence 1, second byte 1) and
 *           (sequence 0, second byte 1). It writes rand() & 7 into work byte
 *           0x0A through the scratchpad pointer cell 0x1F800044, passes the
 *           selected record's first byte to the shared work-sequence selector
 *           func_8014D8D4, copies the selected record's second byte (the same
 *           offset in the 0x801F40F9 column) into work byte 0x2A after a fresh
 *           load of the pointer cell, writes 1 into work byte 0x04 so the next
 *           frame dispatches through the same table to
 *           advanceSelectionCountdown, and finally reloads the shared record
 *           pointer at 0x80148210 and
 *           subtracts 2 from its +0x0A halfword. Takes no arguments and returns
 *           nothing; its 0x18-byte frame keeps $s0, which holds the doubled
 *           index live across both calls, and $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectStepFrameParity(void) {
  u32 slot;

  slot = (D_80143E6C & 2u) >> 1;
  D_1F800044[0xA] = rand() & 7;
  func_8014D8D4(D_801F40F8[slot * 2]);
  D_1F800044[0x2A] = D_801F40F9[slot * 2];
  D_1F800044[4] = 1;
  workCounterRecordState[5] -= 2;
}
