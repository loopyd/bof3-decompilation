#include "bof3/emi/dispatchers.h"

/* The six stored pointers select three route walks and three cue dispatchers. */
extern void (*routeSignHandlers[])(void); /* @source 0x801CFCF4 @kind data */

/* @source 0x801CFC2C
 * @behavior Call the handler at 0x801CFCF4 indexed by the unsigned halfword
 *           at offset 0x2C of the work record pointed to by 0x1F800044. The
 *           dispatcher passes no arguments and does not check the index. The
 *           selector can index past the end of the payload.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchRouteSigns(void) {
  routeSignHandlers[SPAD_PTR_SLOT(u16, 0x44u)[0x16]]();
}
