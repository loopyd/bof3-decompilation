#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Every block that stores through the
 * record re-reads this cell, because a store through the record may alias the
 * cell itself. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Band position table: the four bytes 0x12, 0x1D, 0x28 and 0x00 that lead the
 * overlay data blob mapped as bandPositionTable at 0x801F42C8. The band selector byte
 * at 0x0B of the work record indexes it, and the selected value feeds record
 * word 0x38 before the shift. */
extern u8 bandPositionTable[]; /* @source 0x801F42C8 @kind data */

/* Band flag-bank index table: the four bytes 0x03, 0x14, 0x14 and 0x00 at
 * 0x801F42CC, indexed by the same band selector. Entry k selects the 8-byte
 * flag record at scenarioFlagBankTable + 8 * entry; entry 1 selects 0x80144F28 and entry
 * 0 selects 0x80144EA0. */
extern u8 D_801F42CC[]; /* @source 0x801F42CC @kind data */

/* Band flag-id table: the four bytes 0x04, 0x83, 0x84 and 0x00 at
 * 0x801F42D0, indexed by the band selector. */
extern u8 D_801F42D0[]; /* @source 0x801F42D0 @kind data */

/* Base of the shared main-RAM flag records: each band index from D_801F42CC
 * is multiplied by the 8-byte record stride and added to this base. */
extern u8 scenarioFlagBankTable[]; /* @source 0x80144E88 @kind data */

/* Shared flag tester of the main executable: first argument is a flag record
 * base, second is the flag id, answer nonzero when the flag reads set. */
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */

/* Shared marker queue of the main executable: x, y and size of one queued
 * shared UI element. */
void func_801A4BC0(s16 x, s16 y, u32 size);

/* Local polygon helper that emits the four texture-mapped quads of the work
 * record's position band. */
extern void renderStepBandQuads(void); /* @source 0x801F2EFC */

/* Local polygon helper that emits the work record's quad pair at an offset of
 * sixteen from the position word. */
extern void renderFixedOffsetQuad(void); /* @source 0x801F3064 */

/* @source 0x801F2C48
 * @behavior Handler index 0 of the overlay's state-byte-2 handler table at
 *           0x801F42DC, dispatched by callWorkStepTable at 0x801F2C04. It first
 *           copies the low byte of work-record halfword 0x36 into the record
 *           byte at 0x0B, the band selector, then re-reads the scratchpad
 *           pointer cell 0x1F800044 and tests the flag that the two four-entry
 *           band tables name for that selector: bank record at scenarioFlagBankTable +
 *           8 * D_801F42CC[selector] and flag id D_801F42D0[selector] through
 *           the shared flag tester testSharedFlagBit. When that flag reads set it
 *           stores 3 into record byte 0x02 and bandPositionTable[selector] + 2 into
 *           record word 0x38. When it reads clear it increments record byte
 *           0x02, stores bandPositionTable[selector] into record word 0x38, and queues
 *           two shared UI markers through func_801A4BC0 at x 0x29 with y
 *           bandPositionTable[selector] and bandPositionTable[selector] + 1 at size 0x50. Both
 *           arms converge on one tail that re-reads the pointer cell, writes
 *           -0x2B80 into record word 0x34, rewrites record word 0x38 as that
 *           word shifted left seven minus 0x4040, and calls the two local quad
 *           helpers renderStepBandQuads at 0x801F2EFC and renderFixedOffsetQuad
 *           at 0x801F3064. Takes no arguments and returns nothing; its 0x18-byte
 *           frame keeps the return address at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: the body is entry 0 of the state-byte-2 handler table
 * 0x801F42DC that callWorkStepTable indexes with the work-record state byte at
 * 0x02, and its only branch selects the band position from the band table
 * bandPositionTable after probing the band flag named by D_801F42CC and D_801F42D0.
 * The flag record base confirms the reading: scenarioFlagBankTable + 8 * 3 is 0x80144EA0,
 * the bank base the exact sibling stateTickStepPolygons tests flag 5 of, and
 * scenarioFlagBankTable + 8 * 0x14 is 0x80144F28, the bank base the field-record sources
 * name. The tail stores the same -0x2B80 work position word that exact sibling
 * stateAlternateParityPolygons uses and calls the same two local polygon
 * helpers, so the name records the state handler role, the flag test and the
 * band selection. The range opens on its own prologue, ends on its own jr ra at
 * 0x801F2DA0, and the next declared function starts at 0x801F2DA8.
 */
void stateSelectFlagBand(void) {
  u8* work;
  u8* step;
  u8* tail;
  u8 band;
  s32 position;

  work = D_1F800044;
  work[0xB] = *(u16*)(work + 0x36);
  band = D_1F800044[0xB];
  if (testSharedFlagBit((u32)(scenarioFlagBankTable + (D_801F42CC[band] << 3)),
                    D_801F42D0[band]) != 0) {
    work = D_1F800044;
    work[2] = 3;
    work = D_1F800044;
    *(s32*)(work + 0x38) = bandPositionTable[work[0xB]] + 2;
  } else {
    work = D_1F800044;
    work[2] = work[2] + 1;
    step = D_1F800044;
    *(s32*)(step + 0x38) = bandPositionTable[step[0xB]];
    func_801A4BC0(0x29, bandPositionTable[step[0xB]], 0x50);
    func_801A4BC0(0x29, bandPositionTable[D_1F800044[0xB]] + 1, 0x50);
  }
  tail = D_1F800044;
  position = *(s32*)(tail + 0x38);
  *(s32*)(tail + 0x34) = -0x2B80;
  *(s32*)(tail + 0x38) = (position << 7) - 0x4040;
  renderStepBandQuads();
  renderFixedOffsetQuad();
}
