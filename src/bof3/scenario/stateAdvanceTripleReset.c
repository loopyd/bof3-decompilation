#include "bof3/bof3.h"

extern u8* workObjectPointer; /* @source 0x1F800044 @kind unknown */
void renderRotatingCircleLines(u8* words, s32 unused, s32 offset, s32 mode);
/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F9B68
 * @behavior Per-frame work-state handler for work byte 1 == 7: it is entry 7
 * of the overlay handler sub-table at 0x801FE908 that
 * callWorkStateHandler3 indexes with that byte
 * (entry 36 of the 51-entry handler run at 0x801FE894). It adds work word 0x0C
 * to work word 0x34, work word 0x10 to work word 0x38 and work word 0x14 to
 * work word 0x3C, subtracts 0x100000 from word 0x14, and calls the overlay
 * effect helper at 0x801F9F8C with work address 0x34 and 0x20, 8, 0. After the
 * call it reloads the scratchpad work pointer from slot 0x1F800044 and calls
 * the shared work-flag reset helper at 0x80196070 when word 0x38 reads
 * 0x360000. It takes no arguments, returns nothing, and the 0x18-byte frame
 * only holds $ra across the calls; the field roles stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceTripleReset(void) {
  u8* work;
  u8* nextWork;
  u32 first;
  u32 second;
  u32 third;

  work = workObjectPointer;
  first = *(u32*)(work + 0x34) + *(u32*)(work + 0x0C);
  second = *(u32*)(work + 0x10);
  third = *(u32*)(work + 0x14);
  *(u32*)(work + 0x34) = first;
  *(u32*)(work + 0x38) += second;
  *(u32*)(work + 0x3C) += third;
  *(u32*)(work + 0x14) -= 0x100000u;
  renderRotatingCircleLines(work + 0x34, 32, 8, 0);
  nextWork = workObjectPointer;
  if (*(u32*)(nextWork + 0x38) == 0x360000u) {
    stateClearWorkHead();
  }
}
