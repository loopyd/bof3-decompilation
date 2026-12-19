#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. Every read re-materialises the cell, because the
 * helper calls between them may rewrite it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared main-executable service called after the two work bytes advance, the
 * same no-argument helper the same-target lifts callDispatchStepService and
 * renderPointHeadingHit also call. */
extern void updateBattleWorkPass(void); /* @source 0x800AF764 */

/* Overlay step that follows this body in the payload and stays an asm boundary
 * of this target, so it keeps its raw name; this target's map names the
 * address through the boundary label. */
extern void stateCompactWorkRows(void); /* @source 0x801F02B0 */

/* @source 0x801EF3D8
 * @behavior Entry 4 of the ten-entry code-pointer run based at 0x801F0988,
 *           indexed by the scratchpad work-object byte 1 through the overlay
 *           dispatcher callStateTable0988, whose word 4 holds 0x801EF3D8; no
 *           jal of this payload reaches this address, so the table row proves
 *           the boundary and the no-argument ABI. It takes no arguments,
 *           returns nothing and the 0x18-byte frame keeps only the return
 *           address at 0x10. The pointer cell at 0x1F800044 is read once before
 *           the frame is created and again inside the guarded block.
 *           While work byte 0x0A is below 8 in an unsigned compare the body
 *           advances work byte 0x0B and work byte 0x0A by one each, the second
 *           store filling the call delay slot of updateBattleWorkPass, and then calls
 *           the shared helper updateBattleWorkPass and the overlay step
 *           stateCompactWorkRows.
 *           After that guard it re-reads the cell into its own pointer and,
 *           when work byte 0x0A equals 8, copies that byte into work byte 0x09
 *           through the same pointer and then re-reads the cell once more
 *           before advancing the work-object step byte 0x02 by one. No other
 *           state is read or written on either path.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateGrowWorkRange(void) {
  u8 *work;

  if (g_battle_work[0xA] < 8) {
    g_battle_work[0xB] += 1;
    g_battle_work[0xA] += 1;
    updateBattleWorkPass();
    stateCompactWorkRows();
  }
  work = g_battle_work;
  if (work[0xA] == 8) {
    work[9] = work[0xA];
    g_battle_work[2] += 1;
  }
}
