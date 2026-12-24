#include "bof3/battle/battle03_internal.h"

/* @behavior selects a target/result byte from the current enemy state and chosen
 * enemy kind, delegating special cases to several smaller picker helpers.
 * @source 0x801E2A88
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 selectEnemyResult(u8 enemyIndex) {
  u16 enemyFlags;
  u8  kindFlags;
  u8  targetCode;
  u32 recordIndex;

  switch (*(u8*)&battleActionMode) {
  case 1u: {
    u32 modeOneIndex;
    u16 modeOneFlags;

    modeOneIndex = enemyIndex;
    modeOneFlags = enemyReserveRecordsTable[modeOneIndex].unk_80;
    if ((modeOneFlags & 1u) != 0u) {
      targetCode = pickTargetOrFf((u8)modeOneIndex);
      if (targetCode == 0xFFu) {
        return pickWeightedLocalSlot();
      }
      return targetCode;
    }
    if ((modeOneFlags & 0x10u) != 0u) {
      return pickLowestLocalSlot((u8)modeOneIndex);
    }
    return pickWeightedLocalSlot();
  }
  case 4u: {
    recordIndex = enemyIndex;
    kindFlags = selectionKindFlagsTable[(u32)enemyReserveRecordsTable[recordIndex].unk_f6 * 0x14u];
    enemyFlags = enemyReserveRecordsTable[recordIndex].unk_80;

    if ((enemyFlags & 1u) != 0u) {
      if ((kindFlags & 0x10u) != 0u) {
        if ((kindFlags & 0x80u) != 0u) {
          if ((kindFlags & 0x40u) == 0u) {
            return 0xC0;
          }
        }
        if ((kindFlags & 0x20u) != 0u) {
          return 0x40;
        }
        return 0x80;
      }
      if ((kindFlags & 0x40u) == 0u) {
        return (u8)(enemyIndex + 3u);
      }
      if ((kindFlags & 0x20u) != 0u) {
        return pickTargetByMode((u8)recordIndex);
      }
      if ((enemyFlags & 0x10u) != 0u) {
        return pickLowestLocalSlot((u8)recordIndex);
      }
      return pickWeightedLocalSlot();
    }

    if ((kindFlags & 0x10u) != 0u) {
      if ((kindFlags & 0x80u) != 0u) {
        if ((kindFlags & 0x40u) == 0u) {
          return 0xC0;
        }
      }
      if ((kindFlags & 0x20u) != 0u) {
        return 0x80;
      }
      return 0x40;
    }
    if ((kindFlags & 0x40u) == 0u) {
      return (u8)(enemyIndex + 3u);
    }
    if ((kindFlags & 0x20u) != 0u) {
      if ((enemyFlags & 0x10u) != 0u) {
        return pickLowestLocalSlot((u8)recordIndex);
      }
      return pickWeightedLocalSlot();
    }
    return pickLowestEnemyId();
  }
  default:
    return enemyReserveRecordsTable[enemyIndex].unk_05;
  }
}
