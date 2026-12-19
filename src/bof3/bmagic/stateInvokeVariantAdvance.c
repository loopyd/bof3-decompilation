#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound by this target's map row
 * g_battle_work at 0x1F800044. The original loads the cell once before the
 * frame exists and reads work bytes 0xB and 4 through that loaded pointer,
 * then re-reads the cell for each store group after the calls because a call
 * may rewrite the cell and a store through the loaded pointer may alias it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Overlay-local halfword table at 0x801EFE40 in the payload's trailing data
 * block, selected by work byte 4 and scaled by two. Its value is loaded
 * zero-extended, tested against zero, and passed to the shared helper, so the
 * table is an array of unsigned halfwords. */
extern u16 D_801EFE40[]; /* @source 0x801EFE40 @kind table */

/* Shared battle target byte at 0x80146384 in main RAM, outside this overlay
 * image, forwarded to the main-executable helper at 0x800A9820. Bound through
 * this target's generated undefined-syms map, so no target-map row is added. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared main-executable helper at 0x8015D71C, invoked with the selected
 * halfword value; its answer is discarded. */
extern void requestResourceSelector(u16 arg0); /* @source 0x8015D71C @kind function */

/* Shared main-executable helper at 0x800A9820, forwarded the battle target
 * byte; its answer is discarded. */
extern void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 @kind function */

/* @source 0x801EF158
 * @behavior Entry index 2 of the five-entry work-byte-1 code pointer table at
 *           0x801EEC04 (0x801EEC98, 0x801EEF8C, this address, 0x801EF1F0,
 *           0x801EF3E0) that dispatchWorkStep copies into its frame and
 *           selects with scratchpad work-object byte 1, so no jal in this
 *           payload names it. It reads the scratchpad work pointer cell at
 *           0x1F800044 once before the 0x18-byte frame exists and returns when
 *           work byte 0xB is non-zero. Otherwise it indexes the overlay-local
 *           halfword table at 0x801EFE40 by work byte 4, zero-extends that
 *           value and invokes the shared helper 0x8015D71C with it when the
 *           value is non-zero. It then forwards the shared battle target byte
 *           at 0x80146384 to the helper 0x800A9820, clears work byte 9 and
 *           advances work byte 1 by one at byte width, each after its own
 *           re-read of the pointer cell. It takes no arguments, returns
 *           nothing, and the 0x18-byte frame only keeps $ra at 0x10. The roles
 *           of the table values and helpers stay address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInvokeVariantAdvance(void) {
  u16 request;
  u8 *work;

  work = g_battle_work;
  if (work[0xB] != 0) {
    return;
  }
  request = D_801EFE40[work[4]];
  if (request != 0) {
    requestResourceSelector(request);
  }
  markBattlerTargetReady(D_80146384);
  g_battle_work[9] = 0;
  g_battle_work[1]++;
}
