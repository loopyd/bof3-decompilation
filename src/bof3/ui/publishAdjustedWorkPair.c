#include "bof3/ui/game00_internal.h"

/* @behavior publishes the pair sharedPositionXState/sharedPositionYState for the mode byte arg2:
 * with fewer than two D_80146254 records the two arguments are stored
 * unchanged, otherwise the byte offset (arg2 << 2) & 0x3F8 selects one
 * eight-byte record from panelDirectionXTable whose first word doubled is added to the
 * first argument and whose second word doubled is added to the second; when the
 * record flagged by recordRadiusTable, or a later 0x140-byte-stride record, is live,
 * that same record is added once more to both published words, and the mode byte
 * is stored into the record leading byte recordGameModeTable.
 * @source 0x801C090C
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishAdjustedWorkPair(u32 arg0, u32 arg1, u8 arg2) {
  u8 count = D_80146254;
  s32 i;

  if (count >= 2) {
    u32 x;
    u32 y;

    x = arg0 + FIELD_REF(s32, panelDirectionXTable, (arg2 << 2) & 0x3F8) * 2;
    FIELD_REF(u32, &sharedPositionXState, 0) = x;
    y = arg1 + FIELD_REF(s32, panelDirectionYTable, (arg2 << 2) & 0x3F8) * 2;
    FIELD_REF(u32, &sharedPositionXState, 4) = y;
    if (recordRadiusTable[0] != 0) {
      FIELD_REF(u32, &sharedPositionXState, 0) =
          x + FIELD_REF(s32, panelDirectionXTable, (arg2 << 2) & 0x3F8);
      FIELD_REF(u32, &sharedPositionXState, 4) =
          y + FIELD_REF(s32, panelDirectionYTable, (arg2 << 2) & 0x3F8);
    }
    recordGameModeTable[0].field_00 = arg2;
    for (i = 1; i < count; i++) {
      s32 offset = i * 0x140;

      if (recordRadiusTable[offset] != 0) {
        FIELD_REF(u32, &sharedPositionXState, 0) +=
            FIELD_REF(s32, panelDirectionXTable, (arg2 << 2) & 0x3F8);
        FIELD_REF(u32, &sharedPositionXState, 4) +=
            FIELD_REF(s32, panelDirectionYTable, (arg2 << 2) & 0x3F8);
        break;
      }
    }
  } else {
    FIELD_REF(u32, &sharedPositionXState, 0) = arg0;
    FIELD_REF(u32, &sharedPositionXState, 4) = arg1;
    recordGameModeTable[0].field_00 = arg2;
  }
}
