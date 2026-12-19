#include "bof3/battle/battle03_internal.h"

/* @source 0x801DF914
 * @behavior Arms the scratch two-stage timer pair. When the current local work
 * record word +0x128 carries bit 0x2 the pair bytes +0x09 and +0x0A take the
 * value of the byte table dragonFormTimers selected by the global byte
 * dragonFormCode; otherwise they take the value of the byte table
 * workKindTimers selected by that record's kind byte +0x79. Both paths then submit
 * effect id scratch byte +0x08 plus 0x0C through func_8014D8D4, run
 * localReadyOrHelper1 and advance the scratch state byte +0x01. The handler is
 * installed for the local substeps 2..12 of the localSelectionHandlers table dispatched by
 * driveLocalSelectState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armScratchTimerPair(void) {
  Battle03LocalWork* work;
  u8*                index;

  work = publishedWorkRecordState;
  if ((work->unk_128 & 0x2u) != 0u) {
    index = &dragonFormCode;
    D_1F800044->unk_09 = dragonFormTimers[*index];
    D_1F800044->pad_0a[0] = dragonFormTimers[*index];
  } else {
    D_1F800044->unk_09 = workKindTimers[work->unk_79];
    D_1F800044->pad_0a[0] = workKindTimers[publishedWorkRecordState->unk_79];
  }
  func_8014D8D4(D_1F800044->unk_08 + 0x0Cu);
  localReadyOrHelper1();
  D_1F800044->unk_01++;
}
