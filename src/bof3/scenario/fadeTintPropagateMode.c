#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 D_80146254; /* @source 0x80146254 @kind data */
extern u8 orderTableIndexState; /* @source 0x8014933E @kind data */
extern u8 partyRecordStateTable[]; /* @source 0x80145EB9 @kind data */

void stateClearWorkHead(void);
void renderScreenTintTile(void);
void applyInvertedPartyTint(void);

/* @source 0x801F8618
 * @behavior Per-frame work-state handler 16 of the overlay's 27-entry handler
 * table at 0x801FE57C: when the signed work byte at offset 0x5D is nonzero it
 * decrements the three tint bytes at offsets 0x5D, 0x5E and 0x5F by two and
 * then draws the screen tint tile and applies the inverted party tint. When
 * that byte is zero it copies the shared mode byte orderTableIndexState (0x8014933E)
 * into byte zero of each of D_80146254 (0x80146254) stride-0x140 records at
 * partyRecordStateTable (0x80145EB9) and then calls the shared work-state reset helper
 * stateClearWorkHead (0x80196070). It takes no arguments, returns nothing and
 * its 0x20-byte frame only keeps $ra across the calls.
 *
 * Evidence: the handler address is word 16 (0x801FE5BC) of the overlay work
 * state handler table at 0x801FE57C; its tint-channel decrement matches the
 * exact in-family sibling fadeScreenTintOut (0x801F7920) and its stride-0x140
 * record write matches the exact sibling stateEligibleBattlerInitialize
 * (0x801EF404 in emi/bmagic/00). The shared cells are main-executable bytes
 * outside this payload, so they keep their shared-map names.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F8618 is one declared row ending at the next
 * declared entry 0x801F8704; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void fadeTintPropagateMode(void) {
  s8 fade;
  u8 index;
  s32 offset;

  fade = (s8)scratchpadWorkPointer[0x5D];
  if (fade != 0) {
    scratchpadWorkPointer[0x5D] -= 2;
    scratchpadWorkPointer[0x5E] -= 2;
    scratchpadWorkPointer[0x5F] -= 2;
  } else {
    index = 0;
    while (index < D_80146254) {
      offset = index * 0x140;
      partyRecordStateTable[offset] = orderTableIndexState;
      index++;
    }
    stateClearWorkHead();
    return;
  }
  renderScreenTintTile();
  applyInvertedPartyTint();
}
