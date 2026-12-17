#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @behavior AREA030 panel state handler selected by the overlay's handler pointer word
 * at 0x801E1FE0: calls the shared helper advanceFrontWorkSequence, then
 * queueUnprojectedActiveWork, and returns. Neither call is given an argument
 * from this site and neither result is used here.
 * @source 0x801D5B48
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepPairSequencePointer(void) {
  advanceFrontWorkSequence();
  queueUnprojectedActiveWork();
}
