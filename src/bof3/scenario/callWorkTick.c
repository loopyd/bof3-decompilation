#include "bof3/bof3.h"

extern u8* workObjectPointer; /* @source 0x1F800044 @kind unknown */
void renderRotatingRingQuads(s32 arg0, s32 arg1, s32 arg2);
/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F774C
 * @behavior Call local helper 0x801F85F0 with signed work halfwords 0x2E,
 * 0x30 and 0x32. Reload the scratchpad work pointer at 0x1F800044 after
 * that call, decrement halfword 0x5A and subtract 16 from halfword 0x32
 * modulo 65536. Store the countdown before the retreated halfword, then
 * call the shared work-flag reset helper at 0x80196070 when the countdown
 * reaches zero. Takes no arguments and returns nothing. The local helper's
 * wider role and the work fields' meanings remain unknown; the shape and
 * helper identity follow the byte-adjacent sibling 0x801F73D4, which
 * advances the same halfword by 16.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callWorkTick(void) {
  u8* before;
  u8* after;
  u16 countdown;
  u16 value;

  before = workObjectPointer;
  renderRotatingRingQuads(*(s16*)(before + 0x2E), *(s16*)(before + 0x30),
                *(s16*)(before + 0x32));
  after = workObjectPointer;
  do {
    do {
      countdown = *(u16*)(after + 0x5A) - 1;
      value = *(u16*)(after + 0x32) - 0x10;
    } while (0);
    *(u16*)(after + 0x5A) = countdown;
    *(u16*)(after + 0x32) = value;
  } while (0);
  if (countdown == 0) {
    stateClearWorkHead();
  }
}
