#include "bof3/bof3.h"

/* Shared 0x98-byte work-record table in main RAM, outside this overlay's image.
 * The generated undefined_syms_auto.txt binds the address. */
extern u8 workRecordTable[]; /* @source 0x80146888 @kind data */

/* Scratchpad halfword that publishes the work-record index being activated. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* This overlay's own pair of 0x11-byte activation rows in the payload's
 * trailing table data, starting at payload offset 0x222C. The first row starts
 * at the base and the second 0x11 bytes past it, which is the row length the
 * shared row activator func_801A4D54 consumes. */
extern u8 D_801F4E2C[]; /* @source 0x801F4E2C @kind data */

/* Shared main-executable work-slot allocator: it hands out free indices of the
 * 0x80146888 record table and reports 0xFF when none is left. This body masks
 * its return with 0xFF at every use, so the return type is byte-width. */
u8 func_8015CA48(void);
void func_801A4D54(u8 *entry);

/* @source 0x801F4674
 * @behavior Claims a pair of shared 0x98-byte work records for this overlay and
 *           activates both through the shared row activator. It asks
 *           func_8015CA48 for a free record identifier and returns when the
 *           masked identifier is 0xFF. Otherwise it sets the flag byte of the
 *           0x80146888 record that the identifier indexes, where the 152-byte
 *           stride is built from the masked identifier, asks the allocator for
 *           a second identifier and, when that one is 0xFF, clears the first
 *           record flag byte again and returns. With two identifiers it loads
 *           this overlay's first activation row at 0x801F4E2C, sets the second
 *           record flag byte, publishes the first identifier as the halfword at
 *           0x1F800000 and hands the row to func_801A4D54. It then publishes the
 *           second identifier and hands func_801A4D54 the row 0x11 bytes past
 *           the base. No jal in this payload and no word of it names this
 *           address, so the body takes no arguments and returns nothing; its
 *           0x28-byte frame keeps ra and the five saved registers, and the
 *           first record offset stays in a saved register across the second
 *           allocator call.
 *
 * Statement order, operand forms and declaration style come from the exact
 * lift claimActivateBothActivation (0x801F8C1C) of target emi/scenario/scena13/00,
 * whose allocator pair, 0x80146888 flag stores and rollback this span repeats.
 * This span hands 0x11-byte activation rows to func_801A4D54 instead of the
 * 0x10-byte entries claimActivateBothActivation passes to func_801A65A0, which
 * is the row form the neighbouring 0x801F4764 body of this overlay uses. One
 * payload scan over out/binaries found these 240 bytes at offset 0x1A74 in this
 * payload alone, so no byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimActivateBothRows(
    void) {
  u8 first;
  u8 second;
  s32 offset;
  u8 *entry;
  u16 *scratch;

  first = func_8015CA48();
  if (first == 0xFF) {
    return;
  }
  offset = first * 152;
  workRecordTable[offset] = 1;
  second = func_8015CA48();
  if (second == 0xFF) {
    workRecordTable[offset] = 0;
    return;
  }
  entry = D_801F4E2C;
  scratch = &scratchpadTypeFlagsTable;
  workRecordTable[second * 152] = 1;
  *scratch = first;
  func_801A4D54(entry);
  *scratch = second;
  func_801A4D54(entry + 0x11);
}
