#include "bof3/bof3.h"

/* AREA013's advanceCounterUnlessMode at 0x801F2CAC has the same 0x40-byte
 * sequence except for the mode and increment literals. */

/* @source 0x80146250 @kind unknown */
extern u8* D_80146250;
/* @source 0x80148210 @kind unknown */
extern u16* D_80148210;

/* @source 0x801F2C68
 * @behavior Overlay handler: reads the +0x79 byte of the work record published
 *           through the global pointer cell 0x80146250 and, when that byte is
 *           not 2, advances the halfword at offset 0x0A of the record published
 *           through the global pointer cell 0x80148210 by 9. Mode 2 returns
 *           before the halfword is touched. The halfword is read and written
 *           back through the one register that holds the 0x80148210 record.
 *           Takes no arguments, returns nothing, calls nothing and reserves no
 *           stack frame.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceCounterUnlessMode(void) {
  if (D_80146250[0x79] != 2) {
    D_80148210[5] += 9;
  }
}
