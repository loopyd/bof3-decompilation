#include "bof3/bof3.h"

extern u8* workObjectPointer; /* @source 0x1F800044 @kind unknown */
void renderRotatingCircleLines(u8* words, s32 unused, s32 offset, s32 mode);
/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F9D30
 * @behavior Per-frame work-state handler for work byte 1 == 11: it is entry 11
 * of the overlay handler sub-table at 0x801FE908 that
 * callWorkStateHandler3 indexes with that byte
 * (entry 40 of the handler run at 0x801FE894). It adds 0x10000 to work word
 * 0x38, adds work word 0x14 into work word 0x3C, subtracts 0x200000 from word
 * 0x14, and calls the overlay effect helper at 0x801F9F8C with work address
 * 0x34 and 0x20, 8, 4. After the call it reloads the scratchpad work pointer
 * from slot 0x1F800044 and calls the shared work-flag reset helper at
 * 0x80196070 when the signed word 0x38 reads above 0x18FFFF. It takes no
 * arguments, returns nothing, and the 0x18-byte frame only holds $ra across
 * the calls; the field roles stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRiseSignedReset(void) {
  u8* work;
  u8* nextWork;

  work = workObjectPointer;
  *(u32*)(work + 0x38) += 0x10000u;
  *(u32*)(work + 0x3C) += *(u32*)(work + 0x14);
  *(u32*)(work + 0x14) -= 0x200000u;
  renderRotatingCircleLines(work + 0x34, 0x20, 8, 4);
  nextWork = workObjectPointer;
  if (*(s32*)(nextWork + 0x38) > 0x18FFFF) {
    stateClearWorkHead();
  }
}
