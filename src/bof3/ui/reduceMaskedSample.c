#include "bof3/bof3.h"

extern int rand(void);

/* @source 0x801D5AD0
 * @behavior Draws a random seven-bit value through rand() masked to 0x7F and,
 *           while that value as an unsigned byte is at least bound, subtracts
 *           a fresh rand() nibble masked to 0xF from the full word. It returns
 *           the low byte of the reduced word. The bound argument is masked to
 *           eight bits. Nothing is read or written and no other call is made.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 reduceMaskedSample(u8 bound) {
  s32 value;

  value = rand() & 0x7F;
  while (1) {
    if (((u32)value & 0xFF) < bound) {
      return (u8)value;
    }
    value -= rand() & 0xF;
  }
}
