#include "bof3/bof3.h"

extern void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F2D48
 * @behavior Stamps a uniform map column: four literal calls to func_801A4BC0(8, row, 16) for rows 0x25-0x28.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stampUniformMapColumn(void)
{
    func_801A4BC0(8, 0x25, 0x10);
    func_801A4BC0(8, 0x26, 0x10);
    func_801A4BC0(8, 0x27, 0x10);
    func_801A4BC0(8, 0x28, 0x10);
}
