#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell bound at 0x1F800044 by this target's
 * map. The original loads it once, ahead of the handler table's stores, and
 * reads the object's unsigned byte 0x01 as the step selector, so the cell is
 * read once here too. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Entry 0 of the local pair is this overlay's own next code body at
 * 0x801EEC5C, still an `asm` row of this target's Splat, and entry 1 is the
 * `asm` row at 0x801EEEAC; both keep their address-anchored names from this
 * target's symbols.txt. No jal and no aligned pointer word in this payload
 * names either address, so both handler roles stay structural. */
void resourceClaimBattlerSlots(
    void);
void stateHalveBattlerValue(
    void);

/* @source 0x801EEC04
 * @behavior Overlay step dispatcher: reads the scratchpad work-object pointer
 *           cell at 0x1F800044 once, seeds 0x801EEC5C into entry 0 and
 *           0x801EEEAC into entry 1 of a two-entry local handler array in its
 *           own 0x20-byte frame, and invokes the entry selected by the work
 *           object's unsigned byte at offset 1, with no arguments. The index is
 *           unchecked, as in the original, which reads no other state and
 *           writes nothing outside its own frame; that frame only keeps $ra at
 *           0x18 across the indirect call. The work-cell load precedes the
 *           table's stores, and the 0x58-byte span ends at the nop after the
 *           jr at 0x801EEC54, where this overlay's next declared body starts.
 *           The shape is the one exact body of the same 0x58-byte span,
 *           dispatchLocalHandlers5 of a sibling overlay, apart from the two
 *           %lo words that carry this payload's own handler addresses.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchLocalHandlers(void) {
  void (*handlers[2])(void) = {
      resourceClaimBattlerSlots,
      stateHalveBattlerValue};

  handlers[g_battle_work[1]]();
}