#include "bof3/ui/game00_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/**
 * @source 0x801BEE5C
 * @behavior Scans the 0x140-byte-stride work records at partyWorkRecordTable for a nonzero byte
 * at 0x0B, bounded by D_80146254. If one exists, walks all records and
 * publishes each at publishedWorkRecordState and the scratch work pointer. Input flag
 * 0x4000 selects func_8014D664 with byte 0x4B, clears work byte 0x0B and
 * skips advanceFrontWorkSequence. Otherwise, a route byte 0x08 matching
 * D_801CD478[D_801462EC] selects func_8014D664 only when byte 0x0B is nonzero
 * and then clears work byte 0x0B. A differing route advances byte 0x08 by
 * byte 0x0B modulo 8 and selects func_8014D664 with the reloaded route byte.
 * Both non-0x4000 paths call advanceFrontWorkSequence. This first walk returns 0 without
 * entering the tint path. When the scan finds no nonzero 0x0B byte,
 * D_80146325 bit 2 skips tint work and returns 1. Otherwise, each record
 * copies its selected 32-halfword palette row at 0x80035600 to the row 0xC0
 * bytes higher, calls markPaletteRowEntries, clears work byte 0x0B, sets tint bytes
 * 0x5D-0x5F to -0x40 and flag byte 0x5C to 1. Returns 1 after that path,
 * including a non-positive record count.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stateRoutesInitializeTint(void) {
  s32 i;
  s32 j;
  u8* rec;
  u8* rec2;
  u8* row;
  u8* pad;
  u16 value;

  for (i = 0; i < D_80146254; i++) {
    s32 offset = i * 0x140;
    if (partyWorkRecordTable[offset + 0x0B] != 0) {
      break;
    }
  }
  if (i < D_80146254) {
    for (i = 0; i < D_80146254; i++) {
      rec = partyWorkRecordTable + i * 0x140;
      publishedWorkRecordState = rec;
      g_game_work = (struct GameWorkArea*)rec;
      if ((inputRecordFlagTable[rec[0x13C]].flags & 0x4000) != 0) {
        func_8014D664(rec[0x4B], 0, 0x800F0800, 0xA00);
        g_game_work->field_0B = 0;
      } else if ((rec[0x08] & 0xFF) == D_801CD478[D_801462EC]) {
        if (rec[0x0B] != 0) {
          func_8014D664(rec[0x08], 0, 0x800F0800, 0xA00);
          g_game_work->field_0B = 0;
        }
        advanceFrontWorkSequence();
      } else {
        rec[0x08] = (rec[0x08] + rec[0x0B]) & 7;
        func_8014D664(g_game_work->route_index_08, 0, 0x800F0800, 0xA00);
        advanceFrontWorkSequence();
      }
    }
    return 0;
  }

  if ((D_80146325 & 4) != 0) {
    return 1;
  }
  for (i = 0; i < D_80146254; i++) {
    j = 0;
    row = partyWorkRecordTable + i * 0x140;
    rec2 = row;
    publishedWorkRecordState = rec2;
    g_game_work = (struct GameWorkArea*)rec2;
    for (; j < 0x20; j++) {
      row = (u8*)(((u32)rec2[0x05] << 6) + 0x80035600u);
      pad = row + 0xC0;
      value = *(u16*)((u32)(j << 1) + (u32)row);
      *(u16*)((u32)(j << 1) + (u32)pad) = value;
    }
    markPaletteRowEntries();
    g_game_work->field_0B = 0;
    g_game_work->unk_5D = -0x40;
    g_game_work->unk_5E = -0x40;
    g_game_work->unk_5F = -0x40;
    g_game_work->flags_5C = 1;
  }
  return 1;
}
