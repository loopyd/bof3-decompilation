#include "bof3/bof3.h"

void tearEffectById(s32 arg0); /* @source 0x801C187C */
/* @source 0x801FD36C
 * @behavior Thin overlay wrapper: calls the helper at 0x801C187C with argument zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
void addId0ToParty(void) {
  tearEffectById(0);
}
