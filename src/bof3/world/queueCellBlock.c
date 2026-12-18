#include "bof3/bof3.h"

/* Shared UI element queue of the resident executable: it queues one element at
 * the passed x/y coordinate and size. The original passes the untruncated
 * doubled cell coordinates, so the prototype here stays wide. */
void func_801A4BC0(s32 x, s32 y, u32 size);

/* @source 0x801F4604
 * @behavior Grid cell block emitter: queues the four shared UI elements of the
 *           2x2 block around a grid cell through the shared UI element queue
 *           at 0x801A4BC0. It doubles the signed row and column arguments and
 *           queues the four corners (2*row+0xB, 2*col+0xB1), (2*row+0xC,
 *           2*col+0xB1), (2*row+0xB, 2*col+0xB2) and (2*row+0xC,
 *           2*col+0xB2), all at the caller size truncated to eight bits. Takes
 *           a signed row and
 *           column and an unsigned size, returns nothing; the 0x28-byte frame
 *           keeps $ra and $s0 through $s4 across the four calls.
 *
 * Name evidence: the body emits four queue calls in a 2x2 coordinate block
 *           around a grid cell whose origins 0xB and 0xB1 and doubled
 *           coordinates match the cell mapping used by the same target steps
 *           0x801F39E0 and 0x801F3BC0, while its callers draw the cell at the
 *           published record (0x801F3808) or every grid cell at its code size
 *           (0x801F46A8). The four-element block role is therefore a cell block
 *           queue rather than a general UI block.
 *
 * Shape: no byte-identical or near-identical twin exists. A scan of all 398
 *           extracted payloads under out/binaries found only this payload at
 *           offset 0x1A04 for the full 0xA4-byte span, and a second scan with
 *           every jal word masked found only the same self-hit. The range
 *           opens with its own addiu sp and closes with jr ra, so the data and
 *           carve levers are ineligible, and the target-wide data-candidates
 *           report ranked no candidate. The statement order follows the
 *           original bytes, with the shared four-call shape of the exact
 *           queueUiSquare sibling and the masked size argument placed in each
 *           call delay slot.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueCellBlock(
    s16 row, s16 col, u32 size) {
  s32 x;
  s32 y;
  u32 s;

  x = row * 2;
  y = col * 2;
  s = size & 0xFF;
  func_801A4BC0(x + 0xB, y + 0xB1, s);
  func_801A4BC0(x + 0xC, y + 0xB1, s);
  func_801A4BC0(x + 0xB, y + 0xB2, s);
  func_801A4BC0(x + 0xC, y + 0xB2, s);
}
