#include "bof3/battle/battle03_internal.h"

/* @source 0x801DEC28
 * @behavior Counts up to limit source bytes, writes 0xFF padding starting at
 * destination + 1, then writes the bounded text and a zero terminator
 * starting at destination + pad.
 * @status exact
 * @match 100.00
 * @residual none
 */
void centerFieldText(u8* destination, u8* source, u8 width, u8 limit) {
  u8* start;
  u8  count;
  u8  pad;
  u8  value;

  count = 0;
  start = source;
  while (count < limit && *source++ != 0) {
    count++;
  }

  pad = ((width - count) / 2) + (count & 1);

  while (pad != 0) {
    destination++;
    *destination = 0xff;
    pad--;
  }

  source = start;
  count = 0;
  if (limit != 0) {
    do {
      value = *source;
      if (value == 0) {
        break;
      }
      *destination = value;
      source++;
      count++;
      destination++;
    } while (count < limit);
  }

  *destination = 0;
}
