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

/* @source 0x801F3960
 * @behavior Entry 3 of the four-entry work-byte-3 handler table based at
 *           0x801F52A0, reached through the byte-3 dispatcher at 0x801F36C4,
 *           and entry 7 of the eight-entry byte-2 handler table based at
 *           0x801F5290, reached through the byte-2 dispatcher at 0x801F3500.
 *           Reads the work record published at the scratchpad pointer cell
 *           0x1F800044, adds 0x0A to the signed halfword at offset 0x30 and
 *           stores the truncated halfword, then clears record byte 0x03 once
 *           that stored signed value reaches 0xF0. Unless the shared byte
 *           0x801454F2 is nonzero, the byte at 0x80143BB0 is 2, or bit 0x100 of
 *           the halfword at 0x80146258 is set, it then writes 1 to record byte
 *           0x03 through a second read of the pointer cell. Finally it reads the
 *           cell once more and passes 0x5C and the signed halfword at offset
 *           0x30 to the local frame drawer at 0x801F40FC. Takes no arguments and
 *           returns nothing. The 0xB0 bytes compare equal to the spans at
 *           0x801F37EC in emi/world04/area152/13, 0x801F3898 in
 *           emi/world03/area151/13 and 0x801F385C in emi/world00/area033/13
 *           apart from the low half of the internal `jal` word at body offset
 *           0x98, which carries each overlay's own frame drawer address, so this
 *           body transcribes that family's statement order with this target's
 *           drawer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceGatedDraw(
    void) {
  u8* record;
  u8* emitter;
  s16* half;

  record = stateWorkCursor;
  half = (s16*)(record + 0x30);
  *half = (s16)(*half + 0x0A);
  if (*half >= 0xF0) {
    record[3] = 0;
  }
  if (workGateModeState == 0 && D_80143BB0 != 2 && (D_80146258 & 0x100u) == 0) {
    stateWorkCursor[3] = 1;
  }
  emitter = stateWorkCursor;
  renderFrameMainRam(
      0x5C, FIELD_REF(s16, emitter, 0x30));
}
