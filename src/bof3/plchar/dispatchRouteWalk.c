#include "bof3/emi/dispatchers.h"

/* The first two handlers select the nearer route and advance toward it. */
extern void (*routeStepHandlers[])(void); /* @source 0x801CFCB4 @kind data */

/* @source 0x801CE404
 * @behavior Call the handler at 0x801CFCB4 indexed by the unsigned byte at
 *           offset 2 of the work record pointed to by 0x1F800044. The
 *           dispatcher passes no arguments and does not check the index. The
 *           pointer at 0x801CFCF4 selects this dispatcher.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchRouteWalk, routeStepHandlers);
