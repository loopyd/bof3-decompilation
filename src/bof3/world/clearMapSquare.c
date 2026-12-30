#include "bof3/bof3.h"

extern void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F2C54
 * @behavior Clears four map squares by stamping zero-sized column regions at (57,3), (58,3), (57,2) and (58,2).
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearMapSquare(void)
{
    func_801A4BC0(0x39, 3, 0);
    func_801A4BC0(0x3A, 3, 0);
    func_801A4BC0(0x39, 2, 0);
    func_801A4BC0(0x3A, 2, 0);
}
