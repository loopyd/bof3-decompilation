#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Handler row this pass dispatches through: the words at 0x801F5FBC are the
 * three-word handler row 0x801F4F60, 0x801F4FB8 and 0x801F4FEC, preceded by
 * the tickClampedCounter word 0x801F400C at 0x801F5FB8 and followed by the
 * script blob at 0x801F5FC8. Every entry takes the record pointer in the first
 * argument, and the row is reached only through the record byte at +1 scaled
 * by four, so no jal immediate names any of them. */
extern void (*D_801F5FBC[])(u8* record); /* @source 0x801F5FBC @kind data */

void func_801AFE18(void* arg0);
void renderRecordSectorFan(u8* record);

/* @source 0x801F4E7C
 * @behavior Per-frame render pass over the sixteen 0x1C-byte-stride records of
 *           the shared work table at 0x800E4800. It installs
 *           GetTPage(0, 1, 0x3C0, 0) on the packet published at g_PrimCursor
 *           through SetDrawMode with dfe 0 and dtd 1, appends the 0xC-byte
 *           draw-mode packet under ordering-table slot 2, and runs the
 *           0x20-byte projection setup 0x801AFE18 on a stack scratch of its
 *           own. It then walks the sixteen records: for each record whose lead
 *           byte reads nonzero it arms its result flag, calls the record
 *           handler at that record byte +1 of the row based at 0x801F5FBC with
 *           the record pointer in the first argument, and draws the record
 *           through renderRecordSectorFan. It returns 1 when any record was
 *           active and 0 when every lead byte read zero. Two call sites name
 *           it by jal immediate, 0x801F3EF0 in statePhaseCountdownSpawn and
 *           0x801F3FCC in advanceThresholdRampCue, and both drop the result.
 *
 *           Naming evidence: the target's own splat annotations on the caller
 *           rows call 0x801F4E7C the per-frame record pass, and the callee
 *           renderRecordSectorFan plus the handler row at 0x801F5FBC fix the
 *           sector-record role.
 *
 *           Lever evidence: the 0xE4-byte span opens with a frame-creating
 *           prologue and closes with jr ra, and analysis data-candidates on
 *           this target lists only 0x801F5F58, so the data lever is declined.
 *           Its row starts at its own glabel and ends where the next declared
 *           boundary begins, so the carve lever is declined. An opcode-masked
 *           scan of all 398 payloads in out/binaries found only this target's
 *           own copy, so the clone lever is ineligible.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 renderSectorRecordPass(void) {
  u8* record;
  u8 scratch[0x20];
  u8 count;
  u8 any;

  any = 0;
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  GpuAppendPrim(2u, 0x0Cu);
  func_801AFE18(scratch);
  record = PSX_PTR(u8, 0x800E4800u);
  for (count = 0u; count < 0x10u; count++, record += 0x1Cu) {
    if (record[0] != 0) {
      D_801F5FBC[record[1]](record);
      any = 1;
      renderRecordSectorFan(record);
    }
  }
  return any;
}
