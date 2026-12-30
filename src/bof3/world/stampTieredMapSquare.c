#include "bof3/bof3.h"

extern void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F49A4
 * @behavior Stamp four tiered map squares via func_801A4BC0: row y=60 at x=15,16 size 192; row y=59 at x=15,16 size 161.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stampTieredMapSquare(void)
{
    func_801A4BC0(0xF, 0x3C, 0xC0);
    func_801A4BC0(0x10, 0x3C, 0xC0);
    func_801A4BC0(0xF, 0x3B, 0xA1);
    func_801A4BC0(0x10, 0x3B, 0xA1);
}
