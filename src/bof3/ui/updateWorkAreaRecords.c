#include "bof3/ui/game00_internal.h"

/* @behavior Runs one update pass over the 30 entity work records at
 * workRecordTable when the world flag 0x400 of D_8014625A is clear. Each active
 * record is published as the active work-area pointer (both the scratchpad
 * cell and workRecordCursorState) and handled by its record byte 0x09, its
 * workRecordAnimationTable flags and its step table D_801C83D8; the record byte 0x06 == 10
 * rows skip the second half. The D_80143F22 mirror is copied into D_80146878
 * after the full walk.
 * @source 0x801A06D8
 * @status partial
 * @match 49.81
 * @residual Best coherent seed: pointer locals and combined guards still
 * differ from the original base-register form.
 */
void updateWorkAreaRecords(void) {
  struct GameWorkArea* work;
  u8* record;
  u8  value;
  u8  limit;
  u8  i;
  s32 index;
  s32 offset;
  u16 step;

  if ((D_8014625A & 0x400) != 0) {
    return;
  }
  for (index = 0; index < 30; index++) {
    offset = index * 0x98;
    record = (u8*)workRecordTable + offset;
    g_game_work = (struct GameWorkArea*)record;
    workRecordCursorState = record;
    if ((record[0] & 1) == 0) {
      continue;
    }
    SPAD_REF(u8, 3u) = 0;
    if (record[0x09] == 0 && (workRecordAnimationTable[offset] & 0x20) != 0) {
      if ((workRecordAnimationTable[offset] & 0x10) == 0) {
        func_801A18C8();
        goto after_first;
      }
      if ((u8)func_801A17A0(record + 0x74) == 0) {
        goto after_first;
      }
      work = g_game_work;
      if ((work->unk_07 & 8) != 0) {
        goto after_first;
      }
      D_80146901[offset] = work->route_index_08 & 7;
      work = g_game_work;
      if ((work->unk_07 & 2) == 0) {
        work->route_index_08 = (recordGameModeTable[0].field_00 ^ 4) & 7;
      }
      selectRouteResource(g_game_work->route_index_08 & 7);
      if (g_game_work->unk_01 == 0x0A) {
        D_80146901[offset] |= 1;
      }
    } else {
      if ((record[0x74] & 1) != 0) {
        func_801A3A08();
        index++;
        continue;
      }
      step = *(u16*)(D_80146918 + offset);
      if (step < 0x1F) {
        goto dispatch;
      }
      if (g_game_work->pad_09[0] != 0) {
        goto dispatch;
      }
      func_801A27C4((struct GameWorkArea*)record);
    }
  after_first:
    work = g_game_work;
    if (work->unk_06 == 0x0A) {
      index++;
      continue;
    }
    offset = index * 0x98;
    value = workRecordAnimationTable[offset];
    if ((value & 0x40) != 0) {
      if ((work->unk_07 & 0x20) != 0) {
        index++;
        continue;
      }
      if ((work->flags_00 & 0x10) == 0) {
        stepActiveWorkSequence();
        index++;
        continue;
      }
      func_8014D978();
      index++;
      continue;
    }
    if ((value & 0x8) != 0) {
      selectRouteResource(work->route_index_08);
      workRecordAnimationTable[offset] &= 0xF7;
      index++;
      continue;
    }
    if ((work->unk_07 & 0x20) != 0) {
      index++;
      continue;
    }
    value = D_80146900[offset];
    limit = value >= 2 ? (u8)(value - 2) : 0;
    for (i = 0; i <= limit; i++) {
      advanceFrontWorkSequence();
    }
    index++;
    continue;
  dispatch:
    D_801C83D8[g_game_work->unk_01]((struct GameWorkArea*)record);
    goto after_first;
  }
  D_80146878 = D_80143F22;
}
