#include "bof3/bof3.h"

void clearQueuedSlotState(void);

/* Shared battle work record pointer in main RAM, outside this overlay's image.
 * This target's generated undefined-syms map already binds the address because
 * the overlay's remaining assembly loads it, so the name needs no map row. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* @source 0x801EFA50
 * @behavior Work-byte handler reached through the handler-pointer word at
 *           0x801F0530, the only in-image reference to this address; that word
 *           doubles as index 14 of the work-byte-1 table at 0x801F04F8 used by
 *           callWorkStepTable (0x801EEE90) and index 4 of the work-byte-2
 *           table at 0x801F0520 used by callStateTable0520 (0x801EF520).
 *           Reads the shared battle work record pointer at 0x801EB4E0 once,
 *           decrements that record's byte 0xB by one at byte width
 *           (lbu 0xB / addiu -1 / sb 0xB) and then invokes the shared helper
 *           at 0x801E5988 unconditionally, the store filling the call's delay
 *           slot. The pointer load precedes frame creation because the
 *           decrement needs no stack; the 0x18-byte frame only keeps $ra
 *           across the call. Takes no arguments, returns nothing and reads or
 *           writes no other state. The 52 bytes are identical to the exact
 *           sibling at emi/bmagic/magic138/03@0x801EF6F8, which names the
 *           same cell and the same helper, so no relocation differs.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementGlobalStateFlush(void) {
  battleCurrentLocalWork[0xB]--;
  clearQueuedSlotState();
}