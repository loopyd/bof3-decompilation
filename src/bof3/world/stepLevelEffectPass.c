#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void claimFreePositionLevel(void);
void renderScratchWedgeFan(u8* position, s16 extent, s32 flags);
void renderEffectEntriesAdvance(void);
void stepActiveActiveRecords(void);
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC @kind function */

/* @source 0x801F31D0
 * @behavior Entry 3 of the work state byte 1 handler run at 0x801F5090. It
 *           bumps the frame counter byte 0x06 and calls the record claim
 *           0x801F38E8 every fourth frame, then emits the work wedge fan through
 *           0x801F36C0 from the work position triple at 0x34 and the signed
 *           angle halfword at 0x2E with colour flag mask 7, runs the effect draw
 *           pass 0x801F3FAC and the active record pass 0x801F3984. It raises the
 *           signed level byte 0x5D while it reads below 0x40, loads the work
 *           pointer once and writes the signed level half-shifted into the
 *           halfword 0x2A of all 0x20 entries of the 0x2C-byte-stride effect
 *           table at 0x800E48C0, then decrements the countdown byte 0x09. On the
 *           frame the countdown reaches zero it sets front-end mode 8 through
 *           0x8014ECAC and advances the reloaded state byte 0x01. Takes no
 *           arguments and returns nothing; its 0x20-byte frame keeps $ra at
 *           0x18 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepLevelEffectPass(void) {
  u8* work;
  u8* entry;
  u8 tick;
  u8 index;

  tick = scratchpadWorkPointer[6]++;
  if ((tick & 3) == 0) {
    claimFreePositionLevel();
  }
  renderScratchWedgeFan(scratchpadWorkPointer + 0x34,
                        *(s16*)(scratchpadWorkPointer + 0x2e), 7);
  renderEffectEntriesAdvance();
  stepActiveActiveRecords();
  if (*(s8*)(scratchpadWorkPointer + 0x5d) < 0x40) {
    *(s8*)(scratchpadWorkPointer + 0x5d) =
        *(s8*)(scratchpadWorkPointer + 0x5d) + 1;
  }
  entry = PSX_PTR(u8, 0x800E48C0u);
  index = 0u;
  work = scratchpadWorkPointer;
  do {
    *(u16*)(entry + 0x2a) = (s16)((s8)work[0x5d] >> 1);
    entry += 0x2cu;
    index += 1u;
  } while (index < 0x20u);
  if (--scratchpadWorkPointer[9] == 0) {
    setFrontLocalMode(8);
    scratchpadWorkPointer[1]++;
  }
}
