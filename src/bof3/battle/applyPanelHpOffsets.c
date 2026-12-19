#include "bof3/battle/battle03_internal.h"

/* @source 0x801E9FDC
 * @behavior Recomposes the active panel halfwords +0x04/+0x06 from the
 * partyWorkRecordTable local work record selected by panel byte +0x0A: halfword +0x04 is
 * the record signed halfword +0x2E plus the signed byte at panelXOffsets indexed by
 * (record byte +0x08) * 2 + (record byte +0x79) * 8, plus panelEdgeBias while that
 * record byte +0x08 is 0 or 3 and panelDefaultBias otherwise; halfword +0x06 is the
 * record unsigned halfword +0x30 plus that same index byte at panelYOffsets
 * sign-extended plus 0xC. While the selection gate byte 0x801462EF is set, a
 * queued slot byte activeSelectionSlotState with no 0xC0 bits that equals panel byte +0x0A, or
 * that has bit 0x80 set, forwards panel halfwords +0x04/+0x06 and panel byte
 * +0x0A to renderShadowedBattlerHp and returns; otherwise panel byte
 * +0x0F is cleared and panel byte +0x03 is decremented.
 * @status exact
 * @match 100.00
 * @residual none
 */
/* Matching note: the 0x140 record stride has to stay inline in each D_80145EXX
 * subscript. Binding it to an `offset` local leaves the scaled value in a live
 * caller temporary, so gcc spends $v0 on that temporary and re-allocates the
 * whole first block ($v0/$v1/$a0 rotate; measured 90/102 instructions, 408
 * bytes, register names only). With the stride inline the shift-add chain
 * accumulates in one register ($v0) and the block matches byte for byte. The
 * direction key is written kind-major (`b1 * 8 + b0 * 2`) because that order is
 * what keeps the second block's `b1 * 8` shift ahead of `b0 * 2` (measured
 * 89/102 for the byte-major spelling).
 */
void applyPanelHpOffsets(void) {
  u8* panel;
  u8  index;
  u8  b0;
  u8  b1;
  u8  flags;

  panel = battlePanelRoot;
  index = panel[0xA];
  b0 = recordGameModeTable[index * 0x140];
  b1 = workRecordField79Table[index * 0x140];
  *(s16*)&panel[4] = *(s16*)&recordPosXTable[index * 0x140] +
                     *(s8*)&panelXOffsets[b1 * 8 + b0 * 2] +
                     (b0 == 0 || b0 == 3 ? panelEdgeBias : panelDefaultBias);

  *(s16*)&((u8*)battlePanelRoot)[6] =
      *(u16*)&recordPosYTable[((u8*)battlePanelRoot)[0xA] * 0x140] +
      (s8)panelYOffsets[b1 * 8 + b0 * 2] + 12;

  if (battleSelectionGate != 0) {
    flags = *activeSelectionSlotState;
    if ((flags & 0xC0) == 0) {
      if (flags != ((u8*)battlePanelRoot)[0xA]) {
        ((u8*)battlePanelRoot)[0xF] = 0;
        ((u8*)battlePanelRoot)[3] -= 1;
        return;
      }
    } else if ((flags & 0x80) == 0) {
      ((u8*)battlePanelRoot)[0xF] = 0;
      ((u8*)battlePanelRoot)[3] -= 1;
      return;
    }
  } else {
    ((u8*)battlePanelRoot)[0xF] = 0;
    ((u8*)battlePanelRoot)[3] -= 1;
    return;
  }
  renderShadowedBattlerHp(*(s16*)&((u8*)battlePanelRoot)[4],
                                   *(s16*)&((u8*)battlePanelRoot)[6], ((u8*)battlePanelRoot)[0xA]);
}
