#include "bof3/bof3.h"

extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */
void func_801A4BC0(s16 x, s16 y, u32 arg2);

/* @source 0x801F3534
 * @behavior Probes the map cell at column 0x41 and row 0x39 through
 *           readMapCellCode and queues a shared element at the same cell through
 *           func_801A4BC0 with argument 0 when the low byte of the answer is
 *           nonzero and argument 0x10 otherwise. Takes no arguments and returns
 *           nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectCoordinateMask(void) {
  if ((readMapCellCode(0x41, 0x39) & 0xFF) == 0) {
    func_801A4BC0(0x41, 0x39, 0x10);
  } else {
    func_801A4BC0(0x41, 0x39, 0);
  }
}
