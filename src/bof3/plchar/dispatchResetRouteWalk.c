#include "bof3/emi/dispatchers.h"

/* When the byte at 0x80146870 is 15, the first handler clears the flag
 * at offset 0x12B instead of selecting a route. */
extern void (*D_801CFCC8[])(void); /* @source 0x801CFCC8 @kind data */

/* @source 0x801CEBFC
 * @behavior Call the handler at 0x801CFCC8 indexed by the unsigned byte at
 *           offset 2 of the work record pointed to by 0x1F800044. The
 *           dispatcher passes no arguments and does not check the index. The
 *           pointer at 0x801CFCF8 selects this dispatcher.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchResetRouteWalk, D_801CFCC8);
