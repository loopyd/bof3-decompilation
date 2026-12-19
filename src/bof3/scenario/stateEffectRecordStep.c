#include "bof3/bof3.h"
#include <rand.h>

extern void claimFreeRecord(void); /* @source 0x801D25EC @kind function */
extern s32 stepRecordTableDecay(s32 entry_value); /* @source 0x801D2634 @kind function */
extern u8 D_8014832E; /* @source 0x8014832E @kind unknown */

/* @source 0x801D1614
 * @behavior Work-state handler of this payload, entry 17 of the handler run
 * at 0x801D27CC, entry 14 of the run at 0x801D27D8 and entry 1 of the run at
 * 0x801D280C. It reads the work object pointer from scratchpad cell
 * 0x1F800044. When the object countdown byte at 0x09 is zero it claims a free
 * record through 0x801D25EC and re-arms that byte with (rand() & 0xF) + 0x18;
 * otherwise it decrements that byte by one. While the shared main-RAM effect
 * byte at 0x8014832E reads non-zero it steps the 16-entry record table
 * through 0x801D2634 with the value 0xF0; when that byte reads zero after the
 * optional call it advances the work byte at 0x01 by one. It takes no
 * arguments, returns nothing and its 0x18-byte frame only keeps $ra at 0x10
 * across the calls. Both the countdown store and the advancing store re-read
 * the pointer cell because stores through the loaded object pointer may alias
 * it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateEffectRecordStep(void) {
  u32 slot_offset;
  u8* work;

  slot_offset = 0x44u;
  work = PSX_REF(u8*, SPAD_BASE + slot_offset);
  if (work[9] == 0) {
    claimFreeRecord();
    PSX_REF(u8*, SPAD_BASE + slot_offset)[9] = (rand() & 0xF) + 0x18;
  } else {
    work[9]--;
  }
  if (D_8014832E != 0) {
    stepRecordTableDecay(0xF0);
  }
  if (D_8014832E == 0) {
    work = PSX_REF(u8*, SPAD_BASE + slot_offset);
    work[1]++;
  }
}
