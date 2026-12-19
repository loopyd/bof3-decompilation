#include "bof3/scenario/sce10eff_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801D1544
 * @behavior Advances byte 11 of the scratchpad work object, increments its word
 * counter at offset 0x0C and publishes the counter's low seven bits shifted left
 * 5 as the angle offset in the scratchpad cell at 0x1F800004 together with the
 * fixed 0x20 block size in the cell at 0x1F800000, then scales the local rotation
 * results mathCosineFixed/mathSineFixed by that block size, adds them to the
 * 0x34/0x38 coordinate pair cached in the object at 0x801D2744 and stores those
 * sums in the work object, and finally counts down byte 10; when that countdown
 * reaches zero it advances byte 11 of the object cached at 0x801D2744 and calls
 * stateClearWorkHead.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceOrbitOuterProgress(void) {
  ScenarioSce10effScratch* work;
  volatile s32* slot;
  s32 counter;
  s32 phase;
  s32 delta;

  ((u8*)scratchpadWorkPointer)[0x0b]++;

  counter = scratchpadWorkPointer->unk_0c + 1;
  phase = (counter & 0x7f) << 5;
  scratchpadWorkPointer->unk_0c = counter;
  slot = &scratchpadAngleState;
  *slot = phase;
  scratchpadTypeFlagsTable = 0x20;

  delta = mathCosineFixed(phase) * scratchpadTypeFlagsTable;
  scratchpadWorkPointer->unk_34 = *(s32*)(orbitOriginPointerState + 0x34) + delta;
  delta = mathSineFixed(*slot) * scratchpadTypeFlagsTable;
  work = scratchpadWorkPointer;
  work->unk_38 = *(s32*)(orbitOriginPointerState + 0x38) + delta;
  if (--((u8*)work)[0x0a] == 0u) {
    orbitOriginPointerState[0x0b]++;
    stateClearWorkHead();
  }
}
