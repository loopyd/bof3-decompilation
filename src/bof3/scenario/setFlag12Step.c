#include "bof3/bof3.h"

extern u32 D_8014686C;

void func_8015B580(u32 arg0, s32 arg1);
void func_8015C088(void);
void func_801BE1B0(s32 arg0);

/* @source 0x801FD4C4
 * @behavior Record handler: it clears scenario flag bit 0x0C through
 * func_8015B580(D_8014686C, 0xC), runs func_8015C088, calls
 * func_801BE1B0(9), then seeds the record handed in $a0 with byte 1 = 4, byte
 * 0x78 = 2, byte 0x77 = 0x1D and the halfword at 0x7E = 0. It takes the record
 * in $a0, returns nothing, and its 0x18-byte frame keeps $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setFlag12Step(u8* record) {
  func_8015B580(D_8014686C, 0xC);
  func_8015C088();
  func_801BE1B0(9);
  record[1] = 4;
  record[0x78] = 2;
  record[0x77] = 0x1D;
  *(u16*)(record + 0x7E) = 0;
}
