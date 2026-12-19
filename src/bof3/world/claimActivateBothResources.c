#include "bof3/bof3.h"

/* Shared 0x98-byte work-record table in main RAM, outside this overlay's image.
 * The generated undefined_syms_auto.txt binds the address. */
extern u8 workRecordTable[]; /* @source 0x80146888 @kind data */

/* Scratchpad halfword that publishes the work-record index being activated. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* This overlay's own first activation entry in the payload's trailing table
 * data, at payload offset 0x21DC. This body hands it to func_801A65A0 for the
 * first claimed record and the entry 0x10 bytes past it for the second, which
 * is the spacing the sibling claimActivateBothActivation of scena13 uses. */
extern u8 D_801F4DDC[]; /* @source 0x801F4DDC @kind data */

/* Shared main-executable work-slot allocator: it hands out free indices of the
 * 0x80146888 record table and reports 0xFF when none is left. This body masks
 * its return with 0xFF at every use, so the return type is byte-width. */
u8 func_8015CA48(void);
void func_801A65A0(u8 *entry);
void func_8014D6DC(s32 resource, s32 mode);

/* @source 0x801F4400
 * @behavior Claims a pair of shared 0x98-byte work records for this overlay and
 *           activates both. It asks func_8015CA48 for a free record identifier
 *           and returns when the masked identifier is 0xFF. Otherwise it sets
 *           the flag byte of the 0x80146888 record that the identifier indexes,
 *           where the 152-byte stride is built from the masked identifier, asks
 *           the allocator for a second identifier and, when that one is 0xFF,
 *           clears the first record flag byte again and returns. With two
 *           identifiers it loads this overlay's activation entry at 0x801F4DDC,
 *           sets the second record flag byte, publishes the first identifier as
 *           the halfword at 0x1F800000 and hands the entry to func_801A65A0,
 *           which resolves the published halfword into the 0x80146888 table and
 *           applies the entry fields to that record. It then requests resource
 *           0x6B with mode 0 through func_8014D6DC, publishes the second
 *           identifier and hands the entry 0x10 bytes past it to func_801A65A0,
 *           and finally requests resource 0x58 with mode 0. No jal in this
 *           payload and no word of it names this address, so the body takes no
 *           arguments and returns nothing; its 0x28-byte frame keeps ra and the
 *           five saved registers, and the first record offset stays in a saved
 *           register across the second allocator call.
 *
 * Statement order, operand forms and declaration style come from the exact
 * lift claimActivateBothActivation (0x801F8C1C) of target emi/scenario/scena13/00
 * and the resource-requesting sibling claimActivateBothTemplates, which run the
 * same allocator pair, the same 0x80146888 flag stores, the same two
 * func_801A65A0 activations with entries 0x10 bytes apart and the same pair of
 * func_8014D6DC requests between the activations and afterwards. This span
 * writes this overlay's own entry base 0x801F4DDC and its own resource
 * constants 0x6B and 0x58. One payload scan over out/binaries found these 264
 * bytes at offset 0x1800 in this payload alone, so no byte-identical twin
 * exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimActivateBothResources(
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
  entry = D_801F4DDC;
  scratch = &scratchpadTypeFlagsTable;
  workRecordTable[second * 152] = 1;
  *scratch = first;
  func_801A65A0(entry);
  func_8014D6DC(0x6B, 0);
  *scratch = second;
  func_801A65A0(entry + 0x10);
  func_8014D6DC(0x58, 0);
}
