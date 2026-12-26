#include "bof3/ui/game00_internal.h"

/* @behavior Walks the D_80146254 work records and advances each record's
 * tint/palette transition: at step 0 it steps the tint ramp by 8 through
 * offsetTintChannels, finds the record's palette index in D_80144F5D, clears
 * bit 0 of the record byte at 0x12C, stores orderTableIndexState at 0x29, loads the
 * per-slot coordinate pair D_80143F2C/D_80143F30 into the work area and
 * publishes the projected position at 0x3E while moving to step 1; at step 1
 * it raises the tint ramp by 8 through raiseWorkTintChannels, copies the
 * 32-halfword palette row at 0x80035600 into the 0x80039600 destination,
 * sets paletteStageSerial to 1, clears work flags 0x20, resets the tint
 * channels and moves to step 2. The world-flag bit 0x04 of D_80146325
 * short-circuits to 1; otherwise returns 1 only when every record step byte
 * at 0x0B reads 2.
 * @source 0x801BF11C
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 advanceWorkRecordStages(void) {
  u8* sourcePalette;
  u8* destinationPalette;
  u8  slot;
  s32 index;
  s32 offset;
  s32 checkOffset;
  s32 i;

  if ((D_80146325 & 4) != 0) {
    return 1;
  }
  workPositionXState = renderPairXState + ((s32)D_801CD458[D_801462EC * 2] << 16);
  workPositionYState = D_8014930C + ((s32)D_801CD459[D_801462EC * 2] << 16);
  for (index = 0; index < D_80146254; index++) {
    u8 nextStage = 1;
    s32 paletteStage = nextStage;

    offset = index * 0x140;
    destinationPalette = (u8*)0x80039600u;
    sourcePalette = (u8*)0x80035600u;
    publishedWorkRecordState = &partyWorkRecordTable[offset];
    g_game_work = (struct GameWorkArea*)&partyWorkRecordTable[offset];
    if (g_game_work->field_0B == 0) {
      if ((u8)offsetTintChannels(8) != 0) {
        for (slot = 0; slot < 3; slot++) {
          if (D_80144F5D[slot] == publishedWorkRecordState[0x79]) {
            break;
          }
        }
        publishedWorkRecordState[0x12C] &= 0xFE;
        g_game_work->unk_29 = orderTableIndexState;
        g_game_work->coord_x_34 = D_80143F2C[slot * 2];
        g_game_work->coord_y_38 = D_80143F30[slot * 2];
        g_game_work->counter_3E = (u16)func_80154F28(g_game_work->coord_x_34,
                                                    g_game_work->coord_y_38);
        g_game_work->pad_40[8] = 0;
        g_game_work->field_0B = nextStage;
      }
    } else if (g_game_work->field_0B == paletteStage) {
      if ((u8)raiseWorkTintChannels(8) != 0) {
        struct GameWorkArea* work = g_game_work;
        for (i = 0; i < 0x20; i++) {
          ((u16 (*)[32])destinationPalette)[work->field_05][i] =
              *(u16*)(sourcePalette + 0xC0 + ((u32)work->field_05 << 6) +
                      (i << 1));
        }
        paletteStageSerial = 1;
        g_game_work->flags_00 &= 0xDF;
        g_game_work->field_0B = 0;
        g_game_work->unk_5D = 0;
        g_game_work->unk_5E = 0;
        g_game_work->unk_5F = 0;
        g_game_work->flags_5C = 0;
        g_game_work->field_0B = 2;
      }
    }
    advanceFrontWorkSequence();
  }
  for (index = 0; index < D_80146254; index++) {
    checkOffset = index * 0x140;
    if (D_80145E9B[checkOffset] != 2) {
      return 0;
    }
  }
  return 1;
}
