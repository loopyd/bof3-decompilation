#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */

void renderScreenTintTile(void);
void markSelectedWorkRecords(void);

/* @source 0x801F8874
 * @behavior Per-frame work-state handler 18 of the overlay's 27-entry handler
 * table at 0x801FE57C: while the unsigned work byte at offset 0x5D is below
 * 0xF8 it advances the three tint bytes at offsets 0x5D, 0x5E and 0x5F by
 * eight each; once that byte reaches 0xF8 it saturates the three bytes to
 * 0xFF, increments the shared sub-state byte D_80146875 (0x80146875) and
 * writes 2 into the work state byte at offset 1. It then draws the screen
 * tint tile through renderScreenTintTile and marks the selected work records
 * through markSelectedWorkRecords. It takes no arguments, returns nothing and
 * its 0x18-byte frame only keeps $ra across the two helper calls.
 *
 * Evidence: the handler address is word 18 (0x801FE5C4) of the overlay work
 * state handler table at 0x801FE57C, and the exact in-family sibling
 * fadeScreenTintOut (0x801F7920) advances the same shared sub-state byte and
 * work state before rendering, while the sibling rampScreenTintAndParty
 * (0x801F8548) advances g_ScenarioProgress in the same threshold arm; this
 * span adds eight and saturates at 0xFF before calling the two marking
 * helpers.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F8874 is one declared row ending at the next
 * declared entry 0x801F8930; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void rampScreenTintMarkRecords(void) {
  u8* state;

  if (scratchpadWorkPointer[0x5D] < 0xF8) {
    scratchpadWorkPointer[0x5D] += 8;
    scratchpadWorkPointer[0x5E] += 8;
    scratchpadWorkPointer[0x5F] += 8;
  } else {
    *(s8*)(scratchpadWorkPointer + 0x5D) =
        *(s8*)(scratchpadWorkPointer + 0x5E) =
            *(s8*)(scratchpadWorkPointer + 0x5F) = -1;
    state = &D_80146875;
    *state = *state + 1;
    scratchpadWorkPointer[1] = 2;
  }
  renderScreenTintTile();
  markSelectedWorkRecords();
}
