#include "bof3/bof3.h"

/* Shared main-RAM byte at 0x80147AF0, cleared byte-width here. The role is
 * not established, so it stays address-anchored; the address is already
 * bound through the target's generated undefined_syms_auto.txt. */
extern u8 D_80147AF0; /* @source 0x80147AF0 @kind unknown */

/* Shared supplier helper in BIN/ETC/GAME.EMI#0 at 0x80196070, outside this
 * overlay's image; the residency probe for 0x801F2D28 confirms the call. */
extern void stateClearWorkHead(void); /* @source 0x80196070 @kind function */

/* @source 0x801F2D18
 * @behavior Clears the shared main-RAM byte at 0x80147AF0 to zero with a
 * byte store, then invokes the supplier helper stateClearWorkHead at
 * 0x80196070 through a plain jal. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearGlobalResetWork(void) {
  D_80147AF0 = 0;
  stateClearWorkHead();
}