#include "bof3/bof3.h"

extern s8 D_80146872;

/* @source 0x801F6C54
 * @behavior Sets the signed progress byte at 0x80146872 to 2. This
 * handler occupies slot 1 of the pointer table at 0x801F6D6C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceProgress(void) {
  D_80146872 = 2;
}
