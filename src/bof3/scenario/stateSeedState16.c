#include "bof3/bof3.h"

extern s8 D_80146872;

/* @source 0x801F6C40
 * @behavior Sets the signed progress byte at 0x80146872 to 1. This
 * handler occupies slot 0 of the pointer table at 0x801F6D6C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedState1(void) {
  D_80146872 = 1;
}
