#include "bof3/battle/battle03_internal.h"

/* @source 0x801E99AC
 * @behavior Selects the 0x118-byte record enemyReserveRecordsTable[panel byte +0x0A - 3]:
 * stores panel halfword +0x04 as that record's signed halfword +0x2E plus its
 * signed byte +0xDA, adding the module byte 0x801EAEA4 while the record byte
 * +0x08 is 0 or 3 and 0x801EAEA6 otherwise; then stores panel halfword +0x06 as
 * the record's unsigned halfword +0x30 plus its signed byte +0xDB plus 0xC and
 * forwards panel halfwords +0x04/+0x06 with panel byte +0x0A to
 * renderShadowedBattlerStatus.
 * Finally, while the selection gate byte 0x801462EF is set, a queued slot byte
 * activeSelectionSlotState that has no 0xC0 bits and equals panel byte +0x0A, or that has
 * 0xC0 bits and 0x40 set, skips the queued panel task commit.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderShadowedSlotStatus(void) {
  u8* panel;
  u8  index;
  u32 offset;
  s16 value;
  u8  flags;

  panel = battlePanelRoot;
  index = panel[0xA] - 3;
  offset = (u32)index * 0x118;

  do {
    *(s16*)&panel[4] =
        *(s16*)&enemyPanelXTable[offset] + *(s8*)&enemyXDeltaTable[offset] +
        (enemyPanelBiasSelector[offset] == 0 || enemyPanelBiasSelector[offset] == 3 ? panelEdgeBias
                                                           : panelDefaultBias);
  } while (0);

  value = *(u16*)&enemyPanelYTable[(u32)index * 0x118] +
          (s8)enemyYDeltaTable[(u32)index * 0x118] + 12;
  *(s16*)&((u8*)battlePanelRoot)[6] = value;
  renderShadowedBattlerStatus(*(s16*)&((u8*)battlePanelRoot)[4], value,
                                 ((u8*)battlePanelRoot)[0xA]);

  if (battleSelectionGate != 0) {
    flags = *activeSelectionSlotState;
    if ((flags & 0xC0) == 0) {
      if (flags == ((u8*)battlePanelRoot)[0xA]) {
        return;
      }
    } else if ((flags & 0x40) != 0) {
      return;
    }
  }
  commitQueuedPanelTask();
}
