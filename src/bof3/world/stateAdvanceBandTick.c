#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Every block that stores through the
 * record re-reads this cell, because a store through the record may alias the
 * cell itself. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Band position table: the four bytes 0x12, 0x1D, 0x28 and 0x00 that lead the
 * overlay data blob mapped as bandPositionTable at 0x801F42C8. The band selector byte
 * at 0x0B of the work record indexes it, and the selected value is the first y
 * of the pair of shared UI markers queued when the tick expires. */
extern u8 bandPositionTable[]; /* @source 0x801F42C8 @kind data */

/* Shared marker queue of the main executable: x, y and size of one queued
 * shared UI element. */
void func_801A4BC0(s16 x, s16 y, u32 size);

/* Local polygon helper that emits the four texture-mapped quads of the work
 * record's position band. */
extern void renderStepBandQuads(void); /* @source 0x801F2EFC */

/* @source 0x801F2E3C
 * @behavior Handler index 2 of the overlay's state-byte-2 handler table at
 *           0x801F42DC, dispatched by callWorkStepTable at 0x801F2C04. It
 *           increments the work-record tick byte at 0x09, re-reads the
 *           scratchpad pointer cell 0x1F800044, adds 8 to record word 0x38 and
 *           compares the tick byte with 0x20 as an unsigned bound. While the
 *           tick reads below 0x20 it skips straight to the local polygon helper
 *           renderStepBandQuads at 0x801F2EFC. Once the tick reaches 0x20 it
 *           bumps record byte 0x02, the state handler index, and queues two
 *           shared UI markers through func_801A4BC0 at x 0x29 with y
 *           bandPositionTable[record byte 0x0B] and that value plus one at size 0,
 *           re-reading the pointer cell before each marker read. Both paths end
 *           in the renderStepBandQuads call. Takes no arguments and returns
 *           nothing; its 0x18-byte frame keeps the return address at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: the body is entry 2 of the state-byte-2 handler table
 * 0x801F42DC, advances the same work-record tick byte 0x09 and word 0x38 that
 * the exact siblings stateTickStepPolygons and stateAlternateParityPolygons
 * advance, and then runs the same band quad helper renderStepBandQuads. Unlike
 * those siblings it bounds the tick at 0x20 and queues the shared UI marker
 * pair from the band table bandPositionTable, so the name records the state handler
 * role, the band helper and the tick advance. The range opens on its own
 * prologue, ends on its own jr ra at 0x801F2EF4, and the next declared function
 * renderStepBandQuads starts at 0x801F2EFC.
 */
void stateAdvanceBandTick(void) {
  u8* work;
  u8* step;

  work = D_1F800044;
  work[9] = work[9] + 1;
  step = D_1F800044;
  *(s32*)(step + 0x38) = *(s32*)(step + 0x38) + 8;
  if (step[9] >= 0x20) {
    step[2] = step[2] + 1;
    func_801A4BC0(0x29, bandPositionTable[D_1F800044[0xB]], 0);
    func_801A4BC0(0x29, bandPositionTable[D_1F800044[0xB]] + 1, 0);
  }
  renderStepBandQuads();
}
