#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell bound at 0x1F800044 by this target's
 * map. The original loads the cell once, ahead of the handler table's stores,
 * and reads the object's unsigned byte 0x01 as the step selector, so the cell
 * is read once here too. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* This overlay's two work-byte-1 step handlers. 0x801EEC5C is the begin step,
 * still an asm row of this target's Splat: it copies the record halfwords
 * 0x2E and 0x30 of the battle record at 0x8014638C into the work object,
 * calls func_801E590C with 1 and 0x15, stores the selected record word into
 * the band base computed from its byte 8 and lifts byte 9 of that record.
 * 0x801EED60 is the finish step, lifted exact as copyIntoBattlerForward: it
 * copies the same halfword pair, forwarding the target byte through
 * completeBattlerTarget and markBattlerTargetReady, raising bit 4 of the
 * halfword at 0x801462E8 and calling the shared helper at 0x801E5988. Both
 * take no arguments and return nothing. */
void stateSeedWorkPosition(void);
void copyIntoBattlerForward(void);

/* @source 0x801EEC04
 * @behavior Two-entry step dispatcher of this overlay. It publishes the
 *           scratchpad work object at 0x1F800044 into a two-word local handler
 *           table, {0x801EEC5C, 0x801EED60}, and calls the entry selected by the
 *           object's unsigned byte 0x01 with no arguments. The selector is not
 *           bounded, nothing of the selected step's result is returned, and the
 *           0x20-byte frame only keeps $ra at 0x18 across the indirect call;
 *           the work-cell load precedes the table's stores. No jal and no
 *           aligned pointer word in the payload names 0x801EEC04, so the
 *           overlay loader is its only caller and the body takes no arguments.
 *           Statement order, operand forms and declaration style follow the
 *           nearest body of the same 0x58-byte shape, the exact lift
 *           dispatchLocalHandlers of emi/bmagic/magic108/03 at 0x801EEC04: the
 *           two spans differ in one byte only, the second addiu %lo immediate
 *           of the handler addresses (0x801EED1C there, 0x801EED60 here). No
 *           byte-identical copy of this span exists: a scan of all 122
 *           emi/bmagic overlay payloads finds no 0x58-byte match at any
 *           offset, so the clone lever had no source and the handler
 *           addresses are written from this payload's bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchLocalHandlers(void) {
  void (*handlers[2])(void) = {
      stateSeedWorkPosition,
      copyIntoBattlerForward};

  handlers[g_battle_work[1]]();
}