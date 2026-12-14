#include "bof3/emi/dispatchers.h"

/* The first two handlers repeat the walk at 0x801CFCB4 with relocated jumps. */
extern void (*D_801CFCE0[])(void); /* @source 0x801CFCE0 @kind data */

/* @source 0x801CF858
 * @behavior Call the handler at 0x801CFCE0 indexed by the unsigned byte at
 *           offset 2 of the work record pointed to by 0x1F800044. The
 *           dispatcher passes no arguments and does not check the index. The
 *           pointer at 0x801CFCFC selects this dispatcher.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchRouteWalk2, D_801CFCE0);
