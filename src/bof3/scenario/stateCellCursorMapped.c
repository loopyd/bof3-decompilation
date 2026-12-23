#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared main-RAM cells this overlay reaches: the signed reference pair the two
 * 16.16 positions are measured against, the frame-buffer index byte, the
 * render-cell table entry run and the primitive cursor. */
extern s16 cellRefXState;
extern s16 cellRefYState;
extern u8 framePageIndexState;
extern u8 renderCellTable[]; /* @source 0x80142CC4 */

/* @source 0x801F8034
 * @behavior Maps two 16.16 position words onto one render-cell index: the index
 * is the high half of the first position minus the signed reference halfword at
 * cellRefXState, plus the high half of the second position minus the reference
 * halfword at cellRefYState, plus one per nonzero fractional half of either
 * position, plus the signed byte argument and one more when the second
 * position carries a fractional half. An index of 0x38 or more leaves the body
 * untouched, and so does a primitive arena that has no room for the requested
 * byte count below framePageIndexState * 0x9000 + 0x80028FCC. Otherwise the cell entry
 * at renderCellTable + ((framePageIndexState + 4) << 3) + index * 0x30 is read as a pointer,
 * the low 24 bits of its leading word are replaced with the low 24 bits of the
 * primitive cursor while its top byte stays, the cursor advances by that byte
 * count, and the entry is republished as the fifth argument's word. No call, no
 * scratchpad access and no stack frame. No payload holds a jal to this address
 * or a word equal to it, so its argument roles stay structural.
 * @status partial
 * @match 90.00
 * @residual 54 of 60 instructions match at 240 bytes. The X difference and
 *   sum share $t0 instead of the sum moving to $v1. The signed step then uses
 *   $v1 instead of $a0, and the increment applies to the sum rather than the
 *   step. The cursor store precedes the cell load and mask by two slots.
 */
void stateCellCursorMapped(
    u32 pos0, u32 pos1, s8 extra, s32 advance, s32 *packet) {
  u32 delta;
  u32 sum;
  u32 dy;
  s32 step;
  u32 offset;
  s32 *cell;
  u8 *primitive;

  sum = ((s32)pos0 >> 16) - cellRefXState;
  dy = ((s32)pos1 >> 16) - cellRefYState;
  if (pos0 & 0xFFFF) {
    dy++;
  }
  sum += dy;
  step = extra;
  delta = ((pos1 & 0xFFFF) ? step + 1 : step) + sum;

  if (delta >= 0x38) {
    return;
  }

  primitive = g_PrimCursor;
  if ((u8 *)(framePageIndexState * 0x9000 + 0x80028FCC) > (primitive + advance)) {
    offset = ((framePageIndexState + 4) << 3) + delta * 0x30;
    cell = *(s32 **)(renderCellTable + offset);
    g_PrimCursor = primitive + advance;
    *cell = (*cell & 0xFF000000) | ((u32)primitive & 0xFFFFFF);
    *(s32 **)(renderCellTable + offset) = packet;
  }
}
