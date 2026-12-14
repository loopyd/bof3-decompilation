#include "bof3/emi/dispatchers.h"

/* The three stored pointers select the projected cue, route probe and sequence cue. */
extern void (*D_801CFD00[])(void); /* @source 0x801CFD00 @kind data */

/* @source 0x801CFC70
 * @behavior Call the handler at 0x801CFD00 indexed by the unsigned halfword
 *           at offset 0x2C of the work record pointed to by 0x1F800044. The
 *           dispatcher passes no arguments and does not check the index. The
 *           selector can index past the end of the payload.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchRouteCues(void) {
  D_801CFD00[SPAD_PTR_SLOT(u16, 0x44u)[0x16]]();
}
