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
 * project and render. */
extern u8* D_801F44A0;

void projectRingPoints(u8* record);
void renderRingQuadBands(u8* record);
void stepActiveTrailRecords(void);
void claimRotationHeadingTrail(void);

/* @source 0x801F2DE0
 * @behavior Overlay state handler, entry 2 of the six-word handler run based
 *           at 0x801F3DAC that this target dispatcher callWorkStepTable indexes
 *           with the state byte at +1 of the work record published at
 *           scratchpad cell 0x1F800044. It reloads the record base published
 *           in D_801F44A0 for the call to the ring projector at 0x801F30B0
 *           (projectRingPoints) and again for the ring band drawer at
 *           0x801F31A0 (renderRingQuadBands), then calls the eight-record table
 *           step loop at 0x801F3870 and the trail spawner at 0x801F395C
 *           (claimRotationHeadingTrail), both with no arguments. It then
 *           re-reads the scratch work record through the cell, decrements the
 *           countdown byte at +0x09 as an unsigned byte, and while that
 *           countdown stays nonzero returns. On the frame it reads zero it
 *           re-reads the cell to re-arm the countdown byte with 0x1E and again
 *           to increment the state byte at +0x01, handing the record to entry 3
 *           at 0x801F2E7C. Takes no arguments and returns nothing; its
 *           0x18-byte frame holds $ra at 0x10 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSpawnRingTrail(void) {
  u8* work;
  u8 countdown;

  projectRingPoints(D_801F44A0);
  renderRingQuadBands(D_801F44A0);
  stepActiveTrailRecords();
  claimRotationHeadingTrail();
  work = D_1F800044;
  countdown = (u8)(work[9] - 1);
  work[9] = countdown;
  if (countdown == 0) {
    D_1F800044[9] = 0x1E;
    D_1F800044[1]++;
  }
}
