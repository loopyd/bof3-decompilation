#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell bound at 0x1F800044 by this target's
 * map row g_battle_work. The original loads the cell once, ahead of the
 * handler table's stores, and reads the object's unsigned byte 0x01 as the
 * step selector, so the cell is read once here too. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* This overlay's two work-byte-1 step handlers. 0x801EEC5C is the
 * already-exact lift stateSeedActionGroup and 0x801EEDD8 is the
 * already-exact lift forwardBattleIdleFlag, both named by this target's
 * symbol rows; state 0 advances the work object into state 1. */
void stateSeedActionGroup(void);
void forwardBattleIdleFlag(void);

/* @source 0x801EEC04
 * @behavior Two-entry step dispatcher of this overlay. It reads the
 *           scratchpad work-object pointer cell at 0x1F800044 once, seeds
 *           0x801EEC5C into entry 0 and 0x801EEDD8 into entry 1 of a
 *           two-entry local handler array in its own 0x20-byte frame, and
 *           invokes the entry selected by the work object's unsigned byte
 *           at offset 1, with no arguments. The index is unchecked, as in
 *           the original, which reads no other state and writes nothing
 *           outside its own frame; that frame only keeps $ra at 0x18 across
 *           the indirect call, and the work-cell load precedes the table's
 *           stores. No jal and no aligned pointer word in the payload names
 *           0x801EEC04, so the overlay loader is its only caller and the
 *           body takes no arguments. Statement order, operand forms and
 *           declaration style follow the exact sibling dispatchWorkState3
 *           (src/bof3/bmagic/dispatchWorkState3.c): the spans differ only in
 *           the %lo immediates of the two handler-address words, with the
 *           frame, the lui/lw pair of the scratchpad cell, the scaled stack
 *           indexing and the jalr all equal.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorkState(void) {
  void (*handlers[2])(void) = {
      stateSeedActionGroup,
      forwardBattleIdleFlag};

  handlers[g_battle_work[1]]();
}