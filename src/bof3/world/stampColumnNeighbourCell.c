#include "bof3/bof3.h"

/* Shared flag tester of the main executable, the same probe the neighbouring
 * handlers of this overlay call. */
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */

/* The overlay record draw routine this step finishes with, called with mode 1.
 * It is a later code span of this same overlay. */
void renderCellOrientedQuad(s32 arg0);

/* Flag bank of the main executable, probed at the record cursor byte 0x0B. */
extern u8 D_80144ED0; /* @source 0x80144ED0 @kind unknown */

/* Work record pointer cell of the scratchpad. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind bss */

/* Resident map base pointer shared with the steps at 0x801F3FD0 and 0x801F4610. */
extern u32 stampMapBase; /* @source 0x8014931C @kind unknown */

/* @source 0x801F3748
 * @behavior Byte-2 state handler that the first byte-2 dispatch table of this
 *           overlay (0x801F516C, indexed by the dispatcher at 0x801F3014)
 *           lists at entry 5. Reads the work record published at the scratchpad
 *           pointer cell 0x1F800044, takes its cursor byte 0x0B as the flag
 *           number and probes that flag in the bank at 0x80144ED0 through the
 *           shared flag tester testSharedFlagBit; when the flag is clear only the
 *           draw call runs. When the flag is set it stamps 0xA1 into the map
 *           byte of the record column at offset 0x36 for the row at offset
 *           0x3A, addressed through the resident map base pointer 0x8014931C
 *           scaled by the resident map row stride byte 0x80104000, then stamps
 *           the same 0xA1 into one neighbouring cell chosen by the record
 *           route byte at offset 0x08: the row below when that route byte is
 *           zero, otherwise the cell at the column advanced by the route byte.
 *           It then stores 1 into the record state byte at offset 0x02 so the
 *           next dispatch takes entry 1 of the same table. Every path finishes
 *           with the overlay record draw routine 0x801F381C called with mode 1.
 *           Takes no arguments and returns nothing; the record pointer is
 *           loaded before the frame is created, the 0x18-byte frame only keeps
 *           $ra at 0x10 across the draw call, and the record cell is reloaded
 *           for each of the three uses. The row stride byte is addressed
 *           through one pointer local so a single base serves both stamps, as
 *           the original materialises 0x80104000 once and reloads only the
 *           byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stampColumnNeighbourCell(
    void) {
  u8* stride;
  s32 col;

  if (testSharedFlagBit((u32)&D_80144ED0, scratchpadWorkPointer[0xB]) != 0) {
    stride = PSX_PTR(u8, 0x80104000u);
    *(u8*)(stampMapBase + FIELD_REF(s16, scratchpadWorkPointer, 0x3A) * stride[0] +
           FIELD_REF(s16, scratchpadWorkPointer, 0x36)) = 0xA1;

    col = FIELD_REF(s16, scratchpadWorkPointer, 0x36) +
          FIELD_REF(u8, scratchpadWorkPointer, 0x08);
    *(u8*)(stampMapBase +
           (FIELD_REF(s16, scratchpadWorkPointer, 0x3A) +
            (FIELD_REF(u8, scratchpadWorkPointer, 0x08) ? 0 : 1)) * stride[0] +
           col) = 0xA1;

    FIELD_REF(u8, scratchpadWorkPointer, 0x02) = 1;
  }

  renderCellOrientedQuad(1);
}
