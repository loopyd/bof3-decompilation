#include "bof3/bof3.h"

extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */
extern u8 D_801F54D0[]; /* @source 0x801F54D0 @kind data */

/* @source 0x801F2D7C
 * @behavior Clears the shared overlay state byte at 0x8014933B, seeds the
 *           scratch work record published at pointer cell 0x1F800044 with
 *           word +0x34 = 0x54 and words +0x38/+0x3C = 0, then writes the six
 *           bytes at 0x801F54D0..0x801F54D5 as two trail samples. Their
 *           column, row and flip values are (0x7E, 0x14, 1) and (0x54,
 *           0x13, 0). Takes no arguments and returns no value.
 * @status partial
 * @match 85.19
 * @residual GCC materializes one trail base in $v1 for both column stores
 *           instead of addressing each through $at. Both bodies are 108
 *           bytes; 23 of 27 instructions match.
 */
void seedOverlayTriplets(void) {
  u8* cursor;
  s32 column;

  cursor = SPAD_PTR_SLOT(u8, 0x44);
  overlayDrawMode = 0;
  column = 0x54;
  *(s32*)(cursor + 0x34) = column;
  column = 0x7E;
  *(s32*)(cursor + 0x38) = 0;
  *(s32*)(cursor + 0x3C) = 0;

  cursor = D_801F54D0;
  cursor[0] = column;
  cursor[1] = 0x14;
  cursor[2] = 1;
  cursor += 3;
  cursor[0] = 0x54;
  cursor[1] = 0x13;
  cursor[2] = 0;
}
