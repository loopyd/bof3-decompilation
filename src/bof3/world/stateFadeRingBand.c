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
 * project, render and fade. */
extern u8* D_801F44A0;

void projectRingPoints(u8* record);
void renderRingQuadBands(u8* record);
void stateClearBaseRecord(void);

/* @source 0x801F2D34
 * @behavior Overlay state handler, entry 1 of the six-word handler run based
 *           at 0x801F3DAC that this target dispatcher callWorkStepTable indexes
 *           with the state byte at +1 of the work record published at
 *           scratchpad cell 0x1F800044. It loads the record base published in
 *           D_801F44A0 and advances the band shade byte at +0x23 by 3, then
 *           reloads that base for the call to the ring projector at 0x801F30B0
 *           (projectRingPoints) and again for the call to the ring band drawer
 *           at 0x801F31A0 (renderRingQuadBands). It then re-reads the scratch
 *           work record through the cell, decrements the countdown byte at
 *           +0x09 as an unsigned byte, and while that countdown stays nonzero
 *           returns. On the frame it reads zero it calls the base record clear
 *           stateClearBaseRecord, and then re-reads the cell twice more to
 *           re-arm the countdown byte with 0x78 and increment the state byte at
 *           +0x01, handing the record to entry 2 at 0x801F2DE0. Takes no
 *           arguments and returns nothing; its 0x18-byte frame holds $ra at
 *           0x10 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFadeRingBand(void) {
  u8* record;
  u8* work;
  u8 countdown;

  record = D_801F44A0;
  record[0x23] += 3;
  projectRingPoints(D_801F44A0);
  renderRingQuadBands(D_801F44A0);
  work = D_1F800044;
  countdown = (u8)(work[9] - 1);
  work[9] = countdown;
  if (countdown == 0) {
    stateClearBaseRecord();
    D_1F800044[9] = 0x78;
    D_1F800044[1]++;
  }
}
