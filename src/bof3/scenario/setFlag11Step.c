#include "bof3/bof3.h"

extern u32 D_8014686C;

void setSharedFlagBit(u32 arg0, s32 arg1);
void func_80166180(s32 arg0);
void startFrontendSession(void); /* @source 0x8015C088 */
void func_801BE1B0(s32 arg0);

/* @source 0x801FD45C
 * @behavior Record handler: it clears scenario flag bit 0x0B through
 * setSharedFlagBit(D_8014686C, 0xB), calls func_80166180(5), runs startFrontendSession,
 * calls func_801BE1B0(4), then seeds the record handed in $a0 with byte 1 = 4,
 * byte 0x78 = 2, byte 0x77 = 6 and the halfword at 0x7E = 0. It takes the
 * record in $a0, returns nothing, and its 0x18-byte frame keeps $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setFlag11Step(u8* record) {
  setSharedFlagBit(D_8014686C, 0xB);
  func_80166180(5);
  startFrontendSession();
  func_801BE1B0(4);
  record[1] = 4;
  record[0x78] = 2;
  record[0x77] = 6;
  *(u16*)(record + 0x7E) = 0;
}
