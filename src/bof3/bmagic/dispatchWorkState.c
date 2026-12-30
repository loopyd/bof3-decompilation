#include "bof3/bof3.h"

typedef void (*BmagicMagic07903Handler)(void);

/* Entry 0 of the local pair is this overlay's exact lift stateSeedOrdinalSlots
 * at 0x801EEC5C and entry 1 is forwardBattleIdleFlag at 0x801EED38, which this
 * target still carries as asm. No jal and no pointer word inside this payload
 * names either body, so the overlay loader is the only caller of this dispatcher
 * and both handler roles stay structural; the names come from this target's map
 * rows in symbols.txt. */
void stateSeedOrdinalSlots(void);
void forwardBattleIdleFlag(void);

/* @source 0x801EEC04
 * @behavior Overlay step dispatcher: reads the scratchpad work-object pointer
 *           cell at 0x1F800044 once, seeds entry 0 with 0x801EEC5C
 *           (stateSeedOrdinalSlots) and entry 1 with 0x801EED38
 *           (forwardBattleIdleFlag) into a two-word local handler array in its
 *           own 0x20-byte frame, and invokes the entry selected by the work
 *           object's unsigned byte at offset 1 with no arguments. The index is
 *           unchecked, as in the original; the body reads no other state and
 *           writes nothing outside its own frame, which keeps $ra at 0x18
 *           across the indirect call. The identical 88-byte local-pair shape is
 *           an exact lift in the sibling overlay magic069/03 as
 *           callWorkLocalPair, whose only differing word is the entry-1 address
 *           immediate (0x801EEE30 there), so the shape evidence carries over.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorkState(void) {
  BmagicMagic07903Handler handlers[2] = {
      stateSeedOrdinalSlots,
      forwardBattleIdleFlag};

  handlers[SPAD_PTR_SLOT(u8, 0x44u)[1]]();
}