#include "bof3/bof3.h"

extern u8* workObjectPointer; /* @source 0x1F800044 @kind unknown */
void renderRotatingCircleLines(u8* words, s32 unused, s32 offset, s32 mode);
/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F9C58
 * @behavior Per-frame work-state handler for work byte 1 == 9: it is entry 9
 * of the overlay handler sub-table at 0x801FE908 that
 * callWorkStateHandler3 indexes with that byte
 * (entry 38 of the handler run at 0x801FE894). It adds 0x10000 to work word
 * 0x38, adds work word 0x14 into work word 0x3C, subtracts 0x200000 from word
 * 0x14, and calls the overlay effect helper at 0x801F9F8C with work address
 * 0x34 and 0x20, 8, 0. After the call it reloads the scratchpad work pointer
 * from slot 0x1F800044 and calls the shared work-flag reset helper at
 * 0x80196070 when word 0x34 reads 0xF0000. It takes no arguments, returns
 * nothing, and the 0x18-byte frame only holds $ra across the calls; the field
 * roles stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRiseEqualityReset(void) {
  u8* work;
  u8* nextWork;

  work = workObjectPointer;
  *(u32*)(work + 0x38) += 0x10000u;
  *(u32*)(work + 0x3C) += *(u32*)(work + 0x14);
  *(u32*)(work + 0x14) -= 0x200000u;
  renderRotatingCircleLines(work + 0x34, 0x20, 8, 0);
  nextWork = workObjectPointer;
  if (*(u32*)(nextWork + 0x34) == 0xF0000u) {
    stateClearWorkHead();
  }
}
