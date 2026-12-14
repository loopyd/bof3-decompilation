#include "bof3/boot/logo_internal.h"

/*
 * @source 0x801CED48
 * @behavior ramps the LOGO CD mixing record from zero to 0x80 in steps of
 * two, submitting each level to CdMix.
 * @status exact
 * @match 100.00
 * @residual none
 * live comparison is instruction- and byte-exact.
 */
void rampCdMixLevel(void) {
  s32 level;

  for (level = 0; level <= 0x80; level += 2) {
    streamCdMix.val0 = level;
    streamCdMix.val1 = 0;
    streamCdMix.val2 = level;
    streamCdMix.val3 = 0;
    CdMix(&streamCdMix);
  }
}
