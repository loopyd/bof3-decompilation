#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Inline access keeps the original
 * per-group pointer-cell loads through the fixed address 0x1F800044. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */

/* Shared mode flag written when the palette-stage countdown reaches zero. */
extern u8 D_80146867; /* @source 0x80146867 @kind unknown */

/* Shared work-entity cursor pointing at the selected entry of the entity table
 * at 0x80146888. */
extern u8 *workRecordCursorState; /* @source 0x80146884 @kind unknown */

/* Shared overlay release helper at 0x8015C058. */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */

/* Overlay radial shade fan drawer at 0x801F2ED4. */
void renderWedgesFadingBlack(s32 arg0, s32 arg1);

/* @source 0x801F3504
 * @behavior Decrements scratchpad work-record byte +0xA read through pointer
 *           cell 0x1F800044. When the decremented byte is zero it stores 1 into
 *           the shared mode byte 0x80146867, writes 0 to record byte +4, loads
 *           the shared work-entity cursor at 0x80146884 and clears bit 0 of its
 *           byte +0x74, reloads that cursor and increments its unsigned
 *           halfword +0x7E, then calls the shared overlay release helper at
 *           0x8015C058. Every path then reloads the record and calls the
 *           overlay fan drawer at 0x801F2ED4 with radius ten times record byte
 *           +0xA and shade 0xFF. Takes no arguments and returns nothing; the
 *           0x18-byte frame holds ra at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCountdownReleaseFan(void) {
  u8 *shared;

  scratchpadWorkPointer[0xA] = scratchpadWorkPointer[0xA] - 1;
  if (scratchpadWorkPointer[0xA] == 0) {
    D_80146867 = 1;
    scratchpadWorkPointer[4] = 0;
    shared = workRecordCursorState;
    shared[0x74] = shared[0x74] & 0xFE;
    shared = workRecordCursorState;
    *(u16 *)(shared + 0x7E) = *(u16 *)(shared + 0x7E) + 1;
    releaseFrontendOverlay();
  }
  renderWedgesFadingBlack(scratchpadWorkPointer[0xA] * 10, 0xFF);
}
