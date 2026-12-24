#include "bof3/battle/battle15_internal.h"

/* @behavior Maps two 16.16 battle positions onto the render cell table: the
 * cell index is the sum of both position halves minus the s16 reference pair at
 * cellRefXState/cellRefYState, plus the extra byte and one per nonzero fractional
 * half. An out-of-table cell, or a cell whose block does not fit below the
 * primitive-arena limit (framePageIndexState * 0x9000 + 0x80028FCC), rolls the primitive
 * cursor back by rows * stride bytes. Otherwise, for each of rows iterations it
 * finds the largest remaining key in list[0..rows), clears that key, ORs the
 * low 24 bits of the packet at packet + best * stride into the code word of the
 * packet cell held by the cell's render table entry (renderCellTable), and stores
 * that packet back into the entry.
 * @source 0x800AF0F8
 * @status partial
 * @match 99.10
 * @residual 110/111 instructions, 444 bytes. At +0x4C the second fractional
 *   carry increments extra in $t0 instead of its zero-extended copy in $a0.
 */
void renderLinkCellPackets(u32 pos0, u32 pos1, s32 *list, u8 *packet, u8 rows,
                           u8 stride, u8 extra) {
  u32 delta;
  u32 dy;
  u32 sum;
  u32 adjustment;
  u32 row;
  u32 i;
  s32 best;
  s32 *cell;
  s32 *slot;
  u32 offset;
  u32 page;
  struct PacketTag {
    unsigned address : 24;
    unsigned code : 8;
  };

  delta = ((s32)pos0 >> 16) - cellRefXState;
  dy = ((s32)pos1 >> 16) - cellRefYState;
  if (pos0 & 0xFFFF) {
    dy++;
  }
  adjustment = extra;
  sum = delta + dy;
  if (pos1 & 0xFFFF) {
    delta = sum + (u16)(extra + 1);
  } else {
    delta = sum + adjustment;
  }

  if (delta >= 0x38) {
    g_PrimCursor -= stride * rows;
    return;
  }
  if ((u8 *)(framePageIndexState * 0x9000 + 0x80028FCC) > g_PrimCursor + stride) {
    page = framePageIndexState;
    row = 0;
    while (row < rows) {
      best = 0;
      i = 0;
      while (i < rows) {
        if (list[best] < list[i]) {
          best = i;
        }
        i++;
      }
      if (list[best] != 0) {
        list[best] = 0;
        slot = (s32 *)(packet + best * stride);
        offset = ((page + 4) << 3) + delta * 0x30;
        cell = *(s32 **)(renderCellTable + offset);
        ((struct PacketTag *)cell)->address = (u32)slot;
        *(s32 **)(renderCellTable + offset) = slot;
      }
      row++;
    }
  } else {
    g_PrimCursor -= rows * stride;
  }
}
