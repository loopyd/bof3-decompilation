#include "bof3/bof3.h"

extern u8 D_801FE694[]; /* @source 0x801FE694 @kind table */
extern u8 D_801FE6C8[]; /* @source 0x801FE6C8 @kind table */

s16 func_8015CA48(void);
void func_801A4D54(u8* arg0);
void func_801A65A0(u8* arg0);

/* @source 0x801FC100
 * @behavior Claims shared work-record slots for this overlay's in-image
 * activation entries and applies every entry whose slot is free. It first
 * walks the three 0x11-byte-stride activation entries at D_801FE694: calls the
 * shared slot allocator func_8015CA48, publishes the returned halfword at the
 * scratchpad halfword 0x1F800000 and, while that signed halfword does not read
 * 0xFF, hands the entry at D_801FE694 plus counter * 0x11 to func_801A4D54.
 * It then walks the two 0x10-byte-stride activation entries at D_801FE6C8 the
 * same way, handing each free-slot entry to func_801A65A0. The counters are
 * byte-wide, both loops are bottom tested and the entry bases stay in a saved
 * register across the calls. It takes no arguments, returns nothing and its
 * 0x20-byte frame keeps $ra and $s0-$s2 across the loops.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimActivateEntrySets(void) {
  u8 i;
  s16 slot;

  i = 0;
  do {
    slot = func_8015CA48();
    PSX_REF(s16, 0x1F800000u) = slot;
    if (slot != 0xFF) {
      func_801A4D54(D_801FE694 + i * 0x11);
    }
    i++;
  } while (i < 3);
  i = 0;
  do {
    slot = func_8015CA48();
    PSX_REF(s16, 0x1F800000u) = slot;
    if (slot != 0xFF) {
      func_801A65A0(D_801FE6C8 + i * 0x10);
    }
    i++;
  } while (i < 2);
}
