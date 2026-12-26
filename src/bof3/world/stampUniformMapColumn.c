#include "bof3/bof3.h"

void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F2FD0
 * @behavior Stamps one uniform column of three shared world markers at
 *           x = 0x9 with the consecutive y values 0x59, 0x5A and 0x5B, every
 *           one at size 0x10, through the shared marker queue func_801A4BC0;
 *           takes no arguments and returns nothing, and its 0x18-byte frame
 *           only keeps $ra across the three calls.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: the three jal instructions at 0x801F2FE0/0x801F2FF0/
 * 0x801F3000 all target the shared marker queue func_801A4BC0, and the delay
 * slots beside them carry this function's own literals from the original
 * instruction words - a0 = 0x9 and a2 = 0x10 in all three, a1 = 0x59, 0x5A,
 * 0x5B. That is one x column holding a three-cell run of consecutive y values
 * at a single size, so the established name stampUniformMapColumn of this
 * target's own symbols.txt stands. The 0x48-byte body with its own prologue,
 * its three calls and its own jr $ra is code, not data, and the sibling
 * queueSharedUiElement at 0x801F2E08 is instruction-identical except that its
 * three delay slots carry size 0x51, so it supplies shape evidence only and
 * this function writes its own literal.
 */
void stampUniformMapColumn(void) {
  func_801A4BC0(0x9, 0x59, 0x10);
  func_801A4BC0(0x9, 0x5A, 0x10);
  func_801A4BC0(0x9, 0x5B, 0x10);
}