#include "bof3/bof3.h"

/* Shared 0x98-byte work-record table in main RAM, outside this overlay's image.
 * The generated undefined_syms_auto.txt binds the address. */
extern u8 workRecordTable[]; /* @source 0x80146888 @kind data */

/* Scratchpad halfword that publishes the work-record index being activated. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* This overlay's own 0x11-byte activation row in the payload's trailing table
 * data, at payload offset 0x2250, the last 0x11 bytes of the payload. The
 * shared row activator func_801A4D54 consumes that row length. */
extern u8 D_801F4E50[]; /* @source 0x801F4E50 @kind data */

/* Shared main-executable work-slot allocator: it hands out free indices of the
 * 0x80146888 record table and reports 0xFF when none is left. This body masks
 * its return with 0xFF at every use, so the return type is byte-width. */
u8 func_8015CA48(void);
void func_801A4D54(u8 *entry);

/* @source 0x801F4764
 * @behavior Claims one shared 0x98-byte work record for this overlay and
 *           activates it through the shared row activator. It asks
 *           func_8015CA48 for a free record identifier and returns when the
 *           masked identifier is 0xFF. Otherwise it sets the flag byte of the
 *           0x80146888 record that the identifier indexes, where the 152-byte
 *           stride is built from the masked identifier, publishes that same
 *           masked identifier as the halfword at 0x1F800000 and hands this
 *           overlay's 0x11-byte activation row at 0x801F4E50 to func_801A4D54.
 *           No jal in this payload and no word of it names this address, so the
 *           body takes no arguments and returns nothing; its 0x18-byte frame
 *           holds only ra at 0x10, and the raw allocator return stays in $a0
 *           for both the masked guard and the masked scratchpad store.
 *
 * Statement order, operand forms and declaration style come from the exact
 * lift claimFlagIndexActivate (0x801F4508) of this overlay, which claims one
 * record, sets the same 0x80146888 flag byte and publishes the same masked
 * identifier before handing its own activation entry to func_801A65A0. This
 * span hands an 0x11-byte row to func_801A4D54 instead, the row form the
 * neighbouring 0x801F4674 body of this overlay uses, and it materialises its
 * row base after the flag store rather than ahead of the stride, which is why
 * the row address lands in $a0 only after the 0x80146888 store. One payload
 * scan over out/binaries found these 112 bytes at offset 0x1B64 in this payload
 * alone, so no byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimActivateSlotRow(
    void) {
  u8 slot;
  s32 offset;
  u8 *entry;
  u16 *scratch;

  slot = func_8015CA48();
  if (slot == 0xFF) {
    return;
  }
  offset = slot * 152;
  workRecordTable[offset] = 1;
  entry = D_801F4E50;
  scratch = &scratchpadTypeFlagsTable;
  *scratch = slot;
  func_801A4D54(entry);
}
