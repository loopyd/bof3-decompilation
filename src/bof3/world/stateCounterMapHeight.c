#include "bof3/world/area03004_internal.h"

/* @behavior AREA030 work-byte-3 handler-table entry 0 at 0x801E2210: clears the three
 * overlay flag bytes D_801E3200, retreatPanelXTo132 and extraIconFlagState, stores 5 in byte
 * 0x29 of the scratch work record published at the scratchpad cursor
 * 0x1F800044, publishes the map height sampled through sampleMapHeight at the
 * record x at +0x34 and y at +0x38 into its signed counter at +0x3E, requests
 * the resource 0xA with the second argument 2 through func_8014D6DC while byte
 * 0x79 of the record at publishedWorkRecordState is clear and selects active-work sequence
 * 0xB through selectActiveWorkSequence otherwise, and finally advances the
 * record dispatch byte 3.
 * @source 0x801D9B9C
 * @status exact
 * @match 100.00
 * @residual none
 * Live audit is instruction- and byte-exact: 44/44 instructions, 176 bytes.
 * One cursor variable per scratchpad reload point keeps the four original reads
 * of 0x1F800044 separate. The `level` copy of publishedWorkRecordState is issued before the
 * record counter store, which is the original order: the guard pointer load
 * (`lw $a0`) fills the delay slot of the cursor reload and the byte load lands
 * after `sh $v0,0x3E($v1)`. Testing `publishedWorkRecordState[0x79]` directly instead leaves
 * the pointer load after the store, adding two instructions (a delay-slot nop
 * for the cursor reload and one for the pointer reload).
 */
void stateCounterMapHeight(void)
{
  u8* work;
  u8* args;
  u8* record;
  u8* level;
  u8* phase;
  s16 distance;

  work = scratchpadWorkPointer;
  D_801E3200 = 0;
  retreatPanelXTo132 = 0;
  extraIconFlagState = 0;
  work[0x29] = 5;
  args = scratchpadWorkPointer;
  distance = sampleMapHeight(*(s32*)(args + 0x34), *(s32*)(args + 0x38));
  record = scratchpadWorkPointer;
  level = publishedWorkRecordState;
  *(s16*)(record + 0x3E) = distance;
  if (level[0x79] == 0) {
    func_8014D6DC(0xA, 2);
  } else {
    selectActiveWorkSequence(0xB);
  }
  phase = scratchpadWorkPointer;
  phase[3] = (u8)(phase[3] + 1u);
}
