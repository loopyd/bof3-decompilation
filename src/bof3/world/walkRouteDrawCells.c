#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell this overlay publishes. The original
 * materializes the cell with a fresh lui/lw pair at the entry, after the first
 * cell draw and at the final clear, so the body takes one pointer per read. */
extern u8* workRecordSlot; /* @source 0x1F800044 @kind data */

/* Shared route-step table: entry i holds the first-coordinate step at
 * walkStepXTable and the second-coordinate step at walkStepYTable, two bytes per
 * entry, so the original indexes it with the route byte times two. Both step
 * bytes are read unsigned here and sign-extended at use. */
extern u8 walkStepXTable[]; /* @source 0x80181B00 @kind table */
extern u8 walkStepYTable[]; /* @source 0x80181B01 @kind table */

/* Packed cell-code map inside this overlay's trailing data blob: two nibbles
 * per byte, four bytes per map column, addressed as column * 4 + row / 2. */
extern const u8 packedRouteCellMap[]; /* @source 0x801F5C18 @kind data */

/* Record published through the global pointer cell at 0x80148210: when the
 * walk moved at least one step its byte 7 takes the step count plus one. */
extern u8* workCounterRecordState; /* @source 0x80148210 @kind unknown */

/* Overlay cell block queue of this target and shared cue dispatcher of the
 * resident executable. */
void queueCellBlock(s32 row, s32 col, u32 size);
void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */

/* @source 0x801F3460
 * @behavior Route walk and cell draw step. It takes the signed halfword pair
 *           at bytes 0x36 and 0x3A of the work record published at scratchpad
 *           pointer cell 0x1F800044, subtracts the grid origins 0xB and 0xB1,
 *           halves both signed values and draws the starting cell through the
 *           overlay cell block queue at 0x801F4604 at size 0x10. It re-reads
 *           the record and takes its route byte at byte 8 masked with 0x7 to
 *           index the shared route-step pair at 0x80181B00 and 0x80181B01,
 *           then repeats: it adds both signed step bytes to the row and column
 *           and stops as soon as either truncated coordinate reaches 7 or the
 *           nibble of the packed cell map 0x801F5C18 at column * 4 + row / 2
 *           (low nibble on an odd row, high nibble on an even row) reads
 *           nonzero. While the nibble stays zero it adds four to its step
 *           counter, so a completed walk publishes the counter plus one into
 *           byte 7 of the record published at 0x80148210. It then clears word
 *           0x14 of the work record, draws the reached cell through the same
 *           cell block queue at size 0 and queues cue 0x203 through the shared
 *           cue dispatcher at 0x8015DF18. Takes no arguments and returns
 *           nothing; the 0x20-byte frame keeps $ra, $s0, $s1 and $s2.
 *
 * Name evidence: the step table 0x80181B00/0x80181B01 and packed cell map
 *           0x801F5C18 are the route-cell lookup the exact neighbour steps
 *           0x801F39E0 and 0x801F3BC0 already name, the published record
 *           0x80148210 is the same one 0x801F3BC0 counts into, and the body
 *           both walks that route and draws the starting and reached cells
 *           through 0x801F4604, so the name states the two actions.
 *
 * Shape: no byte-identical or near-identical twin exists. A scan of all 398
 *           extracted payloads under out/binaries found only this payload at
 *           offset 0x860 for the full 0x194-byte span, and a second scan with
 *           every jal word masked found only the same self-hit. The range opens
 *           with its own addiu sp and closes with jr ra, so the data and carve
 *           levers are ineligible, and the target-wide data-candidates report
 *           ranked no candidate. The body is seeded from the original bytes;
 *           the route lookup and packed-nibble indexing follow the same-target
 *           siblings requestRouteOffsetCell and walkUntilBlockedCount, with the
 *           cell draws going through the overlay cell block queue.
 * @status exact
 * @match 100.00
 * @residual none
 */
void walkRouteDrawCells(void) {
  s16 row;
  s16 col;
  u8* work;
  s32 route;
  u8 code;
  s8 steps;

  work = workRecordSlot;
  row = (*(s16*)(work + 0x36) - 0xB) >> 1;
  col = (*(s16*)(work + 0x3A) - 0xB1) >> 1;
  steps = 0;
  queueCellBlock(row, col, 0x10);
  work = workRecordSlot;
  route = (work[8] & 7) * 2;
  while (1) {
    if ((u16)(row += (s8)walkStepXTable[route]) >= 7) {
      break;
    }
    if ((u16)(col += (s8)walkStepYTable[route]) >= 7) {
      break;
    }
    if (row & 1) {
      const u8* cell = packedRouteCellMap + (s16)col * 4;
      code = cell[(s16)row / 2] & 0xF;
    } else {
      const u8* cell = packedRouteCellMap + (s16)col * 4;
      code = cell[(s16)row / 2] >> 4;
    }
    if (code != 0) {
      break;
    }
    steps += 4;
  }
  if ((u8)steps != 0) {
    workCounterRecordState[7] = steps + 1;
  }
  *(s32*)(SPAD_PTR_SLOT(u8, 0x44) + 0x14) = 0;
  queueCellBlock((s16)row, (s16)col, 0);
  queueFrontendCue(0x203);
}
