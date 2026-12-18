#include "bof3/bof3.h"

void func_801AFE18(void* arg0);
void renderConvertedCentreRim(u8* record);

/* @source 0x801F3E7C
 * @behavior Per-frame tick and draw pass over the eight 0x18-byte-stride
 *           records of the shared 0x800E4800 table, the same table
 *           claimFreeWorkRecord claims from. It runs the 0x20-byte projection
 *           setup 0x801AFE18 on its own stack scratch and then walks the eight
 *           records: for each record whose lead byte reads nonzero it arms its
 *           result flag, post-decrements the countdown byte at +0x02,
 *           subtracts 0x10 from the halfword at +0x14, clears the lead byte
 *           when that decremented countdown reaches zero, and draws the record
 *           through this payload's renderConvertedCentreRim 0x801F3F30. It
 *           returns 1 when any record was active and 0 when every lead byte
 *           read zero. Its in-payload callers, including the progress handlers
 *           0x801F3598, 0x801F364C and 0x801F36C4, all drop the result.
 *
 *           Evidence from the original bytes at 0x801F3E7C: addiu $sp,$sp,
 *           -0x48 with sw $s3,0x3C, addu $s3,$zero,$zero, addiu $a0,$sp,0x10,
 *           sw $ra,0x40, $s2,0x38, $s1,0x34 and $s0,0x30 around the jal to
 *           0x801AFE18, the lui/ori pairs for the 0x800E4800 and 0x800E4802
 *           pointers, the loop lbu $v0,0x0($s1) with beqz to the join,
 *           addiu $s3,$zero,0x1, lbu $v1,0x0($s0) and lhu $v0,0x12($s0) with
 *           addiu $v1,$v1,-0x1 and addiu $v0,$v0,-0x10, sb $v1,0x0($s0) and sh
 *           $v0,0x12($s0) in the bnez delay slot, sb $zero,0x0($s1) on expiry,
 *           jal 0x801F3F30 with addu $a0,$s1,$zero, then the 0x18 stride and
 *           andi/sltiu 8 loop test and the epilogue returning $s3 through
 *           addu $v0,$s3,$zero.
 *
 *           Shape and naming evidence: the 0xB4-byte span is word-identical to
 *           the exact cross-target sibling tickCentreRimRecords at 0x801F5308 in
 *           emi/world02/area098/13 except its jal at offset 0x70, which calls
 *           this payload's own renderConvertedCentreRim at 0x801F3F30 instead
 *           of that overlay's copy, so it is a shape seed rather than a clone;
 *           this target's existing exact progress handlers already declare and
 *           call tickCentreRimRecords for this address, and the sibling
 *           renderConvertedCentreRim lift at 0x801F3F30 records the record
 *           pass as its caller.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 tickCentreRimRecords(void) {
  u8* record;
  u8 scratch[0x20];
  u8 count;
  u8 any;

  any = 0;
  func_801AFE18(scratch);
  record = PSX_PTR(u8, 0x800E4800u);
  for (count = 0u; count < 8u; count++) {
    if (record[0] != 0) {
      any = 1;
      FIELD_REF(u16, record, 0x14u) -= 0x10;
      record[2]--;
      if (record[2] == 0) {
        record[0] = 0;
      }
      renderConvertedCentreRim(record);
    }
    record += 0x18;
  }
  return any;
}
