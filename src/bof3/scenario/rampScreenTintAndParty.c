#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */

void renderScreenTintTile(void);
void applyInvertedPartyTint(void);

/* @source 0x801F8548
 * @behavior Per-frame work-state handler 14 of the overlay's 27-entry handler
 * table at 0x801FE57C: while the signed work byte at offset 0x5D is below
 * 0x7C it advances the three tint bytes at offsets 0x5D, 0x5E and 0x5F by
 * four each; once that signed byte reaches 0x7C it increments the shared
 * scenario progress byte g_ScenarioProgress (0x80146864) and writes 2 into
 * the work state byte at offset 1. It then draws the screen tint tile and
 * applies the inverted party tint. It takes no arguments, returns nothing
 * and its 0x20-byte frame only keeps $ra across the two helper calls.
 *
 * Evidence: the handler address is word 14 (0x801FE5B4) of the overlay work
 * state handler table at 0x801FE57C, and its shape is the exact sibling of
 * fadeScreenTintOut (0x801F7920): that handler decrements the same three
 * bytes by two, advances the shared sub-state byte D_80146875 and sets work
 * state 3 before drawing the tile, while this ramp-in handler adds four,
 * advances g_ScenarioProgress and sets work state 2 before drawing the tile
 * and the inverted party tint.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F8548 is one declared row ending at the next
 * declared entry 0x801F85F0; the clone lever is ineligible because no
 * byte-identical twin exists (fadeScreenTintOut differs in its direction,
 * constants and shared cell).
 * @status exact
 * @match 100.00
 * @residual none
 */
void rampScreenTintAndParty(void) {
  u8* progress;

  if ((s8)scratchpadWorkPointer[0x5D] < 0x7C) {
    scratchpadWorkPointer[0x5D] += 4;
    scratchpadWorkPointer[0x5E] += 4;
    scratchpadWorkPointer[0x5F] += 4;
  } else {
    progress = &g_ScenarioProgress;
    *progress = *progress + 1;
    scratchpadWorkPointer[1] = 2;
  }
  renderScreenTintTile();
  applyInvertedPartyTint();
}
