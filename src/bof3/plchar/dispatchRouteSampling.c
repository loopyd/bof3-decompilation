#include "bof3/emi/dispatchers.h"

/* This dispatcher indexes the seven-pointer run at 0x801D08B8 from
 * entry 4. The selection dispatcher starts at entry 1. */
extern void (*D_801D08C8[])(void); /* @source 0x801D08C8 @kind data */

/* @source 0x801D0814
 * @behavior Overlay step dispatch on the work record's halfword at offset 0x2C:
 *           loads the work-record pointer published at the scratchpad pointer
 *           cell 0x1F800044 once, takes that record's unsigned halfword at offset
 *           0x2C, scales it by four and calls the matching entry of this
 *           overlay's handler run based at 0x801D08C8 with no arguments,
 *           discarding any result. The original does not bound the index before
 *           the scaled table load. It reads no other state and writes none; the
 *           pointer-cell load precedes frame creation, the 0x18-byte frame only
 *           keeps $ra at 0x10 across the indirect call, and the slots after the
 *           index halfword and after the table load stay nops. Neither this
 *           function's address nor the table base appears in any word of this
 *           payload, and no jal in the payload targets it, so it is an overlay
 *           entry reached from outside the payload; its prologue and return path
 *           alone place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchRouteSampling(void) {
  D_801D08C8[SPAD_PTR_SLOT(u16, 0x44u)[0x16]]();
}
