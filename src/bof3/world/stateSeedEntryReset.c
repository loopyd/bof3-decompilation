#include "bof3/bof3.h"

extern u8* D_1F800044;
extern u16 frontMainState;
extern u8 D_80143BB0;
extern u16 selectionContextSeedState;

/* Local seed at 0x801F3334: writes 0xA0 and 0x50 to the work halfwords. */
void stateSeedWorkDefaults(void);

/* Shared per-frame helper at 0x8014D4E0: the call site passes nothing and
 * consumes no result. */
extern void queueUnprojectedActiveWork(void); /* @source 0x8014D4E0 */

/* @source 0x801F31D4
 * @behavior Seeds the work halfwords at record offsets 0x2E and 0x30 through
 *           the local 0x801F3334 helper. Then, unless the shared state halfword
 *           0x80143B90 reads 1, resets the work record published at scratchpad
 *           pointer slot 0x44 when its byte 0x0B differs from its byte 0x07, or
 *           the shared mode byte 0x80143BB0 reads 5, or byte 0x0B reads 1 while
 *           the record word at 0x18 differs from the shared context seed
 *           0x80143F10. The reset writes 2 to record byte 0x48, 8 to byte 0x09
 *           and 4 to the record mode byte 0x01, each through a fresh read of
 *           the pointer slot. Finally the shared helper 0x8014D4E0 runs. Takes
 *           no arguments, uses no result and saves only the return address in
 *           its 0x18-byte frame. The 0xC0 bytes matched the exact
 *           seedWorkHalfwordsThenResetRecordWhenEntryDiffersOrModeIs5ThenStepFrameWorld03Area11513_801F32A4
 *           of emi/world03/area115/13 apart from the low byte of the internal
 *           `jal` word that encodes that overlay's own seed address, so this
 *           body follows the reviewed sibling statement order with this
 *           target's seed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedEntryReset(
    void) {
  u8* record;

  stateSeedWorkDefaults();
  if (frontMainState != 1) {
    record = D_1F800044;
    if (record[0x0B] != record[0x07] || D_80143BB0 == 5 ||
        (record[0x0B] == 1 && FIELD_REF(u32, record, 0x18) != selectionContextSeedState)) {
      D_1F800044[0x48] = 2;
      D_1F800044[0x09] = 8;
      D_1F800044[0x01] = 4;
    }
  }
  queueUnprojectedActiveWork();
}
