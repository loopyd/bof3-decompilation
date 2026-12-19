#include "bof3/bof3.h"

void func_801AFE18(void* arg0);
void renderConvertedCentreRim(u8* record);

/* @source 0x801F5308
 * @behavior Per-frame tick and draw pass over the eight 0x18-byte-stride
 *           records of the shared 0x800E4800 table, the same table
 *           stateClaimFreeRecord claims from. It runs the 0x20-byte projection
 *           setup 0x801AFE18 on its own stack scratch and then walks the eight
 *           records: for each record whose lead byte reads nonzero it arms its
 *           result flag, post-decrements the countdown byte at +0x02,
 *           subtracts 0x10 from the halfword at +0x14, clears the lead byte
 *           when that decremented countdown reaches zero, and draws the record
 *           through renderConvertedCentreRim. It returns 1 when any record was
 *           active and 0 when every lead byte read zero. The five call sites in
 *           the payload, 0x801F3AD8, 0x801F3B8C, 0x801F3C04, 0x801F3D0C and
 *           0x801F3DBC, all drop the result.
 *
 *           Naming evidence: the target's own splat annotations on the caller
 *           rows call 0x801F5308 the 0x800E4800 record tick pass, and the
 *           record table view it walks is the one stateClaimFreeRecord seeds
 *           at the same base with stride 0x18 whose fields
 *           renderConvertedCentreRim reads at +0x14, +0x16 and +0x17.
 *
 *           Shape evidence: an opcode-masked scan of all 398 payloads in
 *           out/binaries found one other copy, the still unlifted span at
 *           0x801F3E7C inside emi/world04/area188/13, which differs from this
 *           one in one word only, the jal at offset 0x70 that calls that
 *           overlay's own renderConvertedCentreRim; that is shape evidence
 *           and not clone eligibility, since its own body is not lifted. The 0xB4-byte span opens with a frame-creating prologue
 *           and closes with jr ra, and analysis data-candidates on this target
 *           lists only 0x801F5F58, so the data lever is declined. Its row
 *           starts at its own glabel and ends where the next declared boundary
 *           begins, so the carve lever is declined.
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
