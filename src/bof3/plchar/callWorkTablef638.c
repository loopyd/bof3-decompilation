#include "bof3/emi/dispatchers.h"

/* The halfword selector indexes routeSlotHandlers from entry 3.
 * The three stored pointers are 0x801CE610, 0x801CF534 and 0x801CF554. */
extern void (*D_801CF638[])(void); /* @source 0x801CF638 @kind data */

/* @source 0x801CF5A8
 * @behavior Overlay step dispatch on the work record halfword at offset 0x2C:
 *           loads the work-record pointer published at the scratchpad pointer
 *           cell 0x1F800044 once, takes that record's unsigned halfword at offset
 *           0x2C, scales it by four and calls the matching entry of this
 *           overlay's handler run based at 0x801CF638 with no arguments,
 *           discarding any result. The original does not bound the index before
 *           the scaled table load. It reads no other state and writes none; the
 *           pointer-cell load precedes frame creation, the 0x18-byte frame only
 *           keeps $ra at 0x10 across the indirect call, and the slots after the
 *           index halfword and after the table load stay nops. Neither this
 *           function's address nor the table base appears in any word of this
 *           payload and no jal targets it, so it is an overlay entry reached
 *           from outside the payload; its prologue and return path alone place
 *           the boundary, which ends exactly where the 0x801CF5EC pointer run
 *           begins.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callWorkTablef638(void) {
  D_801CF638[SPAD_PTR_SLOT(u16, 0x44u)[0x16]]();
}
