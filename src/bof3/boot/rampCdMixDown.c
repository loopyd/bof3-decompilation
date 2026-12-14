#include "bof3/boot/logo_internal.h"

/*
 * @source 0x801CEDA4
 * @behavior ramps the LOGO CD mixing record from 0x80 down to zero in steps of
 * two, submitting each level to CdMix.
 * @status exact
 * @match 100.00
 * @residual none
 * live comparison is instruction- and byte-exact.
 */
void rampCdMixDown(void) {
  s32 level;

  for (level = 0x80; level >= 0; level -= 2) {
    streamCdMix.val0 = level;
    streamCdMix.val1 = 0;
    streamCdMix.val2 = level;
    streamCdMix.val3 = 0;
    CdMix(&streamCdMix);
  }
}
