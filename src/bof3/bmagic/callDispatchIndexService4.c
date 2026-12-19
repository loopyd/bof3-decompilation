#include "bof3/bof3.h"

/* Interior base of the handler run beginning at 0x801F03AC. */
extern void (*D_801F03B0[])(void); /* @source 0x801F03B0 @kind data */
extern volatile u32 dispatchContextState; /* @source 0x801459F0 @kind unknown */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* This call site passes no arguments to the shared main-executable service. */
extern void func_8014D290(void); /* @source 0x8014D290 @kind function */

/* @source 0x801EFE50
 * @behavior Entry 0 of the byte-1 handler run at 0x801F03AC. Publishes
 *           0x800C3800 into the shared cell at 0x801459F0 and calls the
 *           handler at 0x801F03B0 indexed by unsigned work byte 2. Re-reads
 *           the scratchpad work pointer at 0x1F800044 after the handler.
 *           When work bytes 0 and 2 are both nonzero, calls the shared
 *           service at 0x8014D290. Finally publishes 0x800D3800 into
 *           0x801459F0. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callDispatchIndexService(void) {
    u8 *work;

    dispatchContextState = 0x800C3800;
    D_801F03B0[g_battle_work[2]]();
    work = g_battle_work;
    if (work[0] != 0 && work[2] != 0) {
        func_8014D290();
    }
    dispatchContextState = 0x800D3800;
}
