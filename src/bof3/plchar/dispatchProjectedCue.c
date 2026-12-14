#include "bof3/emi/dispatchers.h"

/* The first handler checks projected records and the next ticks the countdown. */
extern void (*D_801CFCC0[])(void); /* @source 0x801CFCC0 @kind data */

/* @source 0x801CE610
 * @behavior Call the handler at 0x801CFCC0 indexed by the unsigned byte at
 *           offset 2 of the work record pointed to by 0x1F800044. The
 *           dispatcher passes no arguments and does not check the index. The
 *           pointer at 0x801CFD00 selects this dispatcher.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_2, dispatchProjectedCue, D_801CFCC0);
