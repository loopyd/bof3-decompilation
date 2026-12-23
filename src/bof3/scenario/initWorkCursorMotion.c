#include "bof3/bof3.h"
#include <stdlib.h>

/* Scratchpad work-object pointer cell; the original re-materialises its
 * address for every access, so it keeps the symbol form.
 * @source 0x1F800044 @kind data
 */
extern u8 *D_1F800044;

/* Factor table of the shared main image read with the work record handler
 * byte at +4. */
/* @source 0x80181BD4 @kind unknown */
extern u8 workHandlerFactorTable[];

/* @source 0x801FD3BC
 * @behavior Handler 0 of the three-word handler table at 0x801FE46C, which
 *           forwardArgsHandler indexes with work byte 0x04 of the work record
 *           that scratchpad pointer cell 0x1F800044 publishes. It takes the
 *           four register arguments the dispatcher forwards and ignores the
 *           three stack arguments. It reads the factor byte
 *           workHandlerFactorTable[record byte 4] and returns 0 when that factor is zero;
 *           otherwise it takes the absolute signed bytes of arguments 1 and 2,
 *           keeps their larger value, clears work byte 9 to zero, arms work
 *           byte 0xB with that maximum less one or zero when the maximum is
 *           zero, stores 0x10 divided by the factor into work byte 0xA and
 *           installs the signed halfword argument 3 shifted left eight into
 *           the work word at 0x14. When the maximum is non-zero it also
 *           divides each of argument 1 and argument 2 shifted left fifteen by
 *           the product of the work byte at 0xA and that maximum, storing the
 *           two signed quotients in work words 0x0C and 0x10; when it is zero
 *           both work words are cleared. Every arm sets work byte 4 to 1 and
 *           returns 1. The original re-reads the work pointer after each
 *           store sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 initWorkCursorMotion(u8 *record, s8 deltaX, s8 deltaY, s32 depth) {
  u8 factor;
  u8 max;

  factor = workHandlerFactorTable[record[4]];
  if (factor == 0) {
    return 0;
  }
  D_1F800044[0x09] = 0;
  if (abs(deltaX) >= abs(deltaY)) {
    max = abs(deltaX);
  } else {
    max = abs(deltaY);
  }
  if (max != 0u) {
    D_1F800044[0x0B] = max - 1u;
  } else {
    D_1F800044[0x0B] = 0;
  }
  D_1F800044[0x0A] = (u8)(0x10 / factor);
  *(s32 *)(D_1F800044 + 0x14) = (s16)depth << 8;
  if (max != 0u) {
    *(s32 *)(D_1F800044 + 0x0C) =
        deltaX * 0x8000 / (D_1F800044[0x0A] * max);
    *(s32 *)(D_1F800044 + 0x10) =
        deltaY * 0x8000 / (D_1F800044[0x0A] * max);
  } else {
    *(s32 *)(D_1F800044 + 0x10) = 0;
    *(s32 *)(D_1F800044 + 0x0C) = 0;
  }
  D_1F800044[4] = 1;
  return 1;
}
