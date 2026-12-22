#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u16 frontMainState;
extern u8 D_80143BB0;
extern u16 selectionContextSeedState;

/* Local seed at 0x801F3404: writes 0xA0 and 0x50 to the work halfwords. */
void stateSeedWorkDefaults(void);

/* Shared per-frame helper at 0x8014D4E0: the call site passes nothing and
 * consumes no result. */
extern void queueUnprojectedActiveWork(void); /* @source 0x8014D4E0 */

/* @source 0x801F32A4
 * @behavior Seeds the work halfwords at record offsets 0x2E and 0x30. Then,
 *           unless the shared state halfword 0x80143B90 reads 1, resets the
 *           work record published at scratchpad pointer slot 0x44 when its
 *           byte 0x0B differs from its byte 0x07, or the shared mode byte
 *           0x80143BB0 reads 5, or byte 0x0B reads 1 while the record word at
 *           0x18 differs from the shared context seed 0x80143F10. The reset
 *           writes 2 to record byte 0x48, 8 to byte 0x09 and 4 to the record
 *           mode byte 0x01, each through a fresh read of the pointer slot.
 *           Finally the shared helper 0x8014D4E0 runs. Takes no arguments,
 *           uses no result and saves only the return address. The 0xC0 bytes
 *           are byte-identical to the exact func_801F32A0 of
 *           emi/world00/area016/13 apart from the low byte of the internal
 *           `jal` word that encodes that overlay's own seed address, so this
 *           body follows the reviewed sibling statement order with this
 *           target seed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetWorkMismatch(
    void) {
  u8* record;

  stateSeedWorkDefaults();
  if (frontMainState != 1) {
    record = scratchpadWorkPointer;
    if (record[0x0B] != record[0x07] || D_80143BB0 == 5 ||
        (record[0x0B] == 1 && FIELD_REF(u32, record, 0x18) != selectionContextSeedState)) {
      scratchpadWorkPointer[0x48] = 2;
      scratchpadWorkPointer[0x09] = 8;
      scratchpadWorkPointer[0x01] = 4;
    }
  }
  queueUnprojectedActiveWork();
}
