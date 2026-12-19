#include "bof3/ui/shop00_internal.h"

/* The row-offset mask is spelled through an unsigned operand: the masked value
 * is passed as a u16, and the signed spelling of `& 0xFFFE` makes gcc emit the
 * mask as an `and` against a register-held -2 (plus a redundant andi) instead
 * of the original's single `andi 0xFFFE`. The slot record offset is bound to a
 * local before the table read, which is what keeps the two table bases folded
 * into `lui at / addu at / lbu %lo(sym)(at)` instead of being hoisted into
 * callee-saved registers by the loop optimizer. */
/* @source 0x801D8050
 * @behavior shop slot-list builder reached from the panel phase steps
 *           commitSlotRowFlag/rollbackSlotRowStep/retreatSlotRowStep with the constant 0: its
 *           byte argument only selects whether the frame timer phaseTimer
 *           supplies the phase offset (nonzero) or the offset is zero. It emits
 *           the shop panel strip through the panel strip emitter renderPanelStrip
 *           with the panel x constant 0x14, the phase-relative second argument
 *           (0x10 - phaseTimer * 10) masked with 0xFFFE, the height constant
 *           0x118, the constant 0x13 and the main-RAM CLUT-bank byte
 *           clutBank as the fifth argument; then walks the slots while the
 *           byte result of the mode scanner func_801BDB7C(0) has not been
 *           reached, reading the leading byte of the 0x140-byte-stride record
 *           characterIndexTable for each slot and drawing it through the field-list
 *           emitter renderPartyMemberBox with the even row offset
 *           (slot * 54 + 0x3E) & 0xFFFE, the record byte, the nonzero state of
 *           the bit-mask byte fieldSlotMaskTable[164 * record] and the constant 0;
 *           finally draws the money panel through drawShopMoneyPanel at
 *           phaseTimer * 32 + 0xB4 with the y constant 0x26, the constant 0 and
 *           the main-RAM value partyMoney.
 * @status exact
 * @match 100.00
 * @residual none
 */
void buildSlotList(u8 arg0) {
  u8 timer;
  u8 slot;
  u32 enabled;

  enabled = arg0;
  do {
    timer = 0;
  } while (0);
  if (enabled != 0) {
    timer = phaseTimer;
  }
  renderPanelStrip(0x14, (0x10 - timer * 10) & 0xFFFE, 0x118, 0x13, clutBank);
  for (slot = 0; slot < func_801BDB7C(0); slot++) {
    s32 offset;
    s32 record_offset;
    u8 record;

    offset = slot * 0x140;
    record = characterIndexTable[offset];
    record_offset = record * 164;
    if (fieldSlotMaskTable[record_offset] != 0) {
      renderPartyMemberBox((u16)(0x11 - timer * 32), (u32)(slot * 54 + 0x3E) & 0xFFFE,
                    record, 1, 0);
    } else {
      renderPartyMemberBox((u16)(0x11 - timer * 32), (u32)(slot * 54 + 0x3E) & 0xFFFE,
                    record, 0, 0);
    }
  }
  drawShopMoneyPanel(timer * 32 + 0xB4, 0x26, 0, partyMoney);
}
