#include "bof3/bof3.h"

/* Shared world-marker queue of the main executable, outside this payload: this
 * target's generated undefined_funcs_auto.txt binds the address, so the raw
 * name stays and no map row is owed. Its first two arguments are the map cell
 * and its third the attribute word the queue copies into the cell. */
void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F4300
 * @behavior Queues one run of shared map markers from a five-byte record
 *           pointer and a mode byte. It reads record byte 2 into one value and
 *           splits it into the low-seven-bit count and the high direction bit
 *           0x80. When that direction bit is set the run walks the row: for
 *           each index below the count it calls func_801A4BC0 with x equal to
 *           record byte 0 plus the index and y equal to record byte 1. When the
 *           direction bit is clear the run walks the column instead, passing
 *           record byte 0 as x and record byte 1 plus the index as y. The
 *           attribute argument of each call is record byte 3 when the second
 *           argument is nonzero and record byte 4 when it is zero. Both loops
 *           keep a byte counter, call first and test the byte against the count
 *           afterwards, so a zero count queues nothing. Takes a record pointer
 *           and a mode byte and returns nothing; its 0x28-byte frame keeps ra
 *           and the four saved registers.
 *
 * Naming evidence: the four jal words of this body all target the shared map
 *   marker queue func_801A4BC0, which the exact world lifts of the
 *   queueMarkerBlock and queueBlockElementsSize bodies name as the marker
 *   queue, and this body is the generic run emitter the two callers at
 *   0x801F3B04 and 0x801F3D28 of this overlay drive with a five-byte record.
 *   The record bytes carry run coordinates, direction, count and two
 *   attribute alternatives, so the three tokens keep the queue verb, the
 *   marker object and the run shape.
 *
 * Shape evidence: the record-and-mode argument pair and the two-arm loop come
 *   from this span own bytes; one payload scan over out/binaries found these
 *   256 bytes at offset 0x1700 in this payload alone, so no byte-identical twin
 *   exists to clone.
 *
 * Representation: the count mask stays in a temporary ahead of the direction
 *   branch and is narrowed to its byte once per arm, and the coordinate sum
 *   names the byte index first so the emitted `addu` keeps the coordinate in
 *   its source slot. Measured shapes, all on the same owning compiler: a byte
 *   count local with a count bound gave 46 of 64 instructions at 240 bytes with
 *   first difference at the count mask, a word count with a narrowed bound 44
 *   at 240, a halfword count 44 at 244, an inline mask with no count local 47
 *   at 252, a per-arm count assignment 43 at 236, and a byte count with a
 *   redundant narrowed bound 46 at 240. Naming the mask in the bound beside the
 *   recorded count mask reached 62 of 64 at the original 256 bytes with first
 *   difference at the coordinate `addu` operands, and swapping the sum to index
 *   first closed it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueMarkerRun(
    u8* record,
    u8 mode) {
  u8 flags;
  u8 count;
  u8 i;

  flags = record[2];
  count = flags & 0x7F;
  if ((flags & 0x80) != 0) {
    for (i = 0; i < (flags & 0x7F); i++) {
      func_801A4BC0(i + record[0], record[1], mode != 0 ? record[3] : record[4]);
    }
  } else {
    for (i = 0; i < (flags & 0x7F); i++) {
      func_801A4BC0(record[0], i + record[1], mode != 0 ? record[3] : record[4]);
    }
  }
}
