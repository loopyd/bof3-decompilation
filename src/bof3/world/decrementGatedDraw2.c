#include "bof3/bof3.h"

/* @source 0x1F800044 @kind unknown */
extern u8* stateWorkCursor;
/* @source 0x801454F2 @kind unknown */
extern u8 workGateModeState;
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x80146258 @kind unknown */
extern u16 D_80146258;

/* The local frame drawer at 0x801F40FC narrows both arguments with `sll`/`sra
 * 16` in its own body and the call site consumes no result. */
void renderFrameMainRam(s16 arg0, s16 arg1);

/* @source 0x801F3788
 * @behavior Entry 1 of the four-entry work-byte-3 handler table based at
 *           0x801F52A0, reached through the byte-3 dispatcher at 0x801F36C4,
 *           and entry 5 of the eight-entry byte-2 handler table based at
 *           0x801F5290, reached through the byte-2 dispatcher at 0x801F3500.
 *           Reads the work record published at the scratchpad pointer cell
 *           0x1F800044, subtracts 0x0A from the signed halfword at offset 0x30
 *           and stores the truncated halfword, then increments record byte 0x03
 *           while that stored signed value stays below 0xC9. When the shared
 *           byte 0x801454F2 is nonzero and record byte 0x0B is nonzero, or the
 *           byte at 0x80143BB0 is 2, or bit 0x100 of the halfword at 0x80146258
 *           is set, it writes 3 to record byte 0x03 through a second read of the
 *           pointer cell. Finally it reads the cell once more and passes 0x5C
 *           and the signed halfword at offset 0x30 to the local frame drawer at
 *           0x801F40FC. Takes no arguments and returns nothing. The 0xD8 bytes
 *           compare equal to the spans at 0x801F3614 in emi/world04/area152/13,
 *           0x801F36C0 in emi/world03/area151/13 and 0x801F3784 in
 *           emi/world02/area087/13 apart from the low half of the internal
 *           `jal` word at body offset 0xC0, which carries each overlay's own
 *           frame drawer address, so this body transcribes that family's
 *           statement order with this target's drawer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementGatedDraw(
    void) {
  u8* record;
  u8* emitter;
  s16* half;

  record = stateWorkCursor;
  half = (s16*)(record + 0x30);
  *half = (s16)(*half - 0x0A);
  if (*half < 0xC9) {
    record[3]++;
  }
  if ((workGateModeState != 0 && stateWorkCursor[0x0B] != 0) ||
      D_80143BB0 == 2 || (D_80146258 & 0x100u) != 0) {
    stateWorkCursor[3] = 3;
  }
  emitter = stateWorkCursor;
  renderFrameMainRam(
      0x5C, FIELD_REF(s16, emitter, 0x30));
}
