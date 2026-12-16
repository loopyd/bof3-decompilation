#include "bof3/scenario/scena00_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F82B4
 * @behavior Runs one frame of the scratchpad work object's entry-effect fade
 * for dispatch byte 0x09 (entry 9, the word at 0x801FC9D0, of the per-frame
 * handler table at 0x801FC9AC indexed by byte 0x01 of that object published at
 * 0x1F800044): when the object's byte at offset 0x09 is non-zero it runs
 * renderEntrySpinShapes, advances the object's word at offset 0x0C by 4 while that word
 * is below 0x80, raises its word at offset 0x10 by 2 while that word is below
 * 0xB6 and otherwise pins the word at 0xB6, then decrements the byte at offset
 * 0x09 by one; when the byte at offset 0x09 is already zero the frame is just
 * the shared stateClearWorkHead work-flag reset. Takes no arguments and returns
 * nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateEntryFadeTick(void) {
  if (scratchpadWorkPointer[0x09] != 0) {
    renderEntrySpinShapes();

    if (*(s32 *)(scratchpadWorkPointer + 0x0C) < 0x80) {
      *(s32 *)(scratchpadWorkPointer + 0x0C) += 4;
    }

    if (*(s32 *)(scratchpadWorkPointer + 0x10) < 0xB6) {
      *(s32 *)(scratchpadWorkPointer + 0x10) += 2;
    } else {
      *(s32 *)(scratchpadWorkPointer + 0x10) = 0xB6;
    }

    scratchpadWorkPointer[0x09] -= 1;
  } else {
    stateClearWorkHead();
  }
}
