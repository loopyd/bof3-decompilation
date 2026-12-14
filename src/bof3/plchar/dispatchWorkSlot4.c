#include "bof3/emi/dispatchers.h"

extern void (*routeHandlerTail[])(void); /* @source 0x801D07EC @kind table */

/* The halfword selector indexes the run at 0x801D07EC from entry 1.
 * The dispatcher at 0x801D0748 starts at entry 4. */
extern void (*D_801D07F0[])(void); /* @source 0x801D07F0 @kind data */

/* @source 0x801D0704
 * @behavior Overlay step dispatch on the work record's halfword at offset 0x2C:
 *           loads the work-record pointer published at the scratchpad pointer
 *           cell 0x1F800044 once, takes that record's unsigned halfword at offset
 *           0x2C, scales it by four and calls the matching entry of this
 *           overlay's handler run based at 0x801D07F0 with no arguments,
 *           discarding any result. The original does not bound the index before
 *           the scaled table load. It reads no other state and writes none; the
 *           pointer-cell load precedes frame creation, the 0x18-byte frame only
 *           keeps $ra at 0x10 across the indirect call, and the slots after the
 *           index halfword and after the table load stay nops. Neither this
 *           function's address nor the table base appears in any word of this
 *           payload, so it is an overlay entry reached from outside the payload;
 *           its prologue and return path alone place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorkSlot(void) {
  D_801D07F0[SPAD_PTR_SLOT(u16, 0x44u)[0x16]]();
}
