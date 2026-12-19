#include "bof3/bof3.h"

/* Work record pointer published at the scratchpad cell 0x1F800044. Declared
 * plain, not volatile: the original re-materialises the cell address and
 * reloads the pointer for the countdown group and then for the state advance,
 * which the plain cell already forces. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* @source 0x801F44A0 @kind data
 * Base pointer of the work record this overlay publishes for itself: entry 0
 * of the handler run at 0x801F3DAC stores the literal 0x800E4800 into this
 * cell, and the later entries of the same run read it back as the base to
 * project, render and expand. */
extern u8* D_801F44A0;

void projectRingPoints(u8* record);
void renderRingQuadBands(u8* record);
void renderFacingAroundPoint(u8* record);
void stepActiveTrailRecords(void);

/* @source 0x801F2E7C
 * @behavior Overlay state handler, entry 3 of the six-word handler run based
 *           at 0x801F3DAC that this target dispatcher callWorkStepTable indexes
 *           with the state byte at +1 of the work record published at
 *           scratchpad cell 0x1F800044. It loads the record base published in
 *           D_801F44A0, adds 0x30 to the halfword at +0x20, stores the sum
 *           back, and when the signed 16-bit sum is not below 0x181, that is
 *           when it reaches or passes 0x181, stores 0x180 into that halfword.
 *           It then reloads the base for the ring projector at 0x801F30B0
 *           (projectRingPoints), the ring band drawer at 0x801F31A0
 *           (renderRingQuadBands) and the fan drawer at 0x801F33DC
 *           (renderFacingAroundPoint), calls the eight-record table step loop
 *           at 0x801F3870 with no arguments, and re-reads the scratch work
 *           record through the cell to decrement the countdown byte at +0x09
 *           as an unsigned byte. While that countdown stays nonzero it returns;
 *           on the frame it reads zero it re-reads the cell to re-arm the
 *           countdown byte with 0x78 and again to increment the state byte at
 *           +0x01, handing the record to entry 4 at 0x801F2F50. Takes no
 *           arguments and returns nothing; its 0x18-byte frame holds $ra at
 *           0x10 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateExpandRingRadius(void) {
  u8* record;
  u8* work;
  u8 countdown;
  s32 radius;

  record = D_801F44A0;
  radius = *(u16*)(record + 0x20) + 0x30;
  *(u16*)(record + 0x20) = radius;
  if ((s16)radius >= 0x181) {
    *(u16*)(record + 0x20) = 0x180;
  }
  projectRingPoints(D_801F44A0);
  renderRingQuadBands(D_801F44A0);
  renderFacingAroundPoint(D_801F44A0);
  stepActiveTrailRecords();
  work = D_1F800044;
  countdown = (u8)(work[9] - 1);
  work[9] = countdown;
  if (countdown == 0) {
    D_1F800044[9] = 0x78;
    D_1F800044[1]++;
  }
}
