#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
/* Trail-record size input halfword of the shared main-RAM trail state.
 * @source 0x800E4C1E @kind data */
extern u16 trailSizeInput;

void queueFrontendCue(u32 cue);

/* @source 0x801F7050
 * @behavior Entry 0 of the eight-word overlay handler run based at 0x801FDD50,
 * which callWorkSubState3 indexes with the work object's byte at offset 0x02.
 * It writes 0xC0 to the shared trail size input halfword at 0x800E4C1E and then
 * walks sixteen iterations over the scratchpad work object's inline record
 * at offsets 0x14 through 0x3C: each pass adds 0x800000 to the word at 0x14,
 * re-stores the word at 0x38 unchanged, adds the freshly incremented 0x14 word
 * into the word at 0x3C and adds 0x10000 to the word at 0x34, with an unsigned
 * byte counter against 0x10. It then calls the shared cue dispatcher at
 * 0x8015DF18 with cue 0x202, re-reads the pointer cell, increments the work
 * object's byte at 0x02, and negates its word at 0x14. Takes no arguments,
 * returns nothing, and its 0x18-byte frame keeps only $ra.
 * @status partial
 * @match 52.38
 * @residual Loop register allocation and store scheduling differ from the original; the original also emits an initial work-pointer copy (move a2,v1) that this clean-C form coalesces away.
 */
void stepPositionLoopCue(void) {
  u8* work;
  u8* next;
  u8 i;

  trailSizeInput = 0xC0;
  work = workPointerCell;
  *(u32*)&work[0x14] = 0;
  i = 0;
  do {
    *(u32*)&work[0x14] += 0x800000;
    *(u32*)&work[0x38] += 0;
    *(u32*)&work[0x3C] += *(u32*)&work[0x14];
    *(u32*)&work[0x34] += 0x10000;
    i++;
  } while (i < 0x10);
  queueFrontendCue(0x202);
  next = workPointerCell;
  *(u32*)&next[0x14] = -*(u32*)&next[0x14];
  next[2]++;
}
