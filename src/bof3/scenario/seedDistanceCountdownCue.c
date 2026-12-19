#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */

void stateWorkTable(void);
void queueFrontendCue(u32 cue);
/* Shared distance helper of the main executable, outside this payload.
 * @source 0x8015477C
 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801F7408
 * @behavior Entry 0 of the three-word overlay handler run based at 0x801FDD70.
 * It reads the scratchpad work object's position words at 0x34 and 0x38 and
 * passes them to the shared distance helper at 0x8015477C; then, through a
 * second read of the pointer cell, it stores the distance shifted left by 16
 * into the work object's word at 0x3C and calls the pool-clearing pass
 * stateWorkTable. A third read clears the work object's byte at 0x09, and a
 * fourth arms its countdown word at 0x0C with 0x5F and increments its byte at
 * 0x02, before calling the shared cue dispatcher at 0x8015DF18 with cue 0x205.
 * Takes no arguments, returns nothing, and its 0x28-byte frame keeps $ra at
 * 0x20 with 0x10 bytes of stack left untouched.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedDistanceCountdownCue(void) {
  u8* work;
  u8* saved;
  u8* advance;
  s32 distance;
  /* Frame reservation only: the original owns 0x10 bytes of stack that no
   * instruction touches, so no use is made of this region. */
  u32 pad[4];

  work = workPointerCell;
  distance = sampleMapHeight(*(s32*)(work + 0x34), *(s32*)(work + 0x38));
  saved = workPointerCell;
  *(s32*)(saved + 0x3C) = distance << 16;
  stateWorkTable();
  work = workPointerCell;
  work[9] = 0;
  advance = workPointerCell;
  *(s32*)(advance + 0x0C) = 0x5F;
  advance[2]++;
  queueFrontendCue(0x205);
}
